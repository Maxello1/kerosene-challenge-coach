#include "coach.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace cc {
namespace {
constexpr U32 recapMs = 4500;
float distance(Point a, Point b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}
const char* compass(Point from, Point to) {
    constexpr const char* names[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    const float angle = std::atan2(to.x - from.x, to.y - from.y);
    return names[static_cast<unsigned>(std::lround(angle * 1.273239545f) + 8) % 8];
}
U32 addTime(U32 old, U32 dt) { return std::min(old, 86400000u - dt) + dt; }
} // namespace

const char* reason(Result result) {
    static constexpr const char* names[] = {
        "No previous attempt", "Target reached", "Wanted level dropped", "Player died",
        "Arrested", "Exceeded three stars", "Player changed", "Teleported",
        "Signal lost", "Clock interrupted", "Canceled", "Below 31 m",
        "Landing failed", "Vehicle changed", "Stop visited"
    };
    static_assert(std::size(names) == static_cast<U32>(Result::count));
    return names[static_cast<U32>(result)];
}

std::string clockText(U32 ms, bool roundUp) {
    const U32 s = ms / 1000 + (roundUp && ms % 1000 ? 1u : 0u);
    char out[32];
    std::snprintf(out, sizeof out, "%u:%02u", s / 60, s % 60);
    return out;
}

std::string distanceText(float m) {
    char out[32];
    if (m >= 1000) std::snprintf(out, sizeof out, "%.1f km", m / 1000.f);
    else std::snprintf(out, sizeof out, "%.1f m", std::floor(m * 10.f + 0.0001f) / 10.f);
    return out;
}

unsigned Stats::visits() const {
    unsigned n = 0;
    for (U32 mask = visited; mask; mask &= mask - 1) ++n;
    return n;
}

bool Coach::live() const {
    for (const Run& r : runs) if (r.active && !r.scored) return true;
    return book.active();
}
bool Coach::completed(unsigned i) const {
    if (replay & (1u << i)) return false;
    if (i == tour) return stats().visited == allPlaces;
    if (i == escapes) return stats().records[i].hits >= 50;
    return (i == migraine || i == warmup) && stats().records[i].hits != 0;
}

void Coach::message(unsigned i, const std::string& value) {
    if (profile.alerts) messages[i] = std::string(practice ? "Practice / " : "") + goals[i].name + " - " + value;
}

void Coach::pin(unsigned i, bool yes) {
    if (i >= goalCount || yes == profile.pinned(i)) return;
    if (yes) profile.pins |= 1u << i;
    else profile.pins &= ~(1u << i);
    if (yes && completed(i) && i != tour) replay |= 1u << i;
    if (!yes) replay &= ~(1u << i);
    runs[i] = {};
    if (i == jumps) flight = {};
    if (i == tour) nearby.dwell = 0;
    dirty = true;
}

void Coach::enable(bool yes) {
    if (enabled == yes) return;
    if (!yes) book.interrupt(Result::canceled);
    enabled = yes;
    runs = {};
    flight = {};
    nearby = {};
    havePrev = false;
    messages = {};
}

void Coach::mode(bool trainingOnly) {
    if (practice == trainingOnly) return;
    const bool midChase = havePrev && prev.wanted > 0;
    practice = trainingOnly;
    replay = 0;
    book.mode(practice);
    runs = {};
    // Do not turn the last seconds of a practice escape into a timed record.
    if (midChase && !practice) runs[escapes].blocked = true;
    flight = {};
    nearby = {};
    havePrev = false;
    messages = {};
}

void Coach::restartTour() {
    scores().visited = 0;
    nearby = {};
    runs[tour] = {};
    changed();
}

void Coach::cancel() {
    interrupt(Result::canceled);
}

// A result is written once. Remaining at six stars after the target keeps the
// endurance clock going but never awards a second success on the same chase.
void Coach::finish(unsigned i, Result why, U32 value, bool counted) {
    auto& run = runs[i];
    auto& s = scores();
    auto& rec = s.records[i];
    const bool success = why == Result::target || why == Result::visited;
    if (success) replay &= ~(1u << i);
    const bool alreadyShown = run.scored;
    if (!run.scored) {
        rec.last = value;
        rec.why = why;
        if (counted) {
            ++rec.attempts;
            if (success) ++rec.hits;
            if (i == escapes) {
                if (success) {
                    if (!rec.best || value < rec.best) rec.best = value;
                    s.bestStreak = std::max(s.bestStreak, ++s.streak);
                } else s.streak = 0;
            } else if (i != tour) {
                rec.best = std::max(value, rec.best);
            }
        }
        std::string note = reason(why);
        if (i == escapes && success) {
            note = std::to_string(rec.hits) + " escapes";
            if (rec.hits == 25 || rec.hits == 50) note += " / milestone reached";
        } else if (i == jumps && counted) {
            note = distanceText(value / 100.f) + (success ? " / landed" : " / short");
            if (success && flight.chain == 3) note += " / three in one vehicle";
        } else if (i == tour && success) {
            note = std::string(places[value].name) + " / " + std::to_string(s.visits()) + " of " + std::to_string(placeCount);
        } else if (!success && goals[i].targetMs && value < goals[i].targetMs) {
            note += " / " + clockText(goals[i].targetMs - value, true) + " short";
        }
        message(i, note);
    } else if (counted) {
        rec.best = std::max(rec.best, value);
        rec.last = value;
    }
    run = {};
    run.recap = alreadyShown ? 0u : success ? successMs : recapMs;
    changed();
}

void Coach::interrupt(Result why) {
    book.interrupt(why);
    const bool loss = why == Result::died || why == Result::arrested;
    for (unsigned i : {migraine, escapes, warmup}) {
        auto& run = runs[i];
        if (run.active) {
            finish(i, why, run.elapsed, loss);
            run.blocked = true;
        }
    }
    if (flight.flying) finish(jumps, why, 0, false);
    flight = {};
    nearby = {};
    if (why == Result::teleported) skipPlace = -2; // must leave the arrival area
    havePrev = false;
}

void Coach::hold(unsigned i, U32 dt, int stars) {
    auto& run = runs[i];
    const auto& goal = goals[i];
    if (completed(i) && !run.active) return;
    if (stars < static_cast<int>(goal.stars)) {
        if (run.active) finish(i, Result::dropped, run.elapsed, true);
        run.blocked = false;
        return;
    }
    if (run.blocked) return;
    if (!run.active) {
        run = {};
        run.active = true;
        message(i, "Timer started");
        return;
    }
    const U32 before = run.elapsed;
    run.elapsed = addTime(before, dt);
    if (run.scored) return;
    if (run.elapsed >= goal.targetMs) {
        const U32 time = i == warmup ? goal.targetMs : run.elapsed;
        finish(i, Result::target, time, true);
        run.active = i == migraine; // Continue the PB privately on the same chase.
        run.scored = true;
        run.elapsed = time;
    } else if (before < goal.targetMs / 2 && run.elapsed >= goal.targetMs / 2) {
        message(i, "Halfway");
    } else if (before < goal.targetMs - 10000 && run.elapsed >= goal.targetMs - 10000) {
        message(i, "10 seconds left");
    }
}

void Coach::escape(U32 dt, int stars) {
    auto& r = runs[escapes];
    if (stars > 3) {
        if (r.active) finish(escapes, Result::escalated, r.elapsed, true);
        r.blocked = true;
    } else if (!r.active) {
        if (!stars) r.blocked = false;
        if (stars == 3 && !r.blocked) {
            r = {};
            r.active = true;
            message(escapes, "Lose all stars without reaching four");
        }
    } else if (stars == 0) {
        // Count only consecutive clear samples, never a one-frame zero or a death.
        if (prev.wanted == 0) r.clear += dt;
        else r.elapsed = addTime(r.elapsed, dt);
        if (r.clear >= clearMs) finish(escapes, Result::target, r.elapsed, true);
    } else {
        r.elapsed = addTime(r.elapsed, dt + r.clear);
        r.clear = 0;
    }
}

void Coach::jump(const Sample& now, U32 dt) {
    auto& f = flight;
    if (now.driverVehicle != f.car || !now.driverVehicle.valid() || !now.located || now.wrecked) {
        if (f.flying) finish(jumps, now.wrecked ? Result::badLanding : Result::leftVehicle, 0, false);
        f = {};
        if (!now.driverVehicle.valid() || !now.located || now.wrecked) return;
        f.car = now.driverVehicle;
    }
    if (!f.flying) {
        if (now.onWheels && !now.airborne) {
            f.grounded = true;
            f.offWheelsMs = 0;
            f.launch = now.pos;
        } else if (f.grounded && now.airborne) {
            f.grounded = false;
            f.flying = true;
            f.age = f.settling = f.cm = 0;
            f.landed = false;
            runs[jumps].recap = 0;
        } else if (f.grounded) {
            // Front wheels can leave a ramp before the rear wheels.
            f.offWheelsMs += dt;
            if (f.offWheelsMs > 150) f.grounded = false;
        }
        return;
    }
    f.age += dt;
    if (f.age > 12000 || distance(f.launch, now.pos) > 1200) {
        finish(jumps, Result::badLanding, 0, false);
        f = {};
        return;
    }
    if (!now.airborne && !f.landed) {
        // Fix distance at first contact. Braking or rolling after landing adds nothing.
        if (f.age < 250) { f.flying = false; return; }
        f.landed = true;
        f.cm = static_cast<U32>(distance(f.launch, now.pos) * 100.f);
    }
    if (!f.landed) {
        f.cm = static_cast<U32>(distance(f.launch, now.pos) * 100.f);
        return;
    }
    if (!now.onWheels || now.airborne) { f.settling = 0; return; }
    if (f.settling == 0) { f.settling = 1; return; }
    f.settling += dt;
    if (f.settling <= 200) return;
    if (f.cm >= jumpGoalCm) ++f.chain;
    book.landed(f.cm);
    finish(jumps, f.cm >= jumpGoalCm ? Result::target : Result::shortJump, f.cm, true);
    f.flying = false;
    f.grounded = true;
    f.offWheelsMs = 0;
    f.launch = now.pos;
}

void Coach::updateNearby(Point p) {
    int index = -1;
    float best = 1e9f;
    for (unsigned i = 0; i < placeCount; ++i) {
        if (stats().visited & (1u << i)) continue;
        const float d = distance(p, places[i].p);
        if (d < best) { best = d; index = static_cast<int>(i); }
    }
    if (index < 0) { nearby = {}; return; }
    if (index != nearby.index) nearby.dwell = 0;
    nearby.index = index;
    nearby.meters = best;
    nearby.direction = compass(p, places[index].p);
}

void Coach::explore(const Sample& now, U32 dt) {
    if (!now.located) { nearby = {}; return; }
    const int old = nearby.index;
    updateNearby(now.pos);
    const int i = nearby.index;
    if (skipPlace == -2) skipPlace = nearby.meters <= 75 ? i : -1;
    if (skipPlace >= 0 && distance(now.pos, places[skipPlace].p) > 75) skipPlace = -1;
    if (!pinned(tour) || i < 0 || i == skipPlace || nearby.meters > 75 ||
        !now.onFoot || now.wanted != 0) { nearby.dwell = 0; return; }
    if (old == i && prev.onFoot && prev.wanted == 0 && distance(prev.pos, places[i].p) <= 75)
        nearby.dwell += dt;
    if (nearby.dwell >= clearMs) {
        scores().visited |= 1u << i;
        finish(tour, Result::visited, static_cast<U32>(i), true);
        updateNearby(now.pos);
    }
}

std::string Coach::suggestion() const {
    if (!enabled) return "Tracking off";
    if (stats().visited == allPlaces) return "Tour complete";
    if (nearby.index < 0) return "Waiting for position";
    if (skipPlace == nearby.index) return "Leave the area and return";
    if (prev.wanted) return "Lose wanted stars first";
    return std::string(places[nearby.index].name) + " / " + nearby.direction + " " + distanceText(nearby.meters);
}

void Coach::sample(const Sample& now) {
    if (!enabled) return;
    // Unsigned subtraction tolerates the 32-bit game clock crossing zero.
    const U32 dt = havePrev ? now.time - prev.time : 0;
    for (auto& r : runs) r.recap -= std::min(dt, r.recap);
    if (now.dead || now.arrested) {
        interrupt(now.dead ? Result::died : Result::arrested);
        return;
    }
    if (!now.player.valid() || now.wanted < 0 || now.wanted > 6) {
        if (havePrev) interrupt(Result::unavailable);
        return;
    }
    if (havePrev && (now.player != prev.player || dt > 2000 ||
        (now.located && prev.located && distance(prev.pos, now.pos) > 45.f + dt * 0.21f))) {
        interrupt(now.player != prev.player ? Result::switched : dt > 2000 ? Result::gap : Result::teleported);
        return;
    }
    if (pinned(migraine) || runs[migraine].scored) hold(migraine, dt, now.wanted);
    if (pinned(warmup)) hold(warmup, dt, now.wanted);
    if (pinned(escapes) && !completed(escapes)) escape(dt, now.wanted);
    if (pinned(jumps)) jump(now, dt);
    book.sample(*this, now, dt);
    explore(now, dt);
    prev = now;
    havePrev = true;
}
} // namespace cc
