// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/person_record.h"

namespace HackerElite {
using CriminalRecordCandidate = PersonRecordCandidate;
class CriminalRecordRule final : public PersonRecordRule {
  public:
    explicit CriminalRecordRule(const ContentSet &content, ScriptCancellation cancellation = {});
    CriminalRecordCandidate generate(std::string_view name, std::int32_t age, std::int32_t uplinkRating,
                                     SessionRandomState randomSeed);
};
} // namespace HackerElite
