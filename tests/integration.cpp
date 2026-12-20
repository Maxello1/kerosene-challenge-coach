#include "sim.hpp"
#include "catalog.hpp"
#include <kerosene_addon.h>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace cc { void combatScene(int deaths); }

namespace {
namespace fs = std::filesystem;
using U32 = uint32_t;
Sim& s = *simulation();
struct Item {
    void* user{};
    KeroToggleFn toggle{};
    KeroActionFn action{};
    KeroTextFn info{};
    int value{};
};
struct Harness {
    KeroTickFn tick{};
    KeroIntFn source{};
    void* user{};
    std::map<std::string, Item> rows;
    std::map<U32, KeroEventFn> events;
    std::vector<std::string> notices;
    KeroHudDescV1 desc{};
    KeroHotkeyDescV1 shortcut{}, logKey{};
    std::map<KeroItem, std::string> labels, descriptions;
    bool visible{};
    float height{};
    U32 flags{}, menu{}, handle{};
    std::string group;
    std::ostringstream scene;
    KeroItem row(const std::string& name, Item item) {
        rows[name] = item;
        return ++handle;
    }
    void toggle(const char* label, bool yes) {
        auto& i = rows.at(label);
        i.value = yes;
        i.toggle(i.user, yes);
    }
    void act(const char* label) {
        auto& i = rows.at(label);
        i.action(i.user);
    }
    std::string info(const char* label) {
        const auto& i = rows.at(label);
        char out[128]{};
        i.info(i.user, out, sizeof out);
        return out;
    }
    void event(U32 type) {
        const KeroEventV1 e{sizeof e, type, 0, nullptr, 0};
        events.at(type)(nullptr, &e);
    }
    void wanted(int level, U32 size = sizeof(KeroWantedEventV1)) {
        KeroWantedEventV1 change{level, s.wanted};
        const KeroEventV1 e{sizeof e, KEROSENE_EVENT_WANTED_CHANGED, 0, &change, size};
        events.at(e.type)(nullptr, &e);
    }
    std::string paint(U32 mode = 0) {
        scene.str("");
        KeroHudFrameV1 f{};
        f.size = sizeof f;
        f.flags = mode;
        f.width = desc.width;
        f.height = height;
        desc.draw(desc.user, &f);
        return scene.str();
    }
    void step(U32 delta = 100) {
        s.time += delta;
        tick(user, delta * .001);
    }
    void advance(U32 time) {
        while (time >= 100) { step(); time -= 100; }
        if (time) step(time);
    }
} h;

KeroseneApiV1 apiTable() {
    KeroseneApiV1 a{};
    a.size = sizeof a;
    a.abi_major = 1;
    a.abi_minor = 3;
    a.game_build = s.version;
    a.context = &h;
    a.register_tick = [](void*, KeroTickFn fn, void* user) -> int32_t { h.tick = fn; h.user = user; return 0; };
    a.get_state = [](void*) { return h.flags; };
    a.subscribe = [](void*, U32 type, KeroEventFn fn, void*) -> int32_t { h.events[type] = fn; return 1; };
    a.notify = [](void*, const char* text) { h.notices.emplace_back(text); };
    a.menu_create = [](void*, const char*) { return ++h.menu; };
    a.add_header = [](void*, KeroMenu menu, const char* name) {
        if (menu == 2) h.group = std::string(name) + "/";
        return ++h.handle;
    };
    a.add_toggle = [](void*, KeroMenu, const char* name, const char*, int32_t v, KeroToggleFn fn, void* u) {
        return h.row(name, {u, fn, nullptr, nullptr, v});
    };
    a.add_link = [](void*, KeroMenu, const char*, const char*, KeroMenu) { return ++h.handle; };
    a.add_list = [](void*, KeroMenu, const char*, const char*, const char* const*, U32 n, int32_t, KeroIntFn fn, void*) {
        CHECK(n == 5);
        h.source = fn;
        return ++h.handle;
    };
    a.add_action = [](void*, KeroMenu page, const char* name, const char*, KeroActionFn fn, void* u) {
        return h.row(page > 3 && std::string(name) == "Migraine" ? "Unlock/Migraine" : name, {u, nullptr, fn});
    };
    a.add_info = [](void*, KeroMenu m, const char* name, const char*, KeroTextFn fn, void* u) {
        return h.row((m == 2 ? h.group : "") + name, {u, nullptr, nullptr, fn});
    };
    a.item_set_toggle = [](void*, KeroItem, int32_t) -> int32_t { return 0; };
    a.item_set_label = [](void*, KeroItem k, const char* t) -> int32_t { h.labels[k] = t; return 0; };
    a.item_set_description = [](void*, KeroItem k, const char* t) -> int32_t { h.descriptions[k] = t; return 0; };
    a.hud_create = [](void*, const KeroHudDescV1* d) -> KeroHud { h.desc = *d; h.height = d->height; return 1; };
    a.hud_set_visible = [](void*, KeroHud, int32_t v) -> int32_t { h.visible = v != 0; return 0; };
    a.hud_redraw = [](void*, KeroHud) -> int32_t { return 0; };
    a.hud_set_size = [](void*, KeroHud, float, float height) -> int32_t { h.height = height; return 0; };
    a.draw_box = [](void*, float x, float y, float w, float ht, const KeroBoxStyleV1* b) {
        CHECK(x >= 0 && y >= 0 && x+w <= h.desc.width && y+ht <= h.height);
        h.scene << "box " << x << " " << y << " " << w << " " << ht << " " << b->fill << " " << b->radius << "\n";
    };
    a.draw_poly = [](void*, const float* p, U32 n, U32 color) {
        h.scene << "poly " << color;
        for (U32 i = 0; i < n*2; ++i) h.scene << " " << p[i];
        h.scene << "\n";
    };
    a.draw_text_ex = [](void*, float x, float y, const char* text, const KeroTextStyleV1* st) {
        CHECK(x > 0 && x < h.desc.width && y > 0 && y < h.height);
        h.scene << "text " << x << " " << y << " " << st->font_size << " " << st->color << " " << st->font << " "
                << st->flags << " " << st->max_width << " " << text << "\n";
    };
    a.register_hotkey = [](void*, const KeroHotkeyDescV1* key) -> KeroHotkey {
        if (std::string(key->id) == "log-progress") { h.logKey = *key; return 1; }
        h.shortcut = *key;
        return 2;
    };
    a.add_hotkey_row = [](void*, KeroMenu, KeroHotkey) { return ++h.handle; };
    return a;
}

void WINAPI script(void*) { s.script(); }
bool has(const std::string& str, const char* part) { return str.find(part) != std::string::npos; }
unsigned starCount(const std::string& scene) {
    unsigned n = 0;
    for (auto pos = scene.find("poly "); pos != std::string::npos; pos = scene.find("poly ", pos + 5)) ++n;
    return n;
}

HMODULE load() {
    const auto dll = LoadLibraryW(fs::absolute("ChallengeCoach.asi").c_str());
    CHECK(dll && s.script && s.keyboard && s.unload);
    return dll;
}
void release(HMODULE dll) {
    s.unload();
    CHECK(FreeLibrary(dll) && !s.script && !s.keyboard);
}

template<class T> T get(HMODULE dll, const char* name) {
    FARPROC f = GetProcAddress(dll, name);
    CHECK(f);
    T result;
    static_assert(sizeof f == sizeof result);
    std::memcpy(&result, &f, sizeof f);
    return result;
}

void standalone() {
    s = {};
    auto dll = load();
    s.hostFiber = ConvertThreadToFiber(nullptr);
    void* runner = CreateFiber(0, script, nullptr);
    CHECK(s.hostFiber && runner);
    SwitchToFiber(runner);
    CHECK(s.draws == 0 && s.calls > 0);
    s.keyboard('C', 0, 0, 0, TRUE, FALSE, FALSE);
    SwitchToFiber(runner);
    CHECK(s.draws && s.blocked == VH_BLOCK_KEYBOARD);
    auto key = [&](DWORD k, BOOL alt = FALSE) {
        s.keyboard(k, 0, 0, 0, alt, FALSE, FALSE);
        SwitchToFiber(runner);
    };
    key(VK_UP);
    key(VK_RETURN);
    key(VK_DOWN);
    key(VK_RIGHT);
    key(VK_DOWN);
    key(VK_RETURN);
    key('L', TRUE);
    CHECK(std::string(s.last).find("Melee Combat") != std::string::npos);
    key(VK_UP);
    key(VK_UP);
    key(VK_UP);
    key(VK_RETURN); // unpin
    key(VK_BACK);
    s.notices = 0;
    s.keyboard(VK_ESCAPE, 0, 0, 0, 0, 0, 0);
    s.draws = s.blocked = 0;
    SwitchToFiber(runner);
    CHECK(!s.draws && !s.blocked);
    s.time = 500;
    s.wanted = 6;
    SwitchToFiber(runner);
    CHECK(s.draws > 10 && s.notices == 1);
    DeleteFiber(runner);
    CHECK(ConvertFiberToThread());
    release(dll);
    std::puts("PASS  ViceHook-only fiber, Alt+C, menu close, game input release, automatic HUD");
}

void catalogTest() {
    CHECK(h.logKey.callback && h.menu == 3 + std::size(cc::groups));
    CHECK(h.labels.size() == cc::entryCount);
    h.toggle("Practice mode", true);
    for (unsigned i = 0; i < cc::entryCount; ++i) {
        const auto& goal = cc::catalog[i];
        const auto title = std::string(goal.name);
        h.act(i == cc::sixStars ? "Unlock/Migraine" : goal.name);
        h.step();
        CHECK(h.info("Pinned goal") == title);
        CHECK(h.descriptions.begin()->second == goal.help);
        CHECK(!h.info("Goal progress").empty());
        if (has(h.info("Goal progress"), "LOGGED")) CHECK(!h.visible);
        else CHECK(has(h.paint(), goal.name));
        if (goal.rule != cc::clears && goal.rule != cc::wantedTime && goal.rule != cc::category) {
            h.act("Mark complete");
            CHECK(has(h.info("Goal progress"), "LOGGED"));
        }
    }
    CHECK(h.info("Story / unlocks") == "80 / 80    59 / 62");
    h.toggle("Practice mode", false);
    CHECK(h.info("Story / unlocks") == "0 / 80    0 / 62");
    h.act("Speed Kills");
    h.logKey.callback(nullptr, 1, KEROSENE_HOTKEY_DOWN);
    h.step();
    CHECK(has(h.paint(), "1 / 3") && has(h.paint(), "0:30 LEFT"));
    h.advance(11000);
    h.logKey.callback(nullptr, 1, KEROSENE_HOTKEY_DOWN);
    CHECK(has(h.paint(), "2 / 3") && has(h.paint(), "0:19 LEFT"));
    std::ofstream("../combat.txt") << h.paint();
    h.advance(19000);
    CHECK(has(h.paint(), "Time expired") && has(h.info("Goal progress"), "0 / 3"));
    CHECK(h.height == 46);
    h.advance(4500);
    CHECK(!h.visible && h.paint().empty());
    const auto oldPed = s.ped;
    cc::combatScene(0);
    h.step();
    h.step();
    cc::combatScene(1);
    h.step();
    CHECK(h.visible && has(h.paint(), "1 / 3"));
    h.advance(500);
    CHECK(has(h.paint(), "1 / 3"));
    cc::combatScene(3);
    h.step();
    CHECK(has(h.paint(), "LOGGED") && h.height == 36 && starCount(h.paint()) == 1);
    h.advance(2800);
    CHECK(!h.visible && has(h.info("Goal progress"), "3 / 3"));
    cc::combatScene(-1);
    s.ped = oldPed;
    h.step();
    h.step();
    h.act("All Explosive Weapons");
    s.rounds = 5;
    s.equipped = 0xC24E18BF;
    h.step();
    s.rounds--;
    h.step();
    s.rounds = 0;
    h.step();
    CHECK(has(h.info("Goal progress"), "1 / 100"));
    h.act("HVY Bulldozer");
    s.car = {12,41};
    s.model = 0xDB4399E43A1C19DEull;
    h.step();
    CHECK(has(h.info("Goal progress"), "LOGGED"));
    h.act("Pro Cyclist");
    h.step();
    s.pos.x += 3;
    h.step();
    CHECK(has(h.info("Goal progress"), "0 m /"));
    s.model = 0x70D54E4D43616BCBull;
    h.step();
    s.pos.x += 3;
    h.step();
    CHECK(has(h.info("Goal progress"), "3 m /"));
    s.car = {};
    h.act("Nest Egg");
    h.step();
    CHECK(has(h.paint(), "$1500"));
    h.act("Throttled");
    s.car = {12, 41};
    s.speed = 55.f;
    h.step();
    s.pos.x += 6;
    h.step();
    CHECK(has(h.info("Goal progress"), "6 m /"));
    s.speed = 44.f;
    h.step();
    CHECK(has(h.paint(), "Below 100 mph"));
    h.act("Top Speed");
    s.speed = 80.f;
    h.step();
    CHECK(has(h.paint(), "178 mph"));
    s.car = {};
    h.act("Foot Travel");
    h.step();
    s.pos.x += 1;
    h.step();
    CHECK(has(h.info("Goal progress"), "1 m /"));
    h.act("Fisheye");
    h.act("Log progress");
    h.act("Log progress");
    h.act("Subtract progress");
    CHECK(has(h.info("Goal progress"), "1 / 100"));
    h.act("Unpin challenge");
    CHECK(!h.visible);
    std::puts("PASS  142 menu selections, completed cards hidden, attribution, milestones, bike, vehicle model and throwables");
}

void hostTest() {
    s = {};
    auto dll = load();
    const auto data = get<KeroseneAddonInfoFn>(dll, "kerosene_addon_info");
    const auto init = get<KeroseneAddonInitFn>(dll, "kerosene_addon_init");
    const auto shutdown = get<KeroseneAddonShutdownFn>(dll, "kerosene_addon_shutdown");
    const auto manifest = get<const KeroseneAddonManifestV1*>(dll, "kerosene_addon_manifest");
    KeroseneAddonInfoV1 about{};
    CHECK(data(nullptr) == KEROSENE_BAD_ARG && data(&about) == KEROSENE_BAD_ARG);
    about.size = sizeof about;
    CHECK(data(&about) == 0 && about.abi_minor == 3 && manifest->magic == KEROSENE_MANIFEST_MAGIC);
    CHECK(std::string(about.id) == manifest->id && std::string(about.version) == manifest->version && std::string(about.name) == "Challenge Coach");
    auto a = apiTable();
    a.abi_minor = 2;
    CHECK(init(nullptr) == KEROSENE_UNSUPPORTED_ABI && init(&a) == KEROSENE_UNSUPPORTED_ABI);
    a.abi_minor = 3;
    a.size = offsetof(KeroseneApiV1, draw_text_ex);
    CHECK(init(&a) == KEROSENE_UNSUPPORTED_ABI);
    a = apiTable();
    CHECK(init(&a) == 0 && h.events.size() == 6 && h.tick && h.desc.draw && !h.visible);
    CHECK(!h.shortcut.key && !h.shortcut.pad && h.shortcut.callback);
    h.step();
    CHECK(h.info("Status") == "Ready");
    catalogTest();
    CHECK(has(h.paint(KEROSENE_FRAME_EDITING), "PREVIEW") && !h.visible);
    h.toggle("Practice mode", true);
    h.event(KEROSENE_EVENT_PLAYER_SPAWNED);
    h.wanted(6);
    h.step(1);
    CHECK(has(h.info("Detected stars"), "6 / 6  Kerosene") && has(h.paint(), "VALID"));
    s.index = -1;
    s.wanted = 6;
    h.advance(2000);
    CHECK(has(h.info("Migraine/Now"), "0:02"));
    h.wanted(0);
    h.step(1);
    CHECK(has(h.info("Migraine/Last result"), "Wanted level dropped"));
    s.index = 7;
    s.wanted = 0;
    s.byIndex = 4;
    h.wanted(6, 1);
    h.step(1);
    CHECK(has(h.info("Detected stars"), "4 / 6"));
    s.byIndex = 5;
    s.wanted = 6;
    s.score = 17010;
    h.wanted(9);
    h.step();
    CHECK(has(h.info("Detected stars"), "5 / 6"));
    s.score = 17011;
    h.step();
    CHECK(has(h.info("Detected stars"), "6 / 6"));
    h.source(nullptr, 2);
    h.step();
    CHECK(has(h.info("Detected stars"), "5 / 6"));
    s.byIndex = s.wanted = 0;
    h.source(nullptr, 3);
    h.step();
    CHECK(has(h.info("Detected stars"), "6 / 6"));
    h.source(nullptr, 0);
    h.wanted(6);
    h.step();
    h.step();
    CHECK(has(h.info("Detected stars"), "6 / 6") && has(h.info("Star readings"), "E 6"));
    h.source(nullptr, 4);
    s.score = 0;
    h.step();
    CHECK(has(h.info("Detected stars"), "6 / 6"));
    h.wanted(0);
    h.step();
    CHECK(has(h.info("Detected stars"), "0 / 6"));
    h.source(nullptr, 0);
    s.byIndex = s.wanted = 0;
    s.score = -1;
    h.step();
    h.toggle("Practice mode", false);
    h.toggle("Three-star escapes", true);
    h.toggle("Warm-up", true);
    s.wanted = 3;
    h.event(KEROSENE_EVENT_WANTED_CHANGED);
    h.step(1);
    CHECK(h.visible && h.height == 184 && has(h.paint(), "Three-star escapes") && has(h.paint(), "Warm-up"));
    std::ofstream("../stack.txt") << h.paint();
    CHECK(starCount(h.paint()) == 9); // three actual stars on each of three cards
    // A missed event must still start the six-star attempt.
    s.wanted = 6;
    h.step();
    h.advance(19000);
    h.act("Drive-Bys");
    s.car = {12, 41};
    h.step(0);
    h.act("Log progress");
    h.step(0);
    h.advance(11000);
    h.act("Log progress");
    CHECK(h.height == 162 && has(h.paint(), "TARGET MET") && has(h.paint(), "Drive-Bys"));
    std::ofstream("../compact.txt") << h.paint();
    h.act("Unpin challenge");
    s.car = {};
    h.advance(282000);
    const auto live = h.paint();
    CHECK(starCount(live) == 6 && !has(live, "Warm-up") && h.height == 108);
    CHECK(h.info("Warm-up/Personal best") == "0:30");
    CHECK(has(live, "5:12") && has(live, "0:48 left") && has(live, "VALID"));
    for (int i = 0; i < 500; ++i) h.step(0);
    CHECK(h.paint() == live);
    h.toggle("Warm-up", false);
    std::ofstream("../live.txt") << h.paint();
    s.wanted = 5;
    h.event(KEROSENE_EVENT_WANTED_CHANGED);
    h.step();
    const auto miss = h.paint();
    CHECK(has(miss, "0:48 short") && has(miss, "Wanted level dropped"));
    CHECK(starCount(miss) == 5);
    std::ofstream("../miss.txt") << miss;
    CHECK(h.info("Migraine/Personal best") == "5:12");
    h.advance(8100);
    CHECK(h.visible && has(h.paint(), "WAITING") && has(h.paint(), "5 / 6"));
    s.wanted = 6;
    h.step();
    h.advance(145000);
    std::ofstream("../best.txt") << h.paint();
    CHECK(has(h.paint(), "Best  5:12"));
    h.flags = KEROSENE_STATE_CLEAN_MODE;
    h.step();
    const auto n = h.notices.size();
    CHECK(!h.visible && h.paint().empty());
    h.advance(36000);
    CHECK(h.notices.size() == n);
    h.flags = 0;
    h.step();
    CHECK(h.visible);
    h.shortcut.callback(nullptr, 2, KEROSENE_HOTKEY_DOWN);
    CHECK(!h.visible);
    h.shortcut.callback(nullptr, 2, KEROSENE_HOTKEY_DOWN);
    CHECK(h.visible);
    h.advance(179000);
    CHECK(has(h.paint(), "TARGET MET") && h.info("Migraine/Hits / attempts") == "1 / 2");
    std::ofstream("../met.txt") << h.paint();
    CHECK(h.height == 36);
    h.advance(2800);
    CHECK(!h.visible && h.paint().empty());
    h.event(KEROSENE_EVENT_PLAYER_DIED);
    s.dead = true;
    s.wanted = 0;
    h.step();
    CHECK(h.info("Migraine/Hits / attempts") == "1 / 2");
    s.dead = false;
    h.event(KEROSENE_EVENT_PLAYER_SPAWNED);
    h.step();
    h.toggle("Practice mode", true);
    CHECK(h.info("Migraine/Personal best") == "0:02");
    s.wanted = 6;
    h.step();
    h.advance(5000);
    h.event(KEROSENE_EVENT_TELEPORTED);
    h.step();
    CHECK(has(h.info("Migraine/Last result"), "Teleported"));
    h.toggle("Practice mode", false);
    CHECK(h.info("Migraine/Personal best") == "6:03"); // two clean-mode ticks and 2.8 s after completion
    s.wanted = 0;
    h.step();
    h.advance(8200);
    h.toggle("Landmark tour", true);
    h.step();
    CHECK(!h.info("Nearby").empty() && has(h.paint(), "NEXT STOP"));
    std::ofstream("../tour.txt") << h.paint();
    h.toggle("Jump practice", true);
    s.car = {12, 41};
    s.passenger = true;
    h.step();
    s.air = true;
    h.advance(500);
    CHECK(!has(h.paint(), "IN AIR"));
    s.passenger = s.air = false;
    h.step();
    s.air = true;
    h.step();
    s.pos.x += 32;
    h.advance(500);
    CHECK(has(h.paint(), "IN AIR"));
    s.air = false;
    h.advance(500);
    CHECK(has(h.paint(), "Landed"));
    h.act("Preview HUD");
    CHECK(has(h.paint(), "PREVIEW"));
    h.event(KEROSENE_EVENT_EFFECTS_OFF);
    const auto calls = s.calls;
    h.step();
    CHECK(!h.visible && s.calls == calls);
    shutdown();
    CHECK(fs::file_size("ChallengeCoach/records.dat") == 132);
    release(dll);
    std::puts("PASS  compiled ASI, ABI checks, event and polling paths, real menu actions, HUD, clean recording, hotkey, effects off");
}

void reloadTest(U32 build, uint64_t missing, const char* expected) {
    h = Harness{};
    s = {};
    s.version = build;
    s.missing = missing;
    const auto dll = load();
    auto api = apiTable();
    api.register_hotkey = nullptr;
    CHECK(get<KeroseneAddonInitFn>(dll, "kerosene_addon_init")(&api) == 0);
    h.step();
    CHECK(h.info("Status") == expected);
    if (!missing && build == 1794606036) {
        h.act("Fisheye");
        CHECK(has(h.info("Goal progress"), "1 / 100"));
        h.act("Unpin challenge");
        h.act("Speed Kills");
        CHECK(has(h.info("Goal progress"), "LOGGED") && !has(h.paint(), "Speed Kills"));
        h.act("Unpin challenge");
        CHECK(h.info("Migraine/Personal best") == "6:03" && h.rows.at("Landmark tour").value);
        s.wanted = 6;
        h.step();
        CHECK(!has(h.paint(), "Migraine"));
        h.toggle("Migraine", false);
        h.toggle("Migraine", true);
        h.event(KEROSENE_EVENT_WANTED_CHANGED);
        h.step();
        h.advance(1000);
        h.event(KEROSENE_EVENT_PLAYER_DIED);
        s.wanted = 0;
        h.event(KEROSENE_EVENT_WANTED_CHANGED);
        h.step();
        CHECK(has(h.info("Migraine/Last result"), "Player died"));
    } else if (missing != 0xD69AB11FF2A2EE6A) CHECK(!s.calls);
    get<KeroseneAddonShutdownFn>(dll, "kerosene_addon_shutdown")();
    release(dll);
}
} // namespace

void integration() {
    CHECK(fs::copy_file("../ChallengeCoach.asi", "ChallengeCoach.asi"));
    standalone();
    hostTest();
    reloadTest(1794606036, 0, "Ready");
    reloadTest(1794606036, 0xD69AB11FF2A2EE6A, "Jumps unavailable");
    reloadTest(1794606036, 0x582C0998B0981713, "Missing game native");
    reloadTest(123456, 0, "Requires GTA 1.0.2.1");
    std::puts("PASS  plugin reload, stored pins and PB, event priority, optional hotkey, missing natives, unknown build");
}
