// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/catalog_login_options.h"
#include "app/frontend.h"
#include "app/default_launch.h"
#include "debug/log.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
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

int fail(const char *operation) {
    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s: %s", operation, SDL_GetError());
    return 1;
}

int runApp(int argc, char *argv[]) {
    const bool smokeTest = argc > 1 && std::string_view(argv[1]) == "--smoke-test";
    const int first = smokeTest ? 2 : 1;
    const int remaining = argc - first;
    const bool loginMode = remaining >= 5 && std::string_view(argv[first]) == "--login"
        && (std::string_view(argv[first + 1]) == "windows-linux" || std::string_view(argv[first + 1]) == "macos");
    if (!loginMode && remaining != 0) {
        std::fputs("Usage: hacker-elite [--run-tutorial | --play [OPTIONS]]\n"
                   "\nOptions:\n"
                   "  --pack DIRECTORY              Add a content pack, repeatable\n"
                   "  --profiles DIRECTORY          Use a separate save directory\n"
                   "  --retired-profiles DIRECTORY  Use a separate retired-agent directory\n"
                   "  --preferences DIRECTORY       Use a separate settings directory\n"
                   "  --startup login               Skip the intro\n"
                   "  --world-map defcon|original    Select world-map artwork\n"
                   "  --locale LOCALE               Select catalog locale, default en\n"
                   "  --fallback FONT_FILE          Add a fallback font, repeatable\n"
                   "  --localized                   Force measured text layout\n"
                   "  --run-tutorial                Start a fresh Tutorial task\n"
                   "\nDevelopment:\n"
                   "  --login windows-linux|macos DATA_DIRECTORY ICU_DATA_FILE PACK_DIRECTORY [OPTIONS]\n"
                   "  --smoke-test                  Present and close, without assets when used alone\n"
                   "\nDebug: -v through -vvvvv; --debug [NAME,NAME] selects components.\nComponents:\n", stderr);
        for (const auto &entry : HackerElite::Debug::registry())
            std::fprintf(stderr, "  %-12s %s\n", entry.name.data(), entry.description.data());
        return remaining == 1 && std::string_view(argv[first]) == "--help" ? 0 : 2;
    }

    std::unique_ptr<HackerElite::CatalogLoginData> login;
    if (loginMode) login = HackerElite::loadCatalogLogin(argc, argv, first);
    const SdlLifetime sdl;
    if (loginMode && !SDL_SetHintWithPriority(SDL_HINT_IME_IMPLEMENTED_UI, "composition", SDL_HINT_OVERRIDE))
        return fail("Set IME composition rendering");
    if (!SDL_Init(SDL_INIT_VIDEO))
        return fail("Initialize video");

    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite", 1024, 768, SDL_WINDOW_RESIZABLE), SDL_DestroyWindow);
    if (!window)
        return fail("Create window");

    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    if (!renderer)
        return fail("Create renderer");
    HE_DEBUG(1, HackerElite::Debug::Component::Graphics, "Runtime video=%s renderer=%s",
             SDL_GetCurrentVideoDriver(), SDL_GetRendererName(renderer.get()));
    std::unique_ptr<HackerElite::Frontend> frontend;
    if (login) {
        if (!SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX))
            return fail("Set game canvas");
        HE_DEBUG(2, HackerElite::Debug::Component::Graphics, "Logical canvas=1024x768 presentation=letterbox");
        if (login->profiles && !login->preferences && !login->startupLogin) {
            std::unique_ptr<char, decltype(&SDL_free)> directory(SDL_GetPrefPath("HackerElite", "HackerElite"), SDL_free);
            if (!directory) return fail("Select preferences directory");
            const std::string_view encoded(directory.get());
            login->preferences.emplace(std::filesystem::path(std::u8string(encoded.begin(), encoded.end())));
        }
        frontend = std::make_unique<HackerElite::Frontend>(*window, *renderer, *login,
            static_cast<std::uint32_t>(SDL_GetTicks()));
    }

    bool closeRequested = false;
    bool smokeExitSent = false;
    bool smokeRosterSent = false;
    bool running = true;
    while (running) {
        const auto loginScreen = frontend ? frontend->login() : nullptr;
        if (frontend) frontend->draw(static_cast<std::int64_t>(std::time(nullptr)));
        else if (!SDL_SetRenderDrawColor(renderer.get(), 12, 18, 28, 255) || !SDL_RenderClear(renderer.get()))
            return fail("Clear frame");
        if (!SDL_RenderPresent(renderer.get()))
            return fail("Present frame");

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
            } else if (loginScreen && !smokeExitSent) {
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
        bool received = false;
        if (timeout) {
            SDL_ClearError();
            received = SDL_WaitEventTimeout(&event, *timeout);
            if (!received && *SDL_GetError()) return fail("Wait for caption/event");
        } else {
            received = SDL_WaitEvent(&event);
            if (!received) return fail("Wait for event");
        }
        while (received && running) {
            if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED && event.window.windowID == SDL_GetWindowID(window.get()))
                HE_DEBUG(2, HackerElite::Debug::Component::Graphics, "Window pixel size=%dx%d", event.window.data1, event.window.data2);
            if (frontend)
                frontend->event(event, static_cast<std::uint32_t>(SDL_GetTicks()));
            else if (event.type == SDL_EVENT_QUIT
                || (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED
                    && event.window.windowID == SDL_GetWindowID(window.get())))
                running = false;
            if (frontend && frontend->closeRequested()) running = false;
            if (running) received = SDL_PollEvent(&event);
        }
        if (running && frontend) frontend->update(static_cast<std::uint32_t>(SDL_GetTicks()));
    }

    return smokeTest && frontend && frontend->failed() ? 1 : 0;
}

} // namespace

static int launchApp(int argc, char *argv[]) {
    const bool smoke = argc > 1 && std::string_view(argv[1]) == "--smoke-test";
    const int first = smoke ? 2 : 1;
    const bool play = argc == 1 || (first < argc && (std::string_view(argv[first]) == "--play" || std::string_view(argv[first]) == "--run-tutorial"));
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
