// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

namespace HackerElite::Engine {

class PresentationDeadlines {
public:
    explicit PresentationDeadlines(std::size_t capacity) : _capacity(capacity) {
        _deadlines.reserve(capacity);
    }

    PresentationDeadlines(const PresentationDeadlines &) = delete;
    PresentationDeadlines &operator=(const PresentationDeadlines &) = delete;
    PresentationDeadlines(PresentationDeadlines &&) noexcept = default;
    PresentationDeadlines &operator=(PresentationDeadlines &&) noexcept = default;

    bool canSchedule(std::int64_t delay) const noexcept {
        return delay > 0 && delay <= std::numeric_limits<std::int32_t>::max() && _deadlines.size() < _capacity;
    }

    void schedule(std::uint32_t now, std::int64_t delay) {
        if (!canSchedule(delay)) throw std::runtime_error("Invalid presentation timer delay or capacity");
        _deadlines.push_back(now + static_cast<std::uint32_t>(delay));
    }

    // Clocks wrap at 32 bits. A deadline is due only within the following half-range.
    std::optional<std::uint32_t> takeDue(std::uint32_t now) noexcept {
        const auto due = std::ranges::find_if(_deadlines, [now](std::uint32_t deadline) {
            const auto age = now - deadline;
            return age != 0 && age <= static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max());
        });
        if (due == _deadlines.end()) return {};
        const auto deadline = *due;
        _deadlines.erase(due);
        return deadline;
    }

    bool empty() const noexcept { return _deadlines.empty(); }
    void clear() noexcept { _deadlines.clear(); }

private:
    std::size_t _capacity;
    std::vector<std::uint32_t> _deadlines;
};

} // namespace HackerElite::Engine
