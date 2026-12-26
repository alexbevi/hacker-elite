// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_arguments.h"
#include "ui/view_image.h"
#include <algorithm>
#include <array>

namespace HackerElite::TaskView {
struct Control {
    SDL_Rect bounds{};
    SDL_Point offset{};
    std::string id, action, label, tooltip;
};

using SpriteSet = std::array<std::string, 3>;

inline std::size_t indexOf(std::span<const std::string_view> names, std::string_view name) {
    const auto found = std::ranges::find(names, name);
    if (found == names.end()) throw std::runtime_error("Unknown task window role or phase");
    return static_cast<std::size_t>(found - names.begin());
}

inline ScriptHostFunction controlBinding(std::span<const std::string_view> roles, std::span<Control> controls) {
    using enum ScriptKind;
    using namespace ViewArguments;
    return {"control", {String, String, Integer, Integer, Integer, Integer, Integer, Integer, String, String, String},
            Nil, [roles, controls](auto values) -> ScriptValue {
                auto &control = controls[indexOf(roles, string(values[0]))];
                const auto &id = string(values[1]);
                if (!control.id.empty() || id.empty() || id.size() > 128 || id.find(char(0)) != id.npos)
                    throw std::runtime_error("Invalid or duplicate task window control");
                control.id = id;
                control.bounds = region(values.subspan(2, 4));
                control.offset = {number(values[6], -1023, 1023), number(values[7], -767, 767)};
                control.action = string(values[8]);
                control.label = string(values[9]);
                control.tooltip = string(values[10]);
                if (control.action.size() > 64)
                    throw std::runtime_error("Task window action is too long");
                return {};
            }};
}

inline ScriptHostFunction spriteBinding(std::span<const std::string_view> roles, std::span<SpriteSet> sets) {
    using enum ScriptKind;
    using namespace ViewArguments;
    return {"sprites", {String, String, String, String}, Nil, [roles, sets](auto values) -> ScriptValue {
        auto &sprites = sets[indexOf(roles, string(values[0]))];
        if (!sprites.front().empty()) throw std::runtime_error("Duplicate task window sprites");
        for (std::size_t i = 0; i < sprites.size(); ++i) {
            const auto &name = string(values[i + 1]);
            if (!viewAssetName(name) || !name.ends_with(".tif"))
                throw std::runtime_error("Invalid task window sprite");
            sprites[i] = name;
        }
        return {};
    }};
}

inline ScriptHostFunction captionBinding(std::span<const std::string_view> phases, std::span<std::string> captions) {
    using enum ScriptKind;
    using namespace ViewArguments;
    return {"caption", {String, String}, Nil, [phases, captions](auto values) -> ScriptValue {
        auto &key = captions[indexOf(phases, string(values[0]))];
        if (!key.empty() || string(values[1]).empty())
            throw std::runtime_error("Invalid or duplicate task window caption");
        key = string(values[1]);
        return {};
    }};
}
} // namespace HackerElite::TaskView
