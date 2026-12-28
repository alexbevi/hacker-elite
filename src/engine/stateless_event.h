// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {

class ContentSet;

std::string statelessEventTarget(std::string_view owner, std::string_view name);
void validateStatelessEventHandler(const ContentSet &content, std::string_view target);
void validateStatelessEventPayload(const ContentSet &content, std::string_view target, std::string_view payload,
                                   ScriptCancellation cancellation);

struct StatelessEventInvocation {
    std::string_view target;
    std::string_view payload;
    std::uint32_t deadline;
    std::uint32_t now;
};

std::optional<std::uint32_t> invokeStatelessEvent(const ContentSet &content, StatelessEventInvocation event,
                                                 ScriptCancellation cancellation,
                                                 std::vector<ScriptHostFunction> actions);

}
