// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/gateway_locations.h"
#include "content/content_set.h"
#include <stdexcept>
namespace HackerElite {
namespace {
int checkedCoordinate(BehaviorInstance &instance, std::span<const ScriptValue> arguments, int limit,
                      const ScriptCancellation &cancellation) {
    const auto value = std::get<std::int64_t>(instance.invoke("coordinate", arguments, cancellation));
    if (value < 0 || value >= limit)
        throw std::runtime_error("Gateway location provider returned an out-of-map coordinate");
    return static_cast<int>(value);
}
}

WorldPoint resolveOpeningLocalhost(const ContentSet &content, bool defcon, ScriptCancellation cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.opening-localhost";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto coordinate = exports.find("coordinate");
    if (!selected.requirements.contains("opening-localhost-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || coordinate == exports.end() || coordinate->second.result != Integer ||
        coordinate->second.arguments != std::vector{Boolean, String})
        throw std::runtime_error("Invalid opening localhost coordinate contract");
    auto instance = content.activate(target, {}, cancellation);
    const std::array<ScriptValue, 2> x{defcon, std::string("x")}, y{defcon, std::string("y")};
    return {checkedCoordinate(*instance, x, 594, cancellation), checkedCoordinate(*instance, y, 315, cancellation)};
}

std::array<WorldPoint, 8> resolveGatewayLocations(const ContentSet &content, bool defcon, ScriptCancellation cancellation) {
    constexpr auto target = "hacker-elite:world.gateway-locations";
    const auto selected = content.behavior(target);
    const auto found = selected.declaration.exports.find("coordinate");
    if (!selected.requirements.contains("gateway-locations-v1") || selected.declaration.exports.size() != 1
        || found == selected.declaration.exports.end()
        || found->second.arguments != std::vector{ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::String}
        || found->second.result != ScriptKind::Integer)
        throw std::runtime_error("Gateway location provider requires gateway-locations-v1 and coordinate(integer, boolean, string) -> integer");
    auto instance = content.activate(target, {}, cancellation);
    std::array<WorldPoint, 8> points{};
    for (std::size_t i = 0; i < points.size(); ++i) {
        for (const std::string axis : {"x", "y"}) {
            const std::array<ScriptValue, 3> arguments{std::int64_t(i), defcon, axis};
            (axis == "x" ? points[i].x : points[i].y) =
                checkedCoordinate(*instance, arguments, axis == "x" ? 594 : 315, cancellation);
        }
    }
    if (cancellation && cancellation->load()) throw std::runtime_error("Gateway location resolution cancelled");
    return points;
}
}
