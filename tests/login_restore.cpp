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
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
struct SdlLifetime {
    ~SdlLifetime() { SDL_Quit(); }
};
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files result;
    for (const auto &entry : fs::directory_iterator(root)) {
        require(entry.is_regular_file(), "Unexpected staging or slot directory");
        result[entry.path().filename()] = {Detail::readFile(entry.path(), 4 * 1024 * 1024), entry.last_write_time()};
    }
    return result;
}
#ifndef _WIN32
class WriteLimit {
public:
    WriteLimit() {
        require(getrlimit(RLIMIT_FSIZE, &_previous) == 0, "Cannot read file-size limit");
        _signal = std::signal(SIGXFSZ, SIG_IGN);
        auto limit = _previous;
        limit.rlim_cur = 512;
        if (setrlimit(RLIMIT_FSIZE, &limit) != 0) {
            std::signal(SIGXFSZ, _signal);
            throw std::runtime_error("Cannot set file-size limit");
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
    using SignalHandler = void (*)(int);
    SignalHandler _signal;
};
#endif
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &fallback) {
    const SdlLifetime sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite login restoration", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en", bool badBoot = false,
                                std::string_view navigation = {}) {
        std::vector<std::string> args{"test",       "--login",      "macos",      utf8(root),
                                      utf8(data),   utf8(base),     "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(fallback), "--locale",   locale};
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        std::vector<fs::path> packs{base, root / "handoff", root / "connection-skip"};
        if (!variant.empty())
            packs.push_back(root / ("restore-" + std::string(variant)));
        if (badBoot)
            packs.push_back(root / "boot-fixtures/bad-start");
        if (!navigation.empty())
            packs.push_back(root / ("restore-desktop-" + std::string(navigation)));
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        return shared;
    };
    const auto put = [&](const CatalogLoginData &shared, std::string name, bool connected = false, bool session = false,
                         bool booted = false) {
        OnboardingProfile profile{{std::move(name), "restore-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded(), "Could not create compatible checkpoint");
        if (connected) {
            require(shared.onboarding->complete(profile).succeeded(), "Could not complete checkpoint");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        if (session) {
            auto state =
                createSession(*shared.content, profile, loadSessionMask(*shared.resources, true), SessionRandom(12345));
            state.age = 123;
            state.account.balance = 4567;
            state.bootComplete = booted;
            shared.sessions->save(state, *shared.content);
        }
        return profile;
    };
    const auto removeAgent = [&](std::string_view name) {
        for (const auto suffix : {".usr", ".tmp", ".state0", ".state1"})
            fs::remove(root / "active" / (std::string(name) + suffix));
    };
    const auto click = [&](Frontend &frontend, SDL_Rect area, std::uint32_t now) {
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.windowID = SDL_GetWindowID(window.get());
        event.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), area.x + area.w / 2.f, area.y + area.h / 2.f,
                                            &event.button.x, &event.button.y));
        frontend.event(event, now);
    };
    const auto desktopClick = [&](Frontend &frontend, std::string_view id, std::uint32_t now) {
        require(frontend.desktop() != nullptr, "Desktop absent before click");
        auto button = frontend.desktop()->buttons().get(id);
        require(bool(button), "Missing restored desktop control");
        click(frontend, button->bounds, now);
    };
    const auto proceed = [&](Frontend &frontend, std::string_view name, std::uint32_t now) {
        require(frontend.login() != nullptr, "Proceed requires the retained login");
        auto &input = frontend.login()->input;
        require(input.replace("userid_name", std::string(name)) && input.replace("userid_code", "not-the-password"),
                "Could not enter login fields");
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = SDL_GetWindowID(window.get());
        event.key.key = SDLK_RETURN;
        frontend.event(event, now);
    };
    const auto leave = [&](Frontend &frontend, std::uint32_t now) {
        if (frontend.boot()) {
            frontend.boot()->messages.close();
            click(frontend, frontend.boot()->buttons.get("onboarding_return")->bounds, now);
        } else if (frontend.explanation())
            click(frontend, frontend.explanation()->buttons.get("onboarding_return")->bounds, now);
        require(frontend.login() && !frontend.session() && !frontend.onboardingProfile(),
                "Return retained restored state");
    };
    const auto draw = [&](Frontend &frontend) {
        frontend.draw(0);
        check(SDL_RenderPresent(renderer.get()));
    };
    const auto original = snapshot(root / "active");
    const auto mask = root / "graphics/worldmaplarge_mask_defcon.tif", parked = root / "parked-restore-mask.tif";
    {
        auto shared = sharedData();
        const auto profile = put(*shared, "Selected");
        const auto files = snapshot(root / "active");
        {
            Frontend frontend(*window, *renderer, *shared, 0);
            proceed(frontend, "Selected", 100);
            require(frontend.explanation() && !frontend.login() && !frontend.session() &&
                        frontend.onboardingProfile() == profile,
                    "Selected checkpoint did not restore its owned explanation");
            draw(frontend);
            require(snapshot(root / "active") == files, "Selected restoration rewrote a checkpoint");
            leave(frontend, 200);
        }
        {
            Frontend restarted(*window, *renderer, *shared, 0);
            proceed(restarted, "Selected", 100);
            require(restarted.explanation() != nullptr, "Restart did not repeat supported selected restoration");
            click(restarted, restarted.explanation()->buttons.get("gateway_done")->bounds, 200);
            require(restarted.boot() && restarted.session() && restarted.session()->generation == 1 &&
                        restarted.session()->messages.size() == 1,
                    "Restored explanation did not continue through connection into one initialized session");
            leave(restarted, 300);
        }
        removeAgent("Selected");
    }
    {
        auto shared = sharedData({}, "en-xa");
        const auto profile = put(*shared, "Élodie", true, true);
        const auto files = snapshot(root / "active");
        const auto saved = shared->sessions->load(profile, *shared->content)->state;
        fs::rename(mask, parked);
        for (unsigned restart = 0; restart < 2; ++restart) {
            Frontend frontend(*window, *renderer, *shared, 0);
            proceed(frontend, "Élodie", 100);
            require(frontend.boot() && frontend.session() && frontend.session()->generation == 1 &&
                        frontend.session()->age == 123 && frontend.session()->account.balance == 4567 &&
                        frontend.session()->randomSeed == saved.randomSeed &&
                        frontend.session()->messages.size() == 1 &&
                        frontend.session()->profile.registration.password == "restore-private-key",
                    "Connected restart regenerated state, read the missing mask or checked entered Code");
            draw(frontend);
            require(snapshot(root / "active") == files, "Connected restore rewrote saved bytes/timestamps");
            leave(frontend, 200);
        }
        fs::rename(parked, mask);
        removeAgent("Élodie");
    }
    {
        auto shared = sharedData();
        put(*shared, "RetrySelected");
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto files = snapshot(root / "active");
        const auto image = root / "graphics/start/publicaccessserver.tif", missing = root / "parked-restore-server.tif";
        fs::rename(image, missing);
        proceed(frontend, "RetrySelected", 100);
        require(frontend.login() && !frontend.onboardingProfile() && !frontend.explanation() &&
                    frontend.login()->controls.messages.visible(),
                "Failed explanation discarded login or promoted restored state");
        require(frontend.login()->controls.buttons.get("userid_name")->caption == "RetrySelected" &&
                    frontend.login()->controls.buttons.get("userid_code")->caption == "not-the-password" &&
                    snapshot(root / "active") == files,
                "Failed restore changed fields or files");
        fs::rename(missing, image);
        proceed(frontend, "RetrySelected", 200);
        require(frontend.explanation() && !frontend.login(),
                "Proceed did not replace its own restore-error box and retry");
        leave(frontend, 300);
        removeAgent("RetrySelected");
    }
#ifndef _WIN32
    {
        auto shared = sharedData();
        put(*shared, "WriteRetry", true);
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto files = snapshot(root / "active");
        {
            const WriteLimit limit;
            proceed(frontend, "WriteRetry", 100);
        }
        require(frontend.login() && !frontend.session() && !frontend.onboardingProfile() &&
                    snapshot(root / "active") == files,
                "Failed first save replaced login or wrote partial state");
        fs::rename(mask, parked);
        proceed(frontend, "WriteRetry", 200);
        require(frontend.boot() && frontend.session() && frontend.session()->generation == 1 &&
                    frontend.session()->missions.size() == 1,
                "Proceed regenerated a retained candidate or reread its missing mask");
        leave(frontend, 300);
        fs::rename(parked, mask);
        removeAgent("WriteRetry");
    }
#endif
    {
        auto shared = sharedData({}, "en", true);
        put(*shared, "BadBoot", true);
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto files = snapshot(root / "active");
        proceed(frontend, "BadBoot", 100);
        require(frontend.login() && !frontend.session() && !frontend.onboardingProfile() &&
                    snapshot(root / "active") == files,
                "Bad selected boot published state or replaced login");
        frontend.login()->controls.messages.close();
        click(frontend, frontend.login()->controls.buttons.get("newgame")->bounds, 200);
        frontend.update(201);
        require(frontend.about() && !frontend.onboardingProfile() && !frontend.session(),
                "New User retained failed restore ownership");
        removeAgent("BadBoot");
    }
    {
        auto shared = sharedData({}, "en", true);
        const auto profile = put(*shared, "Booted", true, true, true);
        auto saved = shared->sessions->load(profile, *shared->content)->state;
        saved.speed = 0;
        saved.date += 120;
        saved.randomSeed ^= 0x1234;
        saved.links.pop_back();
        saved.hosts.front().display = 2;
        saved.connected = true;
        saved.route = {"127.0.0.1", saved.links[0]};
        saved.savedRoute = {"127.0.0.1", saved.links[0], saved.links[1]};
        saved.draft = {"test@uplink.net", "Retained subject", "Retained draft", -1};
        shared->sessions->save(saved, *shared->content);
        auto expected = saved;
        expected.connected = false;
        expected.route = {"127.0.0.1"};
        const auto files = snapshot(root / "active");
        fs::rename(mask, parked);
        for (unsigned restart = 0; restart < 2; ++restart) {
            Frontend frontend(*window, *renderer, *shared, 0);
            proceed(frontend, "Booted", 100);
            require(frontend.desktop() && !frontend.login() && !frontend.boot() &&
                        frontend.onboardingProfile() == profile &&
                        encodeSessionRecord(*frontend.session(), *shared->content) ==
                            encodeSessionRecord(expected, *shared->content),
                    "Booted restore changed saved state, checked Code, ran boot or regenerated the world");
            require(frontend.desktop()->buttons().get("okbutton 0 0 127.0.0.1") &&
                        !frontend.desktop()->buttons().get("okbutton 7 0 127.0.0.1") &&
                        frontend.desktop()->buttons().get("text2 0 0")->caption == "Welcome back to your Gateway",
                    "Restoration skipped the native login acknowledgement or repeated Started");
            frontend.update(100000);
            require(frontend.session()->date == saved.date && !frontend.animating(),
                    "Restored paused speed advanced time or failed to finish UI motion");
            desktopClick(frontend, "okbutton 0 0 127.0.0.1", 100001);
            require(frontend.desktop()->buttons().get("linksscreen_link 0") &&
                        !frontend.desktop()->buttons().get("dontruntutorial 0 0 127.0.0.1"),
                    "Restored acknowledgement did not open Links directly");
            draw(frontend);
            require(snapshot(root / "active") == files, "Read-only desktop restore rewrote session files");
            if (restart) {
                desktopClick(frontend, "hud_speed 3", 100002);
                frontend.update(100003);
                require(frontend.session()->speed == 3 && frontend.session()->date == saved.date + 3903,
                        "Restored clock resumed with catch-up or multiple updates");
                desktopClick(frontend, "hud_mainmenu", 100004);
                require(frontend.login() && !frontend.desktop() && !frontend.session(),
                        "Restored Desktop could not log off");
                expected.speed = 3;
                expected.date += 3903;
                expected.generation++;
                auto loggedOff = shared->sessions->load(profile, *shared->content);
                require(loggedOff && encodeSessionRecord(loggedOff->state, *shared->content) ==
                                         encodeSessionRecord(expected, *shared->content),
                        "Restored logoff lost supported state");
                const auto after = snapshot(root / "active");
                proceed(frontend, "Booted", 100005);
                require(frontend.desktop() &&
                            encodeSessionRecord(*frontend.session(), *shared->content) ==
                                encodeSessionRecord(expected, *shared->content) &&
                            snapshot(root / "active") == after,
                        "Logoff followed by Proceed replayed boot or changed files");
            }
        }
        fs::rename(parked, mask);
        removeAgent("Booted");
    }
    {
        auto shared = sharedData();
        const auto profile = put(*shared, "RetryDesktop", true, true, true);
        auto saved = shared->sessions->load(profile, *shared->content)->state;
        const auto files = snapshot(root / "active");
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto image = root / "graphics/worldmapsmall_defcon.tif", missing = root / "parked-restore-map.tif";
        fs::rename(image, missing);
        fs::rename(mask, parked);
        proceed(frontend, "RetryDesktop", 100);
        require(frontend.login() && !frontend.session() && !frontend.onboardingProfile() &&
                    frontend.login()->controls.messages.visible() &&
                    frontend.login()->controls.buttons.get("userid_name")->caption == "RetryDesktop" &&
                    frontend.login()->controls.buttons.get("userid_code")->caption == "not-the-password",
                "Failed desktop preparation discarded login, fields or pending ownership");
        frontend.update(20000);
        require(frontend.login() && !frontend.desktop() && snapshot(root / "active") == files,
                "Failed desktop preparation retried automatically or wrote files");
        fs::rename(missing, image);
        proceed(frontend, "RetryDesktop", 20001);
        require(frontend.desktop() && !frontend.login() &&
                    encodeSessionRecord(*frontend.session(), *shared->content) ==
                        encodeSessionRecord(saved, *shared->content) &&
                    snapshot(root / "active") == files,
                "Explicit desktop retry lost its candidate or used the absent mask");
        fs::rename(parked, mask);
        removeAgent("RetryDesktop");
    }
    {
        auto shared = sharedData();
        const auto profile = put(*shared, "ChangedDesktop", true, true, true);
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto image = root / "graphics/worldmapsmall_defcon.tif", missing = root / "parked-restore-map.tif";
        fs::rename(image, missing);
        proceed(frontend, "ChangedDesktop", 100);
        require(frontend.login() && !frontend.session(), "Missing destination published a session");
        auto newer = shared->sessions->load(profile, *shared->content)->state;
        newer.age++;
        shared->sessions->save(newer, *shared->content);
        const auto files = snapshot(root / "active");
        fs::rename(missing, image);
        proceed(frontend, "ChangedDesktop", 200);
        require(frontend.login() && !frontend.desktop() && !frontend.session() && snapshot(root / "active") == files,
                "Freshness recheck published an outdated desktop candidate");
        put(*shared, "OtherSelected");
        proceed(frontend, "OtherSelected", 300);
        require(frontend.explanation() != nullptr, "Selecting another agent retained the stale candidate");
        leave(frontend, 400);
        proceed(frontend, "ChangedDesktop", 500);
        require(frontend.desktop() && frontend.session()->age == newer.age &&
                    frontend.session()->generation == newer.generation,
                "Fresh restored owner did not read the newer saved state");
        removeAgent("ChangedDesktop");
        removeAgent("OtherSelected");
    }
    for (const auto navigation : {"custom", "failed"}) {
        auto shared = sharedData({}, "fr", true, navigation);
        put(*shared, "CustomDesktop", true, true, true);
        const auto files = snapshot(root / "active");
        Frontend frontend(*window, *renderer, *shared, 0);
        proceed(frontend, "CustomDesktop", 100);
        if (std::string_view(navigation) == "custom") {
            require(frontend.desktop() && frontend.desktop()->buttons().get("text2 0 0")->caption == "Écran du Gateway",
                    "Restoration bypassed the selected desktop start or its login argument");
            desktopClick(frontend, "okbutton 0 0 127.0.0.1", 101);
            require(frontend.desktop()->buttons().get("linksscreen_link 0") != nullptr,
                    "Restored custom page could not navigate through the selected rule");
            draw(frontend);
        } else {
            require(frontend.login() && !frontend.session() && !frontend.onboardingProfile() && frontend.failed(),
                    "Failed restored provider published a session or fell back to default");
            frontend.update(20000);
            require(frontend.login() && !frontend.desktop(), "Failed restored provider retried automatically");
            frontend.login()->controls.messages.close();
            click(frontend, frontend.login()->controls.buttons.get("newgame")->bounds, 20001);
            frontend.update(20002);
            require(frontend.about() && !frontend.session() && !frontend.onboardingProfile(),
                    "New User retained failed desktop restoration ownership");
        }
        require(snapshot(root / "active") == files, "Selected desktop start changed saved files");
        removeAgent("CustomDesktop");
    }
    for (const auto variant :
         {"silent", "custom", "force", "after-restore", "wrong-result", "duplicate", "mixed", "v1-force", "state"}) {
        auto shared = sharedData(variant, "fr");
        put(*shared, "Policy");
        const auto files = snapshot(root / "active");
        Frontend frontend(*window, *renderer, *shared, 0);
        proceed(frontend, "Policy", 100);
        frontend.update(20000);
        if (std::string_view(variant) == "force")
            require(frontend.explanation() != nullptr, "Custom restore request was bypassed");
        else if (std::string_view(variant) == "custom") {
            require(frontend.login() && frontend.login()->controls.messages.text() == "Premier essai",
                    "Custom first response was bypassed");
            proceed(frontend, "Policy", 20001);
            require(frontend.explanation() != nullptr, "Custom second response did not restore");
        } else if (std::string_view(variant) == "silent")
            require(frontend.login() && !frontend.login()->controls.messages.visible() && !frontend.failed(),
                    "Silent provider fell back to restoration");
        else
            require(frontend.login() && !frontend.explanation() && !frontend.onboardingProfile() && frontend.failed(),
                    "Invalid custom restoration published a staged destination");
        require(snapshot(root / "active") == files, "Custom restore policy rewrote files");
        removeAgent("Policy");
    }
    // Direct consumer checks establish one-shot intent, cancellation and modal ownership.
    {
        auto shared = sharedData();
        const auto profile = put(*shared, "Intent");
        Frontend frontend(*window, *renderer, *shared, 0);
        auto &login = *frontend.login();
        auto token = std::make_shared<std::atomic<bool>>(false);
        LoginLoading consumer(*shared->content, "en", login.controls.buttons, login.controls.messages,
                              &*shared->onboarding, token);
        consumer.load("Intent", 100);
        auto request = consumer.takeRestoreRequest();
        require(request == profile && !consumer.takeRestoreRequest() && !frontend.session(),
                "Restore intent was not owned and consumed once");
        consumer.load("Intent", 200);
        token->store(true);
        require(!consumer.takeRestoreRequest(), "Cancellation delivered a pending restore");
        login.controls.messages.show(
            shared->content->catalogs().lookup("en", "org.hackerelite.base:login.retire.title"),
            shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.retirement.unavailable.body"), 300);
        const auto prior = login.controls.buttons.get("msgbox_title");
        LoginLoading other(*shared->content, "en", login.controls.buttons, login.controls.messages,
                           &*shared->onboarding);
        other.load("Intent", 400);
        require(!other.takeRestoreRequest() && login.controls.buttons.get("msgbox_title") == prior,
                "Restore bypassed an unrelated modal");
        removeAgent("Intent");
    }
    // Legacy and mismatched records remain read-only, including against a forcing provider.
    {
        auto shared = sharedData("force");
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto files = snapshot(root / "active");
        proceed(frontend, "Agent", 100);
        require(frontend.login() && !frontend.onboardingProfile() && frontend.failed() &&
                    snapshot(root / "active") == files,
                "Custom provider restored legacy data without identity");
    }
    {
        auto shared = sharedData();
        put(*shared, "Mismatch");
        shared.reset();
        // Change only selected gameplay source; the stored identity must reject it.
        auto changed = sharedData("force");
        Frontend frontend(*window, *renderer, *changed, 0);
        const auto files = snapshot(root / "active");
        proceed(frontend, "Mismatch", 100);
        require(frontend.login() && frontend.failed() && !frontend.session() && snapshot(root / "active") == files,
                "Mismatched gameplay was restored");
        removeAgent("Mismatch");
    }
    {
        auto shared = sharedData("module");
        bool rejected = false;
        try {
            Frontend frontend(*window, *renderer, *shared, 0);
        } catch (const std::exception &) {
            rejected = true;
        }
        require(rejected, "Module-time restore host was allowed");
    }
    require(snapshot(root / "active") == original, "Restoration changed unrelated agent data");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "Login restoration, retry, compatibility, Code independence and selected policies passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::invalid_argument("Expected ROOT DATA BASE FONT");
        const auto path = [](const char *value) {
            const std::string_view s(value);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
