// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/image.h"
#include "resources/resources.h"
#include "ui/image_texture.h"
#include "app/image_options.h"
#include "app/font_options.h"
#include "app/unicode_preview.h"
#include "ui/text_renderer.h"
#include "ui/login_preview.h"
#include "resources/detail.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <exception>
#include <memory>
#include <optional>
#include <sstream>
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

HackerElite::LoginPreviewText readLoginText(const char *filename) {
    const std::string_view path(filename);
    const auto bytes = HackerElite::Detail::readFile(
        std::filesystem::path(std::u8string(path.begin(), path.end())), 9 * 65538);
    std::istringstream input{std::string(bytes.begin(), bytes.end())};
    HackerElite::LoginPreviewText text;
    const std::array<std::string *, 9> rows{
        &text.sidebar[0], &text.sidebar[1], &text.sidebar[2], &text.sidebar[3],
        &text.rosterTitle, &text.help[0], &text.help[1], &text.help[2], &text.version
    };
    for (auto *row : rows) {
        if (!std::getline(input, *row))
            throw std::runtime_error("Login preview text: expected nine lines");
        if (!row->empty() && row->back() == '\r')
            row->pop_back();
        if (row->size() > 65536 || row->find_first_of(std::string_view("\0\r", 2)) != row->npos)
            throw std::runtime_error("Login preview text: invalid legacy byte line");
    }
    std::string extra;
    if (std::getline(input, extra))
        throw std::runtime_error("Login preview text: expected nine lines");
    return text;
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
    const bool textMode = remaining == 5 && std::string_view(argv[first]) == "--text-preview"
        && (std::string_view(argv[first + 1]) == "windows-linux" || std::string_view(argv[first + 1]) == "macos");
    const bool loginMode = remaining == 4 && std::string_view(argv[first]) == "--login-preview"
        && (std::string_view(argv[first + 1]) == "windows-linux" || std::string_view(argv[first + 1]) == "macos");
    const bool unicodeMode = remaining >= 8 && std::string_view(argv[first]) == "--unicode-preview";
    if ((!previewMode && !textMode && !loginMode && !unicodeMode && (remaining != 0 || blend || options.size || options.opacity))
        || ((textMode || loginMode || unicodeMode) && (blend || options.size || options.opacity))) {
        std::fputs("Usage: hacker-elite [--smoke-test] [--blend] [--scale WIDTH HEIGHT] [--alpha OPACITY]\n"
                   "                    [--preview windows-linux|macos DIRECTORY MEMBER]\n"
                   "       hacker-elite [--smoke-test] --text-preview windows-linux|macos DIRECTORY POINTS HEX_BYTES\n"
                   "       hacker-elite [--smoke-test] --login-preview windows-linux|macos DIRECTORY TEXT_FILE\n"
                   "       hacker-elite [--smoke-test] --unicode-preview ICU_DATA_FILE FONT_FILE POINTS BASE LANGUAGE WIDTH_PIXELS UTF8_FILE [--fallback FONT_FILE]...\n", stderr);
        return 2;
    }

    std::optional<HackerElite::Image> preview;
    std::optional<HackerElite::Font> previewFont;
    std::string previewText;
    std::unique_ptr<HackerElite::LoginAssets> loginAssets;
    HackerElite::LoginPreviewText loginText;
    std::unique_ptr<HackerElite::UnicodePreview> unicode;
    if (unicodeMode) unicode = std::make_unique<HackerElite::UnicodePreview>(argc, argv, first);
    if (previewMode || textMode || loginMode) {
        HackerElite::Resources resources;
        const auto variant = std::string_view(argv[first + 1]) == "macos"
            ? HackerElite::ResourceVariant::MacOS : HackerElite::ResourceVariant::WindowsLinux;
        const std::string_view directory(argv[first + 2]);
        resources.load(std::filesystem::path(std::u8string(directory.begin(), directory.end())), variant);
        if (previewMode) {
            preview = HackerElite::decodeTiff(resources.read(argv[first + 3]), argv[first + 3]);
            options.apply(*preview);
        } else if (textMode) {
            const auto points = HackerElite::parseFontNumber(argv[first + 3], 10);
            previewText = HackerElite::decodeLegacyHex(argv[first + 4]);
            previewFont.emplace(resources.read("fonts/dungeon.ttf"), points);
        } else {
            loginText = readLoginText(argv[first + 3]);
            loginAssets = std::make_unique<HackerElite::LoginAssets>(resources);
        }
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
    std::optional<HackerElite::TextRenderer> textRenderer;
    std::optional<HackerElite::LoginPreview> loginPreview;
    if (preview || previewFont || loginAssets || unicode) {
        if (!SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX))
            return fail("Set preview canvas");
        if (preview) {
            texture.emplace(*renderer, *preview);
            preview.reset();
        } else if (previewFont) {
            textRenderer.emplace(*renderer, *previewFont);
        } else if (loginAssets) {
            loginPreview.emplace(*renderer, *loginAssets);
        } else {
            textRenderer.emplace(*renderer, unicode->fonts);
        }
    }

    bool closeRequested = false;
    bool running = true;
    while (running) {
        if (loginPreview) {
            loginPreview->draw(loginText);
        } else {
            if (!SDL_SetRenderDrawColor(renderer.get(), 12, 18, 28, 255)
                || !SDL_RenderClear(renderer.get()))
                return fail("Clear frame");
            if (texture)
                texture->draw(0, 0, blend ? HackerElite::ImageDrawMode::Blend : HackerElite::ImageDrawMode::Opaque);
            if (unicode) {
                const SDL_Rect clip{20, 20, unicode->width, 728};
                if (!SDL_SetRenderClipRect(renderer.get(), &clip)) return fail("Set Unicode preview clip");
                int baseline = 20 + unicode->ascent;
                for (const auto &line : unicode->lines) {
                    if (baseline - unicode->ascent >= 748) break;
                    textRenderer->drawShaped(line.runs, 20, baseline, {255, 255, 255});
                    baseline += unicode->lineHeight;
                }
                if (!SDL_SetRenderClipRect(renderer.get(), nullptr)) return fail("Reset Unicode preview clip");
            } else if (textRenderer)
                textRenderer->drawLegacy(previewText, 20, 40, {255, 255, 255});
        }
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
