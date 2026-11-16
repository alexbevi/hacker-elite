// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <span>

namespace HackerElite {
// Transient presentation state. Digits and random cell selection use a UI stream,
// never the session RNG. A replacement page constructs a fresh grid.
class CypherGrid {
public:
    static constexpr unsigned columns = 30, rows = 14, cellCount = columns * rows;
    struct Cell {
        char digit;
        bool locked = false;
        bool operator==(const Cell &) const = default;
    };
    using Random = std::function<unsigned(unsigned bound)>;
    using Clock = std::function<double()>;
    explicit CypherGrid(std::uint32_t uiSeed);
    // Owns the callable; bounded results are [0,bound). Captured services outlive it.
    explicit CypherGrid(Random random);
    CypherGrid(const CypherGrid &) = delete;
    CypherGrid &operator=(const CypherGrid &) = delete;
    std::span<const Cell, cellCount> cells() const { return _cells; }
    unsigned unlocked() const { return cellCount - _locked; }
    bool lock(unsigned column, unsigned row);
    // Retries occupied coordinates, drawing column then row. Full grids draw nothing.
    bool lockRandom();
    // Accurate UI milliseconds, sampled again after an admitted single cycle.
    // The page owner gates hidden/retired updates; no elapsed-time catch-up occurs.
    bool update(const Clock &clock);

private:
    unsigned random(unsigned bound);
    void cycle();
    Random _random;
    std::array<Cell, cellCount> _cells{};
    unsigned _locked = 0;
    std::int32_t _lastTime = 0;
};
} // namespace HackerElite
