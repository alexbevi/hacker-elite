// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/session_start_date.h"
#include "resources/detail.h"

#include <nlohmann/json.hpp>

#include <charconv>
#include <iostream>
#include <stdexcept>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        using namespace HackerElite;
        const auto argument = [&](int i) { return Detail::pathString(std::filesystem::path(argv[i])); };
        if (argc < 5 || argument(1) != "--start-date") {
            std::cerr << "Usage: hacker-elite-session-probe --start-date SEED ICU_DATA_FILE PACK_DIRECTORY...\n";
            return 2;
        }
        const auto text = argument(2);
        std::uint32_t seed{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), seed);
        if (error != std::errc{} || end != text.data() + text.size())
            throw std::runtime_error("Invalid unsigned 32-bit seed");
        const IcuData data{std::filesystem::path(argv[3])};
        std::vector<std::filesystem::path> directories;
        for (int i = 4; i < argc; ++i) directories.emplace_back(argv[i]);
        const auto content = ContentSet::load(directories, &data);
        const auto chosen = chooseSessionStartDate(content, SessionRandom(seed));
        const auto f = chosen.date.fields();
        const nlohmann::json output{{"provider", chosen.provider}, {"gameplay_sha256", content.sha256()},
            {"random_state", chosen.random.state()}, {"date", chosen.date.seconds()},
            {"fields", {{"year", f.year}, {"month", f.month}, {"day", f.day},
                        {"hour", f.hour}, {"minute", f.minute}, {"second", f.second}}}};
        std::cout << output.dump(2) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Session probe: " << error.what() << '\n';
        return 1;
    }
}
