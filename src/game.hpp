#pragma once
#include "coach.hpp"

namespace cc {
class Game {
public:
    bool ready();
    void poll(Coach& coach, bool force);
    const char* status{"Waiting for story"};
    bool canJump{};
private:
    bool checked{}, supported{}, sampled{};
    U32 lastRead{};
};
} // namespace cc
