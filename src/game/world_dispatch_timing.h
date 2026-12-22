// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "debug/log.h"

#include <chrono>
#include <optional>
#include <string_view>

namespace HackerElite {
class WorldDispatchTiming {
    using Clock = std::chrono::steady_clock;

public:
    explicit WorldDispatchTiming(std::string_view stage) : _stage(stage) {
        if (Debug::enabled(Debug::Component::World, 2)) _started = Clock::now();
    }
    ~WorldDispatchTiming() {
        if (!_started) return;
        const auto elapsed = Clock::now() - *_started;
        if (elapsed < std::chrono::milliseconds(25)) return;
        HE_DEBUG(2, Debug::Component::World, "Slow world dispatch stage=%.*s elapsed-us=%lld",
            static_cast<int>(_stage.size()), _stage.data(),
            static_cast<long long>(std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count()));
    }

private:
    std::string_view _stage;
    std::optional<Clock::time_point> _started;
};
} // namespace HackerElite
