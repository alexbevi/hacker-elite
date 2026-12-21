// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace HackerElite {
class FileToolPresentationCommit {
  public:
    virtual ~FileToolPresentationCommit() = default;
    virtual void publish() noexcept = 0;
};
} // namespace HackerElite
