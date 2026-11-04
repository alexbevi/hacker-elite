// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <fstream>
#include <iostream>
#include <map>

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
    throw std::runtime_error("Expected selected startup rejection");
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
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font, bool resume) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite startup routing", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    unsigned serial = 0;
    struct Fixture {
        std::unique_ptr<CatalogLoginData> shared;
        fs::path active, config;
    };
    const auto load = [&](const fs::path &active, const fs::path &config, bool direct, std::string_view variant,
                          bool fast) {
        std::vector<std::string> args{"test",          "--login",    "macos",      utf8(root),
                                      utf8(data),      utf8(base),   "--profiles", utf8(active),
                                      "--preferences", utf8(config), "--fallback", utf8(font)};
        if (direct) {
            args.push_back("--startup");
            args.push_back("login");
        }
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        std::vector<fs::path> packs{base};
        if (fast) {
            packs.push_back(root / "handoff");
            packs.push_back(root / "connection-skip");
            packs.push_back(root / "fast-boot");
        }
        if (!variant.empty())
            packs.push_back(root / ("startup-" + std::string(variant)));
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        return shared;
    };
    const auto fixture = [&](bool direct = false, std::string_view variant = {}, bool fast = false) {
        const auto suffix = std::to_string(++serial);
        auto active = root / ("startup-active-" + suffix), config = root / ("startup-config-" + suffix);
        fs::create_directory(active);
        fs::create_directory(config);
        return Fixture{load(active, config, direct, variant, fast), active, config};
    };
    const auto click = [&](Frontend &frontend, const ButtonManager &buttons, const char *name, std::uint32_t now) {
        const auto b = buttons.get(name);
        require(bool(b), "Missing startup control");
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.windowID = SDL_GetWindowID(window.get());
        e.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + b->bounds.w / 2.f,
                                            b->bounds.y + b->bounds.h / 2.f, &e.button.x, &e.button.y));
        frontend.event(e, now);
    };
    const auto draw = [&](Frontend &frontend) {
        frontend.draw(0);
        check(SDL_RenderPresent(renderer.get()));
    };
    if (resume) {
        const auto mask = root / "graphics/worldmaplarge_mask_defcon.tif";
        const auto parked = root / "parked-restart-mask.tif";
        fs::rename(mask, parked);
        for (const bool booted : {false, true}) {
            const auto stem = booted ? "restart-booted-" : "restart-selected-";
            const auto active = root / (std::string(stem) + "active");
            const auto config = root / (std::string(stem) + "config");
            const auto before = snapshot(active);
            const auto settings = snapshot(config);
            auto shared = load(active, config, false, {}, true);
            Frontend frontend(*window, *renderer, *shared, 0);
            if (!booted) {
                require(frontend.loading(), "Restart ignored the selected-stage first-time flag");
                click(frontend, frontend.loading()->buttons, "onboarding_return", 100);
            }
            require(frontend.login() != nullptr, "Restart did not reach login");
            require(frontend.login()->input.replace("userid_name", "Agent"), "Cannot select restarted agent");
            SDL_Event e{};
            e.type = SDL_EVENT_KEY_DOWN;
            e.key.windowID = SDL_GetWindowID(window.get());
            e.key.key = SDLK_RETURN;
            frontend.event(e, 1000);
            if (booted) {
                require(frontend.desktop() && frontend.session() && !frontend.boot(),
                        "Fresh process replayed boot or lost completed session");
                const auto expected = Detail::readFile(root / "restart-expected.state", maxSessionRecordBytes);
                require(encodeSessionRecord(*frontend.session(), *shared->content) == expected,
                        "Fresh-process world differs from the saved model");
                require(snapshot(config) == settings, "Booted restart rewrote unchanged first-time settings");
            } else {
                require(frontend.explanation() && !frontend.session() && frontend.onboardingProfile() &&
                            frontend.onboardingProfile()->gateway == GatewaySelection{0, true},
                        "Fresh process lost selected gateway or created a session early");
                require(shared->preferences->firstTime() == false, "Explicit return/resume did not clear first-time");
            }
            draw(frontend);
            require(snapshot(active) == before, "Fresh-process restoration rewrote agent/session files");
        }
        fs::rename(parked, mask);
        std::cout << "Fresh process restored selected and booted UI-generated records without a world mask or "
                     "profile/session writes\n";
        return;
    }
    {
        const IcuData runtime(data);
        const auto content = ContentSet::load({base}, &runtime);
        require(chooseFirstTime(content, {}, 0) && !chooseFirstTime(content, {}, 1) &&
                    chooseFirstTime(content, true, {}) && !chooseFirstTime(content, false, {}),
                "Native startup flag/roster rule changed");
        for (const auto event :
             {StartupTransition::NewUser, StartupTransition::ReturnToLogin, StartupTransition::Resume,
              StartupTransition::GatewayConnected, StartupTransition::GatewayBooted, StartupTransition::Logoff})
            require(firstTimeAfter(content, event) == (event == StartupTransition::NewUser),
                    "Default transition flag changed");
        rejects([&] { chooseFirstTime(content, {}, {}); });
        rejects([&] { chooseFirstTime(content, true, 1); });
        rejects([&] { chooseFirstTime(content, true, {}, std::make_shared<std::atomic_bool>(true)); });
        rejects([&] { firstTimeAfter(content, StartupTransition::NewUser, std::make_shared<std::atomic_bool>(true)); });
    }
    for (const auto name : {"wrong", "error", "budget", "host", "feature", "state"}) {
        auto f = fixture(false, name);
        rejects([&] { chooseFirstTime(*f.shared->content, {}, 0); });
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.login() && !frontend.loading() && frontend.failed() && fs::is_empty(f.config),
                "Failed provider fell back or wrote settings");
        frontend.update(10000);
        require(frontend.login()->controls.messages.visible(), "Missing startup retry feedback");
        click(frontend, frontend.login()->controls.buttons, "msgbox_no", 10001);
        frontend.update(10002);
        require(frontend.login() && !frontend.login()->controls.messages.visible() && fs::is_empty(f.config),
                "Startup dismissal retried or defaulted");
    }
    rejects([&] { fixture(false, "signature"); });
    {
        auto f = fixture();
        {
            Frontend frontend(*window, *renderer, *f.shared, 0);
            require(frontend.loading() && f.shared->preferences->firstTime() == true,
                    "Empty first run did not enter loading/persist true");
            draw(frontend);
        }
        std::ofstream(f.active / "Opaque.usr") << "opaque original";
        {
            Frontend frontend(*window, *renderer, *f.shared, 0);
            require(frontend.loading(), "Present true flag was replaced by roster fallback");
            click(frontend, frontend.loading()->buttons, "onboarding_return", 100);
            require(frontend.login() && f.shared->preferences->firstTime() == false, "Return did not clear first-time");
        }
        fs::remove(f.active / "Opaque.usr");
        const auto before = snapshot(f.config);
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.login() && snapshot(f.config) == before,
                "Empty roster overrode saved false or rewrote equal settings");
        click(frontend, frontend.login()->controls.buttons, "newgame", 100);
        require(frontend.loading() && f.shared->preferences->firstTime() == true,
                "Explicit New User did not persist true");
    }
    {
        auto f = fixture();
        std::ofstream(f.active / "Opaque.usr") << "opaque original";
        const auto before = snapshot(f.active);
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.login() && f.shared->preferences->firstTime() == false && snapshot(f.active) == before,
                "Roster bootstrap changed opaque profile or chose first-time");
    }
    {
        auto f = fixture(false, "invert");
        f.shared->preferences->setFirstTime(false);
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.loading() && f.shared->preferences->firstTime() == false,
                "Custom startup/transition did not replace defaults");
        click(frontend, frontend.loading()->buttons, "onboarding_return", 100);
        require(frontend.login() && f.shared->preferences->firstTime() == true, "Custom return flag was bypassed");
    }
    {
        auto f = fixture();
        std::ofstream(f.config / "preferences.json") << "invalid-settings";
        const auto before = snapshot(f.config);
        Frontend frontend(*window, *renderer, *f.shared, 0);
        frontend.update(10000);
        require(frontend.login() && snapshot(f.config) == before, "Invalid preferences defaulted or rewrote");
        fs::remove(f.config / "preferences.json");
        click(frontend, frontend.login()->controls.buttons, "msgbox_yes", 10001);
        frontend.update(10002);
        require(frontend.loading() && f.shared->preferences->firstTime() == true,
                "Explicit startup retry did not reread corrected settings");
    }
    {
        auto f = fixture();
        const auto hidden = root / "parked-startup-active";
        fs::rename(f.active, hidden);
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.login() && fs::is_empty(f.config), "Failed scan bootstrapped a default");
        frontend.login()->controls.messages.close();
        frontend.update(10000);
        frontend.update(20000);
        require(frontend.login()->controls.messages.text() ==
                    f.shared->content->catalogs().lookup(f.shared->locale, "org.hackerelite.base:preferences.startup.failed").message.text,
                "Startup error was lost behind roster feedback");
        fs::rename(hidden, f.active);
        click(frontend, frontend.login()->controls.buttons, "msgbox_yes", 20001);
        frontend.update(20002);
        require(frontend.loading() && f.shared->preferences->firstTime() == true, "Corrected roster could not retry");
    }
    {
        auto f = fixture(true);
        f.shared->locale = "en-xa";
        f.shared->localized = true;
        Frontend frontend(*window, *renderer, *f.shared, 0);
        fs::create_directory(f.config / "preferences.json");
        click(frontend, frontend.login()->controls.buttons, "newgame", 100);
        auto *owner = frontend.loading();
        require(owner && owner->messages.visible() && frontend.failed(),
                "Failed preference write lost the loading destination");
        draw(frontend);
        fs::remove(f.config / "preferences.json");
        click(frontend, owner->buttons, "msgbox_no", 101);
        frontend.update(102);
        require(frontend.loading() == owner && fs::is_empty(f.config), "No retried preference saving");
        click(frontend, owner->buttons, "onboarding_return", 103);
        require(frontend.login() && f.shared->preferences->firstTime() == false,
                "New transition did not supersede pending preference write");
        fs::rename(f.config / "preferences.json", f.config / "parked");
        fs::create_directory(f.config / "preferences.json");
        click(frontend, frontend.login()->controls.buttons, "newgame", 104);
        owner = frontend.loading();
        fs::remove(f.config / "preferences.json");
        fs::rename(f.config / "parked", f.config / "preferences.json");
        click(frontend, owner->buttons, "msgbox_yes", 105);
        frontend.update(106);
        require(frontend.loading() == owner && f.shared->preferences->firstTime() == true,
                "Preference retry reconstructed the loading sequence");
    }
    {
        auto f = fixture(true);
        f.shared->content =
            std::make_unique<const ContentSet>(ContentSet::load({root / "bad-feedback-base"}, &f.shared->data));
        Frontend frontend(*window, *renderer, *f.shared, 0);
        fs::create_directory(f.config / "preferences.json");
        click(frontend, frontend.login()->controls.buttons, "newgame", 100);
        require(frontend.loading() && frontend.failed(),
                "Unrenderable preference feedback destroyed the published destination");
        fs::remove(f.config / "preferences.json");
        click(frontend, frontend.loading()->buttons, "onboarding_return", 101);
        require(frontend.login() && f.shared->preferences->firstTime() == false,
                "Feedback presentation failure disabled return or retried the old transition");
    }
    {
        auto f = fixture(true, "after-error");
        Frontend frontend(*window, *renderer, *f.shared, 0);
        click(frontend, frontend.login()->controls.buttons, "newgame", 100);
        require(frontend.loading() && frontend.failed() && fs::is_empty(f.config),
                "Transition rule error ran a default flag rule");
    }
    {
        auto f = fixture(false, "loading-failed");
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.login() && frontend.failed() && fs::is_empty(f.config),
                "Failed loading preparation persisted first-time or replaced login");
    }
    {
        auto f = fixture(true, {}, true);
        Frontend frontend(*window, *renderer, *f.shared, 0);
        click(frontend, frontend.login()->controls.buttons, "newgame", 100);
        frontend.update(101);
        click(frontend, frontend.about()->buttons, "publicserver_ok", 102);
        frontend.update(1102);
        click(frontend, frontend.publicMenu()->buttons, "publicserver_option1", 1103);
        click(frontend, frontend.membership()->buttons, "publicserver_continue", 1104);
        auto input = frontend.registration()->input();
        require(input->replace("registration_name", "Agent") &&
                    input->replace("registration_password", "startup-private-key") &&
                    input->replace("registration_password2", "startup-private-key"),
                "Registration fixture failed");
        click(frontend, frontend.registration()->buttons, "registration_done", 1105);
        click(frontend, frontend.gateway()->buttons, "nearestgateway_location 0", 1106);
        fs::copy(f.active, root / "restart-selected-active", fs::copy_options::recursive);
        fs::copy(f.config, root / "restart-selected-config", fs::copy_options::recursive);
        click(frontend, frontend.explanation()->buttons, "gateway_done", 1107);
        require(frontend.boot() && frontend.session() && f.shared->preferences->firstTime() == false,
                "Gateway publication did not clear first-time");
        frontend.update(1108);
        require(frontend.desktop() && frontend.session()->bootComplete && f.shared->preferences->firstTime() == false,
                "Boot completion flag/handoff failed");
        click(frontend, frontend.desktop()->buttons(), "hud_mainmenu", 1110);
        require(frontend.login() && !frontend.session() && f.shared->preferences->firstTime() == false,
                "Logoff did not preserve cleared first-time");
        f.shared->preferences->setFirstTime(true);
        fs::rename(f.config / "preferences.json", f.config / "parked");
        fs::create_directory(f.config / "preferences.json");
        const auto before = snapshot(f.active);
        require(frontend.login()->input.replace("userid_name", "Agent"), "Cannot choose completed session");
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.windowID = SDL_GetWindowID(window.get());
        e.key.key = SDLK_RETURN;
        frontend.event(e, 1111);
        require(frontend.desktop() && frontend.session()->bootComplete && snapshot(f.active) == before,
                "Preference failure blocked/discarded read-only restored world");
        frontend.update(1112);
        const auto world = encodeSessionRecord(*frontend.session(), *f.shared->content);
        auto *const desktop = frontend.desktop();
        fs::remove(f.config / "preferences.json");
        fs::rename(f.config / "parked", f.config / "preferences.json");
        click(frontend, desktop->buttons(), "msgbox_yes", 1113);
        frontend.update(1114);
        require(frontend.desktop() == desktop &&
                    encodeSessionRecord(*frontend.session(), *f.shared->content) == world &&
                    snapshot(f.active) == before && f.shared->preferences->firstTime() == false,
                "Settings-only retry replayed initialization or replaced restored ownership");
        draw(frontend);
        fs::copy(f.active, root / "restart-booted-active", fs::copy_options::recursive);
        fs::copy(f.config, root / "restart-booted-config", fs::copy_options::recursive);
        const auto saved = f.shared->sessions->load(frontend.session()->profile, *f.shared->content);
        require(saved.has_value(), "Missing completed restart fixture");
        const auto expected = encodeSessionRecord(saved->state, *f.shared->content);
        std::ofstream output(root / "restart-expected.state", std::ios::binary);
        output.write(reinterpret_cast<const char *>(expected.data()), static_cast<std::streamsize>(expected.size()));
        output.close();
        require(bool(output), "Cannot write restart expectation");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "Selected startup, restart/override, transition flags and retained preference retry passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5 && (argc != 6 || std::string_view(argv[5]) != "--resume"))
            return 2;
        const auto path = [](const char *s) {
            const std::string_view v(s);
            return fs::path(std::u8string(v.begin(), v.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), argc == 6);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
