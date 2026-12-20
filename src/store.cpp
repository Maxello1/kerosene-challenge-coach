#include "store.hpp"
#include <windows.h>
#include <type_traits>

namespace cc {
namespace {
// Fixed width, little-endian v1. The check detects truncation and accidental edits.
struct Disk {
    U32 magic{0x31304343}; // CC01
    Profile data;
    U32 check{};
};
static_assert(std::is_trivially_copyable_v<Disk> && sizeof(Disk) == 132);
U32 checksum(const Disk& disk) {
    auto bytes = reinterpret_cast<const unsigned char*>(&disk);
    U32 sum = 2166136261u;
    for (size_t i = 0; i < offsetof(Disk, check); ++i) sum = (sum ^ bytes[i]) * 16777619u;
    return sum;
}
bool valid(const Disk& d) {
    if (d.magic != Disk{}.magic || checksum(d) != d.check) return false;
    const auto& p = d.data;
    const auto& s = p.stats;
    if (p.pins >= (1u << goalCount) || p.hud > 1 || p.alerts > 1 ||
        s.visited > allPlaces || s.streak > s.bestStreak || s.bestStreak > s.records[escapes].hits) return false;
    for (const Record& r : s.records) {
        if (r.why >= Result::count || r.hits > r.attempts || r.best > 86400000 || r.last > 86400000) return false;
    }
    return s.records[tour].last < placeCount;
}
} // namespace

void Store::open(const std::wstring& directory, Profile& profile) {
    issue = "Storage unavailable";
    if (directory.empty()) return;
    if (!CreateDirectoryW(directory.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return;
    const DWORD attr = GetFileAttributesW(directory.c_str());
    if (!(attr & FILE_ATTRIBUTE_DIRECTORY) || (attr & FILE_ATTRIBUTE_REPARSE_POINT)) return;
    file = directory + L"\\records.dat";
    HANDLE f = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        if (GetLastError() == ERROR_FILE_NOT_FOUND) issue = nullptr;
        return;
    }
    Disk d;
    DWORD size{};
    LARGE_INTEGER length{};
    const bool ok = GetFileSizeEx(f, &length) && length.QuadPart == sizeof d &&
                    ReadFile(f, &d, sizeof d, &size, nullptr) && size == sizeof d;
    CloseHandle(f);
    if (!ok || !valid(d)) { issue = "Check records.dat"; return; }
    profile = d.data;
    issue = nullptr;
}

void Store::save(Coach& coach) {
    if (!coach.dirty) return;
    coach.dirty = false;
    if (issue) return;
    Disk d;
    d.data = coach.profile;
    d.check = checksum(d);
    const std::wstring tmp = file + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    HANDLE f = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) { issue = "Write failed"; return; }
    DWORD size{};
    const bool written = WriteFile(f, &d, sizeof d, &size, nullptr) && size == sizeof d;
    const bool closed = CloseHandle(f) != FALSE;
    if (!written || !closed || !MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(tmp.c_str());
        issue = "Write failed";
    }
}
} // namespace cc
