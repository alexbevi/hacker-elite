// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/world_map_layout.h"
#include "resources/detail.h"
#include "scripts/program.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace HackerElite;
namespace {
void require(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
template <class F> void rejects(F action) {
    try {
        action();
    } catch (const std::invalid_argument &) {
        return;
    }
    throw std::runtime_error("Invalid map layout input was accepted");
}
bool equal(const SDL_Rect &a, const SDL_Rect &b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }
bool same(const WorldMapLayout &a, const WorldMapLayout &b) {
    if (a.cost() != b.cost() || a.complete() != b.complete() || a.locations().size() != b.locations().size())
        return false;
    for (std::size_t i = 0; i < a.locations().size(); ++i) {
        const auto &left = a.locations()[i], &right = b.locations()[i];
        if (left.address != right.address || left.base.x != right.base.x || left.base.y != right.base.y ||
            left.temporary != right.temporary || bool(left.label) != bool(right.label) ||
            (left.label && !equal(*left.label, *right.label)) || left.positions.size() != right.positions.size())
            return false;
        for (std::size_t j = 0; j < left.positions.size(); ++j)
            if (!equal(left.positions[j], right.positions[j]))
                return false;
    }
    return true;
}
std::int64_t measuredCost(const WorldMapLayout &layout, SDL_Rect bounds) {
    std::int64_t cost = 0;
    for (int y = bounds.y; y < bounds.y + bounds.h; ++y) {
        for (int x = bounds.x; x < bounds.x + bounds.w; ++x) {
            std::int64_t count = 0;
            const auto covers = [&](std::int64_t left, std::int64_t top, int width, int height) {
                return x >= left && y >= top && x < left + width && y < top + height;
            };
            for (const auto &location : layout.locations()) {
                count += covers(location.base.x, location.base.y, 7, 7);
                count += covers(std::int64_t(location.base.x) - 7, std::int64_t(location.base.y) - 7, 21, 21);
                if (location.label) {
                    const auto &label = *location.label;
                    count += covers(label.x, label.y, label.w, label.h);
                }
            }
            if (count)
                cost += count * (count + 1) / 2 - 1;
        }
    }
    return cost;
}
void verify(const WorldMapLayout &layout, SDL_Rect bounds) {
    require(layout.cost() == measuredCost(layout, bounds),
            "Incremental cost differs from complete overlap measurement");
    for (const auto &location : layout.locations()) {
        if (location.label) {
            require(std::ranges::any_of(location.positions, [&](auto rect) { return equal(rect, *location.label); }),
                    "Chosen label is not a fitting candidate");
            const auto &rect = *location.label;
            require(rect.x >= bounds.x && rect.y >= bounds.y && rect.x + rect.w <= bounds.x + bounds.w &&
                        rect.y + rect.h <= bounds.y + bounds.h,
                    "Label escaped map bounds");
        } else
            require(location.positions.empty(), "A fitting label was omitted");
    }
}
class LabelFixture {
public:
    LabelFixture(const std::string &source, const std::string &clearanceSource)
        : policy(source, "map_label_candidates.lua", {
            {"candidate", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
             [this](std::span<const ScriptValue> args) -> ScriptValue {
                 offsets.push_back({static_cast<int>(std::get<std::int64_t>(args[0])),
                                    static_cast<int>(std::get<std::int64_t>(args[1]))});
                 return {};
             }},
        }) {
        ScriptProgram reservation(clearanceSource, "map_label_clearance.lua", {
            {"reserve", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer},
             ScriptKind::Nil, [this](std::span<const ScriptValue> args) -> ScriptValue {
                 clearance.push_back({static_cast<int>(std::get<std::int64_t>(args[0])),
                                      static_cast<int>(std::get<std::int64_t>(args[1])),
                                      static_cast<int>(std::get<std::int64_t>(args[2])),
                                      static_cast<int>(std::get<std::int64_t>(args[3]))});
                 return {};
             }},
        });
        const std::array<ScriptValue, 2> size{std::int64_t(7), std::int64_t(7)};
        require(std::holds_alternative<std::monostate>(reservation.invoke("compose", size)),
                "Bundled clearance policy did not return nil");
    }

    void add(WorldMapLayout &layout, SDL_Rect bounds, std::string address, SDL_Point base,
             WorldMapLayout::LabelSize size, bool temporary = false) {
        offsets.clear();
        const std::array<ScriptValue, 10> facts{
            std::int64_t(base.x), std::int64_t(base.y), std::int64_t(7), std::int64_t(7),
            std::int64_t(size.width), std::int64_t(size.height), std::int64_t(bounds.x), std::int64_t(bounds.y),
            std::int64_t(bounds.w), std::int64_t(bounds.h)};
        require(std::holds_alternative<std::monostate>(policy.invoke("candidates", facts)),
                "Bundled candidate policy did not return nil");
        layout.addLocation(std::move(address), base, size, offsets, clearance, temporary);
    }

private:
    std::vector<SDL_Point> offsets;
    std::vector<SDL_Rect> clearance;
    ScriptProgram policy;
};

WorldMapLayout crowded(LabelFixture &fixture, SDL_Rect bounds) {
    WorldMapLayout layout(bounds, 11);
    for (int i = 0; i < 16; ++i)
        fixture.add(layout, bounds, "host-" + std::to_string(i),
                    {bounds.x + 30 + (i % 4) * 8, bounds.y + 30 + (i / 4) * 8}, {24, 13});
    return layout;
}
void candidates(LabelFixture &fixture) {
    const SDL_Rect bounds{0, 0, 100, 100};
    WorldMapLayout layout(bounds, 7);
    fixture.add(layout, bounds, "all", {50, 50}, {11, 13});
    const std::array<SDL_Rect, 8> expected{{{45, 36, 11, 13},
                                            {45, 57, 11, 13},
                                            {57, 57, 11, 13},
                                            {58, 50, 11, 13},
                                            {57, 38, 11, 13},
                                            {39, 38, 11, 13},
                                            {37, 50, 11, 13},
                                            {39, 57, 11, 13}}};
    const auto locations = layout.locations();
    const auto &positions = locations.front().positions;
    require(positions.size() == expected.size(), "Native candidate count changed");
    for (std::size_t i = 0; i < expected.size(); ++i)
        require(equal(positions[i], expected[i]), "Native candidate geometry/order changed");
    layout.finish([] { return 0; });
    verify(layout, bounds);

    WorldMapLayout unfitting(bounds, 7);
    constexpr std::array<SDL_Point, 1> direct{{{0, 0}}};
    unfitting.addLocation("too-wide", {50, 50}, {std::numeric_limits<int>::max(), 13}, direct, {});
    unfitting.addLocation("blank", {50, 50}, {0, 13}, direct, {});
    unfitting.addLocation("outside", {std::numeric_limits<int>::min(), std::numeric_limits<int>::max()},
                          {10, 13}, direct, {});
    unfitting.finish([] { return 0; });
    for (const auto &location : unfitting.locations())
        require(!location.label, "An unfitting label was retained");
    const SDL_Rect exactBounds{0, 0, 20, 13};
    WorldMapLayout exact(exactBounds, 1);
    fixture.add(exact, exactBounds, "edge", {-7, -7}, {20, 13});
    require(exact.locations()[0].positions.size() == 1 && equal(*exact.locations()[0].label, exactBounds),
            "Exact right/bottom containment was rejected");
    exact.finish([] { return 0; });
    verify(exact, exactBounds);
    WorldMapLayout noLabels(bounds, 1);
    fixture.add(noLabels, bounds, "point", {40, 40}, {0, 13});
    noLabels.finish([] { return 0; });
    require(noLabels.complete() && noLabels.cost() == 98, "Marker/halo overlap weight changed");
    fixture.add(noLabels, bounds, "same-point", {40, 40}, {0, 13}, true);
    require(noLabels.cost() == 1225, "Multiple occupancy weight changed");
    noLabels.removeTemporary();
    require(noLabels.cost() == 98, "Temporary subtraction changed overlap weight");
    WorldMapLayout localized(bounds, 7);
    fixture.add(localized, bounds, "tall-script", {50, 50}, {11, 24});
    require(localized.locations()[0].positions[0].y == 25 && localized.locations()[0].positions[0].h == 24,
            "Measured label height was replaced by the native height");
    localized.finish([] { return 0; });
    verify(localized, bounds);
    rejects([&] { localized.addLocation("invalid-height", {50, 50}, {10, 0}, direct, {}); });
}
void customClearance() {
    WorldMapLayout layout({0, 0, 10, 10}, 7);
    constexpr std::array<SDL_Rect, 2> clipped{{{-2, -2, 4, 4}, {0, 0, 4, 4}}};
    layout.addLocation("marker", {0, 0}, {0, 13}, {}, clipped);
    layout.finish([] { return 0; });
    require(layout.cost() == 8, "Marker-relative reservations did not clip to the viewport");

    constexpr std::array<SDL_Rect, 1> temporary{{{1, 1, 2, 2}}};
    layout.addLocation("temporary", {0, 0}, {0, 13}, {}, temporary, true);
    require(layout.cost() == 17, "New temporary reservation did not add occupancy");
    layout.removeTemporary();
    require(layout.cost() == 8, "Temporary reservation changed permanent occupancy");

    constexpr std::array<SDL_Rect, 1> invalid{{{0, 0, -1, 1}}};
    rejects([&] { layout.addLocation("invalid", {0, 0}, {0, 13}, {}, invalid, true); });
    require(layout.locations().size() == 1 && layout.cost() == 8, "Invalid reservation changed occupancy");
}

void annealing(LabelFixture &fixture) {
    const SDL_Rect bounds{23, 50, 100, 100};
    auto layout = crowded(fixture, bounds);
    auto repeat = layout;
    const auto initial = measuredCost(layout, bounds);
    unsigned updates = 0;
    while (!layout.complete()) {
        layout.update();
        repeat.update();
        require(same(layout, repeat), "A fixed UI seed/call sequence was not repeatable");
        verify(layout, bounds);
        require(++updates <= 200, "Layout did not terminate within its round bound");
    }
    require(layout.cost() < initial, "Authored crowded labels did not reduce overlap");
    const auto stable = layout;
    layout.update();
    layout.finish([] { return 42; });
    require(same(layout, stable), "Completed layout continued moving labels");
    for (int i = 0; i < 12; ++i) {
        fixture.add(layout, bounds, "temporary", {70, 90}, {35, 13}, true);
        verify(layout, bounds);
        require(layout.complete(), "Temporary route label restarted completed placement");
        layout.removeTemporary();
        require(same(layout, stable), "Temporary route refresh moved known labels or retained occupancy");
    }
    auto running = crowded(fixture, bounds);
    const auto initialRunning = running;
    running.update();
    require(same(initialRunning, crowded(fixture, bounds)), "Updating a copy changed the preceding layout");
    fixture.add(running, bounds, "temporary", {60, 80}, {30, 13}, true);
    verify(running, bounds);
    running.update();
    verify(running, bounds);
    running.removeTemporary();
    verify(running, bounds);
    fixture.add(running, bounds, "new-known", {75, 90}, {20, 13});
    require(!running.complete(), "New permanent location did not restart layout");
    running.update();
    verify(running, bounds);
    running.finish([] { return 0; });
    verify(running, bounds);
}
void clockAndValidation(LabelFixture &fixture) {
    const SDL_Rect bounds{23, 50, 100, 100};
    auto timed = crowded(fixture, bounds), once = timed;
    once.update();
    const std::array<std::uint32_t, 3> times{1000, 2499, 2500};
    std::size_t call = 0;
    timed.finish([&] {
        require(call < times.size(), "Layout exceeded its 1500ms budget");
        return times[call++];
    });
    require(call == 3 && !timed.complete() && same(timed, once), "Timeout did not retain exactly one update");
    const auto previous = timed;
    call = 0;
    timed.finish([&] { return call++ ? 1484U : 0xfffffff0U; });
    require(call == 2 && same(timed, previous), "Wrapping clock admitted an update at exactly 1500ms");
    rejects([&] { timed.finish({}); });
    rejects([&] { timed.addLocation("", {0, 0}, {1, 13}, {}, {}); });
    rejects([&] { timed.addLocation(std::string("bad\0id", 6), {0, 0}, {1, 13}, {}, {}); });
    rejects([&] { timed.addLocation("host-0", {0, 0}, {1, 13}, {}, {}); });
    rejects([&] { timed.addLocation("bad-width", {0, 0}, {-1, 13}, {}, {}); });
    require(same(timed, previous), "Rejected input changed prepared layout");
    auto replay = previous;
    timed.update();
    replay.update();
    require(same(timed, replay), "Rejected input consumed UI randomness");
    for (const auto invalid : {SDL_Rect{0, 0, 0, 1},
                               {0, 0, 1, -1},
                               {0, 0, 32767, 32767},
                               {std::numeric_limits<int>::max(), 0, 1, 1},
                               {0, std::numeric_limits<int>::max(), 1, 1}})
        rejects([&] { WorldMapLayout rejected(invalid, 1); });
    WorldMapLayout empty(bounds, 1);
    empty.update();
    empty.removeTemporary();
    empty.finish([] { return 0; });
    require(empty.complete() && empty.cost() == 0, "Empty layout did not settle");
}
} // namespace
int main(int argc, char **argv) {
    try {
        require(argc == 3, "Expected paths to bundled label candidate and clearance policies");
        const auto readScript = [](std::string_view path) {
            const auto bytes = Detail::readFile(std::filesystem::path(std::u8string(path.begin(), path.end())),
                                                64 * 1024);
            return std::string(bytes.begin(), bytes.end());
        };
        LabelFixture fixture(readScript(argv[1]), readScript(argv[2]));
        candidates(fixture);
        customClearance();
        annealing(fixture);
        clockAndValidation(fixture);
        std::cout << "World map label layout checks passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "World map label layout: " << error.what() << '\n';
        return 1;
    }
}
