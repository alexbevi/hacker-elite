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
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected rejection");
}
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files files;
    for (const auto &e : fs::directory_iterator(root))
        if (e.is_regular_file())
            files[e.path().filename()] = {Detail::readFile(e.path(), 4 * 1024 * 1024), e.last_write_time()};
    return files;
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
        SDL_CreateWindow("Hacker Elite autosave", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    unsigned serial = 0;
    const auto sharedData = [&](std::string_view variant = {}) {
        const auto profiles = root / ("autosave-active-" + std::to_string(++serial));
        fs::create_directory(profiles);
        std::vector<std::string> args{"test",     "--login",    "macos",        utf8(root),   utf8(data),
                                      utf8(base), "--profiles", utf8(profiles), "--fallback", utf8(font)};
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        std::vector<fs::path> packs{base, root / "handoff", root / "connection-skip"};
        if (!variant.empty())
            packs.push_back(root / ("autosave-" + std::string(variant)));
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        return std::pair{std::move(shared), profiles};
    };
    const auto put = [&](const CatalogLoginData &shared, bool booted = true) {
        OnboardingProfile profile{{"Agent", "autosave-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create autosave profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(*shared.content, profile, loadSessionMask(*shared.resources, true), SessionRandom(12345));
        state.bootComplete = booted;
        state.speed = 0;
        state.account.balance = 4567;
        state.draft = {"test@uplink.net", "Retained", "Draft", -1};
        shared.sessions->save(state, *shared.content);
        return profile;
    };
    const auto open = [&](Frontend &frontend, std::uint32_t now = 1000) {
        const auto started = static_cast<std::uint32_t>(SDL_GetTicks());
        require(frontend.login()->input.replace("userid_name", "Agent"), "Cannot select saved agent");
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.windowID = SDL_GetWindowID(window.get());
        e.key.key = SDLK_RETURN;
        frontend.event(e, now);
        return now + static_cast<std::uint32_t>(SDL_GetTicks() - started);
    };
    {
        auto [shared, profiles] = sharedData();
        SessionAutosave timer(*shared->content);
        require(!timer.due(999999), "Unpublished autosave ran");
        timer.start(1999);
        timer.start(50000);
        require(!timer.due(1998) && !timer.due(61999) && timer.due(62000),
                "Autosave lost strict whole-second phase or rebased twice");
        timer.attempted(64250);
        require(!timer.due(124999) && timer.due(125000),
                "Attempt completion did not consume I/O time or failed-write interval");
        SessionAutosave wrapped(*shared->content);
        const std::uint32_t at = UINT32_MAX - 500;
        wrapped.start(at);
        require(!wrapped.due(at + 60000) && wrapped.due(at + 60205), "Autosave tick wrap lost whole-second phase");
        auto token = std::make_shared<std::atomic_bool>(false);
        SessionAutosave canceled(*shared->content, token);
        canceled.start(0);
        token->store(true);
        rejects([&] { canceled.due(61000); });
        require(!canceled.running() && !canceled.due(100000), "Canceled autosave survived or retried");
    }
    {
        auto [shared, profiles] = sharedData("retained");
        SessionAutosave timer(*shared->content);
        timer.start(0);
        require(!timer.due(0) && timer.due(0), "Selected autosave locals were not retained");
    }
    for (const auto variant : {"wrong", "error", "budget"}) {
        auto [shared, profiles] = sharedData(variant);
        SessionAutosave timer(*shared->content);
        timer.start(0);
        rejects([&] { timer.due(61000); });
        require(!timer.running() && !timer.due(100000), "Failed autosave rule retried or fell back");
    }
    for (const auto variant : {"module", "feature"}) {
        auto [shared, profiles] = sharedData(variant);
        rejects([&] { SessionAutosave timer(*shared->content); });
        const auto profile = put(*shared);
        const auto files = snapshot(profiles);
        Frontend frontend(*window, *renderer, *shared, 0);
        open(frontend);
        require(frontend.login() && !frontend.session() && snapshot(profiles) == files,
                "Invalid autosave provider published a session");
    }
    {
        auto [shared, profiles] = sharedData();
        const auto profile = put(*shared);
        auto expected = shared->sessions->load(profile, *shared->content)->state;
        Files once;
        {
            Frontend frontend(*window, *renderer, *shared, 0);
            const auto entered = open(frontend);
            require(frontend.desktop() != nullptr, "No restored desktop");
            const auto before = snapshot(profiles);
            frontend.update(entered + 59000);
            require(snapshot(profiles) == before && !frontend.animating() && frontend.waitTimeout(60000) == 16 &&
                        frontend.waitTimeout(60550) == 16,
                    "Paused scheduler lost audio wake or saved early");
            frontend.update(entered + 62000);
            expected.generation++;
            require(encodeSessionRecord(*frontend.session(), *shared->content) ==
                        encodeSessionRecord(expected, *shared->content),
                    "Autosave changed world fields instead of generation only");
            require(shared->sessions->load(profile, *shared->content)->state.generation == 2,
                    "Paused autosave was not published");
            const auto saved = snapshot(profiles);
            frontend.update(entered + 120000);
            require(snapshot(profiles) == saved, "Autosave repeated before its interval");
            frontend.update(entered + 125000);
            require(frontend.session()->generation == 3, "Late update did not save once");
            once = snapshot(profiles);
            frontend.update(entered + 125001);
            require(snapshot(profiles) == once, "Autosave caught up multiple intervals");
        }
        Frontend restarted(*window, *renderer, *shared, 0);
        const auto resumed = open(restarted, 200000);
        restarted.update(resumed + 59000);
        require(snapshot(profiles) == once, "Restored autosave reused an old transient boundary");
        restarted.update(resumed + 62000);
        require(restarted.session()->generation == 4, "Restored autosave did not restart its interval");
    }
    {
        auto [shared, profiles] = sharedData();
        const auto profile = put(*shared);
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto entered = open(frontend);
        auto &messages = frontend.desktop()->messages();
        messages.show(shared->content->catalogs().lookup("en", "org.hackerelite.base:login.retire.title"),
                      shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.retirement.unavailable.body"),
                      entered);
        const auto title = frontend.desktop()->buttons().get("msgbox_title");
        const auto before = snapshot(profiles);
        const auto model = encodeSessionRecord(*frontend.session(), *shared->content);
        fs::create_directory(profiles / "Agent.state1");
        const auto due = entered + 62000;
        frontend.update(due);
        require(frontend.desktop()->buttons().get("msgbox_title") == title && snapshot(profiles) == before &&
                    encodeSessionRecord(*frontend.session(), *shared->content) == model,
                "Failed autosave replaced a modal, damaged files or changed live state");
        fs::remove(profiles / "Agent.state1");
        messages.close();
        frontend.update(due + 1);
        require(messages.visible() && frontend.session()->generation == 1,
                "Autosave failure was hidden or retried each frame");
        frontend.update(due + 10000);
        require(messages.text().find("Automatic save failed") != std::string_view::npos,
                "Wrong automatic-save failure feedback");
        messages.close();
        frontend.update(due + 59000);
        require(snapshot(profiles) == before, "Failed autosave did not defer its next attempt");
        frontend.update(due + 63000);
        require(frontend.session()->generation == 2, "Deferred autosave did not retry successfully");
    }
    {
        auto [shared, profiles] = sharedData();
        put(*shared);
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto entered = open(frontend);
        auto &messages = frontend.desktop()->messages();
        messages.show(shared->content->catalogs().lookup("en", "org.hackerelite.base:login.retire.title"),
                      shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.retirement.unavailable.body"),
                      entered);
        fs::create_directory(profiles / "Agent.state1");
        frontend.update(entered + 62000);
        fs::remove(profiles / "Agent.state1");
        frontend.update(entered + 126000);
        require(frontend.session()->generation == 2 && messages.visible(),
                "Successful deferred retry replaced the unrelated modal");
        messages.close();
        frontend.update(entered + 126001);
        require(!messages.visible(), "Successful retry later displayed an obsolete queued save error");
    }
#ifndef _WIN32
    {
        auto [shared, profiles] = sharedData();
        put(*shared);
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto entered = open(frontend);
        const auto before = snapshot(profiles);
        {
            const WriteLimit limit;
            frontend.update(entered + 62000);
        }
        require(frontend.session()->generation == 1 && snapshot(profiles) == before &&
                    frontend.desktop()->messages().visible(),
                "Partial autosave damaged its selected record or hid failure");
        frontend.desktop()->messages().close();
        frontend.update(entered + 126000);
        require(frontend.session()->generation == 2, "Partial autosave could not retry");
    }
#endif
    for (const auto variant : {"off", "fast", "error"}) {
        auto [shared, profiles] = sharedData(variant);
        put(*shared);
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto entered = open(frontend);
        const auto before = snapshot(profiles);
        frontend.update(entered + (std::string_view(variant) == "fast" ? 4000 : 100000));
        if (std::string_view(variant) == "fast")
            require(frontend.session()->generation == 2, "Custom interval was replaced by native policy");
        else {
            require(snapshot(profiles) == before && frontend.session()->generation == 1,
                    "Custom suppression/failure fell back to a default save");
            if (std::string_view(variant) == "error") {
                require(frontend.failed() && frontend.desktop()->messages().visible(),
                        "Provider failure was not visible");
                frontend.desktop()->messages().close();
                frontend.update(entered + 200000);
                require(!frontend.desktop()->messages().visible() && frontend.waitTimeout(entered + 200001) == 16 &&
                            snapshot(profiles) == before,
                        "Failed autosave provider retried or fell back; audio wake lost");
            }
        }
    }
    {
        auto [shared, profiles] = sharedData();
        const auto profile = put(*shared, false);
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto entered = open(frontend);
        require(frontend.boot() && !frontend.session()->bootComplete, "Unfinished fixture skipped boot");
        frontend.update(entered + 62000);
        require(frontend.boot() && frontend.session()->generation == 2 && !frontend.session()->bootComplete,
                "Autosave incorrectly required completed boot");
    }
    {
        auto [shared, profiles] = sharedData();
        const auto profile = put(*shared, false);
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        session.startAutosave(1000);
        const auto revision = session.revision();
        auto completion = session.prepareCompletion(*shared->content);
        session.save(*shared->sessions, *shared->content);
        require(session.revision() == revision && session.state()->generation == 2,
                "In-session save retired live ownership");
        session.complete(completion, *shared->sessions, *shared->content);
        require(session.state()->bootComplete && session.state()->generation == 3,
                "Autosave generation invalidated a retained boot completion");
        session.reset();
        require(!session.autosaveRunning() && !session.autosaveDue(999999), "Reset retained autosave work");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "Autosave timing, checked writes, paused wake, retry, provider and lifetime contracts passed\n";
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
