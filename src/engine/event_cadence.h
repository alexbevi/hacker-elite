// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"
#include <array>
#include <cstdint>
#include <string_view>

namespace HackerElite {

class ContentSet;

struct PackCadenceCalendar {
    std::array<ScriptValue, 5> (*deadlineInputs)(std::uint32_t, bool);
    ScriptHostFunction (*dateBinding)(const bool &);
};

enum class PackCadenceOperation { Deadline, InitializePhase };

struct PackCadenceRequest {
    std::uint32_t date;
    bool initial;
    PackCadenceOperation operation = PackCadenceOperation::Deadline;
};

std::uint32_t packEventCadence(const ContentSet &content, std::string_view target, PackCadenceRequest request,
                              const PackCadenceCalendar *calendar, ScriptCancellation cancellation);

}
