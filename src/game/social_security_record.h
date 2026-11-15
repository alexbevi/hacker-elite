// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/person_record.h"

namespace HackerElite {
using SocialSecurityRecordCandidate = PersonRecordCandidate;
class SocialSecurityRecordRule final : public PersonRecordRule {
  public:
    explicit SocialSecurityRecordRule(const ContentSet &content, ScriptCancellation cancellation = {});
};
} // namespace HackerElite
