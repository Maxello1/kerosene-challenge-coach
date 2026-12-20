#pragma once
#include "coach.hpp"

namespace cc {
// The add-on owns just one file next to the ASI. An unreadable or damaged
// existing profile is left untouched for recovery.
class Store {
public:
    void open(const std::wstring& directory, Profile& profile);
    void save(Coach& coach);
    const char* status() const { return issue ? issue : "Local records"; }
    bool writable() const { return !issue; }
private:
    std::wstring file;
    const char* issue{"Session only"};
};
} // namespace cc
