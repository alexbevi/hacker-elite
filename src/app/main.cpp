// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/image.h"
#include "resources/resources.h"
#include "ui/image_texture.h"
#include "app/image_options.h"
#include "app/font_options.h"
#include "app/unicode_preview.h"
#include "app/catalog_login_options.h"
#include "ui/text_renderer.h"
#include "ui/login_input.h"
#include "ui/login_exit.h"
#include "ui/login_actions.h"
#include "ui/login_roster.h"
#include "ui/login_retirement.h"
#include "ui/login_loading.h"
#include "ui/tooltip.h"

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
    const bool liveLogin = remaining >= 5 && std::string_view(argv[first]) == "--login";
    const bool loginMode = remaining >= 5 && (std::string_view(argv[first]) == "--login-preview" || liveLogin)
        && (std::string_view(argv[first + 1]) == "windows-linux" || std::string_view(argv[first + 1]) == "macos");
    const bool unicodeMode = remaining >= 8 && std::string_view(argv[first]) == "--unicode-preview";
    if ((!previewMode && !textMode && !loginMode && !unicodeMode && (remaining != 0 || blend || options.size || options.opacity))
        || ((textMode || loginMode || unicodeMode) && (blend || options.size || options.opacity))) {
        std::fputs("Usage: hacker-elite [--smoke-test] [--blend] [--scale WIDTH HEIGHT] [--alpha OPACITY]\n"
                   "                    [--preview windows-linux|macos DIRECTORY MEMBER]\n"
                   "       hacker-elite [--smoke-test] --text-preview windows-linux|macos DIRECTORY POINTS HEX_BYTES\n"
                   "       hacker-elite [--smoke-test] --login-preview windows-linux|macos DIRECTORY ICU_DATA_FILE PACK_DIRECTORY [--locale LOCALE] [--pack DIRECTORY] [--fallback FONT_FILE] [--localized]\n"
                   "       hacker-elite [--smoke-test] --login windows-linux|macos DIRECTORY ICU_DATA_FILE PACK_DIRECTORY [--locale LOCALE] [--pack DIRECTORY] [--fallback FONT_FILE] [--localized] [--profiles ACTIVE_DIRECTORY] [--retired-profiles RETIRED_DIRECTORY]\n"
                   "       hacker-elite [--smoke-test] --unicode-preview ICU_DATA_FILE FONT_FILE POINTS BASE LANGUAGE WIDTH_PIXELS UTF8_FILE [--fallback FONT_FILE]...\n", stderr);
        return 2;
    }

    std::optional<HackerElite::Image> preview;
    std::optional<HackerElite::Font> previewFont;
    std::string previewText;
    std::unique_ptr<HackerElite::CatalogLoginData> login;
    if (loginMode) login = HackerElite::loadCatalogLogin(argc, argv, first, liveLogin);
    std::unique_ptr<HackerElite::UnicodePreview> unicode;
    if (unicodeMode) unicode = std::make_unique<HackerElite::UnicodePreview>(argc, argv, first);
    if (previewMode || textMode) {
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
        }
    }

    const SdlLifetime sdl;
    if (liveLogin && !SDL_SetHintWithPriority(SDL_HINT_IME_IMPLEMENTED_UI, "composition", SDL_HINT_OVERRIDE))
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
    std::optional<HackerElite::ImageTexture> texture;
    std::optional<HackerElite::TextRenderer> textRenderer;
    std::optional<HackerElite::CatalogLoginPreview> loginPreview;
    std::optional<HackerElite::MessageBoxView> messageView;
    std::optional<HackerElite::LoginInput> loginInput;
    std::optional<HackerElite::TooltipView> tooltipView;
    std::optional<HackerElite::LoginExit> loginExit;
    std::optional<HackerElite::LoginActions> loginActions;
    std::optional<HackerElite::LoginRoster> loginRoster;
    std::optional<HackerElite::LoginRosterView> rosterView;
    std::optional<HackerElite::LoginRetirement> loginRetirement;
    std::optional<HackerElite::LoginLoading> loginLoading;
    if (preview || previewFont || login || unicode) {
        if (!SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX))
            return fail("Set preview canvas");
        if (preview) {
            texture.emplace(*renderer, *preview);
            preview.reset();
        } else if (previewFont) {
            textRenderer.emplace(*renderer, *previewFont);
        } else if (login) {
            if (liveLogin) {
                login->help = std::make_unique<HackerElite::LoginHelp>(login->data, *login->content, login->locale,
                    login->assets->fonts, static_cast<std::uint32_t>(SDL_GetTicks()), login->localized);
                loginPreview.emplace(*renderer, *login->assets, login->help->scene());
                login->controls = std::make_unique<HackerElite::LoginControls>(login->data, login->assets->fonts,
                    login->content->catalogs(), login->locale, login->help->scene());
                messageView.emplace(*renderer, login->assets->fonts, login->assets->theme);
                tooltipView.emplace(*renderer, login->assets->fonts, login->assets->theme);
                loginInput.emplace(*window, *renderer, login->data, login->assets->fonts, login->controls->buttons, login->controls->messages, login->content->catalogs(),
                    login->assets->theme, login->locale, login->help->scene().referenceEnglish());
                loginExit.emplace(*login->content, login->locale, login->controls->buttons, login->controls->messages);
                loginActions.emplace(login->data, *login->content, login->locale, login->controls->buttons, login->controls->messages);
                loginLoading.emplace(*login->content, login->locale, login->controls->buttons,
                    login->controls->messages, login->onboarding ? &*login->onboarding : nullptr);
                loginRoster.emplace(login->data, login->assets->fonts, *login->content, login->locale,
                    login->controls->buttons, login->controls->messages, *loginInput,
                    login->profiles ? login->profiles->list() : HackerElite::ProfileListing{}, login->help->scene().referenceEnglish());
                rosterView.emplace(*renderer, login->assets->fonts, login->assets->theme);
                loginRetirement.emplace(login->data, *login->content, login->locale, login->controls->buttons,
                    login->controls->messages, *loginRoster, login->profiles ? &*login->profiles : nullptr,
                    login->retirement ? &*login->retirement : nullptr);
            } else loginPreview.emplace(*renderer, *login->assets, *login->scene);
        } else {
            textRenderer.emplace(*renderer, unicode->fonts);
        }
    }

    bool closeRequested = false;
    bool smokeExitSent = false;
    bool smokeRosterSent = false;
    bool exitErrorLogged = false;
    bool navigationFailed = false;
    bool running = true;
    while (running) {
        if (loginPreview) {
            loginPreview->draw(login->controls ? &login->controls->buttons : nullptr, tooltipView ? &*tooltipView : nullptr);
            if (rosterView) rosterView->draw(*loginRoster);
            if (loginInput) loginInput->draw(static_cast<std::int64_t>(std::time(nullptr)));
            if (messageView) messageView->draw(login->controls->messages);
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

        if (smokeTest && !closeRequested && (!login || !login->help || !login->help->active())
            && (!login || !login->controls || !login->controls->messages.animating())
            && (!loginRoster || !loginRoster->animating())) {
            const auto releases = [&](const char *control, int count) {
                const auto &bounds = login->controls->buttons.get(control)->bounds;
                SDL_Event release{}; release.type = SDL_EVENT_MOUSE_BUTTON_UP;
                release.button.windowID = SDL_GetWindowID(window.get()); release.button.button = SDL_BUTTON_LEFT;
                if (!SDL_RenderCoordinatesToWindow(renderer.get(), bounds.x + bounds.w / 2.0f, bounds.y + bounds.h / 2.0f,
                                                   &release.button.x, &release.button.y)) return false;
                for (int i = 0; i < count; ++i) if (!SDL_PushEvent(&release)) return false;
                return true;
            };
            if (loginRoster && !smokeRosterSent && login->controls->buttons.get("username 0")) {
                if (!releases("username 0", 1)) return fail("Queue smoke roster selection");
                smokeRosterSent = true;
            } else if (loginExit && !smokeExitSent) {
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
        const bool animating = (loginInput && loginInput->animating()) || (login && ((login->help && login->help->active())
            || (login->controls && (login->controls->messages.animating() || login->controls->buttons.tooltipAnimating()))));
        bool received = false;
        if (animating) {
            SDL_ClearError();
            received = SDL_WaitEventTimeout(&event, 16);
            if (!received && *SDL_GetError()) return fail("Wait for caption/event");
        } else {
            received = SDL_WaitEvent(&event);
            if (!received) return fail("Wait for event");
        }
        while (received && running) {
            if (event.type == SDL_EVENT_QUIT
                || (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED
                    && event.window.windowID == SDL_GetWindowID(window.get())))
                running = false;
            else if (loginInput) loginInput->event(event);
            if (loginRoster && loginRoster->takeError()) {
                std::fprintf(stderr, "Hacker Elite: Roster unavailable for provider '%s'\n", loginRoster->provider().c_str());
                navigationFailed = true;
            }
            if (loginRetirement) {
                if (loginRetirement->takeError()) {
                    std::fprintf(stderr, "Hacker Elite: Retirement provider '%s' failed\n", loginRetirement->provider().c_str());
                    navigationFailed = true;
                }
                if (const auto result = loginRetirement->takeResult(); result && !result->succeeded()) {
                    std::fprintf(stderr, "Hacker Elite: Retirement storage failed for provider '%s' (stage %u, error %d)\n",
                        loginRetirement->provider().c_str(), static_cast<unsigned>(result->stage), result->error.value());
                    navigationFailed = true;
                }
            }
            if (loginActions) {
                if (auto error = loginActions->takeError()) {
                    std::fprintf(stderr, "Hacker Elite: Login navigation provider '%s' failed\n", error->provider.c_str());
                    navigationFailed = true;
                }
                if (auto request = loginActions->takeRequest()) {
                    const auto now = static_cast<std::uint32_t>(SDL_GetTicks());
                    if (request->destination == HackerElite::LoginDestination::Load) loginLoading->load(request->username, now);
                    else loginActions->reportUnavailable(*request, now);
                }
                if (loginLoading->takeError()) {
                    std::fprintf(stderr, "Hacker Elite: Load feedback provider '%s' failed\n", loginLoading->provider().c_str());
                    navigationFailed = true;
                }
            }
            if (loginExit && loginExit->failed() && !exitErrorLogged) {
                std::fprintf(stderr, "Hacker Elite: %s\n", loginExit->lastError().c_str());
                exitErrorLogged = true;
            }
            if (loginExit && loginExit->closeRequested()) running = false;
            if (running) received = SDL_PollEvent(&event);
        }
        if (login && login->help) {
            if (!running) login->help->cancel();
            else login->help->update(static_cast<std::uint32_t>(SDL_GetTicks()));
        }
        if (running && loginInput) loginInput->updateCaptions(static_cast<std::uint32_t>(SDL_GetTicks()));
        if (login && login->controls) {
            if (!running) login->controls->messages.close();
            else login->controls->messages.update(static_cast<std::uint32_t>(SDL_GetTicks()));
            if (running) login->controls->buttons.updateTooltip(static_cast<std::uint32_t>(SDL_GetTicks()));
        }
    }

    return smokeTest && (navigationFailed || (loginExit && loginExit->failed())) ? 1 : 0;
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
