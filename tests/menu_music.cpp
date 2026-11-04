// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/menu_music.h"
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_timer.h>
#include <array>
#include <atomic>
#include <filesystem>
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
    throw std::runtime_error("Expected selected music failure");
}
MusicStart start(const std::optional<MusicCommand> &command) {
    require(command && std::holds_alternative<MusicStart>(*command), "Expected a staged music start");
    return std::get<MusicStart>(*command);
}
void SDLCALL observe(void *userdata, const SDL_AudioSpec *, float *samples, int size) {
    for (int i = 0; i < size / static_cast<int>(sizeof(float)); ++i)
        if (samples[i] != 0) {
            static_cast<std::atomic_bool *>(userdata)->store(true);
            return;
        }
}
void run(const std::filesystem::path &dataPath, const std::filesystem::path &base, const std::filesystem::path &root) {
    IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    const std::array<std::string, 7> tracks{"bluevalley", "serenity", "mystique",  "a94final",
                                            "symphonic",  "myst2",    "bluevalley"};
    MenuMusicPolicy policy(content);
    require(!policy.update(true, true), "Unrequested policy started music");
    policy.request();
    require(!policy.update(false, true) && !policy.update(true, false), "Unready/active policy advanced");
    for (const auto &name : tracks) {
        const auto selected = start(policy.update(true, true));
        require(selected.resource == "music/" + name + ".uni" && selected.gain == 85.0f / 128 &&
                    selected.repeat == MusicRepeat::forever,
                "Native order/gain/repeat changed");
        require(!policy.request() && !policy.setEnabled(true) && !policy.update(true, false),
                "Repeated request/enable restarted music");
    }
    const auto stopped = policy.setEnabled(false);
    require(stopped && std::holds_alternative<MusicStop>(*stopped), "Disable did not stop music");
    require(!policy.update(true, true) && !policy.setEnabled(false), "Disabled policy restarted");
    policy.setEnabled(true);
    require(start(policy.update(true, true)).resource == "music/bluevalley.uni",
            "Re-enable did not reset index/retain intent");
    auto flag = std::make_shared<std::atomic_bool>(false);
    MenuMusicPolicy cancelled(content, flag);
    cancelled.request();
    flag->store(true);
    rejects([&] { cancelled.update(true, true); });
    require(!cancelled.active(), "Cancelled policy stayed active");
    for (const auto *name :
         {"error", "double", "traversal", "absolute", "nan", "large-gain", "wrong", "budget", "host", "result"}) {
        const auto custom = ContentSet::load({base, root / name}, &data);
        MenuMusicPolicy bad(custom);
        rejects([&] { bad.update(true, true); });
        require(!bad.active(), "Failed provider remained active");
        rejects([&] { bad.update(true, true); });
    }
    for (const auto *name : {"module", "feature", "state"}) {
        const auto custom = ContentSet::load({base, root / name}, &data);
        rejects([&] { MenuMusicPolicy bad(custom); });
    }
    rejects([&] { ContentSet::load({base, root / "signature"}, &data); });
    Resources resources;
    resources.load(root / "game", ResourceVariant::WindowsLinux);
    std::atomic_bool heard = false;
    AudioOutput output;
    require(SDL_SetAudioPostmixCallback(output.deviceId(), observe, &heard), "Observer setup failed");
    output.start();
    {
        MenuMusic music(content, resources, output);
        music.request();
        music.update();
        require(music.selection() && music.selection()->resource == "music/bluevalley.uni",
                "Selected default did not execute");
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
        require(output.musicFinished() && !music.selection(), "Disable did not execute stop");
        music.setEnabled(true);
        music.update();
        require(music.selection()->resource == "music/bluevalley.uni",
                "Enabled controller did not restart first track");
    }
    require(output.musicFinished(), "Controller destruction kept music active");
    for (const auto *name : {"error", "double", "missing"}) {
        const auto custom = ContentSet::load({base, root / name}, &data);
        MenuMusic bad(custom, resources, output);
        output.playMusic(resources.read("music/bluevalley.uni"));
        rejects([&] { bad.update(); });
        require(!bad.active() && output.musicFinished() && !bad.selection(),
                "Execution failure kept old/default audio");
        bad.update();
        require(output.musicFinished(), "Failed owner retried automatically");
    }
    {
        MenuMusic cancelledOwner(content, resources, output);
        cancelledOwner.cancel();
        output.playMusic(resources.read("music/bluevalley.uni"));
    }
    require(!output.musicFinished(), "Cancelled old owner stopped newer music during destruction");
    output.stopMusic();
    require(SDL_SetAudioPostmixCallback(output.deviceId(), nullptr, nullptr), "Observer teardown failed");
    std::cout << "Selected native music order/gating/gain, staged failures, custom contracts, owned repeat and "
                 "cancellation passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc != 4)
            return 2;
        run(argv[1], argv[2], argv[3]);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
