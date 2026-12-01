// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include <optional>
#include <span>

namespace HackerElite {
enum class LanPursuitPhase { Dormant, Alert, Following, Caught };

struct LanPursuit {
    LanPursuitPhase phase = LanPursuitPhase::Dormant;
    std::optional<std::uint32_t> administrator;
    std::uint32_t armedAt = 0, delay = 0;
    bool hudHighlighted = false;
    bool operator==(const LanPursuit &) const = default;
};
struct LanPursuitStep {
    LanPursuit state;
    std::uint32_t random;
    bool beginTrace = false, caught = false;
};
struct LanInvestigationDate {
    std::uint32_t date, random;
};
LanPursuitStep advanceLanPursuit(const ContentSet &content, const LanPursuit &before, std::uint32_t now,
    std::optional<std::uint32_t> current, bool sensitive, std::span<const std::uint32_t> path, std::uint32_t random,
    ScriptCancellation cancellation = {});
LanInvestigationDate lanInvestigationDate(const ContentSet &content, std::uint32_t date, std::uint32_t random,
    ScriptCancellation cancellation = {});
} // namespace HackerElite
