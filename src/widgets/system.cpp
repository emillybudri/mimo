// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "../app.h"

#include <algorithm>

namespace {

constexpr float kW = 270.f, kP = 18.f, kRow = 48.f;

enum : UINT { kToggleCpu = kWidgetCommand, kToggleMemory, kToggleDisk, kToggleBattery, kInterval = kWidgetCommand + 10 };

const int kIntervals[] = {1, 2, 5, 10};

#ifdef __APPLE__
constexpr wchar_t kDrive[] = L"/";
constexpr double kDiskGb = 1e9;  // as in Finder
#else
constexpr wchar_t kDrive[] = L"C:\\";
constexpr double kDiskGb = 1073741824.0;
#endif

ULONGLONG ToUll(const FILETIME& ft) { return (static_cast<ULONGLONG>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime; }

std::wstring Decimal(double v) {
    std::wstring s = Format(L"%.1f", v);
    if (Portuguese())
        for (auto& ch : s)
            if (ch == L'.') ch = L',';
    return s;
}

struct Row {
    std::wstring label, value;
    float fraction;
};

class SystemMonitor final : public Widget {
public:
    void Load(const Ini& ini) override {
        std::wstring items = Lower(ini.Get(id, L"Itens", L"cpu,memoria,disco,bateria"));
        cpu_ = memory_ = disk_ = battery_ = false;
        for (const auto& item : Split(items, L',')) {
            if (item == L"cpu") cpu_ = true;
            else if (item == L"memoria" || item == L"memory" || item == L"ram") memory_ = true;
            else if (item == L"disco" || item == L"disk") disk_ = true;
            else if (item == L"bateria" || item == L"battery") battery_ = true;
        }
        drive_ = ini.Get(id, L"Disco", kDrive);
        if (drive_.size() == 2 && drive_[1] == L':') drive_ += L'\\';
        interval_ = std::clamp(static_cast<int>(ini.Number(id, L"Intervalo", 2)), 1, 60);
        Sample();
    }

    D2D1_SIZE_F Size() override { return {kW, kP + kRow * static_cast<float>(std::max<size_t>(rows_.size(), 1)) + 4.f}; }

    void Draw(Canvas& c) override {
        D2D1_SIZE_F size = Size();
        c.Panel(size.width, size.height);
        TextStyle label;
        label.size = 13.f;
        label.weight = DWRITE_FONT_WEIGHT_SEMI_BOLD;
        TextStyle value;
        value.size = 13.f;
        value.align = Align::Right;
        if (rows_.empty()) {
            label.middle = true;
            c.Text(T(L"Nada para mostrar", L"Nothing to show"), D2D1::RectF(kP, 0, kW - kP, size.height), label, c.theme.muted);
            return;
        }
        for (size_t i = 0; i < rows_.size(); i++) {
            const Row& r = rows_[i];
            float y = kP + kRow * static_cast<float>(i);
            c.Text(r.label, D2D1::RectF(kP, y, kW / 2, y + 20), label, c.theme.text);
            c.Text(r.value, D2D1::RectF(kW / 2 - 40, y, kW - kP, y + 20), value, c.theme.muted);
            D2D1_RECT_F track = D2D1::RectF(kP, y + 26, kW - kP, y + 34);
            c.FillRound(track, 4, c.theme.surface);
            float f = std::clamp(r.fraction, 0.f, 1.f);
            if (f > 0.f) c.FillRound(D2D1::RectF(kP, y + 26, kP + std::max(8.f, (kW - kP * 2) * f), y + 34), 4, c.theme.accent);
        }
    }

    DWORD NextUpdate() override { return static_cast<DWORD>(interval_) * 1000u; }

    void Tick() override { Sample(); }

    void Menu(HMENU m) override {
        AppendMenuW(m, MF_STRING | (cpu_ ? MF_CHECKED : 0), kToggleCpu, L"CPU");
        AppendMenuW(m, MF_STRING | (memory_ ? MF_CHECKED : 0), kToggleMemory, T(L"Memória", L"Memory"));
        AppendMenuW(m, MF_STRING | (disk_ ? MF_CHECKED : 0), kToggleDisk, T(L"Disco", L"Disk"));
        AppendMenuW(m, MF_STRING | (battery_ ? MF_CHECKED : 0), kToggleBattery, T(L"Bateria", L"Battery"));
        HMENU sub = CreatePopupMenu();
        for (int i = 0; i < 4; i++)
            AppendMenuW(sub, MF_STRING | (interval_ == kIntervals[i] ? MF_CHECKED : 0), kInterval + i,
                        Format(T(L"A cada %d s", L"Every %d s"), kIntervals[i]).c_str());
        AppendMenuW(m, MF_POPUP, reinterpret_cast<UINT_PTR>(sub), T(L"Atualizar", L"Refresh"));
    }

    bool Command(UINT cmd) override {
        if (cmd >= kInterval && cmd < kInterval + 4) {
            interval_ = kIntervals[cmd - kInterval];
            app::SetOption(*this, L"Intervalo", std::to_wstring(interval_));
            return true;
        }
        bool* flags[] = {&cpu_, &memory_, &disk_, &battery_};
        if (cmd < kToggleCpu || cmd > kToggleBattery) return false;
        bool& flag = *flags[cmd - kToggleCpu];
        flag = !flag;
        std::wstring items;
        const wchar_t* names[] = {L"cpu", L"memoria", L"disco", L"bateria"};
        for (int i = 0; i < 4; i++)
            if (*flags[i]) items += (items.empty() ? L"" : L",") + std::wstring(names[i]);
        app::SetOption(*this, L"Itens", items);
        Sample();
        return true;
    }

private:
    void Sample() {
        rows_.clear();
        if (cpu_) {
            FILETIME idle, kernel, user;
            float usage = 0.f;
            if (GetSystemTimes(&idle, &kernel, &user)) {
                ULONGLONG i = ToUll(idle), k = ToUll(kernel), u = ToUll(user);
                ULONGLONG total = (k - kernel_) + (u - user_);
                if (kernel_ && total) usage = 1.f - static_cast<float>(i - idle_) / static_cast<float>(total);
                idle_ = i;
                kernel_ = k;
                user_ = u;
            }
            rows_.push_back({L"CPU", Format(L"%d%%", static_cast<int>(usage * 100.f + 0.5f)), usage});
        }
        if (memory_) {
            MEMORYSTATUSEX ms{};
            ms.dwLength = sizeof(ms);
            GlobalMemoryStatusEx(&ms);
            double total = ms.ullTotalPhys / 1073741824.0, used = (ms.ullTotalPhys - ms.ullAvailPhys) / 1073741824.0;
            rows_.push_back({T(L"Memória", L"Memory"), Decimal(used) + T(L" de ", L" of ") + Decimal(total) + L" GB",
                             static_cast<float>(used / total)});
        }
        if (disk_) {
            ULARGE_INTEGER freeBytes;
            ULARGE_INTEGER totalBytes;
            freeBytes.QuadPart = 0;
            totalBytes.QuadPart = 0;
            if (GetDiskFreeSpaceExW(drive_.c_str(), nullptr, &totalBytes, &freeBytes) && totalBytes.QuadPart) {
                double total = totalBytes.QuadPart / kDiskGb;
                double free = freeBytes.QuadPart / kDiskGb;
#ifdef __APPLE__
                std::wstring name = drive_ == kDrive ? T(L"Disco", L"Disk") : drive_.substr(drive_.find_last_of(L'/') + 1);
#else
                std::wstring name = T(L"Disco ", L"Disk ") + drive_.substr(0, 2);
#endif
                rows_.push_back({name, Format(L"%.0f GB ", free) + T(L"livres", L"free"), static_cast<float>(1.0 - free / total)});
            }
        }
        if (battery_) {
            SYSTEM_POWER_STATUS ps{};
            if (GetSystemPowerStatus(&ps) && ps.BatteryFlag != 128 && ps.BatteryFlag != 255 && ps.BatteryLifePercent <= 100) {
                std::wstring value = Format(L"%d%%", ps.BatteryLifePercent);
                if (ps.ACLineStatus == 1) value += T(L" · carregando", L" · charging");
                rows_.push_back({T(L"Bateria", L"Battery"), value, ps.BatteryLifePercent / 100.f});
            }
        }
    }

    std::vector<Row> rows_;
    std::wstring drive_ = kDrive;
    int interval_ = 2;
    bool cpu_ = true, memory_ = true, disk_ = true, battery_ = true;
    ULONGLONG idle_ = 0, kernel_ = 0, user_ = 0;
};

}

std::unique_ptr<Widget> MakeSystemMonitor() { return std::make_unique<SystemMonitor>(); }
