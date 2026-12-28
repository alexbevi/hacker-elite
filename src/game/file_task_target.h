// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/file_bank.h"
#include <memory>
#include <optional>
#include <string_view>

namespace HackerElite {
class GameSession;
struct TaskHandle;

enum class FileTargetOutcome { NoTarget, FirewallDenied, Ignored, VoiceAnalyser, Copier, Deleter, Decrypter };
struct FileTargetPosition {
    int x, y;
    int rowHeight = 0;
};
// The owning session outlives this checked, single-use target command.
class FileTaskTargetCommit {
  public:
    virtual ~FileTaskTargetCommit() = default;
    virtual const FileBank *bankAfter() const noexcept = 0;
    virtual void commit() = 0;
};

struct FileTargetBinding {
    using Prepare = std::unique_ptr<FileTaskTargetCommit> (GameSession::*)(
        TaskHandle, std::optional<std::string_view>, std::int32_t, std::optional<FileTargetPosition>);
    std::string_view kind = "unsupported";
    FileTargetOutcome outcome = FileTargetOutcome::NoTarget;
    Prepare prepare = nullptr;
};
} // namespace HackerElite
