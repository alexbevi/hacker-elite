// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <SDL3/SDL_rect.h>
#include <cstdint>
#include <functional>
#include <optional>
#include <random>
#include <span>
#include <string>
#include <vector>

namespace HackerElite {
class WorldMapLayout {
public:
    struct LabelSize {
        int width, height;
    };
    struct Location {
        std::string address;
        SDL_Point base;
        std::vector<SDL_Rect> positions;
        std::optional<SDL_Rect> label;
        std::vector<SDL_Rect> clearance;
        bool temporary;
    };

    // A separate UI seed, never the session RNG. Measured label widths and base
    // coordinates belong to the unzoomed map. This owner stores no text or model pointers.
    WorldMapLayout(SDL_Rect bounds, std::uint32_t uiSeed);
    void addLocation(std::string address, SDL_Point base, LabelSize size,
                     std::span<const SDL_Point> offsets, std::span<const SDL_Rect> clearance,
                     bool temporary = false);
    void removeTemporary();
    // At most 20 proposals. No allocation or clock reads; the owner gates paused/hidden updates.
    void update();
    // Initial placement stops at completion or 1500ms of unsigned wrapping UI time.
    // A timeout keeps the current placement available for subsequent update calls.
    void finish(const std::function<std::uint32_t()> &clock);
    bool complete() const { return _complete; }
    // Weighted occupancy cost; zero means uninitialized after adding a permanent location.
    std::int64_t cost() const { return _cost; }
    // Borrowed until any mutation. A location with no fitting label still retains its base.
    std::span<const Location> locations() const { return _locations; }

private:
    void randomizePosition(Location &location);
    void changeOccupancy(std::int64_t x, std::int64_t y, int width, int height, bool add);
    void changeClearance(const Location &location, bool add);
    void changeLabel(const Location &location, bool add);
    void start();
    SDL_Rect _bounds;
    std::vector<Location> _locations;
    std::vector<std::uint32_t> _occupancy;
    std::mt19937 _random;
    std::int64_t _cost = 0;
    std::size_t _attempts = 0, _improvements = 0;
    unsigned _round = 0;
    float _temperature = 0, _energy = 0;
    bool _started = false, _complete = true;
};
} // namespace HackerElite
