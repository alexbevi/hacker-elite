// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/file_copier.h"
#include "game/file_bank.h"
#include <optional>

namespace HackerElite {
struct FileCopierPosition {
    int x, y;
};
enum class FileCopierChangeKind { Target, Work };
struct FileCopierChange {
    FileCopierState before, after;
    FileCopierChangeKind kind;
    std::optional<FileCopierPosition> sourcePosition;
    bool pickup = false, retired = false;
    FileCopierAction action = FileCopierAction::None;
};
class FileCopierPresentationCommit {
  public:
    virtual ~FileCopierPresentationCommit() = default;
    virtual void publish() noexcept = 0;
};
class FileCopierPresentation {
  public:
    virtual ~FileCopierPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<FileCopierPresentationCommit> prepare(const FileCopierChange &change) = 0;
};
// The owning session must outlive this checked, single-use target command.
class FileCopierTargetCommit {
  public:
    virtual ~FileCopierTargetCommit() = default;
    virtual const FileBank *bankAfter() const noexcept = 0;
    virtual void commit() = 0;
};
} // namespace HackerElite
