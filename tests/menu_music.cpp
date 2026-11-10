// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/menu_music.h"
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_timer.h>
#include <array>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace HackerElite;
namespace {
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected music failure");
}
void SDLCALL observe(void *userdata, const SDL_AudioSpec *, float *samples, int size) {
    for (int i = 0; i < size / static_cast<int>(sizeof(float)); ++i)
        if (samples[i] != 0) {
            static_cast<std::atomic_bool *>(userdata)->store(true);
            return;
        }
}
void run(const std::filesystem::path &root) {
    Resources resources;
    resources.load(root / "game", ResourceVariant::WindowsLinux);
    std::atomic_bool heard = false;
    AudioOutput output;
    require(SDL_SetAudioPostmixCallback(output.deviceId(), observe, &heard), "Observer setup failed");
    output.loadEffect("tone", resources.read("sounds/tone.wav"));
    const auto voice = output.playEffect("tone", 0);
    require(bool(voice), "Effect fixture did not start");
    output.start();
    {
        MenuMusic music(resources, output);
        music.update();
        require(!music.selection() && output.musicFinished(), "Unrequested music started");
        music.setEnabled(false);
        music.request();
        music.update();
        require(!music.selection() && output.musicFinished(), "Disabled music decoded or started");
        music.setEnabled(true);
        const std::array tracks{"bluevalley", "serenity", "mystique", "a94final", "symphonic", "myst2", "bluevalley"};
        for (const auto *name : tracks) {
            output.stopMusic();
            music.update();
            require(music.selection() && music.selection()->resource == "music/" + std::string(name) + ".uni" &&
                        music.selection()->gain == 85.0f / 128 && music.selection()->repeat == MusicRepeat::forever,
                    "Native order/gain/repeat or retained disabled intent changed");
            music.request();
            music.setEnabled(true);
            music.update();
            require(music.selection()->resource == "music/" + std::string(name) + ".uni" && !output.musicFinished(),
                    "Repeated request/enable advanced music");
        }
        const auto first = root / "game/music/bluevalley.uni", backup = root / "game/music/bluevalley.backup";
        std::filesystem::rename(first, backup);
        const auto began = SDL_GetTicks();
        do {
            output.update();
            music.request();
            music.update();
            SDL_Delay(2);
        } while (SDL_GetTicks() - began < 2400);
        heard.store(false);
        const auto repeated = SDL_GetTicks();
        do {
            output.update();
            music.update();
            SDL_Delay(2);
        } while (SDL_GetTicks() - repeated < 400);
        std::filesystem::rename(backup, first);
        require(heard && !output.musicFinished() && music.selection()->resource == "music/bluevalley.uni",
                "Owned module did not repeat without reload/reselection");
        output.stopMusic();
        music.update();
        require(music.selection()->resource == "music/serenity.uni", "External finish did not advance");
        music.setEnabled(false);
        music.setEnabled(false);
        require(output.musicFinished() && !music.selection(), "Disable did not stop music");
        music.setEnabled(true);
        music.update();
        require(music.selection()->resource == "music/bluevalley.uni", "Re-enable did not reset to first track");
    }
    require(output.musicFinished() && output.effectActive(*voice), "Music retirement affected an effect");
    const auto song = root / "game/music/bluevalley.uni", parked = root / "game/music/parked.uni";
    const auto original = resources.read("music/bluevalley.uni");
    for (const bool missing : {false, true}) {
        if (missing) std::filesystem::rename(song, parked);
        else std::ofstream(song, std::ios::binary) << "invalid module";
        MenuMusic bad(resources, output);
        bad.request();
        rejects([&] { bad.update(); });
        require(!bad.active() && output.musicFinished() && !bad.selection() && output.effectActive(*voice),
                "Resource/decoder failure retained music or stopped an effect");
        if (missing) std::filesystem::rename(parked, song);
        else {
            std::ofstream restore(song, std::ios::binary);
            restore.write(reinterpret_cast<const char *>(original.data()), static_cast<std::streamsize>(original.size()));
        }
        bad.request();
        bad.update();
        require(output.musicFinished(), "Failed owner retried after resource repair");
    }
    {
        auto token = std::make_shared<std::atomic_bool>(false);
        MenuMusic cancelled(resources, output, token);
        cancelled.request();
        cancelled.update();
        token->store(true);
        rejects([&] { cancelled.update(); });
        require(!cancelled.active() && output.musicFinished() && output.effectActive(*voice),
                "Cancellation retained music or affected effects");
        token->store(false);
        cancelled.request();
        cancelled.update();
        require(output.musicFinished(), "Cleared token revived a cancelled owner");
        output.playMusic(original, MusicRepeat::forever);
    }
    require(!output.musicFinished(), "Cancelled old owner's destructor stopped newer music");
    auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { MenuMusic denied(resources, output, cancelled); });
    require(!output.musicFinished(), "Cancelled preparation stopped existing playback");
    output.stopMusic();
    require(SDL_SetAudioPostmixCallback(output.deviceId(), nullptr, nullptr), "Observer teardown failed");
    std::cout << "C++ music order/gating/gain, owned repeat, real failures and scoped cancellation passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc != 2) return 2;
        run(argv[1]);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
