#include "coach.hpp"
#include <algorithm>
#include <cmath>

namespace cc {
namespace {
using std::to_string;
std::string quantity(unsigned id, U32 n) {
    switch (catalog[id].rule) {
    case cash: case bank: return "$" + to_string(n);
    case metres: case fastDistance: return to_string(n) + " m";
    case speed: return to_string(n) + " mph";
    case wantedTime: case chase: return clockText(n * 1000);
    case minutes: return to_string(n) + " min";
    default: return to_string(n);
    }
}
U32 jumpLimit(unsigned id) {
    return id == bridge ? jumpGoalCm : id == superJump ? 1500u : id == 79 ? 2286u : 0u;
}
U32 runMetres(unsigned id) { return id == copTow ? 1610u : 403u; }
}

bool Book::wants(unsigned i) const {
    if (!pinned() || done(focus())) return false;
    return (i == migraine && focus() == sixStars) ||
           (i == escapes && (focus() == heat || focus() == wantedLevel)) ||
           (i == jumps && jumpLimit(focus()));
}
bool Book::needsVehicle() const {
    if (!pinned() || done(focus())) return false;
    return (catalog[focus()].flags & driver) || focus() == cyclist || focus() == topSpeed || wants(jumps)
           || needsModel() || needsKills();
}
bool Book::needsKills() const {
    switch (focus()) {
    case speedKills: case meleeCombat: case driveBys: case gators: case focusKills: case meleeKills: case vehicleKills:
        return !done(focus());
    default: return false;
    }
}
bool Book::needsModel() const {
    return focus() == bulldozer || focus() == ambulance || focus() == pumper || focus() == ridgway;
}
bool Book::needsAmmo() const {
    return (focus() == grenades || focus() == molotovs) && !done(focus());
}

Progress& Book::row(unsigned id) { return (training ? practice : saved).entries[id]; }
U32 Book::value(unsigned id) const {
    const auto& e = catalog[id];
    if (e.rule == category) return std::min(e.goal, completed(e.group));
    return journal().entries[id].amount;
}
unsigned Book::completed(unsigned group) const {
    const unsigned start = group == 8 ? 0 : groups[group].start;
    const unsigned end = group == 8 ? storyCount : start + groups[group].size;
    unsigned count = 0;
    for (unsigned i = start; i < end; ++i) if (done(i)) ++count;
    return count;
}

void Book::record(unsigned id, U32 amount) {
    auto& p = row(id);
    const auto goal = catalog[id].goal;
    amount = std::min(amount, goal);
    if (amount == p.amount) return;
    const auto before = p.amount;
    p.amount = amount;
    p.best = std::max(p.best, amount);
    if (catalog[id].flags & daily) p.day = day;
    const auto rule = catalog[id].rule;
    // Keep frequent movement samples in memory between checkpoints.
    const bool distance = rule == metres || rule == fastDistance;
    if (!training && (!distance || amount / 100 != before / 100 || !amount || amount == goal)) dirty = true;
    if (id == focus() && amount == goal) {
        running = false;
        hidden = false;
        recap = successMs;
        last.clear();
        alert.clear();
    } else if (id == focus() && before == goal) {
        hidden = false;
        recap = 0;
    }
}

void Book::detected(unsigned count) {
    if (!count || done(focus())) return;
    if (!running && catalog[focus()].guarded()) {
        begin();
        fresh = false; // The current sample is the start of this timed window.
    }
    record(focus(), value(focus()) + count);
}
void Book::restored() {
    recap = 0;
    autoKills = false;
    hidden = pinned() && (done(focus()) ||
        (catalog[focus()].guarded() && journal().entries[focus()].best && !value(focus())));
}
void Book::begin() {
    hidden = false;
    recap = 0;
    running = fresh = true;
    timer = 0;
    fraction = 0;
    last.clear();
}
void Book::stop(const char* cause) {
    if (pinned() && running && !done(focus()) && catalog[focus()].guarded()) {
        record(focus(), 0);
        last = cause;
        hidden = false;
        recap = 4500;
        alert.clear();
    }
    running = fresh = false;
    timer = peak = candidate = stationary = 0;
    fraction = 0;
}
void Book::interrupt(Result why) {
    stop(reason(why));
    wanted = validVehicle = false;
}
void Book::mode(bool value) {
    stop("Mode changed");
    training = value;
    restored();
    last.clear();
    alert.clear();
    bankRead = false;
}
void Book::select(unsigned id) {
    if (id > entryCount) return;
    if (id == focus()) {
        if (pinned() && !done(id) && hidden) { hidden = false; last.clear(); }
        return;
    }
    stop("Unpinned");
    saved.focus = id;
    recap = 0;
    hidden = pinned() && done(id);
    autoKills = false;
    dirty = true;
    last.clear();
    alert.clear();
    bankRead = validVehicle = false;
    step = pinned() && (catalog[id].rule == cash || catalog[id].rule == bank || catalog[id].rule == metres)
        ? (catalog[id].goal >= 10000 ? 1000u : 100u) : 1u;
}

void Book::sync(const Coach& c) {
    const auto& stats = c.stats().records;
    for (const auto i : {heat, wantedLevel}) {
        if (stats[escapes].hits > value(i)) record(i, stats[escapes].hits);
    }
    if (stats[migraine].hits && !done(sixStars)) record(sixStars, catalog[sixStars].goal);
}
void Book::landed(U32 cm) {
    const auto limit = jumpLimit(focus());
    if (!limit || !cm || done(focus())) return;
    candidate = cm;
    if (cm >= limit) alert = distanceText(cm / 100.f) + " / Confirm the landing with Log progress";
    else last = distanceText(cm / 100.f) + " / too short";
}

void Book::action(BookAction a) {
    if (!pinned()) { alert = "Select a story challenge or unlock first"; return; }
    const auto id = focus();
    const auto& e = catalog[id];
    if (a == unpin) { select(entryCount); return; }
    if (e.rule == category) { alert = "Log the individual story challenges first"; return; }
    if (a == chooseStep) {
        step = step > e.goal / 10 || step >= 100000 ? 1u : step * 10;
        alert = "Log amount / " + stepText();
        return;
    }
    if (e.rule == wantedTime || e.rule == clears) {
        alert = "Wanted progress is read from Personal records";
        return;
    }
    if (a == restartRun) {
        if (done(id)) { alert = "Completed / Use Subtract progress to correct"; return; }
        if (e.rule == minutes) {
            if (running) { stop("Paused"); alert = "Paused / Whole minutes saved"; }
            else if (!done(id)) { begin(); alert = "Timing / Press Start again to pause"; }
            return;
        }
        if ((e.flags & driver) && !validVehicle) { alert = "Get in the driver's seat first"; return; }
        if (id == copCar && !wanted) { alert = "Start in a stolen police vehicle while wanted"; return; }
        stop("Reset");
        record(id, 0);
        begin();
        alert = std::string(e.name) + " / Ready";
        return;
    }
    if (a == logOne && done(id)) { alert = "Already recorded"; return; }
    if (a == logOne && (e.flags & startFirst) && !running) { alert = "Use Start / reset run first"; return; }
    if (a == logOne && (e.flags & driver) && !validVehicle) { alert = "Get in the driver's seat first"; return; }
    if (a == logOne && jumpLimit(id)) {
        if (candidate < jumpLimit(id)) { alert = "Waiting for a qualifying landing"; return; }
        candidate = 0;
    }
    if (a == logOne && id == topSpeed && peak < e.goal) { alert = "Reach 175 mph first"; return; }
    if (a == logOne && e.rule == measuredRun && candidate < runMetres(id)) { alert = "Cover the full distance first"; return; }
    if (a == logOne && (e.rule == chase || e.rule == fastDistance || (e.rule == bank && bankRead))) {
        alert = "Coach measures this goal while pinned";
        return;
    }
    if (a == logOne && !running && e.guarded()) begin();
    const U32 before = value(id);
    const U32 amount = a == markDone || (id == topSpeed && a == logOne) ? e.goal :
                       a == minusOne ? before - std::min(before, step) : std::min(e.goal, before + step);
    last.clear();
    if (!done(id)) { hidden = false; recap = 0; }
    record(id, amount);
    if (amount > before && a == logOne && id == bridge) record(superJump, value(superJump) + 1);
    if (id == blast20 || id == blast100 || id == watches10 || id == watches20) {
        const auto other = id == blast20 ? blast100 : id == blast100 ? blast20 : id == watches10 ? watches20 : watches10;
        if (id == blast100 || id == watches20 || amount > value(other) || value(other) == before) record(other, amount);
        else if (value(other) > e.goal) record(id, e.goal);
    }
    if (id == goldMedals || id == silver || id == bronze) {
        // A gold counts toward both lesser medal requirements. Corrections
        // change the same totals without dropping below higher-tier counts.
        auto adjust = [&](unsigned target) {
            U32 v = value(target);
            v = amount >= before ? v + (amount - before) : v - std::min(v, before - amount);
            record(target, std::max(value(target == silver ? goldMedals : silver), v));
        };
        if (id == goldMedals) adjust(silver);
        if (id != bronze) adjust(bronze);
        record(silver, std::max(value(goldMedals), value(silver)));
        record(bronze, std::max(value(silver), value(bronze)));
    }
    if (!training) dirty = true;
    if (!done(id)) alert = std::string(e.name) + " / " + progress(id);
}
void Book::addDistance(double metresMoved) {
    fraction += metresMoved;
    const auto whole = static_cast<U32>(fraction);
    fraction -= whole;
    if (whole) record(focus(), value(focus()) + whole);
}

void Book::sample(const Coach& c, const Sample& now, U32 dt) {
    if (recap) {
        recap -= std::min(dt, recap);
        if (!recap) hidden = true;
    }
    sync(c);
    day = now.day;
    validVehicle = now.driverVehicle.valid();
    wanted = now.wanted > 0;
    if (!pinned()) return;
    const unsigned id = focus();
    const auto& e = catalog[id];
    auto& p = row(id);
    if (done(id)) return;
    const auto& old = c.prev;
    if ((e.flags & daily) && day) {
        if (p.amount && p.day && p.day != day) {
            stop("New game day");
            record(id, 0);
            last = "New game day";
        }
        p.day = day;
    }
    if (running) {
        if (e.flags & driver) {
            if (!validVehicle || (!fresh && old.driverVehicle != now.driverVehicle)) { stop("Vehicle changed"); return; }
        }
        if ((e.flags & noDamage) && now.health >= 0 && old.health > now.health) { stop("Health dropped"); return; }
        if (id == 7 && now.reloading) { stop("Reloaded"); return; }
        if (id == copCar && !wanted) { stop("Wanted level dropped"); return; }
        if (!fresh) timer = std::min(timer + dt, 86400000u);
        fresh = false;
        if (e.rule == minutes && timer >= 60000) {
            timer -= 60000;
            record(id, value(id) + 1);
        }
        if (e.seconds && timer >= e.seconds * 1000) {
            stop("Time expired");
            if (!now.kills) return;
        }
    }
    if (needsKills()) {
        autoKills = now.killSignal;
        if (autoKills && (id != driveBys || validVehicle)) detected(now.kills);
        if (id == meleeCombat && now.kills && autoKills)
            record(meleeKills, value(meleeKills) + now.kills);
    }
    if (needsModel() && validVehicle) {
        // Full 64-bit model keys. Police variants need extra context and stay manual.
        const auto m = now.vehicleModel;
        if ((id == bulldozer && m == 0xDB4399E43A1C19DEull) || (id == ambulance && m == 0x4987C27AFC041E6Dull) ||
            (id == pumper && m == 0x9F174535F0776A5Bull) || (id == ridgway && m == 0x4F0A932DE35A0E73ull))
            detected(1);
    }
    if (needsAmmo() && now.throwable && now.throwable == old.throwable && now.rounds >= 0 &&
        old.rounds == now.rounds + 1 && (now.equipped == now.throwable || old.equipped == now.throwable))
        detected(1);
    if (id == copCar && running) record(id, timer / 1000);
    if (e.rule == measuredRun && running && candidate < runMetres(id)) {
        stationary = now.speedMps >= 0 && now.speedMps < .2f ? stationary + dt : 0;
        if (stationary >= 500) { stop("Vehicle stopped"); return; }
    }
    if (id == nestEgg) {
        bankRead = now.checking >= 0;
        if (bankRead) record(id, static_cast<U32>(now.checking));
    }
    if (id == topSpeed && validVehicle && now.speedMps >= 0)
        peak = std::max(peak, static_cast<U32>(now.speedMps / .44704f));
    if (id == throttled) {
        if (!validVehicle || now.speedMps <= 44.704f) {
            if (running) stop("Below 100 mph");
            return;
        }
        if (!running) { begin(); fresh = false; return; }
    }
    if (id == 83 || id == 84 || id == 77) {
        if ((now.falling || now.freefall) && now.height > 0)
            peak = std::max(peak, static_cast<U32>(now.height * 10));
        if (peak && !now.falling && !now.freefall && now.onFoot && now.height >= 0 && now.height < 2) {
            candidate = peak;
            peak = 0;
            if (candidate >= (id == 83 ? 120u : id == 84 ? 915u : 8047u))
                alert = "Height reached / Confirm conditions with Log progress";
        }
    }
    if (!dt || !now.located || !old.located) return;
    const bool same = validVehicle && !(now.driverVehicle != old.driverVehicle);
    const float d = std::hypot(now.pos.x - old.pos.x, now.pos.y - old.pos.y);
    if (e.rule == measuredRun && running && same && d <= dt * .17f && candidate < runMetres(id)) {
        fraction += d;
        candidate = static_cast<U32>(fraction);
        if (candidate >= runMetres(id)) alert = "Distance reached / Confirm conditions with Log progress";
    }
    if (id == footTravel && now.onFoot && old.onFoot && !now.swimming && !old.swimming && d <= dt * .018f)
        addDistance(d);
    if (id == swimmer && now.swimming && old.swimming && d <= dt * .014f) addDistance(d);
    if (id == cyclist && same && now.bike && old.bike && d <= dt * .05f) addDistance(d);
    if (id == throttled && running && same && old.speedMps > 44.704f && d <= dt * .17f)
        addDistance(d);
}

std::string Book::progress(unsigned id) const {
    return quantity(id, value(id)) + " / " + quantity(id, catalog[id].goal);
}
std::string Book::amountText() const {
    if (!pinned()) return {};
    if (catalog[focus()].seconds && running) return progress(focus());
    if (catalog[focus()].rule == measuredRun && !done(focus())) return to_string(candidate) + " m";
    if (focus() == topSpeed && !done(focus())) return "Peak";
    return quantity(focus(), value(focus()));
}
std::string Book::title() const { return pinned() ? catalog[focus()].name : "Choose a goal"; }
std::string Book::stepText() const { return pinned() ? quantity(focus(), step) : "--"; }
std::string Book::bestText() const {
    if (!pinned() || catalog[focus()].rule == category) return {};
    return "Best  " + quantity(focus(), journal().entries[focus()].best);
}
std::string Book::status() const {
    if (!pinned()) return "No selection";
    const auto& e = catalog[focus()];
    if (done(focus())) return "LOGGED";
    if (!last.empty() && !running) return "RETRY";
    if (!running && (e.flags & startFirst)) return "START RUN";
    if (e.seconds && running) return clockText(e.seconds * 1000 - timer, true) + " LEFT";
    if (e.rule == bank && !bankRead) return "Manual log";
    if (needsKills()) return autoKills ? "Auto + log" : "Manual log";
    return method(focus());
}
std::string Book::detail() const {
    if (!pinned()) return {};
    const auto id = focus();
    if (id == topSpeed && !done(id)) return quantity(id, peak);
    if (catalog[id].rule == measuredRun && !done(id)) return "of " + to_string(runMetres(id)) + " m";
    if (jumpLimit(id) && candidate) return distanceText(candidate / 100.f);
    if (id == 83 || id == 84 || id == 77) return distanceText((peak ? peak : candidate) / 10.f);
    if (catalog[id].seconds && running) return clockText(timer);
    if (catalog[id].rule == minutes && running) return clockText(timer);
    return "of " + quantity(id, catalog[id].goal);
}
std::string Book::hint() const {
    if (!pinned()) return "Select a story challenge or cheat goal";
    const unsigned id = focus();
    if (done(id)) return "Logged locally / Check Progress in GTA";
    if (!last.empty() && !running) return last + " / Try again";
    if (id == speedKills && !autoKills) return "Log 3 enemy kills in 30 seconds with your shortcut";
    if (jumpLimit(id) && candidate >= jumpLimit(id)) return "Confirm location with Log progress";
    if (catalog[id].rule == measuredRun && candidate >= runMetres(id)) return "Confirm conditions with Log progress";
    if (id == 42 || id == 44) return value(id) < catalog[id].goal / 2 ? "Log sidearms first" : "Now log longarms";
    if (id == 16) return "County " + to_string(value(id) / 2 + 1) + " / " + to_string(value(id) % 2) + " of 2 stores";
    if (id == copCar) return running ? "Stay wanted in this police vehicle" : "Start while wanted in a stolen police car";
    if (id == topSpeed) return peak >= 175 ? "Confirm car, truck or motorcycle" : "Peak speed / Reach 175 mph";
    if (id == throttled) return "Maintain over 100 mph for 2 miles";
    if (id == nestEgg && !bankRead) return "Balance unavailable / Log manually";
    if (catalog[id].rule == category) {
        const auto g = catalog[id].group;
        for (unsigned i = g == 8 ? 0 : g * 10; i < (g == 8 ? 80 : (g + 1) * 10); ++i)
            if (!done(i)) return std::string("Next / ") + catalog[i].name;
    }
    return catalog[id].help;
}
} // namespace cc
