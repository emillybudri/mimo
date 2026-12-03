// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "../app.h"

namespace {

enum : UINT { kSeconds = kWidgetCommand, kDate, kTwelve, kInline };

class Clock final : public Widget {
public:
    void Load(const Ini& ini) override {
        inline_ = Lower(ini.Get(id, L"Estilo", L"empilhado")) == L"linha";
        seconds_ = ini.Flag(id, L"Segundos", false);
        twelve_ = ini.Get(id, L"Formato", L"24") == L"12";
        date_ = ini.Flag(id, L"Data", true);
    }

    D2D1_SIZE_F Size() override {
        if (inline_) return {seconds_ ? 390.f : 320.f, date_ ? 132.f : 104.f};
        return {210.f, date_ ? 246.f : 214.f};
    }

    void Draw(Canvas& c) override {
        SYSTEMTIME st = Now();
        int hour = st.wHour;
        if (twelve_) hour = hour % 12 == 0 ? 12 : hour % 12;
        std::wstring hh = Format(L"%02d", hour), mm = Format(L"%02d", st.wMinute), ss = Format(L"%02d", st.wSecond);
        std::wstring suffix = twelve_ ? (st.wHour < 12 ? L"AM" : L"PM") : L"";
        std::wstring date = Capitalize(FormatDate(st, T(L"ddd, d 'de' MMMM", L"ddd, MMMM d")));
        D2D1_SIZE_F size = Size();
        c.Panel(size.width, size.height);

        TextStyle big;
        big.weight = DWRITE_FONT_WEIGHT_BOLD;
        big.middle = true;
        TextStyle small;
        small.size = 15.f;
        small.middle = true;

        if (inline_) {
            big.size = 68.f;
            std::wstring time = hh + L":" + mm + (seconds_ ? L":" + ss : L"");
            D2D1_SIZE_F m = c.Measure(time, big);
            c.Text(time, D2D1::RectF(26, 6, size.width, 98), big, c.theme.text);
            if (!suffix.empty()) {
                small.weight = DWRITE_FONT_WEIGHT_SEMI_BOLD;
                c.Text(suffix, D2D1::RectF(34 + m.width, 30, size.width, 60), small, c.theme.accent);
            }
            if (date_) {
                small.weight = DWRITE_FONT_WEIGHT_NORMAL;
                c.Text(date, D2D1::RectF(30, 90, size.width - 20, 118), small, c.theme.muted);
            }
            return;
        }

        big.size = 96.f;
        big.align = Align::Center;
        c.Text(hh, D2D1::RectF(0, 4, size.width, 112), big, c.theme.text);
        c.Text(mm, D2D1::RectF(0, 98, size.width, 206), big, c.theme.accent);
        if (seconds_) {
            small.align = Align::Right;
            small.weight = DWRITE_FONT_WEIGHT_SEMI_BOLD;
            c.Text(ss, D2D1::RectF(0, 176, size.width - 18, 200), small, c.theme.muted);
        }
        if (date_) {
            small.align = Align::Center;
            small.weight = DWRITE_FONT_WEIGHT_NORMAL;
            std::wstring line = suffix.empty() ? date : date + L"  ·  " + suffix;
            c.Text(line, D2D1::RectF(10, 204, size.width - 10, 232), small, c.theme.muted);
        }
    }

    DWORD NextUpdate() override { return seconds_ ? MsToNextSecond() : MsToNextMinute(); }

    void Menu(HMENU m) override {
        AppendMenuW(m, MF_STRING | (seconds_ ? MF_CHECKED : 0), kSeconds, T(L"Mostrar segundos", L"Show seconds"));
        AppendMenuW(m, MF_STRING | (date_ ? MF_CHECKED : 0), kDate, T(L"Mostrar data", L"Show date"));
        AppendMenuW(m, MF_STRING | (twelve_ ? MF_CHECKED : 0), kTwelve, T(L"Formato de 12 horas", L"12-hour format"));
        AppendMenuW(m, MF_STRING | (inline_ ? MF_CHECKED : 0), kInline, T(L"Em uma linha", L"Single line"));
    }

    bool Command(UINT cmd) override {
        switch (cmd) {
        case kSeconds:
            seconds_ = !seconds_;
            app::SetOption(*this, L"Segundos", seconds_ ? L"1" : L"0");
            return true;
        case kDate:
            date_ = !date_;
            app::SetOption(*this, L"Data", date_ ? L"1" : L"0");
            return true;
        case kTwelve:
            twelve_ = !twelve_;
            app::SetOption(*this, L"Formato", twelve_ ? L"12" : L"24");
            return true;
        case kInline:
            inline_ = !inline_;
            app::SetOption(*this, L"Estilo", inline_ ? L"linha" : L"empilhado");
            return true;
        }
        return false;
    }

private:
    bool inline_ = false, seconds_ = false, twelve_ = false, date_ = true;
};

}

std::unique_ptr<Widget> MakeClock() { return std::make_unique<Clock>(); }
