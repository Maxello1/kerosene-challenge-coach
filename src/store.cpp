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
struct BookDisk {
    U32 magic{0x31304a43}; // CJ01
    Journal data;
    U32 check{};
};
static_assert(std::is_trivially_copyable_v<BookDisk> && sizeof(BookDisk) == 1716);
template<class D> U32 checksum(const D& disk) {
    auto bytes = reinterpret_cast<const unsigned char*>(&disk);
    U32 sum = 2166136261u;
    for (size_t i = 0; i < offsetof(D, check); ++i) sum = (sum ^ bytes[i]) * 16777619u;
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
bool valid(const BookDisk& d) {
    if (d.magic != BookDisk{}.magic || checksum(d) != d.check || d.data.focus > entryCount) return false;
    for (unsigned i = 0; i < entryCount; ++i) {
        const auto& p = d.data.entries[i];
        if (p.amount > p.best || p.best > catalog[i].goal || p.day > 415) return false;
    }
    return true;
}
template<class D> bool load(const std::wstring& file, D& d) {
    HANDLE f = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND;
    DWORD size{};
    LARGE_INTEGER length{};
    const bool ok = GetFileSizeEx(f, &length) && length.QuadPart == sizeof d &&
                    ReadFile(f, &d, sizeof d, &size, nullptr) && size == sizeof d;
    CloseHandle(f);
    return ok && valid(d);
}

template<class D> bool writeFile(const std::wstring& file, D& d) {
    d.check = checksum(d);
    const std::wstring tmp = file + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    HANDLE f = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD size{};
    const bool written = WriteFile(f, &d, sizeof d, &size, nullptr) && size == sizeof d;
    const bool closed = CloseHandle(f) != FALSE;
    if (!written || !closed || !MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    return true;
}
} // namespace

void Store::open(const std::wstring& directory, Profile& profile, Book* book) {
    issue = "Storage unavailable";
    bookIssue = nullptr;
    journal.clear();
    if (directory.empty()) return;
    if (!CreateDirectoryW(directory.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return;
    const DWORD attr = GetFileAttributesW(directory.c_str());
    if (!(attr & FILE_ATTRIBUTE_DIRECTORY) || (attr & FILE_ATTRIBUTE_REPARSE_POINT)) return;
    file = directory + L"\\records.dat";
    Disk d;
    if (load(file, d)) {
        profile = d.data;
        issue = nullptr;
    } else issue = "Check records.dat";
    if (!book) return;
    journal = directory + L"\\challenges.dat";
    BookDisk b;
    if (!load(journal, b)) { bookIssue = "Check challenges.dat"; return; }
    // Never resume an unobserved timed attempt across a load. Keep its best.
    for (unsigned i = 0; i < entryCount; ++i) {
        auto& p = b.data.entries[i];
        if (catalog[i].guarded() && p.amount < catalog[i].goal) p.amount = 0;
    }
    book->select(b.data.focus);
    book->saved = b.data;
    book->restored();
    book->dirty = false;
}
void Store::save(Coach& coach) {
    if (coach.dirty && !issue) {
        Disk d;
        d.data = coach.profile;
        if (!writeFile(file, d)) issue = "Could not write records";
    }
    coach.dirty = false;
    if (coach.book.dirty && !bookIssue && !journal.empty()) {
        BookDisk b;
        b.data = coach.book.saved;
        if (!writeFile(journal, b)) bookIssue = "Could not write challenges";
    }
    coach.book.dirty = false;
}
} // namespace cc
