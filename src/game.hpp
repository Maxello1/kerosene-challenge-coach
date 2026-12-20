#pragma once
#include "coach.hpp"
#include "kills.hpp"

namespace cc {
class Game {
public:
    bool ready();
    enum Source : unsigned { automatic, playerPedSource, playerIndexSource, scoreSource, eventSource };
    inline static constexpr const char* sources[]{"Auto", "Player ped", "Player index", "Wanted score", "Kerosene events"};
    Source source{automatic};
    void poll(Coach& coach, bool force);
    void wantedEvent(int level);
    void clearEvent() { pending = lastEvent = -1; }
    std::string signal{"Waiting"};
    std::string details{"Waiting"};
    const char* status{"Waiting for story"};
    bool canJump{};
private:
    bool checked{}, supported{}, sampled{};
    bool hasPool{}, hasAmmo{}, hasModel{};
    unsigned lastFocus{entryCount};
    KillTracker observer;
    bool hasIndex{}, hasScore{}, hasArrest{}, hasCuffs{}, hasFade{}, hasCoords{}, hasFoot{};
    int pending{-1}, lastLevel{-2}, lastEvent{-1};
    int stars(U32 time, Ref player);
    bool canDrive{}, hasDay{}, hasHealth{}, hasSwimming{}, hasBike{}, hasSpeed{}, hasReload{}, hasBalance{}, hasFall{};
    Sample read(U32 time, bool wantJump, const Book& book);
    U32 lastRead{};
};
} // namespace cc
