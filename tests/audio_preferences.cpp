// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "audio/un05_decoder.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <mutex>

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
template <class Error, class F> void rejects(F operation) {
    try {
        operation();
    } catch (const Error &) {
        return;
    }
    throw std::runtime_error("Expected settings failure");
}
std::string utf8(const fs::path &path) {
    const auto s = path.u8string();
    return {s.begin(), s.end()};
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
struct Tap {
    std::mutex mutex;
    float target = 0;
    unsigned matches = 0, silent = 0;
    static void SDLCALL observe(void *user, const SDL_AudioSpec *, float *samples, int bytes) {
        auto &tap = *static_cast<Tap *>(user);
        std::lock_guard lock(tap.mutex);
        bool quiet = true;
        for (int i = 0; i < bytes / static_cast<int>(sizeof(float)); ++i) {
            quiet &= std::abs(samples[i]) < 0.00001f;
            if (std::abs(std::abs(samples[i]) - tap.target) < 0.0001f)
                ++tap.matches;
        }
        tap.silent = quiet ? tap.silent + 1 : 0;
    }
    void expect(AudioOutput &output, float value) {
        {
            std::lock_guard lock(mutex);
            target = value;
            matches = silent = 0;
        }
        const auto start = SDL_GetTicks();
        do {
            output.update();
            {
                std::lock_guard lock(mutex);
                if (value == 0 ? silent >= 2 : matches >= 512)
                    return;
            }
            SDL_Delay(2);
        } while (SDL_GetTicks() - start < 5000);
        throw std::runtime_error("Expected audio preference gain absent from SDL postmix");
    }
};
void run(const fs::path &root, const fs::path &data, const fs::path &base) {
    const auto song = root / "music/bluevalley.uni";
    const auto bytes = Detail::readFile(song, 1024 * 1024);
    float peak = 0;
    {
        Un05Decoder reference(22050);
        reference.replace(bytes);
        std::vector<std::int16_t> pcm(maxTrackerBlockFrames * 2);
        const auto frames = reference.read(pcm);
        for (std::size_t i = 0; i < frames * 2; ++i)
            peak = std::max(peak, std::abs(pcm[i] / 32768.f));
        require(peak > 0, "Authored module is silent");
    }
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Audio preferences", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    unsigned serial = 0;
    const auto sharedData = [&](const fs::path &config, std::string_view presetPack = {}) {
        std::vector<std::string> args{"test",          "--login",    "macos",      utf8(root),
                                      utf8(data),      utf8(base),   "--profiles", utf8(root / "active"),
                                      "--preferences", utf8(config), "--pack",     utf8(root / "quiet-help")};
        if (!presetPack.empty())
            args.insert(args.end(), {"--pack", utf8(root / presetPack), "--dev-pack", utf8(base)});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        return loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
    };
    const auto config = [&] {
        auto path = root / ("preferences-" + std::to_string(++serial));
        fs::create_directory(path);
        return path;
    };
    {
        const auto directory = config(), path = directory / "preferences.json";
        Preferences prefs(directory);
        prefs.setFirstTime(false);
        const auto before = Detail::readFile(path, 4096);
        const auto checkSize = [&](int width, int height) {
            check(SDL_SyncWindow(window.get()));
            int actualWidth = 0, actualHeight = 0;
            check(SDL_GetWindowSize(window.get(), &actualWidth, &actualHeight));
            require(actualWidth == width && actualHeight == height, "Options did not apply the window size");
        };
        const auto script = Detail::readFile(root / "options.lua", 65536);
        const auto scenario = [&](Frontend &front, std::string_view entry, const CatalogLoginData *shared = nullptr) {
            using enum ScriptKind;
            using Args = std::span<const ScriptValue>;
            const auto control = [&](Args a) {
                auto &buttons = front.options() ? front.options()->buttons : front.login()->controls.buttons;
                return buttons.get(std::get<std::string>(a[0]));
            };
            const auto button = [&](Args a) {
                auto found = control(a);
                require(bool(found), "Missing test control");
                return found;
            };
            std::weak_ptr<Button> watched;
            ScriptProgram suite(std::string(script.begin(), script.end()), "options.lua", {
                {"editing", {}, Boolean, [&](Args) { return bool(front.options()); }},
                {"modal", {}, Boolean, [&](Args) { return front.options() && front.options()->messages.visible(); }},
                {"exists", {String}, Boolean, [&](Args a) { return bool(control(a)); }},
                {"watch", {String}, Nil, [&](Args a) -> ScriptValue {
                    watched = button(a);
                    return {};
                }},
                {"retained", {String}, Boolean, [&](Args a) { return button(a) == watched.lock(); }},
                {"caption", {String}, String, [&](Args a) { return button(a)->caption; }},
                {"bounds", {String, Integer, Integer, Integer, Integer}, Boolean, [&](Args a) {
                    const auto r = button(a)->bounds;
                    return r.x == std::get<std::int64_t>(a[1]) && r.y == std::get<std::int64_t>(a[2]) &&
                           r.w == std::get<std::int64_t>(a[3]) && r.h == std::get<std::int64_t>(a[4]);
                }},
                {"click", {String}, Nil, [&](Args a) -> ScriptValue {
                    const auto r = button(a)->bounds;
                    SDL_Event event{};
                    event.type = SDL_EVENT_MOUSE_BUTTON_UP;
                    event.button.windowID = SDL_GetWindowID(window.get());
                    event.button.button = SDL_BUTTON_LEFT;
                    check(SDL_RenderCoordinatesToWindow(renderer.get(), r.x + r.w / 2.f, r.y + r.h / 2.f,
                                                        &event.button.x, &event.button.y));
                    front.event(event, static_cast<std::uint32_t>(SDL_GetTicks()));
                    return {};
                }},
                {"key", {String}, Nil, [&](Args a) -> ScriptValue {
                    SDL_Event event{};
                    event.type = SDL_EVENT_KEY_DOWN;
                    event.key.windowID = SDL_GetWindowID(window.get());
                    event.key.key = SDL_GetKeyFromName(std::get<std::string>(a[0]).c_str());
                    require(event.key.key != SDLK_UNKNOWN, "Unknown test key");
                    front.event(event, static_cast<std::uint32_t>(SDL_GetTicks()));
                    return {};
                }},
                {"remove_script", {}, Nil, [&](Args) -> ScriptValue {
                    require(fs::remove(root / "settings/src/ui/screens/settings.lua"), "Missing fixture script");
                    return {};
                }},
                {"edit_presets", {String, String}, Nil, [&](Args args) -> ScriptValue {
                    const auto &pack = std::get<std::string>(args[0]);
                    const auto &name = std::get<std::string>(args[1]);
                    require(pack == "window-presets" || pack == "font-presets", "Unknown preset pack");
                    require(name == "invalid" || name == "replacement", "Unknown preset fixture");
                    const auto folder = root / pack;
                    fs::copy_file(folder / (name + ".lua"), folder / "layout.lua", fs::copy_options::overwrite_existing);
                    return {};
                }},
                {"font_points", {Integer}, Integer, [&](Args args) {
                    require(shared, "Font assets are unavailable");
                    const auto role = std::get<std::int64_t>(args[0]);
                    return std::int64_t(shared->assets->fonts.pointSizes().at(role - 1));
                }},
                {"saved_font", {}, Integer, [&](Args) {
                    require(shared && shared->preferences, "Preferences are unavailable");
                    return std::int64_t(shared->preferences->values().options.fontSize);
                }},
            });
            std::get<std::monostate>(suite.invoke(entry));
        };
        {
            auto shared = sharedData(directory);
            shared->developmentPacks = {base, root / "quiet-help", root / "settings"};
            Frontend front(*window, *renderer, *shared, 0);
            scenario(front, "replacement");
            require(Detail::readFile(path, 4096) == before, "Escape saved the draft");
        }
        {
            Tap tap;
            auto shared = sharedData(directory);
            Frontend front(*window, *renderer, *shared, 0);
            auto *login = front.login();
            require(login->input.replace("userid_name", "Agent") && login->input.replace("userid_code", "test"),
                    "Could not prepare the Login fields");
            scenario(front, "footer");
            const auto cancel = front.options()->buttons.get("options.cancel")->bounds;
            const auto apply = front.options()->buttons.get("options.apply")->bounds;
            const auto footerGradient = shared->assets->theme.color("ButtonNormalB").rgb();
            front.draw(0);
            for (const auto bounds : {cancel, apply}) {
                const SDL_Rect corner{bounds.x, bounds.y, 1, 1};
                std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixel(
                    SDL_RenderReadPixels(renderer.get(), &corner), SDL_DestroySurface);
                check(bool(pixel));
                Uint8 r, g, b, a;
                check(SDL_ReadSurfacePixel(pixel.get(), 0, 0, &r, &g, &b, &a));
                require(r == footerGradient.r && g == footerGradient.g && b == footerGradient.b && a == 255,
                        "Options footer did not draw the normal button gradient");
            }
            check(SDL_RenderPresent(renderer.get()));
            scenario(front, "cancel");
            require(!front.options() && front.login() == login && front.menuMusic().selection() &&
                        Detail::readFile(path, 4096) == before, "Cancel published a setting or replaced Login");

            scenario(front, "edit");
            front.draw(0);
            check(SDL_RenderPresent(renderer.get()));
            fs::rename(path, directory / "parked");
            fs::create_directory(path);
            scenario(front, "failed_write");
            require(front.options() && front.options()->messages.visible() && front.menuMusic().selection() &&
                        front.login() == login && shared->assets->fonts.get(FontRole::Small).metrics().points == 7,
                    "Failed Options write published playback or fonts, or closed the editor");
            checkSize(1024, 768);
            fs::remove(path);
            fs::rename(directory / "parked", path);
            scenario(front, "retry");
            const auto saved = prefs.values();
            require(!front.options() && !front.menuMusic().selection() && saved.firstTime == false &&
                        saved.options == OptionsPreferences{{1280, 720}, 2, false, false} && !saved.audio.musicEnabled &&
                        saved.audio.effectsVolume == 192 && !saved.audio.muted, "Apply did not publish all five settings");
            require(shared->assets->fonts.get(FontRole::Small).metrics().points == 8 &&
                        shared->assets->fonts.get(FontRole::Medium).metrics().points == 9 &&
                        shared->assets->fonts.get(FontRole::Large).metrics().points == 13,
                    "Apply did not rebuild the Login fonts");
            checkSize(1280, 720);
            front.draw(0);
            check(SDL_RenderPresent(renderer.get()));

            check(SDL_SetWindowSize(window.get(), 900, 700));
            checkSize(900, 700);
            scenario(front, "reapply");
            checkSize(1280, 720);
            check(SDL_SetAudioPostmixCallback(front.audioOutput().deviceId(), Tap::observe, &tap));
            front.audioOutput().loadEffect("tone", shared->resources->read("sounds/tone.wav"));
            require(front.audioOutput().playEffect("tone").has_value(), "Could not queue the effect for the mute check");
            tap.expect(front.audioOutput(), 0);
        }
        check(SDL_SetWindowSize(window.get(), 1024, 768));
        {
            auto shared = sharedData(directory);
            Frontend restarted(*window, *renderer, *shared, 0);
            require(shared->assets->fonts.get(FontRole::Small).metrics().points == 8 &&
                        !restarted.menuMusic().selection(), "Restart discarded the font or audio settings");
            checkSize(1280, 720);
            scenario(restarted, "restart");
            restarted.draw(0);
            check(SDL_RenderPresent(renderer.get()));
        }
        check(SDL_SetWindowSize(window.get(), 1024, 768));
        auto audio = prefs.values().audio;
        audio.effectsVolume = 64;
        prefs.setAudio(audio);
        require(prefs.values().options == OptionsPreferences{{1280, 720}, 2, false, false}, "Audio-only write erased Options");

        const auto customDirectory = config();
        Preferences custom(customDirectory);
        custom.setFirstTime(false);
        {
            auto shared = sharedData(customDirectory, "window-presets");
            Frontend front(*window, *renderer, *shared, 0);
            scenario(front, "custom_resolution");
            checkSize(1120, 740);
            require(custom.values().options.resolution == WindowResolution{1120, 740}, "Custom window size was not saved");
        }
        check(SDL_SetWindowSize(window.get(), 1024, 768));

        {
            auto shared = sharedData(customDirectory);
            Frontend restarted(*window, *renderer, *shared, 0);
            checkSize(1120, 740);
            scenario(restarted, "custom_restart");
        }
        check(SDL_SetWindowSize(window.get(), 1024, 768));

        const auto fontDirectory = config();
        Preferences(fontDirectory).setFirstTime(false);
        {
            auto shared = sharedData(fontDirectory, "font-presets");
            Frontend front(*window, *renderer, *shared, 0);
            scenario(front, "custom_fonts", shared.get());
        }
        {
            auto shared = sharedData(fontDirectory, "font-presets");
            Frontend restarted(*window, *renderer, *shared, 0);
            scenario(restarted, "fonts_restart", shared.get());
        }
        {
            auto shared = sharedData(fontDirectory, "font-presets");
            Frontend rejected(*window, *renderer, *shared, 0);
            scenario(rejected, "fonts_rejected_startup", shared.get());
        }
    }
    {
        const auto directory = config(), path = directory / "preferences.json";
        Preferences prefs(directory);
        prefs.setFirstTime(false);
        const auto legacy = Detail::readFile(path, 4096);
        Tap tap;
        auto shared = sharedData(directory);
        Frontend f(*window, *renderer, *shared, 0);
        require(f.login() && !f.loading() && Detail::readFile(path, 4096) == legacy,
                "Login startup skipped audio or rewrote legacy preferences");
        check(SDL_SetAudioPostmixCallback(f.audioOutput().deviceId(), Tap::observe, &tap));
        f.audioOutput().loadEffect("tone", shared->resources->read("sounds/tone.wav"));
        auto settings = prefs.values().audio;
        settings.musicVolume = 0;
        f.setAudioPreferences(settings);
        const auto voice = f.audioOutput().playEffect("tone", 0.25f);
        require(voice.has_value(), "Authored effect did not play");
        tap.expect(f.audioOutput(), 0.5f * 0.25f * 192 / 256);
        settings.muted = true;
        f.setAudioPreferences(settings);
        tap.expect(f.audioOutput(), 0);
        require(f.audioOutput().effectActive(*voice) && !f.audioOutput().musicFinished(),
                "Global mute stopped owned playback");
        settings.muted = false;
        settings.effectsVolume = 128;
        f.setAudioPreferences(settings);
        tap.expect(f.audioOutput(), 0.5f * 0.25f * 128 / 256);
        settings.effectsVolume = 0;
        settings.musicVolume = 256;
        f.setAudioPreferences(settings);
        tap.expect(f.audioOutput(), peak * 85 / 128);
        const auto parked = root / "parked-music.uni";
        fs::rename(song, parked);
        settings.musicVolume = 128;
        f.setAudioPreferences(settings);
        tap.expect(f.audioOutput(), peak * 85 / 128 * 0.5f);
        settings.muted = true;
        f.setAudioPreferences(settings);
        tap.expect(f.audioOutput(), 0);
        settings.muted = false;
        f.setAudioPreferences(settings);
        tap.expect(f.audioOutput(), peak * 85 / 128 * 0.5f);
        require(f.audioOutput().effectActive(*voice) && !f.audioOutput().musicFinished(),
                "Mute/volume changes replaced active streams");
        fs::rename(parked, song);
        const auto saved = Detail::readFile(path, 4096);
        fs::rename(path, directory / "parked");
        fs::create_directory(path);
        auto quieter = settings;
        quieter.musicVolume = 64;
        rejects<PreferenceError>([&] { f.setAudioPreferences(quieter); });
        tap.expect(f.audioOutput(), peak * 85 / 128 * 0.5f);
        require(Detail::readFile(directory / "parked", 4096) == saved, "Failed setting write damaged selected bytes");
        fs::remove(path);
        fs::rename(directory / "parked", path);
        f.setAudioPreferences(quieter);
        tap.expect(f.audioOutput(), peak * 85 / 128 * 0.25f);
        auto invalid = quieter;
        invalid.musicVolume = -1;
        const auto before = Detail::readFile(path, 4096);
        rejects<std::invalid_argument>([&] { f.setAudioPreferences(invalid); });
        require(Detail::readFile(path, 4096) == before, "Invalid volume wrote preferences");
        quieter.musicEnabled = false;
        f.setAudioPreferences(quieter);
        require(f.audioOutput().musicFinished() && !f.menuMusic().selection(),
                "Music disable retained the default song");
        quieter.musicEnabled = true;
        f.setAudioPreferences(quieter);
        require(f.menuMusic().selection() && f.menuMusic().selection()->resource == "music/bluevalley.uni",
                "Music re-enable did not reset the default playlist");
        require(prefs.firstTime() == false, "Audio writes changed first-time state");
        f.requestClose(100);
        rejects<std::logic_error>([&] { f.setAudioPreferences(quieter); });
    }
    {
        const auto directory = config();
        Preferences prefs(directory);
        prefs.setAudio({.musicVolume = 256, .effectsVolume = 64, .musicEnabled = false});
        prefs.setFirstTime(false);
        const auto before = Detail::readFile(directory / "preferences.json", 4096);
        std::ofstream(song, std::ios::binary) << "unreadable music";
        auto shared = sharedData(directory);
        Frontend f(*window, *renderer, *shared, 0);
        require(f.login() && !f.failed() && !f.menuMusic().selection() && f.audioOutput().musicFinished(),
                "Disabled startup decoded or started music");
        require(!f.waitTimeout(0), "Disabled music left an idle Login deadline");
        require(Detail::readFile(directory / "preferences.json", 4096) == before, "Startup rewrote saved audio");
        std::ofstream restore(song, std::ios::binary);
        restore.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    }
    {
        const auto directory = config(), path = directory / "preferences.json";
        std::ofstream(path, std::ios::binary) << "{";
        auto shared = sharedData(directory);
        Frontend f(*window, *renderer, *shared, 0);
        require(f.failed() && f.login() && f.login()->controls.messages.visible() && !f.menuMusic().selection(),
                "Invalid preferences defaulted or discarded login");
        fs::remove(path);
        Preferences prefs(directory);
        prefs.setAudio({.musicVolume = 128, .effectsVolume = 64});
        prefs.setFirstTime(false);
        f.update(100);
        require(!f.menuMusic().selection(), "Repair retried settings automatically");
        const auto button = f.login()->controls.buttons.get("msgbox_yes");
        require(bool(button), "No settings retry");
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.windowID = SDL_GetWindowID(window.get());
        event.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), button->bounds.x + 1.f, button->bounds.y + 1.f,
                                            &event.button.x, &event.button.y));
        f.event(event, 101);
        f.update(102);
        require(f.login() && !f.loading() && f.menuMusic().selection() && prefs.firstTime() == false,
                "Audio read retry ignored saved login preference or failed to apply repaired settings");
    }
    {
        const auto directory = config();
        Preferences prefs(directory);
        const AudioPreferences audio{.musicVolume = 32, .effectsVolume = 64, .muted = true, .musicEnabled = false};
        prefs.setAudio(audio);
        auto shared = sharedData(directory);
        Frontend f(*window, *renderer, *shared, 0);
        require(f.loading() && prefs.firstTime() == true && prefs.values().audio == audio && !f.menuMusic().selection(),
                "Unset first-time bootstrap changed saved audio or skipped selected startup");
    }
    std::cout << "Exact effect/music gain products, mute ownership, disable/reset, save failure/retry, strict startup "
                 "and independent first-time state passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 4)
            return 2;
        const auto path = [](const char *p) {
            const std::string_view s(p);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
