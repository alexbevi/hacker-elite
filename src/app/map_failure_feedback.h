// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_arguments.h"
#include "content/content_set.h"

#include <algorithm>
#include <array>
#include <optional>
#include <span>
#include <utility>

namespace HackerElite {

enum class MapFailure { Action, RouteDrawing, Update, Hover, Request, Count };

class MapFailureFeedback {
public:
    enum class Mode { Compact, Expanded };
    using Message = std::pair<CatalogSelection, CatalogSelection>;

    MapFailureFeedback(const ContentSet &content, std::string_view locale, Mode mode) {
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        constexpr std::array<std::string_view, static_cast<std::size_t>(MapFailure::Count)> phases{
            "action", "route-drawing", "update", "hover", "request",
        };
        const bool compact = mode == Mode::Compact;
        const std::string_view target = compact ? "hacker-elite:compact-map-failure" : "hacker-elite:expanded-map-failure";
        const std::string description = compact ? "compact map failure" : "expanded map failure";
        const auto required = compact ? std::span(phases).first(static_cast<std::size_t>(MapFailure::Hover))
                                      : std::span<const std::string_view>(phases);
        std::size_t declared = 0;
        const auto view = content.activateView(target, {
            {"feedback", {String, String, String}, Nil, [&](Args args) -> ScriptValue {
                using ViewArguments::string;
                const auto phase = std::ranges::find(required, string(args[0]));
                if (phase == required.end())
                    throw std::runtime_error("Unknown " + description + " phase");
                auto &message = _messages[static_cast<std::size_t>(phase - required.begin())];
                if (message)
                    throw std::runtime_error("Repeated " + description + " feedback");
                message.emplace(content.viewText(target, locale, string(args[1])),
                                content.viewText(target, locale, string(args[2])));
                ++declared;
                return {};
            }},
        });
        const auto result = view->invoke("compose");
        if (!std::holds_alternative<std::monostate>(result) || declared != required.size())
            throw std::runtime_error("Incomplete " + description + " feedback");
    }

    const Message &at(MapFailure phase) const {
        return _messages.at(static_cast<std::size_t>(phase)).value();
    }

private:
    std::array<std::optional<Message>, static_cast<std::size_t>(MapFailure::Count)> _messages;
};

} // namespace HackerElite
