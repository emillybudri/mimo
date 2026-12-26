// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "mac.h"

#import <IOKit/ps/IOPSKeys.h>
#import <IOKit/ps/IOPowerSources.h>

#include <errno.h>
#include <fcntl.h>
#include <mach/mach.h>
#include <net/if.h>
#include <net/if_dl.h>
#include <net/route.h>
#include <sys/mount.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <map>

std::string ToUtf8(const std::wstring& s) {
    std::string out;
    out.reserve(s.size());
    for (wchar_t ch : s) {
        auto c = static_cast<uint32_t>(ch);
        if (c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF)) c = 0xFFFD;
        if (c < 0x80) {
            out += static_cast<char>(c);
        } else if (c < 0x800) {
            out += static_cast<char>(0xC0 | (c >> 6));
            out += static_cast<char>(0x80 | (c & 0x3F));
        } else if (c < 0x10000) {
            out += static_cast<char>(0xE0 | (c >> 12));
            out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (c & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (c >> 18));
            out += static_cast<char>(0x80 | ((c >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (c & 0x3F));
        }
    }
    return out;
}

// Invalid bytes become U+FFFD, so the file is never read as empty
std::wstring FromUtf8(const std::string& s) {
    std::wstring out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        auto b = static_cast<uint8_t>(s[i]);
        size_t n = b < 0x80 ? 1 : b >= 0xC2 && b < 0xE0 ? 2 : b >= 0xE0 && b < 0xF0 ? 3 : b >= 0xF0 && b < 0xF5 ? 4 : 0;
        uint32_t c = n == 1 ? b : n == 2 ? b & 0x1F : n == 3 ? b & 0x0F : b & 0x07;
        bool ok = n > 0 && i + n <= s.size();
        for (size_t k = 1; ok && k < n; k++) {
            auto t = static_cast<uint8_t>(s[i + k]);
            ok = (t & 0xC0) == 0x80;
            c = (c << 6) | (t & 0x3F);
        }
        if (ok && ((n == 3 && c < 0x800) || (n == 4 && c < 0x10000) || c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF))) ok = false;
        out += static_cast<wchar_t>(ok ? c : 0xFFFD);
        i += ok ? n : 1;
    }
    return out;
}

bool ReadText(const std::wstring& path, std::wstring& out) {
    NSData* data = [NSData dataWithContentsOfFile:Ns(path)];
    if (!data) return false;
    std::string bytes(static_cast<const char*>(data.bytes), data.length);
    if (bytes.compare(0, 3, "\xEF\xBB\xBF") == 0) bytes.erase(0, 3);
    out = FromUtf8(bytes);
    return true;
}

bool WriteTextAtomic(const std::wstring& path, const std::wstring& text) {
    std::string target = ToUtf8(path), tmp = target + ".tmp", data = ToUtf8(text);
    int fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0) return false;
    size_t done = 0;
    while (done < data.size()) {
        ssize_t n = write(fd, data.data() + done, data.size() - done);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        done += static_cast<size_t>(n);
    }
    bool ok = done == data.size() && fsync(fd) == 0;
    ok = close(fd) == 0 && ok;
    if (ok && rename(tmp.c_str(), target.c_str()) == 0) return true;
    unlink(tmp.c_str());
    return false;
}

bool FileExists(const std::wstring& path) { return access(ToUtf8(path).c_str(), F_OK) == 0; }

namespace {

constexpr long long kEpochDifference = 11644473600ll;  // seconds from 1601 to 1970

NSLocale* CurrentLocale() { return [NSLocale localeWithLocaleIdentifier:Ns(LocaleName())]; }

NSDateFormatter* Formatter() {
    NSDateFormatter* f = [NSDateFormatter new];
    f.locale = CurrentLocale();
    f.calendar = [NSCalendar calendarWithIdentifier:NSCalendarIdentifierGregorian];
    f.timeZone = [NSTimeZone timeZoneForSecondsFromGMT:0];
    return f;
}

NSString* DatePattern(const std::wstring& pattern) {
    std::wstring out;
    bool quoted = false;
    for (size_t i = 0; i < pattern.size();) {
        if (pattern[i] == L'\'') quoted = !quoted;
        size_t n = 1;
        while (i + n < pattern.size() && pattern[i + n] == pattern[i]) n++;
        if (pattern[i] == L'\'') n = 1;
        out += std::wstring(n, !quoted && pattern[i] == L'd' && n >= 3 ? L'E' : pattern[i]);
        i += n;
    }
    return Ns(out);
}

}

SYSTEMTIME Now() {
    timeval tv;
    gettimeofday(&tv, nullptr);
    tm t;
    localtime_r(&tv.tv_sec, &t);
    return {static_cast<WORD>(t.tm_year + 1900), static_cast<WORD>(t.tm_mon + 1), static_cast<WORD>(t.tm_wday),
            static_cast<WORD>(t.tm_mday),        static_cast<WORD>(t.tm_hour),    static_cast<WORD>(t.tm_min),
            static_cast<WORD>(std::min(t.tm_sec, 59)), static_cast<WORD>(tv.tv_usec / 1000)};
}

bool SystemTimeToFileTime(const SYSTEMTIME* st, FILETIME* ft) {
    tm t{};
    t.tm_year = st->wYear - 1900;
    t.tm_mon = st->wMonth - 1;
    t.tm_mday = st->wDay;
    t.tm_hour = st->wHour;
    t.tm_min = st->wMinute;
    t.tm_sec = st->wSecond;
    time_t s = timegm(&t);
    // timegm turns February 30 into March 2
    if (st->wYear < 1601 || t.tm_mon != st->wMonth - 1 || t.tm_mday != st->wDay || t.tm_hour != st->wHour) return false;
    ULONGLONG v = static_cast<ULONGLONG>(s + kEpochDifference) * 10000000ull + st->wMilliseconds * 10000ull;
    *ft = {static_cast<DWORD>(v), static_cast<DWORD>(v >> 32)};
    return true;
}

bool FileTimeToSystemTime(const FILETIME* ft, SYSTEMTIME* st) {
    ULONGLONG v = static_cast<ULONGLONG>(ft->dwHighDateTime) << 32 | ft->dwLowDateTime;
    time_t s = static_cast<time_t>(v / 10000000ull) - kEpochDifference;
    tm t;
    if (!gmtime_r(&s, &t)) return false;
    *st = {static_cast<WORD>(t.tm_year + 1900), static_cast<WORD>(t.tm_mon + 1), static_cast<WORD>(t.tm_wday),
           static_cast<WORD>(t.tm_mday),        static_cast<WORD>(t.tm_hour),    static_cast<WORD>(t.tm_min),
           static_cast<WORD>(t.tm_sec),         static_cast<WORD>(v / 10000 % 1000)};
    return true;
}

std::wstring FormatDate(const SYSTEMTIME& st, const wchar_t* pattern) {
    static std::map<std::wstring, NSDateFormatter*> formatters;
    NSDateFormatter* __strong& f = formatters[std::wstring(LocaleName()) + pattern];
    if (!f) {
        f = Formatter();
        f.dateFormat = DatePattern(pattern);
    }
    FILETIME ft;
    if (!SystemTimeToFileTime(&st, &ft)) return {};
    ULONGLONG v = static_cast<ULONGLONG>(ft.dwHighDateTime) << 32 | ft.dwLowDateTime;
    double seconds = static_cast<double>(v / 10000000ull) - static_cast<double>(kEpochDifference);
    NSString* s = [f stringFromDate:[NSDate dateWithTimeIntervalSince1970:seconds]];
    return Wide([s stringByReplacingOccurrencesOfString:@"." withString:@""]);
}

ULONGLONG GetTickCount64() { return clock_gettime_nsec_np(CLOCK_MONOTONIC_RAW) / 1000000ull; }

int GetUserDefaultUILanguage() {
    return [NSLocale.preferredLanguages.firstObject hasPrefix:@"pt"] ? LANG_PORTUGUESE : 0;
}

bool GetSystemTimes(FILETIME* idle, FILETIME* kernel, FILETIME* user) {
    host_cpu_load_info_data_t info;
    mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;
    static const mach_port_t host = mach_host_self();
    if (host_statistics(host, HOST_CPU_LOAD_INFO, reinterpret_cast<host_info_t>(&info), &count) != KERN_SUCCESS) return false;
    // These 32-bit counters wrap around
    static natural_t last[CPU_STATE_MAX] = {};
    static ULONGLONG total[CPU_STATE_MAX] = {};
    for (int i = 0; i < CPU_STATE_MAX; i++) {
        total[i] += static_cast<natural_t>(info.cpu_ticks[i] - last[i]);
        last[i] = info.cpu_ticks[i];
    }
    auto put = [](FILETIME* ft, ULONGLONG v) { *ft = {static_cast<DWORD>(v), static_cast<DWORD>(v >> 32)}; };
    put(idle, total[CPU_STATE_IDLE]);
    put(kernel, total[CPU_STATE_SYSTEM] + total[CPU_STATE_IDLE]);  // Windows includes idle time here
    put(user, total[CPU_STATE_USER] + total[CPU_STATE_NICE]);
    return true;
}

bool GlobalMemoryStatusEx(MEMORYSTATUSEX* ms) {
    static const mach_port_t host = mach_host_self();
    vm_statistics64_data_t vm;
    mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
    if (host_statistics64(host, HOST_VM_INFO64, reinterpret_cast<host_info64_t>(&vm), &count) != KERN_SUCCESS) return false;
    ms->ullTotalPhys = NSProcessInfo.processInfo.physicalMemory;
    ULONGLONG app = vm.internal_page_count > vm.purgeable_count ? vm.internal_page_count - vm.purgeable_count : 0;
    ULONGLONG used = (app + vm.wire_count + vm.compressor_page_count) * vm_kernel_page_size;
    ms->ullAvailPhys = ms->ullTotalPhys - std::min(used, ms->ullTotalPhys);
    return true;
}

bool GetDiskFreeSpaceExW(const wchar_t* path, ULARGE_INTEGER* available, ULARGE_INTEGER* total, ULARGE_INTEGER* free) {
    struct statfs fs;
    if (statfs(ToUtf8(path).c_str(), &fs) != 0) return false;
    if (available) available->QuadPart = fs.f_bavail * fs.f_bsize;
    if (total) total->QuadPart = fs.f_blocks * fs.f_bsize;
    if (free) free->QuadPart = fs.f_bfree * fs.f_bsize;
    return true;
}

bool GetSystemPowerStatus(SYSTEM_POWER_STATUS* ps) {
    static SYSTEM_POWER_STATUS last;
    static ULONGLONG readAt = 0;
    ULONGLONG now = GetTickCount64();
    if (readAt && now - readAt < 30000) {
        *ps = last;
        return true;
    }
    *ps = {0, 128, 255};  // 128: no battery
    CFTypeRef info = IOPSCopyPowerSourcesInfo();
    if (!info) return false;
    NSArray* sources = CFBridgingRelease(IOPSCopyPowerSourcesList(info));
    for (id source in sources) {
        NSDictionary* d = (__bridge NSDictionary*)IOPSGetPowerSourceDescription(info, (__bridge CFTypeRef)source);
        if (![d[@kIOPSTypeKey] isEqual:@kIOPSInternalBatteryType]) continue;
        int charge = [d[@kIOPSCurrentCapacityKey] intValue], full = [d[@kIOPSMaxCapacityKey] intValue];
        if (full <= 0) continue;
        ps->ACLineStatus = [d[@kIOPSIsChargingKey] boolValue] ? 1 : 0;
        ps->BatteryFlag = 0;
        ps->BatteryLifePercent = static_cast<BYTE>(std::clamp(charge * 100 / full, 0, 100));
        break;
    }
    CFRelease(info);
    last = *ps;
    readAt = now;
    return true;
}

namespace mac {

int FirstDayOfWeek() { return static_cast<int>(NSCalendar.currentCalendar.firstWeekday) - 1; }

std::wstring DayName(int sundayBased) {
    NSDateFormatter* f = Formatter();
    if (Portuguese()) return Wide(f.veryShortStandaloneWeekdaySymbols[sundayBased]);
    return Wide([f.shortStandaloneWeekdaySymbols[sundayBased] substringToIndex:2]);
}

bool NetworkBytes(ULONG64& in, ULONG64& out) {
    int mib[] = {CTL_NET, PF_ROUTE, 0, 0, NET_RT_IFLIST2, 0};
    size_t size = 0;
    if (sysctl(mib, 6, nullptr, &size, nullptr, 0) != 0) return false;
    size += size / 4;
    std::vector<char> buf(size);
    if (sysctl(mib, 6, buf.data(), &size, nullptr, 0) != 0) return false;
    in = out = 0;
    for (size_t at = 0; at + sizeof(if_msghdr) <= size;) {
        auto* header = reinterpret_cast<const if_msghdr*>(buf.data() + at);
        if (!header->ifm_msglen) break;
        if (header->ifm_type == RTM_IFINFO2) {
            auto* row = reinterpret_cast<const if_msghdr2*>(header);
            auto* link = reinterpret_cast<const sockaddr_dl*>(row + 1);
            bool named = (row->ifm_addrs & RTA_IFP) && header->ifm_msglen >= sizeof(if_msghdr2) + sizeof(sockaddr_dl) && link->sdl_nlen > 2;
            // VPNs (utun) would count the same bytes twice
            if ((row->ifm_flags & IFF_UP) && named && !strncmp(link->sdl_data, "en", 2)) {
                in += row->ifm_data.ifi_ibytes;
                out += row->ifm_data.ifi_obytes;
            }
        }
        at += header->ifm_msglen;
    }
    return true;
}

bool Open(const std::wstring& target) {
    std::wstring t = Lower(target);
    bool link = t.rfind(L"http://", 0) == 0 || t.rfind(L"https://", 0) == 0 || t.rfind(L"mailto:", 0) == 0;
    if (!link) return [[NSWorkspace sharedWorkspace] openURL:FileUrl(target)];
    NSURL* url = [NSURL URLWithString:Ns(target)];
    return url && [[NSWorkspace sharedWorkspace] openURL:url];
}

bool OpenInTextEditor(const std::wstring& path) {
    NSWorkspace* workspace = [NSWorkspace sharedWorkspace];
    NSURL* editor = [workspace URLForApplicationWithBundleIdentifier:@"com.apple.TextEdit"];
    if (!editor) return Open(path);
    [workspace openURLs:@[ FileUrl(path) ]
        withApplicationAtURL:editor
               configuration:[NSWorkspaceOpenConfiguration configuration]
           completionHandler:nil];
    return true;
}

}
