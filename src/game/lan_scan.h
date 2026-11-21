// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <memory>

namespace HackerElite {
enum class LanScanPhase { Idle, Scanning, Finished, Unavailable };
struct LanScanState {
    LanScanPhase phase = LanScanPhase::Idle;
    std::int32_t required = 0, completed = 0;
};
class LanScanCommit {
public:
    virtual ~LanScanCommit() = default;
    virtual void publish() noexcept = 0;
};
class LanScanPresentation {
public:
    virtual ~LanScanPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<LanScanCommit> prepare(const LanScanState &after, unsigned cues) = 0;
};
} // namespace HackerElite
