// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "../app.h"

#include <algorithm>

namespace {

constexpr float kP = 18.f, kHeader = 58.f, kMaxHeight = 640.f;

enum : UINT { kEdit = kWidgetCommand, kCopy, kRename, kClear };

class Note final : public Widget {
public:
    void Load(const Ini& ini) override {
        width_ = std::clamp(static_cast<float>(ini.Number(id, L"Largura", 300)), 200.f, 900.f);
        minHeight_ = std::clamp(static_cast<float>(ini.Number(id, L"Altura", 150)), 100.f, kMaxHeight);
        title_ = ini.Get(id, L"Titulo", T(L"Nota", L"Note"));
        text_.clear();
        ReadText(app::DataPath(*this, L"nota.txt"), text_);
        while (!text_.empty() && (text_.back() == L'\n' || text_.back() == L'\r')) text_.pop_back();
        std::wstring clean;
        for (wchar_t ch : text_)
            if (ch != L'\r') clean += ch;
        text_ = clean;
    }

    D2D1_SIZE_F Size() override {
        float body = MeasureText(theme, text_, BodyStyle(), BodyWidth()).height;
        if (editingBody_) body = std::max(body + 40.f, 160.f);
        return {width_, std::clamp(kHeader + body + kP, minHeight_, kMaxHeight)};
    }

    void Draw(Canvas& c) override {
        D2D1_SIZE_F size = Size();
        c.Panel(size.width, size.height);
        c.FillRound(D2D1::RectF(kP, 15, kP + 30, 45), 9, c.theme.surface);
        for (int i = 0; i < 3; i++) {
            float y = 24.f + i * 6.f;
            c.Line(kP + 8, y, kP + (i == 2 ? 17.f : 22.f), y, c.theme.accent, 2.f);
        }
        TextStyle title;
        title.size = 16.f;
        title.weight = DWRITE_FONT_WEIGHT_SEMI_BOLD;
        title.middle = true;
        if (!editingTitle_) c.Text(title_, D2D1::RectF(kP + 42, 15, width_ - kP, 45), title, c.theme.text);
        if (editingBody_) return;
        D2D1_RECT_F body = D2D1::RectF(kP, kHeader, kP + BodyWidth(), size.height - kP + 4);
        if (text_.empty()) {
            TextStyle hint = BodyStyle();
            c.Text(T(L"Clique para escrever…", L"Click to write…"), body, hint, WithAlpha(c.theme.muted, 0.8f));
        } else {
            c.Text(text_, body, BodyStyle(), c.theme.text);
        }
    }

    void Mouse(UINT msg, float, float my) override {
        if (msg == WM_LBUTTONDOWN) pressedTitle_ = my < kHeader - 6;
        if (msg != WM_LBUTTONUP) return;
        if (pressedTitle_ && my < kHeader - 6) EditTitle();
        else if (!pressedTitle_ && my >= kHeader - 6) EditBody();
    }

    void Menu(HMENU m) override {
        AppendMenuW(m, MF_STRING, kEdit, T(L"Editar nota", L"Edit note"));
        AppendMenuW(m, MF_STRING | (text_.empty() ? MF_GRAYED : 0), kCopy, T(L"Copiar texto", L"Copy text"));
        AppendMenuW(m, MF_STRING, kRename, T(L"Renomear", L"Rename"));
        AppendMenuW(m, MF_STRING | (text_.empty() ? MF_GRAYED : 0), kClear, T(L"Apagar texto…", L"Clear text…"));
    }

    bool Command(UINT cmd) override {
        switch (cmd) {
        case kEdit: EditBody(); return false;
        case kCopy: CopyToClipboard(hwnd, text_); return false;
        case kRename: EditTitle(); return false;
        case kClear:
            if (MessageBoxW(hwnd, T(L"Apagar o texto desta nota?", L"Clear this note?"), title_.c_str(),
                            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
                text_.clear();
                Save();
            }
            return true;
        }
        return false;
    }

private:
    static TextStyle BodyStyle() {
        TextStyle st;
        st.size = 14.f;
        st.wrap = true;
        return st;
    }

    float BodyWidth() const { return width_ - kP * 2; }

    void Save() { WriteTextAtomic(app::DataPath(*this, L"nota.txt"), text_); }

    void EditBody() {
        editingTitle_ = false;
        editingBody_ = true;
        app::Redraw(*this);
        float height = Size().height;
        OpenEditor(*this, D2D1::RectF(kP - 6, kHeader - 6, width_ - kP + 6, height - kP + 6), text_, true, 14.f,
                   [this](EditResult result, const std::wstring& text) {
                       editingBody_ = false;
                       if (result != EditResult::Cancel) {
                           text_ = text;
                           while (!text_.empty() && text_.back() == L'\n') text_.pop_back();
                           Save();
                       }
                       app::Redraw(*this);
                   });
    }

    void EditTitle() {
        editingTitle_ = true;
        app::Redraw(*this);
        OpenEditor(*this, D2D1::RectF(kP + 36, 15, width_ - kP, 45), title_, false, 16.f,
                   [this](EditResult result, const std::wstring& text) {
                       editingTitle_ = false;
                       std::wstring t = Trim(text);
                       if (result != EditResult::Cancel && !t.empty() && t != title_) {
                           title_ = t;
                           app::SetOption(*this, L"Titulo", title_);
                       }
                       app::Redraw(*this);
                   });
    }

    std::wstring title_, text_;
    float width_ = 300.f, minHeight_ = 150.f;
    bool editingTitle_ = false, editingBody_ = false, pressedTitle_ = false;
};

}

std::unique_ptr<Widget> MakeNote() { return std::make_unique<Note>(); }
