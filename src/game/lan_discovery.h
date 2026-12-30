// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace HackerElite {
enum class LanDiscoveryKind { Scan, Probe, Spoof, Force };
enum class LanDiscoveryPhase { Idle, Targeted, Scanning, ScanningLinks, Finished, Unavailable, Failed };
enum class LanDiscoveryCue { None, Discovery };
std::string lanDiscoveryKindId(LanDiscoveryKind kind);
std::string lanDiscoveryPhaseId(LanDiscoveryPhase phase);
struct LanDiscoveryState {
    LanDiscoveryPhase phase = LanDiscoveryPhase::Idle;
    std::int32_t required = 0, completed = 0;
};
struct LanProbePlacement { int x, y; };
class LanDiscoveryCommit {
public:
    virtual ~LanDiscoveryCommit() = default;
    virtual void publish() noexcept = 0;
};
class LanDiscoveryPresentation {
public:
    virtual ~LanDiscoveryPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<LanDiscoveryCommit> prepare(const LanDiscoveryState &after, LanDiscoveryCue cue,
                                                        std::optional<LanProbePlacement> placement,
                                                        std::optional<LanDiscoveryState> finalSystemWork = {}) = 0;
};
} // namespace HackerElite
