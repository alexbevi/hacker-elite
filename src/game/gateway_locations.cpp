// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/gateway_locations.h"
#include "content/content_set.h"
#include <stdexcept>
namespace HackerElite {
std::array<WorldPoint, 8> resolveGatewayLocations(const ContentSet &content, bool defcon, ScriptCancellation cancellation) {
    constexpr auto target = "org.hackerelite.base:world.gateway-locations";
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
            const auto value = std::get<std::int64_t>(instance->invoke("coordinate", arguments, cancellation));
            if (value < 0 || value >= (axis == "x" ? 594 : 315))
                throw std::runtime_error("Gateway location provider returned an out-of-map coordinate");
            (axis == "x" ? points[i].x : points[i].y) = static_cast<int>(value);
        }
    }
    if (cancellation && cancellation->load()) throw std::runtime_error("Gateway location resolution cancelled");
    return points;
}
}
