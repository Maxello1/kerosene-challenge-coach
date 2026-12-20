#define VICEHOOK_BUILDING
#include "sim.hpp"
#include <cstring>

namespace {
Sim sim;
uint64_t native{}, ret[16]{}, args[16]{};
unsigned argc{};
template<class T> void put(T value) { std::memcpy(ret, &value, sizeof value); }
} // namespace

Sim* simulation() { return &sim; }
int getHookFeature(const char* name) { return std::strcmp(name, "worldGetAll") == 0 ? 1 : 0; }
int worldGetAll(int kind, Entity* out, int cap) { return sim.pool ? sim.pool(kind, out, cap) : 0; }
void scriptRegister(HMODULE, void (*fn)()) { sim.script = fn; }
void scriptUnregister(HMODULE) { sim.script = nullptr; }
void scriptWait(DWORD) { CHECK(sim.hostFiber); SwitchToFiber(sim.hostFiber); }
void keyboardHandlerRegister(KeyboardHandler fn) { sim.keyboard = fn; }
void keyboardHandlerUnregister(KeyboardHandler) { sim.keyboard = nullptr; }
void unloadHandlerRegister(HMODULE, void (*fn)()) { sim.unload = fn; }
void blockGameInput(uint32_t what) { sim.blocked = what; }
void logLine(const char*) {}
void showNotification(const char* line) {
    ++sim.notices;
    std::snprintf(sim.last, sizeof sim.last, "%s", line);
}
void drawRect(float, float, float, float, uint32_t) { ++sim.draws; }
void drawTextFont(const char*, float, float, float, uint32_t, int, int) { ++sim.draws; }
void drawPoly(const float*, int, uint32_t) { ++sim.draws; }
float getTextWidthFont(const char* s, float size, int) { return static_cast<float>(std::strlen(s)) * size * .32f; }
uint32_t getGameVersion() { return sim.version; }
BOOL nativeExists(uint64_t id) { return sim.missing != id; }
void nativeInit(uint64_t id) { native = id; argc = 0; }
void nativePush64(uint64_t arg) { CHECK(argc < 16); args[argc++] = arg; }

uint64_t* nativeCall() {
    ++sim.calls;
    std::memset(ret, 0, sizeof ret);
    CHECK(native != sim.missing);
    if (sim.readKill) {
        if (auto* answer = sim.readKill(native, args, argc)) return answer;
    }
    switch (native) {
    case 0x582C0998B0981713: put(sim.time); break;
    case 0x6471F11FF69D8A77: put(sim.ped); break;
    case 0xD1F0E9882BD42914: put(argc == 2 && (args[0] || args[1])); break;
    case 0x7736AFC7CCE82124: CHECK(argc == 3 && args[2] == 1); put(sim.dead); break;
    case 0xBA0129776F5F60C5: put(sim.arrested); break;
    case 0x436EF97A8B1AA64C: put(sim.cuffed); break;
    case 0x20D007B80AB8D37F: put(sim.fade); break;
    case 0x26A8372BB81C7A4F: put(sim.index); break;
    case 0xF6740262543ACD06:
        if (argc == 1) {
            CHECK(args[0] == static_cast<uint32_t>(sim.index));
            put(sim.byIndex);
        } else {
            CHECK(argc == 2 && args[0] == sim.ped.a && args[1] == sim.ped.b);
            put(sim.wanted);
        }
        break;
    case 0xB7E09B7422A029FE:
        CHECK(argc == 2 && args[0] == sim.ped.a && args[1] == sim.ped.b);
        put(sim.score); break;
    case 0x6C660BB25792A0F9: CHECK(argc == 3); put(sim.pos); break;
    case 0x4C80A64DFE011982: put(!sim.car.valid()); break;
    case 0xE2DA35F466854298: CHECK(argc == 5); put(sim.car.valid()); break;
    case 0xE5D157829F6B52FE: put(sim.car); break;
    case 0x8F49AC9944BF22DD:
        CHECK(argc == 3 && static_cast<int>(args[2]) == -1);
        put(sim.passenger ? Entity{} : sim.ped); break;
    case 0xB68DFF497791C813: put(sim.air); break;
    case 0xD69AB11FF2A2EE6A: put(!sim.air); break;
    case 0x53BB98DC221A3EDA: put(sim.wet); break;
    case 0x3ABB7F5A20D02869: put(sim.day); break;
    case 0x86154E53D2BB1703: put(6); break;
    case 0x158C3F087DC97878: CHECK(argc == 2); put(sim.health); break;
    case 0xED6A4B3D621CD89C: CHECK(argc == 2); put(sim.swimming); break;
    case 0x94C74948338D2A83: CHECK(argc == 2); put(sim.bike); break;
    case 0x5ACC207E04945AEF: CHECK(argc == 2 && args[0] == sim.car.a); put(sim.speed); break;
    case 0xE4070D404D3F7933: CHECK(argc == 2); put(false); break;
    case 0x6DEF2C9A2589560C: CHECK(argc == 2 && args[0] == sim.car.a); put(sim.model); break;
    case 0x465FE2ABC5781BB4:
        CHECK(argc == 5 && !(args[2] % 16));
        *reinterpret_cast<uint64_t*>(args[2]) = sim.equipped; break;
    case 0xCD94608B80152C74: CHECK(argc == 3); put(123u); break;
    case 0xAA86B93EC62DDFCE: CHECK(argc == 3 && args[2] == 123); put(sim.rounds); break;
    case 0x739BA6AEDB4EFF39: CHECK(argc == 2); put(sim.reloading); break;
    case 0x5F709C16F2C4A451: CHECK(argc == 3); put(sim.height); break;
    case 0x0E3B205C046D5EFD: CHECK(argc == 2); put(sim.falling); break;
    case 0xF0E3EDFF82317425: CHECK(argc == 2); put(sim.freefall); break;
    case 0x37FD10C1898043D5: {
        CHECK(argc == 2 && !(args[0] % 16) && !(args[1] % 16));
        auto* id = reinterpret_cast<const uint64_t*>(args[0]);
        CHECK(id[0] == 0xf910bc27 && id[1] == 0xb3634b85 && !id[2] && !id[3]);
        *reinterpret_cast<int64_t*>(args[1]) = sim.checking;
        put(sim.checking >= 0);
        break;
    }
    case 0xBE5526B5EF621C25: put(sim.overturned); break;
    default: CHECK(false); // reject any other native, including writes
    }
    return ret;
}
