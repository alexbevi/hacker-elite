// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/button_manager.h"
#include "ui/panel_motion.h"
#include <array>

namespace HackerElite {
template<std::size_t Count>
class PanelGroupMotion {
    using Controls = std::array<std::shared_ptr<Button>, Count>;
    using Points = std::array<SDL_Point, Count>;

public:
    PanelGroupMotion(const Controls &controls, const Points &offsets, SDL_Point origin,
                     std::uint32_t now, std::uint32_t duration, PanelMotion::Sampling sampling) {
        for (std::size_t i = 0; i < Count; ++i) {
            const auto &bounds = controls[i]->bounds;
            _motions[i] = PanelMotion({bounds.x, bounds.y}, offsetPanelPoint(origin, offsets[i].x, offsets[i].y),
                                       now, duration, sampling);
        }
    }

    bool advance(const Controls &controls, std::uint32_t now) const {
        Points positions;
        for (std::size_t i = 0; i < Count; ++i) positions[i] = _motions[i].position(now);
        place(controls, positions);
        return _motions.front().finished(now);
    }

    void translate(std::size_t index, SDL_Point delta) { _motions[index].translate(delta); }

    static void place(const Controls &controls, const Points &offsets, SDL_Point origin) {
        Points positions;
        for (std::size_t i = 0; i < Count; ++i) positions[i] = offsetPanelPoint(origin, offsets[i].x, offsets[i].y);
        place(controls, positions);
    }

private:
    static void place(const Controls &controls, const Points &positions) {
        for (std::size_t i = 0; i < Count; ++i) {
            controls[i]->bounds.x = positions[i].x;
            controls[i]->bounds.y = positions[i].y;
        }
    }

    std::array<PanelMotion, Count> _motions;
};
} // namespace HackerElite
