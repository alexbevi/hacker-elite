// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "content/content_set.h"
#include <array>
#include <optional>

namespace HackerElite {

class ViewPollPolicy {
public:
    ViewPollPolicy(const ContentSet &content, std::string_view target, int speed, std::optional<std::uint32_t> delay)
        : _program(content.activateView(target)) {
        const std::array<std::string, 1> exports{"ready"};
        _program->requireExports(exports);
        if (delay) {
            ready(speed, 0, *delay);
            // The probe's Lua state must not become the live policy.
            _program = content.activateView(target);
        }
    }

    bool ready(int speed, std::uint32_t elapsed, std::uint32_t delay) {
        const std::array<ScriptValue, 3> facts{std::int64_t(speed), std::int64_t(elapsed), std::int64_t(delay)};
        const auto result = _program->invoke("ready", facts);
        const auto *admitted = std::get_if<bool>(&result);
        if (!admitted) throw std::runtime_error("View poll policy must return a boolean");
        return *admitted;
    }

private:
    std::unique_ptr<ScriptProgram> _program;
};

} // namespace HackerElite
