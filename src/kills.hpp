#pragma once
#include "coach.hpp"

namespace cc {
struct KillBatch {
    bool available{};
    unsigned enemies{}, headshots{}, vehicle{}, melee{}, driveBy{}, alligators{};
};

// One observer per game session. Native calls run on the script thread only.
class KillTracker {
public:
    KillBatch poll(const Sample& now, bool enabled, bool hunt = false);
    bool supports(unsigned id) const;
    void reset();
private:
    struct Watch {
        Ref actor{};
        U32 activeAt{}, downAt{};
        Ref car{};
        bool pending{}, driveBy{};
    };
    std::array<Watch, 32> watched{};
    std::array<Ref, 32> credited{};
    Ref player{}, firingFrom{};
    U32 lastScan{}, firedAt{};
    unsigned cursor{}, nextCredit{};
    bool huntMode{}, checked{}, base{}, combat{}, animal{}, head{}, melee{}, drive{}, health{};
    void check();
};

void killTests();
} // namespace cc
