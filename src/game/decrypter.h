// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"

namespace HackerElite {
enum class DecryptionOutcome { Progress, Decrypted, Failed };
struct DecryptionProgress {
    std::int32_t completed;
    DecryptionOutcome outcome;
    bool operator==(const DecryptionProgress &) const = default;
};

// Content outlives the rule. These are work/outcome candidates only; a task
// retains phases, source identity and checked encryption-field publication.
class DecrypterRule {
  public:
    explicit DecrypterRule(const ContentSet &content, ScriptCancellation cancellation = {});
    DecrypterRule(const DecrypterRule &) = delete;
    DecrypterRule &operator=(const DecrypterRule &) = delete;
    std::int32_t required(std::int32_t size);
    DecryptionProgress advance(std::int32_t required, std::int32_t completed, std::int32_t units,
                               float version, std::int32_t encrypted);
    bool checkActive();
    const std::string &provider() const { return _provider; }

  private:
    const ContentSet *_content;
    std::string _provider;
    ScriptCancellation _cancellation;
    bool _failed = false;
};
} // namespace HackerElite
