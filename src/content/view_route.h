// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include <array>

namespace HackerElite {
struct ViewRoute {
    std::string target, collection;
};

inline ViewRoute lookupView(const ContentSet &content, std::string_view entry, std::string_view operation) {
    ViewRoute route;
    using enum ScriptKind;
    const ScriptHostFunction collection{"collection", {String}, Nil, [&](std::span<const ScriptValue> values) -> ScriptValue {
        const auto &name = std::get<std::string>(values.front());
        if (!route.collection.empty() || name.empty()) throw std::runtime_error("Expected one named collection");
        route.collection = name;
        return {};
    }};
    const std::array<ScriptValue, 1> args{std::string(operation)};
    route.target = content.invokeView(entry, "open", args, {collection});
    if (route.target.empty() && !route.collection.empty())
        throw std::runtime_error("A collection requires a view");
    return route;
}
} // namespace HackerElite
