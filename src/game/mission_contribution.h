// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "scripts/program.h"
#include <optional>

namespace HackerElite {
class ContentSet;
struct SessionMission;
struct MailSubmission;

enum class ContributionClaim { Unrelated, Incomplete, Complete };
struct ContributionEvaluation {
    ContributionClaim claim = ContributionClaim::Unrelated;
    std::optional<std::int64_t> ruleState{};
};
ContributionEvaluation evaluateMissionContribution(const ContentSet &content, const SessionMission &mission,
                                                const MailSubmission &submission, ScriptCancellation cancellation = {});
}
