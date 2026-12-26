// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "mac.h"

#import <CoreText/CoreText.h>
#import <ImageIO/ImageIO.h>

#include <algorithm>
#include <map>

namespace {

struct Font {
    NSFont* font;
    CGFloat ascent, descent;
};

struct TextLine {
    CTLineRef line;
    float width;
};

struct Layout {
    std::vector<TextLine> lines;
    float width = 0.f, ascent = 0.f, lineHeight = 0.f;
    float Height() const { return lineHeight * static_cast<float>(lines.size()); }
    ~Layout() {
        for (auto& l : lines) CFRelease(l.line);
    }
};

bool HasFamily(NSString* family) {
    return [[NSFontManager sharedFontManager] availableMembersOfFontFamily:family].count > 0;
}

const Font& CachedFont(const std::wstring& family, const TextStyle& st) {
    static std::map<std::wstring, Font> fonts;
    std::wstring key = family + L"|" + std::to_wstring(st.size) + L"|" + std::to_wstring(st.weight) + (st.italic ? L"|i" : L"");
    auto it = fonts.find(key);
    if (it != fonts.end()) return it->second;
    NSFont* font = FontFor(family, st.size, st.weight, st.italic);
    Font f = {font, font.ascender, -font.descender + font.leading};
    if (!HasFamily(Ns(family))) {
        // Segoe UI line height, expected by the layouts
        f.ascent = st.size * 1.079;
        f.descent = st.size * 0.251;
    }
    return fonts[key] = f;
}

void AddLine(Layout& out, CTLineRef line, float maxWidth, NSDictionary* attributes, bool trim) {
    double width = CTLineGetTypographicBounds(line, nullptr, nullptr, nullptr) - CTLineGetTrailingWhitespaceWidth(line);
    if (trim && width > maxWidth) {
        NSAttributedString* dots = [[NSAttributedString alloc] initWithString:@"…" attributes:attributes];
        CTLineRef token = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)dots);
        if (CTLineRef cut = CTLineCreateTruncatedLine(line, maxWidth, kCTLineTruncationEnd, token)) {
            CFRelease(line);
            line = cut;
            width = CTLineGetTypographicBounds(line, nullptr, nullptr, nullptr);
        }
        CFRelease(token);
    }
    out.lines.push_back({line, static_cast<float>(width)});
    out.width = std::max(out.width, static_cast<float>(width));
}

void MakeLayout(Layout& out, const std::wstring& s, const std::wstring& family, const TextStyle& st, float maxWidth) {
    const Font& f = CachedFont(family, st);
    out.ascent = static_cast<float>(f.ascent);
    out.lineHeight = static_cast<float>(f.ascent + f.descent);
    NSDictionary* attributes = @{NSFontAttributeName : f.font, (id)kCTForegroundColorFromContextAttributeName : @YES};
    for (NSString* paragraph in [Ns(s) componentsSeparatedByString:@"\n"]) {
        NSAttributedString* text = [[NSAttributedString alloc] initWithString:paragraph attributes:attributes];
        if (!st.wrap || !paragraph.length) {
            AddLine(out, CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)text), maxWidth, attributes, !st.wrap);
            continue;
        }
        CTTypesetterRef setter = CTTypesetterCreateWithAttributedString((__bridge CFAttributedStringRef)text);
        CFIndex start = 0, length = static_cast<CFIndex>(paragraph.length);
        while (start < length) {
            CFIndex count = std::max<CFIndex>(1, CTTypesetterSuggestLineBreak(setter, start, maxWidth));
            AddLine(out, CTTypesetterCreateLine(setter, CFRangeMake(start, count)), maxWidth, attributes, false);
            start += count;
        }
        CFRelease(setter);
    }
}

void SetFill(CGContextRef cg, const D2D1_COLOR_F& c) {
    CGColorRef color = CGColorCreateSRGB(c.r, c.g, c.b, c.a);
    CGContextSetFillColorWithColor(cg, color);
    CGColorRelease(color);
}

void SetStroke(CGContextRef cg, const D2D1_COLOR_F& c, float width) {
    CGColorRef color = CGColorCreateSRGB(c.r, c.g, c.b, c.a);
    CGContextSetStrokeColorWithColor(cg, color);
    CGColorRelease(color);
    CGContextSetLineWidth(cg, width);
}

void AddRound(CGContextRef cg, const D2D1_RECT_F& r, float radius) {
    float w = std::max(0.f, r.right - r.left), h = std::max(0.f, r.bottom - r.top);
    radius = std::clamp(radius, 0.f, std::min(w, h) / 2);
    CGPathRef path = CGPathCreateWithRoundedRect(CGRectMake(r.left, r.top, w, h), radius, radius, nullptr);
    CGContextBeginPath(cg);
    CGContextAddPath(cg, path);
    CGPathRelease(path);
}

void DrawImage(CGContextRef cg, CGImageRef image, CGRect r) {
    CGContextSaveGState(cg);
    CGContextSetInterpolationQuality(cg, kCGInterpolationHigh);
    CGContextTranslateCTM(cg, r.origin.x, r.origin.y + r.size.height);
    CGContextScaleCTM(cg, 1, -1);
    CGContextDrawImage(cg, CGRectMake(0, 0, r.size.width, r.size.height), image);
    CGContextRestoreGState(cg);
}

}

NSFont* FontFor(const std::wstring& family, float size, int weight, bool italic) {
    NSFontManager* manager = [NSFontManager sharedFontManager];
    NSString* name = Ns(family);
    if (HasFamily(name)) {
        int appKitWeight = weight >= 700 ? 9 : weight >= 600 ? 8 : 5;
        NSFont* font = [manager fontWithFamily:name traits:italic ? NSItalicFontMask : 0 weight:appKitWeight size:size];
        if (!font) font = [manager fontWithFamily:name traits:0 weight:appKitWeight size:size];
        if (font) return font;
    }
    NSFont* font = [NSFont systemFontOfSize:size
                                     weight:weight >= 700   ? NSFontWeightBold
                                            : weight >= 600 ? NSFontWeightSemibold
                                                            : NSFontWeightRegular];
    if (!italic) return font;
    NSFontDescriptor* slanted = [font.fontDescriptor fontDescriptorWithSymbolicTraits:NSFontDescriptorTraitItalic];
    return [NSFont fontWithDescriptor:slanted size:size] ?: font;
}

bool InitGraphics(const std::vector<std::wstring>& fontDirs) {
    for (const auto& dir : fontDirs) {
        NSArray<NSURL*>* files = [[NSFileManager defaultManager] contentsOfDirectoryAtURL:FileUrl(dir)
                                                               includingPropertiesForKeys:nil
                                                                                  options:0
                                                                                    error:nil];
        for (NSURL* file in files)
            if ([@[ @"ttf", @"otf" ] containsObject:file.pathExtension.lowercaseString])
                CTFontManagerRegisterFontsForURL((__bridge CFURLRef)file, kCTFontManagerScopeProcess, nullptr);
    }
    return true;
}

Canvas::Canvas(ID2D1RenderTarget* target, const Theme& th) : rt(target), theme(th) {
    CGContextSetLineCap(rt->cg, kCGLineCapRound);
    CGContextSetLineJoin(rt->cg, kCGLineJoinRound);
    CGContextSetShouldSmoothFonts(rt->cg, false);
}

Canvas::~Canvas() = default;

void Canvas::Panel(float w, float h) {
    if (theme.bg.a > 0.f) FillRound(D2D1::RectF(0, 0, w, h), theme.radius, theme.bg);
}

void Canvas::FillRound(const D2D1_RECT_F& r, float radius, const D2D1_COLOR_F& c) {
    SetFill(rt->cg, c);
    AddRound(rt->cg, r, radius);
    CGContextFillPath(rt->cg);
}

void Canvas::StrokeRound(const D2D1_RECT_F& r, float radius, const D2D1_COLOR_F& c, float width) {
    SetStroke(rt->cg, c, width);
    AddRound(rt->cg, r, radius);
    CGContextStrokePath(rt->cg);
}

void Canvas::FillCircle(float cx, float cy, float r, const D2D1_COLOR_F& c) {
    SetFill(rt->cg, c);
    CGContextFillEllipseInRect(rt->cg, CGRectMake(cx - r, cy - r, r * 2, r * 2));
}

void Canvas::StrokeCircle(float cx, float cy, float r, const D2D1_COLOR_F& c, float width) {
    SetStroke(rt->cg, c, width);
    CGContextStrokeEllipseInRect(rt->cg, CGRectMake(cx - r, cy - r, r * 2, r * 2));
}

void Canvas::Line(float x1, float y1, float x2, float y2, const D2D1_COLOR_F& c, float width) {
    SetStroke(rt->cg, c, width);
    CGContextBeginPath(rt->cg);
    CGContextMoveToPoint(rt->cg, x1, y1);
    CGContextAddLineToPoint(rt->cg, x2, y2);
    CGContextStrokePath(rt->cg);
}

void Canvas::Text(const std::wstring& s, const D2D1_RECT_F& r, const TextStyle& st, const D2D1_COLOR_F& c) {
    if (s.empty()) return;
    float width = r.right - r.left;
    Layout layout;
    MakeLayout(layout, s, theme.font, st, width);
    float top = r.top + (st.middle ? (r.bottom - r.top - layout.Height()) / 2 : 0.f);
    auto draw = [&](float offset, const D2D1_COLOR_F& color) {
        SetFill(rt->cg, color);
        CGContextSetTextMatrix(rt->cg, CGAffineTransformMakeScale(1, -1));
        float y = top + layout.ascent + offset;
        for (const auto& l : layout.lines) {
            float slack = width - l.width;
            float x = r.left + offset + (st.align == Align::Center ? slack / 2 : st.align == Align::Right ? slack : 0.f);
            CGContextSetTextPosition(rt->cg, x, y);
            CTLineDraw(l.line, rt->cg);
            y += layout.lineHeight;
        }
    };
    if (theme.shadow) draw(1.f + st.size / 40.f, D2D1::ColorF(0, 0.45f * c.a));
    draw(0.f, c);
}

D2D1_SIZE_F Canvas::Measure(const std::wstring& s, const TextStyle& st, float maxWidth) {
    return MeasureText(theme, s, st, maxWidth);
}

D2D1_SIZE_F MeasureText(const Theme& theme, const std::wstring& s, const TextStyle& st, float maxWidth) {
    Layout layout;
    MakeLayout(layout, s, theme.font, st, maxWidth);
    return {layout.width, layout.Height()};
}

void ID2D1RenderTarget::DrawBitmap(ID2D1Bitmap* bitmap, const D2D1_RECT_F& r, float opacity, D2D1_BITMAP_INTERPOLATION_MODE) {
    CGContextSaveGState(cg);
    CGContextSetAlpha(cg, opacity);
    DrawImage(cg, bitmap->image, CGRectMake(r.left, r.top, r.right - r.left, r.bottom - r.top));
    CGContextRestoreGState(cg);
}

namespace mac {

ID2D1Bitmap* FileIcon(const std::wstring& path) {
    NSString* file = FileUrl(path).path;
    if (![[NSFileManager defaultManager] fileExistsAtPath:file]) return nullptr;
    constexpr size_t kPixels = 132;
    NSRect r = NSMakeRect(0, 0, kPixels, kPixels);
    CGImageRef icon = [[[NSWorkspace sharedWorkspace] iconForFile:file] CGImageForProposedRect:&r context:nil hints:nil];
    if (!icon) return nullptr;
    // A copy at this size, so the larger versions of the icon can be freed
    CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef cg = CGBitmapContextCreate(nullptr, kPixels, kPixels, 8, 0, space, static_cast<uint32_t>(kCGImageAlphaPremultipliedLast));
    CGColorSpaceRelease(space);
    if (!cg) return nullptr;
    CGContextSetInterpolationQuality(cg, kCGInterpolationHigh);
    CGContextDrawImage(cg, r, icon);
    CGImageRef image = CGBitmapContextCreateImage(cg);
    CGContextRelease(cg);
    return image ? new ID2D1Bitmap{image, {44.f, 44.f}} : nullptr;
}

bool ImageSize(const std::wstring& path, float& w, float& h) {
    CGImageSourceRef source = CGImageSourceCreateWithURL((__bridge CFURLRef)FileUrl(path), nullptr);
    if (!source) return false;
    NSDictionary* props = CFBridgingRelease(CGImageSourceCopyPropertiesAtIndex(source, 0, nullptr));
    CFRelease(source);
    w = [props[(id)kCGImagePropertyPixelWidth] floatValue];
    h = [props[(id)kCGImagePropertyPixelHeight] floatValue];
    if ([props[(id)kCGImagePropertyOrientation] intValue] >= 5) std::swap(w, h);
    return w > 0 && h > 0;
}

ID2D1Bitmap* LoadImage(const std::wstring& path, UINT w, UINT h, float px) {
    CGImageSourceRef source = CGImageSourceCreateWithURL((__bridge CFURLRef)FileUrl(path), nullptr);
    if (!source) return nullptr;
    NSDictionary* options = @{
        (id)kCGImageSourceCreateThumbnailFromImageAlways : @YES,
        (id)kCGImageSourceCreateThumbnailWithTransform : @YES,
        (id)kCGImageSourceThumbnailMaxPixelSize : @(std::max(w, h)),
    };
    CGImageRef image = CGImageSourceCreateThumbnailAtIndex(source, 0, (__bridge CFDictionaryRef)options);
    CFRelease(source);
    return image ? new ID2D1Bitmap{image, {static_cast<float>(w) / px, static_cast<float>(h) / px}} : nullptr;
}

void FillRoundImage(ID2D1RenderTarget* rt, ID2D1Bitmap* bitmap, const D2D1_RECT_F& area, float radius, float x, float y) {
    CGContextSaveGState(rt->cg);
    AddRound(rt->cg, area, radius);
    CGContextClip(rt->cg);
    DrawImage(rt->cg, bitmap->image, CGRectMake(x, y, bitmap->size.width, bitmap->size.height));
    CGContextRestoreGState(rt->cg);
}

}
