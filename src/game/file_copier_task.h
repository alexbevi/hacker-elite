// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/file_copier.h"
#include "game/file_task_target.h"
#include "game/file_tool_presentation_commit.h"
#include <optional>

namespace HackerElite {
enum class FileCopierChangeKind { Target, Work };
struct FileCopierChange {
    FileCopierState before, after;
    FileCopierChangeKind kind;
    std::optional<FileTargetPosition> sourcePosition;
    bool pickup = false, retired = false;
    FileCopierAction action = FileCopierAction::None;
};
class FileCopierPresentation {
  public:
    virtual ~FileCopierPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<FileToolPresentationCommit> prepare(const FileCopierChange &change) = 0;
};
} // namespace HackerElite
