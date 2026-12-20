// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "scripts/program.h"

namespace HackerElite {
class ContentSet;
struct SessionMission;
struct MailSubmission;

enum class ContributionClaim { Unrelated, Incomplete, Complete };
ContributionClaim evaluateMissionContribution(const ContentSet &content, const SessionMission &mission,
                                                const MailSubmission &submission, ScriptCancellation cancellation = {});
}
