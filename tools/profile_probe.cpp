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
        const bool read = argc > 1 && std::filesystem::path(argv[1]) == std::filesystem::path("--read");
        if ((read && argc != 4) || (!read && argc != 2)) {
            std::cerr << "Usage: hacker-elite-profile-probe ACTIVE_DIRECTORY\n"
                         "       hacker-elite-profile-probe --read ACTIVE_DIRECTORY NAME\n";
            return 2;
        }
        if (read) {
            const HackerElite::OnboardingProfiles profiles{std::filesystem::path(argv[2])};
            const auto encoded = std::filesystem::path(argv[3]).u8string();
            HackerElite::OnboardingProfile profile;
            const auto result = profiles.load(std::string(encoded.begin(), encoded.end()), profile);
            std::cout << HackerElite::Probe::onboardingOutput(result, profile).dump() << '\n';
            return result.succeeded() ? 0 : 1;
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
