#include "game.hpp"
#include "hud.hpp"
#include "store.hpp"
#include <main.h>
#include <cstdio>
#include <cstring>

#define COACH_ID "kerosene-challenge-coach"
#define COACH_NAME "Challenge Coach"
#define COACH_VERSION "0.3.0"
KEROSENE_ADDON_MANIFEST(COACH_ID, COACH_NAME, COACH_VERSION, 3);

namespace {
using namespace cc;

HMODULE self;
Coach coach;
Game game;
Store store;
bool configured{}, forceRead{}, standaloneMenu{}, hostSeen{}, warned{};
int selected{};
bool browsing{};
unsigned cursor{}, bookLine{};
DWORD command{};
ULONGLONG previewUntil{};

struct Host {
    const KeroseneApiV1* api{};
    KeroHud hud{};
    KeroItem trackingToggle{}, hudToggle{};
    KeroItem entry[entryCount]{}, focus{};
    KeroItem pins[goalCount]{};
    bool checked[goalCount]{};
    U32 shown[entryCount]{};
    unsigned lastFocus{entryCount + 1};
    ULONGLONG nextRefresh{};
    float height{};
    bool clean{};
    void* ctx() const { return api->context; }
};
Host host;

struct RowData { unsigned id, field; };
RowData controls[rowCount]{}, statsRows[goalCount][fieldCount]{};
RowData choices[entryCount]{}, bookControls[bookActions]{};

void configure() {
    if (configured) return;
    configured = true;
    wchar_t path[2048];
    const DWORD n = GetModuleFileNameW(self, path, static_cast<DWORD>(std::size(path)));
    if (n && n < std::size(path)) {
        const std::wstring name(path, n);
        const size_t sep = name.find_last_of(L"\\/");
        if (sep != std::wstring::npos)
            store.open(name.substr(0, sep) + L"\\ChallengeCoach", coach.profile, &coach.book);
    }
    for (unsigned i = 0; i < rowCount; ++i) controls[i].id = i;
    logLine("[Challenge Coach] v" COACH_VERSION " / local tracking only");
}

bool preview() { return previewUntil && GetTickCount64() < previewUntil; }
void notice(const char* line) {
    if (host.api) {
        if (!(host.api->get_state(host.ctx()) & KEROSENE_STATE_CLEAN_MODE)) host.api->notify(host.ctx(), line);
    } else showNotification(line);
}

void present() {
    if (!host.api) return;
    const auto* a = host.api;
    host.clean = (a->get_state(host.ctx()) & KEROSENE_STATE_CLEAN_MODE) != 0;
    const float h = host.clean ? 0.f : hudHeight(coach, preview());
    if (host.height != h) {
        host.height = h;
        a->hud_set_size(host.ctx(), host.hud, width, h > 0 ? h : cardHeight);
        a->hud_set_visible(host.ctx(), host.hud, h > 0);
        if (h > 0) a->hud_redraw(host.ctx(), host.hud);
    }
}
void refreshBook() {
    if (!host.api || !host.api->item_set_label) return;
    const auto& b = coach.book;
    if (b.focus() != host.lastFocus && host.api->item_set_description) {
        host.api->item_set_description(host.ctx(), host.focus,
            b.pinned() ? catalog[b.focus()].help : "Select one goal from All challenges.");
    }
    host.lastFocus = b.focus();
    for (unsigned i = 0; i < goalCount; ++i) {
        const bool met = coach.completed(i);
        if (met == host.checked[i]) continue;
        host.checked[i] = met;
        const auto label = std::string(met ? u8"\u2713 " : "") + goals[i].name;
        host.api->item_set_label(host.ctx(), host.pins[i], label.c_str());
    }
    for (unsigned i = 0; i < entryCount; ++i) {
        const auto v = b.value(i);
        const auto key = v + 1 + (i == b.focus() ? 2000000u : 0u);
        if (key == host.shown[i]) continue;
        host.shown[i] = key;
        std::string label = i == b.focus() ? "> " : "";
        label += b.done(i) ? u8"\u2713 " : "";
        label += catalog[i].name;
        if (v && !b.done(i)) label += "   " + b.progress(i);
        host.api->item_set_label(host.ctx(), host.entry[i], label.c_str());
    }
    host.nextRefresh = GetTickCount64() + 1000;
}

void bookChanged() {
    for (unsigned i : {migraine, escapes, jumps}) {
        if (!coach.pinned(i)) {
            coach.runs[i] = {};
            if (i == jumps) coach.flight = {};
        }
    }
    forceRead = true;
    previewUntil = 0;
    store.save(coach);
    refreshBook();
    present();
}
void choose(unsigned id) {
    coach.book.select(id);
    coach.book.alert = coach.book.title() + " / " + method(id);
    bookChanged();
}
void edit(BookAction a) {
    if (!coach.enabled && a != unpin) { notice("Enable tracking first"); return; }
    coach.book.action(a);
    bookChanged();
}

void frame() {
    if (coach.enabled) game.poll(coach, forceRead);
    if (host.api && GetTickCount64() >= host.nextRefresh) refreshBook();
    forceRead = false;
    store.save(coach);
    if (!store.writable() && !warned) {
        warned = true;
        logLine(store.status());
        notice(store.status());
    }
    for (auto& m : coach.messages) {
        if (!m.empty() && coach.profile.alerts && coach.enabled) notice(m.c_str());
        m.clear();
    }
    if (!coach.book.alert.empty() && coach.profile.alerts && coach.enabled) {
        const auto note = std::string(coach.practice ? "Practice / " : "") + coach.book.alert;
        notice(note.c_str());
    }
    coach.book.alert.clear();
    present();
}

void change(unsigned id, bool on) {
    if (id < goalCount) { coach.pin(id, on); refreshBook(); }
    else switch (id) {
    case tracking: game.clearEvent(); coach.enable(on); break;
    case training: coach.mode(on); refreshBook(); break;
    case display: coach.profile.hud = on; coach.dirty = true; break;
    case notices: coach.profile.alerts = on; coach.dirty = true; break;
    case cancel: coach.cancel(); break;
    case previewRow:
        previewUntil = GetTickCount64() + 8000;
        if (host.api) host.api->hud_redraw(host.ctx(), host.hud);
        break;
    case restart:
        if (coach.stats().visited == allPlaces) coach.restartTour();
        else notice("Finish all eight stops to restart the tour");
        break;
    }
    if (!coach.enabled || id == display || id == cancel) previewUntil = 0;
    forceRead = true;
    store.save(coach);
    present();
}

void KEROSENE_CALL toggle(void* user, int32_t value) {
    change(static_cast<RowData*>(user)->id, value != 0);
}
void KEROSENE_CALL action(void* user) { change(static_cast<RowData*>(user)->id, true); }
void KEROSENE_CALL showStats(void* user, char* out, U32 cap) {
    const auto& row = *static_cast<RowData*>(user);
    std::snprintf(out, cap, "%s", info(coach, row.id, row.field).c_str());
}
void KEROSENE_CALL status(void*, char* out, U32 cap) {
    std::snprintf(out, cap, "%s", coach.enabled ? game.status : "Tracking off");
}
void KEROSENE_CALL stars(void* user, char* out, U32 cap) {
    std::snprintf(out, cap, "%s", !coach.enabled ? "Off" : (user ? game.details : game.signal).c_str());
}
void KEROSENE_CALL sourceChanged(void*, int32_t n) {
    if (n < 0 || static_cast<unsigned>(n) >= std::size(Game::sources) || static_cast<unsigned>(n) == game.source) return;
    game.source = static_cast<Game::Source>(n);
    // Never splice two readings into the same attempt.
    for (unsigned i : {migraine, escapes, warmup}) coach.runs[i] = {};
    if (coach.book.focus() == copCar) coach.book.interrupt(Result::canceled);
    forceRead = true;
}
void KEROSENE_CALL storage(void*, char* out, U32 cap) {
    std::snprintf(out, cap, "%s", coach.practice ? "Practice session" : store.status());
}
void KEROSENE_CALL nearby(void*, char* out, U32 cap) {
    std::snprintf(out, cap, "%s", coach.suggestion().c_str());
}
void KEROSENE_CALL tick(void*, double) { if (host.api) frame(); }
void KEROSENE_CALL draw(void*, const KeroHudFrameV1* f) {
    if (!host.api || !f || host.clean || (f->flags & KEROSENE_FRAME_RECORDING)) return;
    drawHud(host.api, coach, preview() || (f->flags & KEROSENE_FRAME_EDITING), f->height);
}
void KEROSENE_CALL shortcut(void*, KeroHotkey, U32 edge) {
    if (host.api && edge == KEROSENE_HOTKEY_DOWN) {
        change(display, !coach.profile.hud);
        host.api->item_set_toggle(host.ctx(), host.hudToggle, coach.profile.hud);
    }
}
void KEROSENE_CALL event(void*, const KeroEventV1* e) {
    if (!host.api || !e || e->size < sizeof *e) return;
    switch (e->type) {
    case KEROSENE_EVENT_EFFECTS_OFF:
        change(tracking, false);
        host.api->item_set_toggle(host.ctx(), host.trackingToggle, 0);
        return;
    case KEROSENE_EVENT_PLAYER_DIED: coach.interrupt(Result::died); break;
    case KEROSENE_EVENT_PLAYER_MODEL_CHANGED:
    case KEROSENE_EVENT_PLAYER_SPAWNED: coach.interrupt(Result::switched); break;
    case KEROSENE_EVENT_TELEPORTED: coach.interrupt(Result::teleported); break;
    case KEROSENE_EVENT_WANTED_CHANGED:
        if (coach.enabled && e->data && e->data_size >= sizeof(KeroWantedEventV1)) {
            KeroWantedEventV1 changeData{};
            std::memcpy(&changeData, e->data, sizeof changeData);
            game.wantedEvent(changeData.level);
        }
        break;
    default: return;
    }
    if (e->type != KEROSENE_EVENT_WANTED_CHANGED) game.clearEvent();
    forceRead = true;
}

void KEROSENE_CALL chooseGoal(void* user) { choose(static_cast<RowData*>(user)->id); }
void KEROSENE_CALL editGoal(void* user) { edit(static_cast<BookAction>(static_cast<RowData*>(user)->id)); }
void KEROSENE_CALL logKey(void*, KeroHotkey, U32 edge) {
    if (host.api && edge == KEROSENE_HOTKEY_DOWN && coach.enabled) edit(logOne);
}
void KEROSENE_CALL bookSummary(void*, char* out, U32 cap) {
    const auto& b = coach.book;
    unsigned unlocked = 0;
    for (unsigned i = storyCount; i < entryCount; ++i) if (b.done(i)) ++unlocked;
    std::snprintf(out, cap, "%u / 80    %u / 62", b.completed(8), unlocked);
}
void KEROSENE_CALL focusName(void*, char* out, U32 cap) {
    std::snprintf(out, cap, "%s", coach.book.title().c_str());
}
void KEROSENE_CALL bookProgress(void*, char* out, U32 cap) {
    const auto& b = coach.book;
    std::snprintf(out, cap, "%s", b.pinned() ? (b.progress(b.focus()) + "   " + b.status()).c_str() : "--");
}
void KEROSENE_CALL logAmount(void*, char* out, U32 cap) {
    std::snprintf(out, cap, "%s", coach.book.stepText().c_str());
}

bool addBook(const KeroseneApiV1* a, KeroMenu root) {
    void* ctx = a->context;
    const auto index = a->menu_create(ctx, "All challenges");
    if (!index || !a->add_link(ctx, root, "All challenges", "Choose one story or unlock goal to track alongside your other pins.", index) ||
        !a->add_info(ctx, index, "Story / unlocks", "Local records. Confirm actual unlocks in GTA.", bookSummary, nullptr)) return false;
    for (const auto& g : groups) {
        if (g.start == 0 && !a->add_header(ctx, index, "Story challenges")) return false;
        if (g.start == storyCount && !a->add_header(ctx, index, "Cheat requirements")) return false;
        const auto page = a->menu_create(ctx, g.name);
        if (!page || !a->add_link(ctx, index, g.name, "Select a goal to pin it. Return to Challenge Coach for the controls.", page)) return false;
        for (unsigned i = g.start; i < g.start + g.size; ++i) {
            choices[i].id = i;
            const auto help = std::string(method(i)) + " / " + catalog[i].help;
            host.entry[i] = a->add_action(ctx, page, catalog[i].name, help.c_str(), chooseGoal, &choices[i]);
            if (!host.entry[i]) return false;
        }
    }
    host.focus = a->add_info(ctx, root, "Pinned goal", "Select one goal from All challenges.", focusName, nullptr);
    if (!host.focus || !a->add_info(ctx, root, "Goal progress", "Timed logs start with the first event unless Start is required.", bookProgress, nullptr)) return false;
    constexpr const char* help[]{
        "Confirm a qualifying event for the pinned goal. Use the hotkey for fast streaks.",
        "Correct an entry by subtracting the selected amount.",
        "Cycle the log amount in powers of ten. Applies to addition and subtraction.",
        "Reset and start a fresh run. For partner time, use this to start or pause without clearing minutes.",
        "Record a goal already completed in GTA. Does not grant anything in the game.",
        "Remove the extra card. Clears unfinished timed runs and keeps completed goals."
    };
    for (unsigned i = 0; i < bookActions; ++i) {
        bookControls[i].id = i;
        if (!a->add_action(ctx, root, bookLabels[i], help[i], editGoal, &bookControls[i])) return false;
        if (i == chooseStep && !a->add_info(ctx, root, "Amount per press", help[i], logAmount, nullptr)) return false;
    }
    if (KEROSENE_API_HAS(a, add_hotkey_row) && a->register_hotkey && a->add_hotkey_row) {
        KeroHotkeyDescV1 desc{sizeof desc, "log-progress", "Log pinned progress", "Confirm one event or a selected amount on the pinned goal.",
                              0, 0, 0, KEROSENE_HOTKEY_KEEP_FROM_GAME, logKey, nullptr};
        if (auto key = a->register_hotkey(ctx, &desc)) a->add_hotkey_row(ctx, root, key);
    }
    return true;
}

bool addMenus(const KeroseneApiV1* a) {
    void* ctx = a->context;
    const auto root = a->menu_create(ctx, COACH_NAME);
    const auto stats = a->menu_create(ctx, "Personal records");
    if (!root || !stats) return false;
    const auto option = [&](unsigned i, const char* label, const char* desc, bool value) {
        return a->add_toggle(ctx, root, label, desc, value, toggle, &controls[i]);
    };
    if (!a->add_info(ctx, root, "Detected stars", "Current wanted level and signal source. Migraine starts at six.", stars, nullptr) ||
        !a->add_info(ctx, root, "Star readings", "P = ped, I = index, E = last event, S = raw wanted score. A dash means unavailable.", stars, &game)) return false;
    if (a->add_list && !a->add_list(ctx, root, "Star source",
        "Leave on Auto unless a reading disagrees with GTA. Switching discards active chases. Events mode holds the last event until it changes.",
        Game::sources, static_cast<U32>(std::size(Game::sources)), game.source, sourceChanged, nullptr)) return false;
    if (!addBook(a, root) || !a->add_header(ctx, root, "Pin challenges")) return false;
    for (unsigned i = 0; i < goalCount; ++i) {
        host.pins[i] = option(i, goals[i].name, goals[i].help, coach.profile.pinned(i));
        if (!host.pins[i]) return false;
        if (!a->add_header(ctx, stats, goals[i].name)) return false;
        for (unsigned f = 0; f < fieldCount; ++f) {
            if ((f == streak && i != escapes) || (i == tour && f == attempts)) continue;
            statsRows[i][f] = {i, f};
            const char* label = f == best && i == tour ? "Visited" : f == best && i == escapes ? "Fastest escape" : fields[f];
            if (!a->add_info(ctx, stats, label, goals[i].help, showStats, &statsRows[i][f])) return false;
        }
    }
    if (!a->add_link(ctx, root, "Personal records", "Live attempts and the last result for each goal. Only GTA can confirm an unlock.", stats) ||
        !a->add_info(ctx, root, "Nearby", "The nearest unvisited landmark. Pin Landmark tour to start.", nearby, nullptr) ||
        !a->add_action(ctx, root, "Cancel attempts", "Stop current attempts. Drop below the required stars to rearm.", action, &controls[cancel]) ||
        !a->add_header(ctx, root, "Coach settings")) return false;
    host.trackingToggle = option(tracking, "Tracking", "Suspend all tracking for this session. Keeps your pins.", coach.enabled);
    host.hudToggle = option(display, "Show HUD", "Move or resize the panel in Settings > HUD Widgets.", coach.profile.hud != 0);
    if (!host.trackingToggle || !host.hudToggle ||
        !option(training, "Practice mode", "Switch to separate session stats. Changing modes discards unfinished runs.", coach.practice) ||
        !option(notices, "Notifications", "Show start, milestone and result messages.", coach.profile.alerts != 0) ||
        !a->add_action(ctx, root, "Preview HUD", "Show a sample timer for eight seconds. Does not change records.", action, &controls[previewRow]) ||
        !a->add_action(ctx, root, "Restart completed tour", "Start over once all eight stops are visited.", action, &controls[restart]) ||
        !a->add_info(ctx, root, "Status", "Game clock and player signal. Local estimates only.", status, nullptr) ||
        !a->add_info(ctx, root, "Records", "Saved under mods/ChallengeCoach. Practice stays in memory.", storage, nullptr)) return false;
    if (KEROSENE_API_HAS(a, add_hotkey_row) && a->register_hotkey && a->add_hotkey_row) {
        KeroHotkeyDescV1 desc{sizeof desc, "toggle-hud", "Toggle coach HUD", "Bind a key or controller combo to show or hide the HUD.",
                              0, 0, 0, KEROSENE_HOTKEY_KEEP_FROM_GAME, shortcut, nullptr};
        if (auto key = a->register_hotkey(ctx, &desc)) a->add_hotkey_row(ctx, root, key);
    }
    return true;
}

bool supported(const KeroseneApiV1* a) {
    return a && KEROSENE_API_HAS(a, draw_text_ex) && a->abi_major == 1 && a->abi_minor >= 3 &&
        a->register_tick && a->subscribe && a->get_state && a->notify && a->menu_create && a->add_header &&
        a->add_action && a->add_toggle && a->add_info && a->add_link && a->item_set_toggle &&
        a->hud_create && a->hud_set_size && a->hud_set_visible && a->hud_redraw &&
        a->draw_box && a->draw_text_ex && a->draw_poly;
}

bool bind(const KeroseneApiV1* a) {
    if (!addMenus(a)) return false;
    const KeroHudDescV1 desc{sizeof desc, "attempts", COACH_NAME, "Pinned challenges and the latest result",
        width, cardHeight, KEROSENE_ANCHOR_TOP_RIGHT, -44, 202, 1, 10, 0, draw, nullptr};
    host.hud = a->hud_create(a->context, &desc);
    if (!host.hud || a->hud_set_visible(a->context, host.hud, 0) != KEROSENE_OK) return false;
    for (U32 type : {KEROSENE_EVENT_WANTED_CHANGED, KEROSENE_EVENT_PLAYER_DIED, KEROSENE_EVENT_PLAYER_SPAWNED,
                     KEROSENE_EVENT_PLAYER_MODEL_CHANGED, KEROSENE_EVENT_TELEPORTED, KEROSENE_EVENT_EFFECTS_OFF}) {
        if (a->subscribe(a->context, type, event, nullptr) <= 0) return false;
    }
    return a->register_tick(a->context, tick, nullptr) == KEROSENE_OK;
}

// ViceHook and Kerosene run these callbacks on the same script thread. Once the
// host is present, only its registered tick can sample or draw. Disabling the
// add-on must not bring up a second copy of the UI.
void key(DWORD vk, WORD, BYTE, BOOL, BOOL alt, BOOL held, BOOL released) {
    if (hostSeen || held || released) return;
    if (vk == 'C' && alt) command = 'C';
    else if (vk == 'L' && alt) command = 'L';
    else if (standaloneMenu && (vk == VK_UP || vk == VK_DOWN || vk == VK_RETURN ||
                               vk == VK_ESCAPE || vk == VK_BACK || vk == VK_LEFT || vk == VK_RIGHT)) command = vk;
}

void browseKey(DWORD vk) {
    constexpr unsigned lines = bookActions + 3;
    const unsigned g = groupOf(cursor);
    constexpr unsigned size = static_cast<unsigned>(std::size(groups));
    if (vk == VK_BACK || vk == VK_ESCAPE) browsing = false;
    else if (vk == VK_UP) bookLine = (bookLine + lines - 1) % lines;
    else if (vk == VK_DOWN) bookLine = (bookLine + 1) % lines;
    else if (vk == VK_LEFT || vk == VK_RIGHT || vk == VK_RETURN) {
        const bool right = vk != VK_LEFT;
        if (bookLine == 0) cursor = groups[(g + (right ? 1 : size - 1)) % size].start;
        else if (bookLine == 1) {
            const auto& group = groups[g];
            cursor = group.start + (cursor - group.start + (right ? 1 : group.size - 1)) % group.size;
        } else if (vk == VK_RETURN) {
            if (bookLine == 2) choose(cursor);
            else edit(static_cast<BookAction>(bookLine - 3));
        }
    }
}
void standaloneFrame() {
    if (command == 'L') edit(logOne);
    else if (browsing && standaloneMenu && command != 'C') browseKey(command);
    else switch (command) {
    case 'C': standaloneMenu = !standaloneMenu; break;
    case VK_ESCAPE: case VK_BACK: standaloneMenu = false; break;
    case VK_UP: selected = (selected + rowCount - 1) % rowCount; break;
    case VK_DOWN: selected = (selected + 1) % rowCount; break;
    case VK_RETURN:
        if (selected == browse) {
            browsing = true;
            bookLine = 0;
            cursor = coach.book.pinned() ? coach.book.focus() : 0;
            break;
        }
        change(selected, selected < goalCount ? !coach.profile.pinned(selected) :
                         selected == tracking ? !coach.enabled : selected == training ? !coach.practice :
                         selected == display ? !coach.profile.hud : !coach.profile.alerts);
        break;
    }
    command = 0;
    frame();
    if (standaloneMenu) {
        blockGameInput(VH_BLOCK_KEYBOARD);
        if (browsing) drawBook(coach, cursor, bookLine);
        else drawMenu(coach, selected, game.status, store.status());
    }
    drawHud(nullptr, coach, preview());
}
void run() {
    if (GetModuleHandleW(L"Kerosene.asi")) hostSeen = true;
    if (!hostSeen) configure();
    for (;;) {
        if (!hostSeen) standaloneFrame();
        scriptWait(hostSeen ? 1000 : 0);
    }
}
void unloading() { coach.book.dirty = true; store.save(coach); }
} // namespace

BOOL WINAPI DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        self = module;
        scriptRegister(module, run);
        keyboardHandlerRegister(key);
        unloadHandlerRegister(module, unloading);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(key);
        scriptUnregister(module);
    }
    return TRUE;
}

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    if (!out || out->size < sizeof *out) return KEROSENE_BAD_ARG;
    *out = {sizeof *out, 1, 3, 0, COACH_ID, COACH_NAME, COACH_VERSION};
    return KEROSENE_OK;
}
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (!supported(api)) return KEROSENE_UNSUPPORTED_ABI;
    configure();
    hostSeen = true;
    standaloneMenu = false;
    host = {};
    coach.enable(true);
    if (!bind(api)) { host = {}; return KEROSENE_ERROR; }
    host.api = api;
    coach.book.sync(coach);
    refreshBook();
    forceRead = true;
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown() {
    game.clearEvent();
    coach.enable(false);
    coach.book.dirty = true;
    store.save(coach);
    host = {};
    previewUntil = 0;
}
}
