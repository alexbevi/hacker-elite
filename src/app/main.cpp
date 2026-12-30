// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/catalog_login_options.h"
#include "app/default_launch.h"
#include "app/frontend.h"
#include "app/view_arguments.h"
#include "debug/log.h"
#include "debug/session_encoding.h"
#include "engine/event_pump.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <chrono>
#include <ctime>

#include <cstdio>
#include <exception>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

struct SdlLifetime {
    ~SdlLifetime() { SDL_Quit(); }
};

// Measure active work only. Idle SDL waits are outside these scopes.
class FramePhase {
    using Clock = std::chrono::steady_clock;

public:
    explicit FramePhase(const char *name) : _name(name) {}
    template <typename Work>
    decltype(auto) run(Work &&work) {
        if (!HackerElite::Debug::enabled(HackerElite::Debug::Component::General, 2))
            return work();
        struct Sample {
            FramePhase &phase;
            Clock::time_point start = Clock::now();
            std::uint64_t encodes = HackerElite::Debug::sessionRecordEncodes();
            ~Sample() { phase.finish(start, encodes); }
        } sample{*this};
        return work();
    }

private:
    void finish(Clock::time_point start, std::uint64_t encodes) noexcept {
        using namespace std::chrono_literals;
        const auto end = Clock::now();
        const auto elapsed = end - start;
        if (elapsed < 25ms || (_lastReport && end - *_lastReport < 1s)) return;
        _lastReport = end;
        HE_DEBUG(2, HackerElite::Debug::Component::General,
                 "Slow frame phase=%s elapsed-us=%lld session-encodes=%llu", _name,
                 static_cast<long long>(std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count()),
                 static_cast<unsigned long long>(HackerElite::Debug::sessionRecordEncodes() - encodes));
    }

    const char *_name;
    std::optional<Clock::time_point> _lastReport;
};

int fail(const char *operation) {
    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s: %s", operation, SDL_GetError());
    return 1;
}

struct WindowSpec {
    std::string title;
    int width;
    int height;
};

constexpr int canvasWidth = 1024;
constexpr int canvasHeight = 768;

WindowSpec windowSpec(const HackerElite::CatalogLoginData *login) {
    using namespace HackerElite;
    using enum ScriptKind;
    const WindowSpec bootstrap{"Hacker Elite", canvasWidth, canvasHeight};
    if (!login) return bootstrap;

    const auto &content = *login->content;
    constexpr auto target = "hacker-elite:application-window";
    if (!content.views().contains(target)) return bootstrap;

    std::optional<WindowSpec> spec;
    auto view = content.activateView(target, {
        {"window", {String, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            if (spec) throw std::runtime_error("Duplicate application window declaration");
            auto title = content.viewText(target, login->locale, ViewArguments::string(args[0])).message.text;
            if (title.empty() || title.size() > 256 ||
                std::ranges::any_of(title, [](unsigned char ch) { return ch < 32 || ch == 127; }))
                throw std::runtime_error("Invalid application window title");
            const int width = ViewArguments::number(args[1], 1, 4096);
            const int height = ViewArguments::number(args[2], 1, 4096);
            spec.emplace(WindowSpec{std::move(title), width, height});
            return {};
        }},
    });
    if (!std::holds_alternative<std::monostate>(view->invoke("compose")) || !spec)
        throw std::runtime_error("Expected one application window declaration");
    return std::move(*spec);
}

int runApp(int argc, char *argv[]) {
    const bool smokeTest = argc > 1 && std::string_view(argv[1]) == "--smoke-test";
    const int first = smokeTest ? 2 : 1;
    const int remaining = argc - first;
    const bool loginMode = remaining >= 5 && std::string_view(argv[first]) == "--login"
        && (std::string_view(argv[first + 1]) == "windows-linux" || std::string_view(argv[first + 1]) == "macos");
    if (!loginMode && remaining != 0) {
        std::fputs("Usage: hacker-elite [--play [OPTIONS]]\n"
                   "\nOptions:\n"
                   "  --pack DIRECTORY              Add a content pack, repeatable\n"
                   "  --profiles DIRECTORY          Use a separate save directory\n"
                   "  --retired-profiles DIRECTORY  Use a separate retired-agent directory\n"
                   "  --preferences DIRECTORY       Use a separate settings directory\n"
                   "  --world-map defcon|original    Select world-map artwork\n"
                   "  --locale LOCALE               Select catalog locale, default en\n"
                   "  --fallback FONT_FILE          Add a fallback font, repeatable\n"
                   "  --localized                   Force measured text layout\n"
                   "\nDevelopment:\n"
                   "  --dev-pack DIRECTORY          Use an editable base pack and enable F5 view reload\n"
                   "  --login windows-linux|macos DATA_DIRECTORY ICU_DATA_FILE PACK_DIRECTORY [OPTIONS]\n"
                   "  --smoke-test                  Present and close, without assets when used alone\n"
                   "\nDebug: -v through -vvvvv; --debug [NAME,NAME] selects components.\nComponents:\n", stderr);
        for (const auto &entry : HackerElite::Debug::registry())
            std::fprintf(stderr, "  %-12s %s\n", entry.name.data(), entry.description.data());
        return remaining == 1 && std::string_view(argv[first]) == "--help" ? 0 : 2;
    }

    std::unique_ptr<HackerElite::CatalogLoginData> login;
    if (loginMode) login = HackerElite::loadCatalogLogin(argc, argv, first, true);
    const auto windowDefaults = windowSpec(login.get());
    const SdlLifetime sdl;
    if (loginMode && !SDL_SetHintWithPriority(SDL_HINT_IME_IMPLEMENTED_UI, "composition", SDL_HINT_OVERRIDE))
        return fail("Set IME composition rendering");
    if (!SDL_Init(SDL_INIT_VIDEO))
        return fail("Initialize video");

    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow(windowDefaults.title.c_str(), windowDefaults.width, windowDefaults.height,
                         SDL_WINDOW_RESIZABLE), SDL_DestroyWindow);
    if (!window)
        return fail("Create window");
    if (HackerElite::Debug::enabled(HackerElite::Debug::Component::Graphics, 2)) {
        int width = 0, height = 0;
        const auto *title = SDL_GetWindowTitle(window.get());
        if (title && SDL_GetWindowSize(window.get(), &width, &height))
            HE_DEBUG(2, HackerElite::Debug::Component::Graphics, "Window title=%s size=%dx%d", title, width, height);
    }

    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    if (!renderer)
        return fail("Create renderer");
    HE_DEBUG(1, HackerElite::Debug::Component::Graphics, "Runtime video=%s renderer=%s",
             SDL_GetCurrentVideoDriver(), SDL_GetRendererName(renderer.get()));
    std::unique_ptr<HackerElite::Frontend> frontend;
    if (login) {
        if (!SDL_SetRenderLogicalPresentation(renderer.get(), canvasWidth, canvasHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX))
            return fail("Set game canvas");
        HE_DEBUG(2, HackerElite::Debug::Component::Graphics, "Logical canvas=%dx%d presentation=letterbox",
                 canvasWidth, canvasHeight);
        frontend = std::make_unique<HackerElite::Frontend>(*window, *renderer, *login,
            static_cast<std::uint32_t>(SDL_GetTicks()));
    }

    bool closeRequested = false;
    bool smokeExitSent = false;
    bool smokeRosterSent = false;
    bool running = true;
    bool redraw = true;
    FramePhase draw("draw"), present("present"), input("input"), update("update");
    while (running) {
        const auto loginScreen = frontend ? frontend->login() : nullptr;
        if (redraw) {
            if (frontend) draw.run([&] { frontend->draw(static_cast<std::int64_t>(std::time(nullptr))); });
            else if (!SDL_SetRenderDrawColor(renderer.get(), 12, 18, 28, 255) || !SDL_RenderClear(renderer.get()))
                return fail("Clear frame");
            if (!present.run([&] { return SDL_RenderPresent(renderer.get()); }))
                return fail("Present frame");
        }

        if (smokeTest && !closeRequested && (!loginScreen || (!loginScreen->help.active()
            && !loginScreen->controls.messages.animating() && !loginScreen->roster.animating()))) {
            const auto releases = [&](const char *control, int count) {
                const auto &bounds = loginScreen->controls.buttons.get(control)->bounds;
                SDL_Event release{}; release.type = SDL_EVENT_MOUSE_BUTTON_UP;
                release.button.windowID = SDL_GetWindowID(window.get()); release.button.button = SDL_BUTTON_LEFT;
                if (!SDL_RenderCoordinatesToWindow(renderer.get(), bounds.x + bounds.w / 2.0f, bounds.y + bounds.h / 2.0f,
                                                   &release.button.x, &release.button.y)) return false;
                for (int i = 0; i < count; ++i) if (!SDL_PushEvent(&release)) return false;
                return true;
            };
            if (loginScreen && !smokeRosterSent && loginScreen->controls.buttons.get("username 0")) {
                if (!releases("username 0", 1)) return fail("Queue smoke roster selection");
                smokeRosterSent = true;
            } else if (loginScreen && !smokeExitSent && loginScreen->controls.buttons.get("exitgame")) {
                // An accepted Exit must stop dispatch before the second release.
                if (!releases("exitgame", 2)) return fail("Queue smoke exit");
                smokeExitSent = true;
            } else {
                SDL_Event close{}; close.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
                close.window.windowID = SDL_GetWindowID(window.get());
                if (!SDL_PushEvent(&close)) return fail("Queue close event");
                closeRequested = true;
            }
        }

        SDL_Event event{};
        const auto timeout = frontend ? frontend->waitTimeout(static_cast<std::uint32_t>(SDL_GetTicks()))
                                      : std::optional<int>{};
        using HackerElite::Engine::EventWait;
        const auto wait = HackerElite::Engine::waitForEvent(event, timeout);
        if (wait == EventWait::Failed)
            return fail(timeout ? "Wait for caption/event" : "Wait for event");

        // Check before update so the last frame of an animation is presented.
        const bool received = wait == EventWait::Received;
        redraw = received || !frontend || frontend->redrawOnTimeout();
        if (received) input.run([&] {
            HackerElite::Engine::dispatchPendingEvents(event, [&](const SDL_Event &next) {
                if (next.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED && next.window.windowID == SDL_GetWindowID(window.get()))
                    HE_DEBUG(2, HackerElite::Debug::Component::Graphics, "Window pixel size=%dx%d", next.window.data1, next.window.data2);
                if (frontend)
                    frontend->event(next, static_cast<std::uint32_t>(SDL_GetTicks()));
                else if (next.type == SDL_EVENT_QUIT
                    || (next.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED
                        && next.window.windowID == SDL_GetWindowID(window.get())))
                    running = false;
                if (frontend && frontend->closeRequested()) running = false;
                return running;
            });
        });
        if (running && frontend) {
            update.run([&] { frontend->update(static_cast<std::uint32_t>(SDL_GetTicks())); });
            if (frontend->takeRedrawRequest())
                redraw = true;
        }
    }

    return smokeTest && frontend && frontend->failed() ? 1 : 0;
}

} // namespace

static int launchApp(int argc, char *argv[]) {
    const bool smoke = argc > 1 && std::string_view(argv[1]) == "--smoke-test";
    const int first = smoke ? 2 : 1;
    const bool play = argc == 1 || (first < argc && std::string_view(argv[first]) == "--play");
    HE_DEBUG(1, HackerElite::Debug::Component::General, "Starting application play=%d smoke=%d", play, smoke);
    try {
        if (play) {
            const auto base = SDL_GetBasePath();
            if (!base) throw std::runtime_error(SDL_GetError());
            const std::string_view encoded(base);
            const auto launch = HackerElite::findDefaultLaunch(std::filesystem::current_path(),
                std::filesystem::path(std::u8string(encoded.begin(), encoded.end())));
            std::vector<std::string> options;
            const int optionsStart = first < argc && std::string_view(argv[first]) == "--play" ? first + 1 : first;
            for (int i = optionsStart; i < argc; ++i) options.emplace_back(argv[i]);
            std::filesystem::path user;
            if (!HackerElite::hasLaunchOption(options, "--profiles")) {
                std::unique_ptr<char, decltype(&SDL_free)> directory(SDL_GetPrefPath("HackerElite", "HackerElite"), SDL_free);
                if (!directory) throw std::runtime_error(SDL_GetError());
                const std::string_view value(directory.get());
                user = std::filesystem::path(std::u8string(value.begin(), value.end()));
            }
            auto args = HackerElite::defaultLaunchArguments(launch, options, user);
            args.insert(args.begin(), argv[0]);
            if (smoke) args.insert(args.begin() + 1, "--smoke-test");
            std::vector<char *> command;
            for (auto &arg : args) command.push_back(arg.data());
            return runApp(static_cast<int>(command.size()), command.data());
        }
        return runApp(argc, argv);
    } catch (const std::exception &error) {
        std::fprintf(stderr, "Hacker Elite: %s\n", error.what());
        return play ? HackerElite::showStartupError(error.what()) : 1;
    }
}

int main(int argc, char *argv[]) {
    try {
        const std::vector<std::string> original(argv, argv + argc);
        auto logging = HackerElite::Debug::parseArguments(original);
        HackerElite::Debug::configure(logging.configuration);
        std::vector<char *> command;
        for (auto &argument : logging.remaining) command.push_back(argument.data());
        const auto status = launchApp(static_cast<int>(command.size()), command.data());
        HE_DEBUG(1, HackerElite::Debug::Component::General, "Application exited status=%d", status);
        return status;
    } catch (const std::exception &error) {
        std::fprintf(stderr, "Hacker Elite: %s\n", error.what());
        return 1;
    }
}
