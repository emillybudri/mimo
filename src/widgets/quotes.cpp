// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "../app.h"

#include <algorithm>
#ifndef __APPLE__
#include <shellapi.h>
#endif

namespace {

constexpr float kP = 20.f;

enum : UINT { kNext = kWidgetCommand, kEditFile, kReload, kEvery = kWidgetCommand + 10 };

const int kEveryMinutes[] = {0, 60, 15, -1};

const wchar_t kDefaultPt[] =
    L"Um passo de cada vez ainda é andar.\r\n"
    L"Feito é melhor que perfeito.\r\n"
    L"Respira. Você já resolveu coisas mais difíceis.\r\n"
    L"Beba água e alongue os ombros.\r\n"
    L"Pequenos hábitos, grandes mudanças.\r\n"
    L"Descansar também faz parte do trabalho.\r\n"
    L"Comece pelo mais fácil e ganhe embalo.\r\n";

const wchar_t kDefaultEn[] =
    L"One step at a time is still moving.\r\n"
    L"Done is better than perfect.\r\n"
    L"Breathe. You have solved harder things.\r\n"
    L"Drink some water and stretch your shoulders.\r\n"
    L"Small habits, big changes.\r\n"
    L"Resting is part of the work too.\r\n"
    L"Start with the easy part and build momentum.\r\n";

class Quotes final : public Widget {
public:
    void Load(const Ini& ini) override {
        width_ = std::clamp(static_cast<float>(ini.Number(id, L"Largura", 340)), 200.f, 900.f);
        every_ = static_cast<int>(ini.Number(id, L"Intervalo", 0));
        index_ = static_cast<int>(ini.Number(id, L"Indice", 0));
        ReadQuotes();
        Pick();
    }

    D2D1_SIZE_F Size() override {
        float h = MeasureText(theme, text_, BodyStyle(), width_ - kP * 2 - 26).height;
        if (!author_.empty()) h += 26.f;
        return {width_, std::max(84.f, h + kP * 2 + 6.f)};
    }

    void Draw(Canvas& c) override {
        D2D1_SIZE_F size = Size();
        c.Panel(size.width, size.height);
        TextStyle mark;
        mark.size = 44.f;
        mark.weight = DWRITE_FONT_WEIGHT_BOLD;
        c.Text(L"“", D2D1::RectF(kP - 4, 4, kP + 30, 60), mark, c.theme.accent);
        float textH = c.Measure(text_, BodyStyle(), width_ - kP * 2 - 26).height;
        c.Text(text_, D2D1::RectF(kP + 26, kP + 4, width_ - kP, kP + 4 + textH + 2), BodyStyle(), c.theme.text);
        if (!author_.empty()) {
            TextStyle by;
            by.size = 13.f;
            by.align = Align::Right;
            c.Text(L"— " + author_, D2D1::RectF(kP, kP + 10 + textH, width_ - kP, kP + 34 + textH), by, c.theme.muted);
        }
    }

    DWORD NextUpdate() override {
        if (every_ < 0) return INFINITE;
        if (every_ == 0) return MsToMidnight();
        return static_cast<DWORD>(every_) * 60000u;
    }

    void Tick() override {
        if (every_ > 0) index_++;
        Pick();
    }

    void Mouse(UINT msg, float, float) override {
        if (msg == WM_LBUTTONUP) Next();
    }

    void Menu(HMENU m) override {
        AppendMenuW(m, MF_STRING, kNext, T(L"Próxima frase", L"Next quote"));
        HMENU sub = CreatePopupMenu();
        const wchar_t* labels[] = {T(L"Uma por dia", L"One per day"), T(L"A cada hora", L"Every hour"),
                                   T(L"A cada 15 minutos", L"Every 15 minutes"), T(L"Só quando eu clicar", L"Only when I click")};
        for (int i = 0; i < 4; i++)
            AppendMenuW(sub, MF_STRING | (every_ == kEveryMinutes[i] ? MF_CHECKED : 0), kEvery + i, labels[i]);
        AppendMenuW(m, MF_POPUP, reinterpret_cast<UINT_PTR>(sub), T(L"Trocar a frase", L"Change quote"));
        AppendMenuW(m, MF_STRING, kEditFile, T(L"Editar as frases", L"Edit quotes"));
        AppendMenuW(m, MF_STRING, kReload, T(L"Recarregar as frases", L"Reload quotes"));
    }

    bool Command(UINT cmd) override {
        if (cmd == kNext) {
            Next();
            return false;
        }
        if (cmd == kEditFile) {
#ifdef __APPLE__
            mac::OpenInTextEditor(app::DataPath(*this, L"frases.txt"));
#else
            std::wstring args = L"\"" + app::DataPath(*this, L"frases.txt") + L"\"";
            ShellExecuteW(nullptr, L"open", L"notepad.exe", args.c_str(), nullptr, SW_SHOWNORMAL);
#endif
            return false;
        }
        if (cmd == kReload) {
            ReadQuotes();
            Pick();
            return true;
        }
        if (cmd >= kEvery && cmd < kEvery + 4) {
            every_ = kEveryMinutes[cmd - kEvery];
            app::SetOption(*this, L"Intervalo", std::to_wstring(every_));
            Pick();
            return true;
        }
        return false;
    }

private:
    static TextStyle BodyStyle() {
        TextStyle st;
        st.size = 16.f;
        st.wrap = true;
        st.italic = true;
        return st;
    }

    void ReadQuotes() {
        std::wstring path = app::DataPath(*this, L"frases.txt");
        std::wstring text;
        if (!ReadText(path, text)) {
            text = T(kDefaultPt, kDefaultEn);
            WriteTextAtomic(path, text);
        }
        quotes_.clear();
        for (const auto& line : Lines(text))
            if (!Trim(line).empty() && Trim(line)[0] != L'#') quotes_.push_back(Trim(line));
        if (quotes_.empty()) quotes_.push_back(T(L"Escreva suas frases no arquivo.", L"Write your quotes in the file."));
    }

    void Pick() {
        int n = static_cast<int>(quotes_.size());
        int i = every_ == 0 ? static_cast<int>(Seconds() / 86400) + index_ : index_;
        const std::wstring& q = quotes_[((i % n) + n) % n];
        size_t dash = q.rfind(L" — ");
        if (dash == std::wstring::npos) dash = q.rfind(L" - ");
        text_ = dash == std::wstring::npos ? q : Trim(q.substr(0, dash));
        author_ = dash == std::wstring::npos ? L"" : Trim(q.substr(dash + 3));
    }

    static long long Seconds() {
        FILETIME ft;
        SYSTEMTIME st = Now();
        SystemTimeToFileTime(&st, &ft);
        return static_cast<long long>((static_cast<ULONGLONG>(ft.dwHighDateTime) << 32 | ft.dwLowDateTime) / 10000000ull);
    }

    void Next() {
        index_++;
        app::SetOption(*this, L"Indice", std::to_wstring(index_));
        Pick();
        app::Redraw(*this);
    }

    std::vector<std::wstring> quotes_;
    std::wstring text_, author_;
    float width_ = 340.f;
    int every_ = 0, index_ = 0;
};

}

std::unique_ptr<Widget> MakeQuotes() { return std::make_unique<Quotes>(); }
