#include "app.h"

#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <cmath>

namespace {

constexpr UINT kTimerUpdate = 1;
constexpr wchar_t kWidgetClass[] = L"MimoWidget";
constexpr wchar_t kHostClass[] = L"MimoHost";

constexpr UINT kMsgTray = WM_APP + 10, kMsgRemove = WM_APP + 11;
constexpr UINT_PTR kTimerReload = 2;
constexpr wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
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

std::wstring g_exeDir, g_dataDir, g_configPath, g_dumpDir;
int g_dumpWait = 0;
Ini g_ini;
std::vector<std::unique_ptr<Widget>> g_widgets;
bool g_locked = true;
bool g_displayOn = true;
bool g_hidden = false;
bool g_customData = false;
NOTIFYICONDATAW g_tray{};
HICON g_icon = nullptr;
HWND g_host = nullptr;
UINT g_taskbarCreated = 0;

const wchar_t kDefaultConfig[] =
    L"; Mimo\r\n"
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

Widget* FromHwnd(HWND h) { return reinterpret_cast<Widget*>(GetWindowLongPtrW(h, GWLP_USERDATA)); }

FILETIME g_configTime{};

FILETIME ConfigTime() {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    GetFileAttributesExW(g_configPath.c_str(), GetFileExInfoStandard, &data);
    return data.ftLastWriteTime;
}

void WriteConfig() {
    g_ini.Save(g_configPath);
    g_configTime = ConfigTime();
}

void SavePng(const void* bits, int w, int h, const std::wstring& path) {
    IWICImagingFactory* wic = nullptr;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)))) return;
    IWICStream* stream = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;
    if (SUCCEEDED(wic->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
        SUCCEEDED(wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
        SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
        SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) && SUCCEEDED(frame->Initialize(nullptr))) {
        frame->SetSize(static_cast<UINT>(w), static_cast<UINT>(h));
        WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
        frame->SetPixelFormat(&format);
        std::vector<BYTE> px(static_cast<const BYTE*>(bits), static_cast<const BYTE*>(bits) + static_cast<size_t>(w) * h * 4);
        for (size_t i = 0; i < px.size(); i += 4) {
            BYTE a = px[i + 3];
            if (a && a < 255)
                for (int k = 0; k < 3; k++) px[i + k] = static_cast<BYTE>(px[i + k] * 255 / a);
        }
        frame->WritePixels(static_cast<UINT>(h), static_cast<UINT>(w) * 4, static_cast<UINT>(px.size()), px.data());
        frame->Commit();
        encoder->Commit();
    }
    SafeRelease(frame);
    SafeRelease(encoder);
    SafeRelease(stream);
    wic->Release();
}

HICON MakeAppIcon(int size) {
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = size;
    bi.bmiHeader.biHeight = -size;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP color = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!color) return nullptr;
    auto* px = static_cast<DWORD*>(bits);
    const float s = static_cast<float>(size), r = s * 0.28f;
    auto inRounded = [](float x, float y, float x0, float y0, float x1, float y1, float rad) {
        float cx = std::clamp(x, x0 + rad, x1 - rad), cy = std::clamp(y, y0 + rad, y1 - rad);
        return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= rad * rad;
    };
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++) {
            float bg = 0, fg = 0;
            for (int sy = 0; sy < 4; sy++)
                for (int sx = 0; sx < 4; sx++) {
                    float fx = x + (sx + 0.5f) / 4.f, fy = y + (sy + 0.5f) / 4.f;
                    if (!inRounded(fx, fy, 0, 0, s, s, r)) continue;
                    bg += 1;
                    bool card = inRounded(fx, fy, s * 0.2f, s * 0.2f, s * 0.62f, s * 0.5f, s * 0.08f);
                    float dx = fx - s * 0.66f, dy = fy - s * 0.68f;
                    bool dot = dx * dx + dy * dy <= (s * 0.15f) * (s * 0.15f);
                    if (card || dot) fg += 1;
                }
            float a = bg / 16.f, w = bg > 0 ? fg / bg : 0.f;
            float rr = 214 + (255 - 214) * w, gg = 51 + (255 - 51) * w, bb = 108 + (255 - 108) * w;
            px[y * size + x] = (static_cast<DWORD>(a * 255) << 24) | (static_cast<DWORD>(rr * a) << 16) |
                               (static_cast<DWORD>(gg * a) << 8) | static_cast<DWORD>(bb * a);
        }
    HBITMAP mask = CreateBitmap(size, size, 1, 1, nullptr);
    ICONINFO info = {TRUE, 0, 0, mask, color};
    HICON icon = CreateIconIndirect(&info);
    DeleteObject(mask);
    DeleteObject(color);
    return icon;
}

bool EnsureTarget(Widget& w) {
    if (w.rt) return true;
    D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96,
        96, D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE);
    if (FAILED(D2D()->CreateDCRenderTarget(&props, &w.rt))) return false;
    w.rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    return true;
}

RECT WorkAreaAt(POINT pt) {
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi);
    return mi.rcWork;
}

void KeepVisible(Widget& w, int pw, int ph) {
    RECT work = WorkAreaAt({w.x + pw / 2, w.y + ph / 2});
    w.x = std::clamp(w.x, static_cast<int>(work.left), std::max(static_cast<int>(work.left), static_cast<int>(work.right) - pw));
    w.y = std::clamp(w.y, static_cast<int>(work.top), std::max(static_cast<int>(work.top), static_cast<int>(work.bottom) - ph));
}

void Present(Widget& w) {
    if (!w.hwnd || !EnsureTarget(w)) return;
    D2D1_SIZE_F size = w.Size();
    float px = w.Px();
    int pw = std::max(1, static_cast<int>(std::ceil(size.width * px)));
    int ph = std::max(1, static_cast<int>(std::ceil(size.height * px)));
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = pw;
    bi.bmiHeader.biHeight = -ph;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    if (!w.memDC) w.memDC = CreateCompatibleDC(screen);
    HBITMAP dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!dib) {
        ReleaseDC(nullptr, screen);
        return;
    }
    HGDIOBJ old = SelectObject(w.memDC, dib);
    RECT rc = {0, 0, pw, ph};
    w.rt->SetDpi(96.f * px, 96.f * px);
    w.rt->BindDC(w.memDC, &rc);
    w.rt->BeginDraw();
    w.rt->Clear(D2D1::ColorF(0, 0, 0, 0));
    {
        Canvas canvas(w.rt, w.theme);
        w.Draw(canvas);
    }
    if (w.rt->EndDraw() == D2DERR_RECREATE_TARGET) {
        w.ReleaseResources();
        SafeRelease(w.rt);
    }
    if (!g_dumpDir.empty()) SavePng(bits, pw, ph, g_dumpDir + L"\\" + w.id + L".png");
    KeepVisible(w, pw, ph);
    POINT pos = {w.x, w.y}, src = {0, 0};
    SIZE sz = {pw, ph};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, static_cast<BYTE>(std::lround(w.opacity * 255.f)), AC_SRC_ALPHA};
    UpdateLayeredWindow(w.hwnd, screen, &pos, &sz, w.memDC, &src, 0, &blend, ULW_ALPHA);
    SelectObject(w.memDC, old);
    DeleteObject(dib);
    ReleaseDC(nullptr, screen);
}

void ReadAppearance(Widget& w) {
    w.theme = ResolveTheme(g_ini, w.id);
    w.scale = std::clamp(static_cast<float>(g_ini.Number(w.id, L"Escala", 100)) / 100.f, 0.4f, 4.f);
    w.opacity = std::clamp(static_cast<float>(g_ini.Number(w.id, L"Opacidade", 100)) / 100.f, 0.1f, 1.f);
}

void Schedule(Widget& w) {
    KillTimer(w.hwnd, kTimerUpdate);
    if (!g_displayOn || g_hidden) return;
    DWORD ms = w.NextUpdate();
    if (ms == INFINITE) return;
    ms = std::max<DWORD>(ms, 50);
    SetCoalescableTimer(w.hwnd, kTimerUpdate, ms, nullptr, ms >= 60000 ? 50 : std::max<ULONG>(15, ms / 20));
}

void RefreshAll() {
    for (auto& w : g_widgets) {
        Present(*w);
        Schedule(*w);
    }
}

void PinToDesktop(HWND h) {
    if (HWND progman = FindWindowW(L"Progman", nullptr)) SetWindowLongPtrW(h, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(progman));
    SetWindowPos(h, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void OpenConfig() {
    std::wstring args = L"\"" + g_configPath + L"\"";
    ShellExecuteW(nullptr, L"open", L"notepad.exe", args.c_str(), nullptr, SW_SHOWNORMAL);
}

void SetLocked(bool locked) {
    g_locked = locked;
    g_ini.Set(L"Geral", L"Travado", locked ? L"1" : L"0");
    WriteConfig();
}

Widget* AddWidget(const std::wstring& type, const Widget* from = nullptr);
void SetHidden(bool hidden);
void Reload();

std::wstring StartupCommand() {
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring cmd = L"\"" + std::wstring(exe) + L"\"";
    if (g_customData) cmd += L" --dados \"" + g_dataDir + L"\"";
    return cmd;
}

bool StartsWithWindows() {
    wchar_t buf[1024];
    DWORD size = sizeof(buf);
    return RegGetValueW(HKEY_CURRENT_USER, kRunKey, L"Mimo", RRF_RT_REG_SZ, nullptr, buf, &size) == ERROR_SUCCESS;
}

void SetStartsWithWindows(bool on) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS) return;
    if (on) {
        std::wstring cmd = StartupCommand();
        RegSetValueExW(key, L"Mimo", 0, REG_SZ, reinterpret_cast<const BYTE*>(cmd.c_str()), static_cast<DWORD>((cmd.size() + 1) * sizeof(wchar_t)));
    } else {
        RegDeleteValueW(key, L"Mimo");
    }
    RegCloseKey(key);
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

void RunCommon(UINT cmd, Widget* w) {
    if (cmd >= kAddBase && cmd < kAddBase + WidgetTypes().size()) {
        AddWidget(WidgetTypes()[cmd - kAddBase].key);
        return;
    }
    switch (cmd) {
    case kCmdMove: SetLocked(!g_locked); break;
    case kCmdEditConfig: OpenConfig(); break;
    case kCmdExit: PostQuitMessage(0); break;
    case kCmdDuplicate:
        if (w) AddWidget(w->type, w);
        break;
    case kCmdRemove:
        if (w) PostMessageW(g_host, kMsgRemove, reinterpret_cast<WPARAM>(w->hwnd), 0);
        break;
    case kCmdHide: SetHidden(!g_hidden); break;
    case kCmdStartup: SetStartsWithWindows(!StartsWithWindows()); break;
    case kCmdFolder: ShellExecuteW(nullptr, L"open", g_dataDir.c_str(), nullptr, nullptr, SW_SHOWNORMAL); break;
    case kCmdAbout: ShellExecuteW(nullptr, L"open", kProjectUrl, nullptr, nullptr, SW_SHOWNORMAL); break;
    case kCmdReload: Reload(); break;
    }
}

HMENU AddMenu() {
    HMENU sub = CreatePopupMenu();
    const auto& types = WidgetTypes();
    for (size_t i = 0; i < types.size(); i++) AppendMenuW(sub, MF_STRING, kAddBase + static_cast<UINT>(i), T(types[i].pt, types[i].en));
    return sub;
}

std::vector<std::wstring> ThemeNames() {
    std::vector<std::wstring> names;
    for (const auto& t : BuiltinThemes()) names.push_back(t.name);
    for (const auto& section : g_ini.Sections())
        if (Lower(section).rfind(L"tema:", 0) == 0) names.push_back(Lower(section.substr(5)));
    return names;
}

HMENU ThemeMenu(const std::wstring& current) {
    HMENU sub = CreatePopupMenu();
    auto names = ThemeNames();
    for (size_t i = 0; i < names.size() && i < 100; i++)
        AppendMenuW(sub, MF_STRING | (names[i] == current ? MF_CHECKED : 0), kThemeBase + static_cast<UINT>(i), Capitalize(names[i]).c_str());
    return sub;
}

void ApplyAppearance(Widget& w) {
    ReadAppearance(w);
    w.ReleaseResources();
    Present(w);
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
    ApplyAppearance(w);
    return true;
}

void AppendAppearance(HMENU menu, Widget& w) {
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(ThemeMenu(w.theme.name)), T(L"Tema", L"Theme"));
    HMENU size = CreatePopupMenu();
    int scale = static_cast<int>(std::lround(w.scale * 100));
    for (size_t i = 0; i < std::size(kSizes); i++)
        AppendMenuW(size, MF_STRING | (scale == kSizes[i] ? MF_CHECKED : 0), kSizeBase + static_cast<UINT>(i), Format(L"%d%%", kSizes[i]).c_str());
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(size), T(L"Tamanho", L"Size"));
    HMENU opacity = CreatePopupMenu();
    int alpha = static_cast<int>(std::lround(w.opacity * 100));
    for (size_t i = 0; i < std::size(kOpacities); i++)
        AppendMenuW(opacity, MF_STRING | (alpha == kOpacities[i] ? MF_CHECKED : 0), kOpacityBase + static_cast<UINT>(i),
                    Format(L"%d%%", kOpacities[i]).c_str());
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(opacity), T(L"Opacidade", L"Opacity"));
}

void ShowWidgetMenu(Widget& w) {
    HMENU menu = CreatePopupMenu();
    int before = GetMenuItemCount(menu);
    w.Menu(menu);
    if (GetMenuItemCount(menu) > before) AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendAppearance(menu, w);
    AppendMenuW(menu, MF_STRING, kCmdDuplicate, T(L"Duplicar", L"Duplicate"));
    AppendMenuW(menu, MF_STRING, kCmdRemove, T(L"Remover este widget…", L"Remove this widget…"));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(AddMenu()), T(L"Adicionar widget", L"Add widget"));
    AppendMenuW(menu, MF_STRING | (g_locked ? 0 : MF_CHECKED), kCmdMove, T(L"Mover widgets", L"Move widgets"));
    AppendMenuW(menu, MF_STRING, kCmdEditConfig, T(L"Editar configuração", L"Edit settings"));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kCmdExit, T(L"Sair", L"Quit"));
    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(w.hwnd);
    UINT cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY, pt.x, pt.y, 0, w.hwnd, nullptr);
    DestroyMenu(menu);
    if (!cmd) return;
    if (cmd >= kWidgetCommand) {
        if (w.Command(cmd)) app::Redraw(w);
    } else if (!RunAppearance(w, cmd)) {
        RunCommon(cmd, &w);
    }
}

LRESULT CALLBACK WidgetProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    Widget* w = FromHwnd(h);
    if (!w) return DefWindowProcW(h, msg, wp, lp);
    if (g_taskbarCreated && msg == g_taskbarCreated) {
        PinToDesktop(h);
        Present(*w);
        return 0;
    }
    float px = w->Px();
    float mx = GET_X_LPARAM(lp) / px, my = GET_Y_LPARAM(lp) / px;
    switch (msg) {
    case WM_WINDOWPOSCHANGING: {
        auto* pos = reinterpret_cast<WINDOWPOS*>(lp);
        pos->hwndInsertAfter = HWND_BOTTOM;
        pos->flags &= ~SWP_NOZORDER;
        return 0;
    }
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_NCHITTEST: {
        LRESULT r = DefWindowProcW(h, msg, wp, lp);
        return r == HTCLIENT && !g_locked ? HTCAPTION : r;
    }
    case WM_EXITSIZEMOVE: {
        RECT rc;
        GetWindowRect(h, &rc);
        w->x = rc.left;
        w->y = rc.top;
        g_ini.Set(w->id, L"X", std::to_wstring(w->x));
        g_ini.Set(w->id, L"Y", std::to_wstring(w->y));
        WriteConfig();
        return 0;
    }
    case WM_NCRBUTTONUP: ShowWidgetMenu(*w); return 0;
    case WM_RBUTTONUP:
        w->Mouse(msg, mx, my);
        ShowWidgetMenu(*w);
        return 0;
    case WM_MOUSEMOVE:
        if (!w->tracking) {
            TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, h, 0};
            TrackMouseEvent(&tme);
            w->tracking = true;
        }
        w->Mouse(msg, mx, my);
        return 0;
    case WM_LBUTTONDOWN:
        SetCapture(h);
        w->Mouse(msg, mx, my);
        return 0;
    case WM_LBUTTONUP:
        ReleaseCapture();
        w->Mouse(msg, mx, my);
        return 0;
    case WM_MOUSELEAVE:
        w->tracking = false;
        w->MouseLeave();
        return 0;
    case WM_DROPFILES: {
        auto drop = reinterpret_cast<HDROP>(wp);
        std::vector<std::wstring> paths;
        UINT count = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
        for (UINT i = 0; i < count; i++) {
            UINT len = DragQueryFileW(drop, i, nullptr, 0);
            std::wstring path(len, L'\0');
            DragQueryFileW(drop, i, path.data(), len + 1);
            paths.push_back(path);
        }
        DragFinish(drop);
        w->Drop(paths);
        app::Redraw(*w);
        return 0;
    }
    case WM_TIMER:
        if (wp == kTimerUpdate) {
            w->Tick();
            Present(*w);
            Schedule(*w);
        }
        return 0;
    case WM_TIMECHANGE:
        Present(*w);
        Schedule(*w);
        return 0;
    case WM_DPICHANGED:
        w->dpi = HIWORD(wp);
        Present(*w);
        return 0;
    case WM_DISPLAYCHANGE: Present(*w); return 0;
    case WM_CLOSE: return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

void ShowTrayMenu() {
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(AddMenu()), T(L"Adicionar widget", L"Add widget"));
    AppendMenuW(menu, MF_STRING | (g_hidden ? MF_CHECKED : 0), kCmdHide, T(L"Ocultar widgets", L"Hide widgets"));
    AppendMenuW(menu, MF_STRING | (g_locked ? 0 : MF_CHECKED), kCmdMove, T(L"Mover widgets", L"Move widgets"));
    HMENU themes = CreatePopupMenu();
    auto names = ThemeNames();
    std::wstring current = Lower(g_ini.Get(L"Geral", L"Tema", L"rosa"));
    for (size_t i = 0; i < names.size() && i < 100; i++)
        AppendMenuW(themes, MF_STRING | (names[i] == current ? MF_CHECKED : 0), kAllThemeBase + static_cast<UINT>(i), Capitalize(names[i]).c_str());
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(themes), T(L"Tema de todos", L"Theme for all"));
    AppendMenuW(menu, MF_STRING | (StartsWithWindows() ? MF_CHECKED : 0), kCmdStartup, T(L"Iniciar com o Windows", L"Start with Windows"));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kCmdEditConfig, T(L"Editar configuração", L"Edit settings"));
    AppendMenuW(menu, MF_STRING, kCmdFolder, T(L"Abrir pasta dos dados", L"Open data folder"));
    AppendMenuW(menu, MF_STRING, kCmdReload, T(L"Recarregar", L"Reload"));
    AppendMenuW(menu, MF_STRING, kCmdAbout, T(L"Sobre o Mimo", L"About Mimo"));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kCmdExit, T(L"Sair", L"Quit"));
    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(g_host);
    UINT cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY, pt.x, pt.y, 0, g_host, nullptr);
    DestroyMenu(menu);
    PostMessageW(g_host, WM_NULL, 0, 0);
    if (cmd >= kAllThemeBase && cmd < kAllThemeBase + 100) {
        if (cmd - kAllThemeBase < names.size()) SetThemeForAll(names[cmd - kAllThemeBase]);
    } else if (cmd) {
        RunCommon(cmd, nullptr);
    }
}

void AddTrayIcon() {
    if (!g_ini.Flag(L"Geral", L"Bandeja", true)) return;
    g_tray.cbSize = sizeof(g_tray);
    g_tray.hWnd = g_host;
    g_tray.uID = 1;
    g_tray.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_tray.uCallbackMessage = kMsgTray;
    g_tray.hIcon = g_icon;
    wcscpy_s(g_tray.szTip, L"Mimo");
    Shell_NotifyIconW(NIM_ADD, &g_tray);
}

void RemoveWidget(HWND hwnd) {
    auto it = std::find_if(g_widgets.begin(), g_widgets.end(), [&](const auto& w) { return w->hwnd == hwnd; });
    if (it == g_widgets.end()) return;
    Widget& w = **it;
    std::wstring question = T(L"Remover este widget? O que estiver escrito nele vai para a Lixeira.",
                              L"Remove this widget? Anything written in it goes to the Recycle Bin.");
    if (MessageBoxW(nullptr, question.c_str(), L"Mimo", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2 | MB_TOPMOST) != IDYES) return;
    CloseEditor(EditResult::Cancel);
    std::wstring files;
    for (const wchar_t* suffix : {L"tarefas.txt", L"nota.txt", L"frases.txt"}) {
        std::wstring path = app::DataPath(w, suffix);
        if (FileExists(path)) files += path + L'\0';
    }
    if (!files.empty()) {
        files += L'\0';
        SHFILEOPSTRUCTW op{};
        op.wFunc = FO_DELETE;
        op.pFrom = files.c_str();
        op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
        SHFileOperationW(&op);
    }
    g_ini.RemoveSection(w.id);
    WriteConfig();
    g_widgets.erase(it);
}

LRESULT CALLBACK HostProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (g_taskbarCreated && msg == g_taskbarCreated) {
        AddTrayIcon();
        return 0;
    }
    switch (msg) {
    case kMsgTray:
        if (lp == WM_LBUTTONUP || lp == WM_RBUTTONUP) ShowTrayMenu();
        return 0;
    case kMsgRemove: RemoveWidget(reinterpret_cast<HWND>(wp)); return 0;
    case WM_TIMER:
        if (wp == kTimerReload) {
            KillTimer(h, kTimerReload);
            FILETIME now = ConfigTime();
            if (CompareFileTime(&now, &g_configTime) != 0) Reload();
        }
        return 0;
    case WM_POWERBROADCAST:
        if (wp == PBT_APMRESUMEAUTOMATIC || wp == PBT_APMRESUMESUSPEND) {
            RefreshAll();
        } else if (wp == PBT_POWERSETTINGCHANGE) {
            auto* ps = reinterpret_cast<POWERBROADCAST_SETTING*>(lp);
            if (IsEqualGUID(ps->PowerSetting, GUID_CONSOLE_DISPLAY_STATE)) {
                bool on = *reinterpret_cast<const DWORD*>(ps->Data) != 0;
                if (on != g_displayOn) {
                    g_displayOn = on;
                    if (on) RefreshAll();
                    else
                        for (auto& w : g_widgets) KillTimer(w->hwnd, kTimerUpdate);
                }
            }
        }
        return TRUE;
    case WM_ENDSESSION:
        if (wp) {
            CloseEditor(EditResult::Commit);
            WriteConfig();
        }
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

void Place(Widget& w, int index) {
    std::wstring sx = g_ini.Get(w.id, L"X"), sy = g_ini.Get(w.id, L"Y");
    if (!sx.empty() && !sy.empty()) {
        w.x = _wtoi(sx.c_str());
        w.y = _wtoi(sy.c_str());
        return;
    }
    RECT work = WorkAreaAt({0, 0});
    float px = GetDpiForSystem() / 96.f * w.scale;
    D2D1_SIZE_F size = w.Size();
    w.x = work.right - 48 - static_cast<int>(size.width * px) - (index / 3) * 360;
    w.y = work.top + 48 + (index % 3) * 300;
}

void DestroyWidgets() {
    CloseEditor(EditResult::Commit);
    g_widgets.clear();
}

Widget* CreateFromSection(const std::wstring& section, int index) {
    const WidgetType* type = FindWidgetType(g_ini.Get(section, L"Tipo"));
    if (!type) return nullptr;
    std::unique_ptr<Widget> w = type->make();
    w->id = section;
    w->type = type->key;
    ReadAppearance(*w);
    w->Load(g_ini);
    Place(*w, index);
    w->hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kWidgetClass, section.c_str(), WS_POPUP, w->x,
                              w->y, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), w.get());
    w->dpi = GetDpiForWindow(w->hwnd);
    PinToDesktop(w->hwnd);
    if (w->AcceptsFiles()) DragAcceptFiles(w->hwnd, TRUE);
    ChangeWindowMessageFilterEx(w->hwnd, g_taskbarCreated, MSGFLT_ALLOW, nullptr);
    g_widgets.push_back(std::move(w));
    return g_widgets.back().get();
}

void Show(Widget& w) {
    Present(w);
    if (!g_hidden) ShowWindow(w.hwnd, SW_SHOWNOACTIVATE);
    Schedule(w);
}

void SetHidden(bool hidden) {
    g_hidden = hidden;
    for (auto& w : g_widgets) {
        if (hidden) {
            KillTimer(w->hwnd, kTimerUpdate);
            ShowWindow(w->hwnd, SW_HIDE);
        } else {
            Show(*w);
        }
    }
}

Widget* AddWidget(const std::wstring& type, const Widget* from) {
    std::wstring id;
    for (int n = 1; id.empty() || g_ini.Has(id); n++) id = n == 1 ? type : type + L"-" + std::to_wstring(n);
    if (from) {
        for (const auto& [key, value] : g_ini.Entries(from->id)) g_ini.Set(id, key, value);
        g_ini.Set(id, L"X", std::to_wstring(from->x + 32));
        g_ini.Set(id, L"Y", std::to_wstring(from->y + 32));
        for (const wchar_t* suffix : {L"tarefas.txt", L"nota.txt", L"frases.txt"}) {
            std::wstring src = app::DataPath(*from, suffix);
            if (FileExists(src)) CopyFileW(src.c_str(), (g_dataDir + L"\\" + id + L"." + suffix).c_str(), TRUE);
        }
    } else {
        g_ini.Set(id, L"Tipo", type);
        POINT cursor;
        GetCursorPos(&cursor);
        RECT work = WorkAreaAt(cursor);
        g_ini.Set(id, L"X", std::to_wstring((work.left + work.right) / 2 - 150));
        g_ini.Set(id, L"Y", std::to_wstring((work.top + work.bottom) / 2 - 150));
    }
    Widget* w = CreateFromSection(id, static_cast<int>(g_widgets.size()));
    if (!w) return nullptr;
    if (g_hidden) SetHidden(false);
    Show(*w);
    WriteConfig();
    return w;
}

void LoadWidgets() {
    DestroyWidgets();
    int index = 0;
    for (const auto& section : g_ini.Sections())
        if (CreateFromSection(section, index)) index++;
    for (int i = 0; !g_dumpDir.empty() && i < g_dumpWait; i++) {
        Sleep(1000);
        for (auto& w : g_widgets) w->Tick();
    }
    for (auto& w : g_widgets) {
        if (g_dumpDir.empty()) Show(*w);
        else Present(*w);
    }
}

void ReadSettings() {
    g_ini.Load(g_configPath);
    g_configTime = ConfigTime();
    SetLanguage(g_ini.Get(L"Geral", L"Idioma", L"auto"));
    g_locked = g_ini.Flag(L"Geral", L"Travado", true);
}

void Reload() {
    CloseEditor(EditResult::Commit);
    ReadSettings();
    LoadWidgets();
}

void WatchConfig() {
    HANDLE change = FindFirstChangeNotificationW(g_dataDir.c_str(), FALSE, FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_FILE_NAME);
    MSG msg;
    for (;;) {
        DWORD r = MsgWaitForMultipleObjects(change != INVALID_HANDLE_VALUE ? 1 : 0, &change, FALSE, INFINITE, QS_ALLINPUT);
        if (r == WAIT_OBJECT_0 && change != INVALID_HANDLE_VALUE) {
            FindNextChangeNotification(change);
            FILETIME now = ConfigTime();
            if (CompareFileTime(&now, &g_configTime) != 0) SetTimer(g_host, kTimerReload, 400, nullptr);
            continue;
        }
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                if (change != INVALID_HANDLE_VALUE) FindCloseChangeNotification(change);
                return;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
}

std::wstring KnownFolder(REFKNOWNFOLDERID id) {
    PWSTR path = nullptr;
    std::wstring out;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &path))) out = path;
    CoTaskMemFree(path);
    return out;
}

void ResolvePaths(int argc, wchar_t** argv) {
    wchar_t buf[MAX_PATH];
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    g_exeDir = buf;
    g_exeDir = g_exeDir.substr(0, g_exeDir.find_last_of(L'\\'));
    for (int i = 1; i + 1 < argc; i++) {
        if (!wcscmp(argv[i], L"--dados") || !wcscmp(argv[i], L"--data")) {
            g_dataDir = argv[i + 1];
            g_customData = true;
        }
        if (!wcscmp(argv[i], L"--png")) g_dumpDir = argv[i + 1];
        if (!wcscmp(argv[i], L"--esperar") || !wcscmp(argv[i], L"--wait")) g_dumpWait = _wtoi(argv[i + 1]);
    }
    if (g_dataDir.empty()) g_dataDir = FileExists(g_exeDir + L"\\mimo.ini") ? g_exeDir : KnownFolder(FOLDERID_RoamingAppData) + L"\\Mimo";
    SHCreateDirectoryExW(nullptr, g_dataDir.c_str(), nullptr);
    g_configPath = g_dataDir + L"\\mimo.ini";
    if (!FileExists(g_configPath)) WriteTextAtomic(g_configPath, kDefaultConfig);
}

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

std::wstring DataPath(const Widget& w, const wchar_t* suffix) { return g_dataDir + L"\\" + w.id + L"." + suffix; }

void Redraw(Widget& w) {
    Present(w);
    Schedule(w);
}

}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    ResolvePaths(argc, argv);
    LocalFree(argv);

    HANDLE mutex = nullptr;
    if (g_dumpDir.empty()) {
        mutex = CreateMutexW(nullptr, TRUE, L"Local\\Mimo");
        if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    }

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    PROCESS_POWER_THROTTLING_STATE throttling = {PROCESS_POWER_THROTTLING_CURRENT_VERSION,
                                                 PROCESS_POWER_THROTTLING_EXECUTION_SPEED,
                                                 PROCESS_POWER_THROTTLING_EXECUTION_SPEED};
    SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &throttling, sizeof(throttling));
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    ReadSettings();
    if (!InitGraphics({g_exeDir + L"\\fontes", g_dataDir + L"\\fontes"})) {
        MessageBoxW(nullptr, T(L"Não foi possível iniciar os gráficos.", L"Could not start graphics."), L"Mimo", MB_ICONERROR);
        return 1;
    }
    g_taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WidgetProc;
    wc.hInstance = instance;
    wc.lpszClassName = kWidgetClass;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassExW(&wc);
    WNDCLASSEXW hc{};
    hc.cbSize = sizeof(hc);
    hc.lpfnWndProc = HostProc;
    hc.hInstance = instance;
    hc.lpszClassName = kHostClass;
    RegisterClassExW(&hc);
    g_host = CreateWindowExW(WS_EX_TOOLWINDOW, kHostClass, L"Mimo", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, instance, nullptr);
    RegisterPowerSettingNotification(g_host, &GUID_CONSOLE_DISPLAY_STATE, DEVICE_NOTIFY_WINDOW_HANDLE);
    ChangeWindowMessageFilterEx(g_host, g_taskbarCreated, MSGFLT_ALLOW, nullptr);

    LoadWidgets();
    if (!g_dumpDir.empty()) {
        DestroyWidgets();
        return 0;
    }
    g_icon = MakeAppIcon(GetSystemMetrics(SM_CXSMICON));
    AddTrayIcon();
    SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));

    WatchConfig();
    DestroyWidgets();
    if (g_tray.hWnd) Shell_NotifyIconW(NIM_DELETE, &g_tray);
    if (mutex) ReleaseMutex(mutex);
    return 0;
}
