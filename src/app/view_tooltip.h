// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_arguments.h"
#include "content/content_set.h"
#include "ui/tooltip_layout.h"
#include <array>
#include <optional>

namespace HackerElite {
inline TooltipLayout selectTooltipLayout(const ContentSet &content, std::string_view screen, int width, int height) {
    using enum ScriptKind;
    using ViewArguments::number;
    std::optional<TooltipLayout> layout;
    bool composing = false;
    const std::array<ScriptValue, 3> facts{std::string(screen), std::int64_t(width), std::int64_t(height)};
    auto view = content.activateView("hacker-elite:tooltip", {
        {"bar", {Integer, Integer, Integer, Integer, Integer, Integer, Integer, Integer, Integer}, Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                if (!composing || layout) throw std::runtime_error("Unexpected tooltip bar declaration");
                const int x = number(args[0], 0, width - 1);
                const int y = number(args[1], 0, height - 1);
                const int w = number(args[2], 1, width - x);
                const int h = number(args[3], 1, height - y);
                layout = TooltipLayout{{x, y, w, h}, number(args[4], 0, (w - 1) / 2), number(args[5], 0, (h - 1) / 2),
                                       number(args[6], 0, h - 1), number(args[7], 1, height),
                                       static_cast<std::uint32_t>(number(args[8], 1, 30000))};
                return {};
            }},
    });
    composing = true;
    if (std::get<std::string>(view->invoke("compose", facts)) != "form" || !layout)
        throw std::runtime_error("Missing tooltip layout");
    return *layout;
}
}
