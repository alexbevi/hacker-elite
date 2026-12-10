// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_random.h"
#include "content/content_set.h"
#include "game/record_bank.h"

namespace HackerElite {
struct PersonRecordCandidate {
    RecordFields fields;
    SessionRandomState randomSeed;
    bool operator==(const PersonRecordCandidate &) const = default;
};

// Content outlives the rule. World preparation owns bank insertion and publishes
// these fields and RNG together with its complete candidate.
class PersonRecordRule {
  public:
    PersonRecordRule(const PersonRecordRule &) = delete;
    PersonRecordRule &operator=(const PersonRecordRule &) = delete;
    PersonRecordCandidate generate(std::string_view name, std::int32_t age, SessionRandomState randomSeed);
    PersonRecordCandidate registered(std::string_view name, SessionRandomState randomSeed);
    bool checkActive();

  protected:
    enum class GenerationInputs { NameAndAge, NameAgeAndRating };
    struct Contract {
        std::string_view target, feature;
        bool extendedMath;
        GenerationInputs inputs = GenerationInputs::NameAndAge;
    };
    PersonRecordRule(const ContentSet &content, Contract contract, ScriptCancellation cancellation);
    PersonRecordCandidate prepare(std::string_view operation, std::span<const ScriptValue> arguments,
                                  std::string_view name, SessionRandomState randomSeed);

  private:
    const ContentSet *_content;
    std::string _target, _provider;
    ScriptCancellation _cancellation;
    bool _extendedMath, _failed = false;
};
} // namespace HackerElite
