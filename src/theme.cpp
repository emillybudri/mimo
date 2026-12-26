// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "app.h"

#include <cwchar>

bool ParseColor(const std::wstring& input, D2D1_COLOR_F& out) {
    std::wstring s = Trim(input);
    if (s.empty()) return false;
    if (s[0] == L'#') {
        std::wstring hex = s.substr(1);
        if (hex.size() == 3) hex = {hex[0], hex[0], hex[1], hex[1], hex[2], hex[2]};
        if (hex.size() != 6 && hex.size() != 8) return false;
        wchar_t* end = nullptr;
        unsigned long v = wcstoul(hex.c_str(), &end, 16);
        if (*end) return false;
        if (hex.size() == 6) v = (v << 8) | 0xFF;
        out = {((v >> 24) & 0xFF) / 255.f, ((v >> 16) & 0xFF) / 255.f, ((v >> 8) & 0xFF) / 255.f, (v & 0xFF) / 255.f};
        return true;
    }
    auto parts = Split(s, L',');
    if (parts.size() != 3 && parts.size() != 4) return false;
    float c[4] = {0, 0, 0, 255};
    for (size_t i = 0; i < parts.size(); i++) c[i] = static_cast<float>(_wtof(parts[i].c_str()));
    out = {c[0] / 255.f, c[1] / 255.f, c[2] / 255.f, c[3] / 255.f};
    return true;
}

D2D1_COLOR_F WithAlpha(D2D1_COLOR_F c, float a) {
    c.a *= a;
    return c;
}

D2D1_COLOR_F Mix(D2D1_COLOR_F a, D2D1_COLOR_F b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t};
}

namespace {

Theme Make(const wchar_t* name, const wchar_t* bg, const wchar_t* surface, const wchar_t* text, const wchar_t* muted,
           const wchar_t* accent, float radius, bool shadow = false, bool blur = false) {
    Theme t;
    t.name = name;
    ParseColor(bg, t.bg);
    ParseColor(surface, t.surface);
    ParseColor(text, t.text);
    ParseColor(muted, t.muted);
    ParseColor(accent, t.accent);
    t.radius = radius;
    t.shadow = shadow;
    t.blur = blur;
    return t;
}

void Override(const Ini& ini, const std::wstring& section, Theme& t) {
    ParseColor(ini.Get(section, L"Fundo"), t.bg);
    ParseColor(ini.Get(section, L"Superficie"), t.surface);
    ParseColor(ini.Get(section, L"Texto"), t.text);
    ParseColor(ini.Get(section, L"Suave"), t.muted);
    ParseColor(ini.Get(section, L"Destaque"), t.accent);
    t.radius = static_cast<float>(ini.Number(section, L"Raio", t.radius));
    std::wstring font = ini.Get(section, L"Fonte");
    if (!font.empty()) t.font = font;
    t.shadow = ini.Flag(section, L"Sombra", t.shadow);
    t.blur = ini.Flag(section, L"Fosco", t.blur);
}

}

const std::vector<Theme>& BuiltinThemes() {
    static const std::vector<Theme> themes = {
        Make(L"rosa", L"#FCE4ECF2", L"#FFF5F8", L"#5A1030", L"#9C6B7B", L"#D6336C", 22),
        Make(L"papel", L"#F6F1E7F2", L"#FFFDF8", L"#3B3328", L"#8A7F70", L"#C0672E", 14),
        Make(L"menta", L"#DFF5ECF2", L"#F4FCF8", L"#14463A", L"#5E8C7E", L"#1F9D74", 22),
        Make(L"lavanda", L"#ECE7FBF2", L"#F8F6FE", L"#33275C", L"#7D73A3", L"#7C5CE0", 22),
        Make(L"noite", L"#1C1D29EB", L"#2B2D3D", L"#EDEDF5", L"#9A9CB0", L"#A594FF", 22),
        Make(L"grafite", L"#262626EB", L"#383838", L"#F2F2F2", L"#A8A8A8", L"#F5A524", 12),
        Make(L"oceano", L"#0F2A44EB", L"#173B5E", L"#E6F1FA", L"#8FB3CF", L"#38BDF8", 20),
        Make(L"vidro", L"#10121A80", L"#FFFFFF1F", L"#FFFFFF", L"#FFFFFFB8", L"#7DD3FC", 24, false, true),
        Make(L"transparente", L"#00000000", L"#FFFFFF26", L"#FFFFFF", L"#FFFFFFD9", L"#FFFFFF", 0, true),
    };
    return themes;
}

Theme ResolveTheme(const Ini& ini, const std::wstring& section) {
    std::wstring name = Lower(ini.Get(section, L"Tema", ini.Get(L"Geral", L"Tema", L"rosa")));
    std::wstring custom = L"tema:" + name;
    std::wstring base = ini.Has(custom) ? Lower(ini.Get(custom, L"Base", L"rosa")) : name;
    Theme t = BuiltinThemes().front();
    for (const auto& b : BuiltinThemes())
        if (b.name == base) t = b;
    std::wstring font = ini.Get(L"Geral", L"Fonte");
    if (!font.empty()) t.font = font;
    if (ini.Has(custom)) Override(ini, custom, t);
    Override(ini, section, t);
    t.name = name;
    return t;
}
