// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/file_bank.h"
#include "game/file_task_target.h"
#include <memory>

namespace HackerElite {
class GameSession;
struct FileSelection {
    // Remote pages select interval starts; gateway rows select individual slots.
    // A gateway destination of -1 requests the native first valid placement.
    std::optional<FileId> file;
    std::int32_t memoryStart;
    std::optional<FileTargetPosition> position = {};
    std::optional<std::int32_t> serverRow = {};
};
enum class FileTargetOutcome { NoTarget, FirewallDenied, Ignored, VoiceAnalyser, Copier, Deleter, Decrypter };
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
    // Proposed destination, borrowed until commit/destruction; null means no write.
    const FileBank *bankAfter() const;

  private:
    friend class GameSession;
    struct Data;
    explicit SessionFileTarget(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};
} // namespace HackerElite
