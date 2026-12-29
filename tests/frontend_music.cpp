// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <atomic>
#include <iostream>
#include <fstream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
void SDLCALL observe(void *user, const SDL_AudioSpec *, float *samples, int size) {
    for (int i = 0; i < size / static_cast<int>(sizeof(float)); ++i)
        if (samples[i] != 0)
            static_cast<std::atomic_bool *>(user)->store(true);
}
void run(const fs::path &root, const fs::path &data, const fs::path &base) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Frontend music", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto shared = [&](std::initializer_list<std::string_view> extras = {}) {
        std::vector<std::string> args{"test",     "--login",  "macos",      utf8(root),
                                      utf8(data), utf8(base), "--profiles", utf8(root / "active")};
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto result = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        std::vector<fs::path> packs{base, root / "quiet-help"};
        for (const auto pack : extras) packs.push_back(root / pack);
        result->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &result->data));
        return result;
    };
    const auto click = [&](Frontend &f, const ButtonManager &buttons, const char *id, std::uint32_t now) {
        const auto b = buttons.get(id);
        require(bool(b), "Missing transition control");
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.windowID = SDL_GetWindowID(window.get());
        e.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                            &e.button.y));
        f.event(e, now);
    };
    auto common = shared();
    std::atomic_bool heard = false;
    {
        Frontend f(*window, *renderer, *common, 0);
        require(f.menuMusic().selection() && f.menuMusic().selection()->resource == "music/bluevalley.uni" &&
                    !f.audioOutput().musicFinished(),
                "First draw would precede music setup");
        require(!f.animating() && f.waitTimeout(0) == 16, "Idle music would sleep indefinitely");
        check(SDL_SetAudioPostmixCallback(f.audioOutput().deviceId(), observe, &heard));
        const auto start = SDL_GetTicks();
        do {
            f.update(static_cast<std::uint32_t>(SDL_GetTicks() - start));
            f.draw(0);
            check(SDL_RenderPresent(renderer.get()));
            SDL_Delay(*f.waitTimeout(0));
        } while (SDL_GetTicks() - start < 2400);
        heard = false;
        const auto repeat = SDL_GetTicks();
        do {
            f.update(static_cast<std::uint32_t>(SDL_GetTicks() - start));
            SDL_Delay(16);
        } while (SDL_GetTicks() - repeat < 400);
        require(heard && f.menuMusic().selection()->resource == "music/bluevalley.uni",
                "Frontend idle pump did not retain repeating audio");
        click(f, f.login()->controls.buttons, "newgame", 3000);
        f.update(3001);
        require(f.loading() && f.menuMusic().selection()->resource == "music/bluevalley.uni",
                "New User replaced music owner/selection");
        click(f, f.loading()->buttons, "onboarding_return", 3002);
        f.update(3003);
        require(f.login() && !f.audioOutput().musicFinished(), "Return to login lost music");
        f.requestClose(3004);
        require(f.closeRequested() && !f.menuMusic().active() && f.audioOutput().musicFinished(),
                "Accepted close kept music active");
        f.update(3005);
        require(f.audioOutput().musicFinished(), "Closed frontend serviced music");
    }
    require(!(SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO), "Frontend leaked audio subsystem");
    common.reset();
    {
        auto custom = shared({"choose-music"});
        Frontend f(*window, *renderer, *custom, 0);
        const auto &selection = f.menuMusic().selection();
        require(selection && selection->resource == "music/myst2.uni" &&
                    selection->gain == 0.25f && selection->repeat == MusicRepeat::once,
                "Frontend did not use the replacement music policy");
    }
    {
        auto invalid = shared({"broken-music"});
        bool rejected = false;
        try {
            Frontend f(*window, *renderer, *invalid, 0);
        } catch (const std::exception &) {
            rejected = true;
        }
        require(rejected, "Frontend accepted a staged selection from a failing Lua policy");
    }
    {
        auto custom = shared({"delayed-music"});
        Frontend f(*window, *renderer, *custom, 0);
        require(f.login() && !f.failed() && f.audioOutput().musicFinished() && !f.menuMusic().selection(),
                "Replacement request policy did not suppress startup playback");
        require(!f.waitTimeout(0), "Silent Login scheduled an audio wake");
        auto &output = f.audioOutput();
        output.loadEffect("test-tone", custom->resources->read("music-packs/game/sounds/tone.wav"));
        const auto voice = output.playEffect("test-tone");
        require(voice && f.waitTimeout(1) == 16 && !f.redrawOnTimeout(),
                "Effect-only wake was omitted or forced a Login redraw");
        output.stopEffect(*voice);
        require(!f.waitTimeout(2), "Stopped effect retained a frontend wake");
        click(f, f.login()->controls.buttons, "newgame", 100);
        f.update(101);
        require(f.loading() && f.menuMusic().selection() && !f.audioOutput().musicFinished(),
                "Replacement request policy did not start music after the accepted transition");
    }
    {
        auto custom = shared({"delayed-music", "reject-loading"});
        Frontend f(*window, *renderer, *custom, 0);
        click(f, f.login()->controls.buttons, "newgame", 100);
        f.update(101);
        require(f.failed() && f.login() && !f.loading() && !f.menuMusic().selection() &&
                    f.audioOutput().musicFinished(),
                "Rejected transition started music");
    }
    {
        auto custom = shared({"reject-loading"});
        const auto preferences = root / "rejected-startup-preferences";
        fs::create_directory(preferences);
        custom->preferences.emplace(preferences);
        custom->preferences->setFirstTime(true);
        Frontend f(*window, *renderer, *custom, 0);
        require(f.failed() && f.login() && !f.loading() && !f.menuMusic().selection() &&
                    f.audioOutput().musicFinished(),
                "Recovery Login placeholder requested music after rejected startup");
    }
    const auto journey = [&](Frontend &frontend, const CatalogLoginData &custom, const char *entry) {
        const auto bytes = Detail::readFile(root / "frontend_music.lua", 65536);
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "frontend_music.lua", {
            {"screen", {}, String, [&](Args) -> std::string {
                if (frontend.menu()) return std::string(frontend.menu()->form.operation());
                if (frontend.loading()) return "loading";
                return frontend.login() ? "login" : "";
            }},
            {"playing", {}, Boolean, [&](Args) {
                return frontend.menuMusic().selection().has_value() && !frontend.audioOutput().musicFinished();
            }},
            {"failed", {}, Boolean, [&](Args) { return frontend.failed(); }},
            {"dialog", {}, Boolean, [&](Args) {
                if (frontend.menu()) return frontend.menu()->messages.visible();
                return frontend.login() && frontend.login()->controls.messages.visible();
            }},
            {"wait_timeout", {Integer}, Integer, [&](Args args) -> std::int64_t {
                return frontend.waitTimeout(static_cast<std::uint32_t>(std::get<std::int64_t>(args[0]))).value_or(-1);
            }},
            {"wait_with_effect", {Integer}, Integer, [&](Args args) -> std::int64_t {
                auto &output = frontend.audioOutput();
                output.loadEffect("test-tone", custom.resources->read("music-packs/game/sounds/tone.wav"));
                const auto voice = output.playEffect("test-tone");
                require(voice.has_value(), "Could not start the cadence test effect");
                const auto timeout = frontend.waitTimeout(static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                output.stopEffect(*voice);
                return timeout.value_or(-1);
            }},
            {"click", {String, Integer}, Nil, [&](Args args) -> ScriptValue {
                const auto &buttons = [&]() -> const ButtonManager & {
                    if (frontend.menu()) return frontend.menu()->buttons;
                    if (frontend.loading()) return frontend.loading()->buttons;
                    require(frontend.login(), "No music fixture screen");
                    return frontend.login()->controls.buttons;
                }();
                click(frontend, buttons, std::get<std::string>(args[0]).c_str(),
                      static_cast<std::uint32_t>(std::get<std::int64_t>(args[1])));
                return {};
            }},
            {"edit_request", {String}, Nil, [&](Args args) -> ScriptValue {
                std::ofstream script(root / "reload-music/layout.lua");
                require(bool(script << std::get<std::string>(args[0])), "Could not write music policy fixture");
                return {};
            }},
            {"reload", {Integer}, Nil, [&](Args args) -> ScriptValue {
                SDL_Event event{};
                event.type = SDL_EVENT_KEY_DOWN;
                event.key.windowID = SDL_GetWindowID(window.get());
                event.key.key = SDLK_F5;
                frontend.event(event, static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                return {};
            }},
            {"update", {Integer}, Nil, [&](Args args) -> ScriptValue {
                frontend.update(static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                return {};
            }},
        });
        std::get<std::monostate>(suite.invoke(entry));
    };
    for (const bool returning : {false, true}) {
        auto custom = shared({"startup-form", "operation-music", "operation-wake"});
        const auto preferences = root / (returning ? "notice-preferences" : "welcome-preferences");
        fs::create_directory(preferences);
        custom->preferences.emplace(preferences);
        if (returning) custom->preferences->setFirstTime(false);

        Frontend frontend(*window, *renderer, *custom, 0);
        journey(frontend, *custom, returning ? "notice" : "welcome");
    }
    {
        auto custom = shared({"reload-music"});
        custom->developmentPacks = {base, root / "quiet-help", root / "reload-music"};
        Frontend frontend(*window, *renderer, *custom, 0);
        journey(frontend, *custom, "reload");
    }
    const auto song = root / "music/bluevalley.uni", parked = root / "music/bluevalley.parked";
    const auto bytes = shared()->resources->read("music/bluevalley.uni");
    for (const bool missing : {false, true}) {
        if (missing) fs::rename(song, parked);
        else std::ofstream(song, std::ios::binary) << "invalid module";
        auto input = shared();
        bool rejected = false;
        try { Frontend f(*window, *renderer, *input, 0); }
        catch (const std::exception &) { rejected = true; }
        if (missing) fs::rename(parked, song);
        else {
            std::ofstream restore(song, std::ios::binary);
            restore.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        }
        if (!rejected || (SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO))
            throw std::runtime_error(std::string(missing ? "Missing" : "Corrupt") +
                " startup: rejected=" + std::to_string(rejected) +
                ", audio=" + std::to_string(SDL_WasInit(SDL_INIT_AUDIO)));
    }
    auto input = shared();
    {
        Frontend f(*window, *renderer, *input, 0);
        const auto next = root / "music/serenity.uni", backup = root / "music/serenity.parked";
        fs::rename(next, backup);
        f.audioOutput().stopMusic();
        bool rejected = false;
        try { f.update(16); }
        catch (const std::exception &) { rejected = true; }
        fs::rename(backup, next);
        require(rejected && !f.menuMusic().active() && f.audioOutput().musicFinished(),
                "Later resource failure retained music or retried");
        require(!f.animating() && !f.waitTimeout(16), "An idle frontend without audio service did not block for input");
    }
    std::cout << "Frontend first-draw setup, idle refill/repeat, screen lifetime, real failures and "
                 "close passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 4)
            return 2;
        const auto path = [](const char *value) {
            const std::string_view s(value);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
