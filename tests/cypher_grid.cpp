// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/cypher_grid.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using namespace HackerElite;
void require(bool value, const char *message) { if (!value) throw std::runtime_error(message); }
template<class F> void rejects(F action) {
    try { action(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Invalid cypher input was accepted");
}
void digitsAndOrder() {
    unsigned draws = 0;
    CypherGrid grid([&](unsigned bound) {
        require(bound == 10, "Digit generation changed the bounded draw");
        return draws++ % 10;
    });
    require(draws == 420 && grid.unlocked() == 420 && grid.cells()[14].digit == '4',
            "Initialization lost column-first digits or consumed extra draws");
    require(grid.update([] { return 100.; }), "New grid did not begin from zero time");
    // Initial digits repeat 0..9. Only indices 7,17,...,397 copy a right-hand 1.
    require(draws == 800 && grid.cells()[7].digit == '1' && grid.cells()[8].digit == '7' &&
            grid.cells()[14].digit == '3' && grid.cells()[406].digit == '6' &&
            grid.cells()[407].digit == '7' && grid.cells()[419].digit == '9',
            "Cycle lost conditional draw order or read beyond the last digit column");
}
void lockedAndNeighbors() {
    unsigned draws = 0;
    CypherGrid grid([&](unsigned bound) { ++draws; require(bound == 10, "Unexpected digit bound"); return 0u; });
    for (unsigned column = 0; column < 30; ++column)
        for (unsigned row = 0; row < 14; ++row)
            if (column || row) require(grid.lock(column,row), "Cannot lock a fresh cell");
    require(!grid.lock(1,0) && grid.unlocked() == 1 && grid.cells()[14].digit == '9',
            "Repeated locking changed the count or restarted the countdown");
    for (unsigned cycle = 1; cycle <= 8; ++cycle) {
        require(grid.update([=] { return cycle * 100.; }), "Countdown cycle was not admitted");
        require(grid.cells()[14].digit == static_cast<char>('9' - cycle), "Locked digit did not count down once");
    }
    require(draws == 428 && grid.cells()[0].digit == '0', "Locked cells consumed digit draws");
    require(!grid.lock(1,0) && grid.cells()[14].digit == '1' && grid.unlocked() == 1,
            "Repeated locking restarted an existing countdown");
    require(grid.update([] { return 900.; }) && draws == 428 && grid.cells()[0].digit == '1',
            "An unlocked cell did not copy a locked right-hand digit without RNG");
    require(grid.lock(0,0) && !grid.lockRandom() && draws == 428 && grid.unlocked() == 0,
            "Completion consumed randomness or changed a locked cell");
    for (unsigned cycle = 10; cycle <= 20; ++cycle)
        grid.update([=] { return cycle * 100.; });
    require(std::ranges::all_of(grid.cells(), [](const auto &cell) { return cell.locked && cell.digit == '0'; }) && draws == 428,
            "Completed cells did not stop at zero");
    CypherGrid edge([&](unsigned) { ++draws; return 0u; });
    for (unsigned column = 0; column < 30; ++column)
        for (unsigned row = 0; row < 14; ++row)
            if (column != 29 || row) edge.lock(column,row);
    const auto before = draws;
    edge.update([] { return 100.; });
    require(draws == before + 1 && edge.cells()[406].digit == '0',
            "Last-column cells treated a lock byte as an ASCII neighbor digit");
    const auto unlocked = edge.unlocked();
    rejects([&] { edge.lock(30,0); }); rejects([&] { edge.lock(0,14); });
    require(edge.unlocked() == unlocked && draws == before + 1, "Invalid coordinates changed state or RNG");
}
void randomLocking() {
    unsigned draws = 0;
    const std::vector<std::pair<unsigned,unsigned>> selections{{30,2},{14,3},{30,2},{14,3},{30,29},{14,13}};
    CypherGrid grid([&](unsigned bound) {
        if (draws++ < 420) { require(bound == 10, "Initialization changed its draw bound"); return 0u; }
        const auto index = draws - 421;
        require(index < selections.size() && bound == selections[index].first, "Random lock changed draw/retry order");
        return selections[index].second;
    });
    require(grid.lockRandom() && grid.cells()[31].locked && draws == 422 && grid.unlocked() == 419,
            "First random lock did not use column then row");
    require(grid.lockRandom() && grid.cells()[419].locked && draws == 426 && grid.unlocked() == 418,
            "Random lock failed to retry an occupied coordinate");
    for (unsigned column = 0; column < 30; ++column)
        for (unsigned row = 0; row < 14; ++row) grid.lock(column,row);
    require(!grid.lockRandom() && draws == 426, "A full grid drew random coordinates");
}
void timing() {
    unsigned draws = 0, reads = 0;
    CypherGrid grid([&](unsigned) { ++draws; return 0u; });
    require(!grid.update([&] { ++reads; return 75.; }) && reads == 1 && draws == 420,
            "Exactly 75 milliseconds admitted a cycle");
    reads = 0;
    require(grid.update([&] { return ++reads == 1 ? 75.001 : 80.999; }) && reads == 2 && draws == 840,
            "Fractional admission or fresh post-cycle clock sample was lost");
    require(!grid.update([] { return 155.; }) && draws == 840,
            "Clock storage did not truncate the fresh 80.999 sample");
    require(grid.update([] { return 155.001; }) && draws == 1260, "Strict fractional deadline was rounded upward");
    require(grid.update([] { return 10000.; }) && draws == 1680 && !grid.update([] { return 10000.; }),
            "Long elapsed time caused catch-up cycles or reused the old deadline");
    require(!grid.update([] { return std::numeric_limits<double>::quiet_NaN(); }) && draws == 1680,
            "An unordered clock comparison admitted animation");
    CypherGrid replacement([](unsigned) { return 0u; });
    require(replacement.unlocked() == 420 && replacement.update([] { return 10000.; }),
            "Replacement grid inherited completion or the previous animation timestamp");
    // Native ADD wraps before signed comparison; FISTP uses integer indefinite
    // after an out-of-range sample. Preserve these conversions without C++ UB.
    require(grid.update([] { return 2147483640.; }) && grid.update([] { return 0.; }),
            "Signed deadline addition did not wrap like the native instruction");
    reads = 0;
    require(grid.update([&] { return ++reads == 1 ? 100. : 2147483648.; }) &&
            grid.update([] { return 0.; }), "Out-of-range clock storage lost native integer indefinite");
}
void preparedLocks() {
    const auto same = [](const auto &a, const auto &b) { return std::ranges::equal(a.cells(),b.cells()); };
    CypherGrid grid(42), reference(42);
    const std::vector<CypherGrid::Cell> initial(grid.cells().begin(),grid.cells().end());
    auto pending = grid.prepareLocks(117);
    for (unsigned i=0;i<117;++i) reference.lockRandom();
    require(pending.current() && pending.unlocked()==303 && same(pending,reference) && grid.unlocked()==420 &&
            std::ranges::equal(grid.cells(),initial), "Lock preparation changed its source or random order");
    require(!grid.update([]{return 75.;}) && pending.current(), "A rejected animation tick invalidated locks");
    grid.commit(pending);
    require(!pending.current() && same(grid,reference), "Prepared locks did not publish once");
    rejects([&]{grid.commit(pending);}); rejects([&]{(void)pending.cells();});
    rejects([&]{(void)pending.unlocked();});
    require(grid.lockRandom() && reference.lockRandom() && same(grid,reference), "Lock commit lost its staged RNG stream");
    grid.update([]{return 100.;}); reference.update([]{return 100.;});
    require(same(grid,reference), "Lock commit changed the animation clock or following digit draws");
    auto unchanged = grid.prepareLocks(118);
    const auto locked = std::ranges::find_if(grid.cells(),[](const auto &cell){return cell.locked;})-grid.cells().begin();
    require(!grid.lock(locked/14,locked%14) && unchanged.current(), "Idempotent direct locking invalidated a preparation");
    grid.commit(unchanged);
    auto full = grid.prepareLocks(420);
    while(reference.unlocked()) reference.lockRandom();
    require(full.unlocked()==0 && same(full,reference), "Prepared completion changed retry order or digits");
    grid.commit(full);
    require(same(grid,reference), "Prepared completion was not published");
    rejects([&]{grid.prepareLocks(419);}); rejects([&]{grid.prepareLocks(421);});
    {
        CypherGrid source(17), control(17);
        { auto discarded=source.prepareLocks(419); require(discarded.current(),"Fresh locks are stale"); }
        source.lockRandom();control.lockRandom();
        require(same(source,control), "Discarding locks consumed source UI randomness");
        auto stale=source.prepareLocks(200);
        source.update([]{return 100.;});control.update([]{return 100.;});
        require(!stale.current(), "Animation did not retire an older lock snapshot");
        rejects([&]{source.commit(stale);});
        source.lockRandom();control.lockRandom();
        require(same(source,control), "Failed animation-stale locks changed cells or UI randomness");
        auto direct=source.prepareLocks(200);source.lockRandom();control.lockRandom();
        require(!direct.current(), "Direct locking did not retire an older snapshot");
        rejects([&]{source.commit(direct);});
        require(same(source,control), "Failed direct-stale locks changed cells");
    }
    {
        CypherGrid source(31), other(31);
        auto original=source.prepareLocks(1), moved=std::move(original);
        require(!original.current() && moved.current(), "Moving locks retained the old command");
        rejects([&]{other.commit(moved);});
        require(moved.current() && other.unlocked()==420, "Foreign publication consumed or changed locks");
        source.commit(moved);
        require(source.unlocked()==419 && other.unlocked()==420, "Lock publication crossed grid owners");
        auto owner=std::make_unique<CypherGrid>(31);auto retired=owner->prepareLocks(100);owner.reset();
        require(!retired.current(), "Prepared locks retained a retired source grid");
    }
    unsigned draws=0;
    CypherGrid external([&](unsigned){++draws;return 0u;});
    rejects([&]{external.prepareLocks(1);});
    require(draws==420 && external.unlocked()==420, "Rejected borrowed RNG preparation consumed a draw");
}
} // namespace
int main() {
    try {
        digitsAndOrder(); lockedAndNeighbors(); randomLocking(); timing(); preparedLocks();
        rejects([] { CypherGrid invalid(CypherGrid::Random{}); });
        rejects([] { CypherGrid invalid([](unsigned bound) { return bound; }); });
        std::cout << "Cypher draw order, conditional RNG, locks/retries, countdown and native clock boundaries passed\n";
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
