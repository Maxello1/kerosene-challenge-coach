#include "hud.hpp"
#include <main.h>
#include <algorithm>
#include <cmath>

namespace cc {
namespace {
constexpr U32 white = 0xf6f7fcff, muted = 0xb5c2d6ff, mint = 0x4defc3ff,
    gold = 0xffc867ff, coral = 0xff8375ff, blue = 0x86b9ffff, dim = 0x3a485cff;
using std::to_string;

std::string count(U32 a, U32 b) { return to_string(a) + " / " + to_string(b); }
std::string bestText(const Coach& c, unsigned i) {
    const auto& r = c.stats().records[i];
    if (i == tour) return count(c.stats().visits(), placeCount);
    if (!r.best) return "--";
    if (i == warmup) return clockText(std::min(r.best, goals[warmup].targetMs));
    return i == jumps ? distanceText(r.best / 100.f) : clockText(r.best);
}
bool show(const Coach& c, unsigned i) {
    if (!c.pinned(i)) return false;
    if (i == jumps && !c.profile.pinned(i)) return false;
    const auto& r = c.runs[i];
    if (r.recap) return true;
    if (c.completed(i) || r.scored) return false;
    if (r.active) return true;
    if (i == migraine && !r.blocked && c.havePrev && c.prev.wanted > 0) return true;
    if (i == jumps) return c.flight.flying && c.flight.age >= 250;
    if (i == tour) return c.havePrev && !c.prev.wanted && c.nearby.index >= 0;
    return false;
}
bool showBook(const Coach& c) {
    const auto& b = c.book;
    if (!b.pinned() || b.hidden || (b.done(b.focus()) && !b.recap)) return false;
    // A linked requirement and the original pin may finish on the same tick.
    if (b.focus() == sixStars && show(c, migraine)) return false;
    if ((b.focus() == heat || b.focus() == wantedLevel) && show(c, escapes)) return false;
    return true;
}
bool success(Result why) { return why == Result::target || why == Result::visited; }

// Keep widget bounds and painting in sync even when a result replaces a live
// row without changing the total number of rows. A catalogue pin uses goalCount.
enum class Shape { full, compact, complete, ended };
constexpr float gap = 5, compactHeight = 58, completeHeight = 36, endedHeight = 46;
float heightOf(Shape shape) {
    if (shape == Shape::complete) return completeHeight;
    if (shape == Shape::ended) return endedHeight;
    return shape == Shape::compact ? compactHeight : cardHeight;
}
struct Layout {
    struct Item { unsigned id; Shape shape; };
    std::array<Item, goalCount + 1> items{};
    unsigned size{};
    float height{};

    explicit Layout(const Coach& c) {
        if (!c.enabled || !c.profile.hud) return;
        if (showBook(c)) add(goalCount, c.book.recap, c.book.done(c.book.focus()));
        for (unsigned i = 0; i < goalCount; ++i) {
            if (show(c, i)) add(i, c.runs[i].recap, success(c.stats().records[i].why));
        }
        for (unsigned i = 0; i < size; ++i) {
            auto& shape = items[i].shape;
            if (size > 1 && shape == Shape::full) shape = Shape::compact;
            height += heightOf(shape) + (i ? gap : 0);
        }
    }
    void add(unsigned id, U32 recap, bool met) {
        items[size++] = {id, !recap ? Shape::full : met ? Shape::complete : Shape::ended};
    }
};

struct Card {
    std::string name, status, value, detail, record, hint;
    float progress{};
    unsigned stars{};
    U32 color{mint};
};
Card bookCard(const Coach& c) {
    const auto& b = c.book;
    const auto i = b.focus();
    Card result;
    result.name = b.title();
    result.status = (c.practice ? "P / " : "") + b.status();
    result.value = b.amountText();
    result.detail = b.detail();
    result.record = b.bestText();
    result.hint = b.hint();
    result.progress = static_cast<float>(b.value(i)) / catalog[i].goal;
    result.color = b.done(i) ? gold : b.active() ? mint : blue;
    if (b.wants(jumps) && c.flight.flying) result.detail = distanceText(c.flight.cm / 100.f);
    if (i == copCar && c.havePrev && c.prev.wanted > 0) {
        result.stars = static_cast<unsigned>(c.prev.wanted);
        result.name = "Cop theft";
    }
    return result;
}

Card makeCard(const Coach& c, unsigned i) {
    const auto& run = c.runs[i];
    const auto& stats = c.stats();
    const auto& r = stats.records[i];
    const bool recap = run.recap != 0;
    const bool met = success(r.why);
    Card card;
    card.name = goals[i].name;
    if (goals[i].stars && c.havePrev) card.stars = static_cast<unsigned>(c.prev.wanted);
    card.status = recap ? (met ? "TARGET MET" : "ENDED") : "VALID";
    card.color = recap && !met ? coral : mint;
    if (r.best) card.record = "Best  " + bestText(c, i);
    card.hint = reason(r.why);
    const U32 value = recap ? r.last : run.elapsed;
    card.value = clockText(value);
    if (goals[i].targetMs) {
        const auto target = goals[i].targetMs;
        card.progress = std::min(value / static_cast<float>(target), 1.f);
        if (!recap && !run.active) {
            card.status = run.blocked ? "RESET" : "WAITING";
            card.color = blue;
            card.value = count(card.stars, goals[i].stars);
            card.detail = "stars";
            card.progress = static_cast<float>(card.stars) / goals[i].stars;
            card.hint = run.blocked ? "Drop below six stars to try again" : "Reach six stars to start the 6:00 timer";
        } else if (value >= target) {
            card.detail = clockText(target) + " goal";
            card.hint = i == migraine ? "Check Progress in GTA for the unlock" : "Warm-up complete";
        } else {
            card.detail = clockText(target - value, true) + (recap ? " short" : " left");
            if (!recap) card.hint = i == migraine ? "Hold six stars for 6:00" : "Hold at least one star for 0:30";
        }
    } else if (i == escapes) {
        const U32 target = r.hits < 25 ? 25 : 50;
        card.detail = count(r.hits, target);
        if (r.hits >= 50) card.detail = to_string(r.hits) + " clear";
        card.progress = std::min(1.f, r.hits / static_cast<float>(target));
        if (!recap) {
            card.hint = "Lose the stars without reaching four";
            if (!c.prev.wanted) {
                card.status = "CLEARING";
                card.hint = "Stay clear for " + clockText(clearMs - run.clear, true);
            }
        }
    } else if (i == jumps) {
        const auto cm = recap ? r.last : c.flight.cm;
        card.value = distanceText(cm / 100.f);
        card.progress = std::min(1.f, cm / 3100.f);
        card.detail = "Goal  31 m";
        if (!recap) {
            card.status = c.flight.landed ? "LANDING" : "IN AIR";
            card.hint = "Settle on all wheels in the same vehicle";
        } else if (met) card.status = "Landed";
    } else {
        card.value = count(stats.visits(), placeCount);
        card.detail = "visited";
        card.status = recap ? "VISITED" : "NEXT STOP";
        card.color = recap ? gold : blue;
        card.record = recap ? "" : std::string(c.nearby.direction) + "  " + distanceText(c.nearby.meters);
        card.progress = static_cast<float>(stats.visits()) / placeCount;
        if (recap) card.hint = places[r.last].name;
        else if (c.nearby.meters > 75) card.hint = places[c.nearby.index].name;
        else if (c.nearby.dwell) card.hint = "Stay on foot for " + clockText(clearMs - c.nearby.dwell, true);
        else card.hint = c.prev.onFoot ? c.suggestion() : "Step out and stay on foot for 3 seconds";
    }
    if (c.practice) card.status = (recap || i == escapes ? "P / " : "PRACTICE / ") + card.status;
    return card;
}

// The same drawing uses Kerosene's movable widget or ViceHook's normalized
// coordinates. All positions below are 1080p design units.
struct Canvas {
    const KeroseneApiV1* api;
    float left, top;

    void box(float x, float y, float w, float h, U32 color, float radius = 0) const {
        if (w <= 0) return;
        if (!api) { drawRect((left + x) / 1920, (top + y) / 1080, w / 1920, h / 1080, color); return; }
        KeroBoxStyleV1 style{};
        style.size = sizeof style;
        style.fill = color;
        style.radius = radius;
        if (radius > 5) { style.border = 0xffffff21; style.border_width = 1; }
        api->draw_box(api->context, x, top + y, w, h, &style);
    }
    void text(float x, float y, const std::string& str, float size, U32 color, float max,
              bool right = false, int font = KEROSENE_FONT_DEFAULT) const {
        if (str.empty()) return;
        if (!api) {
            const float length = getTextWidthFont(str.c_str(), size / 1080, font) * 1920;
            if (length > max) size *= max / length;
            drawTextFont(str.c_str(), (left + x) / 1920, (top + y - size * .63f) / 1080,
                         size / 1080, color, right ? 2 : 0, font);
            return;
        }
        KeroTextStyleV1 st = KEROSENE_TEXT_STYLE(size, color);
        st.font = font;
        // The narrowest fields may contain a long localized goal or amount.
        // Fit text before applying the final ellipsis guard.
        if (str.size() > 8 && KEROSENE_API_HAS(api, measure_text) && api->measure_text) {
            float measuredHeight{};
            const float length = api->measure_text(api->context, str.c_str(), &st, &measuredHeight);
            if (length > max) st.font_size = std::max(12.f, size * max / length);
        }
        st.flags = KEROSENE_TEXT_ELLIPSIS | KEROSENE_TEXT_MIDDLE | (right ? KEROSENE_TEXT_RIGHT : 0);
        st.max_width = max;
        api->draw_text_ex(api->context, x, top + y, str.c_str(), &st);
    }
    template<size_t N> void icon(float x, float y, const float (&pts)[N], U32 color) const {
        float xy[N];
        for (size_t i = 0; i < N; i += 2) {
            xy[i] = api ? x + pts[i] : (left + x + pts[i]) / 1920;
            xy[i+1] = (top + y + pts[i+1]) / (api ? 1.f : 1080.f);
        }
        if (api) api->draw_poly(api->context, xy, static_cast<U32>(N / 2), color);
        else drawPoly(xy, static_cast<int>(N / 2), color);
    }
    void tick(float x, float y) const {
        constexpr float path[]{-8,-1, -6,-3, -2,1, 6,-7, 8,-5, -2,5};
        icon(x, y, path, mint);
    }
    void header(const Card& v, float y, U32 accent) const {
        constexpr float star[]{0,-6, 1.6f,-2, 5.8f,-2, 2.5f,.8f, 3.8f,5, 0,2.7f, -3.8f,5, -2.5f,.8f, -5.8f,-2, -1.6f,-2};
        const float starX = v.name.size() > 10 ? 167.f : 100.f;
        const float titleWidth = v.stars ? starX - 25 : 198.f;
        const float statusWidth = v.stars ? width - 18 - starX - 13 * v.stars : 104.f;
        text(14, y, v.name, v.name.size() > 19 ? 15.f : 16.f, white, titleWidth);
        for (unsigned i = 0; i < v.stars; ++i) icon(starX + 13 * i, y, star, gold);
        text(width - 14, y, v.status, 15, accent, statusWidth, true, KEROSENE_FONT_CONDENSED);
    }
    void draw(const Card& v, Shape shape, unsigned id) const {
        constexpr float inset = 14, right = width - inset, span = width - 2 * inset;
        constexpr int semi = KEROSENE_FONT_SEMICONDENSED;
        const bool compact = shape == Shape::compact;
        box(0, 0, width, heightOf(shape), 0x0b1524dd, 8);
        if (shape == Shape::complete) {
            tick(18, 19);
            const bool showValue = id < goalCount;
            text(36, 18, v.name, 16, white, showValue ? 148.f : 203.f);
            if (showValue) text(240, 18, id == escapes ? v.detail : v.value, 16, muted, 54, true, semi);
            text(right, 18, v.status, 15, mint, 78, true, KEROSENE_FONT_CONDENSED);
            return;
        }
        if (shape == Shape::ended) {
            header(v, 13, coral);
            const bool shortfall = id < goalCount && goals[id].targetMs;
            text(inset, 33, v.hint, 15, muted, shortfall ? 174.f : span, false, semi);
            if (shortfall) text(right, 33, v.value + "  /  " + v.detail, 15, coral, 128, true, semi);
            return;
        }

        header(v, compact ? 14.f : 17.f, v.color);
        const float y = compact ? 36.f : 43.f;
        if (compact && id == tour) {
            text(inset, y, v.hint, 15, white, 205, false, semi);
        } else {
            const float size = v.value.size() > 6 ? 21.f : compact ? 24.f : 32.f;
            text(inset, y, v.value, size, white, 95, false, KEROSENE_FONT_CONDENSED);
            text(116, y, v.detail, compact ? 16.f : 18.f, v.color, 99, false, semi);
        }
        text(right, y, v.record, 16, muted, 101, true, semi);
        const float barY = compact ? 50.f : 63.f;
        box(inset, barY, span, 3, dim, 1.5f);
        box(inset, barY, span * std::clamp(v.progress, 0.f, 1.f), 3, v.color, 1.5f);
        if (compact) return;
        if (v.hint.size() <= 43) {
            text(inset, 86, v.hint, 15, muted, span, false, semi);
        } else {
            const auto split = v.hint.rfind(' ', v.hint.size() / 2 + 5);
            text(inset, 78, v.hint.substr(0, split), 14, muted, span, false, semi);
            if (split != std::string::npos) text(inset, 95, v.hint.substr(split + 1), 14, muted, span, false, semi);
        }
    }
};
} // namespace

unsigned cards(const Coach& c) { return Layout(c).size; }
float hudHeight(const Coach& c, bool preview) { return preview ? cardHeight : Layout(c).height; }

void drawHud(const KeroseneApiV1* api, const Coach& c, bool preview, float frameHeight) {
    Canvas panel{api, 1920.f - width - 44.f, api ? 0.f : 202.f};
    if (preview) {
        const Card sample{"Migraine", "PREVIEW", "5:12", "0:48 left", "Best  5:25", "Hold six stars for 6:00", 312.f/360, 6, mint};
        // The widget editor may have retained a short result's dimensions.
        if (frameHeight > 0 && frameHeight < compactHeight) {
            panel.box(0, 0, width, frameHeight, 0x0b1524dd, 8);
            panel.header(sample, frameHeight / 2, mint);
        } else {
            panel.draw(sample, frameHeight > 0 && frameHeight < cardHeight ? Shape::compact : Shape::full, migraine);
        }
        return;
    }
    const Layout layout(c);
    for (unsigned row = 0; row < layout.size; ++row) {
        const auto& item = layout.items[row];
        panel.draw(item.id == goalCount ? bookCard(c) : makeCard(c, item.id), item.shape, item.id);
        panel.top += heightOf(item.shape) + gap;
    }
}

std::string info(const Coach& c, unsigned i, unsigned field) {
    const auto& r = c.stats().records[i];
    const auto& run = c.runs[i];
    switch (field) {
    case current:
        if (c.completed(i)) return "Completed";
        if (!c.pinned(i)) return "Off";
        if (i == jumps) return c.flight.flying ? distanceText(c.flight.cm / 100.f) : to_string(c.flight.chain) + " in vehicle";
        if (i == tour) return c.suggestion();
        if (run.blocked) return "Wait for next chase";
        if (!run.active) return "Waiting for " + to_string(goals[i].stars) + (i == warmup ? "+ star" : " stars");
        return clockText(run.elapsed) + (run.scored ? "  /  Met" : run.clear ? "  /  Clearing" : "  /  Valid");
    case previous:
        if (r.why == Result::none) return "--";
        if (i == tour) return places[r.last].name;
        if (i == jumps) return distanceText(r.last / 100.f) + " / " + reason(r.why);
        return clockText(r.last) + " / " + reason(r.why);
    case best: return bestText(c, i);
    case attempts: return count(r.hits, r.attempts);
    case streak: return count(c.stats().streak, c.stats().bestStreak);
    default: return {};
    }
}

void drawMenu(const Coach& c, int selected, const char* status, const char* storage) {
    Canvas menu{nullptr, 48, 120};
    constexpr const char* actions[] = {"Tracking", "Practice mode", "Show HUD", "Notifications",
                                       "Cancel current attempts", "Preview HUD", "Restart landmark tour", "All challenges  /  80 story + 62 unlocks"};
    menu.box(0, 0, 464, 706, 0x0d1524f7);
    menu.text(20, 33, "CHALLENGE COACH", 32, white, 270, false, KEROSENE_FONT_CONDENSED);
    menu.text(444, 33, c.practice ? "PRACTICE" : "LOCAL", 16, mint, 150, true);
    for (int i = 0; i < rowCount; ++i) {
        const float y = 86.f + i * 36;
        if (i == selected) menu.box(12, y - 18, 440, 36, 0x264958ff);
        const bool pin = i < goalCount;
        menu.text(22, y, pin ? goals[i].name : actions[i - goalCount], 19, white, pin ? 300.f : 412.f);
        if (pin && c.completed(i)) {
            menu.tick(371, y);
            menu.text(442, y, c.profile.pinned(i) ? "Done" : "Replay", 18, mint, 60, true);
        } else if (i <= notices) {
            const bool on = pin ? c.profile.pinned(i) : i == tracking ? c.enabled : i == training ? c.practice :
                            i == display ? c.profile.hud != 0 : c.profile.alerts != 0;
            menu.text(442, y, on ? (pin ? "Pinned" : "On") : "Off", 18, on ? mint : muted, 95, true);
        }
    }
    if (selected < goalCount) {
        const unsigned id = static_cast<unsigned>(selected);
        menu.text(22, 546, info(c, id, current), 18, mint, 420);
        menu.text(22, 573, "Last   " + info(c, id, previous), 17, white, 420);
        menu.text(22, 594, "Best   " + info(c, id, best) + "      Hits   " + info(c, id, attempts), 17, white, 420);
        menu.text(22, 623, id == escapes ? "Streak / best   " + info(c, id, streak) : goals[id].help, 16, muted, 420);
    } else {
        menu.text(22, 546, "Nearby   " + c.suggestion(), 17, white, 420);
        menu.text(22, 578, "Practice keeps separate session records.", 17, muted, 420);
        menu.text(22, 613, "Local estimates only. Check Progress in GTA.", 17, muted, 420);
    }
    menu.text(22, 656, std::string(c.enabled ? status : "Tracking off") + "   /   " + storage +
            (c.havePrev ? "   /   Stars " + to_string(c.prev.wanted) : ""), 16, muted, 420);
    menu.text(22, 683, "Up / Down    Enter to select    Alt+C to close", 16, mint, 420);
}

void drawBook(const Coach& c, unsigned selection, unsigned line) {
    const auto& b = c.book;
    const auto& group = groups[groupOf(selection)];
    Canvas menu{nullptr, 48, 120};
    menu.box(0, 0, 552, 706, 0x0d1524f7);
    menu.text(20, 33, "CHALLENGES", 32, white, 255, false, KEROSENE_FONT_CONDENSED);
    menu.text(532, 33, count(b.completed(8), storyCount) + " story", 18, mint, 200, true);
    menu.box(12, 66.f + 36 * line, 528, 36, 0x264958ff);
    menu.text(22, 84, "Category", 19, white, 150);
    menu.text(530, 84, std::string("<  ") + group.name + "  >", 19, blue, 360, true);
    menu.text(22, 120, count(selection - group.start + 1, group.size), 18, muted, 95);
    menu.text(530, 120, std::string("<  ") + catalog[selection].name + "  >", 19, blue, 380, true);
    menu.text(22, 156, "Pin selection", 19, white, 220);
    if (b.done(selection)) menu.tick(519, 156);
    menu.text(b.done(selection) ? 496.f : 530.f, 156, b.progress(selection), 18, mint, 250, true);
    for (unsigned i = 0; i < bookActions; ++i) {
        const float y = 192.f + i * 36;
        menu.text(22, y, bookLabels[i], 19, white, 280);
        if (i == chooseStep) menu.text(530, y, b.stepText(), 19, blue, 200, true);
    }
    menu.text(22, 426, method(selection), 18, blue, 248);
    const std::string help = catalog[selection].help;
    const auto split = help.size() > 60 ? help.rfind(' ', 60) : std::string::npos;
    menu.text(22, 460, help.substr(0, split), 17, white, 506);
    if (split != std::string::npos) menu.text(22, 483, help.substr(split + 1), 17, white, 506);
    menu.text(22, 540, "Pinned   " + b.title(), 20, mint, 506);
    if (b.pinned()) menu.text(22, 572, b.progress(b.focus()) + "    /    " + b.status(), 18, white, 506);
    menu.text(22, 602, b.hint(), 16, muted, 506);
    menu.text(22, 652, "Left / right to browse     Enter to select     Back to return", 16, muted, 506);
    menu.text(22, 679, "Alt+L logs progress on the pinned goal", 16, mint, 506);
}
} // namespace cc
