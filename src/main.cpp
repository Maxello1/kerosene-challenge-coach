#include "game.hpp"
#include "hud.hpp"
#include "store.hpp"
#include <main.h>
#include <cstdio>

#define COACH_ID "kerosene-challenge-coach"
#define COACH_NAME "Challenge Coach"
#define COACH_VERSION "0.1.0"
KEROSENE_ADDON_MANIFEST(COACH_ID, COACH_NAME, COACH_VERSION, 3);

namespace {
using namespace cc;

HMODULE self;
Coach coach;
Game game;
Store store;
bool configured{}, forceRead{}, standaloneMenu{}, hostSeen{}, warned{};
int selected{};
DWORD command{};
ULONGLONG previewUntil{};

struct Host {
    const KeroseneApiV1* api{};
    KeroHud hud{};
    KeroItem trackingToggle{}, hudToggle{};
    unsigned count{};
    bool clean{};
    void* ctx() const { return api->context; }
};
Host host;

struct RowData { unsigned id, field; };
RowData controls[rowCount]{}, statsRows[goalCount][fieldCount]{};

void configure() {
    if (configured) return;
    configured = true;
    wchar_t path[2048];
    const DWORD n = GetModuleFileNameW(self, path, static_cast<DWORD>(std::size(path)));
    if (n && n < std::size(path)) {
        const std::wstring name(path, n);
        const size_t sep = name.find_last_of(L"\\/");
        if (sep != std::wstring::npos)
            store.open(name.substr(0, sep) + L"\\ChallengeCoach", coach.profile);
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
    const unsigned n = host.clean ? 0u : preview() ? 1u : cards(coach);
    if (host.count != n) {
        host.count = n;
        if (n) {
            a->hud_set_size(host.ctx(), host.hud, width, rowHeight * n - (rowHeight - cardHeight));
            a->hud_redraw(host.ctx(), host.hud);
        }
        a->hud_set_visible(host.ctx(), host.hud, n != 0);
    }
}

void frame() {
    if (coach.enabled) game.poll(coach, forceRead);
    forceRead = false;
    store.save(coach);
    if (!store.writable() && !warned) {
        warned = true;
        logLine("[Challenge Coach] Local records unavailable. Check mods/ChallengeCoach/records.dat");
        notice("Challenge Coach / session only. Check records.dat");
    }
    for (auto& m : coach.messages) {
        if (!m.empty() && coach.profile.alerts && coach.enabled) notice(m.c_str());
        m.clear();
    }
    present();
}

void change(unsigned id, bool on) {
    if (id < goalCount) coach.pin(id, on);
    else switch (id) {
    case tracking: coach.enable(on); break;
    case training: coach.mode(on); break;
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
void KEROSENE_CALL storage(void*, char* out, U32 cap) {
    std::snprintf(out, cap, "%s", coach.practice ? "Practice session" : store.status());
}
void KEROSENE_CALL nearby(void*, char* out, U32 cap) {
    std::snprintf(out, cap, "%s", coach.suggestion().c_str());
}
void KEROSENE_CALL tick(void*, double) { if (host.api) frame(); }
void KEROSENE_CALL draw(void*, const KeroHudFrameV1* f) {
    if (!host.api || !f || host.clean || (f->flags & KEROSENE_FRAME_RECORDING)) return;
    drawHud(host.api, coach, preview() || (f->flags & KEROSENE_FRAME_EDITING));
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
    case KEROSENE_EVENT_WANTED_CHANGED: break; // the player index read decides
    default: return;
    }
    forceRead = true;
}

bool addMenus(const KeroseneApiV1* a) {
    void* ctx = a->context;
    const auto root = a->menu_create(ctx, COACH_NAME);
    const auto stats = a->menu_create(ctx, "Personal records");
    if (!root || !stats) return false;
    const auto option = [&](unsigned i, const char* label, const char* desc, bool value) {
        return a->add_toggle(ctx, root, label, desc, value, toggle, &controls[i]);
    };
    if (!a->add_header(ctx, root, "Pin challenges")) return false;
    for (unsigned i = 0; i < goalCount; ++i) {
        if (!option(i, goals[i].name, goals[i].help, coach.profile.pinned(i))) return false;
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
    else if (standaloneMenu && (vk == VK_UP || vk == VK_DOWN || vk == VK_RETURN ||
                               vk == VK_ESCAPE || vk == VK_BACK)) command = vk;
}

void standaloneFrame() {
    switch (command) {
    case 'C': standaloneMenu = !standaloneMenu; break;
    case VK_ESCAPE: case VK_BACK: standaloneMenu = false; break;
    case VK_UP: selected = (selected + rowCount - 1) % rowCount; break;
    case VK_DOWN: selected = (selected + 1) % rowCount; break;
    case VK_RETURN:
        change(selected, selected < goalCount ? !coach.profile.pinned(selected) :
                         selected == tracking ? !coach.enabled : selected == training ? !coach.practice :
                         selected == display ? !coach.profile.hud : !coach.profile.alerts);
        break;
    }
    command = 0;
    frame();
    if (standaloneMenu) {
        blockGameInput(VH_BLOCK_KEYBOARD);
        drawMenu(coach, selected, game.status, store.status());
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
void unloading() { store.save(coach); }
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
    forceRead = true;
    return KEROSENE_OK;
}
KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown() {
    coach.enable(false);
    store.save(coach);
    host = {};
    previewUntil = 0;
}
}
