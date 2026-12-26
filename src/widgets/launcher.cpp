// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "../app.h"

#ifndef __APPLE__
#include <commctrl.h>
#include <commoncontrols.h>
#include <shellapi.h>
#endif

#include <algorithm>
#include <cwctype>

namespace {

constexpr float kP = 14.f, kCellW = 76.f, kCellH = 86.f;
constexpr int kMaxItems = 24;
#ifdef __APPLE__
constexpr wchar_t kSlash = L'/';
#else
constexpr wchar_t kSlash = L'\\';
const IID kImageList = {0x46EB5926, 0x582E, 0x4017, {0x9F, 0xDF, 0xE8, 0x99, 0x8D, 0xAA, 0x09, 0x50}};
#endif

enum : UINT { kOpen = kWidgetCommand, kRename, kRemove, kAddFile, kAddFolder, kAddSite, kColumns = kWidgetCommand + 20 };

struct Item {
    std::wstring name, target;
    ID2D1Bitmap* icon = nullptr;
    bool loaded = false;
};

bool IsUrl(const std::wstring& t) {
    std::wstring l = Lower(t);
    return l.rfind(L"http://", 0) == 0 || l.rfind(L"https://", 0) == 0 || l.rfind(L"mailto:", 0) == 0;
}

std::wstring NameFor(const std::wstring& target) {
    if (IsUrl(target)) {
        std::wstring host = target.substr(target.find(L':') + 1);
        while (!host.empty() && host[0] == L'/') host.erase(0, 1);
        host = host.substr(0, host.find(L'/'));
        if (host.rfind(L"www.", 0) == 0) host.erase(0, 4);
        return host;
    }
    std::wstring name = target;
    while (name.size() > 3 && name.back() == kSlash) name.pop_back();
    name = name.substr(name.find_last_of(kSlash) + 1);
    size_t dot = name.find_last_of(L'.');
    if (dot != std::wstring::npos && dot > 0) name = name.substr(0, dot);
    return name.empty() ? target : name;
}

#ifdef __APPLE__
ID2D1Bitmap* IconFor(ID2D1RenderTarget*, const std::wstring& path) { return mac::FileIcon(path); }
#else
HICON LargeIcon(const std::wstring& path) {
    SHFILEINFOW info{};
    if (!SHGetFileInfoW(path.c_str(), 0, &info, sizeof(info), SHGFI_SYSICONINDEX)) return nullptr;
    IImageList* list = nullptr;
    HICON icon = nullptr;
    if (SUCCEEDED(SHGetImageList(SHIL_EXTRALARGE, kImageList, reinterpret_cast<void**>(&list)))) {
        list->GetIcon(info.iIcon, ILD_TRANSPARENT, &icon);
        list->Release();
    }
    if (!icon && SHGetFileInfoW(path.c_str(), 0, &info, sizeof(info), SHGFI_ICON | SHGFI_LARGEICON)) icon = info.hIcon;
    return icon;
}

ID2D1Bitmap* IconBitmap(ID2D1RenderTarget* rt, HICON icon) {
    IWICImagingFactory* wic = nullptr;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)))) return nullptr;
    IWICBitmap* source = nullptr;
    IWICFormatConverter* converter = nullptr;
    ID2D1Bitmap* bitmap = nullptr;
    if (SUCCEEDED(wic->CreateBitmapFromHICON(icon, &source)) && SUCCEEDED(wic->CreateFormatConverter(&converter)) &&
        SUCCEEDED(converter->Initialize(source, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0,
                                        WICBitmapPaletteTypeCustom)))
        rt->CreateBitmapFromWicBitmap(converter, nullptr, &bitmap);
    SafeRelease(converter);
    SafeRelease(source);
    wic->Release();
    return bitmap;
}

ID2D1Bitmap* IconFor(ID2D1RenderTarget* rt, const std::wstring& path) {
    HICON icon = LargeIcon(path);
    if (!icon) return nullptr;
    ID2D1Bitmap* bitmap = IconBitmap(rt, icon);
    DestroyIcon(icon);
    return bitmap;
}
#endif

class Launcher final : public Widget {
public:
    ~Launcher() override { ReleaseResources(); }

    void Load(const Ini& ini) override {
        ReleaseResources();
        items_.clear();
        columns_ = std::clamp(static_cast<int>(ini.Number(id, L"Colunas", 4)), 1, 8);
        for (int i = 1; i <= kMaxItems; i++) {
            std::wstring v = ini.Get(id, L"Atalho" + std::to_wstring(i));
            if (v.empty()) continue;
            size_t bar = v.find(L'|');
            Item item;
            item.target = Trim(bar == std::wstring::npos ? v : v.substr(bar + 1));
            item.name = bar == std::wstring::npos ? NameFor(item.target) : Trim(v.substr(0, bar));
            if (!item.target.empty()) items_.push_back(item);
        }
    }

    D2D1_SIZE_F Size() override {
        int n = static_cast<int>(items_.size());
        int cols = n == 0 ? 3 : std::min(columns_, n);
        int rows = n == 0 ? 1 : (n + columns_ - 1) / columns_;
        return {kP * 2 + kCellW * static_cast<float>(cols), kP * 2 + kCellH * static_cast<float>(rows)};
    }

    void Draw(Canvas& c) override {
        D2D1_SIZE_F size = Size();
        c.Panel(size.width, size.height);
        if (items_.empty()) {
            TextStyle hint;
            hint.size = 13.f;
            hint.align = Align::Center;
            hint.middle = true;
            hint.wrap = true;
            c.Text(T(L"Arraste programas, pastas ou arquivos até aqui", L"Drop programs, folders or files here"),
                   D2D1::RectF(kP, kP, size.width - kP, size.height - kP), hint, c.theme.muted);
            return;
        }
        TextStyle label;
        label.size = 12.f;
        label.align = Align::Center;
        for (int i = 0; i < static_cast<int>(items_.size()); i++) {
            Item& item = items_[i];
            D2D1_RECT_F cell = Cell(i);
            if (i == hover_) c.FillRound(cell, 14, c.theme.surface);
            float cx = (cell.left + cell.right) / 2, top = cell.top + 10;
            if (!item.loaded) {
                item.loaded = true;
                if (!IsUrl(item.target)) item.icon = IconFor(c.rt, item.target);
            }
            if (item.icon) {
                c.rt->DrawBitmap(item.icon, D2D1::RectF(cx - 22, top, cx + 22, top + 44), 1.f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            } else {
                c.FillRound(D2D1::RectF(cx - 21, top + 1, cx + 21, top + 43), 12, c.theme.accent);
                TextStyle letter;
                letter.size = 20.f;
                letter.weight = DWRITE_FONT_WEIGHT_BOLD;
                letter.align = Align::Center;
                letter.middle = true;
                std::wstring first = item.name.empty() ? L"?" : std::wstring(1, static_cast<wchar_t>(std::towupper(item.name[0])));
                D2D1_COLOR_F ink = c.theme.bg.a > 0.5f ? c.theme.bg : D2D1::ColorF(0xFFFFFF);
                ink.a = 1.f;
                c.Text(first, D2D1::RectF(cx - 21, top + 1, cx + 21, top + 43), letter, ink);
            }
            c.Text(item.name, D2D1::RectF(cell.left + 4, top + 50, cell.right - 4, cell.bottom - 4), label, c.theme.text);
        }
    }

    void Mouse(UINT msg, float mx, float my) override {
        int hit = HitTest(mx, my);
        if (msg == WM_MOUSEMOVE && hit != hover_) {
            hover_ = hit;
            app::Redraw(*this);
        }
        if (msg == WM_LBUTTONDOWN) pressed_ = hit;
        if (msg == WM_LBUTTONUP && hit >= 0 && hit == pressed_) Open(hit);
        if (msg == WM_RBUTTONUP) menuItem_ = hit;
    }

    void MouseLeave() override {
        if (hover_ < 0) return;
        hover_ = -1;
        app::Redraw(*this);
    }

    void Menu(HMENU m) override {
        target_ = menuItem_;
        menuItem_ = -1;
        if (target_ >= 0) {
            AppendMenuW(m, MF_STRING, kOpen, T(L"Abrir", L"Open"));
            AppendMenuW(m, MF_STRING, kRename, T(L"Renomear", L"Rename"));
            AppendMenuW(m, MF_STRING, kRemove, T(L"Remover atalho", L"Remove shortcut"));
            AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        }
        UINT full = static_cast<int>(items_.size()) >= kMaxItems ? MF_GRAYED : 0;
        AppendMenuW(m, MF_STRING | full, kAddFile, T(L"Adicionar programa ou arquivo…", L"Add program or file…"));
        AppendMenuW(m, MF_STRING | full, kAddFolder, T(L"Adicionar pasta…", L"Add folder…"));
        AppendMenuW(m, MF_STRING | full, kAddSite, T(L"Adicionar site…", L"Add website…"));
        HMENU sub = CreatePopupMenu();
        for (int i = 1; i <= 8; i++)
            AppendMenuW(sub, MF_STRING | (columns_ == i ? MF_CHECKED : 0), kColumns + i, std::to_wstring(i).c_str());
        AppendMenuW(m, MF_POPUP, reinterpret_cast<UINT_PTR>(sub), T(L"Colunas", L"Columns"));
    }

    bool Command(UINT cmd) override {
        bool valid = target_ >= 0 && target_ < static_cast<int>(items_.size());
        if (cmd > kColumns && cmd <= kColumns + 8) {
            columns_ = static_cast<int>(cmd - kColumns);
            app::SetOption(*this, L"Colunas", std::to_wstring(columns_));
            return true;
        }
        switch (cmd) {
        case kOpen:
            if (valid) Open(target_);
            return false;
        case kRename:
            if (valid) Rename(target_);
            return false;
        case kRemove:
            if (!valid) return false;
            SafeRelease(items_[target_].icon);
            items_.erase(items_.begin() + target_);
            hover_ = -1;
            Save();
            return true;
        case kAddFile: Add(PickPath(hwnd, false)); return true;
        case kAddFolder: Add(PickPath(hwnd, true)); return true;
        case kAddSite: AddSite(); return false;
        }
        return false;
    }

    bool AcceptsFiles() const override { return true; }

    void Drop(const std::vector<std::wstring>& paths) override {
        for (const auto& p : paths) Add(p);
    }

    void ReleaseResources() override {
        for (auto& item : items_) {
            SafeRelease(item.icon);
            item.loaded = false;
        }
    }

private:
    D2D1_RECT_F Cell(int i) const {
        float x = kP + kCellW * static_cast<float>(i % columns_), y = kP + kCellH * static_cast<float>(i / columns_);
        return D2D1::RectF(x + 2, y + 2, x + kCellW - 2, y + kCellH - 2);
    }

    int HitTest(float mx, float my) const {
        for (int i = 0; i < static_cast<int>(items_.size()); i++) {
            D2D1_RECT_F r = Cell(i);
            if (mx >= r.left && mx < r.right && my >= r.top && my < r.bottom) return i;
        }
        return -1;
    }

    void Open(int i) {
        const std::wstring& t = items_[i].target;
#ifdef __APPLE__
        bool opened = mac::Open(t);
#else
        bool opened = reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, nullptr, t.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32;
#endif
        if (!opened)
            MessageBoxW(hwnd, (T(L"Não foi possível abrir:\n", L"Could not open:\n") + t).c_str(), L"Mimo", MB_ICONWARNING);
    }

    void Add(const std::wstring& target) {
        std::wstring t = Trim(target);
        if (t.empty() || static_cast<int>(items_.size()) >= kMaxItems) return;
        Item item;
        item.target = t;
        item.name = NameFor(t);
        items_.push_back(item);
        Save();
    }

    void AddSite() {
        D2D1_SIZE_F size = Size();
        OpenEditor(*this, D2D1::RectF(kP, size.height / 2 - 18, size.width - kP, size.height / 2 + 18), L"https://", false, 14.f,
                   [this](EditResult result, const std::wstring& text) {
                       std::wstring url = Trim(text);
                       if (result != EditResult::Cancel && url.size() > 8) {
                           if (!IsUrl(url)) url = L"https://" + url;
                           Add(url);
                       }
                       app::Redraw(*this);
                   });
    }

    void Rename(int i) {
        D2D1_RECT_F cell = Cell(i);
        OpenEditor(*this, D2D1::RectF(cell.left - 6, cell.bottom - 30, cell.right + 6, cell.bottom), items_[i].name, false, 12.f,
                   [this, i](EditResult result, const std::wstring& text) {
                       std::wstring name = Trim(text);
                       if (result != EditResult::Cancel && !name.empty() && i < static_cast<int>(items_.size())) {
                           items_[i].name = name;
                           Save();
                       }
                       app::Redraw(*this);
                   });
    }

    void Save() {
        for (int i = 1; i <= kMaxItems; i++) {
            std::wstring key = L"Atalho" + std::to_wstring(i);
            if (i <= static_cast<int>(items_.size())) app::SetOption(*this, key, items_[i - 1].name + L"|" + items_[i - 1].target, false);
            else app::RemoveOption(*this, key, false);
        }
        app::SaveConfig();
    }

    std::vector<Item> items_;
    int columns_ = 4, hover_ = -1, pressed_ = -1, menuItem_ = -1, target_ = -1;
};

}

std::unique_ptr<Widget> MakeLauncher() { return std::make_unique<Launcher>(); }
