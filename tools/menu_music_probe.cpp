// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/menu_music.h"
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_timer.h>
#include <iostream>
#include <nlohmann/json.hpp>

#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    using namespace HackerElite;
    namespace fs = std::filesystem;
    try {
        if (argc != 3 || (fs::path(argv[1]) != "windows-linux" && fs::path(argv[1]) != "macos")) {
            std::cerr << "Usage: hacker-elite-menu-music-probe windows-linux|macos RESOURCE_DIR\n";
            return 2;
        }
        Resources resources;
        resources.load(fs::path(argv[2]),
                       fs::path(argv[1]) == "macos" ? ResourceVariant::MacOS : ResourceVariant::WindowsLinux);
        nlohmann::json result;
        {
            AudioOutput output;
            // This validation probe is silent; the stream gain remains observable.
            if (!SDL_SetAudioDeviceGain(output.deviceId(), 0))
                throw std::runtime_error("Probe device mute failed");
            MenuMusic music(resources, output);
            music.request();
            output.start();
            const auto start = SDL_GetTicks();
            do {
                output.update();
                music.update();
                SDL_Delay(2);
            } while (SDL_GetTicks() - start < 2400);
            result = {{"music_finished", output.musicFinished()}, {"selection", nullptr}};
            if (const auto &selected = music.selection())
                result["selection"] = {{"resource", selected->resource},
                                       {"gain", selected->gain},
                                       {"repeat", selected->repeat == MusicRepeat::forever}};
        }
        std::cout << result.dump() << '\n';
        return 0;
    } catch (const std::exception &) {
        std::cerr << "Menu music probe failed\n";
        return 1;
    }
}
