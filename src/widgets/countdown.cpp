// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "../app.h"

#include <algorithm>
#include <cmath>
#include <cwctype>

namespace {

constexpr float kW = 250.f, kH = 178.f, kP = 18.f;

enum : UINT { kEditTitle = kWidgetCommand, kEditDate };

bool ParseDate(const std::wstring& input, SYSTEMTIME& out, bool& hasTime) {
    std::vector<int> n;
    std::wstring digits;
    for (wchar_t ch : input + L" ") {
        if (std::iswdigit(ch)) {
            digits += ch;
        } else if (!digits.empty()) {
            n.push_back(_wtoi(digits.c_str()));
            digits.clear();
        }
    }
    if (n.size() < 3) return false;
    out = {};
    if (n[0] > 31) {
        out.wYear = static_cast<WORD>(n[0]);
        out.wMonth = static_cast<WORD>(n[1]);
        out.wDay = static_cast<WORD>(n[2]);
    } else {
        bool dayFirst = Portuguese() || n[1] > 12;
        out.wDay = static_cast<WORD>(dayFirst ? n[0] : n[1]);
        out.wMonth = static_cast<WORD>(dayFirst ? n[1] : n[0]);
        out.wYear = static_cast<WORD>(n[2] < 100 ? 2000 + n[2] : n[2]);
    }
    hasTime = n.size() >= 5;
    if (hasTime) {
        out.wHour = static_cast<WORD>(std::min(n[3], 23));
        out.wMinute = static_cast<WORD>(std::min(n[4], 59));
    }
    FILETIME ft;
    return out.wMonth >= 1 && out.wMonth <= 12 && out.wDay >= 1 && SystemTimeToFileTime(&out, &ft);
}

LONGLONG Seconds(const SYSTEMTIME& st) {
    FILETIME ft;
    SystemTimeToFileTime(&st, &ft);
    return static_cast<LONGLONG>((static_cast<ULONGLONG>(ft.dwHighDateTime) << 32 | ft.dwLowDateTime) / 10000000ull);
}

SYSTEMTIME DateOnly(SYSTEMTIME st) {
    st.wHour = st.wMinute = st.wSecond = st.wMilliseconds = 0;
    return st;
}

class Countdown final : public Widget {
public:
    void Load(const Ini& ini) override {
        title_ = ini.Get(id, L"Titulo", T(L"Férias", L"Vacation"));
        std::wstring date = ini.Get(id, L"Data"), time = ini.Get(id, L"Hora");
        valid_ = ParseDate(date + L" " + time, target_, hasTime_);
    }

    D2D1_SIZE_F Size() override { return {kW, kH}; }

    void Draw(Canvas& c) override {
        c.Panel(kW, kH);
        TextStyle title;
        title.size = 15.f;
        title.weight = DWRITE_FONT_WEIGHT_SEMI_BOLD;
        title.align = Align::Center;
        if (!(Editing(*this) && editingTitle_)) c.Text(title_, D2D1::RectF(kP, 16, kW - kP, 40), title, c.theme.text);

        TextStyle small;
        small.size = 13.f;
        small.align = Align::Center;
        small.middle = true;
        if (!valid_) {
            small.wrap = true;
            c.Text(T(L"Clique aqui para escolher a data", L"Click here to pick a date"), D2D1::RectF(kP, 50, kW - kP, kH - kP), small,
                   c.theme.muted);
            return;
        }
        if (Editing(*this) && !editingTitle_) return;

        Value v = Compute();
        TextStyle big;
        big.size = 62.f;
        big.weight = DWRITE_FONT_WEIGHT_BOLD;
        big.align = Align::Center;
        big.middle = true;
        if (v.number < 0) {
            big.size = 34.f;
            c.Text(v.unit, D2D1::RectF(0, 44, kW, 118), big, c.theme.accent);
        } else {
            c.Text(std::to_wstring(v.number), D2D1::RectF(0, 36, kW, 108), big, c.theme.accent);
            c.Text(v.unit, D2D1::RectF(kP, 104, kW - kP, 126), small, c.theme.text);
        }
        std::wstring when = Capitalize(FormatDate(target_, T(L"ddd, d 'de' MMM 'de' yyyy", L"ddd, MMM d, yyyy")));
        if (hasTime_) when += Format(L" · %02d:%02d", target_.wHour, target_.wMinute);
        c.Text(when, D2D1::RectF(kP, 136, kW - kP, 160), small, c.theme.muted);
    }

    DWORD NextUpdate() override {
        if (!valid_) return INFINITE;
        return hasTime_ ? MsToNextMinute() : MsToMidnight();
    }

    void Mouse(UINT msg, float, float my) override {
        if (msg == WM_LBUTTONDOWN) pressedTitle_ = my < 42;
        if (msg != WM_LBUTTONUP) return;
        if (pressedTitle_ && my < 42) EditTitle();
        else if (!pressedTitle_ && my >= 42) EditDate();
    }

    void Menu(HMENU m) override {
        AppendMenuW(m, MF_STRING, kEditTitle, T(L"Mudar o nome", L"Rename"));
        AppendMenuW(m, MF_STRING, kEditDate, T(L"Mudar a data", L"Change date"));
    }

    bool Command(UINT cmd) override {
        if (cmd == kEditTitle) EditTitle();
        if (cmd == kEditDate) EditDate();
        return false;
    }

private:
    struct Value {
        long long number;
        std::wstring unit;
    };

    Value Compute() const {
        SYSTEMTIME now = Now();
        long long days = (Seconds(DateOnly(target_)) - Seconds(DateOnly(now))) / 86400;
        if (hasTime_) {
            long long diff = Seconds(target_) - Seconds(now);
            if (diff > 0 && diff < 86400) {
                if (diff >= 3600) return {diff / 3600, diff / 3600 == 1 ? T(L"hora", L"hour") : T(L"horas", L"hours")};
                long long m = std::max(1ll, diff / 60);
                return {m, m == 1 ? T(L"minuto", L"minute") : T(L"minutos", L"minutes")};
            }
            if (diff <= 0 && days == 0) return {-1, T(L"Chegou!", L"It's here!")};
        }
        if (days == 0) return {-1, T(L"É hoje!", L"Today!")};
        if (days > 0) return {days, days == 1 ? T(L"dia", L"day") : T(L"dias", L"days")};
        long long ago = -days;
        return {ago, ago == 1 ? T(L"dia atrás", L"day ago") : T(L"dias atrás", L"days ago")};
    }

    void EditTitle() {
        editingTitle_ = true;
        app::Redraw(*this);
        OpenEditor(*this, D2D1::RectF(kP, 12, kW - kP, 44), title_, false, 15.f, [this](EditResult result, const std::wstring& text) {
            editingTitle_ = false;
            std::wstring t = Trim(text);
            if (result != EditResult::Cancel && !t.empty()) {
                title_ = t;
                app::SetOption(*this, L"Titulo", t);
            }
            app::Redraw(*this);
        });
    }

    void EditDate() {
        editingTitle_ = false;
        std::wstring current;
        if (valid_) {
            current = Portuguese() ? Format(L"%02d/%02d/%04d", target_.wDay, target_.wMonth, target_.wYear)
                                   : Format(L"%04d-%02d-%02d", target_.wYear, target_.wMonth, target_.wDay);
            if (hasTime_) current += Format(L" %02d:%02d", target_.wHour, target_.wMinute);
        } else {
            current = T(L"dd/mm/aaaa", L"yyyy-mm-dd");
        }
        app::Redraw(*this);
        OpenEditor(*this, D2D1::RectF(kP, 70, kW - kP, 104), current, false, 15.f, [this](EditResult result, const std::wstring& text) {
            SYSTEMTIME st;
            bool withTime = false;
            if (result != EditResult::Cancel && ParseDate(text, st, withTime)) {
                target_ = st;
                hasTime_ = withTime;
                valid_ = true;
                app::SetOption(*this, L"Data", Format(L"%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay));
                app::SetOption(*this, L"Hora", withTime ? Format(L"%02d:%02d", st.wHour, st.wMinute) : L"");
            }
            app::Redraw(*this);
        });
    }

    std::wstring title_;
    SYSTEMTIME target_ = {};
    bool valid_ = false, hasTime_ = false, editingTitle_ = false, pressedTitle_ = false;
};

}

std::unique_ptr<Widget> MakeCountdown() { return std::make_unique<Countdown>(); }
