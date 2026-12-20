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
        CHECK(argc == 1 && args[0] == static_cast<uint32_t>(sim.index));
        put(sim.wanted); break;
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
    case 0xBE5526B5EF621C25: put(sim.overturned); break;
    default: CHECK(false); // reject any other native, including writes
    }
    return ret;
}
