// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include <array>

namespace HackerElite {
struct ViewRoute {
    std::string target, collection, snapshot, parent, adapter;
};

inline ViewRoute lookupView(const ContentSet &content, std::string_view entry, std::string_view operation) {
    ViewRoute route;
    using enum ScriptKind;
    auto source = [&route](const char *operation, std::string &slot) {
        return ScriptHostFunction{operation, {String}, Nil, [&route, &slot](std::span<const ScriptValue> values) -> ScriptValue {
            const auto &name = std::get<std::string>(values.front());
            if (!route.collection.empty() || !route.snapshot.empty() || name.empty())
                throw std::runtime_error("Expected one named view source");
            slot = name;
            return {};
        }};
    };
    const std::array<ScriptValue, 1> args{std::string(operation)};
    route.target = content.invokeView(entry, "open", args,
        {source("collection", route.collection), source("snapshot", route.snapshot),
         {"adapter", {String}, Nil, [&](auto values) -> ScriptValue {
             const auto &name = std::get<std::string>(values.front());
             if (!route.adapter.empty() || name.empty()) throw std::runtime_error("Expected one route adapter");
             route.adapter = name;
             return {};
         }},
         {"parent", {String}, Nil, [&](auto values) -> ScriptValue {
             const auto &name = std::get<std::string>(values.front());
             if (!route.parent.empty() || name.empty()) throw std::runtime_error("Expected one parent menu");
             route.parent = name;
             return {};
         }}});
    if (route.target.empty() && (!route.collection.empty() || !route.snapshot.empty() ||
                                 !route.parent.empty() || !route.adapter.empty()))
        throw std::runtime_error("A route declaration requires a view");
    return route;
}
} // namespace HackerElite
