// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/record_bank.h"

namespace HackerElite {
struct AcademicRecordCandidate {
    RecordFields fields;
    std::uint32_t randomSeed;
    bool operator==(const AcademicRecordCandidate &) const = default;
};

// Content outlives the rule. Population preparation owns bank insertion and
// publishes these fields and RNG with the rest of its world candidate.
class AcademicRecordRule {
  public:
    explicit AcademicRecordRule(const ContentSet &content, ScriptCancellation cancellation = {});
    AcademicRecordRule(const AcademicRecordRule &) = delete;
    AcademicRecordRule &operator=(const AcademicRecordRule &) = delete;
    AcademicRecordCandidate generate(std::string_view name, std::int32_t age, std::uint32_t randomSeed);
    AcademicRecordCandidate registered(std::string_view name, std::uint32_t randomSeed);
    bool checkActive();

  private:
    AcademicRecordCandidate prepare(std::string_view operation, std::span<const ScriptValue> arguments,
                                    std::string_view name, std::uint32_t randomSeed);
    const ContentSet *_content;
    std::string _provider;
    ScriptCancellation _cancellation;
    bool _failed = false;
};
} // namespace HackerElite
