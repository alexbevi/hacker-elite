// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "content/content_set.h"

namespace HackerElite {

struct AuthoredFileOffer {
    std::string target, file, contact;
    std::string employer, title, publicDetails, briefing;
    std::int32_t visibleRank, acceptRank, payment;
};

std::optional<AuthoredFileOffer> evaluateAuthoredOffer(const ContentSet &content, std::string_view behavior,
                                                      std::uint32_t date, ScriptCancellation cancellation = {});
std::string_view authoredClaimExport(const BehaviorDeclaration &declaration);
bool hasAuthoredDeadline(const BehaviorDeclaration &declaration);

} // namespace HackerElite
