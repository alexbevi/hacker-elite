// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/file_deleter.h"
#include "game/file_task_target.h"
#include "game/session_state.h"
#include <functional>

namespace HackerElite {
enum class FileDeleterPhase { Target, Deleting, Finished };
struct FileDeleterState {
    FileDeleterPhase phase = FileDeleterPhase::Target;
    std::int32_t required = 0, completed = 0;
    bool operator==(const FileDeleterState &) const = default;
};
struct FileDeleterChange {
    FileDeleterState before, after;
    std::optional<FileTargetPosition> target;
    bool pickup = false, retired = false;
};
class FileDeleterPresentationCommit {
  public:
    virtual ~FileDeleterPresentationCommit() = default;
    virtual void publish() noexcept = 0;
};
class FileDeleterPresentation {
  public:
    virtual ~FileDeleterPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<FileDeleterPresentationCommit> prepare(const FileDeleterChange &change) = 0;
    // Prepare affected bank views before calling publish once. Nothing after
    // that call may throw. The preview and callable last only for this call.
    virtual void publishWorld(const SessionState &preview, const std::function<void()> &publish) = 0;
};
} // namespace HackerElite
