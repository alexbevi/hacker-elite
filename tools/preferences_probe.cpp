// SPDX-License-Identifier: GPL-3.0-or-later
#include "config/preferences.h"
#include <charconv>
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
        const bool audio = (argc == 3 || argc == 7) && fs::path(argv[1]) == "--audio";
        if ((!write && !audio && argc != 2) || (write && fs::path(argv[3]) != "true" && fs::path(argv[3]) != "false")) {
            std::cerr << "Usage: hacker-elite-preferences-probe DIRECTORY\n"
                         "       hacker-elite-preferences-probe --first-time DIRECTORY true|false\n"
                         "       hacker-elite-preferences-probe --audio DIRECTORY [MUSIC_VOLUME EFFECTS_VOLUME MUTED "
                         "MUSIC_ENABLED]\n"
                         "Volumes: 0..256. Booleans: true|false.\n";
            return 2;
        }
        const Preferences preferences{fs::path(argv[write || audio ? 2 : 1])};
        Json output;
        if (write || (audio && argc == 7)) {
            AudioPreferences settings;
            if (audio) {
                const auto number = [](const fs::path &value) {
                    const auto encoded = value.u8string();
                    const std::string text(encoded.begin(), encoded.end());
                    int result = 0;
                    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), result);
                    if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size() || result < 0 ||
                        result > maxAudioVolume)
                        throw std::invalid_argument("Volumes must be integers 0..256");
                    return result;
                };
                const auto boolean = [](const fs::path &value) {
                    if (value != "true" && value != "false")
                        throw std::invalid_argument("Booleans must be true|false");
                    return value == "true";
                };
                settings = {number(fs::path(argv[3])), number(fs::path(argv[4])), boolean(fs::path(argv[5])),
                            boolean(fs::path(argv[6]))};
            }
            const auto result =
                audio ? preferences.setAudio(settings) : preferences.setFirstTime(fs::path(argv[3]) == "true");
            output["changed"] = result.changed;
            output["cleanup"] = bool(result.cleanup);
        }
        const auto values = preferences.values();
        output["first_time"] = values.firstTime ? Json(*values.firstTime) : Json(nullptr);
        if (audio)
            output["audio"] = {{"music_volume", values.audio.musicVolume},
                               {"effects_volume", values.audio.effectsVolume},
                               {"muted", values.audio.muted},
                               {"music_enabled", values.audio.musicEnabled}};
        std::cout << output.dump() << '\n';
        return 0;
    } catch (const PreferenceError &error) {
        std::cout << Json{{"error", preferenceCode(error.code())}}.dump() << '\n';
        return 1;
    } catch (const std::invalid_argument &) {
        std::cerr << "Audio settings require volumes 0..256 and true|false booleans\n";
        return 2;
    } catch (const std::exception &) {
        std::cerr << "Preferences probe failed\n";
        return 1;
    }
}
