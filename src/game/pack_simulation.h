// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/world_schedule.h"

#include <optional>

namespace HackerElite {
void seedPackOpeningEvents(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                           ScriptCancellation cancellation);
void runPackAction(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                   std::string_view owner, std::string_view name);
void preparePackSimulations(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                            ScriptCancellation cancellation);
std::optional<std::uint32_t> dispatchPackEvent(
    const ContentSet &content, WorldSchedule &schedule, const WorldEvent &event, std::uint32_t now,
    ScriptCancellation cancellation, std::vector<ScriptHostFunction> actions = {});
}
