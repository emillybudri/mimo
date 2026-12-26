// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#pragma once

#ifdef __APPLE__
#include "mac/win.h"
#else

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

#include <windows.h>
#include <windowsx.h>
#include <d2d1.h>
#include <dwrite_3.h>
#include <wincodec.h>
#endif

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

template <class T> void SafeRelease(T*& p) {
    if (p) {
        p->Release();
        p = nullptr;
    }
}

std::string ToUtf8(const std::wstring& s);
std::wstring FromUtf8(const std::string& s);
bool ReadText(const std::wstring& path, std::wstring& out);
bool WriteTextAtomic(const std::wstring& path, const std::wstring& text);
bool FileExists(const std::wstring& path);
std::wstring Trim(const std::wstring& s);
std::wstring Lower(std::wstring s);
std::vector<std::wstring> Split(const std::wstring& s, wchar_t sep);
std::vector<std::wstring> Lines(const std::wstring& text);
std::wstring Format(const wchar_t* fmt, ...);
std::wstring Capitalize(std::wstring s);

SYSTEMTIME Now();
DWORD MsToNextSecond();
DWORD MsToNextMinute();
DWORD MsToMidnight();
std::wstring FormatDate(const SYSTEMTIME& st, const wchar_t* pattern);

void SetLanguage(const std::wstring& code);
bool Portuguese();
const wchar_t* T(const wchar_t* pt, const wchar_t* en);
const wchar_t* LocaleName();

class Ini {
public:
    bool Load(const std::wstring& path);
    bool Save(const std::wstring& path) const;
    bool Has(const std::wstring& section) const;
    std::wstring Get(const std::wstring& section, const std::wstring& key, const std::wstring& fallback = L"") const;
    double Number(const std::wstring& section, const std::wstring& key, double fallback) const;
    bool Flag(const std::wstring& section, const std::wstring& key, bool fallback) const;
    void Set(const std::wstring& section, const std::wstring& key, const std::wstring& value);
    void Remove(const std::wstring& section, const std::wstring& key);
    void RemoveSection(const std::wstring& section);
    std::vector<std::wstring> Sections() const;
    std::vector<std::pair<std::wstring, std::wstring>> Entries(const std::wstring& section) const;

private:
    struct Line {
        std::wstring key, value, raw;
    };
    struct Section {
        std::wstring name;
        std::vector<Line> lines;
    };
    Section* Find(const std::wstring& name);
    const Section* Find(const std::wstring& name) const;
    std::vector<Section> sections_;
};

struct Theme {
    std::wstring name;
    D2D1_COLOR_F bg, surface, text, muted, accent;
    float radius = 20.f;
    std::wstring font = L"Segoe UI";
    bool shadow = false;
    bool blur = false;  // macOS only
};

bool ParseColor(const std::wstring& s, D2D1_COLOR_F& out);
D2D1_COLOR_F WithAlpha(D2D1_COLOR_F c, float a);
D2D1_COLOR_F Mix(D2D1_COLOR_F a, D2D1_COLOR_F b, float t);
const std::vector<Theme>& BuiltinThemes();
Theme ResolveTheme(const Ini& ini, const std::wstring& section);

bool InitGraphics(const std::vector<std::wstring>& fontDirs);
ID2D1Factory* D2D();
IDWriteFactory5* DWrite();

enum class Align { Left, Center, Right };

struct TextStyle {
    float size = 14.f;
    DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL;
    Align align = Align::Left;
    bool middle = false;
    bool wrap = false;
    bool italic = false;
};

D2D1_SIZE_F MeasureText(const Theme& theme, const std::wstring& s, const TextStyle& st, float maxWidth = 4096.f);

class Canvas {
public:
    Canvas(ID2D1RenderTarget* target, const Theme& theme);
    ~Canvas();
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;

    ID2D1RenderTarget* rt;
    const Theme& theme;

    ID2D1SolidColorBrush* Brush(const D2D1_COLOR_F& c);
    void Panel(float w, float h);
    void FillRound(const D2D1_RECT_F& r, float radius, const D2D1_COLOR_F& c);
    void StrokeRound(const D2D1_RECT_F& r, float radius, const D2D1_COLOR_F& c, float width);
    void FillCircle(float cx, float cy, float r, const D2D1_COLOR_F& c);
    void StrokeCircle(float cx, float cy, float r, const D2D1_COLOR_F& c, float width);
    void Line(float x1, float y1, float x2, float y2, const D2D1_COLOR_F& c, float width);
    void Text(const std::wstring& s, const D2D1_RECT_F& r, const TextStyle& st, const D2D1_COLOR_F& c);
    D2D1_SIZE_F Measure(const std::wstring& s, const TextStyle& st, float maxWidth = 4096.f);

private:
    ID2D1SolidColorBrush* brush_ = nullptr;
    ID2D1StrokeStyle* round_ = nullptr;
};

class Widget {
public:
    virtual ~Widget();

    std::wstring id, type;
    HWND hwnd = nullptr;
    UINT dpi = 96;
    int x = 0, y = 0;
    float scale = 1.f, opacity = 1.f;
    bool tracking = false;
    Theme theme;
    ID2D1DCRenderTarget* rt = nullptr;
    HDC memDC = nullptr;

    float Px() const { return dpi / 96.f * scale; }

    virtual void Load(const Ini& ini) { (void)ini; }
    virtual D2D1_SIZE_F Size() = 0;
    virtual void Draw(Canvas& c) = 0;
    virtual DWORD NextUpdate() { return INFINITE; }
    virtual void Tick() {}
    virtual void Mouse(UINT msg, float mx, float my) { (void)msg, (void)mx, (void)my; }
    virtual void MouseLeave() {}
    virtual void Menu(HMENU menu) { (void)menu; }
    virtual bool Command(UINT cmd) { (void)cmd; return false; }
    virtual void ReleaseResources() {}
    virtual bool AcceptsFiles() const { return false; }
    virtual void Drop(const std::vector<std::wstring>& paths) { (void)paths; }
};

constexpr UINT kWidgetCommand = 2000;

struct WidgetType {
    const wchar_t* key;
    const wchar_t* alias;
    const wchar_t* pt;
    const wchar_t* en;
    std::unique_ptr<Widget> (*make)();
};

const std::vector<WidgetType>& WidgetTypes();
const WidgetType* FindWidgetType(const std::wstring& key);

enum class EditResult { Commit, Cancel, Next };
using EditDone = std::function<void(EditResult, const std::wstring&)>;

void OpenEditor(Widget& w, const D2D1_RECT_F& rect, const std::wstring& text, bool multiline, float fontSize, EditDone done);
void CloseEditor(EditResult result);
bool Editing(const Widget& w);
bool CopyToClipboard(HWND owner, const std::wstring& text);
std::wstring PickPath(HWND owner, bool folder, const wchar_t* filterName = nullptr, const wchar_t* filterSpec = nullptr);

namespace app {
bool Locked();
const Ini& Config();
void SetOption(Widget& w, const std::wstring& key, const std::wstring& value, bool save = true);
void RemoveOption(Widget& w, const std::wstring& key, bool save = true);
void SaveConfig();
std::wstring DataPath(const Widget& w, const wchar_t* suffix);
void Redraw(Widget& w);
}
