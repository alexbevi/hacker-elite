// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/button_manager.h"
#include "ui/panel_motion.h"
#include <array>
#include <span>

namespace HackerElite {
template<std::size_t Count>
class PanelGroupMotion {
    using Controls = std::span<const std::shared_ptr<Button>>;
    using Points = std::span<const SDL_Point>;

public:
    PanelGroupMotion(Controls controls, Points offsets, SDL_Point origin,
                     std::uint32_t now, std::uint32_t duration, PanelMotion::Sampling sampling) {
        requireExtents(controls, offsets);
        for (std::size_t i = 0; i < controls.size(); ++i) {
            const auto &bounds = controls[i]->bounds;
            _motions[i] = PanelMotion({bounds.x, bounds.y}, offsetPanelPoint(origin, offsets[i].x, offsets[i].y),
                                       now, duration, sampling);
        }
    }

    bool advance(Controls controls, std::uint32_t now) const {
        if (controls.empty() || controls.size() > Count)
            throw std::invalid_argument("Invalid moving panel size");
        std::array<SDL_Point, Count> positions;
        for (std::size_t i = 0; i < controls.size(); ++i) positions[i] = _motions[i].position(now);
        place(controls, positions);
        return _motions.front().finished(now);
    }

    void translate(std::size_t index, SDL_Point delta) { _motions[index].translate(delta); }

    void rebase(std::size_t index, const PanelGroupMotion &previous, std::size_t previousIndex, SDL_Point delta) {
        _motions[index] = previous._motions[previousIndex];
        translate(index, delta);
    }

    static void place(Controls controls, Points offsets, SDL_Point origin) {
        requireExtents(controls, offsets);
        std::array<SDL_Point, Count> positions;
        for (std::size_t i = 0; i < controls.size(); ++i)
            positions[i] = offsetPanelPoint(origin, offsets[i].x, offsets[i].y);
        place(controls, positions);
    }

private:
    static void requireExtents(Controls controls, Points offsets) {
        if (controls.empty() || controls.size() > Count || controls.size() != offsets.size())
            throw std::invalid_argument("Invalid panel movement extents");
    }

    static void place(Controls controls, Points positions) {
        for (std::size_t i = 0; i < controls.size(); ++i) {
            controls[i]->bounds.x = positions[i].x;
            controls[i]->bounds.y = positions[i].y;
        }
    }

    std::array<PanelMotion, Count> _motions;
};
} // namespace HackerElite
