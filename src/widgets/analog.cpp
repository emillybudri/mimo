// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "../app.h"

#include <cmath>

namespace {

enum : UINT { kSeconds = kWidgetCommand, kNumbers };

constexpr float kPi = 3.14159265f;

class AnalogClock final : public Widget {
public:
    void Load(const Ini& ini) override {
        seconds_ = ini.Flag(id, L"Segundos", false);
        numbers_ = ini.Flag(id, L"Numeros", false);
    }

    D2D1_SIZE_F Size() override { return {196.f, 196.f}; }

    void Draw(Canvas& c) override {
        const float cx = 98.f, cy = 98.f, r = 96.f;
        if (c.theme.bg.a > 0.f) c.FillCircle(cx, cy, r, c.theme.bg);
        for (int i = 0; i < 60; i++) {
            float a = i * kPi / 30.f;
            bool hour = i % 5 == 0;
            if (!hour && numbers_) continue;
            float outer = r - 12.f, inner = outer - (hour ? 10.f : 4.f);
            c.Line(cx + std::sin(a) * inner, cy - std::cos(a) * inner, cx + std::sin(a) * outer, cy - std::cos(a) * outer,
                   hour ? c.theme.text : c.theme.muted, hour ? 3.f : 1.4f);
        }
        if (numbers_) {
            TextStyle st;
            st.size = 15.f;
            st.weight = DWRITE_FONT_WEIGHT_SEMI_BOLD;
            st.align = Align::Center;
            st.middle = true;
            for (int h = 1; h <= 12; h++) {
                float a = h * kPi / 6.f, d = r - 40.f;
                float x = cx + std::sin(a) * d, y = cy - std::cos(a) * d;
                c.Text(std::to_wstring(h), D2D1::RectF(x - 14, y - 12, x + 14, y + 12), st, c.theme.muted);
            }
        }
        SYSTEMTIME st = Now();
        float sec = st.wSecond;
        float min = st.wMinute + (seconds_ ? sec / 60.f : 0.f);
        float hr = (st.wHour % 12) + min / 60.f;
        Hand(c, cx, cy, hr * kPi / 6.f, 46.f, 6.f, c.theme.text);
        Hand(c, cx, cy, min * kPi / 30.f, 68.f, 4.f, c.theme.text);
        if (seconds_) Hand(c, cx, cy, sec * kPi / 30.f, 74.f, 1.6f, c.theme.accent);
        c.FillCircle(cx, cy, 6.f, c.theme.accent);
    }

    DWORD NextUpdate() override { return seconds_ ? MsToNextSecond() : MsToNextMinute(); }

    void Menu(HMENU m) override {
        AppendMenuW(m, MF_STRING | (seconds_ ? MF_CHECKED : 0), kSeconds, T(L"Ponteiro dos segundos", L"Second hand"));
        AppendMenuW(m, MF_STRING | (numbers_ ? MF_CHECKED : 0), kNumbers, T(L"Mostrar números", L"Show numbers"));
    }

    bool Command(UINT cmd) override {
        if (cmd == kSeconds) {
            seconds_ = !seconds_;
            app::SetOption(*this, L"Segundos", seconds_ ? L"1" : L"0");
            return true;
        }
        if (cmd == kNumbers) {
            numbers_ = !numbers_;
            app::SetOption(*this, L"Numeros", numbers_ ? L"1" : L"0");
            return true;
        }
        return false;
    }

private:
    static void Hand(Canvas& c, float cx, float cy, float angle, float length, float width, const D2D1_COLOR_F& color) {
        float tail = length * 0.16f;
        c.Line(cx - std::sin(angle) * tail, cy + std::cos(angle) * tail, cx + std::sin(angle) * length,
               cy - std::cos(angle) * length, color, width);
    }

    bool seconds_ = false, numbers_ = false;
};

}

std::unique_ptr<Widget> MakeAnalogClock() { return std::make_unique<AnalogClock>(); }
