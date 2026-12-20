#pragma once
#include "coach.hpp"
#include <kerosene_addon.h>

namespace cc {
constexpr float width = 384, cardHeight = 136, rowHeight = 145;
enum Field : unsigned { current, previous, best, attempts, streak, fieldCount };
constexpr const char* fields[] = {"Now", "Last result", "Personal best", "Hits / attempts", "Streak / best"};
std::string info(const Coach& coach, unsigned i, unsigned field);
unsigned cards(const Coach& coach);
void drawHud(const KeroseneApiV1* api, const Coach& coach, bool preview);
void drawMenu(const Coach& coach, int selected, const char* status, const char* storage);
enum Row { tracking = goalCount, training, display, notices, cancel, previewRow, restart, browse, rowCount };
void drawBook(const Coach& coach, unsigned selection, unsigned line);
} // namespace cc
