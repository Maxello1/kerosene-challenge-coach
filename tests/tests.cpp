#include "sim.hpp"
#include "store.hpp"
#include "kills.hpp"
#include <filesystem>
#include <fstream>
#include <limits>

using namespace cc;
namespace fs = std::filesystem;
namespace {
struct Story {
    Coach c;
    Sample s;
    Story() {
        s.player = {71, 74};
        s.onFoot = s.located = true;
        next(0);
    }
    void next(int level, U32 dt = 100) {
        s.time += dt;
        s.wanted = level;
        c.sample(s);
    }
    void advance(int level, U32 ms) {
        while (ms > 1000) { next(level, 1000); ms -= 1000; }
        next(level, ms);
    }
    const Record& result(unsigned i = migraine) { return c.stats().records[i]; }
};

void timing() {
    for (U32 hz : {20u, 60u, 144u}) {
        Story a;
        a.next(6);
        for (U32 i = 1; i < 360 * hz; ++i) {
            a.next(6, i * 1000 / hz - (i-1) * 1000 / hz);
            CHECK(!a.c.runs[migraine].scored);
        }
        a.next(6, 360000 - a.c.runs[migraine].elapsed);
        CHECK(a.c.runs[migraine].scored && a.result().best == 360000);
        a.advance(6, 22000);
        a.next(1);
        CHECK(a.result().why == Result::target && a.result().best == 382000);
        CHECK(a.result().hits == 1 && a.result().attempts == 1);
    }
    Story b;
    b.s.time = std::numeric_limits<U32>::max() - 15000;
    b.c.havePrev = false;
    b.next(6, 0);
    b.advance(6, 312000);
    for (int i = 0; i < 1800; ++i) b.next(6, 0); // frozen game clock
    CHECK(b.c.runs[migraine].elapsed == 312000);
    b.next(5);
    CHECK(b.result().best == 312000 && b.result().hits == 0 && b.result().why == Result::dropped);
    CHECK(b.c.messages[migraine].find("0:48 short") != std::string::npos);
    b.next(6);
    b.advance(6, 359999);
    b.next(5, 1);
    CHECK(b.result().hits == 0 && b.result().last == 359999);
    CHECK(clockText(1, true) == "0:01" && clockText(359999, true) == "6:00");
    std::puts("PASS  Migraine at 20/60/144 FPS, endurance, 5:12 miss, pause, clock wrap, last millisecond");
}

void interruptions() {
    for (auto cause : {Result::died, Result::arrested, Result::teleported, Result::gap, Result::unavailable, Result::switched, Result::canceled}) {
        Story a;
        a.next(6);
        a.advance(6, 359999);
        U32 dt = 100;
        switch (cause) {
        case Result::died: a.s.dead = true; break;
        case Result::arrested: a.s.arrested = true; break;
        case Result::teleported: a.s.pos.x = 1000; break;
        case Result::gap: dt = 2001; break;
        case Result::unavailable: a.s.player = {}; break;
        case Result::switched: ++a.s.player.b; break;
        case Result::canceled: a.c.cancel(); break;
        default: CHECK(false);
        }
        a.next(6, dt);
        CHECK(a.result().why == cause && a.result().hits == 0 && !a.c.live());
        a.s.dead = a.s.arrested = false;
        a.s.player = {71,74};
        a.next(6);
        CHECK(!a.c.live());
        a.next(0);
        a.next(6);
        CHECK(a.c.live() && a.c.runs[migraine].elapsed == 0);
    }
    Story a;
    a.next(6);
    a.advance(6, 2100);
    a.next(7);
    CHECK(a.result().why == Result::unavailable && !a.result().best);
    a.next(0);
    a.next(6);
    a.next(6, 0xffffffffu);
    CHECK(a.result().why == Result::gap);
    std::puts("PASS  death, arrest, teleport, loading, canceled run, model change, invalid stars, game clock reset");
}

void escapeTests() {
    Story a;
    a.c.pin(escapes, true);
    a.c.pin(warmup, true);
    a.next(1);
    a.advance(1, 20000);
    a.next(3);
    a.advance(3, 11000);
    CHECK(a.result(warmup).hits == 1 && a.c.runs[escapes].active);
    a.next(0);
    a.advance(0, 2999);
    a.s.dead = true;
    a.next(0);
    CHECK(a.result(escapes).hits == 0 && a.result(escapes).why == Result::died);
    a.s.dead = false;
    a.next(0);
    a.next(3);
    a.next(4);
    a.next(3);
    a.next(0);
    a.advance(0, 3000);
    CHECK(!a.result(escapes).hits && a.result(escapes).why == Result::escalated);
    a.next(3);
    a.next(0);
    a.advance(0, 2800);
    a.next(2);
    a.next(1);
    a.next(0);
    a.advance(0, 3000);
    CHECK(a.result(escapes).hits == 1);
    for (unsigned i = 2; i <= 50; ++i) {
        a.next(3);
        a.next(3, 700);
        a.next(0);
        a.advance(0, 3000);
        a.advance(0, 4000);
        CHECK(a.result(escapes).hits == i);
        if (i == 25 || i == 50) CHECK(a.c.messages[escapes].find("milestone") != std::string::npos);
    }
    CHECK(a.c.stats().bestStreak == 50 && a.result(escapes).best == 800);
    CHECK(a.c.completed(escapes));
    a.c.pin(escapes, false);
    a.c.pin(escapes, true);
    a.next(3);
    a.s.arrested = true;
    a.next(0);
    CHECK(!a.c.stats().streak && a.c.stats().bestStreak == 50);
    std::puts("PASS  simultaneous pins, three-star confirmation, re-escalation, streaks and 25/50 milestones");
}

void practiceTests() {
    Story a;
    a.c.pin(warmup, true);
    a.c.mode(true);
    a.c.dirty = false;
    a.next(2);
    a.advance(2, 30000);
    a.next(0);
    CHECK(a.result(warmup).hits == 1 && !a.c.dirty);
    a.c.mode(false);
    CHECK(!a.result(warmup).attempts);
    a.next(6);
    a.advance(6, 31000);
    a.c.pin(migraine, false);
    CHECK(!a.c.runs[migraine].active && a.result(warmup).hits == 1);
    a.c.enable(false);
    a.next(6);
    CHECK(!a.c.live() && !a.c.havePrev);
    a.c.mode(true);
    CHECK(a.result(warmup).hits == 1);
    a.c.enable(true);
    a.c.pin(escapes, true);
    a.next(3);
    a.c.mode(false);
    a.next(3);
    a.next(0);
    a.advance(0, 3200);
    CHECK(!a.result(escapes).hits);
    std::puts("PASS  practice isolation, unpinning, suspend");
}

void activities() {
    Story a;
    a.c.pin(jumps, true);
    a.s.onFoot = false;
    a.s.driverVehicle = {5, 6};
    auto jump = [&](float m) {
        a.s.onWheels = true;
        a.next(0);
        a.s.onWheels = false;
        a.next(0, 50); // partial wheel contact before takeoff
        a.s.airborne = true;
        a.next(0);
        a.s.pos.x += m;
        a.next(0, 300);
        a.s.airborne = false;
        a.s.onWheels = true;
        a.next(0);
        a.s.pos.x += 12;
        a.next(0, 210);
    };
    jump(30);
    CHECK(a.result(jumps).why == Result::shortJump && a.result(jumps).best == 3000);
    for (int i = 0; i < 3; ++i) jump(31);
    CHECK(a.result(jumps).hits == 3 && a.c.flight.chain == 3);
    CHECK(a.c.messages[jumps].find("three in one") != std::string::npos);
    a.s.airborne = true;
    a.next(0);
    a.s.driverVehicle = {7,8};
    a.next(0);
    CHECK(a.result(jumps).why == Result::leftVehicle && !a.c.flight.chain);
    a.s.airborne = false;
    a.next(0);
    a.s.airborne = true;
    a.next(0);
    a.s.wrecked = true;
    a.next(0);
    CHECK(a.result(jumps).why == Result::badLanding && a.result(jumps).hits == 3);

    Story b;
    b.c.pin(tour, true);
    b.s.pos = places[0].p;
    b.next(0); // discontinuity blocks a visit on arrival
    b.advance(0, 6000);
    CHECK(!b.c.stats().visited);
    b.s.pos.y -= 90;
    b.next(0, 1000);
    b.s.pos.y += 90;
    b.next(0, 1000);
    b.advance(0, 2900);
    b.next(1);
    CHECK(!b.c.stats().visited);
    b.s.onFoot = false;
    b.advance(0, 4000);
    CHECK(!b.c.stats().visited);
    b.s.onFoot = true;
    b.next(0);
    b.advance(0, 3000);
    CHECK(b.c.stats().visits() == 1 && b.c.nearby.index != 0);
    for (unsigned i = 1; i < placeCount; ++i) {
        b.s.pos = places[i].p;
        b.c.havePrev = false; // new session, positioned at the next landmark
        b.next(0);
        b.advance(0, 3000);
    }
    CHECK(b.c.stats().visited == allPlaces && b.c.nearby.index == -1);
    b.c.restartTour();
    CHECK(!b.c.stats().visited);
    std::puts("PASS  jump distance at contact, chain, vehicle swap, failed landing, eight landmarks, dwell and teleport rejection");
}

void catalogTests() {
    Story a;
    auto& b = a.c.book;
    unsigned n = 0;
    for (unsigned g = 0; g < std::size(groups); ++g) {
        CHECK(groups[g].start == n && groups[g].size);
        for (unsigned i = 0; i < groups[g].size; ++i, ++n) {
            CHECK(n < entryCount && groupOf(n) == g);
            CHECK(catalog[n].name && *catalog[n].name && catalog[n].help && *catalog[n].help && catalog[n].goal);
            CHECK(catalog[n].rule != category || (catalog[n].group <= 8 && n >= storyCount));
            for (unsigned k = 0; k < n; ++k) CHECK(std::string(catalog[n].name) != catalog[k].name);
        }
    }
    CHECK(n == 142 && storyCount == 80);
    for (unsigned i = 0; i < storyCount; ++i) {
        b.select(i);
        b.action(markDone);
        CHECK(b.completed(8) == i+1);
        if (i == 4) CHECK(b.done(121) && !b.done(101));
    }
    CHECK(b.done(117));
    b.select(1);
    b.action(minusOne);
    CHECK(!b.done(117) && !b.done(101) && b.done(121));
    b.select(goldMedals);
    b.action(logOne);
    CHECK(b.value(goldMedals) == 1 && b.value(silver) == 1 && b.value(bronze) == 1);
    b.action(minusOne);
    CHECK(!b.value(silver) && !b.value(bronze));
    b.select(watches10);
    b.action(markDone);
    CHECK(b.value(watches20) == 10);
    b.select(blast100);
    b.action(logOne);
    CHECK(b.value(blast20) == 1);
    b.select(wantedLevel);
    for (int i = 1; i <= 50; ++i) {
        a.next(3);
        a.next(0);
        a.advance(0, 3000);
        CHECK(b.done(heat) == (i >= 25) && b.done(wantedLevel) == (i == 50));
    }
    a.c.pin(migraine, false);
    b.select(sixStars);
    a.next(6);
    a.advance(6, 360000);
    CHECK(b.done(sixStars));
    std::puts("PASS  complete catalogue, 8 categories, 5/10/80 rewards, medals, watches, explosives, 25/50 clears, Migraine");
}
void guardTests() {
    Story a;
    auto& b = a.c.book;
    a.s.day = 1;
    b.select(11);
    a.next(0);
    b.action(logOne);
    a.s.day++;
    a.next(0);
    CHECK(!b.value(11) && b.hint().find("New game day") == 0);
    b.select(9);
    a.s.health = 100;
    a.next(0);
    b.action(logOne);
    a.next(0);
    --a.s.health;
    a.next(0);
    CHECK(!b.value(9) && b.hint().find("Health dropped") == 0);
    b.select(7);
    b.action(logOne);
    a.s.reloading = true;
    a.next(0);
    CHECK(!b.value(7));
    b.select(copCar);
    b.action(restartRun);
    CHECK(!b.active());
    a.s.driverVehicle = {5, 6};
    a.next(2);
    b.action(restartRun);
    a.next(2);
    a.advance(3, 5000);
    CHECK(b.value(copCar) == 5);
    a.s.driverVehicle.b++;
    a.next(3);
    CHECK(!b.value(copCar) && b.hint().find("Vehicle changed") == 0);
    b.action(restartRun);
    a.next(2);
    a.advance(1, 15000);
    a.next(0);
    CHECK(!b.active() && !b.value(copCar));
    a.next(1);
    b.action(restartRun);
    a.next(2);
    a.advance(2, 300000);
    CHECK(b.done(copCar));
    b.select(bridge);
    a.next(0);
    b.landed(3099);
    b.action(logOne);
    CHECK(!b.value(bridge));
    b.landed(3100);
    b.action(logOne);
    b.action(logOne);
    CHECK(b.value(bridge) == 1);
    a.s.driverVehicle = {};
    a.next(0);
    CHECK(!b.value(bridge));
    b.select(swimmer);
    a.s.swimming = true;
    a.next(0);
    for (int i = 0; i < 10; ++i) { a.s.pos.x += .5f; a.next(0); }
    CHECK(b.value(swimmer) == 5);
    a.s.pos.x += 500;
    a.next(0);
    CHECK(b.value(swimmer) == 5);
    b.select(footTravel);
    a.s.swimming = false;
    a.next(0);
    a.s.pos.x += 1;
    a.next(0);
    CHECK(b.value(footTravel) == 1);
    a.s.day++;
    a.next(0);
    CHECK(!b.value(footTravel));
    b.select(cyclist);
    a.s.driverVehicle = {66, 77};
    a.s.bike = true;
    a.next(0);
    b.action(restartRun);
    a.s.pos.x += 3;
    a.next(0);
    CHECK(b.value(cyclist) == 3);
    b.select(wheelie);
    a.s.speedMps = 30;
    a.next(0);
    b.action(restartRun);
    b.action(logOne);
    CHECK(!b.done(wheelie));
    for (int i = 0; i < 135; ++i) { a.s.pos.x += 3; a.next(0); }
    b.action(logOne);
    CHECK(b.done(wheelie));
    b.select(copTow);
    a.next(0);
    b.action(restartRun);
    a.s.speedMps = 0;
    a.advance(0, 1000);
    CHECK(!b.active() && !b.done(copTow));
    b.select(128);
    b.action(restartRun);
    a.next(0);
    a.advance(0, 60000);
    b.action(restartRun);
    a.advance(0, 60000);
    CHECK(b.value(128) == 1 && !b.active());
    std::puts("PASS  daily rollover, damage, reload, cop vehicle continuity, jump confirmation, travel filters");
}
void files() {
    fs::create_directories(L"build/sim");
    fs::current_path(L"build/sim");
    const auto path = L"case-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64());
    CHECK(fs::create_directory(path));
    fs::current_path(path);
    Story a;
    Store one;
    one.open(L"records", a.c.profile);
    CHECK(one.writable());
    a.next(6);
    a.advance(6, 312000);
    a.next(4);
    a.c.pin(escapes, true);
    one.save(a.c);
    CHECK(one.writable() && !a.c.dirty);
    Store two;
    Coach reload;
    two.open(L"records", reload.profile);
    CHECK(reload.profile.pinned(escapes) && reload.stats().records[migraine].best == 312000);
    HANDLE lock = CreateFileW(L"records\\records.dat", GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    CHECK(lock != INVALID_HANDLE_VALUE);
    reload.pin(jumps, true);
    two.save(reload);
    CHECK(!two.writable());
    CloseHandle(lock);
    Store three;
    three.open(L"records", reload.profile);
    CHECK(three.writable() && !reload.profile.pinned(jumps));
    std::ofstream("records/records.dat", std::ios::binary) << "bad";
    three.open(L"records", reload.profile);
    CHECK(!three.writable());
    reload.pin(jumps, true);
    three.save(reload);
    CHECK(fs::file_size("records/records.dat") == 3);
    Story b;
    Store saved;
    saved.open(L"journal", b.c.profile, &b.c.book);
    b.c.book.select(131);
    b.c.book.action(logOne);
    b.c.book.select(0);
    b.c.book.action(logOne);
    saved.save(b.c);
    Coach reopened;
    saved.open(L"journal", reopened.profile, &reopened.book);
    CHECK(saved.writable() && reopened.book.focus() == 0 && reopened.book.value(131) == 1);
    CHECK(!reopened.book.value(0) && reopened.book.bestText() == "Best  1");
    std::ofstream("journal/challenges.dat", std::ios::binary) << "bad";
    saved.open(L"journal", reopened.profile, &reopened.book);
    CHECK(!saved.writable());
    reopened.book.action(logOne);
    reopened.pin(tour, true);
    saved.save(reopened);
    CHECK(fs::file_size("journal/challenges.dat") == 3 && fs::file_size("journal/records.dat") == 132);
    std::puts("PASS  record round trip, locked destination, damaged file preservation");
}
} // namespace

int main() {
    killTests();
    timing();
    interruptions();
    escapeTests();
    practiceTests();
    activities();
    catalogTests();
    guardTests();
    files();
    integration();
    std::puts("All Challenge Coach checks passed.");
}
