// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "scripts/program.h"
#include <SDL3/SDL_main.h>
#include <array>
#include <chrono>
#include <future>
#include <iostream>
#include <map>
#include <thread>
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
template <class F> void rejects(F f, std::string_view expected = {}) {
    try {
        f();
    } catch (const std::exception &error) {
        if (std::string_view(error.what()).find(expected) == std::string_view::npos) throw;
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
    const auto sharedData = [&](std::string_view overlay = {}) {
        const auto profiles = root / ("autosave-active-" + std::to_string(++serial));
        fs::create_directory(profiles);
        std::vector<std::string> args{"test",     "--login",    "macos",        utf8(root),   utf8(data),
                                      utf8(base), "--profiles", utf8(profiles), "--fallback", utf8(font)};
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (!overlay.empty())
            shared->content = std::make_unique<const ContentSet>(ContentSet::load({base, root / overlay}, &shared->data));
        return std::pair{std::move(shared), profiles};
    };
    const auto put = [&](const CatalogLoginData &shared, bool booted = true, unsigned speed = 0) {
        OnboardingProfile profile{{"Agent", "autosave-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create autosave profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(*shared.content, profile, loadSessionMask(*shared.content, *shared.resources, true), SessionRandom(12345));
        // These cases exercise save scheduling and publication with a prepared world.
        state.companyWorld.emplace();
        state.population.emplace();
        state.initializedWorld.emplace();
        state.socialSecurity.emplace();
        state.criminal.emplace();
        state.financial.emplace();
        state.bootComplete = booted;
        state.speed = speed;
        state.account.balance = 4567;
        state.draft = {"test@uplink.net", "Retained", "Draft", {}};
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
    const auto collect = [](Frontend &frontend, std::uint32_t now) {
        const auto deadline = SDL_GetTicks() + 20000;
        while (frontend.autosavePending() && SDL_GetTicks() < deadline) {
            SDL_Delay(1);
            frontend.update(now);
        }
        require(!frontend.autosavePending(), "Autosave did not finish");
    };
    {
        const auto [shared, profiles] = sharedData();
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
        token->store(false);
        canceled.start(200000);
        require(!canceled.running() && !canceled.due(300000), "Stopped scheduler restarted after cancellation");
    }
    {
        auto [shared, profiles] = sharedData("autosave-interval-invalid");
        const auto profile = put(*shared);
        const auto saved = snapshot(profiles);
        rejects([&] { (void)prepareSession(*shared->sessions, *shared->content, profile, {}); },
                "Autosave interval exceeds the supported tick range");
        require(snapshot(profiles) == saved, "Rejected interval changed the saved profile");
    }
    for (const std::string variant : {"default", "replacement", "invalid", "cadence"}) {
        auto [shared, profiles] = sharedData(variant == "cadence" ? "" : "autosave-wake-" + variant);
        const auto profile = put(*shared);
        if (variant == "cadence") {
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / "autosave-interval-fast"}, &shared->data));
        }
        std::promise<void> release;
        const auto mayWrite = release.get_future();
        Frontend frontend(*window, *renderer, *shared, 0,
            [&](const SessionStorage &storage, SessionState &captured, const ContentSet &content) {
                require(mayWrite.wait_for(std::chrono::seconds(20)) == std::future_status::ready,
                        "Test did not release the autosave worker");
                return storage.save(captured, content);
            });
        const auto entered = open(frontend);
        require(frontend.desktop(), "Paused autosave wake fixture did not restore Desktop");
        if (variant != "cadence") frontend.update(entered + 59000);
        frontend.audioOutput().stopEffects();

        bool released = false;
        const auto allowWrite = [&] {
            if (released) return;
            release.set_value();
            released = true;
        };
        using enum ScriptKind;
        const auto script = Detail::readFile(root / "autosave_wake.lua", maxScriptSourceBytes);
        ScriptProgram scenario(std::string(script.begin(), script.end()), "autosave_wake.lua", {
            {"pause_speed", {}, Integer, [&](auto) { return std::int64_t(frontend.session()->speed); }},
            {"generation", {}, Integer, [&](auto) { return std::int64_t(frontend.session()->generation); }},
            {"stored_generation", {}, Integer, [&](auto) {
                return std::int64_t(shared->sessions->load(profile, *shared->content).value().state.generation);
            }},
            {"pending", {}, Boolean, [&](auto) { return frontend.autosavePending(); }},
            {"failed", {}, Boolean, [&](auto) { return frontend.failed(); }},
            {"redraw_on_timeout", {}, Boolean, [&](auto) { return frontend.redrawOnTimeout(); }},
            {"take_redraw_request", {}, Boolean, [&](auto) { return frontend.takeRedrawRequest(); }},
            {"wake_delay", {}, Integer, [&](auto) {
                return std::int64_t(frontend.waitTimeout(entered + 62000).value_or(0));
            }},
            {"advance_to", {Integer}, Nil, [&](auto args) -> ScriptValue {
                frontend.update(entered + static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                frontend.audioOutput().stopEffects();
                return {};
            }},
            {"complete_save", {Integer}, Nil, [&](auto args) -> ScriptValue {
                allowWrite();
                collect(frontend, entered + static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                return {};
            }},
        });
        const std::array<ScriptValue, 1> args{variant};
        try {
            scenario.invoke("run", args);
        } catch (...) {
            allowWrite();
            throw;
        }
        allowWrite();
    }
    for (const bool autosaveFirst : {false, true}) {
        auto [shared, profiles] = sharedData(autosaveFirst ? "autosave-first" : "");
        const auto profile = put(*shared, true, 1);
        Frontend frontend(*window, *renderer, *shared, 0);
        frontend.update(1);
        frontend.update(2);
        const auto entered = open(frontend);
        require(frontend.desktop() && frontend.session()->speed == 1, "Running autosave fixture did not restore");
        const auto before = frontend.session()->date;
        frontend.update(entered + 62000);
        require(frontend.session()->date == before + 1 && frontend.autosavePending() && !frontend.failed(),
                "Frontend update lost elapsed time or its autosave attempt");
        collect(frontend, entered + 62000);
        const auto saved = shared->sessions->load(profile, *shared->content);
        require(saved && saved->state.date == (autosaveFirst ? before : before + 1),
                "Autosave did not capture the date selected by the frontend update order");
    }
    {
        auto [shared, profiles] = sharedData();
        const auto profile = put(*shared);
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
            require(!frontend.redrawOnTimeout(), "Idle audio wake requested a paused desktop frame");
            auto expected = *frontend.session();
            frontend.update(entered + 62000);
            require(frontend.autosavePending() && frontend.session()->generation == 1,
                    "Autosave completed on its dispatch update");
            collect(frontend, entered + 62000);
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
            collect(frontend, entered + 125000);
            require(frontend.session()->generation == 3, "Late update did not save once");
            once = snapshot(profiles);
            frontend.update(entered + 125001);
            require(snapshot(profiles) == once, "Autosave caught up multiple intervals");
        }
        std::promise<void> started, release;
        auto workerStarted = started.get_future();
        auto mayWrite = release.get_future();
        const auto mainThread = std::this_thread::get_id();
        Frontend restarted(*window, *renderer, *shared, 0,
            [&](const SessionStorage &storage, SessionState &captured, const ContentSet &content) {
                require(std::this_thread::get_id() != mainThread, "Save ran on the application thread");
                started.set_value();
                require(mayWrite.wait_for(std::chrono::seconds(20)) == std::future_status::ready,
                        "Test did not release the autosave worker");
                require(captured.speed == 0 && captured.generation == 3, "Worker lost its captured state");
                return storage.save(captured, content);
            });
        const auto resumed = open(restarted, 200000);
        restarted.update(resumed + 59000);
        require(snapshot(profiles) == once, "Restored autosave reused an old transient boundary");
        restarted.update(resumed + 62000);
        require(workerStarted.wait_for(std::chrono::seconds(20)) == std::future_status::ready &&
                    restarted.autosavePending() && restarted.session()->generation == 3,
                "Restored autosave did not start a background write at its interval");
        restarted.update(resumed + 124000);
        require(restarted.autosavePending() && snapshot(profiles) == once,
                "Overdue update wrote or collected an autosave still in flight");

        auto resume = restarted.desktop()->buttons().get("msgbox_close");
        require(bool(resume), "Missing restored pause control");
        SDL_Event click{};
        click.button.windowID = SDL_GetWindowID(window.get());
        click.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), resume->bounds.x + 1.f, resume->bounds.y + 1.f,
                                            &click.button.x, &click.button.y));
        click.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        restarted.event(click, resumed + 124001);
        click.type = SDL_EVENT_MOUSE_BUTTON_UP;
        restarted.event(click, resumed + 124001);
        require(restarted.session()->speed == 1, "Input did not update the live state during autosave");
        release.set_value();
        restarted.requestClose(resumed + 124002);
        const auto final = shared->sessions->load(profile, *shared->content);
        require(restarted.closeRequested() && final && final->state.generation == 5 && final->state.speed == 1,
                "Exit did not collect the autosave and publish the newer live state");
    }
    {
        auto [shared, profiles] = sharedData();
        const auto profile = put(*shared);
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto entered = open(frontend);
        auto &messages = frontend.desktop()->messages();
        messages.show(shared->content->catalogs().lookup("en", "hacker-elite:login.retire.title"),
                      shared->content->catalogs().lookup("en", "hacker-elite:ui.retirement.unavailable.body"),
                      entered);
        const auto title = frontend.desktop()->buttons().get("msgbox_title");
        const auto before = snapshot(profiles);
        const auto model = encodeSessionRecord(*frontend.session(), *shared->content);
        fs::create_directory(profiles / "Agent.state1");
        const auto due = entered + 62000;
        frontend.update(due);
        collect(frontend, due);
        require(frontend.desktop()->buttons().get("msgbox_title") == title && snapshot(profiles) == before &&
                    encodeSessionRecord(*frontend.session(), *shared->content) == model,
                "Failed autosave replaced a modal, damaged files or changed live state");
        fs::remove(profiles / "Agent.state1");
        messages.close();
        frontend.update(due + 1);
        require(messages.visible() && frontend.redrawOnTimeout() && frontend.session()->generation == 1,
                "Autosave failure was hidden or retried each frame");
        frontend.update(due + 10000);
        require(messages.text().find("Automatic save failed") != std::string_view::npos,
                "Wrong automatic-save failure feedback");
        require(messages.errorReference().starts_with("HE-"), "Deferred autosave dialog lost the worker's reference");
        std::cout << "Autosave dialog reference=" << messages.errorReference() << '\n';
        messages.close();
        frontend.update(due + 59000);
        require(snapshot(profiles) == before, "Failed autosave did not defer its next attempt");
        frontend.update(due + 63000);
        collect(frontend, due + 63000);
        require(frontend.session()->generation == 2, "Deferred autosave did not retry successfully");
    }
    {
        auto [shared, profiles] = sharedData();
        put(*shared);
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto entered = open(frontend);
        auto &messages = frontend.desktop()->messages();
        messages.show(shared->content->catalogs().lookup("en", "hacker-elite:login.retire.title"),
                      shared->content->catalogs().lookup("en", "hacker-elite:ui.retirement.unavailable.body"),
                      entered);
        fs::create_directory(profiles / "Agent.state1");
        frontend.update(entered + 62000);
        collect(frontend, entered + 62000);
        fs::remove(profiles / "Agent.state1");
        frontend.update(entered + 126000);
        collect(frontend, entered + 126000);
        require(frontend.session()->generation == 2 && messages.visible(),
                "Successful deferred retry replaced the unrelated modal");
        messages.close();
        frontend.update(entered + 126001);
        require(!messages.visible(), "Successful retry later displayed an obsolete queued save error");
    }
    for (const std::string_view overlay : {"", "autosave-feedback-first", "invalid-save-feedback"}) {
        auto [shared, profiles] = sharedData(overlay);
        put(*shared);
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto entered = open(frontend);
        auto &messages = frontend.desktop()->messages();
        const auto &catalogs = shared->content->catalogs();
        messages.show(catalogs.lookup("en", "hacker-elite:login.retire.title"),
                      catalogs.lookup("en", "hacker-elite:ui.retirement.unavailable.body"), entered);
        const auto modal = frontend.desktop()->buttons().get("msgbox_title");
        const auto before = snapshot(profiles);
        fs::create_directory(profiles / "Agent.state1");
        const auto due = entered + 62000;
        frontend.update(due);
        collect(frontend, due);
        frontend.requestClose(due + 1);
        require(!frontend.closeRequested() && snapshot(profiles) == before
                    && frontend.desktop()->buttons().get("msgbox_title") == modal,
                "A pending save error changed the current modal or saved state");
        fs::remove(profiles / "Agent.state1");

        messages.close();
        frontend.update(due + 2);
        if (overlay == "invalid-save-feedback") {
            require(!messages.visible() && frontend.session()->generation == 1,
                    "Rejected save feedback published a modal or changed the session");
            frontend.requestClose(due + 3);
            require(frontend.closeRequested() && frontend.session()->generation == 2,
                    "Rejected save feedback prevented a successful retry");
            continue;
        }

        const bool replacement = !overlay.empty();
        messages.update(due + 2, false);
        require(messages.visible() && messages.text().starts_with(replacement ? "Autosave is pending" : "The quit request"),
                "Selected save feedback did not control notice precedence");
        if (replacement)
            require(frontend.desktop()->buttons().get("msgbox_title")->caption == "Save report",
                    "Selected save feedback title did not use the pack catalog");
        const std::string firstReference(messages.errorReference());
        messages.close();
        frontend.update(due + 3);
        messages.update(due + 3, false);
        require(messages.visible() && messages.text().starts_with(replacement ? "Exit is pending" : "Automatic save failed"),
                "Publishing one save notice discarded the other");
        require(firstReference.starts_with("HE-") && messages.errorReference().starts_with("HE-")
                    && messages.errorReference() != firstReference,
                "Save notices lost their distinct diagnostic references");
        messages.close();
        frontend.update(due + 4);
        require(!messages.visible(), "Published save notices were displayed again");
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
            collect(frontend, entered + 62000);
        }
        require(frontend.session()->generation == 1 && snapshot(profiles) == before &&
                    frontend.desktop()->messages().visible(),
                "Partial autosave damaged its selected record or hid failure");
        frontend.desktop()->messages().close();
        frontend.update(entered + 126000);
        collect(frontend, entered + 126000);
        require(frontend.session()->generation == 2, "Partial autosave could not retry");
    }
#endif
    {
        auto [shared, profiles] = sharedData();
        const auto profile = put(*shared, false);
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto entered = open(frontend);
        require(frontend.boot() && !frontend.session()->bootComplete, "Unfinished fixture skipped boot");
        frontend.update(entered + 62000);
        collect(frontend, entered + 62000);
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
    std::cout << "Autosave timing, checked writes, paused wake, retry and lifetime contracts passed\n";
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
