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
struct CypherGrid::Scope { std::uint64_t revision = 0; };
struct CypherGrid::Locks::Data {
    std::weak_ptr<Scope> scope;
    std::uint64_t revision;
    Random random;
    std::array<Cell, cellCount> cells;
    unsigned locked;
};
CypherGrid::Locks::Locks(std::unique_ptr<Data> data) : _data(std::move(data)) {}
CypherGrid::Locks::Locks(Locks &&) noexcept = default;
CypherGrid::Locks &CypherGrid::Locks::operator=(Locks &&) noexcept = default;
CypherGrid::Locks::~Locks() = default;
bool CypherGrid::Locks::current() const noexcept {
    const auto scope = _data ? _data->scope.lock() : nullptr;
    return scope && scope->revision == _data->revision;
}
std::span<const CypherGrid::Cell, CypherGrid::cellCount> CypherGrid::Locks::cells() const {
    if (!_data) throw std::logic_error("Consumed cypher locks");
    return _data->cells;
}
unsigned CypherGrid::Locks::unlocked() const {
    if (!_data) throw std::logic_error("Consumed cypher locks");
    return cellCount - _data->locked;
}
CypherGrid::CypherGrid(std::uint32_t uiSeed)
    : CypherGrid([engine = std::mt19937(uiSeed)](unsigned bound) mutable { return static_cast<unsigned>(engine() % bound); }) {
    _ownedRandom = true;
}
CypherGrid::CypherGrid(Random source) : _random(std::move(source)), _scope(std::make_shared<Scope>()) {
    if (!_random) throw std::invalid_argument("Cypher grid requires UI randomness");
    for (auto &cell : _cells) cell.digit = static_cast<char>('0' + random(10));
}
void CypherGrid::changed() {
    if (_scope->revision == UINT64_MAX) throw std::runtime_error("Cypher grid revision exhausted");
    ++_scope->revision;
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
    changed();
    cell.locked = true;
    cell.digit = '9';
    ++_locked;
    return true;
}
CypherGrid::Locks CypherGrid::prepareLocks(unsigned locked) const {
    if (!_ownedRandom) throw std::logic_error("Prepared cypher locks require grid-owned randomness");
    if (locked < _locked || locked > cellCount || _scope->revision == UINT64_MAX)
        throw std::invalid_argument("Invalid cypher lock count or exhausted revision");
    auto data = std::make_unique<Locks::Data>(Locks::Data{_scope, _scope->revision, _random, _cells, _locked});
    while (data->locked < locked) {
        const auto column = data->random(columns), row = data->random(rows);
        auto &cell = data->cells[column * rows + row];
        if (!cell.locked) { cell = {'9',true}; ++data->locked; }
    }
    return Locks(std::move(data));
}
void CypherGrid::commit(Locks &change) {
    if (!change.current() || change._data->scope.lock() != _scope || _scope->revision == UINT64_MAX)
        throw std::logic_error("Cypher lock preparation is stale, foreign or consumed");
    _random.swap(change._data->random);
    _cells.swap(change._data->cells);
    _locked = change._data->locked;
    ++_scope->revision;
    change._data.reset();
}
bool CypherGrid::lockRandom() {
    if (!unlocked()) return false;
    if (_scope->revision == UINT64_MAX) throw std::runtime_error("Cypher grid revision exhausted");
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
    changed();
    cycle();
    _lastTime = storedTime(clock());
    return true;
}
} // namespace HackerElite
