// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"

namespace HackerElite {
class SessionAutosave {
public:
    explicit SessionAutosave(const ContentSet &content, ScriptCancellation cancellation = {});
    SessionAutosave(const SessionAutosave &) = delete;
    SessionAutosave &operator=(const SessionAutosave &) = delete;
    // Begin after session publication. Preparation time never consumes the interval.
    void start(std::uint32_t now) noexcept;
    bool running() const { return _started && !_failed; }
    // Failure stops this selected provider. There is no default fallback.
    bool due(std::uint32_t now);
    // Both successful and failed writes consume the interval, including I/O time.
    void attempted(std::uint32_t now) noexcept { _lastAttempt = now; }

private:
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    std::uint32_t _lastAttempt = 0;
    bool _started = false, _failed = false;
};
} // namespace HackerElite
