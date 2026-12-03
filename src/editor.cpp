// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "app.h"

#include <shobjidl.h>

#include <cmath>

namespace {

constexpr wchar_t kEditorClass[] = L"MimoEditor";
constexpr UINT kMsgCommit = WM_APP + 1;

struct EditorState {
    HWND host = nullptr, edit = nullptr;
    Widget* owner = nullptr;
    EditDone done;
    bool multiline = false;
    bool closing = false;
    HBRUSH brush = nullptr;
    HFONT font = nullptr;
    COLORREF ink = 0, paper = 0;
    WNDPROC original = nullptr;
};
EditorState g_editor;

COLORREF ToColorRef(const D2D1_COLOR_F& c) {
    return RGB(std::lround(c.r * 255), std::lround(c.g * 255), std::lround(c.b * 255));
}

D2D1_COLOR_F Over(const D2D1_COLOR_F& top, const D2D1_COLOR_F& bottom) {
    return Mix({bottom.r, bottom.g, bottom.b, 1.f}, {top.r, top.g, top.b, 1.f}, top.a);
}

LRESULT CALLBACK EditProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    bool ctrl = GetKeyState(VK_CONTROL) < 0;
    switch (msg) {
    case WM_KEYDOWN:
        if (wp == VK_RETURN && (!g_editor.multiline || ctrl)) {
            CloseEditor(EditResult::Commit);
            return 0;
        }
        if (wp == VK_ESCAPE) {
            CloseEditor(EditResult::Cancel);
            return 0;
        }
        if (wp == VK_TAB && !g_editor.multiline) {
            CloseEditor(EditResult::Next);
            return 0;
        }
        if (wp == 'A' && ctrl) {
            SendMessageW(h, EM_SETSEL, 0, -1);
            return 0;
        }
        break;
    case WM_CHAR:
        if (wp == 27 || wp == 1 || (wp == L'\t' && !g_editor.multiline)) return 0;
        if ((wp == L'\r' || wp == 10) && (!g_editor.multiline || ctrl)) return 0;
        break;
    case WM_KILLFOCUS:
        if (g_editor.host) PostMessageW(g_editor.host, kMsgCommit, 0, 0);
        break;
    }
    return CallWindowProcW(g_editor.original, h, msg, wp, lp);
}

LRESULT CALLBACK HostProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CTLCOLOREDIT: {
        HDC dc = reinterpret_cast<HDC>(wp);
        SetTextColor(dc, g_editor.ink);
        SetBkColor(dc, g_editor.paper);
        return reinterpret_cast<LRESULT>(g_editor.brush);
    }
    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(h, &rc);
        FillRect(reinterpret_cast<HDC>(wp), &rc, g_editor.brush);
        return 1;
    }
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) PostMessageW(h, kMsgCommit, 0, 0);
        break;
    case kMsgCommit:
        if (g_editor.edit && GetFocus() != g_editor.edit) CloseEditor(EditResult::Commit);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

void Register() {
    static bool done = false;
    if (done) return;
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = HostProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = kEditorClass;
    wc.hCursor = LoadCursorW(nullptr, IDC_IBEAM);
    RegisterClassExW(&wc);
    done = true;
}

void Focus(HWND h) {
    if (SetForegroundWindow(h) && GetForegroundWindow() == h) return;
    HWND fg = GetForegroundWindow();
    DWORD fgThread = fg ? GetWindowThreadProcessId(fg, nullptr) : 0, self = GetCurrentThreadId();
    if (fgThread && fgThread != self) AttachThreadInput(fgThread, self, TRUE);
    BringWindowToTop(h);
    SetForegroundWindow(h);
    SetActiveWindow(h);
    if (fgThread && fgThread != self) AttachThreadInput(fgThread, self, FALSE);
}

std::wstring Normalize(std::wstring s) {
    std::wstring out;
    for (wchar_t ch : s)
        if (ch != L'\r') out += ch;
    return out;
}

}

void OpenEditor(Widget& w, const D2D1_RECT_F& rect, const std::wstring& text, bool multiline, float fontSize, EditDone done) {
    CloseEditor(EditResult::Commit);
    Register();
    float px = w.Px();
    RECT wr;
    GetWindowRect(w.hwnd, &wr);
    int x = wr.left + static_cast<int>(std::lround(rect.left * px));
    int y = wr.top + static_cast<int>(std::lround(rect.top * px));
    int width = static_cast<int>(std::lround((rect.right - rect.left) * px));
    int height = static_cast<int>(std::lround((rect.bottom - rect.top) * px));

    D2D1_COLOR_F base = w.theme.text.r + w.theme.text.g + w.theme.text.b > 1.5f ? D2D1::ColorF(0x1E1E24) : D2D1::ColorF(0xFFFFFF);
    D2D1_COLOR_F paper = Over(w.theme.surface, Over(w.theme.bg, base));
    g_editor.owner = &w;
    g_editor.done = std::move(done);
    g_editor.multiline = multiline;
    g_editor.ink = ToColorRef(w.theme.text);
    g_editor.paper = ToColorRef(paper);
    if (g_editor.brush) DeleteObject(g_editor.brush);
    g_editor.brush = CreateSolidBrush(g_editor.paper);
    if (g_editor.font) DeleteObject(g_editor.font);
    g_editor.font = CreateFontW(-static_cast<int>(std::lround(fontSize * px)), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                                OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, w.theme.font.c_str());

    g_editor.host = CreateWindowExW(WS_EX_TOOLWINDOW, kEditorClass, L"", WS_POPUP, x, y, width, height, w.hwnd, nullptr,
                                    GetModuleHandleW(nullptr), nullptr);
    int pad = static_cast<int>(std::lround(4 * px));
    DWORD style = WS_CHILD | WS_VISIBLE | (multiline ? ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN : ES_AUTOHSCROLL);
    std::wstring shown;
    for (wchar_t ch : text) {
        if (ch == L'\n') shown += L'\r';
        shown += ch;
    }
    g_editor.edit = CreateWindowExW(0, L"EDIT", shown.c_str(), style, pad, multiline ? pad : (height - static_cast<int>(std::lround(fontSize * px * 1.4f))) / 2,
                                    width - pad * 2, height - pad * 2, g_editor.host, nullptr, GetModuleHandleW(nullptr), nullptr);
    SendMessageW(g_editor.edit, WM_SETFONT, reinterpret_cast<WPARAM>(g_editor.font), TRUE);
    SendMessageW(g_editor.edit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
    SendMessageW(g_editor.edit, EM_SETLIMITTEXT, multiline ? 8000 : 300, 0);
    g_editor.original = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(g_editor.edit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(EditProc)));
    int radius = static_cast<int>(std::lround(10 * px));
    SetWindowRgn(g_editor.host, CreateRoundRectRgn(0, 0, width + 1, height + 1, radius, radius), FALSE);
    ShowWindow(g_editor.host, SW_SHOW);
    Focus(g_editor.host);
    SetFocus(g_editor.edit);
    SendMessageW(g_editor.edit, EM_SETSEL, multiline ? static_cast<WPARAM>(-1) : 0, -1);
}

void CloseEditor(EditResult result) {
    if (!g_editor.host || g_editor.closing) return;
    g_editor.closing = true;
    int len = GetWindowTextLengthW(g_editor.edit);
    std::wstring text(static_cast<size_t>(len), L'\0');
    if (len) GetWindowTextW(g_editor.edit, text.data(), len + 1);
    HWND host = g_editor.host;
    EditDone done = std::move(g_editor.done);
    g_editor.host = nullptr;
    g_editor.edit = nullptr;
    g_editor.owner = nullptr;
    g_editor.done = nullptr;
    DestroyWindow(host);
    g_editor.closing = false;
    if (done) done(result, Normalize(text));
}

bool Editing(const Widget& w) { return g_editor.owner == &w; }

bool CopyToClipboard(HWND owner, const std::wstring& text) {
    if (!OpenClipboard(owner)) return false;
    EmptyClipboard();
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (mem) {
        memcpy(GlobalLock(mem), text.c_str(), bytes);
        GlobalUnlock(mem);
        SetClipboardData(CF_UNICODETEXT, mem);
    }
    CloseClipboard();
    return mem != nullptr;
}

std::wstring PickPath(HWND owner, bool folder, const wchar_t* filterName, const wchar_t* filterSpec) {
    IFileOpenDialog* dialog = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return {};
    DWORD options = 0;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_FORCEFILESYSTEM | (folder ? FOS_PICKFOLDERS : 0));
    if (!folder && filterName && filterSpec) {
        COMDLG_FILTERSPEC spec[] = {{filterName, filterSpec}, {T(L"Todos os arquivos", L"All files"), L"*.*"}};
        dialog->SetFileTypes(2, spec);
    }
    std::wstring result;
    if (SUCCEEDED(dialog->Show(owner))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item))) {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) result = path;
            CoTaskMemFree(path);
            item->Release();
        }
    }
    dialog->Release();
    return result;
}
