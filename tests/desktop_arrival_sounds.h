// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/desktop.h"
#include <algorithm>
#include <stdexcept>

namespace HackerElite {
// Direct component harnesses consume startup audio as Frontend does.
inline void consumeDesktopArrivalSounds(Desktop &desktop) {
    const auto controls = desktop.buttons().drawing();
    const auto count = std::ranges::count_if(controls, [](const auto &item) {
        return item.button->id().starts_with("hud_message ") || item.button->id().starts_with("hud_mission ");
    });
    const auto commands = desktop.takeSoundCommands();
    if (commands.size() != std::size_t(count))
        throw std::runtime_error("Desktop startup arrival cue count differs");
    for (const auto &command : commands) {
        const auto *play = std::get_if<PlaySound>(&command);
        if (!play || play->resource != "sounds/newmail.wav" || play->gain != .25f)
            throw std::runtime_error("Desktop startup arrival cue changed");
    }
    if (!desktop.takeSoundCommands().empty())
        throw std::runtime_error("Desktop startup arrival cues replayed");
}
} // namespace HackerElite
