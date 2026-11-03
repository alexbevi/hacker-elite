// SPDX-License-Identifier: GPL-3.0-or-later

#include "profiles/profile_retirement.h"

#include <nlohmann/json.hpp>
#include <iostream>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 3) return 2;
        const HackerElite::ProfileRetirement storage{std::filesystem::path(argv[1]), std::filesystem::path(argv[2])};
        const auto name = nlohmann::json::parse(std::cin).get<std::string>();
        const auto result = storage.retire(name);
        const nlohmann::json output{{"succeeded", result.succeeded()}, {"stage", static_cast<unsigned>(result.stage)},
            {"error", result.error.value()}, {"category", result.error.category().name()},
            {"session_slot", result.sessionSlot ? nlohmann::json(*result.sessionSlot) : nlohmann::json(nullptr)},
            {"companion_copy_error", result.companionCopyError.value()}, {"companion_remove_error", result.companionRemoveError.value()}};
        std::cout << output.dump() << '\n';
        return result.succeeded() ? 0 : 1;
    } catch (const std::exception &failure) { std::cerr << "Retirement contract: " << failure.what() << '\n'; return 1; }
}
