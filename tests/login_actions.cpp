// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_set.h"
#include "ui/login_controls.h"
#include "ui/login_actions.h"
#include "ui/login_input.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <iostream>

namespace {
using namespace HackerElite;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
LoginRequest take(LoginActions &actions) {
    auto request = actions.takeRequest();
    require(request.has_value(), "Expected a committed login request");
    return std::move(*request);
}
template<class F> void rejects(F action, std::string_view expected) {
    try { action(); } catch (const std::exception &error) {
        if (std::string_view(error.what()).find(expected) != std::string_view::npos) return;
        throw;
    }
    throw std::runtime_error("Expected action failure");
}
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
void run(const std::filesystem::path &root, const IcuData &data, const std::filesystem::path &base,
         const std::filesystem::path &fallback) {
    Resources resources; resources.load(root, ResourceVariant::MacOS);
    LoginAssets assets(resources, {Detail::readFile(fallback, Detail::maxResourceBytes)});
    const auto defaults = ContentSet::load({base}, &data);
    const CatalogLogin scene(data, defaults.catalogs(), "en", assets.fonts);
    LoginControls controls(data, assets.fonts, defaults.catalogs(), "en", scene); auto &buttons = controls.buttons;
    auto name = buttons.get("userid_name"), code = buttons.get("userid_code");
    {
        LoginActions actions(data, defaults.catalogs(), "en", buttons, controls.messages);
        name->caption = "A\u0301gent"; code->caption = std::string(1, '\xff');
        buttons.activate("userid_proceed"); name->caption = "later";
        auto request = actions.takeRequest();
        require(request && request->destination == LoginDestination::Load && request->username == "A\u0301gent", "Proceed did not own its Name snapshot or read Code");
        require(!actions.takeRequest() && !actions.takeError(), "Taking did not clear the request/error slot");
        name->caption = ""; buttons.activate("userid_proceed");
        require(take(actions).username.empty(), "Default Proceed rejected an empty Name");
        name->caption = std::string(300, 'x'); buttons.activate("userid_proceed");
        require(take(actions).username == name->caption, "Name was silently truncated to the native fixed buffer");
        for (const auto id : {"options", "options_text"}) {
            buttons.requestTooltip("keep", 0); buttons.activate(id); request = actions.takeRequest();
            require(request && request->destination == LoginDestination::Options && request->username.empty() && buttons.tooltip() == "keep", "Options changed Name/tooltip or lost a binding");
        }
        for (const auto id : {"newgame", "newgame_text"}) {
            buttons.requestTooltip("clear me", 0); buttons.activate(id); request = actions.takeRequest();
            require(request && request->destination == LoginDestination::NewUser && request->username.empty() && buttons.tooltip().empty(), "New User did not clear tooltip/share its label action");
        }
        buttons.activate("userid_proceed"); buttons.activate("options");
        require(take(actions).destination == LoginDestination::Options, "New navigation did not replace the single pending slot");
        buttons.activate("userid_proceed"); actions.cancel(); buttons.activate("newgame");
        require(!actions.takeRequest(), "Cancellation preserved/published navigation");
    }
    buttons.activate("options");
    auto old = std::make_unique<LoginActions>(data, defaults.catalogs(), "en", buttons, controls.messages);
    const auto missingCatalogs = CatalogSet::load({root / "missing-catalogs"}, &data);
    rejects([&] { LoginActions invalid(data, missingCatalogs, "en", buttons, controls.messages); }, "no owned namespace");
    buttons.activate("options");
    require(take(*old).destination == LoginDestination::Options, "Failed catalog preparation replaced existing callbacks");
    LoginActions current(data, defaults.catalogs(), "en", buttons, controls.messages); old.reset();
    buttons.activate("options"); require(current.takeRequest().has_value(), "Old teardown removed newer callbacks"); current.cancel();
    for (const auto &[invalid, diagnostic] : std::vector<std::pair<std::string, std::string>>{
        {std::string("a\0b", 3), "NUL"}, {std::string(1, '\xff'), "UTF-8"}}) {
        LoginActions actions(data, defaults.catalogs(), "en", buttons, controls.messages);
        buttons.activate("options"); name->caption = invalid;
        buttons.activate("userid_proceed");
        const auto error = actions.takeError();
        require(error && error->destination == LoginDestination::Load && error->detail.find(diagnostic) != std::string::npos
                && controls.messages.visible(), "Invalid Name lost its validation feedback");
        require(take(actions).destination == LoginDestination::Options && !actions.takeError(), "Invalid Name replaced an accepted request or repeated its error");
        controls.messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 10000);
        require(controls.messages.text() == defaults.catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body").message.text,
                "Validation diagnostic reached visible text");
        controls.messages.close(); name->caption = "Agent";
        buttons.activate("userid_proceed");
        require(!actions.takeRequest() && !actions.takeError() && !controls.messages.visible(), "Failed Proceed reactivated");
        name->caption = invalid;
        buttons.activate("newgame");
        require(take(actions).destination == LoginDestination::NewUser, "New User read invalid Name or was disabled by Proceed");
    }
    for (const auto directory : {"retired-feature", "retired-proceed", "retired-new-user", "retired-options"})
        rejects([&] { ContentSet::load({base, root / directory}, &data); },
                directory == std::string_view("retired-feature") ? "login-navigation-v1" : "org.hackerelite.base:login.");
    const SdlLifetime sdl; check(SDL_Init(SDL_INIT_VIDEO));
    name->caption.clear(); code->caption.clear();
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite login actions", 1024, 768, 0), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    LoginInput input(*window, *renderer, data, assets.fonts, buttons, controls.messages, defaults.catalogs(), assets.theme, "en", true);
    LoginActions actions(data, defaults.catalogs(), "en", buttons, controls.messages);
    const auto bounds = buttons.get("options")->bounds;
    SDL_Event release{}; release.type = SDL_EVENT_MOUSE_BUTTON_UP;
    release.button.windowID = SDL_GetWindowID(window.get()); release.button.button = SDL_BUTTON_LEFT;
    check(SDL_RenderCoordinatesToWindow(renderer.get(), bounds.x + bounds.w / 2.0f, bounds.y + bounds.h / 2.0f,
                                       &release.button.x, &release.button.y));
    check(SDL_PushEvent(&release)); bool delivered = false;
    while (SDL_PollEvent(&release)) if (release.type == SDL_EVENT_MOUSE_BUTTON_UP) { input.event(release); delivered = true; }
    require(delivered && take(actions).destination == LoginDestination::Options, "Queued SDL release bypassed C++ Options");
    require(input.replace("userid_name", ""), "Could not clear Name");
    SDL_Event key{}; key.type = SDL_EVENT_KEY_DOWN; key.key.windowID = SDL_GetWindowID(window.get()); key.key.key = SDLK_RETURN;
    const auto enter = [&] {
        check(SDL_PushEvent(&key)); bool delivered = false; SDL_Event queued{};
        while (SDL_PollEvent(&queued)) if (queued.type == SDL_EVENT_KEY_DOWN) { input.event(queued); delivered = true; }
        require(delivered, "Queued Return did not reach the input owner");
    };
    actions.reportUnavailable({LoginDestination::Options, ""}, 0);
    enter(); auto empty = actions.takeRequest();
    require(empty && empty->destination == LoginDestination::Load && empty->username.empty() && controls.messages.visible(),
            "Return was blocked by a message box or rejected empty Name");
    require(input.replace("userid_name", "Agent"), "Could not replace Name");
    enter(); auto request = actions.takeRequest();
    require(request && request->username == "Agent", "Return changed the Name snapshot");
    controls.messages.close();
    rejects([&] { actions.reportUnavailable(*request, 0); }, "profile loading consumer");
    actions.reportUnavailable({LoginDestination::Options, ""}, static_cast<std::uint32_t>(SDL_GetTicks()));
    controls.messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 10000);
    require(controls.messages.text() == "Options are not implemented yet.", "Missing destination was reported as successful navigation");
    CatalogLoginPreview view(*renderer, assets, scene); MessageBoxView messages(*renderer, assets.fonts, assets.theme);
    view.draw(&buttons); input.draw(SDL_GetTicks() / 1000); messages.draw(controls.messages); check(SDL_RenderPresent(renderer.get()));
    controls.messages.close();
    // Authored temporary feedback must also fit the localized rendering path.
    const CatalogLogin fallbackScene(data, defaults.catalogs(), "fr", assets.fonts);
    LoginControls localized(data, assets.fonts, defaults.catalogs(), "fr", fallbackScene);
    LoginActions fallbackActions(data, defaults.catalogs(), "fr", localized.buttons, localized.messages);
    CatalogLoginPreview fallbackView(*renderer, assets, fallbackScene);
    for (const auto destination : {LoginDestination::Options}) {
        fallbackActions.reportUnavailable({destination, ""}, static_cast<std::uint32_t>(SDL_GetTicks()));
        localized.messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 10000);
        fallbackView.draw(&localized.buttons); messages.draw(localized.messages); check(SDL_RenderPresent(renderer.get())); localized.messages.close();
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "C++ navigation, owned Name, validation, Return, cancellation and unavailable feedback passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        const auto path = [](const char *v) { const std::string_view s(v); return std::filesystem::path(std::u8string(s.begin(), s.end())); };
        const IcuData data(path(argv[2])); run(path(argv[1]), data, path(argv[3]), path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Login actions: " << error.what() << '\n'; return 1; }
}
