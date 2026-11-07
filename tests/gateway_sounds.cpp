// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "initial_loading_fixture.h"
#include "gateway_connection_fixture.h"
#include <SDL3/SDL_main.h>
#include <atomic>
#include <iostream>
#ifndef _WIN32
#include <csignal>
#include <sys/resource.h>
#endif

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
std::string utf8(const fs::path &path) {
    const auto s = path.u8string();
    return {s.begin(), s.end()};
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
#ifndef _WIN32
class WriteLimit {
public:
    WriteLimit() {
        require(getrlimit(RLIMIT_FSIZE, &_previous) == 0, "Cannot read write limit");
        _signal = std::signal(SIGXFSZ, SIG_IGN);
        auto limit = _previous;
        limit.rlim_cur = 512;
        if (setrlimit(RLIMIT_FSIZE, &limit) != 0) {
            std::signal(SIGXFSZ, _signal);
            throw std::runtime_error("Cannot set write limit");
        }
    }
    WriteLimit(const WriteLimit &) = delete;
    WriteLimit &operator=(const WriteLimit &) = delete;
    ~WriteLimit() {
        setrlimit(RLIMIT_FSIZE, &_previous);
        std::signal(SIGXFSZ, _signal);
    }

private:
    rlimit _previous{};
    using Signal = void (*)(int);
    Signal _signal;
};
#endif
void cue(std::vector<SoundCommand> commands, std::string_view name = {}) {
    require(commands.size() == (name.empty() ? 0U : 1U), "Wrong gateway/boot cue count");
    if (!name.empty()) {
        const auto &play = std::get<PlaySound>(commands.front());
        require(play.resource == "sounds/" + std::string(name) + ".wav" && play.gain == 0.25f,
                "Native gateway/boot cue or gain changed");
    }
}
void rules(CatalogLoginData &shared, const fs::path &root, const fs::path &base) {
    const auto connection = [&](const ContentSet &content, ScriptCancellation token = {}) {
        return std::make_unique<LoadingSequence>(shared.data, content, "en", shared.assets->fonts, false, 0, token,
                                                 shared.resources.get(), shared.resourceVariant,
                                                 LoadingSequenceKind::Gateway);
    };
    const auto boot = [&](const ContentSet &content, ScriptCancellation token = {}) {
        return std::make_unique<GatewayBoot>(shared.data, content, "en", shared.assets->fonts, false, 0, token);
    };
    {
        auto screen = connection(*shared.content);
        auto caches = screen->takeSoundCommands();
        require(caches.size() == 11, "Gateway preload count changed");
        for (std::size_t i = 0; i < caches.size(); ++i) {
            const auto name = i == 0 ? "newmailreverse" : i == 1 ? "newmail" : std::to_string(i - 1);
            require(std::get<CacheSound>(caches[i]).resource == "sounds/" + name + ".wav", "Gateway preloads changed");
        }
        const auto advance = [&](std::uint32_t now, std::string_view sound = {}) {
            screen->update(now);
            require(!screen->takeError(), "Default gateway rule failed");
            cue(screen->takeSoundCommands(), sound);
        };
        advance(800);
        advance(801);
        advance(1401);
        advance(1402, "newmailreverse");
        advance(1902);
        advance(2402);
        advance(2403, "newmail");
        advance(2903);
        advance(3403);
        advance(3404, "1");
        advance(3513);
        advance(3514, "2");
        advance(3624, "7");
        advance(3734, "1");
        advance(3843);
        advance(3844);
        advance(7344);
        advance(7345);
        require(screen->takeGatewayCompletionRequest(), "Silent gateway completion missing");
    }
    for (const bool exact640 : {false, true}) {
        auto screen = connection(*shared.content);
        screen->takeSoundCommands();
        screen->update(801);
        screen->update(1402);
        cue(screen->takeSoundCommands(), "newmailreverse");
        screen->update(exact640 ? 1777 : 1502);
        screen->update(2403);
        cue(screen->takeSoundCommands(), exact640 ? "" : "newmailreverse");
        screen->update(2903);
        screen->update(3404);
        cue(screen->takeSoundCommands(), exact640 ? "" : "newmail");
    }
    {
        auto screen = boot(*shared.content);
        const auto caches = screen->takeSoundCommands();
        require(caches.size() == 1 && std::get<CacheSound>(caches.front()).resource == "sounds/done.wav",
                "Boot preload changed");
        // Publication shifts timers without running Lua or consuming audio.
        screen->rebaseClock(1000);
        for (auto now : {1100U, 1101U, 6101U, 6202U, 6702U}) {
            screen->update(now);
            cue(screen->takeSoundCommands());
        }
        std::uint32_t now = 6703;
        for (unsigned row = 0; row < 14; ++row, now += 251) {
            screen->update(now);
            require(screen->buttons.get("syscheckUOS_" + std::to_string(row)) != nullptr,
                    "Cue preceded its published row");
            cue(screen->takeSoundCommands(), "done");
            screen->update(now + 250);
            cue(screen->takeSoundCommands());
        }
        screen->update(now);
        cue(screen->takeSoundCommands());
        require(!screen->takeCompletionRequest(), "Boot skipped final silent wait");
        screen->update(now + 251);
        cue(screen->takeSoundCommands());
        require(screen->takeCompletionRequest(), "Boot completion missing");
        screen->update(now + 100000);
        cue(screen->takeSoundCommands());
    }
    const auto replacements = [&](auto make, std::string_view context) {
        const auto selected = [&](std::string_view name) {
            return ContentSet::load({base, root / (std::string(context) + "-sound-" + std::string(name))},
                                    &shared.data);
        };
        for (const auto *name : {"error", "traversal", "integer", "nan", "overflow", "result", "missing-feature"}) {
            auto content = selected(name);
            auto screen = make(content, ScriptCancellation{});
            require(screen->takeError().has_value() && screen->takeSoundCommands().empty(),
                    "Rejected replacement leaked sound or fell back to default");
        }
        for (const auto *name : {"custom", "silent"}) {
            auto content = selected(name);
            auto screen = make(content, ScriptCancellation{});
            const auto commands = screen->takeSoundCommands();
            require(!screen->takeError() && commands.size() == (std::string_view(name) == "custom" ? 2U : 0U),
                    "Custom or silent replacement called default sounds");
            if (!commands.empty())
                require(std::get<PlaySound>(commands[1]).gain == 0.5f, "Custom gain was replaced");
        }
        {
            auto content = selected("module");
            bool rejected = false;
            try {
                make(content, ScriptCancellation{});
            } catch (const std::exception &) {
                rejected = true;
            }
            require(rejected, "Module evaluation called a sound host");
        }
        {
            auto content = selected("later-error");
            auto screen = make(content, ScriptCancellation{});
            screen->update(2);
            require(screen->takeError().has_value() && screen->takeSoundCommands().empty(),
                    "Later failure retained undrained sounds");
        }
        {
            auto content = selected("pending");
            auto screen = make(content, ScriptCancellation{});
            for (unsigned time = 2; time <= 8; time += 2) {
                screen->update(time);
                require(!screen->takeError(), "Pending sound queue rejected before capacity");
            }
            screen->update(10);
            require(screen->takeError().has_value() && screen->takeSoundCommands().empty(), "Unbounded pending queue");
        }
        for (const bool external : {false, true}) {
            auto content = selected("custom");
            auto token = std::make_shared<std::atomic_bool>(false);
            auto screen = make(content, token);
            if (external)
                token->store(true);
            else
                screen->cancel();
            require(screen->takeSoundCommands().empty(), "Cancelled owner retained sound commands");
        }
    };
    replacements(boot, "boot");
    for (const bool commit : {false, true}) {
        auto screen = connection(*shared.content);
        if (commit)
            screen->commitCompletion();
        else
            screen->reportCompletionFailure("org.hackerelite.base:gateway.completion.failed", 1);
        screen->update(100000);
        require(screen->takeSoundCommands().empty(), "Connection completion/retry retained an undrained cue");
    }
    std::cout << "Default gateway/digit/silent acknowledgement and fourteen boot cues, boot custom grants, rollback, "
                 "queue bounds and cancellation passed\n";
}
void frontend(SDL_Window &window, SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
              const fs::path &base) {
    unsigned serial = 0;
    const auto sharedData = [&](std::string_view context, std::string_view variant) {
        const auto profiles = root / ("sounds-active-" + std::to_string(++serial));
        fs::create_directory(profiles);
        std::vector<std::string> args{"test",     "--login",  "macos",      utf8(root),
                                      utf8(data), utf8(base), "--profiles", utf8(profiles)};
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        std::vector<fs::path> packs{base};
        if (!variant.empty())
            packs.push_back(root / (std::string(context) + "-sound-" + std::string(variant)));
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        return std::pair{std::move(shared), profiles};
    };
    const auto click = [&](Frontend &f, const ButtonManager &buttons, std::string_view id, std::uint32_t now) {
        const auto b = buttons.get(id);
        require(bool(b), "Missing gateway sound-flow control");
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.windowID = SDL_GetWindowID(&window);
        event.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(&renderer, b->bounds.x + 1.f, b->bounds.y + 1.f, &event.button.x,
                                            &event.button.y));
        f.event(event, now);
    };
    const auto navigate = [&](Frontend &f, CatalogLoginData &shared) {
        f.audioOutput().pause();
        f.audioOutput().loadEffect("spare", shared.resources->read("sounds/custom.wav"));
        click(f, f.login()->controls.buttons, "newgame",Test::initialTime(Test::onboardingTime(100)));
        Test::finishInitialLoading(f,Test::initialTime(Test::onboardingTime(100)));
        click(f, f.about()->buttons, "publicserver_ok", Test::onboardingTime(102));
        f.update(Test::onboardingTime(1102));
        click(f, f.publicMenu()->buttons, "publicserver_option1", Test::onboardingTime(1103));
        click(f, f.membership()->buttons, "publicserver_continue", Test::onboardingTime(1104));
        auto input = f.registration()->input();
        require(input->replace("registration_name", "Agent") && input->replace("registration_password", "sound-key") &&
                    input->replace("registration_password2", "sound-key"),
                "Cannot register sound fixture");
        click(f, f.registration()->buttons, "registration_done", Test::onboardingTime(1105));
        click(f, f.gateway()->buttons, "nearestgateway_location 0", Test::onboardingTime(1106));
        f.audioOutput().stopEffects();
    };
    const auto voices = [&](Frontend &f, unsigned count) {
        unsigned free = 0;
        while (f.audioOutput().playEffect("spare", 0))
            ++free;
        require(free == effectVoiceCount - count, "Frontend lost or replayed a gateway/boot cue");
        f.audioOutput().stopEffects();
    };
    {
        auto [shared, profiles] = sharedData("connection", {});
        Frontend f(window, renderer, *shared, Test::initialTime(Test::onboardingTime(0)));
        navigate(f, *shared);
        click(f, f.explanation()->buttons, "gateway_done", 1107);
        require(f.connection() && f.audioOutput().hasEffect("sounds/newmailreverse.wav"), "Gateway preloads undrained");
        voices(f, 0);
        const auto start = 100000U;
        f.update(start);
        voices(f, 0);
        f.update(start + 601);
        voices(f, 1);
        f.update(start + 1101);
        voices(f, 0);
        f.update(start + 1602);
        voices(f, 1);
        f.update(start + 2102);
        voices(f, 0);
        for (unsigned digit = 0; digit < 4; ++digit) {
            f.update(start + 2603 + digit * 110);
            voices(f, 1);
        }
        f.update(start + 3043);
        voices(f, 0);
        require(!f.connection()->buttons.get("dialler.bg"), "Gateway acknowledgement did not run");
        f.update(start + 6544);
        voices(f, 0);
        require(f.boot() && f.session(), "Gateway audio prevented boot handoff");
        f.update(start + 7000);
        require(f.audioOutput().hasEffect("sounds/done.wav"), "Published boot preload was not serviced");
    }
    {
        auto [shared, profiles] = sharedData("connection", {});
        Frontend f(window, renderer, *shared, Test::initialTime(Test::onboardingTime(0)));
        navigate(f, *shared);
        click(f, f.explanation()->buttons, "gateway_done", 1107);
        f.connection()->takeSoundCommands();
        f.connection()->update(1908);
        f.connection()->update(2509);
        click(f, f.connection()->buttons, "onboarding_return", 2510);
        require(f.login(), "Connection Return failed");
        voices(f, 0);
    }
    {
        auto [shared, profiles] = sharedData("boot", "complete");
        Frontend f(window, renderer, *shared, Test::initialTime(Test::onboardingTime(0)));
        navigate(f, *shared);
        // POSIX rejects the actual first write after boot preparation. Windows
        // uses an occupied slot to check rejection before destination preparation.
#ifndef _WIN32
        require(shared->onboarding->complete(*f.onboardingProfile()).succeeded(),
                "Cannot prepare connected checkpoint");
        {
            const WriteLimit limit;
            click(f, f.explanation()->buttons, "gateway_done", Test::onboardingTime(1107));
            Test::finishGatewayConnection(f,Test::onboardingTime(1107),[&] { f.audioOutput().stopEffects(); });
        }
#else
        fs::create_directory(profiles / "Agent.state0");
        click(f, f.explanation()->buttons, "gateway_done", Test::onboardingTime(1107));
        Test::finishGatewayConnection(f,Test::onboardingTime(1107),[&] { f.audioOutput().stopEffects(); });
#endif
        require(f.connection() && !f.session() && !f.boot(), "Blocked publication installed boot");
        voices(f, 0);
        fs::remove(profiles / "Agent.state0");
        f.connection()->messages.close();
        click(f, f.connection()->buttons, "gateway_retry", 2000);
        require(f.boot() && f.session() && !f.session()->bootComplete, "Publication retry lost prepared state");
        voices(f, 0);
        // Block the completion slot. Accepted start audio drains once, despite save retry.
        fs::create_directory(profiles / "Agent.state1");
        f.update(2100);
        require(f.boot() && !f.desktop() && f.boot()->messages.visible(), "Blocked completion discarded boot");
        voices(f, 1);
        f.update(50000);
        voices(f, 0);
        fs::remove(profiles / "Agent.state1");
        click(f, f.boot()->buttons, "msgbox_yes", 50001);
        require(f.desktop() && f.session()->bootComplete, "Completion retry did not enter desktop");
        voices(f, 2);
        f.desktop()->messages().close();
        click(f, f.desktop()->buttons(), "hud_mainmenu", 50002);
        require(f.login() && !f.session(), "Completed sound flow did not log off");
        require(f.login()->input.replace("userid_name", "Agent") && f.login()->input.replace("userid_code", "ignored"),
                "Cannot select completed sound flow");
        SDL_Event enter{};
        enter.type = SDL_EVENT_KEY_DOWN;
        enter.key.windowID = SDL_GetWindowID(&window);
        enter.key.key = SDLK_RETURN;
        f.event(enter, 50003);
        require(f.desktop() && !f.boot() && f.session()->bootComplete, "Completed restoration replayed boot");
        voices(f, 2);
    }
    {
        auto [shared, profiles] = sharedData("boot", "custom");
        Frontend f(window, renderer, *shared, Test::initialTime(Test::onboardingTime(0)));
        navigate(f, *shared);
        click(f, f.explanation()->buttons, "gateway_done", Test::onboardingTime(1107));
        Test::finishGatewayConnection(f,Test::onboardingTime(1107),[&] { f.audioOutput().stopEffects(); });
        require(f.boot(), "Custom boot did not publish");
        // Return is dispatched before the prepared cue's first service pass.
        click(f, f.boot()->buttons, "onboarding_return", 1108);
        require(f.login(), "Boot Return failed");
        voices(f, 0);
    }
    std::cout
        << "Frontend gateway cues, publication silence, save retry without replay and Return cancellation passed\n";
}
void run(const fs::path &root, const fs::path &data, const fs::path &base) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Gateway sounds", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    std::vector<std::string> args{"test",     "--login",  "macos",      utf8(root),
                                  utf8(data), utf8(base), "--profiles", utf8(root / "active")};
    std::vector<char *> argv;
    for (auto &arg : args)
        argv.push_back(arg.data());
    auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
    rules(*shared, root, base);
    shared.reset();
    frontend(*window, *renderer, root, data, base);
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
