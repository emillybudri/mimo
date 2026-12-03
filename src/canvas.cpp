// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "app.h"

#include <map>

namespace {

ID2D1Factory* g_d2d = nullptr;
IDWriteFactory5* g_dw = nullptr;
IDWriteFontCollection1* g_custom = nullptr;

struct CachedFormat {
    IDWriteTextFormat* format = nullptr;
    IDWriteInlineObject* ellipsis = nullptr;
};
std::map<std::wstring, CachedFormat> g_formats;

void LoadFontFiles(IDWriteFontSetBuilder1* builder, const std::wstring& dir) {
    for (const wchar_t* pattern : {L"\\*.ttf", L"\\*.otf"}) {
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW((dir + pattern).c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            std::wstring path = dir + L"\\" + fd.cFileName;
            IDWriteFontFile* file = nullptr;
            if (SUCCEEDED(g_dw->CreateFontFileReference(path.c_str(), nullptr, &file))) {
                builder->AddFontFile(file);
                file->Release();
            }
            AddFontResourceExW(path.c_str(), FR_PRIVATE, nullptr);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
}

const CachedFormat& FormatFor(const std::wstring& font, const TextStyle& st) {
    std::wstring key = Format(L"%ls|%.2f|%d|%d", font.c_str(), st.size, static_cast<int>(st.weight), st.italic ? 1 : 0);
    auto it = g_formats.find(key);
    if (it != g_formats.end()) return it->second;
    IDWriteFontCollection* collection = nullptr;
    if (g_custom) {
        UINT32 index = 0;
        BOOL exists = FALSE;
        if (SUCCEEDED(g_custom->FindFamilyName(font.c_str(), &index, &exists)) && exists) collection = g_custom;
    }
    CachedFormat cf;
    g_dw->CreateTextFormat(font.c_str(), collection, st.weight, st.italic ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL,
                           DWRITE_FONT_STRETCH_NORMAL, st.size, LocaleName(), &cf.format);
    if (cf.format) g_dw->CreateEllipsisTrimmingSign(cf.format, &cf.ellipsis);
    return g_formats[key] = cf;
}

IDWriteTextLayout* LayoutFor(const std::wstring& s, const std::wstring& font, const TextStyle& st, float w, float h) {
    const CachedFormat& cf = FormatFor(font, st);
    if (!cf.format) return nullptr;
    IDWriteTextLayout* layout = nullptr;
    if (FAILED(g_dw->CreateTextLayout(s.c_str(), static_cast<UINT32>(s.size()), cf.format, w, h, &layout))) return nullptr;
    layout->SetTextAlignment(st.align == Align::Center  ? DWRITE_TEXT_ALIGNMENT_CENTER
                             : st.align == Align::Right ? DWRITE_TEXT_ALIGNMENT_TRAILING
                                                        : DWRITE_TEXT_ALIGNMENT_LEADING);
    layout->SetParagraphAlignment(st.middle ? DWRITE_PARAGRAPH_ALIGNMENT_CENTER : DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
    layout->SetWordWrapping(st.wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
    if (!st.wrap && cf.ellipsis) {
        DWRITE_TRIMMING trimming = {DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
        layout->SetTrimming(&trimming, cf.ellipsis);
    }
    return layout;
}

}

bool InitGraphics(const std::vector<std::wstring>& fontDirs) {
    D2D1_FACTORY_OPTIONS options = {};
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory), &options,
                                 reinterpret_cast<void**>(&g_d2d))))
        return false;
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory5),
                                   reinterpret_cast<IUnknown**>(&g_dw))))
        return false;
    IDWriteFontSetBuilder1* builder = nullptr;
    if (SUCCEEDED(g_dw->CreateFontSetBuilder(&builder))) {
        for (const auto& dir : fontDirs) LoadFontFiles(builder, dir);
        IDWriteFontSet* set = nullptr;
        if (SUCCEEDED(builder->CreateFontSet(&set))) {
            if (set->GetFontCount() > 0) g_dw->CreateFontCollectionFromFontSet(set, &g_custom);
            set->Release();
        }
        builder->Release();
    }
    return true;
}

ID2D1Factory* D2D() { return g_d2d; }
IDWriteFactory5* DWrite() { return g_dw; }

Canvas::Canvas(ID2D1RenderTarget* target, const Theme& th) : rt(target), theme(th) {
    D2D1_STROKE_STYLE_PROPERTIES props = D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                                                                     D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND);
    g_d2d->CreateStrokeStyle(props, nullptr, 0, &round_);
}

Canvas::~Canvas() {
    SafeRelease(brush_);
    SafeRelease(round_);
}

ID2D1SolidColorBrush* Canvas::Brush(const D2D1_COLOR_F& c) {
    if (!brush_) rt->CreateSolidColorBrush(c, &brush_);
    else brush_->SetColor(c);
    return brush_;
}

void Canvas::Panel(float w, float h) {
    if (theme.bg.a > 0.f) FillRound(D2D1::RectF(0, 0, w, h), theme.radius, theme.bg);
}

void Canvas::FillRound(const D2D1_RECT_F& r, float radius, const D2D1_COLOR_F& c) {
    rt->FillRoundedRectangle(D2D1::RoundedRect(r, radius, radius), Brush(c));
}

void Canvas::StrokeRound(const D2D1_RECT_F& r, float radius, const D2D1_COLOR_F& c, float width) {
    rt->DrawRoundedRectangle(D2D1::RoundedRect(r, radius, radius), Brush(c), width);
}

void Canvas::FillCircle(float cx, float cy, float r, const D2D1_COLOR_F& c) {
    rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r), Brush(c));
}

void Canvas::StrokeCircle(float cx, float cy, float r, const D2D1_COLOR_F& c, float width) {
    rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r), Brush(c), width);
}

void Canvas::Line(float x1, float y1, float x2, float y2, const D2D1_COLOR_F& c, float width) {
    rt->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), Brush(c), width, round_);
}

void Canvas::Text(const std::wstring& s, const D2D1_RECT_F& r, const TextStyle& st, const D2D1_COLOR_F& c) {
    if (s.empty()) return;
    IDWriteTextLayout* layout = LayoutFor(s, theme.font, st, r.right - r.left, r.bottom - r.top);
    if (!layout) return;
    if (theme.shadow) {
        float off = 1.f + st.size / 40.f;
        rt->DrawTextLayout(D2D1::Point2F(r.left + off, r.top + off), layout, Brush(D2D1::ColorF(0, 0.45f * c.a)));
    }
    rt->DrawTextLayout(D2D1::Point2F(r.left, r.top), layout, Brush(c));
    layout->Release();
}

D2D1_SIZE_F Canvas::Measure(const std::wstring& s, const TextStyle& st, float maxWidth) {
    return MeasureText(theme, s, st, maxWidth);
}

D2D1_SIZE_F MeasureText(const Theme& theme, const std::wstring& s, const TextStyle& st, float maxWidth) {
    IDWriteTextLayout* layout = LayoutFor(s.empty() ? L" " : s, theme.font, st, maxWidth, 4096.f);
    if (!layout) return {0, 0};
    DWRITE_TEXT_METRICS m{};
    layout->GetMetrics(&m);
    layout->Release();
    return {s.empty() ? 0.f : m.width, m.height};
}

Widget::~Widget() {
    SafeRelease(rt);
    if (memDC) DeleteDC(memDC);
    if (hwnd) {
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        DestroyWindow(hwnd);
    }
}
