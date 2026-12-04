// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/session_start_date.h"
#include "game/session_state.h"

#include <array>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace HackerElite;

namespace {
void require(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
}
template<class F> void rejects(F call, std::string_view expected) {
    try { call(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find(expected) != std::string_view::npos, error.what());
        return;
    }
    throw std::runtime_error("Expected rejection");
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5) return 2;
        SessionRandom random(1);
        constexpr std::array<std::uint32_t, 5> states{2098177, 2685666561, 338920321, 1469698169, 3244508122};
        constexpr std::array values{-3, 1, -3, 1, 4};
        for (std::size_t i = 0; i < states.size(); ++i) {
            require(random.draw(-6, 5) == values[i] && random.state() == states[i], "Portable RNG vector changed");
        }
        const auto saved = random.state();
        rejects([&] { random.draw(1, 0); }, "reversed");
        require(random.state() == saved, "Invalid range consumed randomness");
        SessionRandom zero(0), one(1), full(1), fixed(1);
        require(zero.draw(0, 59) == one.draw(0, 59) && zero.state() == one.state(), "Zero seed normalization changed");
        require(fixed.draw(-7, -7) == -7 && fixed.state() == states[0], "Fixed range must consume a draw");
        const auto wide = full.draw(std::numeric_limits<std::int32_t>::min(), std::numeric_limits<std::int32_t>::max());
        require(wide == -167130365 && full.state() == states[0], "Full signed range mapping changed");

        const IcuData data{std::filesystem::path(argv[1])};
        const auto content = ContentSet::load({std::filesystem::path(argv[2])}, &data);
        const SessionRandom input(12345);
        const auto first = chooseSessionStartDate(content, input);
        const auto repeated = chooseSessionStartDate(content, input);
        require(input.state() == 12345, "Date choice changed input RNG");
        require(first.date.seconds() == repeated.date.seconds() && first.random.state() == repeated.random.state(),
                "Same selection/input did not replay deterministically");
        auto cancelled = std::make_shared<std::atomic_bool>(true);
        rejects([&] { chooseSessionStartDate(content, input, cancelled); }, "cancel");
        require(input.state() == 12345, "Cancellation changed input RNG");
        const auto failing = ContentSet::load({std::filesystem::path(argv[2]), std::filesystem::path(argv[3])}, &data);
        rejects([&] { chooseSessionStartDate(failing, input); }, "after draw");
        require(input.state() == 12345, "Failed provider changed input RNG");
        require(chooseSessionStartDate(content, input).random.state() == first.random.state(),
                "Failed candidate changed subsequent default choice");
        require(usesWorldWarmup(content) && !usesWorldWarmup(failing),
                "Date-only replacement must retain its opening contract");
        const auto opening = openingWorldFacts(content, {});
        require(opening.date.seconds() == GameDate::fromFields({2010, 2, 24, 0, 0, 0})->seconds() &&
                    opening.playerRank == 0,
                "Opening world did not start on 24 February with an unregistered Player");
        SessionState candidate;
        const auto openingDate = opening.date.seconds();
        const auto deadline = GameDate::fromFields({2010, 3, 24, 0, 0, 0})->seconds();
        struct WarmupSample {
            std::uint32_t seed;
            std::uint32_t start;
            unsigned updates;
            unsigned thefts;
            unsigned deletions;
            std::uint32_t end;
            std::uint32_t finalSeed;
        };
        const std::array samples{
            WarmupSample{32, openingDate, 30, 7, 4, openingDate + 2640061, 1774288231u},
            WarmupSample{22852, openingDate - 1, 31, 8, 7, deadline, 1537286005u},
        };
        const auto consume = [&] {
            SessionRandom rng(candidate.randomSeed);
            rng.draw(0, 0);
            candidate.randomSeed = rng.state();
        };
        for (const auto &sample : samples) {
            candidate.date = sample.start;
            candidate.randomSeed = sample.seed;
            unsigned updates = 0, thefts = 0, deletions = 0;
            std::vector<std::pair<std::uint32_t, bool>> lastStarters;
            runWorldWarmup(content, candidate, [&] {
                if (updates == 0)
                    require(candidate.date == sample.start + 1,
                            "First warm-up update did not advance one second");
                ++updates;
                lastStarters.clear();
                consume();
            }, [&](bool deletion) {
                lastStarters.emplace_back(candidate.date, deletion);
                consume();
                if (deletion) {
                    ++deletions;
                    consume();
                } else ++thefts;
            }, {});
            require(updates == sample.updates && thefts == sample.thefts && deletions == sample.deletions &&
                        candidate.date == sample.end && candidate.randomSeed == sample.finalSeed,
                    "World and starter draws did not interleave with the calendar or stop at the deadline");
            require(lastStarters == std::vector{std::pair{candidate.date, false}, std::pair{candidate.date, true}},
                    "The final iteration skipped or reordered starter gates");
        }

        const auto replacement = ContentSet::load({std::filesystem::path(argv[2]), std::filesystem::path(argv[4])}, &data);
        require(usesWorldWarmup(replacement), "Warm-up replacement did not activate");
        const auto replacementOpening = openingWorldFacts(replacement, {});
        candidate.date = replacementOpening.date.seconds();
        const auto replacedStart = GameDate::fromFields({2010, 2, 27, 0, 0, 0})->seconds();
        require(candidate.date == replacedStart && replacementOpening.playerRank == 3,
                "Replacement opening facts did not take effect");
        bool sawUpdate = false, sawDeletion = false;
        runWorldWarmup(replacement, candidate, [&] {
            sawUpdate = candidate.date == replacedStart + 3600;
        }, [&](bool deletion) {
            sawDeletion = deletion && candidate.date == replacedStart + 3660;
        }, {});
        require(sawUpdate && sawDeletion && candidate.date == replacedStart + 3660,
                "Replacement did not control world and starter dates");
        candidate.date = replacedStart;
        rejects([&] {
            runWorldWarmup(replacement, candidate, [] { throw std::runtime_error("late event failure"); },
                          [](bool) { throw std::runtime_error("Called starter after world failure"); }, {});
        }, "late event failure");
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
