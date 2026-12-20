#include "kills.hpp"
#include <nativecaller.h>
#include <algorithm>

namespace cc {
namespace {
// Read-only natives from ViceHook 0.20.0. Entity arguments and results are
// two cells, including the killer. A model key uses all 64 bits.
constexpr uint64_t exists = 0xD1F0E9882BD42914, ped = 0xD225B15A307E896E,
    dead = 0x18AFB44582A4E077, hp = 0x158C3F087DC97878, maxHp = 0x92E8F3C3EA28A89F,
    isPlayer = 0x73934974EDACB3CB, human = 0x566D8862467FF9E2, fighting = 0x9959D871B7A60E03,
    killedBy = 0x147B8D736C3749B2, cause = 0x4D2D23A6E9001BD5, headshot = 0xCA87839BF9056B37,
    meleeWeapon = 0x2BDFBF256A6C7C23, driveBy = 0xE4070D404D3F7933, gun = 0x114246A28FA41D68,
    model = 0x6DEF2C9A2589560C;

bool isAlligator(Entity actor) {
    // a_c_alligator_01 and crr_alligator_american_m_00 through _02.
    switch (vh::invoke<uint64_t>(model, actor)) {
    case 0xE16499EB1B7A6734: case 0xD824844D21A18524:
    case 0x2BAC3FDB15AB81A9: case 0xCC163C23E5B4C53A: return true;
    default: return false;
    }
}
bool present(Entity actor) {
    return actor.valid() && vh::invoke<bool>(exists, actor) && vh::invoke<bool>(ped, actor);
}
bool down(Entity actor, bool useHealth) {
    // Build 1794606036 can leave defeated NPCs at 6-10 HP. Kerosene's
    // isKilled uses 20 HP on actors with >60 max. Avoid mass calls to
    // IS_PED_DEAD_OR_DYING, known to hang this build on crowds.
    if (vh::invoke<bool>(dead, actor)) return true;
    return useHealth && vh::invoke<int>(hp, actor) <= 20 && vh::invoke<int>(maxHp, actor, FALSE) > 60;
}
} // namespace

void KillTracker::check() {
    checked = true;
    base = nativeExists(exists) && nativeExists(ped) && nativeExists(dead) &&
           nativeExists(isPlayer) && nativeExists(killedBy);
    combat = nativeExists(fighting) && nativeExists(human);
    animal = nativeExists(model) != FALSE;
    head = nativeExists(headshot) != FALSE;
    melee = nativeExists(cause) && nativeExists(meleeWeapon);
    drive = nativeExists(cause) && nativeExists(driveBy) && nativeExists(gun);
    health = nativeExists(hp) && nativeExists(maxHp);
}

bool KillTracker::supports(unsigned id) const {
    if (!base) return false;
    if (id == gators) return animal;
    if (!combat) return false;
    switch (id) {
    case speedKills: case vehicleKills: return true;
    case focusKills: return head;
    case meleeCombat: case meleeKills: return melee;
    case driveBys: return drive;
    default: return false;
    }
}

void KillTracker::reset() {
    watched = {};
    credited = {};
    nextCredit = 0;
    firingFrom = player = {};
    cursor = firedAt = lastScan = 0;
}

KillBatch KillTracker::poll(const Sample& now, bool enabled, bool hunt) {
    KillBatch result;
    if (!enabled || !now.player.valid() || now.dead || now.arrested) {
        if (player.valid()) reset();
        return result;
    }
    if (!checked) check();
    if (!base || !(hunt ? animal : combat)) return result;
    if (player != now.player || huntMode != hunt || now.time - lastScan > 1000) reset();
    result.available = true;
    if (player.valid() && now.time - lastScan < 100) return result;
    player = now.player;
    huntMode = hunt;
    lastScan = now.time;

    // Discover at most 32 fresh candidates per tenth of a game second.
    // Already identified combatants are checked every pass, including
    // when the pool is larger than the enumeration buffer.
    Entity pool[512];
    const int count = worldGetAll(VH_WORLD_PEDS, pool, static_cast<int>(std::size(pool)));
    if (count < 0) {
        reset();
        return {};
    }
    const Entity me{player.a, player.b};
    if (!hunt && drive && now.driverVehicle.valid() && count > 0 && vh::invoke<bool>(driveBy, me)) {
        firedAt = now.time;
        firingFrom = now.driverVehicle;
    }
    if (now.driverVehicle != firingFrom || now.time - firedAt > 400) firingFrom = {};

    for (auto& w : watched) {
        if (!w.actor.valid()) continue;
        const Entity actor{w.actor.a, w.actor.b};
        if (!present(actor)) { w = {}; continue; }
        if (!down(actor, health)) {
            if (hunt || vh::invoke<bool>(fighting, actor, me)) w.activeAt = now.time;
            w.pending = false;
            // Hostility flickers during pursuit. As on Kerosene's minimap,
            // keep a short memory of the last positive combat check.
            if (now.time - w.activeAt >= 4000) w = {};
            continue;
        }
        if (!w.pending) {
            if (now.time - w.activeAt >= 4000) { w = {}; continue; }
            w.pending = true;
            w.downAt = now.time;
            w.car = now.driverVehicle;
            w.driveBy = firingFrom.valid();
        }
        // Health alone never scores. Wait briefly for a source to resolve.
        const Entity source = vh::invoke<Entity>(killedBy, actor);
        if (!source.valid() && now.time - w.downAt < 500) continue;
        const bool ranOver = w.car.valid() && source == Entity{w.car.a, w.car.b};
        const bool shotFromCar = w.driveBy;
        w = {};
        if (source != me && !ranOver) continue;
        credited[nextCredit++ % credited.size()] = {actor.a, actor.b};
        if (hunt) { ++result.alligators; continue; }
        ++result.enemies;
        if (ranOver) { ++result.vehicle; continue; }
        if (head && vh::invoke<bool>(headshot, actor)) ++result.headshots;
        if (melee || (shotFromCar && drive)) {
            const Hash weapon = vh::invoke<Hash>(cause, actor);
            if (weapon && melee && vh::invoke<bool>(meleeWeapon, weapon)) ++result.melee;
            else if (weapon && drive && shotFromCar && vh::invoke<bool>(gun, weapon)) ++result.driveBy;
        }
    }

    const unsigned size = std::min(static_cast<unsigned>(count), static_cast<unsigned>(std::size(pool)));
    for (unsigned i = 0; i < std::min(size, 32u); ++i) {
        const auto actor = pool[cursor++ % size];
        if (!actor.valid() || actor == me) continue;
        const Ref ref{actor.a, actor.b};
        if (std::any_of(credited.begin(), credited.end(), [&](Ref previous) { return !(previous != ref); })) continue;
        if (std::any_of(watched.begin(), watched.end(), [&](const Watch& w) { return !(w.actor != ref); })) continue;
        const auto slot = std::find_if(watched.begin(), watched.end(), [](const Watch& w) { return !w.actor.valid(); });
        if (slot == watched.end()) break;
        if (!present(actor)) continue;
        if (hunt ? !isAlligator(actor) : !vh::invoke<bool>(fighting, actor, me)) continue;
        if (vh::invoke<bool>(isPlayer, actor) || (!hunt && !vh::invoke<bool>(human, actor))) continue;
        // A body already in the scene when the goal is pinned is never a kill.
        if (down(actor, health)) continue;
        slot->actor = ref;
        slot->activeAt = now.time;
    }
    return result;
}
} // namespace cc
