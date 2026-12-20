#pragma once

#include <array>
#include <cstdint>
#include <string>
#include "catalog.hpp"

namespace cc {

enum Goal : unsigned { migraine, escapes, warmup, jumps, tour, goalCount };
struct Objective {
    const char* name;
    const char* help;
    unsigned stars;
    U32 targetMs;
};
constexpr Objective goals[] = {
    {"Migraine", "Hold six stars for 6:00. Stay alive and avoid arrest. Check Progress in GTA for the unlock.", 6, 360000},
    {"Three-star escapes", "Reach exactly three stars, avoid a fourth and stay clear for 3 seconds. Local milestones at 25 and 50 escapes.", 3, 0},
    {"Warm-up", "Coach drill. Hold one or more stars for 30 seconds. Extra stars do not reset this timer.", 1, 30000},
    {"Jump practice", "Coach drill. Land three jumps of 31 m or more in one vehicle. Measures horizontal distance on any road.", 0, 0},
    {"Landmark tour", "Coach route. Follow the nearest unvisited stop. Spend 3 seconds on foot within 75 m with no stars.", 0, 0}
};
static_assert(std::size(goals) == goalCount);

struct Point { float x{}, y{}; };
struct Place { const char* name; Point p; };
// Approximate XY, adapted from GTA VI Landmarks Data by gtadb.org. See notices/Landmarks.md.
constexpr Place places[] = {
    {"Vice Museum of Art", {1792, 1474}},             // L85
    {"Vice City Oceanarium", {0.3f, -1754}},         // L2026
    {"Matador Park", {-1214.6f, 36.1f}},             // L3129
    {"Grassrivers Visitor Center", {-2670.7f, -4756.1f}}, // L625
    {"Captain's Pier", {-5236.7f, -3447.4f}},         // L724
    {"Beacon Circle Park", {-6912.5f, 224.2f}},       // L1606
    {"Allied Crystal Stadium", {-2735.3f, 4693.6f}},  // L932
    {"Mount Kalaga Visitor Center", {-3233.6f, 6844.6f}} // L3817
};
constexpr unsigned placeCount = static_cast<unsigned>(std::size(places));
constexpr U32 allPlaces = (1u << placeCount) - 1;
constexpr U32 jumpGoalCm = 3100;
constexpr U32 clearMs = 3000;

enum class Result : U32 {
    none, target, dropped, died, arrested, escalated, switched, teleported,
    unavailable, gap, canceled, shortJump, badLanding, leftVehicle, visited, count
};
const char* reason(Result result);
std::string clockText(U32 ms, bool roundUp = false);
std::string distanceText(float meters);

struct Ref {
    std::uint64_t a{}, b{};
    bool valid() const { return a || b; }
    bool operator!=(Ref r) const { return a != r.a || b != r.b; }
};

struct Sample {
    U32 time{};
    Ref player{};
    int wanted{-1};
    bool dead{}, arrested{};
    Point pos{};
    bool located{}, onFoot{};
    Ref driverVehicle{};
    bool airborne{}, onWheels{}, wrecked{};
    U32 day{};
    int health{-1}, checking{-1};
    bool swimming{}, bike{}, reloading{}, falling{}, freefall{};
    float speedMps{-1.f}, height{-1.f};
    std::uint64_t vehicleModel{};
    unsigned kills{};
    bool killSignal{};
    U32 equipped{}, throwable{};
    int rounds{-1};
};

struct Record {
    U32 attempts{}, hits{}, best{}, last{};
    Result why{};
};
struct Stats {
    std::array<Record, goalCount> records{};
    U32 streak{}, bestStreak{}, visited{};
    unsigned visits() const;
};
struct Profile {
    U32 pins{1u << migraine};
    U32 hud{1}, alerts{1};
    Stats stats;
    bool pinned(unsigned id) const { return (pins & (1u << id)) != 0; }
};

struct Run {
    bool active{}, scored{}, blocked{};
    U32 elapsed{}, clear{}, recap{};
};
struct Flight {
    Ref car{};
    bool grounded{}, flying{}, landed{};
    Point launch{};
    U32 age{}, settling{}, cm{}, chain{}, offWheelsMs{};
};
struct Nearby {
    int index{-1};
    float meters{};
    const char* direction{""};
    U32 dwell{};
};

struct Coach {
    Book book;
    Profile profile;
    Stats training;
    bool practice{}, enabled{true}, dirty{};
    std::array<Run, goalCount> runs{};
    Flight flight;
    Nearby nearby;
    Sample prev{};
    bool havePrev{};
    std::array<std::string, goalCount> messages{};

    const Stats& stats() const { return practice ? training : profile.stats; }
    bool pinned(unsigned i) const { return enabled && (profile.pinned(i) || book.wants(i)); }
    bool completed(unsigned i) const;
    void sample(const Sample& now);
    void interrupt(Result cause);
    void pin(unsigned i, bool yes);
    void mode(bool trainingOnly);
    void enable(bool yes);
    void cancel();
    void restartTour();
    void updateNearby(Point p);
    std::string suggestion() const;
    bool live() const;

private:
    Stats& scores() { return practice ? training : profile.stats; }
    void changed() { if (!practice) dirty = true; }
    void message(unsigned i, const std::string& value);
    void finish(unsigned i, Result why, U32 value, bool counted);
    void hold(unsigned i, U32 dt, int stars);
    void escape(U32 dt, int stars);
    void jump(const Sample& now, U32 dt);
    void explore(const Sample& now, U32 dt);
    int skipPlace{-1};
    U32 replay{};
};

} // namespace cc
