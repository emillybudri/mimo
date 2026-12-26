// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "mac.h"

#import <CoreServices/CoreServices.h>
#import <IOSurface/IOSurfaceObjC.h>
#import <ImageIO/ImageIO.h>
#import <ServiceManagement/ServiceManagement.h>

#include <malloc/malloc.h>
#include <sys/stat.h>

#include <algorithm>
#include <clocale>
#include <cmath>

@interface MimoView : NSView
@property(nonatomic) Widget* widget;
@property(nonatomic) NSTimer* timer;
@property(nonatomic) CFAbsoluteTime due;
@end

@interface MimoPanel : NSPanel
@property(nonatomic) MimoView* view;
@property(nonatomic) NSVisualEffectView* frost;
@property(nonatomic) NSRect frostShape;
@property(nonatomic) CGFloat frostRadius;
@end

@interface MimoApp : NSObject <NSApplicationDelegate, NSMenuDelegate>
@end

namespace {

constexpr wchar_t kProjectUrl[] = L"https://github.com/emillybudri/mimo";

enum : UINT {
    kCmdMove = 100,
    kCmdEditConfig,
    kCmdExit,
    kCmdDuplicate,
    kCmdRemove,
    kCmdHide,
    kCmdStartup,
    kCmdFolder,
    kCmdAbout,
    kCmdReload,
};
constexpr UINT kThemeBase = 300, kSizeBase = 400, kOpacityBase = 500, kAddBase = 600, kAllThemeBase = 700;
const int kSizes[] = {50, 75, 100, 125, 150, 200};
const int kOpacities[] = {100, 90, 75, 60, 40};
const wchar_t* const kDataFiles[] = {L"tarefas.txt", L"nota.txt", L"frases.txt"};

std::wstring g_appDir, g_dataDir, g_configPath, g_dumpDir;
int g_dumpWait = 0;
Ini g_ini;
std::vector<std::unique_ptr<Widget>> g_widgets;
bool g_locked = true;
bool g_displayOn = true;
bool g_hidden = false;
bool g_customData = false;
timespec g_configTime{};
NSStatusItem* g_tray = nil;

const wchar_t kDefaultConfig[] =
    L"; Mimo, by Emilly Budri · https://github.com/emillybudri/mimo\r\n"
    L"[Geral]\r\n"
    L"Tema=rosa\r\n"
    L"Travado=1\r\n"
    L"\r\n"
    L"[relogio]\r\n"
    L"Tipo=relogio\r\n"
    L"\r\n"
    L"[calendario]\r\n"
    L"Tipo=calendario\r\n"
    L"\r\n"
    L"[tarefas]\r\n"
    L"Tipo=tarefas\r\n";

MimoPanel* Window(const Widget& w) { return (__bridge MimoPanel*)w.hwnd; }
MimoView* View(const Widget& w) { return Window(w).view; }

Widget* FindWidget(const std::wstring& id) {
    for (auto& w : g_widgets)
        if (w->id == id) return w.get();
    return nullptr;
}

timespec ConfigTime() {
    struct stat st{};
    stat(ToUtf8(g_configPath).c_str(), &st);
    return st.st_mtimespec;
}

bool ConfigChanged() {
    timespec now = ConfigTime();
    return now.tv_sec != g_configTime.tv_sec || now.tv_nsec != g_configTime.tv_nsec;
}

void WriteConfig() {
    g_ini.Save(g_configPath);
    g_configTime = ConfigTime();
}

// mimo.ini counts from the top left, AppKit from the bottom

CGFloat MainScreenHeight() { return NSMaxY(NSScreen.screens.firstObject.frame); }

NSRect Flip(NSRect r) {
    r.origin.y = MainScreenHeight() - NSMaxY(r);
    return r;
}

NSRect WorkAreaAt(NSPoint pt) {
    NSScreen* best = NSScreen.screens.firstObject;
    CGFloat nearest = CGFLOAT_MAX;
    for (NSScreen* screen in NSScreen.screens) {
        NSRect r = Flip(screen.frame);
        CGFloat dx = std::max({NSMinX(r) - pt.x, 0.0, pt.x - NSMaxX(r)}), dy = std::max({NSMinY(r) - pt.y, 0.0, pt.y - NSMaxY(r)});
        if (dx * dx + dy * dy < nearest) {
            nearest = dx * dx + dy * dy;
            best = screen;
        }
    }
    return Flip(best.visibleFrame);
}

NSPoint Cursor() {
    NSPoint p = NSEvent.mouseLocation;
    return NSMakePoint(p.x, MainScreenHeight() - p.y);
}

NSSize FrameSize(Widget& w) {
    D2D1_SIZE_F size = w.Size();
    return NSMakeSize(std::max(1.f, std::ceil(size.width * w.scale)), std::max(1.f, std::ceil(size.height * w.scale)));
}

void MoveWindow(Widget& w, NSSize size) {
    NSRect frame = Flip(NSMakeRect(w.x, w.y, size.width, size.height));
    if (!NSEqualRects(frame, Window(w).frame)) [Window(w) setFrame:frame display:NO];
}

void Render(Widget& w, CGContextRef cg) {
    ID2D1RenderTarget target{cg};
    CGContextSaveGState(cg);
    CGContextScaleCTM(cg, w.scale, w.scale);
    {
        Canvas canvas(&target, w.theme);
        w.Draw(canvas);
    }
    CGContextRestoreGState(cg);
}

bool SavePng(Widget& w, const std::wstring& path) {
    CGFloat density = w.dpi / 96.0;
    NSSize size = FrameSize(w);
    auto pw = static_cast<size_t>(size.width * density), ph = static_cast<size_t>(size.height * density);
    CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef cg = CGBitmapContextCreate(nullptr, pw, ph, 8, 0, space, static_cast<uint32_t>(kCGImageAlphaPremultipliedLast));
    CGColorSpaceRelease(space);
    if (!cg) return false;
    CGContextTranslateCTM(cg, 0, static_cast<CGFloat>(ph));
    CGContextScaleCTM(cg, density, -density);
    Render(w, cg);
    CGImageRef image = CGBitmapContextCreateImage(cg);
    CGContextRelease(cg);
    CGImageDestinationRef file = CGImageDestinationCreateWithURL((__bridge CFURLRef)FileUrl(path), CFSTR("public.png"), 1, nullptr);
    bool ok = false;
    if (file) {
        CGImageDestinationAddImage(file, image, nullptr);
        ok = CGImageDestinationFinalize(file);
        CFRelease(file);
    }
    CGImageRelease(image);
    return ok;
}

void UpdateFrost(Widget& w, NSSize size) {
    MimoPanel* panel = Window(w);
    if (!w.theme.blur || w.theme.bg.a <= 0.f) {
        [panel.frost removeFromSuperview];
        panel.frost = nil;
        return;
    }
    if (!panel.frost) {
        panel.frost = [[NSVisualEffectView alloc] initWithFrame:panel.contentView.bounds];
        panel.frost.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        panel.frost.blendingMode = NSVisualEffectBlendingModeBehindWindow;
        panel.frost.material = NSVisualEffectMaterialHUDWindow;
        panel.frost.state = NSVisualEffectStateActive;
        panel.frostShape = NSZeroRect;
        [panel.contentView addSubview:panel.frost positioned:NSWindowBelow relativeTo:panel.view];
    }
    bool lightText = w.theme.text.r + w.theme.text.g + w.theme.text.b > 1.5f;
    panel.frost.appearance = [NSAppearance appearanceNamed:lightText ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua];

    NSRect shape = NSMakeRect(0, 0, size.width, size.height);
    CGFloat radius = w.theme.radius * w.scale;
    if (w.type == L"analogico") {
        shape = NSInsetRect(shape, 2 * w.scale, 2 * w.scale);
        radius = shape.size.width / 2;
    }
    radius = std::clamp<CGFloat>(radius, 0, std::min(shape.size.width, shape.size.height) / 2);
    if (NSEqualRects(shape, panel.frostShape) && radius == panel.frostRadius) return;
    panel.frostShape = shape;
    panel.frostRadius = radius;
    bool circle = shape.origin.x > 0;
    CGFloat side = std::ceil(radius) * 2 + 1;
    NSRect corners = circle ? shape : NSMakeRect(0, 0, side, side);
    NSImage* mask = [NSImage imageWithSize:circle ? size : corners.size
                                   flipped:NO
                            drawingHandler:^BOOL(NSRect) {
                                [NSColor.blackColor setFill];
                                [[NSBezierPath bezierPathWithRoundedRect:corners xRadius:radius yRadius:radius] fill];
                                return YES;
                            }];
    if (!circle) {
        CGFloat cap = std::ceil(radius);
        mask.capInsets = NSEdgeInsetsMake(cap, cap, cap, cap);
        mask.resizingMode = NSImageResizingModeStretch;
    }
    panel.frost.maskImage = mask;
}

// One buffer of the exact size, drawn by the CPU: a view's own backing keeps several on the GPU
IOSurface* DrawSurface(Widget& w, NSSize size, CGFloat density) {
    IOSurface* surface = [[IOSurface alloc] initWithProperties:@{
        IOSurfacePropertyKeyWidth : @(std::lround(size.width * density)),
        IOSurfacePropertyKeyHeight : @(std::lround(size.height * density)),
        IOSurfacePropertyKeyBytesPerElement : @4,
        IOSurfacePropertyKeyPixelFormat : @(static_cast<uint32_t>('BGRA')),
    }];
    if (!surface) return nil;
    static const CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    static const CFTypeRef profile = CGColorSpaceCopyPropertyList(space);
    IOSurfaceSetValue((__bridge IOSurfaceRef)surface, kIOSurfaceColorSpace, profile);
    [surface lockWithOptions:0 seed:nil];
    memset(surface.baseAddress, 0, static_cast<size_t>(surface.allocationSize));
    CGContextRef cg = CGBitmapContextCreate(surface.baseAddress, static_cast<size_t>(surface.width), static_cast<size_t>(surface.height), 8,
                                            static_cast<size_t>(surface.bytesPerRow), space,
                                            static_cast<uint32_t>(kCGImageAlphaPremultipliedFirst) | static_cast<uint32_t>(kCGBitmapByteOrder32Host));
    if (cg) {
        CGContextTranslateCTM(cg, 0, static_cast<CGFloat>(surface.height));
        CGContextScaleCTM(cg, density, -density);
        Render(w, cg);
        CGContextRelease(cg);
    }
    [surface unlockWithOptions:0 seed:nil];
    return surface;
}

void Present(Widget& w) {
    if (!w.hwnd) return;
    NSSize size = FrameSize(w);
    NSRect work = WorkAreaAt(NSMakePoint(w.x + size.width / 2, w.y + size.height / 2));
    w.x = static_cast<int>(std::clamp<CGFloat>(w.x, NSMinX(work), std::max(NSMinX(work), NSMaxX(work) - size.width)));
    w.y = static_cast<int>(std::clamp<CGFloat>(w.y, NSMinY(work), std::max(NSMinY(work), NSMaxY(work) - size.height)));
    MoveWindow(w, size);
    UpdateFrost(w, size);
    if (Window(w).alphaValue != w.opacity) Window(w).alphaValue = w.opacity;
    View(w).needsDisplay = YES;
}

void ReadAppearance(Widget& w) {
    w.theme = ResolveTheme(g_ini, w.id);
    w.scale = std::clamp(static_cast<float>(g_ini.Number(w.id, L"Escala", 100)) / 100.f, 0.4f, 4.f);
    w.opacity = std::clamp(static_cast<float>(g_ini.Number(w.id, L"Opacidade", 100)) / 100.f, 0.1f, 1.f);
}

void StopTimer(Widget& w) {
    [View(w).timer invalidate];
    View(w).timer = nil;
}

void Schedule(Widget& w) {
    if (!w.hwnd) return;
    StopTimer(w);
    if (!g_displayOn || g_hidden || !(Window(w).occlusionState & NSWindowOcclusionStateVisible)) return;
    DWORD ms = w.NextUpdate();
    View(w).due = ms == INFINITE ? INFINITY : CFAbsoluteTimeGetCurrent() + ms / 1000.0;
    if (ms == INFINITE) return;
    double seconds = std::max<DWORD>(ms, 50) / 1000.0;
    __weak MimoView* view = View(w);
    NSTimer* timer = [NSTimer timerWithTimeInterval:seconds
                                            repeats:NO
                                              block:^(NSTimer*) {
                                                  Widget* self = view.widget;
                                                  if (!self) return;
                                                  self->Tick();
                                                  Present(*self);
                                                  Schedule(*self);
                                              }];
    timer.tolerance = std::min(0.5, seconds / 20);
    [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
    View(w).timer = timer;
}

void Resume(Widget& w) {
    if (CFAbsoluteTimeGetCurrent() >= View(w).due) w.Tick();
    Present(w);
    Schedule(w);
}

void RefreshAll() {
    for (auto& w : g_widgets) {
        Present(*w);
        Schedule(*w);
    }
}

void SetLocked(bool locked) {
    g_locked = locked;
    g_ini.Set(L"Geral", L"Travado", locked ? L"1" : L"0");
    WriteConfig();
}

bool OpensAtLogin() { return SMAppService.mainAppService.status == SMAppServiceStatusEnabled; }

void SetOpensAtLogin(bool on) {
    SMAppService* service = SMAppService.mainAppService;
    NSError* error = nil;
    if (on ? [service registerAndReturnError:&error] : [service unregisterAndReturnError:&error]) return;
    if (service.status == SMAppServiceStatusRequiresApproval) {
        [SMAppService openSystemSettingsLoginItems];
        return;
    }
    std::wstring text = T(L"Não foi possível mudar os itens de início.\n", L"Could not change the login items.\n") + Wide(error.localizedDescription);
    MessageBoxW(nullptr, text.c_str(), L"Mimo", MB_ICONWARNING);
}

void SetThemeForAll(const std::wstring& name) {
    g_ini.Set(L"Geral", L"Tema", name);
    for (auto& w : g_widgets) {
        g_ini.Remove(w->id, L"Tema");
        ReadAppearance(*w);
        w->ReleaseResources();
        Present(*w);
    }
    WriteConfig();
}

void Place(Widget& w, int index) {
    std::wstring sx = g_ini.Get(w.id, L"X"), sy = g_ini.Get(w.id, L"Y");
    if (!sx.empty() && !sy.empty()) {
        w.x = _wtoi(sx.c_str());
        w.y = _wtoi(sy.c_str());
        return;
    }
    NSRect work = WorkAreaAt(NSZeroPoint);
    w.x = static_cast<int>(NSMaxX(work) - 48 - FrameSize(w).width) - (index / 3) * 360;
    w.y = static_cast<int>(NSMinY(work)) + 48 + (index % 3) * 300;
}

void CreateWindowFor(Widget& w) {
    MimoPanel* panel = [[MimoPanel alloc] initWithContentRect:NSMakeRect(0, 0, 1, 1)
                                                    styleMask:NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel
                                                      backing:NSBackingStoreBuffered
                                                        defer:NO];
    panel.releasedWhenClosed = NO;
    panel.opaque = NO;
    panel.backgroundColor = NSColor.clearColor;
    panel.hasShadow = NO;
    panel.hidesOnDeactivate = NO;
    panel.animationBehavior = NSWindowAnimationBehaviorNone;
    panel.title = Ns(w.id);
    panel.level = CGWindowLevelForKey(kCGDesktopIconWindowLevelKey) + 1;
    panel.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorStationary |
                               NSWindowCollectionBehaviorIgnoresCycle | NSWindowCollectionBehaviorFullScreenNone;
    MimoView* view = [[MimoView alloc] initWithFrame:NSMakeRect(0, 0, 1, 1)];
    view.widget = &w;
    view.due = INFINITY;
    view.wantsLayer = YES;
    view.layerContentsRedrawPolicy = NSViewLayerContentsRedrawOnSetNeedsDisplay;
    view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    panel.view = view;
    [panel.contentView addSubview:view];
    if (w.AcceptsFiles()) [view registerForDraggedTypes:@[ NSPasteboardTypeFileURL ]];
    w.hwnd = const_cast<void*>(CFBridgingRetain(panel));
    MoveWindow(w, FrameSize(w));
    w.dpi = static_cast<UINT>(std::lround(96 * panel.backingScaleFactor));
}

Widget* CreateFromSection(const std::wstring& section, int index) {
    const WidgetType* type = FindWidgetType(g_ini.Get(section, L"Tipo"));
    if (!type) return nullptr;
    std::unique_ptr<Widget> w = type->make();
    w->id = section;
    w->type = type->key;
    ReadAppearance(*w);
    w->Load(g_ini);
    if (g_dumpDir.empty()) {
        Place(*w, index);
        CreateWindowFor(*w);
    } else {
        w->dpi = 192;
    }
    g_widgets.push_back(std::move(w));
    return g_widgets.back().get();
}

void Show(Widget& w) {
    Present(w);
    if (!g_hidden) [Window(w) orderFrontRegardless];
    Schedule(w);
}

void SetHidden(bool hidden) {
    g_hidden = hidden;
    if (hidden) CloseEditor(EditResult::Commit);
    for (auto& w : g_widgets) {
        if (hidden) {
            StopTimer(*w);
            [Window(*w) orderOut:nil];
        } else {
            Show(*w);
        }
    }
}

Widget* AddWidget(const std::wstring& type, const Widget* from = nullptr) {
    std::wstring id;
    for (int n = 1; id.empty() || g_ini.Has(id); n++) id = n == 1 ? type : type + L"-" + std::to_wstring(n);
    if (from) {
        for (const auto& [key, value] : g_ini.Entries(from->id)) g_ini.Set(id, key, value);
        g_ini.Set(id, L"X", std::to_wstring(from->x + 32));
        g_ini.Set(id, L"Y", std::to_wstring(from->y + 32));
        for (const wchar_t* suffix : kDataFiles) {
            std::wstring src = app::DataPath(*from, suffix);
            if (FileExists(src))
                [NSFileManager.defaultManager copyItemAtPath:Ns(src) toPath:Ns(g_dataDir + L"/" + id + L"." + suffix) error:nil];
        }
    } else {
        g_ini.Set(id, L"Tipo", type);
        NSRect work = WorkAreaAt(Cursor());
        g_ini.Set(id, L"X", std::to_wstring(static_cast<int>(NSMidX(work)) - 150));
        g_ini.Set(id, L"Y", std::to_wstring(static_cast<int>(NSMidY(work)) - 150));
    }
    Widget* w = CreateFromSection(id, static_cast<int>(g_widgets.size()));
    if (!w) return nullptr;
    if (g_hidden) SetHidden(false);
    Show(*w);
    WriteConfig();
    return w;
}

void RemoveWidget(const std::wstring& id) {
    std::wstring question = T(L"O que estiver escrito nele vai para o Lixo.", L"Anything written in it goes to the Trash.");
    if (MessageBoxW(nullptr, question.c_str(), T(L"Remover este widget?", L"Remove this widget?"),
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
        return;
    CloseEditor(EditResult::Cancel);
    auto it = std::find_if(g_widgets.begin(), g_widgets.end(), [&](const auto& w) { return w->id == id; });
    if (it == g_widgets.end()) return;
    for (const wchar_t* suffix : kDataFiles) {
        std::wstring path = app::DataPath(**it, suffix);
        if (FileExists(path)) [NSFileManager.defaultManager trashItemAtURL:FileUrl(path) resultingItemURL:nil error:nil];
    }
    g_ini.RemoveSection(id);
    WriteConfig();
    g_widgets.erase(it);
}

void ReadSettings() {
    g_ini.Load(g_configPath);
    g_configTime = ConfigTime();
    SetLanguage(g_ini.Get(L"Geral", L"Idioma", L"auto"));
    g_locked = g_ini.Flag(L"Geral", L"Travado", true);
}

void LoadWidgets() {
    CloseEditor(EditResult::Commit);
    g_widgets.clear();
    int index = 0;
    for (const auto& section : g_ini.Sections())
        if (CreateFromSection(section, index)) index++;
    if (g_dumpDir.empty())
        for (auto& w : g_widgets) Show(*w);
}

void Reload() {
    // An open dialog may still be using a widget
    if (NSApp.modalWindow) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC), dispatch_get_main_queue(), ^{
            Reload();
        });
        return;
    }
    CloseEditor(EditResult::Commit);
    ReadSettings();
    LoadWidgets();
}

void WatchConfig() {
    FSEventStreamContext context{};
    auto changed = [](ConstFSEventStreamRef, void*, size_t, void*, const FSEventStreamEventFlags*, const FSEventStreamEventId*) {
        if (FileExists(g_configPath) && ConfigChanged()) Reload();
    };
    FSEventStreamRef stream =
        FSEventStreamCreate(nullptr, changed, &context, (__bridge CFArrayRef) @[ Ns(g_dataDir) ], kFSEventStreamEventIdSinceNow, 0.4,
                            kFSEventStreamCreateFlagFileEvents);
    if (!stream) return;
    FSEventStreamSetDispatchQueue(stream, dispatch_get_main_queue());
    FSEventStreamStart(stream);
}

void RunCommon(UINT cmd, Widget* w) {
    if (cmd >= kAddBase && cmd < kAddBase + WidgetTypes().size()) {
        AddWidget(WidgetTypes()[cmd - kAddBase].key);
        return;
    }
    switch (cmd) {
    case kCmdMove: SetLocked(!g_locked); break;
    case kCmdEditConfig: mac::OpenInTextEditor(g_configPath); break;
    case kCmdExit: [NSApp terminate:nil]; break;
    case kCmdDuplicate:
        if (w) AddWidget(w->type, w);
        break;
    case kCmdRemove:
        if (w) RemoveWidget(std::wstring(w->id));
        break;
    case kCmdHide: SetHidden(!g_hidden); break;
    case kCmdStartup: SetOpensAtLogin(!OpensAtLogin()); break;
    case kCmdFolder: mac::Open(g_dataDir); break;
    case kCmdAbout: mac::Open(kProjectUrl); break;
    case kCmdReload: Reload(); break;
    }
}

HMENU AddMenu() {
    HMENU sub = CreatePopupMenu();
    const auto& types = WidgetTypes();
    for (size_t i = 0; i < types.size(); i++) AppendMenuW(sub, MF_STRING, kAddBase + i, T(types[i].pt, types[i].en));
    return sub;
}

std::vector<std::wstring> ThemeNames() {
    std::vector<std::wstring> names;
    for (const auto& t : BuiltinThemes()) names.push_back(t.name);
    for (const auto& section : g_ini.Sections())
        if (Lower(section).rfind(L"tema:", 0) == 0) names.push_back(Lower(section.substr(5)));
    return names;
}

HMENU ThemeMenu(const std::wstring& current, UINT base) {
    HMENU sub = CreatePopupMenu();
    auto names = ThemeNames();
    for (size_t i = 0; i < names.size() && i < 100; i++)
        AppendMenuW(sub, MF_STRING | (names[i] == current ? MF_CHECKED : 0), base + i, Capitalize(names[i]).c_str());
    return sub;
}

template <size_t N> HMENU PercentMenu(const int (&values)[N], float current, UINT base) {
    HMENU sub = CreatePopupMenu();
    for (size_t i = 0; i < N; i++)
        AppendMenuW(sub, MF_STRING | (std::lround(current * 100) == values[i] ? MF_CHECKED : 0), base + i, Format(L"%d%%", values[i]).c_str());
    return sub;
}

bool RunAppearance(Widget& w, UINT cmd) {
    if (cmd >= kThemeBase && cmd < kThemeBase + 100) {
        auto names = ThemeNames();
        if (cmd - kThemeBase >= names.size()) return false;
        g_ini.Set(w.id, L"Tema", names[cmd - kThemeBase]);
    } else if (cmd >= kSizeBase && cmd < kSizeBase + std::size(kSizes)) {
        g_ini.Set(w.id, L"Escala", std::to_wstring(kSizes[cmd - kSizeBase]));
    } else if (cmd >= kOpacityBase && cmd < kOpacityBase + std::size(kOpacities)) {
        g_ini.Set(w.id, L"Opacidade", std::to_wstring(kOpacities[cmd - kOpacityBase]));
    } else {
        return false;
    }
    WriteConfig();
    ReadAppearance(w);
    w.ReleaseResources();
    Present(w);
    return true;
}

void AppendPopup(HMENU menu, HMENU sub, const wchar_t* text) { AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(sub), text); }

void ShowWidgetMenu(Widget& w) {
    NSMenu* menu = CFBridgingRelease(CreatePopupMenu());
    HMENU m = (__bridge HMENU)menu;
    w.Menu(m);
    if (menu.numberOfItems) AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendPopup(m, ThemeMenu(w.theme.name, kThemeBase), T(L"Tema", L"Theme"));
    AppendPopup(m, PercentMenu(kSizes, w.scale, kSizeBase), T(L"Tamanho", L"Size"));
    AppendPopup(m, PercentMenu(kOpacities, w.opacity, kOpacityBase), T(L"Opacidade", L"Opacity"));
    AppendMenuW(m, MF_STRING, kCmdDuplicate, T(L"Duplicar", L"Duplicate"));
    AppendMenuW(m, MF_STRING, kCmdRemove, T(L"Remover este widget…", L"Remove this widget…"));
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendPopup(m, AddMenu(), T(L"Adicionar widget", L"Add widget"));
    AppendMenuW(m, MF_STRING | (g_locked ? 0 : MF_CHECKED), kCmdMove, T(L"Mover widgets", L"Move widgets"));
    AppendMenuW(m, MF_STRING, kCmdEditConfig, T(L"Editar configuração", L"Edit settings"));
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, kCmdExit, T(L"Sair", L"Quit"));
    NSString* id = Ns(w.id);
    SetMenuHandler(menu, ^(UINT cmd) {
        Widget* target = FindWidget(Wide(id));
        if (!target) return;
        if (cmd >= kWidgetCommand) {
            if (target->Command(cmd)) app::Redraw(*target);
        } else if (!RunAppearance(*target, cmd)) {
            RunCommon(cmd, target);
        }
    });
    [menu popUpMenuPositioningItem:nil atLocation:NSEvent.mouseLocation inView:nil];
}

void FillTrayMenu(NSMenu* menu) {
    [menu removeAllItems];
    HMENU m = (__bridge HMENU)menu;
    AppendPopup(m, AddMenu(), T(L"Adicionar widget", L"Add widget"));
    AppendMenuW(m, MF_STRING | (g_hidden ? MF_CHECKED : 0), kCmdHide, T(L"Ocultar widgets", L"Hide widgets"));
    AppendMenuW(m, MF_STRING | (g_locked ? 0 : MF_CHECKED), kCmdMove, T(L"Mover widgets", L"Move widgets"));
    AppendPopup(m, ThemeMenu(Lower(g_ini.Get(L"Geral", L"Tema", L"rosa")), kAllThemeBase), T(L"Tema de todos", L"Theme for all"));
    AppendMenuW(m, MF_STRING | (OpensAtLogin() ? MF_CHECKED : 0) | (g_customData ? MF_GRAYED : 0), kCmdStartup,
                T(L"Abrir ao iniciar a sessão", L"Open at login"));
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, kCmdEditConfig, T(L"Editar configuração", L"Edit settings"));
    AppendMenuW(m, MF_STRING, kCmdFolder, T(L"Abrir pasta dos dados", L"Open data folder"));
    AppendMenuW(m, MF_STRING, kCmdReload, T(L"Recarregar", L"Reload"));
    AppendMenuW(m, MF_STRING, kCmdAbout, T(L"Sobre o Mimo", L"About Mimo"));
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, kCmdExit, T(L"Sair", L"Quit"));
    SetMenuHandler(menu, ^(UINT cmd) {
        auto names = ThemeNames();
        if (cmd >= kAllThemeBase && cmd < kAllThemeBase + 100) {
            if (cmd - kAllThemeBase < names.size()) SetThemeForAll(names[cmd - kAllThemeBase]);
        } else {
            RunCommon(cmd, nullptr);
        }
    });
}

NSImage* TrayImage() {
    NSImage* image = [NSImage imageWithSize:NSMakeSize(16, 16)
                                    flipped:YES
                             drawingHandler:^BOOL(NSRect r) {
                                 CGFloat s = r.size.width;
                                 NSBezierPath* path = [NSBezierPath bezierPathWithRoundedRect:r xRadius:s * 0.28 yRadius:s * 0.28];
                                 path.windingRule = NSWindingRuleEvenOdd;
                                 [path appendBezierPathWithRoundedRect:NSMakeRect(s * 0.2, s * 0.2, s * 0.42, s * 0.3)
                                                               xRadius:s * 0.08
                                                               yRadius:s * 0.08];
                                 [path appendBezierPathWithOvalInRect:NSMakeRect(s * 0.51, s * 0.53, s * 0.3, s * 0.3)];
                                 [NSColor.blackColor setFill];
                                 [path fill];
                                 return YES;
                             }];
    [image setTemplate:YES];
    image.accessibilityDescription = @"Mimo";
    return image;
}

std::wstring FullPath(const char* path) {
    NSString* p = [NSFileManager.defaultManager stringWithFileSystemRepresentation:path length:strlen(path)];
    return Wide([NSURL fileURLWithPath:p].path);
}

void MakeFolder(const std::wstring& path) {
    [NSFileManager.defaultManager createDirectoryAtPath:Ns(path) withIntermediateDirectories:YES attributes:nil error:nil];
}

void ResolvePaths(int argc, char** argv) {
    g_appDir = Wide(NSBundle.mainBundle.bundlePath.stringByDeletingLastPathComponent);
    for (int i = 1; i + 1 < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--dados" || arg == "--data") {
            g_dataDir = FullPath(argv[i + 1]);
            g_customData = true;
        }
        if (arg == "--png") g_dumpDir = FullPath(argv[i + 1]);
        if (arg == "--esperar" || arg == "--wait") g_dumpWait = atoi(argv[i + 1]);
    }
    if (g_dataDir.empty()) {
        NSString* support = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES).firstObject;
        g_dataDir = FileExists(g_appDir + L"/mimo.ini") ? g_appDir : Wide([support stringByAppendingPathComponent:@"Mimo"]);
    }
    MakeFolder(g_dataDir);
    if (!g_dumpDir.empty()) MakeFolder(g_dumpDir);
    g_configPath = g_dataDir + L"/mimo.ini";
    if (!FileExists(g_configPath)) WriteTextAtomic(g_configPath, kDefaultConfig);
}

int DumpWidgets() {
    LoadWidgets();
    for (int i = 0; i < g_dumpWait; i++) {
        [NSThread sleepForTimeInterval:1];
        for (auto& w : g_widgets) w->Tick();
    }
    bool ok = true;
    for (auto& w : g_widgets) ok = SavePng(*w, g_dumpDir + L"/" + w->id + L".png") && ok;
    g_widgets.clear();
    return ok ? 0 : 1;
}

bool AlreadyRunning() {
    NSString* id = NSBundle.mainBundle.bundleIdentifier;
    if (!id) return false;
    for (NSRunningApplication* other in [NSRunningApplication runningApplicationsWithBundleIdentifier:id])
        if (other.processIdentifier != getpid()) return true;
    return false;
}

}

Widget::~Widget() {
    if (!hwnd) return;
    MimoPanel* window = CFBridgingRelease(hwnd);
    [window.view.timer invalidate];
    window.view.widget = nullptr;
    [window close];
}

namespace app {

bool Locked() { return g_locked; }

const Ini& Config() { return g_ini; }

void SetOption(Widget& w, const std::wstring& key, const std::wstring& value, bool save) {
    g_ini.Set(w.id, key, value);
    if (save) WriteConfig();
}

void RemoveOption(Widget& w, const std::wstring& key, bool save) {
    g_ini.Remove(w.id, key);
    if (save) WriteConfig();
}

void SaveConfig() { WriteConfig(); }

std::wstring DataPath(const Widget& w, const wchar_t* suffix) { return g_dataDir + L"/" + w.id + L"." + suffix; }

void Redraw(Widget& w) {
    Present(w);
    Schedule(w);
}

}

@implementation MimoPanel
- (BOOL)canBecomeKeyWindow {
    return NO;
}
@end

@implementation MimoView {
    NSPoint _grab;
    BOOL _moving, _moved;
}

- (BOOL)isFlipped {
    return YES;
}

- (BOOL)acceptsFirstMouse:(NSEvent*)event {
    return YES;
}

- (BOOL)wantsUpdateLayer {
    return YES;
}

- (void)updateLayer {
    if (!self.widget) return;
    CGFloat density = self.window.backingScaleFactor;
    self.layer.contentsScale = density;
    self.layer.contents = DrawSurface(*self.widget, self.bounds.size, density);
}

- (void)viewDidChangeBackingProperties {
    [super viewDidChangeBackingProperties];
    if (!self.widget || !self.window) return;
    self.widget->dpi = static_cast<UINT>(std::lround(96 * self.window.backingScaleFactor));
    self.needsDisplay = YES;
}

- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    for (NSTrackingArea* area in self.trackingAreas) [self removeTrackingArea:area];
    NSTrackingAreaOptions options =
        NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved | NSTrackingActiveAlways | NSTrackingInVisibleRect;
    [self addTrackingArea:[[NSTrackingArea alloc] initWithRect:NSZeroRect options:options owner:self userInfo:nil]];
}

- (void)send:(UINT)message event:(NSEvent*)event {
    if (!self.widget) return;
    NSPoint p = [self convertPoint:event.locationInWindow fromView:nil];
    self.widget->Mouse(message, static_cast<float>(p.x) / self.widget->scale, static_cast<float>(p.y) / self.widget->scale);
}

- (void)mouseMoved:(NSEvent*)event {
    if (g_locked) [self send:WM_MOUSEMOVE event:event];
}

- (void)mouseExited:(NSEvent*)event {
    if (self.widget) self.widget->MouseLeave();
}

- (void)mouseDown:(NSEvent*)event {
    if (event.modifierFlags & NSEventModifierFlagControl) {
        [self rightMouseDown:event];
        return;
    }
    CloseEditor(EditResult::Commit);
    _moving = !g_locked;
    _moved = NO;
    if (_moving) {
        NSPoint mouse = NSEvent.mouseLocation, origin = self.window.frame.origin;
        _grab = NSMakePoint(mouse.x - origin.x, mouse.y - origin.y);
    } else {
        [self send:WM_LBUTTONDOWN event:event];
    }
}

- (void)mouseDragged:(NSEvent*)event {
    if (!_moving) {
        [self send:WM_MOUSEMOVE event:event];
        return;
    }
    NSPoint mouse = NSEvent.mouseLocation;
    [self.window setFrameOrigin:NSMakePoint(mouse.x - _grab.x, mouse.y - _grab.y)];
    _moved = YES;
}

- (void)mouseUp:(NSEvent*)event {
    if (!_moving) {
        [self send:WM_LBUTTONUP event:event];
        return;
    }
    _moving = NO;
    if (!_moved || !self.widget) return;
    Widget& w = *self.widget;
    NSRect frame = Flip(self.window.frame);
    w.x = static_cast<int>(std::lround(frame.origin.x));
    w.y = static_cast<int>(std::lround(frame.origin.y));
    Present(w);
    g_ini.Set(w.id, L"X", std::to_wstring(w.x));
    g_ini.Set(w.id, L"Y", std::to_wstring(w.y));
    WriteConfig();
}

- (void)rightMouseDown:(NSEvent*)event {
    CloseEditor(EditResult::Commit);
    if (g_locked) [self send:WM_RBUTTONUP event:event];
    if (self.widget) ShowWidgetMenu(*self.widget);
}

- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)info {
    return NSDragOperationLink & info.draggingSourceOperationMask ? NSDragOperationLink : NSDragOperationCopy;
}

- (BOOL)performDragOperation:(id<NSDraggingInfo>)info {
    NSArray<NSURL*>* urls = [info.draggingPasteboard readObjectsForClasses:@[ NSURL.class ]
                                                                   options:@{NSPasteboardURLReadingFileURLsOnlyKey : @YES}];
    if (!self.widget || !urls.count) return NO;
    std::vector<std::wstring> paths;
    for (NSURL* url in urls) paths.push_back(Wide(url.path));
    self.widget->Drop(paths);
    app::Redraw(*self.widget);
    return YES;
}

@end

@implementation MimoApp

- (void)applicationDidFinishLaunching:(NSNotification*)notification {
    [NSNotificationCenter.defaultCenter addObserver:self
                                           selector:@selector(occlusionChanged:)
                                               name:NSWindowDidChangeOcclusionStateNotification
                                             object:nil];
    LoadWidgets();
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 5 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        malloc_zone_pressure_relief(nullptr, 0);
    });
    if (g_ini.Flag(L"Geral", L"Bandeja", true)) {
        g_tray = [NSStatusBar.systemStatusBar statusItemWithLength:NSSquareStatusItemLength];
        g_tray.button.image = TrayImage();
        g_tray.button.toolTip = @"Mimo";
        g_tray.menu = [NSMenu new];
        g_tray.menu.autoenablesItems = NO;
        g_tray.menu.delegate = self;
    }
    WatchConfig();

    NSNotificationCenter* workspace = NSWorkspace.sharedWorkspace.notificationCenter;
    [workspace addObserver:self selector:@selector(screenSlept) name:NSWorkspaceScreensDidSleepNotification object:nil];
    [workspace addObserver:self selector:@selector(screenWoke) name:NSWorkspaceScreensDidWakeNotification object:nil];
    [workspace addObserver:self selector:@selector(screenWoke) name:NSWorkspaceDidWakeNotification object:nil];
    NSNotificationCenter* center = NSNotificationCenter.defaultCenter;
    [center addObserver:self selector:@selector(clockChanged) name:NSSystemClockDidChangeNotification object:nil];
    [center addObserver:self selector:@selector(clockChanged) name:NSSystemTimeZoneDidChangeNotification object:nil];
}

- (void)applicationDidChangeScreenParameters:(NSNotification*)notification {
    RefreshAll();
}

- (void)occlusionChanged:(NSNotification*)notification {
    for (auto& w : g_widgets) {
        if (Window(*w) != notification.object) continue;
        if (Window(*w).occlusionState & NSWindowOcclusionStateVisible) Resume(*w);
        else StopTimer(*w);
    }
}

- (BOOL)applicationShouldHandleReopen:(NSApplication*)app hasVisibleWindows:(BOOL)visible {
    if (g_hidden) SetHidden(false);
    return NO;
}

- (void)applicationWillTerminate:(NSNotification*)notification {
    CloseEditor(EditResult::Commit);
}

- (void)menuNeedsUpdate:(NSMenu*)menu {
    FillTrayMenu(menu);
}

- (void)screenSlept {
    g_displayOn = false;
    for (auto& w : g_widgets) StopTimer(*w);
}

- (void)screenWoke {
    if (g_displayOn) return;
    g_displayOn = true;
    for (auto& w : g_widgets) Resume(*w);
}

- (void)clockChanged {
    dispatch_async(dispatch_get_main_queue(), ^{
        [NSTimeZone resetSystemTimeZone];
        tzset();
        RefreshAll();
    });
}

@end

int main(int argc, char** argv) {
    @autoreleasepool {
        setlocale(LC_CTYPE, "UTF-8");  // accents in towupper and vswprintf
        ResolvePaths(argc, argv);
        ReadSettings();
        InitGraphics({g_appDir + L"/fontes", g_dataDir + L"/fontes"});
        if (!g_dumpDir.empty()) return DumpWidgets();
        if (AlreadyRunning()) return 0;

        NSApplication* application = NSApplication.sharedApplication;
        application.activationPolicy = NSApplicationActivationPolicyAccessory;
        static MimoApp* delegate = [MimoApp new];
        application.delegate = delegate;
        [application run];
    }
    return 0;
}
