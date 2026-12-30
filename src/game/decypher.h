// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_random.h"

namespace HackerElite {
struct SecuritySystemState;
struct DecypherTarget {
    std::int32_t required;
    bool trace;
    SessionRandom random;
};
enum class DecypherOutcome { Progress, Complete };
struct DecypherWork {
    std::int32_t required, completed, units;
    float version;
    unsigned locked;
};
struct DecypherProgress {
    std::int32_t completed;
    DecypherOutcome outcome;
    unsigned locked;
    bool operator==(const DecypherProgress &) const = default;
};
// Content outlives the rule. Results are owned candidates, without a page,
// live RNG, cell coordinates, task phase or authentication authority.
class DecypherRule {
  public:
    explicit DecypherRule(const ContentSet &content, ScriptCancellation cancellation = {});
    DecypherRule(const DecypherRule &) = delete;
    DecypherRule &operator=(const DecypherRule &) = delete;
    DecypherTarget target(std::int32_t difficulty, std::span<const SecuritySystemState> systems, SessionRandom random);
    DecypherProgress advance(const DecypherWork &work);
    bool checkActive();

  private:
    const ContentSet *_content;
    std::string _provider;
    ScriptCancellation _cancellation;
    bool _readsSystems = false;
    bool _failed = false;
};
} // namespace HackerElite
