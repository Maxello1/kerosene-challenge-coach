#include "game.hpp"
#include "nativecaller.h"
#include <cmath>
#include <cstdio>

namespace cc {
namespace {
// Read-only ViceHook calls. IDs from SDK 0.20.0 / GTA VI NativeDB build 1794606036.
constexpr uint64_t wantedScore = 0xB7E09B7422A029FE;
constexpr uint64_t modelKey = 0x6DEF2C9A2589560C, currentWeapon = 0x465FE2ABC5781BB4,
    ammoType = 0xCD94608B80152C74, ammoByType = 0xAA86B93EC62DDFCE;

bool bicycle(uint64_t model) {
    // Kerosene model keys for BMX, Cruiser, Crusher, Scorcher, Aerobike, Lombike and Erode.
    switch (model) {
    case 0x70D54E4D43616BCBull: case 0xC90B5928E300DA7Full: case 0x475005FA83394E3Eull:
    case 0xB8A9409BD69C586Cull: case 0xC6886898E7AAE4AFull: case 0x51FE21298AB08763ull:
    case 0x80E3E11FE143AFD4ull: return true;
    default: return false;
    }
}
constexpr uint64_t dayOfMonth = 0x3ABB7F5A20D02869, month = 0x86154E53D2BB1703,
    entityHealth = 0x158C3F087DC97878, swimming = 0xED6A4B3D621CD89C, bike = 0x94C74948338D2A83,
    entitySpeed = 0x5ACC207E04945AEF, reloading = 0x739BA6AEDB4EFF39, statInt = 0x37FD10C1898043D5,
    heightAboveGround = 0x5F709C16F2C4A451, falling = 0x0E3B205C046D5EFD, freefall = 0xF0E3EDFF82317425;
constexpr uint64_t gameTimer = 0x582C0998B0981713, playerPed = 0x6471F11FF69D8A77,
    exists = 0xD1F0E9882BD42914, playerIndex = 0x26A8372BB81C7A4F, wanted = 0xF6740262543ACD06,
    dead = 0x7736AFC7CCE82124, arrest = 0xBA0129776F5F60C5, cuffed = 0x436EF97A8B1AA64C,
    fadedOut = 0x20D007B80AB8D37F, coords = 0x6C660BB25792A0F9, onFoot = 0x4C80A64DFE011982,
    inVehicle = 0xE2DA35F466854298, car = 0xE5D157829F6B52FE, occupant = 0x8F49AC9944BF22DD,
    inAir = 0xB68DFF497791C813, wheels = 0xD69AB11FF2A2EE6A, water = 0x53BB98DC221A3EDA,
    upsideDown = 0xBE5526B5EF621C25;

bool present(Entity e) { return e.valid() && vh::invoke<bool>(exists, e); }

bool validStars(int value) { return value >= 0 && value <= 6; }
int fromScore(int value) {
    if (value < 0 || value > 20000) return -1;
    constexpr int thresholds[]{1, 400, 1000, 5000, 9500, 17011};
    int n = 0;
    for (int threshold : thresholds) if (value >= threshold) ++n;
    return n;
}
} // namespace

void Game::wantedEvent(int level) {
    if (validStars(level)) pending = level;
}

int Game::stars(U32 time, Ref player) {
    // ViceHook's and Kerosene's event watchers use the two-cell ped. Some
    // builds also support the player index used by the Kerosene visuals.
    const Entity p{player.a, player.b};
    const int ped = vh::invoke<int>(wanted, p);
    const int index = hasIndex ? vh::invoke<int>(playerIndex) : -1;
    const int byIndex = index >= 0 && index < 32 ? vh::invoke<int>(wanted, index) : -1;
    const int score = hasScore ? vh::invoke<int>(wantedScore, p) : -1;
    const int byScore = fromScore(score);
    int level = -1;
    const char* via = "Unavailable";
    if (pending >= 0) lastEvent = pending;
    if (source == playerPedSource || source == playerIndexSource || source == scoreSource) {
        const int chosen = source == scoreSource ? byScore : source == playerPedSource ? ped : byIndex;
        if (validStars(chosen)) { level = chosen; via = sources[source]; }
    } else if (source == eventSource && lastEvent >= 0) {
        level = lastEvent;
        via = "Kerosene";
    } else if (pending >= 0) {
        level = pending;
        via = "Kerosene";
    } else if (lastEvent > 0 && lastEvent == byScore && ped == 0 && byIndex <= 0) {
        level = byScore;
        via = "Event + score";
    } else if (validStars(ped) && ped == byIndex) {
        level = ped;
        via = "ViceHook";
    } else if (byScore >= 0 && (byScore == ped || byScore == byIndex) &&
               (byScore > 0 || (ped <= 0 && byIndex <= 0))) {
        level = byScore;
        via = "Score match";
    } else if (validStars(ped) && (ped || !validStars(byIndex))) {
        level = ped;
        via = "Player ped";
    } else if (validStars(byIndex)) {
        level = byIndex;
        via = "Index";
    } else if (byScore >= 0) {
        level = byScore;
        via = "Score";
    }
    // Auto consumes an event once. A persistent event reading requires
    // score corroboration or an explicit selection of the event source.
    if (lastLevel != level || pending >= 0) {
        char line[180];
        std::snprintf(line, sizeof line, "[Challenge Coach] t=%u stars=%d via=%s event=%d ped=%d index=%d score=%d",
                      time, level, via, pending, ped, byIndex, score);
        logLine(line);
    }
    pending = -1;
    lastLevel = level;
    const auto number = [](int v) { return v < 0 ? std::string("-") : std::to_string(v); };
    signal = number(level) + " / 6  " + via;
    details = "P " + number(ped) + "  I " + number(byIndex) + "  E " + number(lastEvent) + "  S " + number(score);
    return level;
}

Sample Game::read(U32 time, bool wantJump, const Book& book) {
    Sample s;
    s.time = time;
    const auto p = vh::invoke<Entity>(playerPed);
    if (!present(p)) {
        signal = details = "Waiting for player";
        clearEvent();
        return s;
    }
    s.player = {p.a, p.b};
    s.wanted = stars(time, s.player);
    s.dead = vh::invoke<bool>(dead, p, TRUE);
    if (s.dead) { clearEvent(); return s; }
    s.arrested = (hasArrest && vh::invoke<bool>(arrest, p)) || (hasCuffs && vh::invoke<bool>(cuffed, p));
    if (s.arrested) { clearEvent(); return s; }
    if (hasFade && vh::invoke<bool>(fadedOut)) { clearEvent(); s.player = {}; return s; }
    const unsigned id = book.focus();
    if (book.pinned()) {
        const auto flags = catalog[id].flags;
        if (hasDay && (flags & daily)) {
            const int d = vh::invoke<int>(dayOfMonth);
            const int m = vh::invoke<int>(month);
            if (m >= 0 && m <= 12 && d > 0 && d <= 31) s.day = static_cast<U32>(m * 32 + d);
        }
        if (hasHealth && (flags & noDamage)) s.health = vh::invoke<int>(entityHealth, p);
        if (hasSwimming && (id == swimmer || id == footTravel)) s.swimming = vh::invoke<bool>(swimming, p);
        if (hasBike && !hasModel && id == cyclist) s.bike = vh::invoke<bool>(bike, p);
        if (hasAmmo && book.needsAmmo()) {
            s.throwable = id == grenades ? 0xC24E18BFu : 0x517AB3F0u;
            alignas(16) uint64_t weapon[2]{};
            vh::invoke<uint64_t>(currentWeapon, p, weapon, 0, FALSE);
            s.equipped = static_cast<U32>(weapon[0]);
            const auto type = vh::invoke<U32>(ammoType, p, s.throwable);
            if (type) s.rounds = vh::invoke<int>(ammoByType, p, type);
        }
        if (hasReload && id == 7) s.reloading = vh::invoke<bool>(reloading, p);
        if (hasFall && (id == 83 || id == 84 || id == 77)) {
            s.falling = vh::invoke<bool>(falling, p);
            s.freefall = vh::invoke<bool>(freefall, p);
            const float height = vh::invoke<float>(heightAboveGround, p, FALSE);
            if (std::isfinite(height) && height >= 0 && height < 20000) s.height = height;
        }
        if (hasBalance && id == nestEgg && !book.done(id)) {
            // Same scoped BuckMe checking stat and padded buffers as ViceMenu.
            alignas(16) uint64_t stat[4]{0xf910bc27, 0xb3634b85};
            alignas(16) int64_t result[2]{};
            if (vh::invoke<BOOL>(statInt, reinterpret_cast<uint64_t>(stat), reinterpret_cast<uint64_t>(result))
                && result[0] >= 0) s.checking = result[0] > 1500000 ? 1500000 : static_cast<int>(result[0]);
        }
    }
    Entity mover = p;
    if ((wantJump || (canDrive && book.needsVehicle())) && vh::invoke<bool>(inVehicle, p, FALSE, FALSE, FALSE)) {
        const auto v = vh::invoke<Entity>(car, p, FALSE);
        if (present(v) && vh::invoke<Entity>(occupant, v, -1) == p) {
            mover = v;
            s.driverVehicle = {v.a, v.b};
            if (hasModel && (book.needsModel() || id == cyclist)) {
                s.vehicleModel = vh::invoke<uint64_t>(modelKey, v);
                s.bike = bicycle(s.vehicleModel);
            }
            if (hasSpeed && (id == throttled || id == topSpeed || id == copTow || id == wheelie)) {
                const float speedReading = vh::invoke<float>(entitySpeed, v);
                if (std::isfinite(speedReading) && speedReading >= 0 && speedReading <= 500) s.speedMps = speedReading;
            }
            if (wantJump) {
                s.airborne = vh::invoke<bool>(inAir, v);
                s.onWheels = vh::invoke<bool>(wheels, v);
                s.wrecked = vh::invoke<bool>(water, v) || vh::invoke<bool>(upsideDown, v);
            }
        }
    }
    if (!hasCoords) return s;
    const auto pos = vh::invoke<Vector3>(coords, mover, FALSE);
    s.pos = {pos.x, pos.y};
    s.located = std::isfinite(pos.x) && std::isfinite(pos.y) &&
                std::abs(pos.x) < 50000 && std::abs(pos.y) < 50000;
    s.onFoot = hasFoot && vh::invoke<bool>(onFoot, p);
    return s;
}
bool Game::ready() {
    if (checked) return supported;
    const auto version = getGameVersion();
    if (!version) return false;
    checked = true;
    if (version != 1794606036u) { status = "Requires GTA 1.0.2.1"; return false; }
    for (auto id : {gameTimer, playerPed, exists, wanted, dead}) {
        if (!nativeExists(id)) { status = "Missing game native"; return false; }
    }
    hasIndex = nativeExists(playerIndex) != FALSE;
    hasPool = getHookFeature("worldGetAll") > 0;
    hasAmmo = nativeExists(currentWeapon) && nativeExists(ammoType) && nativeExists(ammoByType);
    hasModel = nativeExists(modelKey) != FALSE;
    hasScore = nativeExists(wantedScore) != FALSE;
    hasArrest = nativeExists(arrest) != FALSE;
    hasCuffs = nativeExists(cuffed) != FALSE;
    hasFade = nativeExists(fadedOut) != FALSE;
    hasCoords = nativeExists(coords) != FALSE;
    hasFoot = nativeExists(onFoot) != FALSE;
    hasDay = nativeExists(dayOfMonth) && nativeExists(month);
    hasHealth = nativeExists(entityHealth) != FALSE;
    hasBike = nativeExists(bike) != FALSE;
    hasSwimming = nativeExists(swimming) != FALSE;
    hasSpeed = nativeExists(entitySpeed) != FALSE;
    hasReload = nativeExists(reloading) != FALSE;
    hasBalance = nativeExists(statInt) != FALSE;
    hasFall = nativeExists(falling) && nativeExists(freefall) && nativeExists(heightAboveGround);
    canDrive = nativeExists(inVehicle) && nativeExists(car) && nativeExists(occupant);
    canJump = hasCoords && canDrive;
    for (auto id : {inAir, wheels, water, upsideDown})
        if (!nativeExists(id)) canJump = false;
    supported = true;
    return true;
}

void Game::poll(Coach& coach, bool force) {
    if (!coach.enabled || !ready()) return;
    const auto now = vh::invoke<U32>(gameTimer);
    const bool trackJump = canJump && coach.pinned(jumps);
    const U32 interval = trackJump ? 30u : 100u;
    if (!force && sampled && now - lastRead < interval) return;
    lastRead = now;
    sampled = true;
    auto s = read(now, trackJump, coach.book);
    const unsigned id = coach.book.focus();
    if (lastFocus != id || !coach.havePrev) observer.reset();
    lastFocus = id;
    const auto batch = observer.poll(s, hasPool && coach.book.needsKills(), id == gators);
    s.killSignal = batch.available && observer.supports(id);
    switch (id) {
    case speedKills: s.kills = batch.enemies; break;
    case meleeCombat: case meleeKills: s.kills = batch.melee; break;
    case focusKills: s.kills = batch.headshots; break;
    case vehicleKills: s.kills = batch.vehicle; break;
    case driveBys: s.kills = batch.driveBy; break;
    case gators: s.kills = batch.alligators; break;
    }
    coach.sample(s);
    status = s.dead ? "Player died" : s.arrested ? "Arrested" :
             s.player.valid() && s.wanted < 0 ? "No star signal" : !coach.havePrev ? "Waiting for story" :
             !canJump ? "Jumps unavailable" : coach.live() ? "Attempt active" : "Ready";
}
} // namespace cc
