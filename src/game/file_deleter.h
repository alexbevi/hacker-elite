// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"

namespace HackerElite {
enum class FileDeleterPhase { Target, Deleting, Finished };
struct FileDeleterState {
    FileDeleterPhase phase = FileDeleterPhase::Target;
    std::int32_t required = 0, completed = 0;
    bool operator==(const FileDeleterState &) const = default;
};
struct FileDeleterSource {
    bool bound, available, remote, connected;
};

struct FileDeletionStep {
    FileDeleterState state;
    bool pickup = false, erase = false, retire = false, clearSource = false;
};

struct FileDeletionProgress {
    std::int32_t completed;
    bool erase;
    bool operator==(const FileDeletionProgress &) const = default;
};

// Content outlives the rule. The task publishes candidates after rechecking the
// task, selected source and destination views.
class FileDeleterRule {
  public:
    explicit FileDeleterRule(const ContentSet &content, ScriptCancellation cancellation = {});
    FileDeleterRule(const FileDeleterRule &) = delete;
    FileDeleterRule &operator=(const FileDeleterRule &) = delete;
    bool acceptsTarget(FileDeleterPhase phase, std::int32_t size, bool remote);
    std::int32_t required(std::int32_t size);
    FileDeletionProgress advance(std::int32_t required, std::int32_t completed, std::int32_t units);
    FileDeletionStep tick(const FileDeleterState &state, const FileDeleterSource &source,
                          std::int32_t units, bool eligible);
    bool checkActive();

  private:
    const ContentSet *_content;
    std::string _provider, _stateProvider, _targetProvider;
    ScriptCancellation _cancellation;
    bool _checksPickup = false;
    bool _failed = false;
};
} // namespace HackerElite
