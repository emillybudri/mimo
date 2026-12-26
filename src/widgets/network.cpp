// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "../app.h"

#ifndef __APPLE__
#include <winsock2.h>
#include <ws2ipdef.h>
#include <iphlpapi.h>
#include <netioapi.h>
#endif

#include <algorithm>
#include <deque>

namespace {

constexpr float kW = 270.f, kH = 156.f, kP = 18.f;
constexpr size_t kHistory = 60;

std::wstring Speed(double bytesPerSecond) {
    std::wstring s;
    if (bytesPerSecond < 1000.0) s = Format(L"%.0f B/s", bytesPerSecond);
    else if (bytesPerSecond < 1000.0 * 1024.0) s = Format(bytesPerSecond < 10240.0 ? L"%.1f KB/s" : L"%.0f KB/s", bytesPerSecond / 1024.0);
    else s = Format(L"%.1f MB/s", bytesPerSecond / 1048576.0);
    if (Portuguese())
        for (auto& ch : s)
            if (ch == L'.') ch = L',';
    return s;
}

class Network final : public Widget {
public:
    void Load(const Ini& ini) override {
        interval_ = std::clamp(static_cast<int>(ini.Number(id, L"Intervalo", 1)), 1, 60);
        Read(lastIn_, lastOut_);
        lastTick_ = GetTickCount64();
    }

    D2D1_SIZE_F Size() override { return {kW, kH}; }

    void Draw(Canvas& c) override {
        c.Panel(kW, kH);
        TextStyle st;
        st.size = 17.f;
        st.weight = DWRITE_FONT_WEIGHT_SEMI_BOLD;
        double down = down_.empty() ? 0.0 : down_.back(), up = up_.empty() ? 0.0 : up_.back();
        c.Text(L"↓ " + Speed(down), D2D1::RectF(kP, 14, kW / 2 + 10, 40), st, c.theme.accent);
        st.align = Align::Right;
        c.Text(L"↑ " + Speed(up), D2D1::RectF(kW / 2, 14, kW - kP, 40), st, c.theme.muted);

        D2D1_RECT_F area = D2D1::RectF(kP, 52, kW - kP, kH - kP);
        c.FillRound(area, 10, c.theme.surface);
        double peak = 64.0 * 1024.0;
        for (double v : down_) peak = std::max(peak, v);
        for (double v : up_) peak = std::max(peak, v);
        float w = area.right - area.left - 12, h = area.bottom - area.top - 12;
        float step = w / static_cast<float>(kHistory - 1);
        float x0 = area.left + 6 + step * static_cast<float>(kHistory - down_.size());
        for (size_t i = 0; i < down_.size(); i++) {
            float bh = static_cast<float>(down_[i] / peak) * h;
            if (bh > 0.5f) c.Line(x0 + step * i, area.bottom - 6, x0 + step * i, area.bottom - 6 - bh, WithAlpha(c.theme.accent, 0.75f), 2.2f);
        }
        for (size_t i = 1; i < up_.size(); i++) {
            float y1 = area.bottom - 6 - static_cast<float>(up_[i - 1] / peak) * h;
            float y2 = area.bottom - 6 - static_cast<float>(up_[i] / peak) * h;
            c.Line(x0 + step * (i - 1), y1, x0 + step * i, y2, c.theme.muted, 1.6f);
        }
    }

    DWORD NextUpdate() override { return static_cast<DWORD>(interval_) * 1000u; }

    void Tick() override {
        ULONG64 in = 0, out = 0;
        if (!Read(in, out)) return;
        ULONGLONG now = GetTickCount64();
        double seconds = std::max(0.001, (now - lastTick_) / 1000.0);
        Push(down_, in >= lastIn_ ? (in - lastIn_) / seconds : 0.0);
        Push(up_, out >= lastOut_ ? (out - lastOut_) / seconds : 0.0);
        lastIn_ = in;
        lastOut_ = out;
        lastTick_ = now;
    }

private:
    static void Push(std::deque<double>& d, double v) {
        d.push_back(v);
        while (d.size() > kHistory) d.pop_front();
    }

    static bool Read(ULONG64& in, ULONG64& out) {
#ifdef __APPLE__
        return mac::NetworkBytes(in, out);
#else
        MIB_IF_TABLE2* table = nullptr;
        if (GetIfTable2(&table) != NO_ERROR) return false;
        in = out = 0;
        for (ULONG i = 0; i < table->NumEntries; i++) {
            const MIB_IF_ROW2& row = table->Table[i];
            if (!row.InterfaceAndOperStatusFlags.HardwareInterface || row.InterfaceAndOperStatusFlags.FilterInterface) continue;
            if (row.Type == IF_TYPE_SOFTWARE_LOOPBACK || row.OperStatus != IfOperStatusUp) continue;
            in += row.InOctets;
            out += row.OutOctets;
        }
        FreeMibTable(table);
        return true;
#endif
    }

    std::deque<double> down_, up_;
    ULONG64 lastIn_ = 0, lastOut_ = 0;
    ULONGLONG lastTick_ = 0;
    int interval_ = 1;
};

}

std::unique_ptr<Widget> MakeNetwork() { return std::make_unique<Network>(); }
