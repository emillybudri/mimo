// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "../app.h"

namespace {

constexpr float kW = 268.f, kP = 18.f, kGridTop = 78.f, kCellH = 30.f;

enum : UINT { kToday = kWidgetCommand };
enum Hit { None, Prev, Next, Title };

int DayOfWeek(int year, int month, int day) {
    SYSTEMTIME st = {};
    st.wYear = static_cast<WORD>(year);
    st.wMonth = static_cast<WORD>(month);
    st.wDay = static_cast<WORD>(day);
    FILETIME ft;
    SystemTimeToFileTime(&st, &ft);
    FileTimeToSystemTime(&ft, &st);
    return st.wDayOfWeek;
}

int DaysIn(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return month == 2 && leap ? 29 : days[month - 1];
}

class Calendar final : public Widget {
public:
    D2D1_SIZE_F Size() override { return {kW, kGridTop + kCellH * 6 + 12.f}; }

    void Draw(Canvas& c) override {
        D2D1_SIZE_F size = Size();
        c.Panel(size.width, size.height);
        SYSTEMTIME today = Now();
        int year = today.wYear, month = today.wMonth + offset_;
        while (month < 1) month += 12, year--;
        while (month > 12) month -= 12, year++;

        SYSTEMTIME first = {};
        first.wYear = static_cast<WORD>(year);
        first.wMonth = static_cast<WORD>(month);
        first.wDay = 1;
        TextStyle title;
        title.size = 17.f;
        title.weight = DWRITE_FONT_WEIGHT_BOLD;
        title.middle = true;
        c.Text(Capitalize(FormatDate(first, L"MMMM yyyy")), D2D1::RectF(kP, 12, kW - 80, 44), title,
               offset_ == 0 ? c.theme.text : c.theme.accent);

        for (int i = 0; i < 2; i++) {
            float x = ArrowX(i);
            if (hover_ == (i ? Next : Prev)) c.FillCircle(x, 28, 14, c.theme.surface);
            float d = i ? 3.f : -3.f;
            c.Line(x - d, 22, x + d, 28, c.theme.muted, 2.f);
            c.Line(x + d, 28, x - d, 34, c.theme.muted, 2.f);
        }

        int firstDay = FirstDayOfWeek();
        float cellW = (kW - kP * 2) / 7.f;
        TextStyle head;
        head.size = 12.f;
        head.weight = DWRITE_FONT_WEIGHT_SEMI_BOLD;
        head.align = Align::Center;
        head.middle = true;
        for (int i = 0; i < 7; i++) {
            int dow = (firstDay + i) % 7;
            c.Text(DayName(dow), D2D1::RectF(kP + i * cellW, 50, kP + (i + 1) * cellW, 70), head, c.theme.muted);
        }

        TextStyle num;
        num.size = 14.f;
        num.align = Align::Center;
        num.middle = true;
        int lead = (DayOfWeek(year, month, 1) - firstDay + 7) % 7;
        int days = DaysIn(year, month);
        int prevMonth = month == 1 ? 12 : month - 1, prevYear = month == 1 ? year - 1 : year;
        int prevDays = DaysIn(prevYear, prevMonth);
        for (int cell = 0; cell < 42; cell++) {
            int day = cell - lead + 1;
            bool inMonth = day >= 1 && day <= days;
            int shown = inMonth ? day : day < 1 ? prevDays + day : day - days;
            float x0 = kP + (cell % 7) * cellW, y0 = kGridTop + (cell / 7) * kCellH;
            D2D1_RECT_F r = D2D1::RectF(x0, y0, x0 + cellW, y0 + kCellH);
            bool isToday = inMonth && year == today.wYear && month == today.wMonth && day == today.wDay;
            if (isToday) {
                c.FillCircle(x0 + cellW / 2, y0 + kCellH / 2, 13.5f, c.theme.accent);
                num.weight = DWRITE_FONT_WEIGHT_BOLD;
                D2D1_COLOR_F ink = c.theme.bg.a > 0.5f ? c.theme.bg : D2D1::ColorF(0x1A1A1A);
                ink.a = 1.f;
                c.Text(std::to_wstring(shown), r, num, ink);
                num.weight = DWRITE_FONT_WEIGHT_NORMAL;
            } else {
                c.Text(std::to_wstring(shown), r, num, inMonth ? c.theme.text : WithAlpha(c.theme.muted, 0.55f));
            }
        }
    }

    DWORD NextUpdate() override { return MsToMidnight(); }

    void Mouse(UINT msg, float mx, float my) override {
        Hit hit = HitTest(mx, my);
        if (msg == WM_MOUSEMOVE && hit != hover_) {
            hover_ = hit;
            app::Redraw(*this);
        }
        if (msg == WM_LBUTTONUP && hit != None) {
            offset_ = hit == Prev ? offset_ - 1 : hit == Next ? offset_ + 1 : 0;
            app::Redraw(*this);
        }
    }

    void MouseLeave() override {
        if (hover_ == None) return;
        hover_ = None;
        app::Redraw(*this);
    }

    void Menu(HMENU m) override {
        AppendMenuW(m, MF_STRING | (offset_ ? 0 : MF_GRAYED), kToday, T(L"Voltar para hoje", L"Back to today"));
    }

    bool Command(UINT cmd) override {
        if (cmd != kToday) return false;
        offset_ = 0;
        return true;
    }

private:
    static float ArrowX(int i) { return kW - kP - 12.f - (i ? 0.f : 34.f); }

#ifdef __APPLE__
    static int FirstDayOfWeek() { return mac::FirstDayOfWeek(); }
    static std::wstring DayName(int sundayBased) { return mac::DayName(sundayBased); }
#else
    static int FirstDayOfWeek() {
        wchar_t buf[4] = {};
        GetLocaleInfoEx(LocaleName(), LOCALE_IFIRSTDAYOFWEEK, buf, 4);
        return (_wtoi(buf) + 1) % 7;
    }

    static std::wstring DayName(int sundayBased) {
        wchar_t buf[16] = {};
        LCTYPE type = LOCALE_SSHORTESTDAYNAME1 + static_cast<LCTYPE>(sundayBased == 0 ? 6 : sundayBased - 1);
        GetLocaleInfoEx(LocaleName(), type, buf, 16);
        return Capitalize(buf);
    }
#endif

    Hit HitTest(float mx, float my) const {
        if (my < 8 || my > 48) return None;
        for (int i = 0; i < 2; i++)
            if (mx > ArrowX(i) - 16 && mx < ArrowX(i) + 16) return i ? Next : Prev;
        return mx < kW - 80 ? Title : None;
    }

    int offset_ = 0;
    Hit hover_ = None;
};

}

std::unique_ptr<Widget> MakeCalendar() { return std::make_unique<Calendar>(); }
