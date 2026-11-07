// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_set.h"
#include "profiles/onboarding_identity.h"
#include "ui/login_actions.h"
#include "ui/login_controls.h"
#include "ui/login_input.h"
#include "ui/login_loading.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
template<class F> void rejects(F action, std::string_view expected) {
    try { action(); } catch (const std::exception &error) {
        if (std::string_view(error.what()).find(expected) != std::string_view::npos) return;
        throw;
    }
    throw std::runtime_error("Expected load feedback failure");
}
void run(const fs::path &root, const IcuData &data, const fs::path &base, const fs::path &fallback) {
    Resources resources; resources.load(root, ResourceVariant::MacOS);
    LoginAssets assets(resources, {Detail::readFile(fallback, Detail::maxResourceBytes)});
    const auto defaults = ContentSet::load({base}, &data);
    const CatalogLogin scene(data, defaults.catalogs(), "en", assets.fonts);
    LoginControls controls(data, assets.fonts, defaults.catalogs(), "en", scene);
    auto &buttons = controls.buttons; auto &messages = controls.messages;
    const auto name = buttons.get("userid_name"), code = buttons.get("userid_code");
    const auto active = root / "active"; fs::create_directory(active);
    const OnboardingProfiles profiles(active);
    const auto put = [&](const char *fixture, const char *suffix = ".usr") {
        fs::copy_file(root / "records" / (std::string(fixture) + ".bin"), active / (std::string("Agent") + suffix), fs::copy_options::overwrite_existing);
    };
    const auto reveal = [&] { messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 100000); };
    const SdlLifetime sdl; check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite profile loading", 1024, 768, 0), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    LoginInput input(*window, *renderer, data, assets.fonts, buttons, messages, defaults.catalogs(), assets.theme, "en", true);
    CatalogLoginPreview view(*renderer, assets, scene); MessageBoxView dialogView(*renderer, assets.fonts, assets.theme);
    const auto draw = [&] { reveal(); view.draw(&buttons); input.draw(SDL_GetTicks() / 1000); dialogView.draw(messages); check(SDL_RenderPresent(renderer.get())); };
    {
        LoginActions actions(data, defaults.catalogs(), "en", buttons, messages);
        LoginLoading loading(defaults.catalogs(), captureOnboardingIdentity(defaults), "en", buttons, messages, &profiles);
        put("selected"); name->caption = "Agent"; code->caption = std::string(1, '\xff');
        SDL_Event key{}; key.type = SDL_EVENT_KEY_DOWN; key.key.windowID = SDL_GetWindowID(window.get()); key.key.key = SDLK_RETURN;
        check(SDL_PushEvent(&key)); bool delivered = false;
        while (SDL_PollEvent(&key)) if (key.type == SDL_EVENT_KEY_DOWN) { input.event(key); delivered = true; }
        require(delivered, "Queued Return did not reach login input");
        auto request = actions.takeRequest(); require(request && request->destination == LoginDestination::Load, "Proceed did not publish Load");
        name->caption = "Later";
        loading.load(request->username, 0); reveal();
        require(loading.takeResult()->succeeded() && !loading.takeResult() && !loading.takeError(), "Owned Name was lost or Code affected decoding");
        require(name->caption == "Later" && code->caption == std::string(1, '\xff'), "Loading altered fields");
        require(messages.text() == "This profile needs an explicit legacy conversion before it can be resumed. Saved files are unchanged.", "Selected stage was accepted as restored or misrouted");
        code->caption = "private input"; messages.close();
        struct Case { const char *fixture; OnboardingError error; const char *body; };
        for (const auto &item : {
            Case{"opaque", OnboardingError::UnsupportedFormat, "This profile format is not supported."},
            Case{"corrupt", OnboardingError::Checksum, "The agent profile or its completion record is damaged or inconsistent."},
            Case{"version", OnboardingError::Version, "This profile was created with an unsupported version."},
            Case{"fields", OnboardingError::InvalidFields, "The agent profile or its completion record is damaged or inconsistent."},
            Case{"short", OnboardingError::InvalidSize, "The agent profile or its completion record is damaged or inconsistent."},
            Case{"compression", OnboardingError::InvalidCompression, "The agent profile or its completion record is damaged or inconsistent."}
        }) {
            put(item.fixture); const auto before = Detail::readFile(active / "Agent.usr", 1024);
            loading.load("Agent", 0); reveal(); const auto result = loading.takeResult();
            require(result && result->error == item.error && messages.text() == item.body && !loading.takeError(), "Record error was hidden or mapped to the wrong feedback");
            require(Detail::readFile(active / "Agent.usr", 1024) == before && name->caption == "Later" && code->caption == "private input", "Rejected load changed data/fields");
            draw();
        }
        put("selected"); put("mismatch", ".tmp"); loading.load("Agent", 0); reveal();
        auto result = loading.takeResult();
        require(result && result->error == OnboardingError::CompletionMismatch && result->part == OnboardingPart::Completion, "Bad completion fell back to the primary");
        put("corrupt", ".tmp"); loading.load("Agent", 0); result = loading.takeResult();
        require(result && result->error == OnboardingError::Checksum && result->part == OnboardingPart::Completion, "Corrupt companion was ignored");
        fs::remove(active / "Agent.tmp"); loading.load("", 0); reveal();
        require(loading.takeResult()->error == OnboardingError::InvalidName && messages.text() == "This agent name cannot be used to open a profile.", "Empty Name bypassed explicit validation");
        fs::remove(active / "Agent.usr"); loading.load("Agent", 0); reveal();
        require(loading.takeResult()->error == OnboardingError::Io && messages.text() == "The agent profile or completion record could not be read.", "Missing profile was cached or treated as a VM failure");
        put("connected"); loading.load("Agent", 0); reveal();
        require(loading.takeResult()->succeeded() && messages.text() == "This profile needs an explicit legacy conversion before it can be resumed. Saved files are unchanged." && !loading.takeError(), "Retry did not freshly decode the connected stage");
        loading.cancel(); require(!messages.visible(), "Cancellation retained its own feedback");
        loading.load("Agent", 0); require(!loading.takeResult() && !messages.visible(), "Cancelled consumer performed a new read");
    }
    {
        LoginLoading missing(defaults.catalogs(), captureOnboardingIdentity(defaults), "en", buttons, messages, nullptr);
        missing.load("Agent", 0); reveal();
        require(!missing.takeResult() && messages.text() == "Choose a profile directory before loading an agent.", "Missing selection inferred a directory");
        messages.close();
        const auto title = defaults.catalogs().lookup("en", "org.hackerelite.base:login.retire.title");
        const auto body = defaults.catalogs().lookup("en", "org.hackerelite.base:ui.retirement.unavailable.body");
        require(messages.show(title, body, 0), "Could not open unrelated box"); const auto prior = buttons.get("msgbox_title");
        missing.load("Agent", 0); require(!missing.takeError() && buttons.get("msgbox_title") == prior, "Load feedback replaced an unrelated dialog");
        missing.cancel(); require(messages.visible(), "Cancellation closed another owner's dialog"); messages.close();
        const OnboardingProfiles absent(root / "absent"); LoginLoading badRoot(defaults.catalogs(), captureOnboardingIdentity(defaults), "en", buttons, messages, &absent);
        badRoot.load("Agent", 0); require(badRoot.takeResult()->error == OnboardingError::Io && !fs::exists(root / "absent"), "Reader created a missing directory");
    }
    for (const auto variant : {"translation", "missing-glyph"}) {
        const auto content = ContentSet::load({base, root / variant}, &data);
        require(content.sha256() == defaults.sha256(), "Catalog contribution changed gameplay identity");
        LoginLoading loading(content.catalogs(), captureOnboardingIdentity(content), "fr", buttons, messages, &profiles);
        loading.load("Agent", 0); reveal(); require(loading.takeResult()->succeeded(), "Translation bypassed checked record loading");
        if (std::string_view(variant) == "translation") {
            require(messages.text() == "Premier essai" && !loading.takeError(), "Translated load feedback was bypassed"); draw();
            loading.load("Agent", 0); reveal();
            require(messages.text() == "Premier essai" && !loading.takeError(), "Repeat read could not replace its own translated box"); draw();
        } else {
            require(loading.takeError().has_value() && messages.text() == "Check the enabled content packs, then restart the game.", "Preparation error lost fixed feedback");
            messages.close(); loading.load("Agent", 0);
            require(!loading.takeResult() && !messages.visible(), "Failed feedback owner continued reading files");
        }
    }
    const auto missingCatalogs = CatalogSet::load({root / "missing-catalogs"}, &data);
    rejects([&] { LoginLoading rejected(missingCatalogs, captureOnboardingIdentity(defaults), "en", buttons, messages, &profiles); }, "no owned namespace");
    for (const auto variant : {"retired-feedback", "retired-restore", "retired-target"})
        rejects([&] { ContentSet::load({base, root / variant}, &data); },
                std::string_view(variant) == "retired-feedback" ? "login-load-feedback-v1" : std::string_view(variant) == "retired-restore" ? "login-restore-v1" : "login.load-feedback");
    {
        LoginLoading loading(defaults.catalogs(), captureOnboardingIdentity(defaults), "en", buttons, messages, &profiles);
        loading.cancel(); loading.load("Agent", 0);
        require(!loading.takeResult() && !loading.takeError() && !messages.visible(), "Cancelled load read files or showed feedback");
    }
    const CatalogLogin pseudo(data, defaults.catalogs(), "en-xa", assets.fonts);
    LoginControls localized(data, assets.fonts, defaults.catalogs(), "en-xa", pseudo);
    LoginLoading pseudoLoad(defaults.catalogs(), captureOnboardingIdentity(defaults), "en-xa", localized.buttons, localized.messages, &profiles);
    pseudoLoad.load("Agent", 0); localized.messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 100000);
    CatalogLoginPreview pseudoView(*renderer, assets, pseudo); pseudoView.draw(&localized.buttons); dialogView.draw(localized.messages); check(SDL_RenderPresent(renderer.get()));
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "C++ load feedback, Code independence, fresh reads, translations and cancellation passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        const auto path = [](const char *v) { const std::string_view s(v); return fs::path(std::u8string(s.begin(), s.end())); };
        const IcuData data(path(argv[2])); run(path(argv[1]), data, path(argv[3]), path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Login loading: " << error.what() << '\n'; return 1; }
}
