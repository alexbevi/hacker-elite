// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/audio_output.h"
#include "audio/un05_decoder.h"
#include "resources/detail.h"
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
    try {
        if (argc < 3 || argc > 4 || (argc == 4 && std::filesystem::path(argv[3]) != "--silent")) {
            std::cerr << "Usage: hacker-elite-audio-probe EFFECT_WAV MUSIC_UNI [--silent]\n";
            return 2;
        }
        const auto wav = Detail::readFile(std::filesystem::path(argv[1]), maxWaveBytes);
        auto uni = Detail::readFile(std::filesystem::path(argv[2]), maxUn05Bytes);
        nlohmann::json result;
        {
            AudioOutput output;
            if (argc == 4) {
                output.setEffectGain(0);
                output.setMusicGain(0);
            }
            output.loadEffect("probe", wav);
            const auto voice = output.playEffect("probe");
            if (!voice)
                throw std::runtime_error("Probe effect was not started");
            output.playMusic(std::move(uni));
            output.start();
            const auto started = SDL_GetTicks();
            while ((!output.musicFinished() || output.effectActive(*voice)) && SDL_GetTicks() - started < 3000) {
                output.update();
                SDL_Delay(2);
            }
            result = {{"driver", SDL_GetCurrentAudioDriver()},
                      {"effect_finished", !output.effectActive(*voice)},
                      {"music_finished", output.musicFinished()}};
        }
        std::cout << result.dump() << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Audio probe: " << error.what() << '\n';
        return 1;
    }
}
