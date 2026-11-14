// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/file_bank.h"
#include <memory>

namespace HackerElite {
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
} // namespace HackerElite
