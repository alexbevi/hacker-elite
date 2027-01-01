// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "gateway_boot_fixture.h"
#include "initial_loading_fixture.h"
#include "gateway_connection_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "scheduled_event_fixture.h"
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
template <class F> void rejects(F f, std::string_view expected = {}) {
    try {
        f();
    } catch (const std::exception &error) {
        if (!expected.empty() && std::string_view(error.what()).find(expected) == std::string_view::npos) throw;
        return;
    }
    throw std::runtime_error("Expected startup rejection");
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
    const auto load = [&](const fs::path &active, const fs::path &config, bool returningAgent, std::string_view variant) {
        std::vector<std::string> args{"test",          "--login",    "macos",      utf8(root),
                                      utf8(data),      utf8(base),   "--profiles", utf8(active),
                                      "--preferences", utf8(config), "--fallback", utf8(font)};
        if (returningAgent) Preferences(config).setFirstTime(false);
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        std::vector<fs::path> packs{variant=="loading-failed" ? root/"startup-loading-failed" : base};
        if (variant.starts_with("form-")) packs.push_back(root / "startup-form");
        if (!variant.empty() && variant!="loading-failed")
            packs.push_back(root / ("startup-" + std::string(variant)));
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        return shared;
    };
    const auto fixture = [&](bool returningAgent = false, std::string_view variant = {}) {
        const auto suffix = std::to_string(++serial);
        auto active = root / ("startup-active-" + suffix), config = root / ("startup-config-" + suffix);
        fs::create_directory(active);
        fs::create_directory(config);
        return Fixture{load(active, config, returningAgent, variant), active, config};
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
        return frontend.event(e, now);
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
            auto shared = load(active, config, false, {});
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
        const auto active = root / "restart-booted-active";
        const auto config = root / "restart-booted-config";
        const auto restore = [&](Frontend &frontend) {
            require(frontend.login() && frontend.login()->input.replace("userid_name", "Agent"),
                    "Cannot select saved desktop entry fixture");
            SDL_Event e{};
            e.type = SDL_EVENT_KEY_DOWN;
            e.key.windowID = SDL_GetWindowID(window.get());
            e.key.key = SDLK_RETURN;
            frontend.event(e, 1000);
        };
        const auto saved = snapshot(active);
        const auto settings = snapshot(config);
        for (const auto variant : {"desktop-bad-form", "desktop-bad-reconnect", "desktop-setup"}) {
            auto shared = load(active, config, false, variant);
            Frontend frontend(*window, *renderer, *shared, 0);
            auto *const login = frontend.login();
            restore(frontend);
            if (std::string_view(variant) == "desktop-setup") {
                require(frontend.desktop() && frontend.session() && frontend.session()->bootComplete && !frontend.login(),
                        "Replacement entry did not publish the restored desktop");
                const auto title = frontend.desktop()->buttons().get("dialogscreen_subtitle");
                require(title && title->caption == "Set up complete", "Replacement entry did not select the Setup form");
            } else {
                require(frontend.login() == login && login->controls.messages.visible() && frontend.failed() &&
                            !frontend.session() && !frontend.desktop(),
                        "Rejected desktop entry replaced login or activated a candidate");
            }
            draw(frontend);
            require(snapshot(active) == saved && snapshot(config) == settings,
                    "Desktop entry selection rewrote the restored checkpoint or preferences");
        }
        {
            const auto recovery = root / "restart-gateway-recovery";
            fs::copy(active, recovery, fs::copy_options::recursive);
            auto shared = load(recovery, config, false, {});
            OnboardingProfile profile;
            require(shared->onboarding->load("Agent", profile).succeeded(), "Cannot read recovery checkpoint");
            auto damaged = shared->sessions->load(profile, *shared->content);
            require(damaged.has_value(), "Missing recovery session");
            damaged->state.gateway.selfDestructed = true;
            damaged->state.gateway.proximity = 0;
            shared->sessions->save(damaged->state, *shared->content);
            Frontend frontend(*window, *renderer, *shared, 0);
            restore(frontend);
            require(frontend.desktop() && frontend.session() && !frontend.session()->gateway.selfDestructed,
                    "Recovery entry did not publish the rebuilt gateway");
            const auto notice = frontend.desktop()->buttons().get("messagescreen_subtitle");
            require(notice && notice->caption == "Upgrade complete" &&
                        frontend.session()->connected && frontend.session()->route.back() == "234.773.0.666",
                    "Recovery entry lost its upgrade notice or post-publication connection");
        }
        for (const std::string variant : {"desktop-quiet-redraw", "desktop-worker-cadence", "desktop-bad-worker-cadence"}) {
            const auto workerRoot = root / ("restart-worker-active-" + variant);
            const auto workerConfig = root / ("restart-worker-config-" + variant);
            fs::copy(active, workerRoot, fs::copy_options::recursive);
            fs::copy(config, workerConfig, fs::copy_options::recursive);
            auto shared = load(workerRoot, workerConfig, false, variant);
            OnboardingProfile profile;
            require(shared->onboarding->load("Agent", profile).succeeded(), "Cannot read worker checkpoint");
            auto saved = shared->sessions->load(profile, *shared->content);
            require(saved && saved->state.worldSchedule, "Missing worker schedule");
            auto &state = saved->state;
            state.speed = 3;
            state.worldSchedule->insertPack(state.date - 1, Test::basePackEvent("loan-interest"));
            state.loanInterestNext = state.worldSchedule->firstLoanInterestDeadline();
            shared->sessions->save(state, *shared->content);

            require(!shared->preferences->setAudio({.muted = true, .musicEnabled = false}).cleanup,
                    "Cannot configure silent worker fixture");
            Frontend frontend(*window, *renderer, *shared, 0);
            restore(frontend);
            require(frontend.desktop() && frontend.session(), "Quiet redraw fixture did not restore Desktop");

            using enum ScriptKind;
            const auto script = Detail::readFile(root / "desktop_activity.lua", maxScriptSourceBytes);
            ScriptProgram scenario(std::string(script.begin(), script.end()), "desktop_activity.lua", {
                {"loan", {}, Integer, [&](auto) -> ScriptValue { return std::int64_t(frontend.session()->account.loan); }},
                {"running", {}, Boolean, [&](auto) { return frontend.desktop()->simulationRunning(); }},
                {"animating", {}, Boolean, [&](auto) { return frontend.desktop()->animating(); }},
                {"worker_pending", {}, Boolean, [&](auto) { return frontend.desktop()->worldWorkerPending(); }},
                {"failed", {}, Boolean, [&](auto) { return frontend.failed(); }},
                {"held", {}, Boolean, [&](auto) { return frontend.desktop()->worldClockHeld(); }},
                {"redraw", {}, Boolean, [&](auto) { return frontend.redrawOnTimeout(); }},
                {"update", {Integer}, Nil, [&](auto args) -> ScriptValue {
                    frontend.update(static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                    return {};
                }},
                {"pause", {Integer}, Nil, [&](auto args) -> ScriptValue {
                    click(frontend, frontend.desktop()->buttons(), "hud_speed 0",
                          static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                    frontend.audioOutput().stopEffects();
                    return {};
                }},
                {"wait_delay", {Integer}, Integer, [&](auto args) -> ScriptValue {
                    return std::int64_t(frontend.waitTimeout(static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])))
                                            .value_or(0));
                }},
                {"drain_worker", {Integer}, Nil, [&](auto args) -> ScriptValue {
                    auto now = static_cast<std::uint32_t>(std::get<std::int64_t>(args[0]));
                    const auto deadline = SDL_GetTicks() + 5000;
                    while (frontend.desktop()->worldWorkerPending() && SDL_GetTicks() < deadline) {
                        frontend.update(now++);
                        SDL_Delay(1);
                    }
                    return {};
                }},
            });
            const std::array<ScriptValue, 1> args{variant};
            scenario.invoke("check_worker_wake", args);
        }
        fs::rename(parked, mask);
        std::cout << "Fresh process restored selected and booted UI-generated records without a world mask or "
                     "profile/session writes\n";
        return;
    }
    {
        const IcuData runtime(data);
        for (const auto name : {"retired-feature", "retired-target"})
            rejects([&] { ContentSet::load({base, root / name}, &runtime); },
                    std::string_view(name) == "retired-feature" ? "onboarding-startup-v1" : "onboarding.startup");
    }
    for (const std::string_view entry : {"empty", "returning", "retry", "form_input", "platform_close",
                                         "form_update", "form_redraw", "screen_default", "screen_reverse",
                                         "screen_unavailable", "screen_duplicate", "adapter_selected",
                                         "adapter_invalid", "adapter_unavailable",
                                         "new_user_selected", "new_user_unavailable", "new_user_reload"}) {
        std::string variant = "form";
        if (entry == "form_input" || entry == "platform_close") variant = "form-input";
        if (entry == "form_update") variant = "form-update";
        if (entry == "form_redraw") variant = "form-redraw";
        if (entry.starts_with("screen_")) variant = "screen-" + std::string(entry.substr(7));
        if (entry.starts_with("adapter_")) variant = "adapter-" + std::string(entry.substr(8));
        const bool newUser = entry.starts_with("new_user_");
        if (newUser) variant = "adapter-" + std::string(entry.substr(9));
        if (entry == "new_user_reload") variant.clear();
        auto f = fixture(entry == "returning" || newUser, variant);
        if (entry == "new_user_reload") f.shared->developmentPacks = {base, root / "startup-adapter-selected"};
        const auto opaque = f.active / "Opaque.usr";
        if (entry == "retry") std::ofstream(opaque) << "opaque";
        auto before = snapshot(f.config);
        Frontend frontend(*window, *renderer, *f.shared, 0);
        if (entry.starts_with("screen_")) before = snapshot(f.config);
        const auto bytes = Detail::readFile(root / "startup_forms.lua", 65536);
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "startup_forms.lua", {
            {"screen", {}, String, [&](Args) -> std::string {
                if (frontend.menu()) return std::string(frontend.menu()->form.operation());
                if (frontend.loading()) return std::string(frontend.loading()->operation());
                if (frontend.about()) return std::string(frontend.about()->form.operation());
                return frontend.login() ? "login" : "";
            }},
            {"draw", {}, Nil, [&](Args) -> ScriptValue {
                draw(frontend);
                return {};
            }},
            {"click", {String, Integer}, Boolean, [&](Args args) {
                const auto &buttons = frontend.menu() ? frontend.menu()->buttons : frontend.login()->controls.buttons;
                return click(frontend, buttons, std::get<std::string>(args[0]).c_str(),
                             static_cast<std::uint32_t>(std::get<std::int64_t>(args[1])));
            }},
            {"idle_input", {Integer}, Boolean, [&](Args args) {
                SDL_Event event{};
                event.type = SDL_EVENT_CLIPBOARD_UPDATE;
                return frontend.event(event, static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
            }},
            {"update", {Integer}, Nil, [&](Args args) -> ScriptValue {
                frontend.update(static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                return {};
            }},
            {"reload", {Integer}, Nil, [&](Args args) -> ScriptValue {
                SDL_Event event{};
                event.type = SDL_EVENT_KEY_DOWN;
                event.key.windowID = SDL_GetWindowID(window.get());
                event.key.key = SDLK_F5;
                frontend.event(event, static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                return {};
            }},
            {"shortcut", {Boolean, Integer}, Nil, [&](Args args) -> ScriptValue {
                SDL_Event event{};
                event.type = SDL_EVENT_KEY_DOWN;
                event.key.windowID = SDL_GetWindowID(window.get());
                event.key.key = SDLK_F12;
                event.key.repeat = std::get<bool>(args[0]);
                frontend.event(event, static_cast<std::uint32_t>(std::get<std::int64_t>(args[1])));
                return {};
            }},
            {"close_window", {Integer}, Nil, [&](Args args) -> ScriptValue {
                SDL_Event event{};
                event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
                event.window.windowID = SDL_GetWindowID(window.get());
                frontend.event(event, static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                return {};
            }},
            {"closed", {}, Boolean, [&](Args) { return frontend.closeRequested(); }},
            {"failed", {}, Boolean, [&](Args) { return frontend.failed(); }},
            {"timeout_redraw", {}, Boolean, [&](Args) { return frontend.redrawOnTimeout(); }},
            {"input_redraw", {}, Boolean, [&](Args) { return frontend.redrawOnInput(); }},
            {"loading_control", {String}, Boolean, [&](Args args) {
                const auto *loading = frontend.loading();
                return loading && bool(loading->buttons.get(std::get<std::string>(args[0])));
            }},
            {"preferences_unchanged", {}, Boolean, [&](Args) {
                return snapshot(f.config) == before;
            }},
            {"first_time", {}, String, [&](Args) -> std::string {
                const auto flag = f.shared->preferences->firstTime();
                if (!flag) return "absent";
                return *flag ? "first-time" : "returning";
            }},
            {"set_login_name", {String}, Boolean, [&](Args args) {
                return frontend.login()->input.replace("userid_name", std::get<std::string>(args[0]));
            }},
            {"login_name", {}, String, [&](Args) { return frontend.login()->controls.buttons.get("userid_name")->caption; }},
            {"add_opaque_profile", {}, Nil, [&](Args) -> ScriptValue {
                std::ofstream(opaque) << "opaque";
                return {};
            }},
            {"remove_opaque_profile", {}, Nil, [&](Args) -> ScriptValue {
                require(fs::remove(opaque), "Missing startup profile fixture");
                return {};
            }},
        });
        std::get<std::monostate>(suite.invoke(entry));
    }
    {
        auto f = fixture(false, "arrival");
        {
            Frontend frontend(*window, *renderer, *f.shared, 0);
            require(frontend.login() && !frontend.failed() && f.shared->preferences->firstTime() == true,
                    "Replacement did not choose Login and persist its own flag for an empty roster");
        }
        f.shared->preferences->setFirstTime(false);
        const auto before = snapshot(f.config);
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.loading() && !frontend.failed() && snapshot(f.config) == before,
                "Replacement did not honor its saved flag or rewrote unchanged preferences");
        click(frontend, frontend.loading()->buttons, "onboarding_return", 100);
        require(frontend.login() && f.shared->preferences->firstTime() == true,
                "Return did not use the replacement preference decision");
    }
    {
        auto f = fixture(false, "arrival");
        std::ofstream(f.active / "Opaque.usr") << "opaque";
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.login() && frontend.failed() && frontend.login()->controls.messages.visible() &&
                    !frontend.session() && fs::is_empty(f.config), "Invalid destination silently selected a screen");
        fs::remove(f.active / "Opaque.usr");
        click(frontend, frontend.login()->controls.buttons, "msgbox_yes", 100);
        frontend.update(101);
        require(frontend.login() && f.shared->preferences->firstTime() == true,
                "Startup retry did not pass a fresh roster observation to the entry");
    }
    for (const bool replacement : {false, true}) {
        auto f = fixture(true, replacement ? "input-shortcut" : "");
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.login() && !frontend.failed(), "Input fixture did not start at Login");
        if (!replacement) {
            const auto &catalog = f.shared->content->catalogs();
            auto &messages = frontend.login()->controls.messages;
            const auto body = catalog.lookup("en", "hacker-elite:ui.retirement.unavailable.body");
            messages.show(catalog.lookup("en", "hacker-elite:login.retire.title"), body, 0);
            const bool repaint = frontend.redrawOnTimeout();
            frontend.update(10000);
            require(repaint && !frontend.redrawOnTimeout() && messages.text() == body.message.text,
                    "Login did not request the final caption frame or kept requesting idle frames");
            draw(frontend);
        }
        SDL_Event close{};
        close.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
        close.window.windowID = SDL_GetWindowID(window.get()) + 1;
        frontend.event(close, 100);
        require(!frontend.closeRequested(), "Another window's close request reached the frontend");

        SDL_Event shortcut{};
        shortcut.type = SDL_EVENT_KEY_DOWN;
        shortcut.key.windowID = SDL_GetWindowID(window.get());
        shortcut.key.key = SDLK_F12;
        shortcut.key.repeat = true;
        frontend.event(shortcut, 101);
        require(!frontend.closeRequested(), "Repeated F12 closed the frontend");
        shortcut.key.repeat = false;
        frontend.event(shortcut, 102);
        require(frontend.closeRequested() != replacement && !frontend.failed(),
                "Selected frontend input rule did not control the close shortcut");
        close.window.windowID = SDL_GetWindowID(window.get());
        frontend.event(close, 103);
        require(frontend.closeRequested() && frontend.failed() == replacement,
                "A replacement intercepted the required platform close request");
    }
    {
        auto f = fixture(false, "bad-input");
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.loading() && !frontend.failed(), "Invalid route fixture did not start at Loading");
        click(frontend, frontend.loading()->buttons, "onboarding_return", 100);
        require(frontend.failed() && frontend.login() && !frontend.closeRequested(),
                "An invalid input destination lost the original event or targeted an inactive screen");
        SDL_Event quit{};
        quit.type = SDL_EVENT_QUIT;
        frontend.event(quit, 101);
        require(frontend.closeRequested(), "Native input recovery lost application quit");
    }
    for (const bool invalid : {false, true}) {
        auto f = fixture(false, invalid ? "bad-wake" : "wake");
        Frontend frontend(*window, *renderer, *f.shared, 0);
        auto *const loading = frontend.loading();
        require(loading && !frontend.failed(), "Wake policy fixture did not start at Loading");
        const auto before = snapshot(f.config);
        require(frontend.waitTimeout(100) == (invalid ? 16 : 7) && frontend.failed() == invalid,
                "Frontend ignored the selected wake interval or accepted a zero delay");
        require(frontend.waitTimeout(101) == 16 && frontend.loading() == loading && snapshot(f.config) == before,
                "Wake policy missed the native audio service or ran again after failure");

        SDL_Event quit{};
        quit.type = SDL_EVENT_QUIT;
        frontend.event(quit, 102);
        require(frontend.closeRequested(), "Wake policy lost the platform close request");
    }
    for (const bool invalid : {false, true}) {
        auto f = fixture(false, invalid ? "bad-redraw" : "redraw");
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.loading() && frontend.animating() && !frontend.failed(),
                "Redraw policy fixture did not start with an active Loading screen");
        require(frontend.redrawOnTimeout() == invalid && frontend.failed() == invalid,
                "Selected redraw policy was ignored or accepted a non-boolean result");
        require(frontend.redrawOnTimeout() == invalid, "Invalid redraw policy ran again after retirement");
        click(frontend, frontend.loading()->buttons, "onboarding_return", 100);
        require(frontend.login() && !frontend.closeRequested(), "Redraw policy lost input routing");
        if (!invalid) {
            auto *const login = frontend.login();
            click(frontend, login->controls.buttons, "options", 101);
            auto *const options = frontend.options();
            require(options && frontend.login() == login && frontend.redrawOnTimeout() && !frontend.failed(),
                    "Redraw policy saw the retained Login instead of the visible Options screen");
            draw(frontend);
            click(frontend, options->buttons, "options.cancel", 102);
            require(!frontend.options() && frontend.login() == login && !frontend.redrawOnTimeout(),
                    "Redraw policy did not return to Login after Options closed");
        }
    }
    {
        auto f = fixture(false, "bad-input-redraw");
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.loading() && frontend.animating() && !frontend.failed(),
                "Input redraw recovery fixture did not start with an active Loading screen");
        require(frontend.redrawOnInput() && frontend.failed() && frontend.redrawOnInput(),
                "Invalid input redraw policy did not retire to animation timing");
        require(!frontend.redrawOnTimeout(), "Input redraw recovery discarded the timeout policy");
    }
    for (const bool invalid : {false, true}) {
        auto f = fixture(true, invalid ? "bad-foreground" : "foreground-login");
        Frontend frontend(*window, *renderer, *f.shared, 0);
        auto *const login = frontend.login();
        require(login && frontend.failed() == invalid, "Foreground order did not start at Login");
        click(frontend, login->controls.buttons, "options", 100);
        auto *const options = frontend.options();
        require(options && frontend.login() == login, "Options did not retain Login");
        frontend.update(101);
        draw(frontend);
        require(frontend.waitTimeout(102) == (invalid ? 11 : 7) && frontend.redrawOnTimeout() == invalid,
                "Wake and redraw disagreed with the selected foreground screen");
        if (invalid) {
            click(frontend, options->buttons, "options.cancel", 103);
            require(!frontend.options() && frontend.login() == login && frontend.waitTimeout(104) == 7,
                    "Recovery foreground order did not deliver the Options cancel request");
        } else {
            click(frontend, login->controls.buttons, "exitgame", 103);
            require(frontend.closeRequested() && !frontend.failed(), "Selected Login did not receive its Exit request");
        }
    }
    {
        auto f = fixture(false, "bad-update");
        Frontend frontend(*window, *renderer, *f.shared, 0);
        auto *loading = frontend.loading();
        require(loading && !frontend.failed(), "Invalid frame fixture failed before its first update");
        const auto before = snapshot(f.config);
        frontend.update(101);
        require(frontend.failed() && frontend.loading() == loading && loading->messages.visible() &&
                    snapshot(f.config) == before, "An invalid frontend order lost startup state or saved a preference");
        loading->messages.close();
        frontend.update(102);
        require(!loading->messages.visible(), "Invalid frontend order ran again after retirement");
        click(frontend, loading->buttons, "onboarding_return", 103);
        require(frontend.login() && f.shared->preferences->firstTime() == false,
                "Native recovery lost the route back to Login");
    }
    {
        auto f = fixture(true, "rejected");
        const auto before = snapshot(f.config);
        Frontend frontend(*window, *renderer, *f.shared, 0);
        auto *owner = frontend.loading();
        require(owner && owner->messages.visible() && frontend.failed() && snapshot(f.config) == before,
                "A failed preference decision lost the published destination or applied a fallback flag");
        click(frontend, owner->buttons, "msgbox_yes", 100);
        frontend.update(101);
        require(frontend.loading() == owner && owner->messages.visible() && snapshot(f.config) == before,
                "Preference decision retry lost its owner or changed settings");
    }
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
        auto f = fixture();
        std::ofstream(f.config / "preferences.json") << "invalid-settings";
        const auto before = snapshot(f.config);
        Frontend frontend(*window, *renderer, *f.shared, 0);
        frontend.update(10000);
        require(frontend.login()->controls.messages.visible(), "Missing startup retry feedback");
        click(frontend, frontend.login()->controls.buttons, "msgbox_no", 10001);
        frontend.update(10002); frontend.update(20000);
        require(frontend.login() && !frontend.loading() && !frontend.login()->controls.messages.visible()
            && snapshot(f.config) == before, "Startup dismissal retried, defaulted or rewrote settings");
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
                    f.shared->content->catalogs().lookup(f.shared->locale, "hacker-elite:preferences.startup.failed").message.text,
                "Startup error was lost behind roster feedback");
        fs::rename(hidden, f.active);
        click(frontend, frontend.login()->controls.buttons, "msgbox_yes", 20001);
        frontend.update(20002);
        require(frontend.loading() && f.shared->preferences->firstTime() == true, "Corrected roster could not retry");
    }
    {
        auto f = fixture(true);
        f.shared->locale = "fr";
        f.shared->localized = true;
        Frontend frontend(*window, *renderer, *f.shared, 0);
        fs::remove(f.config / "preferences.json");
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
        fs::remove(f.config / "preferences.json");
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
        auto f = fixture(false, "loading-failed");
        Frontend frontend(*window, *renderer, *f.shared, 0);
        require(frontend.login() && frontend.failed() && fs::is_empty(f.config),
                "Failed loading preparation persisted first-time or replaced login");
    }
    {
        auto f = fixture(true);
        Frontend frontend(*window, *renderer, *f.shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
        click(frontend, frontend.login()->controls.buttons, "newgame",Test::initialTime(Test::onboardingTime(Test::bootTime(100))));
        Test::finishInitialLoading(frontend,Test::initialTime(Test::onboardingTime(Test::bootTime(100))));
        click(frontend, frontend.about()->buttons, "publicserver_ok", Test::onboardingTime(Test::bootTime(102)));
        frontend.update(Test::onboardingTime(Test::bootTime(1102)));
        click(frontend, frontend.publicMenu()->buttons, "publicserver_option1", Test::onboardingTime(Test::bootTime(1103)));
        click(frontend, frontend.membership()->buttons, "publicserver_continue", Test::onboardingTime(Test::bootTime(1104)));
        auto input = frontend.registration()->input();
        require(input->replace("registration_name", "Agent") &&
                    input->replace("registration_password", "startup-private-key") &&
                    input->replace("registration_password2", "startup-private-key"),
                "Registration fixture failed");
        click(frontend, frontend.registration()->buttons, "registration_done", Test::onboardingTime(Test::bootTime(1105)));
        click(frontend, frontend.gateway()->buttons, "nearestgateway_location 0", Test::onboardingTime(Test::bootTime(1106)));
        fs::copy(f.active, root / "restart-selected-active", fs::copy_options::recursive);
        fs::copy(f.config, root / "restart-selected-config", fs::copy_options::recursive);
        click(frontend, frontend.explanation()->buttons, "gateway_done", Test::onboardingTime(Test::bootTime(1107)));
        Test::finishGatewayConnection(frontend,Test::onboardingTime(Test::bootTime(1107)));
        require(frontend.boot() && frontend.session() && f.shared->preferences->firstTime() == false,
                "Gateway publication did not clear first-time");
        Test::finishGatewayBoot(frontend,Test::bootTime(1107));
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
        auto saved = f.shared->sessions->load(frontend.session()->profile, *f.shared->content);
        require(saved.has_value(), "Missing completed restart fixture");
        saved->state.worldNextUpdate = 0;
        const auto expected = encodeSessionRecord(saved->state, *f.shared->content);
        std::ofstream output(root / "restart-expected.state", std::ios::binary);
        output.write(reinterpret_cast<const char *>(expected.data()), static_cast<std::streamsize>(expected.size()));
        output.close();
        require(bool(output), "Cannot write restart expectation");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "Lua startup, restart/preferences, transition flags and retained preference retry passed\n";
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
