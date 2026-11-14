// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"

namespace HackerElite {
struct FileDeletionProgress {
    std::int32_t completed;
    bool erase;
    bool operator==(const FileDeletionProgress &) const = default;
};

// Content outlives the rule. Results are candidates; the task owner retains
// phases, source identity and checked bank removal, separately from work policy.
class FileDeleterRule {
  public:
    explicit FileDeleterRule(const ContentSet &content, ScriptCancellation cancellation = {});
    FileDeleterRule(const FileDeleterRule &) = delete;
    FileDeleterRule &operator=(const FileDeleterRule &) = delete;
    std::int32_t required(std::int32_t size);
    FileDeletionProgress advance(std::int32_t required, std::int32_t completed, std::int32_t units);
    bool checkActive();

  private:
    const ContentSet *_content;
    std::string _provider;
    ScriptCancellation _cancellation;
    bool _failed = false;
};
} // namespace HackerElite
