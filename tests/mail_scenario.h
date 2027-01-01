// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "file_bank_fixture.h"
#include "inspection_scenario.h"
#include "i18n/text_buffer.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>

namespace HackerElite::Test {
namespace fs = std::filesystem;
using Scenario::check;
using Scenario::require;

struct MailScenario {
    SDL_Window *window;
    SDL_Renderer *renderer;
    fs::path root, icu, base, font;
    std::string family;
    InspectionScenario suite;
    unsigned serial = 0;

    std::unique_ptr<CatalogLoginData> load(std::string_view variant = {}, std::string_view development = {}) const {
        using Scenario::utf8;
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(icu),    utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font)};
        if (!development.empty())
            args.insert(args.end(), {"--pack", utf8(root / development), "--dev-pack", utf8(base)});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / (family + "-" + std::string(variant))}, &shared->data));
        return shared;
    }

    void prepare(const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{family + std::to_string(++serial), family + "-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create mail checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        session.state()->bootComplete = true;
        session.state()->speed = 1;
        session.state()->route = {"127.0.0.1"};
        session.state()->connected = false;
        session.state()->validate(*shared.content);
        // Settle the initial world sweep before checking UI-only state changes.
        auto sweep = session.prepareSecurity(SecurityEvent::Update);
        session.commitSecurity(sweep);
    }

    void translated(const std::string &name, const CatalogLoginData &shared, GameSession &session) const {
        const auto catalog = root / (family + "-translation/locales/en.json");
        const auto original = Detail::readFile(catalog, 65536);
        std::ofstream(catalog) << "changed after content load";
        require(ContentSet::load({base}, &shared.data).sha256() == shared.content->sha256(),
                "Translation changed gameplay selection");
        inspect(name, shared, session);
        std::ofstream restored(catalog, std::ios::binary);
        restored.write(reinterpret_cast<const char *>(original.data()), static_cast<std::streamsize>(original.size()));
    }

    void inspect(const std::string &name, const CatalogLoginData &shared, GameSession &session,
                 std::vector<ScriptHostFunction> extra = {}) const {
        using enum ScriptKind;
        using Test::Scenario::text;
        using Test::Scenario::number;
        auto &state = *session.state();
        const auto &draft = state.draft;
        const auto &content = *shared.content;
        const auto record = encodeSessionRecord(state, content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, shared, session, state, 0, Desktop::Entry::Restored);
        desktop.start(0);
        std::vector<ScriptHostFunction> bindings{
            {"editable", {String}, Boolean, [&](auto a) { return desktop.buttons().editable(text(a[0])); }},
            {"above", {String, String}, Boolean, [&](auto a) {
                const auto controls = desktop.buttons().drawing();
                const auto id = [](const auto &entry) { return entry.button->id(); };
                const auto front = std::ranges::find(controls, text(a[0]), id);
                const auto back = std::ranges::find(controls, text(a[1]), id);
                return front != controls.end() && back != controls.end() && back < front;
            }},
            {"focus", {}, String, [&](auto) {
                auto focused = desktop.buttons().highlighted();
                return focused ? focused->id() : std::string{};
            }},
            {"input_active", {}, Boolean, [&](auto) { return SDL_TextInputActive(window); }},
            {"validate", {String}, Nil, [&](auto a) -> ScriptValue {
                TextBuffer valid(shared.data, text(a[0]));
                return {};
            }},
            {"store", {}, Nil, [&](auto) -> ScriptValue {
                desktop.storeState();
                return {};
            }},
            {"set_speed", {Integer}, Nil, [&](auto a) -> ScriptValue {
                state.speed = number(a[0]);
                return {};
            }},
            {"saved", {String}, String, [&](auto a) {
                const auto &key = text(a[0]);
                if (key == "to") return draft.to;
                if (key == "subject") return draft.subject;
                if (key == "body") return draft.body;
                if (key == "file") return draft.attachment ? draft.attachment->title : std::string{};
                throw std::runtime_error("Unknown draft field");
            }},
            {"claim_count", {}, Integer, [&](auto) { return std::int64_t(draft.claims.size()); }},
            {"claim", {Integer}, String, [&](auto a) {
                require(draft.claims.size() == 1 && draft.claims.front().mission == number(a[0]), "Unexpected claim");
                return draft.claims.front().description;
            }},
            {"message_count", {}, Integer, [&](auto) { return std::int64_t(state.messages.size()); }},
            {"message", {String}, String, [&](auto a) {
                const auto &message = state.messages.at(0);
                const auto &key = text(a[0]);
                if (key == "sender") return message.sender;
                if (key == "subject") return formatSessionText(content, shared.locale, message.subject);
                if (key == "from") return formatSessionText(content, shared.locale, message.from);
                throw std::runtime_error("Unknown mail field");
            }},
            {"unchanged", {}, Boolean, [&](auto) { return encodeSessionRecord(state, content) == record; }},
            {"roundtrip", {}, Boolean, [&](auto) {
                return decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content).draft == draft;
            }},
        };
        bindings.insert(bindings.end(), extra.begin(), extra.end());
        suite(name, desktop, shared, 0, std::move(bindings));
        require(snapshot(root / "active") == files, "Composer wrote profile storage");
        if (auto error = desktop.takeError()) throw std::runtime_error(*error);
    }

private:
    using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
    static Files snapshot(const fs::path &root) {
        Files files;
        for (const auto &entry : fs::recursive_directory_iterator(root))
            if (entry.is_regular_file())
                files[entry.path().lexically_relative(root)] = {Detail::readFile(entry.path(), 4 * 1024 * 1024),
                                                                entry.last_write_time()};
        return files;
    }
};

inline int runMailScenarios(int argc, char **argv, std::string family, std::string script,
                            void (*run)(MailScenario &)) try {
    if (argc != 5) throw std::runtime_error("Expected ROOT ICU BASE FONT");
    const auto path = [&](int i) {
        const std::string value = argv[i];
        return fs::path(std::u8string(value.begin(), value.end()));
    };
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Mail", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    MailScenario fixture{window.get(), renderer.get(), path(1), path(2), path(3), path(4), family,
                         InspectionScenario(*renderer, *window, path(1), script)};
    run(fixture);
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "\nRenderer: " << SDL_GetRendererName(renderer.get())
              << "\nMail " << family << " contracts passed\n";
    return 0;
} catch (const std::exception &why) {
    std::cerr << family << ": " << why.what() << '\n';
    return 1;
}
} // namespace HackerElite::Test
