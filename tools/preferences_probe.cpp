// SPDX-License-Identifier: GPL-3.0-or-later
#include "config/preferences.h"
#include <iostream>
#include <nlohmann/json.hpp>
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    using namespace HackerElite;
    namespace fs = std::filesystem;
    using Json = nlohmann::json;
    try {
        const bool write = argc == 4 && fs::path(argv[1]) == "--first-time";
        if ((!write && argc != 2) || (write && fs::path(argv[3]) != "true" && fs::path(argv[3]) != "false")) {
            std::cerr << "Usage: hacker-elite-preferences-probe DIRECTORY\n"
                         "       hacker-elite-preferences-probe --first-time DIRECTORY true|false\n";
            return 2;
        }
        const Preferences preferences{fs::path(argv[write ? 2 : 1])};
        Json output;
        if (write) {
            const auto result = preferences.setFirstTime(fs::path(argv[3]) == "true");
            output["changed"] = result.changed;
            output["cleanup"] = bool(result.cleanup);
        }
        const auto value = preferences.firstTime();
        output["first_time"] = value ? Json(*value) : Json(nullptr);
        std::cout << output.dump() << '\n';
        return 0;
    } catch (const PreferenceError &error) {
        std::cout << Json{{"error", preferenceCode(error.code())}}.dump() << '\n';
        return 1;
    } catch (const std::exception &) {
        std::cerr << "Preferences probe failed\n";
        return 1;
    }
}
