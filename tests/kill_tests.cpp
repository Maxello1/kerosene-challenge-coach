#include "kills.hpp"
#include "sim.hpp"
#include <algorithm>
#include <vector>

namespace cc {
namespace {
constexpr Entity me{10, 555}, car{11, 777};
struct Target {
    Entity id;
    bool hostile{true}, human{true}, player{}, dead{}, head{}, missing{};
    int hp{130};
    Entity source{me};
    Hash weapon{21};
    uint64_t model{};
};
std::vector<Target> crowd;
bool shooting{};
unsigned scans{};
int pool(int kind, Entity* out, int cap) {
    CHECK(kind == VH_WORLD_PEDS && cap > 0);
    ++scans;
    int count = 0;
    for (const auto& t : crowd) {
        if (count < cap) out[count] = t.id;
        ++count;
    }
    return count;
}
uint64_t* read(uint64_t native, const uint64_t* args, unsigned count) {
    static uint64_t result[2];
    result[0] = result[1] = 0;
    if (native == 0x2BDFBF256A6C7C23 || native == 0x114246A28FA41D68) {
        CHECK(count == 1);
        result[0] = args[0] == (native == 0x2BDFBF256A6C7C23 ? 20u : 21u);
        return result;
    }
    CHECK(count >= 2);
    Entity actor{args[0], args[1]};
    if (native == 0xE4070D404D3F7933) {
        CHECK(count == 2 && actor == me);
        result[0] = shooting;
        return result;
    }
    const auto t = std::find_if(crowd.begin(), crowd.end(), [&](const Target& x) { return actor == x.id; });
    CHECK(t != crowd.end() && actor != me);
    if (native == 0x9959D871B7A60E03) CHECK(count == 4 && args[2] == me.a && args[3] == me.b);
    else if (native == 0x92E8F3C3EA28A89F) CHECK(count == 3 && !args[2]);
    else CHECK(count == 2);
    CHECK(!t->missing || native == 0xD1F0E9882BD42914);
    switch (native) {
    case 0xD1F0E9882BD42914: result[0] = !t->missing; break;
    case 0xD225B15A307E896E: result[0] = 1; break;
    case 0x18AFB44582A4E077: result[0] = t->dead; break;
    case 0x158C3F087DC97878: result[0] = t->hp; break;
    case 0x92E8F3C3EA28A89F: result[0] = 130; break;
    case 0x73934974EDACB3CB: result[0] = t->player; break;
    case 0x566D8862467FF9E2: result[0] = t->human; break;
    case 0x9959D871B7A60E03: result[0] = t->hostile; break;
    case 0x147B8D736C3749B2: result[0] = t->source.a; result[1] = t->source.b; break;
    case 0x4D2D23A6E9001BD5: result[0] = t->weapon; break;
    case 0xCA87839BF9056B37: result[0] = t->head; break;
    case 0x6DEF2C9A2589560C: result[0] = t->model; break;
    default: CHECK(false);
    }
    return result;
}
} // namespace

void combatScene(int deaths) {
    auto& sim = *simulation();
    if (deaths < 0) {
        sim.pool = nullptr;
        sim.readKill = nullptr;
        crowd.clear();
        return;
    }
    sim.ped = me;
    sim.pool = pool;
    sim.readKill = [](uint64_t id, const uint64_t* args, unsigned count) -> uint64_t* {
        if ((count >= 2 && args[0] >= 100 && args[0] <= 102 && args[1] == 50) ||
            id == 0x2BDFBF256A6C7C23) return read(id, args, count);
        return nullptr;
    };
    crowd = {{{100,50}}, {{101,50}}, {{102,50}}};
    for (int i = 0; i < deaths; ++i) crowd[i].dead = true;
}

void killTests() {
    Sim& sim = *simulation();
    sim = {};
    sim.pool = pool;
    sim.readKill = read;
    Sample s;
    s.player = {me.a, me.b};
    KillTracker tracker;
    auto step = [&](bool hunt = false, U32 elapsed = 100) {
        s.time += elapsed;
        return tracker.poll(s, true, hunt);
    };
    crowd = {{me}, {{1,1}}, {{1,2}}, {{2,1}}, {{3,1}}, {{4,1}}, {{5,1}}, {{6,1}}, {{7,1}}, {{8,1}}};
    crowd[1].dead = true; // pre-existing corpse
    crowd[2].hostile = false;
    crowd[3].source = {me.a, me.b + 1}; // unrelated killer with matching first cell
    crowd[4].human = false;
    crowd[5].player = true;
    crowd[6].head = true;
    crowd[7].weapon = 20;
    crowd[8].source = car;
    crowd.push_back(crowd[9]); // same handle twice
    s.driverVehicle = {car.a, car.b};
    CHECK(!tracker.poll(s, false).available && scans == 0);
    CHECK(step().available && scans == 1);
    CHECK(tracker.supports(speedKills) && tracker.supports(focusKills) && tracker.supports(meleeCombat));
    CHECK(tracker.supports(vehicleKills) && tracker.supports(driveBys) && tracker.supports(gators));
    CHECK(!step(false, 0).enemies && scans == 1);
    shooting = true;
    for (auto& t : crowd) t.dead = true;
    crowd[9].dead = false;
    crowd[9].hp = 8; // the game can leave an attributed kill above zero health
    const auto batch = step();
    CHECK(batch.enemies == 4 && batch.vehicle == 1 && batch.headshots == 1);
    CHECK(batch.melee == 1 && batch.driveBy == 2);
    CHECK(!step().enemies);
    crowd[6].dead = false;
    CHECK(!step().enemies);
    crowd[6].dead = true;
    CHECK(!step().enemies);
    shooting = false;
    s.driverVehicle = {};
    tracker.reset();
    crowd = {{{21, 100}}, {{22, 100}}};
    CHECK(!step().enemies);
    crowd[1].missing = true;
    crowd[0].hostile = false;
    CHECK(!step().enemies);
    crowd[0].dead = true;
    crowd[0].source = {};
    CHECK(!step().enemies);
    crowd[0].source = me;
    CHECK(step().enemies == 1 && !step().enemies);
    crowd[0] = {{21, 101}};
    CHECK(!step().enemies);
    crowd[0].hostile = false;
    for (int i = 0; i < 40; ++i) CHECK(!step().enemies);
    crowd[0].dead = true;
    CHECK(!step().enemies); // fighting stopped over four seconds ago
    crowd[0] = {{21, 102}};
    CHECK(!step().enemies);
    crowd[0].dead = true;
    CHECK(!step(false, 1100).enemies); // gap requires a fresh baseline
    crowd = {{{30, 2}}, {{31, 2}}};
    crowd[0].model = 0xD824844D21A18524;
    crowd[1].model = 0x0000000021A18524;
    for (auto& t : crowd) t.hostile = t.human = false;
    CHECK(!step(true).alligators);
    for (auto& t : crowd) t.dead = true;
    const auto huntBatch = step(true);
    CHECK(huntBatch.alligators == 1 && !huntBatch.enemies && !step(true).alligators);
    sim.pool = [](int, Entity*, int) { return -1; };
    CHECK(!step().available);
    sim.missing = 0x147B8D736C3749B2;
    tracker = {};
    sim.pool = pool;
    CHECK(!step().available);
    sim.missing = 0xCA87839BF9056B37;
    tracker = {};
    CHECK(step().available && tracker.supports(speedKills) && !tracker.supports(focusKills));
    s.dead = true;
    CHECK(!step().available);
    sim = {};
    crowd.clear();
    std::puts("PASS  hostile kill attribution, old bodies, delayed source, melee, headshots, vehicle, drive-by, wildlife and fallback");
}
} // namespace cc

#ifdef CC_KILL_TEST_MAIN
int main() { cc::killTests(); }
#endif
