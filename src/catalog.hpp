#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace cc {
struct Coach;
struct Sample;
enum class Result : std::uint32_t;
using U32 = std::uint32_t;
constexpr U32 successMs = 2800;

// Stable order on disk. First eight groups are GTA's story categories.
enum EntryId : unsigned {
    speedKills = 0, meleeCombat = 1, driveBys = 4, gators = 60,
    copCar = 14, copTow = 17, roadTrip = 28, footTravel = 31, cyclist = 32, swimmer = 33,
    nestEgg = 49, wheelie = 71, throttled = 73, bridge = 74, topSpeed = 75,
    storyCount = 80, heat = 85, wantedLevel = 86, blast20 = 90, blast100 = 92,
    silver = 95, bronze = 96, goldMedals = 97, watches10 = 123, watches20 = 124,
    sixStars = 134, superJump = 141, entryCount = 142,
    focusKills = 87, grenades = 88, meleeKills = 89, molotovs = 91, vehicleKills = 98,
    bulldozer = 112, ambulance = 114, pumper = 115, ridgway = 140
};
struct Group { const char* name; unsigned start, size; };
inline constexpr Group groups[]{
    {"Combat", 0, 10}, {"Criminal", 10, 10}, {"Exploration", 20, 10}, {"Fitness", 30, 10},
    {"Shopping", 40, 10}, {"Sports", 50, 10}, {"Survival", 60, 10}, {"Vehicle", 70, 10},
    {"Player unlocks", 80, 8}, {"Weapon unlocks", 88, 11}, {"Vehicle unlocks", 99, 2},
    {"Vehicle spawns", 101, 12}, {"More spawns", 113, 9}, {"World unlocks", 122, 3},
    {"Filters and Super Jump", 125, 17}
};
enum Rule { tally, cash, metres, bank, speed, fastDistance, chase, wantedTime, clears, category, minutes, bridgeJump, measuredRun };
enum Guard : U32 { alive=1, daily=2, driver=4, noDamage=8, startFirst=16, series=32 };
struct Entry {
    const char* name;
    const char* help;
    unsigned goal;
    Rule rule{tally};
    unsigned seconds{};
    U32 flags{};
    unsigned group{}; // category reward, 8 = all story groups
    bool guarded() const { return seconds || (flags & (alive | driver | noDamage | series)); }
};
extern const Entry catalog[entryCount];
unsigned groupOf(unsigned id);
const char* method(unsigned id);

struct Progress {
    U32 amount{}, best{}, day{};
};
struct Journal {
    U32 focus{entryCount};
    std::array<Progress,entryCount> entries{};
};
enum BookAction : unsigned { logOne, minusOne, chooseStep, restartRun, markDone, unpin, bookActions };
inline constexpr const char* bookLabels[]{"Log progress", "Subtract progress", "Change amount", "Start / reset run", "Mark complete", "Unpin challenge"};
struct Book {
    Journal saved, practice;
    bool dirty{}, training{};
    bool hidden{}, autoKills{};
    U32 recap{};
    std::string alert;
    unsigned focus() const { return saved.focus; }
    bool pinned() const { return focus() < entryCount; }
    bool wants(unsigned i) const;
    void landed(U32 cm);
    bool needsVehicle() const;
    bool needsKills() const;
    bool needsModel() const;
    bool needsAmmo() const;
    void restored();
    void select(unsigned id);
    void mode(bool value);
    void interrupt(Result why);
    void sample(const Coach& c, const Sample& now, U32 dt);
    void action(BookAction a);
    void sync(const Coach& c);
    U32 value(unsigned id) const;
    unsigned completed(unsigned group) const;
    std::string title() const;
    std::string progress(unsigned id) const;
    std::string amountText() const;
    std::string status() const;
    std::string hint() const;
    std::string detail() const;
    std::string stepText() const;
    std::string bestText() const;
    bool done(unsigned id) const { return value(id) >= catalog[id].goal; }
    U32 elapsed() const { return timer; }
    bool active() const { return running; }
private:
    bool running{};
    U32 timer{}, step{1}, candidate{}, day{}, peak{}, stationary{};
    bool fresh{}, validVehicle{}, wanted{}, bankRead{};
    double fraction{};
    std::string last;
    const Journal& journal() const { return training ? practice : saved; }
    Progress& row(unsigned id);
    void record(unsigned id, U32 value);
    void detected(unsigned count);
    void stop(const char* reason);
    void begin();
    void addDistance(double metres);
};
} // namespace cc
