// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "app.h"

#include <cstdarg>
#include <cwchar>
#include <cwctype>

#ifndef __APPLE__  // see mac/system.mm

std::string ToUtf8(const std::wstring& s) {
    if (s.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), out.data(), n, nullptr, nullptr);
    return out;
}

std::wstring FromUtf8(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), out.data(), n);
    return out;
}

bool ReadText(const std::wstring& path, std::wstring& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    GetFileSizeEx(h, &size);
    std::string data(static_cast<size_t>(size.QuadPart), '\0');
    DWORD read = 0;
    BOOL ok = data.empty() || ReadFile(h, data.data(), static_cast<DWORD>(data.size()), &read, nullptr);
    CloseHandle(h);
    if (!ok) return false;
    data.resize(read);
    if (data.size() >= 3 && data.compare(0, 3, "\xEF\xBB\xBF") == 0) data.erase(0, 3);
    out = FromUtf8(data);
    return true;
}

bool WriteTextAtomic(const std::wstring& path, const std::wstring& text) {
    std::wstring tmp = path + L".tmp";
    std::string data = ToUtf8(text);
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    BOOL ok = WriteFile(h, data.data(), static_cast<DWORD>(data.size()), &written, nullptr);
    FlushFileBuffers(h);
    CloseHandle(h);
    if (!ok) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    return MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}

bool FileExists(const std::wstring& path) {
    DWORD a = GetFileAttributesW(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES;
}

#endif

std::wstring Trim(const std::wstring& s) {
    size_t a = s.find_first_not_of(L" \t\r\n");
    if (a == std::wstring::npos) return {};
    size_t b = s.find_last_not_of(L" \t\r\n");
    return s.substr(a, b - a + 1);
}

std::wstring Lower(std::wstring s) {
    for (auto& ch : s) ch = static_cast<wchar_t>(std::towlower(ch));
    return s;
}

std::vector<std::wstring> Split(const std::wstring& s, wchar_t sep) {
    std::vector<std::wstring> parts;
    size_t start = 0;
    while (true) {
        size_t end = s.find(sep, start);
        parts.push_back(Trim(s.substr(start, end == std::wstring::npos ? std::wstring::npos : end - start)));
        if (end == std::wstring::npos) break;
        start = end + 1;
    }
    return parts;
}

std::vector<std::wstring> Lines(const std::wstring& text) {
    std::vector<std::wstring> out;
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find(L'\n', start);
        std::wstring line = text.substr(start, end == std::wstring::npos ? std::wstring::npos : end - start);
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        out.push_back(line);
        if (end == std::wstring::npos) break;
        start = end + 1;
    }
    while (!out.empty() && out.back().empty()) out.pop_back();
    return out;
}

std::wstring Format(const wchar_t* fmt, ...) {
    wchar_t buf[1024];
    va_list args;
    va_start(args, fmt);
    vswprintf(buf, 1024, fmt, args);
    va_end(args);
    return buf;
}

std::wstring Capitalize(std::wstring s) {
    if (!s.empty()) s[0] = static_cast<wchar_t>(std::towupper(s[0]));
    return s;
}

#ifndef __APPLE__
SYSTEMTIME Now() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    return st;
}
#endif

DWORD MsToNextSecond() {
    SYSTEMTIME st = Now();
    return static_cast<DWORD>(1000 - st.wMilliseconds + 10);
}

DWORD MsToNextMinute() {
    SYSTEMTIME st = Now();
    return static_cast<DWORD>((60 - st.wSecond) * 1000 - st.wMilliseconds + 20);
}

DWORD MsToMidnight() {
    SYSTEMTIME st = Now();
    DWORD elapsed = ((st.wHour * 60u + st.wMinute) * 60u + st.wSecond) * 1000u + st.wMilliseconds;
    return 24u * 3600u * 1000u - elapsed + 500u;
}

#ifndef __APPLE__
std::wstring FormatDate(const SYSTEMTIME& st, const wchar_t* pattern) {
    wchar_t buf[128] = {};
    GetDateFormatEx(LocaleName(), 0, &st, pattern, buf, 128, nullptr);
    return buf;
}
#endif

namespace {
bool g_portuguese = true;
}

void SetLanguage(const std::wstring& code) {
    std::wstring c = Lower(Trim(code));
    if (c == L"pt" || c == L"pt-br") g_portuguese = true;
    else if (c == L"en" || c == L"en-us") g_portuguese = false;
    else g_portuguese = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_PORTUGUESE;
}

bool Portuguese() { return g_portuguese; }

const wchar_t* T(const wchar_t* pt, const wchar_t* en) { return g_portuguese ? pt : en; }

const wchar_t* LocaleName() { return g_portuguese ? L"pt-BR" : L"en-US"; }

bool Ini::Load(const std::wstring& path) {
    sections_.clear();
    sections_.push_back({L"", {}});
    std::wstring text;
    if (!ReadText(path, text)) return false;
    for (const auto& raw : Lines(text)) {
        std::wstring line = Trim(raw);
        if (line.size() >= 2 && line.front() == L'[' && line.back() == L']') {
            sections_.push_back({Trim(line.substr(1, line.size() - 2)), {}});
            continue;
        }
        size_t eq = line.find(L'=');
        if (line.empty() || line[0] == L';' || line[0] == L'#' || eq == std::wstring::npos) {
            sections_.back().lines.push_back({L"", L"", raw});
            continue;
        }
        sections_.back().lines.push_back({Trim(line.substr(0, eq)), Trim(line.substr(eq + 1)), L""});
    }
    return true;
}

bool Ini::Save(const std::wstring& path) const {
    std::wstring out;
    for (const auto& sec : sections_) {
        if (!sec.name.empty()) out += L"[" + sec.name + L"]\r\n";
        for (const auto& l : sec.lines) out += (l.key.empty() ? l.raw : l.key + L"=" + l.value) + L"\r\n";
    }
    return WriteTextAtomic(path, out);
}

Ini::Section* Ini::Find(const std::wstring& name) {
    std::wstring n = Lower(name);
    for (auto& s : sections_)
        if (Lower(s.name) == n) return &s;
    return nullptr;
}

const Ini::Section* Ini::Find(const std::wstring& name) const {
    return const_cast<Ini*>(this)->Find(name);
}

bool Ini::Has(const std::wstring& section) const { return Find(section) != nullptr; }

std::wstring Ini::Get(const std::wstring& section, const std::wstring& key, const std::wstring& fallback) const {
    const Section* s = Find(section);
    if (!s) return fallback;
    std::wstring k = Lower(key);
    for (const auto& l : s->lines)
        if (!l.key.empty() && Lower(l.key) == k) return l.value;
    return fallback;
}

double Ini::Number(const std::wstring& section, const std::wstring& key, double fallback) const {
    std::wstring v = Get(section, key);
    if (v.empty()) return fallback;
    for (auto& ch : v)
        if (ch == L',') ch = L'.';
    wchar_t* end = nullptr;
    double d = wcstod(v.c_str(), &end);
    return end == v.c_str() ? fallback : d;
}

bool Ini::Flag(const std::wstring& section, const std::wstring& key, bool fallback) const {
    std::wstring v = Lower(Get(section, key));
    if (v.empty()) return fallback;
    return v == L"1" || v == L"sim" || v == L"s" || v == L"true" || v == L"yes" || v == L"on";
}

void Ini::Set(const std::wstring& section, const std::wstring& key, const std::wstring& value) {
    if (sections_.empty()) sections_.push_back({L"", {}});
    Section* s = Find(section);
    if (!s) {
        auto& last = sections_.back().lines;
        if (!last.empty() && !(last.back().key.empty() && Trim(last.back().raw).empty())) last.push_back({L"", L"", L""});
        sections_.push_back({section, {}});
        s = &sections_.back();
    }
    std::wstring k = Lower(key);
    for (auto& l : s->lines)
        if (!l.key.empty() && Lower(l.key) == k) {
            l.value = value;
            return;
        }
    auto pos = s->lines.end();
    while (pos != s->lines.begin() && std::prev(pos)->key.empty() && Trim(std::prev(pos)->raw).empty()) --pos;
    s->lines.insert(pos, {key, value, L""});
}

void Ini::Remove(const std::wstring& section, const std::wstring& key) {
    Section* s = Find(section);
    if (!s) return;
    std::wstring k = Lower(key);
    for (auto it = s->lines.begin(); it != s->lines.end(); ++it)
        if (!it->key.empty() && Lower(it->key) == k) {
            s->lines.erase(it);
            return;
        }
}

void Ini::RemoveSection(const std::wstring& section) {
    std::wstring n = Lower(section);
    for (auto it = sections_.begin(); it != sections_.end(); ++it)
        if (!it->name.empty() && Lower(it->name) == n) {
            sections_.erase(it);
            return;
        }
}

std::vector<std::wstring> Ini::Sections() const {
    std::vector<std::wstring> out;
    for (const auto& s : sections_)
        if (!s.name.empty()) out.push_back(s.name);
    return out;
}

std::vector<std::pair<std::wstring, std::wstring>> Ini::Entries(const std::wstring& section) const {
    std::vector<std::pair<std::wstring, std::wstring>> out;
    if (const Section* s = Find(section))
        for (const auto& l : s->lines)
            if (!l.key.empty()) out.emplace_back(l.key, l.value);
    return out;
}
