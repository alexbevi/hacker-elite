// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/cypher_grid.h"
#include <bit>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
std::int32_t storedTime(double time) {
    const auto truncated = std::trunc(time);
    // Native FISTP with truncation stores integer indefinite outside signed-32.
    if (!std::isfinite(truncated) || truncated < std::numeric_limits<std::int32_t>::min() ||
        truncated > std::numeric_limits<std::int32_t>::max())
        return std::numeric_limits<std::int32_t>::min();
    return static_cast<std::int32_t>(truncated);
}
} // namespace
CypherGrid::CypherGrid(std::uint32_t uiSeed)
    : CypherGrid([engine = std::mt19937(uiSeed)](unsigned bound) mutable { return static_cast<unsigned>(engine() % bound); }) {}
CypherGrid::CypherGrid(Random source) : _random(std::move(source)) {
    if (!_random) throw std::invalid_argument("Cypher grid requires UI randomness");
    for (auto &cell : _cells) cell.digit = static_cast<char>('0' + random(10));
}
unsigned CypherGrid::random(unsigned bound) {
    const auto value = _random(bound);
    if (value >= bound) throw std::runtime_error("Cypher UI random result is out of range");
    return value;
}
bool CypherGrid::lock(unsigned column, unsigned row) {
    if (column >= columns || row >= rows) throw std::out_of_range("Cypher cell is outside the grid");
    auto &cell = _cells[column * rows + row];
    if (cell.locked) return false;
    cell.locked = true;
    cell.digit = '9';
    ++_locked;
    return true;
}
bool CypherGrid::lockRandom() {
    if (!unlocked()) return false;
    for (;;) {
        const auto column = random(columns);
        const auto row = random(rows);
        if (lock(column, row)) return true;
    }
}
void CypherGrid::cycle() {
    for (unsigned i = 0; i < cellCount; ++i) {
        auto &cell = _cells[i];
        if (cell.locked) {
            if (cell.digit > '0') --cell.digit;
        } else if (i + rows < cellCount && _cells[i + rows].digit == '1' && cell.digit != '1') {
            cell.digit = '1';
        } else cell.digit = static_cast<char>('0' + random(10));
    }
}
bool CypherGrid::update(const Clock &clock) {
    if (!clock) throw std::invalid_argument("Cypher grid requires a presentation clock");
    const auto deadline = std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(_lastTime) + 75u);
    if (!(clock() > deadline)) return false;
    cycle();
    _lastTime = storedTime(clock());
    return true;
}
} // namespace HackerElite
