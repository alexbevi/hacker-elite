// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/game_entry.h"
#include "app/view_arguments.h"
#include "ui/map_route.h"
#include <algorithm>
#include <vector>

namespace HackerElite {
class MapRouteView {
public:
    void prepare(const GameEntry::Form &form, const std::vector<std::string> &upgrades,
                 bool connected, std::size_t count, int cursor = -1) {
        if (_style && count == _count && cursor == _cursor && connected == _connected && upgrades == _upgrades)
            return;

        using enum ScriptKind;
        using namespace ViewArguments;
        using Args = std::span<const ScriptValue>;
        _style.reset();
        std::optional<MapRouteStyle> next;
        const std::array<ScriptValue, 5> args{form.page, std::string("route"), connected,
                                              std::int64_t(count), std::int64_t(cursor)};
        const auto result = form.content.invokeView(form.target, "compose", args, {
            {"has_upgrade", {String}, Boolean, [&](Args a) {
                return std::ranges::find(upgrades, string(a[0])) != upgrades.end();
            }},
            {"route_style", {Integer, Integer, Integer, Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
                if (next) throw std::runtime_error("Duplicate route style");
                const int visible = number(a[0], 1, static_cast<int>(count));
                next = MapRouteStyle{std::size_t(visible), std::size_t(number(a[1], 1, visible)),
                                     packedColor(a[2]), packedColor(a[3]), unsigned(number(a[4], 1, 256))};
                return {};
            }}});
        if (result != "form" || !next) throw std::runtime_error("Missing route style");
        _upgrades = upgrades;
        _connected = connected;
        _count = count;
        _cursor = cursor;
        _style = next;
    }

    const std::optional<MapRouteStyle> &style() const { return _style; }

private:
    std::vector<std::string> _upgrades;
    bool _connected = false;
    std::size_t _count = 0;
    int _cursor = -1;
    std::optional<MapRouteStyle> _style;
};
} // namespace HackerElite
