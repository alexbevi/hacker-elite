// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/criminal_record.h"
#include <array>
#include <stdexcept>
#include <utility>

namespace HackerElite {
CriminalRecordRule::CriminalRecordRule(const ContentSet &content, ScriptCancellation cancellation)
    : PersonRecordRule(content, {"org.hackerelite.base:records.criminal", "criminal-record-v1", true,
                                 GenerationInputs::NameAgeAndRating}, std::move(cancellation)) {}

CriminalRecordCandidate CriminalRecordRule::generate(std::string_view name, std::int32_t age,
                                                    std::int32_t uplinkRating, SessionRandomState randomSeed) {
    if (age < 0 || age > 150 || uplinkRating < 0) throw std::invalid_argument("Invalid criminal record subject");
    const std::array<ScriptValue, 3> arguments{std::string(name), std::int64_t(age), std::int64_t(uplinkRating)};
    return prepare("generate", arguments, name, randomSeed);
}
} // namespace HackerElite
