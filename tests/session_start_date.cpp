// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/session_start_date.h"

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
        if (argc != 4) return 2;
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
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
