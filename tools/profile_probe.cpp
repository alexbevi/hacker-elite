// SPDX-License-Identifier: GPL-3.0-or-later

#include "profile_output.h"

#include <nlohmann/json.hpp>
#include <iostream>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 2) {
            std::cerr << "Usage: hacker-elite-profile-probe ACTIVE_DIRECTORY\n";
            return 2;
        }
        const HackerElite::ProfileDirectory directory{std::filesystem::path(argv[1])};
        const auto listing = directory.list();
        const auto output = HackerElite::Probe::profileOutput(listing);
        std::cout << output.dump(-1, ' ', false, nlohmann::json::error_handler_t::strict) << '\n';
        return listing.error ? 1 : 0;
    } catch (const std::exception &failure) {
        std::cerr << "Profile probe: " << failure.what() << '\n';
        return 1;
    }
}
