#pragma once
#include <main.h>
#include <cstdio>
#include <cstdlib>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expr); std::exit(1); } } while (0)

// Plain data shared across the simulator DLL and the test host.
struct Sim {
    uint32_t version{1794606036}, time{}, notices{}, calls{}, draws{}, blocked{};
    uint64_t missing{};
    Entity ped{65, 1234}, car{};
    int wanted{}, index{7}, byIndex{}, score{-1};
    int day{4}, health{100}, checking{1500};
    bool swimming{}, bike{}, reloading{}, freefall{}, falling{};
    float speed{}, height{};
    bool dead{}, arrested{}, cuffed{}, fade{}, air{}, passenger{}, overturned{}, wet{};
    Vector3 pos{};
    KeyboardHandler keyboard{};
    void (*script)(){};
    void (*unload)(){};
    void* hostFiber{};
    char last[256]{};
};
VH_API Sim* simulation();
void integration();
