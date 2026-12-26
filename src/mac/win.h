// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
// Windows names used by the shared code
#pragma once

#include <CoreGraphics/CoreGraphics.h>

#include <cstdint>
#include <cwchar>
#include <string>

using BYTE = uint8_t;
using WORD = uint16_t;
using DWORD = uint32_t;
using UINT = unsigned int;
using LONGLONG = long long;
using ULONGLONG = unsigned long long;
using ULONG64 = unsigned long long;
using UINT_PTR = uintptr_t;
using HWND = void*;   // NSWindow
using HMENU = void*;  // NSMenu
using HDC = void*;

constexpr DWORD INFINITE = 0xFFFFFFFF;

constexpr UINT WM_MOUSEMOVE = 0x0200, WM_LBUTTONDOWN = 0x0201, WM_LBUTTONUP = 0x0202, WM_RBUTTONUP = 0x0205;

constexpr UINT MF_STRING = 0, MF_GRAYED = 1, MF_CHECKED = 8, MF_POPUP = 0x10, MF_SEPARATOR = 0x800;
constexpr UINT MB_YESNO = 4, MB_ICONERROR = 0x10, MB_ICONQUESTION = 0x20, MB_ICONWARNING = 0x30, MB_DEFBUTTON2 = 0x100;
constexpr int IDOK = 1, IDYES = 6, IDNO = 7;

HMENU CreatePopupMenu();
void AppendMenuW(HMENU menu, UINT flags, UINT_PTR id, const wchar_t* text);
int MessageBoxW(HWND owner, const wchar_t* text, const wchar_t* title, UINT flags);

struct SYSTEMTIME {
    WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
};
struct FILETIME {
    DWORD dwLowDateTime, dwHighDateTime;
};

bool SystemTimeToFileTime(const SYSTEMTIME* st, FILETIME* ft);
bool FileTimeToSystemTime(const FILETIME* ft, SYSTEMTIME* st);
ULONGLONG GetTickCount64();

constexpr int LANG_PORTUGUESE = 0x16;
int GetUserDefaultUILanguage();
constexpr int PRIMARYLANGID(int lang) { return lang; }

inline int _wtoi(const wchar_t* s) { return static_cast<int>(wcstol(s, nullptr, 10)); }
inline double _wtof(const wchar_t* s) { return wcstod(s, nullptr); }

struct MEMORYSTATUSEX {
    DWORD dwLength;
    ULONGLONG ullTotalPhys, ullAvailPhys;
};
union ULARGE_INTEGER {
    ULONGLONG QuadPart;
};
struct SYSTEM_POWER_STATUS {
    BYTE ACLineStatus, BatteryFlag, BatteryLifePercent;
};

bool GetSystemTimes(FILETIME* idle, FILETIME* kernel, FILETIME* user);
bool GlobalMemoryStatusEx(MEMORYSTATUSEX* ms);
bool GetDiskFreeSpaceExW(const wchar_t* path, ULARGE_INTEGER* available, ULARGE_INTEGER* total, ULARGE_INTEGER* free);
bool GetSystemPowerStatus(SYSTEM_POWER_STATUS* ps);

struct D2D1_COLOR_F {
    float r, g, b, a;
};
struct D2D1_SIZE_F {
    float width, height;
};
struct D2D1_RECT_F {
    float left, top, right, bottom;
};

namespace D2D1 {
inline D2D1_RECT_F RectF(float left, float top, float right, float bottom) { return {left, top, right, bottom}; }
struct ColorF : D2D1_COLOR_F {
    ColorF(uint32_t rgb, float alpha = 1.f)
        : D2D1_COLOR_F{((rgb >> 16) & 0xFF) / 255.f, ((rgb >> 8) & 0xFF) / 255.f, (rgb & 0xFF) / 255.f, alpha} {}
};
}

enum DWRITE_FONT_WEIGHT { DWRITE_FONT_WEIGHT_NORMAL = 400, DWRITE_FONT_WEIGHT_SEMI_BOLD = 600, DWRITE_FONT_WEIGHT_BOLD = 700 };
enum D2D1_BITMAP_INTERPOLATION_MODE { D2D1_BITMAP_INTERPOLATION_MODE_LINEAR = 1 };

struct ID2D1Bitmap {
    CGImageRef image;
    D2D1_SIZE_F size;
    D2D1_SIZE_F GetSize() const { return size; }
    void Release() {
        CGImageRelease(image);
        delete this;
    }
};

struct ID2D1RenderTarget {
    CGContextRef cg;
    void DrawBitmap(ID2D1Bitmap* bitmap, const D2D1_RECT_F& r, float opacity, D2D1_BITMAP_INTERPOLATION_MODE mode);
};

struct ID2D1DCRenderTarget;
struct ID2D1SolidColorBrush;
struct ID2D1StrokeStyle;
struct ID2D1Factory;
struct IDWriteFactory5;

namespace mac {
int FirstDayOfWeek();
std::wstring DayName(int sundayBased);
bool NetworkBytes(ULONG64& in, ULONG64& out);
bool Open(const std::wstring& target);
bool OpenInTextEditor(const std::wstring& path);
ID2D1Bitmap* FileIcon(const std::wstring& path);
bool ImageSize(const std::wstring& path, float& w, float& h);
ID2D1Bitmap* LoadImage(const std::wstring& path, UINT w, UINT h, float px);
void FillRoundImage(ID2D1RenderTarget* rt, ID2D1Bitmap* bitmap, const D2D1_RECT_F& area, float radius, float x, float y);
}
