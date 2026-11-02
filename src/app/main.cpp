// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/image.h"
#include "resources/resources.h"
#include "ui/image_texture.h"
#include "app/image_options.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <exception>
#include <memory>
#include <optional>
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
    int first = smokeTest ? 2 : 1;
    const bool blend = first < argc && std::string_view(argv[first]) == "--blend";
    if (blend)
        ++first;
    const auto options = HackerElite::ImageOptions::parse(argc, first, [&](int i) { return std::string(argv[i]); });
    const int remaining = argc - first;
    const bool previewMode = remaining == 4 && std::string_view(argv[first]) == "--preview"
        && (std::string_view(argv[first + 1]) == "windows-linux" || std::string_view(argv[first + 1]) == "macos");
    if (!previewMode && (remaining != 0 || blend || options.size || options.opacity)) {
        std::fputs("Usage: hacker-elite [--smoke-test] [--blend] [--scale WIDTH HEIGHT] [--alpha OPACITY]\n"
                   "                    [--preview windows-linux|macos DIRECTORY MEMBER]\n", stderr);
        return 2;
    }

    std::optional<HackerElite::Image> preview;
    if (previewMode) {
        HackerElite::Resources resources;
        const auto variant = std::string_view(argv[first + 1]) == "macos"
            ? HackerElite::ResourceVariant::MacOS : HackerElite::ResourceVariant::WindowsLinux;
        const std::string_view directory(argv[first + 2]);
        resources.load(std::filesystem::path(std::u8string(directory.begin(), directory.end())), variant);
        preview = HackerElite::decodeTiff(resources.read(argv[first + 3]), argv[first + 3]);
        options.apply(*preview);
    }

    const SdlLifetime sdl;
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
    std::optional<HackerElite::ImageTexture> texture;
    if (preview) {
        if (!SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX))
            return fail("Set preview canvas");
        texture.emplace(*renderer, *preview);
        preview.reset();
    }

    bool closeRequested = false;
    bool running = true;
    while (running) {
        if (!SDL_SetRenderDrawColor(renderer.get(), 12, 18, 28, 255)
            || !SDL_RenderClear(renderer.get()))
            return fail("Clear frame");
        if (texture)
            texture->draw(0, 0, blend ? HackerElite::ImageDrawMode::Blend : HackerElite::ImageDrawMode::Opaque);
        if (!SDL_RenderPresent(renderer.get()))
            return fail("Present frame");

        if (smokeTest && !closeRequested) {
            SDL_Event close{};
            close.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
            close.window.windowID = SDL_GetWindowID(window.get());
            if (!SDL_PushEvent(&close))
                return fail("Queue close event");
            closeRequested = true;
        }

        SDL_Event event{};
        if (!SDL_WaitEvent(&event))
            return fail("Wait for event");
        do {
            if (event.type == SDL_EVENT_QUIT
                || (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED
                    && event.window.windowID == SDL_GetWindowID(window.get())))
                running = false;
        } while (SDL_PollEvent(&event));
    }

    return 0;
}

} // namespace

int main(int argc, char *argv[]) {
    try {
        return runApp(argc, argv);
    } catch (const std::exception &error) {
        std::fprintf(stderr, "Hacker Elite: %s\n", error.what());
        return 1;
    }
}
