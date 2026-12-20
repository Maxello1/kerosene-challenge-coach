#include "game.hpp"
#include "nativecaller.h"
#include <cmath>

namespace cc {
namespace {
// Read-only ViceHook calls. IDs from SDK 0.20.0 / GTA VI NativeDB build 1794606036.
// GET_PLAYER_WANTED_LEVEL takes the player index (Kerosene's engine_vicehook.cpp),
// not the generated wrapper's two-cell ped. A wanted event requests a fresh read.
constexpr uint64_t gameTimer = 0x582C0998B0981713, playerPed = 0x6471F11FF69D8A77,
    exists = 0xD1F0E9882BD42914, playerIndex = 0x26A8372BB81C7A4F, wanted = 0xF6740262543ACD06,
    dead = 0x7736AFC7CCE82124, arrest = 0xBA0129776F5F60C5, cuffed = 0x436EF97A8B1AA64C,
    fadedOut = 0x20D007B80AB8D37F, coords = 0x6C660BB25792A0F9, onFoot = 0x4C80A64DFE011982,
    inVehicle = 0xE2DA35F466854298, car = 0xE5D157829F6B52FE, occupant = 0x8F49AC9944BF22DD,
    inAir = 0xB68DFF497791C813, wheels = 0xD69AB11FF2A2EE6A, water = 0x53BB98DC221A3EDA,
    upsideDown = 0xBE5526B5EF621C25;

bool present(Entity e) { return e.valid() && vh::invoke<bool>(exists, e); }

Sample read(U32 time, bool wantJump) {
    Sample s;
    s.time = time;
    const auto p = vh::invoke<Entity>(playerPed);
    if (!present(p)) return s;
    s.player = {p.a, p.b};
    s.dead = vh::invoke<bool>(dead, p, TRUE);
    if (s.dead) return s;
    s.arrested = vh::invoke<bool>(arrest, p) || vh::invoke<bool>(cuffed, p);
    if (s.arrested || vh::invoke<bool>(fadedOut)) return s;
    const int index = vh::invoke<int>(playerIndex);
    if (index < 0 || index > 31) return s;
    s.wanted = vh::invoke<int>(wanted, index);
    Entity mover = p;
    if (wantJump && vh::invoke<bool>(inVehicle, p, FALSE, FALSE, FALSE)) {
        const auto v = vh::invoke<Entity>(car, p, FALSE);
        if (present(v) && vh::invoke<Entity>(occupant, v, -1) == p) {
            mover = v;
            s.driverVehicle = {v.a, v.b};
            s.airborne = vh::invoke<bool>(inAir, v);
            s.onWheels = vh::invoke<bool>(wheels, v);
            s.wrecked = vh::invoke<bool>(water, v) || vh::invoke<bool>(upsideDown, v);
        }
    }
    const auto pos = vh::invoke<Vector3>(coords, mover, FALSE);
    s.pos = {pos.x, pos.y};
    s.located = std::isfinite(pos.x) && std::isfinite(pos.y) &&
                std::abs(pos.x) < 50000 && std::abs(pos.y) < 50000;
    s.onFoot = vh::invoke<bool>(onFoot, p);
    return s;
}
} // namespace

bool Game::ready() {
    if (checked) return supported;
    const auto version = getGameVersion();
    if (!version) return false;
    checked = true;
    if (version != 1794606036u) { status = "Requires GTA 1.0.2.1"; return false; }
    for (auto id : {gameTimer, playerPed, exists, playerIndex, wanted, dead, arrest, cuffed, fadedOut, coords, onFoot}) {
        if (!nativeExists(id)) { status = "Missing game native"; return false; }
    }
    canJump = true;
    for (auto id : {inVehicle, car, occupant, inAir, wheels, water, upsideDown})
        if (!nativeExists(id)) canJump = false;
    supported = true;
    return true;
}

void Game::poll(Coach& coach, bool force) {
    if (!coach.enabled || !ready()) return;
    const auto now = vh::invoke<U32>(gameTimer);
    const bool trackJump = canJump && coach.pinned(jumps);
    const U32 interval = trackJump ? 30u : coach.live() || coach.prev.wanted > 0 ? 100u : 250u;
    if (!force && sampled && now - lastRead < interval) return;
    lastRead = now;
    sampled = true;
    const auto s = read(now, trackJump);
    coach.sample(s);
    status = s.dead ? "Player died" : s.arrested ? "Arrested" : !coach.havePrev ? "Waiting for story" :
             !canJump ? "Jumps unavailable" : coach.live() ? "Attempt active" : "Ready";
}
} // namespace cc
