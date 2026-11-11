// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/file_bank.h"
#include "game/file_copier_task.h"
#include <memory>

namespace HackerElite {
class GameSession;
struct RemoteFileSelection {
    std::optional<FileId> file;
    std::int32_t memoryStart;
    std::optional<FileCopierPosition> position = {};
};
enum class FileTargetOutcome { NoTarget, FirewallDenied, Ignored, Copier, CopyUnavailable };
// The session outlives this prepared click. Presentation may preflight before
// commit; stale banks, grants or selected tasks cannot consume another target.
// Prepared UI services/renderers also outlive this command.
class SessionFileTarget {
  public:
    SessionFileTarget(SessionFileTarget &&) noexcept;
    SessionFileTarget &operator=(SessionFileTarget &&) noexcept;
    ~SessionFileTarget();
    SessionFileTarget(const SessionFileTarget &) = delete;
    SessionFileTarget &operator=(const SessionFileTarget &) = delete;
    FileTargetOutcome outcome() const;

  private:
    friend class GameSession;
    struct Data;
    explicit SessionFileTarget(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};
} // namespace HackerElite
