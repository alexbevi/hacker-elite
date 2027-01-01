// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <cstdint>
#include <memory>

namespace HackerElite {
class ContentSet;

class SessionAutosave {
public:
    explicit SessionAutosave(const ContentSet &content, std::shared_ptr<const std::atomic_bool> cancellation = {});
    SessionAutosave(const SessionAutosave &) = delete;
    SessionAutosave &operator=(const SessionAutosave &) = delete;
    // Begin after session publication. Preparation time never consumes the interval.
    void start(std::uint32_t now) noexcept;
    bool running() const { return _started && !_stopped; }
    // Observing cancellation stops the scheduler and reports it once.
    bool due(std::uint32_t now);
    // Both successful and failed writes consume the interval, including I/O time.
    void attempted(std::uint32_t now) noexcept { _lastAttempt = now; }

private:
    std::shared_ptr<const std::atomic_bool> _cancellation;
    const std::uint32_t _intervalSeconds;
    std::uint32_t _lastAttempt = 0;
    bool _started = false, _stopped = false;
};
} // namespace HackerElite
