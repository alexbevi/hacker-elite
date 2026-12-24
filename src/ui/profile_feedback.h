// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/game_entry.h"

namespace HackerElite {

struct ProfileFeedback {
    CatalogSelection title, body;
};

inline ProfileFeedback profileFeedback(const ContentSet &content, std::string_view locale,
                                       std::string_view source, std::string_view reason) {
    const auto target = GameEntry::formTarget(content, "profile.feedback", "", "Profile feedback");
    const std::array<ScriptValue, 2> args{std::string(source), std::string(reason)};
    const auto title = content.invokeView(target, "open", std::span(args).first(1), {});
    const auto body = content.invokeView(target, "compose", args, {});
    return {content.viewText(target, locale, title), content.viewText(target, locale, body)};
}

} // namespace HackerElite
