// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/person_record.h"

namespace HackerElite {
using AcademicRecordCandidate = PersonRecordCandidate;
class AcademicRecordRule final : public PersonRecordRule {
  public:
    explicit AcademicRecordRule(const ContentSet &content, ScriptCancellation cancellation = {});
};
} // namespace HackerElite
