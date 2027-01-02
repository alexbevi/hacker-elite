// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <map>
#ifndef _WIN32
#include <csignal>
#include <sys/resource.h>
#endif
namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files result;
    for (const auto &e : fs::directory_iterator(root))
        if (e.is_regular_file())
            result[e.path().filename()] = {Detail::readFile(e.path(), 4 * 1024 * 1024), e.last_write_time()};
    return result;
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
#ifndef _WIN32
class WriteLimit {
public:
    WriteLimit() {
        require(getrlimit(RLIMIT_FSIZE, &old) == 0, "Cannot read write limit");
        signal = std::signal(SIGXFSZ, SIG_IGN);
        auto next = old;
        next.rlim_cur = 512;
        require(setrlimit(RLIMIT_FSIZE, &next) == 0, "Cannot set write limit");
    }
    WriteLimit(const WriteLimit &) = delete;
    WriteLimit &operator=(const WriteLimit &) = delete;
    ~WriteLimit() {
        setrlimit(RLIMIT_FSIZE, &old);
        std::signal(SIGXFSZ, signal);
    }

private:
    rlimit old{};
    using Signal = void (*)(int);
    Signal signal;
};
#endif
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite checked exit", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto id = SDL_GetWindowID(window.get());
    unsigned serial = 0;
    const auto sharedData = [&](std::string_view overlay = {}) {
        const auto directory = root / ("exit-active-" + std::to_string(++serial));
        fs::create_directory(directory);
        std::vector<std::string> args{"test",     "--login",    "macos",         utf8(root),   utf8(data),
                                      utf8(base), "--profiles", utf8(directory), "--fallback", utf8(font)};
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (!overlay.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / overlay}, &shared->data));
        return std::pair{std::move(shared), directory};
    };
    const auto put = [&](const CatalogLoginData &shared, bool booted = true, unsigned speed = 0) {
        OnboardingProfile profile{{"Agent", "exit-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create exit fixture");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(*shared.content, profile, loadSessionMask(*shared.content, *shared.resources, true), SessionRandom(12345));
        state.bootComplete = booted;
        state.speed = speed;
        state.account.balance = 7890;
        state.links.pop_back();
        state.draft = {"test@uplink.net", "Retained", "Exit draft", {}};
        shared.sessions->save(state, *shared.content);
        return profile;
    };
    const auto open = [&](Frontend &frontend) {
        require(frontend.login()->input.replace("userid_name", "Agent"), "Cannot select exit fixture");
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.windowID = id;
        e.key.key = SDLK_RETURN;
        frontend.event(e, 1000);
    };
    const auto key = [&](Frontend &frontend, SDL_EventType type = SDL_EVENT_KEY_DOWN, bool repeat = false,
                         SDL_WindowID target = 0, SDL_Keycode code = SDLK_F12) {
        SDL_Event e{};
        e.type = type;
        e.key.windowID = target ? target : id;
        e.key.key = code;
        e.key.repeat = repeat;
        frontend.event(e, 2000);
    };
    const auto quit = [&](Frontend &frontend, SDL_EventType type = SDL_EVENT_QUIT, SDL_WindowID target = 0) {
        SDL_Event e{};
        e.type = type;
        e.window.windowID = target ? target : id;
        frontend.event(e, 2000);
    };
    const auto click = [&](Frontend &frontend, const std::shared_ptr<Button> &control, std::uint32_t now) {
        require(bool(control), "Missing logoff fixture control");
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.windowID = id;
        event.button.button = SDL_BUTTON_LEFT;
        const auto &bounds = control->bounds;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), bounds.x + 1.f, bounds.y + 1.f,
                                            &event.button.x, &event.button.y));
        frontend.event(event, now);
    };
    for (const bool valid : {true, false}) {
        auto [shared, directory] = sharedData(valid ? "logoff-form" : "logoff-invalid");
        const auto profile = put(*shared, true, 1);
        Frontend frontend(*window, *renderer, *shared, 0);
        open(frontend);
        auto *desktop = frontend.desktop();
        require(desktop && frontend.session(), "No desktop before logoff");
        const auto before = snapshot(directory);
        const auto state = encodeSessionRecord(*frontend.session(), *shared->content);
        const auto generation = frontend.session()->generation;
        click(frontend, desktop->buttons().get("hud_mainmenu"), 2000);
        if (valid) {
            require(frontend.menu() && frontend.menu()->form.operation() == "credits" &&
                        !frontend.desktop() && !frontend.login() && !frontend.session(),
                    "Logoff did not publish the selected form");
            const auto saved = shared->sessions->load(profile, *shared->content);
            require(saved && saved->state.generation == generation + 1,
                    "Logoff to the selected form did not publish the save");
            click(frontend, frontend.menu()->buttons.get("makers_exit"), 2001);
            require(frontend.login() && !frontend.menu(), "Logoff form could not return to Login");
        } else {
            require(frontend.desktop() == desktop && !frontend.menu() && !frontend.login() && frontend.session() &&
                        encodeSessionRecord(*frontend.session(), *shared->content) == state &&
                        snapshot(directory) == before && desktop->messages().visible(),
                    "Invalid logoff destination changed the live session or saved state");
        }
    }
    for (const auto trigger : {SDL_EVENT_QUIT, SDL_EVENT_WINDOW_CLOSE_REQUESTED, SDL_EVENT_KEY_DOWN}) {
        auto [shared, directory] = sharedData();
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto before = snapshot(directory);
        if (trigger == SDL_EVENT_KEY_DOWN)
            key(frontend);
        else
            quit(frontend, trigger);
        require(frontend.closeRequested() && !frontend.session() && snapshot(directory) == before,
                "No-session quit wrote state or did not close");
    }
    for (const auto trigger : {SDL_EVENT_QUIT, SDL_EVENT_WINDOW_CLOSE_REQUESTED, SDL_EVENT_KEY_DOWN}) {
        auto [shared, directory] = sharedData();
        const auto profile = put(*shared);
        std::weak_ptr<Button> control;
        {
            Frontend frontend(*window, *renderer, *shared, 0);
            open(frontend);
            require(frontend.desktop() != nullptr, "No desktop before exit");
            const auto initial = snapshot(directory);
            key(frontend, SDL_EVENT_KEY_UP);
            key(frontend, SDL_EVENT_KEY_DOWN, true);
            key(frontend, SDL_EVENT_KEY_DOWN, false, id + 1);
            quit(frontend, SDL_EVENT_WINDOW_CLOSE_REQUESTED, id + 1);
            require(!frontend.closeRequested() && snapshot(directory) == initial,
                    "Release/repeat/foreign window caused a save or quit");
            auto expected = *frontend.session();
            expected.generation++;
            auto &messages = frontend.desktop()->messages();
            messages.show(
                shared->content->catalogs().lookup("en", "hacker-elite:login.retire.title"),
                shared->content->catalogs().lookup("en", "hacker-elite:ui.retirement.unavailable.body"), 1001);
            control = frontend.desktop()->buttons().get("hud_mainmenu");
            if (trigger == SDL_EVENT_KEY_DOWN)
                key(frontend);
            else
                quit(frontend, trigger);
            require(frontend.closeRequested() && frontend.desktop() && !control.expired() &&
                        encodeSessionRecord(*frontend.session(), *shared->content) ==
                            encodeSessionRecord(expected, *shared->content),
                    "Quit lost live state or failed to save before accepting close");
            auto saved = shared->sessions->load(profile, *shared->content);
            require(saved && encodeSessionRecord(saved->state, *shared->content) ==
                                 encodeSessionRecord(expected, *shared->content),
                    "Exit saved the wrong world or generation");
            const auto once = snapshot(directory);
            quit(frontend);
            key(frontend);
            frontend.requestClose(3000);
            frontend.update(1000000);
            require(snapshot(directory) == once, "Accepted close allowed another save or update");
        }
        require(control.expired(), "Closed frontend retained live control ownership");
    }
    {
        auto [shared, directory] = sharedData("exit-key-f8");
        const auto profile = put(*shared);
        Frontend frontend(*window, *renderer, *shared, 0);
        open(frontend);
        require(frontend.desktop() != nullptr, "Replacement shortcut fixture did not reach Desktop");
        const auto before = snapshot(directory);
        key(frontend);
        key(frontend, SDL_EVENT_KEY_UP, false, id, SDLK_F8);
        key(frontend, SDL_EVENT_KEY_DOWN, true, id, SDLK_F8);
        key(frontend, SDL_EVENT_KEY_DOWN, false, id + 1, SDLK_F8);
        require(!frontend.closeRequested() && !frontend.failed() && snapshot(directory) == before,
                "Replacement shortcut accepted F12, a release, a repeat or input from another window");
        key(frontend, SDL_EVENT_KEY_DOWN, false, id, SDLK_F8);
        const auto saved = shared->sessions->load(profile, *shared->content);
        require(frontend.closeRequested() && !frontend.failed() && saved && saved->state.generation == 2,
                "Replacement F8 did not save the session before closing");
    }
    {
        auto [shared, directory] = sharedData("exit-held-invalid");
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto before = snapshot(directory);
        key(frontend, SDL_EVENT_KEY_DOWN, true, id, SDLK_F8);
        require(!frontend.closeRequested() && frontend.failed() && snapshot(directory) == before,
                "A script accepted close from a held key");
        quit(frontend);
        require(frontend.closeRequested() && snapshot(directory) == before,
                "Rejected held-key policy broke platform close");
    }
    for (const std::string_view overlay : {"", "save-retained-draft", "reject-unsafe-exit"}) {
        auto [shared, directory] = sharedData(overlay);
        const auto profile = put(*shared);
        Frontend frontend(*window, *renderer, *shared, 0);
        open(frontend);
        require(frontend.desktop() != nullptr, "Exit plan fixture did not reach Desktop");
        auto &desktop = *frontend.desktop();
        desktop.messages().close();
        desktop.buttons().activate("hud_sendmail");
        frontend.update(1001);
        auto field = desktop.buttons().get("sendmail_body box");
        require(bool(field), "Exit plan fixture did not open the draft editor");
        desktop.buttons().highlight(field);
        SDL_Event typed{};
        typed.type = SDL_EVENT_TEXT_INPUT;
        typed.text.windowID = id;
        typed.text.text = " changed";
        frontend.event(typed, 1002);
        const auto draft = desktop.quicksaveSnapshot().draft.body;
        require(draft != "Exit draft" && frontend.session()->draft.body == "Exit draft",
                "Exit plan fixture did not create an unpublished editor draft");

        const auto before = snapshot(directory);
        quit(frontend);
        if (overlay == "reject-unsafe-exit") {
            require(!frontend.closeRequested() && frontend.desktop() == &desktop && frontend.failed()
                        && snapshot(directory) == before && frontend.session()->generation == 1
                        && desktop.messages().visible() && desktop.quicksaveSnapshot().draft.body == draft,
                    "Invalid exit plan closed, saved or discarded the session");
            continue;
        }
        const auto saved = shared->sessions->load(profile, *shared->content);
        require(frontend.closeRequested() && saved && saved->state.generation == 2
                    && saved->state.draft.body == (overlay.empty() ? draft : "Exit draft"),
                "Selected exit plan did not control draft capture before saving");
    }
    for (const auto trigger : {SDL_EVENT_QUIT, SDL_EVENT_KEY_DOWN}) {
        auto [shared, directory] = sharedData();
        put(*shared);
        Frontend frontend(*window, *renderer, *shared, 0);
        open(frontend);
        const auto before = snapshot(directory);
        const auto state = encodeSessionRecord(*frontend.session(), *shared->content);
        auto &messages = frontend.desktop()->messages();
        messages.show(shared->content->catalogs().lookup("en", "hacker-elite:login.retire.title"),
                      shared->content->catalogs().lookup("en", "hacker-elite:ui.retirement.unavailable.body"),
                      1001);
        const auto title = frontend.desktop()->buttons().get("msgbox_title");
        fs::create_directory(directory / "Agent.state1");
        if (trigger == SDL_EVENT_KEY_DOWN)
            key(frontend);
        else
            quit(frontend);
        require(!frontend.closeRequested() && frontend.desktop() && frontend.failed() &&
                    snapshot(directory) == before &&
                    encodeSessionRecord(*frontend.session(), *shared->content) == state &&
                    frontend.desktop()->buttons().get("msgbox_title") == title,
                "Failed quit discarded state, replaced an unrelated modal or damaged files");
        fs::remove(directory / "Agent.state1");
        messages.close();
        frontend.update(3000);
        frontend.update(10000);
        require(messages.visible() && messages.text().find("quit request was canceled") != std::string_view::npos &&
                    snapshot(directory) == before && !frontend.closeRequested(),
                "Rejected quit did not show feedback or retried automatically");
        messages.close();
        frontend.update(11000);
        require(!frontend.closeRequested() && snapshot(directory) == before,
                "Closing failure feedback silently retried quit");
        quit(frontend);
        require(frontend.closeRequested() && frontend.session()->generation == 2,
                "A new explicit quit could not retry");
    }
#ifndef _WIN32
    {
        auto [shared, directory] = sharedData();
        put(*shared);
        Frontend frontend(*window, *renderer, *shared, 0);
        open(frontend);
        const auto before = snapshot(directory);
        {
            const WriteLimit limit;
            quit(frontend);
        }
        require(!frontend.closeRequested() && frontend.desktop() && frontend.session()->generation == 1 &&
                    snapshot(directory) == before,
                "Partial exit write closed or damaged the session");
        quit(frontend, SDL_EVENT_WINDOW_CLOSE_REQUESTED);
        require(frontend.closeRequested() && frontend.session()->generation == 2,
                "Partial exit write could not retry through window close");
    }
#endif
    {
        auto [shared, directory] = sharedData();
        const auto profile = put(*shared, false);
        Frontend frontend(*window, *renderer, *shared, 0);
        open(frontend);
        require(frontend.boot() != nullptr, "Expected unfinished boot");
        auto expected = *frontend.session();
        expected.generation++;
        key(frontend);
        require(frontend.closeRequested() && frontend.boot() && !frontend.session()->bootComplete &&
                    encodeSessionRecord(shared->sessions->load(profile, *shared->content)->state, *shared->content) ==
                        encodeSessionRecord(expected, *shared->content),
                "F12 lost or completed the unfinished boot session");
    }
    {
        auto [shared, directory] = sharedData();
        put(*shared);
        const auto before = snapshot(directory);
        const auto image = root / "graphics/worldmapsmall_defcon.tif", parked = root / "parked-exit-map.tif";
        fs::rename(image, parked);
        Frontend frontend(*window, *renderer, *shared, 0);
        open(frontend);
        require(frontend.login() && !frontend.session(), "Missing desktop published state");
        quit(frontend);
        require(frontend.closeRequested() && snapshot(directory) == before,
                "Quit published or saved an unpublished restore candidate");
        fs::rename(parked, image);
    }
    {
        auto [shared, directory] = sharedData();
        const auto profile = put(*shared);
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        auto &state = *session.state();
        state.route = {"127.0.0.1", state.links[0]};
        state.connected = true;
        state.savedRoute = state.route;
        auto expected = state;
        expected.generation++;
        const auto revision = session.revision();
        session.save(*shared->sessions, *shared->content);
        require(session.revision() == revision &&
                    encodeSessionRecord(shared->sessions->load(profile, *shared->content)->state, *shared->content) ==
                        encodeSessionRecord(expected, *shared->content),
                "Save-before-exit used logoff disconnection semantics");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "Checked F12/quit/window close, retained failure/retry, boot and unpublished-state contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            return 2;
        const auto path = [](const char *x) {
            std::string_view s(x);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
