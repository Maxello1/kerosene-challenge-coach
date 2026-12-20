#pragma once
#include "coach.hpp"

namespace cc {
// Separate files keep old profiles readable. Leave damaged data for recovery.
class Store {
public:
    void open(const std::wstring& directory, Profile& profile, Book* book = nullptr);
    void save(Coach& coach);
    const char* status() const { return issue ? issue : bookIssue ? bookIssue : "Local records"; }
    bool writable() const { return !issue && !bookIssue; }
private:
    std::wstring file, journal;
    const char* bookIssue{};
    const char* issue{"Session only"};
};
} // namespace cc
