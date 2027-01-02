// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/world_population.h"
#include "app/frontend.h"
#include "debug/log.h"
#include "initial_loading_fixture.h"
#include "desktop_input.h"
#include "gateway_connection_fixture.h"
#include "game/session_creation.h"
#include "game/game_date_text.h"
#include "game/company_world.h"
#include "game/mission_generation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "scripts/program.h"
#include <SDL3/SDL_main.h>
#include <fstream>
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
        if (entry.path().filename() == "saves" && entry.is_directory()) continue;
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
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &fallback, bool quicksaves) {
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
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        std::vector<fs::path> packs{base};
        if (!variant.empty())
            packs.push_back(root / ("restore-" + std::string(variant)));
        if (badBoot)
            packs.push_back(root / "boot-fixtures/bad-start");
        if (!navigation.empty())
            packs.push_back(root / ("restore-desktop-" + std::string(navigation)));
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        return shared;
    };
    std::optional<SessionState> preparedFixture;
    std::string fixtureGameplay;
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
            if (!preparedFixture || fixtureGameplay != shared.content->sha256()) {
                const auto map = loadSessionMask(*shared.content, *shared.resources, true);
                const CompanyWorldSource source{[&] { return map; },
                    [&](std::string_view key) { return shared.resources->read(key); }};
                auto opening = prepareSession(*shared.sessions, *shared.content, profile,
                    [&](ScriptCancellation stop) {
                        return createSession(*shared.content, profile, map, SessionRandom(12345),
                                             std::move(stop), SessionCreationFacts::PendingWorld);
                    }, {}, &source, shared.resources->reader());
                preparedFixture = *opening.state();
                fixtureGameplay = shared.content->sha256();
            }
            // Restore scenarios share a synthetic complete world, then bind their
            // own checkpoint and observed Player fields. Generation and missing
            // upgrades have separate contracts. The Frontend new-session handoff
            // remains exercised separately.
            auto state = *preparedFixture;
            state.profile = profile;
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
    const auto defaultQuicksaves = [&] {
        auto shared = sharedData();
        const auto profile = put(*shared, "Quicksaves", true, true, true);
        const auto other = put(*shared, "OtherSlots", true, true, true);
        const auto &storage = *shared->sessions;
        const auto &content = *shared->content;
        Frontend frontend(*window, *renderer, *shared, 0);
        proceed(frontend, "Quicksaves", 100);
        require(frontend.desktop() && frontend.session(), "Quicksave fixture did not reopen");
        const auto date = frontend.session()->date;
        const auto timestamp = formatGameDate(content.catalogs(), "en", GameDate(date)).longText.message.text;
        const auto before = snapshot(root / "active");
        const auto map = frontend.desktop()->buttons().get("worldmap_smallmap")->bounds;
        for (unsigned i = 0; i < 5; ++i) {
            const auto slot = frontend.desktop()->buttons().get("hud_quicksave " + std::to_string(i));
            require(slot && slot->bounds.w == 15 && slot->bounds.h == 15 && slot->bounds.y == map.y &&
                        slot->bounds.x + slot->bounds.w < map.x &&
                        slot->tooltip == "Quicksave slot " + std::to_string(i + 1),
                    "Empty slot has the wrong tooltip or bounds");
        }
        auto slotControl = frontend.desktop()->buttons().get("hud_quicksave 0");
        const auto hoverSlot = [&](std::uint32_t now) {
            SDL_Event event{};
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.windowID = SDL_GetWindowID(window.get());
            check(SDL_RenderCoordinatesToWindow(renderer.get(), slotControl->bounds.x + 7, slotControl->bounds.y + 7,
                                                &event.motion.x, &event.motion.y));
            frontend.event(event, now);
            require(frontend.desktop()->buttons().tooltip() == slotControl->tooltip,
                    "Quicksave slot did not publish its subtitle on hover");
        };
        hoverSlot(100);
        const auto pixel = [&] {
            frontend.draw(0);
            const SDL_Rect sample{slotControl->bounds.x + 7, slotControl->bounds.y + 7, 1, 1};
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
                SDL_RenderReadPixels(renderer.get(), &sample), SDL_DestroySurface);
            check(bool(surface));
            std::array<Uint8, 3> bytes{};
            check(SDL_ReadSurfacePixel(surface.get(), 0, 0, &bytes[0], &bytes[1], &bytes[2], nullptr));
            return bytes;
        };
        const auto empty = pixel();
        desktopClick(frontend, "hud_quicksave 0", 101);
        slotControl = frontend.desktop()->buttons().get("hud_quicksave 0");
        const auto saved = storage.quicksaves(profile);
        require(saved[0] && saved[0]->date == date && saved[0]->savedAt > 0 &&
                    frontend.desktop()->buttons().get("msgbox_title")->caption == "Agent State Save - " + timestamp &&
                    slotControl->tooltip.find(timestamp) != std::string::npos &&
                    slotControl->tooltip.find(" UTC)") != std::string::npos &&
                    storage.quicksaves(other) == QuicksaveSlots{} && snapshot(root / "active") == before,
                "Quicksave lost its timestamps, crossed profiles or changed the normal save");
        desktopClick(frontend, "msgbox_choice 0", 102);
        hoverSlot(103);
        require(pixel() != empty, "Filled and empty slot interiors are visually identical");
        frontend.update(2000);
        desktopClick(frontend, "hud_mainmenu", 2001);
        require(frontend.login() && !frontend.session(), "Quicksave fixture could not log off");
        proceed(frontend, "Quicksaves", 2100);
        const auto current = frontend.session()->generation;
        const auto currentDate = frontend.session()->date;
        const auto afterLogoff = snapshot(root / "active");
        require(currentDate != date && slotControl != frontend.desktop()->buttons().get("hud_quicksave 0"),
                "Quicksave fixture did not reopen a newer state");
        desktopClick(frontend, "hud_quicksave 0", 2101);
        desktopClick(frontend, "msgbox_choice 3", 2102);
        require(storage.quicksaves(profile) == saved, "Cancel changed the saved slot");
        desktopClick(frontend, "hud_quicksave 1", 2103);
        desktopClick(frontend, "msgbox_choice 0", 2104);
        const auto previous = storage.quicksaves(profile)[1];
        desktopClick(frontend, "hud_quicksave 0", 2105);
        desktopClick(frontend, "msgbox_choice 0", 2106);
        require(frontend.desktop() && frontend.session()->date == date && frontend.session()->generation == current &&
                    !frontend.session()->connected && snapshot(root / "active") == afterLogoff,
                "Quickload failed to restore a prior state without replacing the normal record");
        desktopClick(frontend, "hud_quicksave 1", 2107);
        desktopClick(frontend, "msgbox_choice 1", 2108);
        desktopClick(frontend, "msgbox_choice 0", 2109);
        const auto replaced = storage.quicksaves(profile);
        require(replaced[1] && replaced[1]->date == date, "Replace did not use the quickloaded state");
        try {
            storage.deleteQuicksave(1, previous.value(), profile, content);
            throw std::runtime_error("A stale slot selection deleted its replacement");
        } catch (const SessionStorageError &error) {
            require(error.code() == SessionStorageCode::Stale && storage.quicksaves(profile) == replaced,
                    "Stale deletion changed the replacement or returned the wrong error");
        }
        desktopClick(frontend, "hud_quicksave 1", 2110);
        auto newer = frontend.desktop()->quicksaveSnapshot();
        newer.date = currentDate;
        storage.saveQuicksave(1, replaced[1], newer, content);
        const auto changed = storage.quicksaves(profile);
        desktopClick(frontend, "msgbox_choice 2", 2111);
        require(!frontend.desktop()->messages().errorReference().empty() && storage.quicksaves(profile) == changed,
                "A pending Delete choice removed the new contents of a slot");
        desktopClick(frontend, "msgbox_close", 2112);
        desktopClick(frontend, "hud_quicksave 1", 2113);
        desktopClick(frontend, "msgbox_choice 2", 2114);
        require(!storage.quicksaves(profile)[1] && storage.quicksaves(profile)[0] == saved[0] &&
                    frontend.desktop()->buttons().get("hud_quicksave 1")->tooltip == "Quicksave slot 2",
                "Delete changed another slot or retained the filled indicator");

        const auto path = fs::directory_iterator(root / "active" / "saves")->path() / "1.quick";
        fs::create_directory(path.parent_path() / "5.quick");
        const auto obstructed = storage.quicksaves(profile);
        require(obstructed[0] == saved[0] && obstructed[4] && !obstructed[4]->date,
                "An unreadable slot hid another slot");
        {
            std::ofstream corrupt(path, std::ios::binary | std::ios::trunc);
            corrupt << "damaged";
            require(bool(corrupt), "Could not corrupt quicksave fixture");
        }
        auto *desktop = frontend.desktop();
        desktopClick(frontend, "hud_quicksave 0", 2115);
        require(desktop->buttons().get("msgbox_title")->caption == "Unreadable quicksave",
                "The dialog used the old slot header");
        desktopClick(frontend, "msgbox_choice 0", 2116);
        require(frontend.desktop() == desktop && frontend.session()->date == date &&
                    !desktop->messages().errorReference().empty() && snapshot(root / "active") == afterLogoff &&
                    desktop->buttons().get("msgbox_title")->caption == "Quicksave unavailable",
                "Corrupt quickload replaced the desktop, changed files or lost its error reference");
        std::cout << "Quickload dialog reference=" << desktop->messages().errorReference() << '\n';
        desktopClick(frontend, "msgbox_close", 2117);
        desktopClick(frontend, "hud_mainmenu", 2118);
        const auto loggedOff = storage.load(profile, content);
        require(frontend.login() && loggedOff && loggedOff->state.generation == current + 1 && loggedOff->state.date == date,
                "Normal save after quickload reused the outdated generation");
        return profile;
    };
    if (quicksaves) {
        const auto profile = defaultQuicksaves();
        {
            auto custom = sharedData();
            custom->content = std::make_unique<const ContentSet>(ContentSet::load(
                {base, root / "restore-moved-slots", root / "custom-quicksave-feedback"}, &custom->data));
            const auto &storage = *custom->sessions;
            Frontend alternate(*window, *renderer, *custom, 0);
            proceed(alternate, "Quicksaves", 2200);
            const auto unchanged = storage.quicksaves(profile);
            desktopClick(alternate, "custom-slot", 2201);
            auto &messages = alternate.desktop()->messages();
            require(messages.visible() && storage.quicksaves(profile) == unchanged,
                    "Replacement could not defer an empty-slot save");
            desktopClick(alternate, "msgbox_choice 0", 2202);
            require(!messages.visible() && storage.quicksaves(profile) == unchanged,
                    "Replacement cancel triggered a write");
            desktopClick(alternate, "custom-slot", 2203);
            desktopClick(alternate, "msgbox_choice 1", 2204);
            require(!messages.errorReference().empty() && storage.quicksaves(profile) == unchanged &&
                        alternate.desktop()->buttons().get("msgbox_title")->caption == "Keep slot two",
                    "Invalid save confirmation reached storage");
            std::cout << "Confirmation reference=" << messages.errorReference() << '\n';
        }
        {
            auto shared = sharedData();
            const auto pack = root / "reload-slots";
            shared->developmentPacks = {base, pack};
            const auto profile = put(*shared, "ReloadSlots", true, true, true);
            const auto &storage = *shared->sessions;
            Frontend frontend(*window, *renderer, *shared, 0);
            proceed(frontend, profile.registration.name, 100);
            desktopClick(frontend, "hud_quicksave 0", 101);
            desktopClick(frontend, "msgbox_choice 0", 102);
            const auto before = storage.quicksaves(profile);
            const auto normal = snapshot(root / "active");
            const auto source = Detail::readFile(root / "quicksave_reload.lua", maxScriptSourceBytes);
            std::uint32_t now = 102;
            using enum ScriptKind;
            using Test::Scenario::Args;
            using Test::Scenario::text;
            Test::Scenario::Snapshots<std::shared_ptr<Button>> controls;
            Test::Scenario::Snapshots<QuicksaveSlots> saves;
            const auto control = [&](Args a) {
                return frontend.desktop()->buttons().get(text(a[0]));
            };
            ScriptProgram reload(std::string(source.begin(), source.end()), "quicksave_reload.lua", {
                {"edit", {String}, Nil, [&](Args a) -> ScriptValue {
                    fs::copy_file(pack / (Test::Scenario::leaf(text(a[0])) + ".json"), pack / "manifest.json",
                                  fs::copy_options::overwrite_existing);
                    return {};
                }},
                {"reload", {}, Nil, [&](Args) -> ScriptValue {
                    SDL_Event event{};
                    event.type = SDL_EVENT_KEY_DOWN;
                    event.key.windowID = SDL_GetWindowID(window.get());
                    event.key.key = SDLK_F5;
                    event.key.mod = SDL_KMOD_CTRL | SDL_KMOD_SHIFT | SDL_KMOD_ALT;
                    frontend.event(event, ++now);
                    return {};
                }},
                {"click", {String}, Nil, [&](Args a) -> ScriptValue {
                    desktopClick(frontend, text(a[0]), ++now);
                    return {};
                }},
                {"down", {String}, Nil, [&](Args a) -> ScriptValue {
                    const auto button = control(a);
                    require(bool(button), "Missing quicksave control");
                    SDL_Event event{};
                    event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
                    event.button.windowID = SDL_GetWindowID(window.get());
                    event.button.button = SDL_BUTTON_LEFT;
                    check(SDL_RenderCoordinatesToWindow(renderer.get(), button->bounds.x + 7, button->bounds.y + 7,
                                                        &event.button.x, &event.button.y));
                    frontend.event(event, ++now);
                    return {};
                }},
                {"control", {String}, Integer, [&](Args a) { return controls.capture(control(a)); }},
                {"exists", {String}, Boolean, [&](Args a) { return bool(control(a)); }},
                {"caption", {String}, String, [&](Args a) {
                    const auto button = control(a);
                    require(bool(button), "Missing quicksave caption");
                    return button->caption;
                }},
                {"saved_date", {Integer}, Integer, [&](Args a) {
                    const auto slot = std::get<std::int64_t>(a[0]);
                    require(slot > 0 && std::uint64_t(slot) <= before.size(), "Invalid quicksave test slot");
                    return std::int64_t(storage.quicksaves(profile).at(slot - 1).value().date);
                }},
                {"saves", {}, Integer, [&](Args) { return saves.capture(storage.quicksaves(profile)); }},
                {"tooltip", {String}, String, [&](Args a) {
                    const auto button = control(a);
                    require(bool(button), "Missing quicksave tooltip");
                    return button->tooltip;
                }},
                {"modal", {}, Boolean, [&](Args) { return frontend.desktop()->messages().visible(); }},
                {"dismiss", {}, Nil, [&](Args) -> ScriptValue { frontend.desktop()->messages().close(); return {}; }},
                {"unchanged", {}, Boolean, [&](Args) { return storage.quicksaves(profile) == before; }},
            });
            std::get<std::monostate>(reload.invoke("run"));
            const auto after = storage.quicksaves(profile);
            require(after[0] == before[0] && after[1] && after[1]->date == frontend.session()->date &&
                        snapshot(root / "active") == normal,
                    "Quicksave reload changed the normal record or wrote the wrong slot");
        }
        removeAgent("ReloadSlots");
        removeAgent("OtherSlots");
        removeAgent("Quicksaves");
        fs::remove_all(root / "active" / "saves");
        require(snapshot(root / "active") == original, "Quicksaves changed unrelated agent data");
        return;
    }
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
            Frontend restarted(*window, *renderer, *shared, Test::onboardingTime(0));
            proceed(restarted, "Selected", Test::onboardingTime(100));
            require(restarted.explanation() != nullptr, "Restart did not repeat supported selected restoration");
            click(restarted, restarted.explanation()->buttons.get("gateway_done")->bounds, Test::onboardingTime(200));
            Test::finishGatewayConnection(restarted,Test::onboardingTime(200));
            require(restarted.boot() && restarted.session() && restarted.session()->generation == 1 &&
                        restarted.session()->messages.size() == 1,
                    "Restored explanation did not continue through connection into one initialized session");
            leave(restarted, 300);
        }
        removeAgent("Selected");
    }
    {
        auto shared = sharedData({}, "fr");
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
    for (const std::string_view feedback : {"", "opening-feedback", "invalid-opening-feedback"}) {
        auto shared = sharedData();
        if (!feedback.empty())
            shared->content = std::make_unique<const ContentSet>(ContentSet::load(
                {base, root / "boot-fixtures" / feedback}, &shared->data));
        put(*shared, "UnreadableSave", true);
        const auto blocked = root / "active/UnreadableSave.state0";
        fs::create_directory(blocked);
        Frontend frontend(*window, *renderer, *shared, 0);
        proceed(frontend, "UnreadableSave", 100);
        require(frontend.login() && !frontend.session() && fs::is_directory(blocked) &&
                    frontend.login()->controls.messages.errorReference().starts_with("HE-"),
                "Unreadable save was replaced or lost its error reference");
        auto &messages = frontend.login()->controls.messages;
        messages.update(10000, false);
        const auto body = feedback.empty() ? "session.open.changed" :
            feedback == "opening-feedback" ? "session.open.desktop-failed" : "session.open.failed";
        require(messages.text() == shared->content->catalogs().lookup("en", "hacker-elite:" + std::string(body)).message.text,
                "Unreadable save did not publish the selected or fallback reason");
        if (feedback.empty()) std::cout << "Load dialog reference=" << messages.errorReference() << '\n';
        fs::remove(blocked);
        if (!feedback.empty()) {
            proceed(frontend, "UnreadableSave", 10100);
            require(frontend.boot() && frontend.session(), "Feedback replacement prevented Login retry");
            leave(frontend, 10200);
        }
        removeAgent("UnreadableSave");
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
        require(frontend.login()->controls.messages.errorReference().starts_with("HE-"),
                "Session-open failure dialog lost its reference");
        std::cout << "Session-open dialog reference=" << frontend.login()->controls.messages.errorReference() << '\n';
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
        require(frontend.loading() && !frontend.onboardingProfile() && !frontend.session(),"New User retained failed restore state on loading entry");
        Test::finishInitialLoading(frontend,200);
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
        // This scenario checks one resumed clock step, without due world work.
        for (auto &event : saved.worldSchedule->events) {
            event.date += 86400;
            if (isLoanInterestEvent(event)) saved.loanInterestNext = event.date;
        }
        saved.worldNextUpdate = saved.date + 100000;
        SessionRandom advanced(saved.randomSeed);
        advanced.draw(0, 0);
        saved.randomSeed = advanced.state();
        saved.links.pop_back();
        saved.hosts.front().display = 2;
        saved.connected = true;
        saved.route = {"127.0.0.1", saved.links[0]};
        saved.savedRoute = {"127.0.0.1", saved.links[0], saved.links[1]};
        saved.draft = {"test@uplink.net", "Retained subject", "Retained draft", {}};
        shared->sessions->save(saved, *shared->content);
        auto expected = saved;
        expected.connected = false;
        expected.route = {"127.0.0.1"};
        expected.worldNextUpdate = 0;
        const auto files = snapshot(root / "active");
        fs::rename(mask, parked);
        const auto hudScript = Detail::readFile(root / "hud_header.lua", 65536);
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
            using enum ScriptKind;
            using Args = std::span<const ScriptValue>;
            ScriptProgram hud(std::string(hudScript.begin(), hudScript.end()), "hud_header.lua", {
                {"modal", {}, Boolean, [&](Args) { return frontend.desktop()->messages().visible(); }},
                {"caption", {String}, String, [&](Args a) {
                    const auto control = frontend.desktop()->buttons().get(std::get<std::string>(a[0]));
                    require(bool(control), "Missing HUD caption");
                    return control->caption;
                }},
                {"message", {}, String, [&](Args) { return std::string(frontend.desktop()->messages().text()); }},
                {"speed", {}, Integer, [&](Args) { return std::int64_t(frontend.session()->speed); }},
                {"date", {}, Integer, [&](Args) { return std::int64_t(frontend.session()->date); }},
                {"animating", {}, Boolean, [&](Args) { return frontend.animating(); }},
                {"update", {Integer}, Nil, [&](Args a) -> ScriptValue {
                    frontend.update(std::get<std::int64_t>(a[0]));
                    return {};
                }},
                {"click", {String, Integer}, Nil, [&](Args a) -> ScriptValue {
                    desktopClick(frontend, std::get<std::string>(a[0]), std::get<std::int64_t>(a[1]));
                    return {};
                }}
            });
            const std::array<ScriptValue, 2> hudArgs{restart != 0, std::int64_t(saved.date)};
            std::get<std::monostate>(hud.invoke("restored", hudArgs));
            if (!restart) {
                frontend.update(999);
                require(frontend.session()->speed == 1 && frontend.session()->date == saved.date &&
                            frontend.session()->worldNextUpdate == saved.date + 2 &&
                            frontend.session()->worldSchedule == expected.worldSchedule &&
                            snapshot(root / "active") == files,
                        "The first unpaused frame did not run a sweep at the saved date");
                frontend.update(1000);
                require(frontend.session()->worldNextUpdate == saved.date + 2,
                        "A repeat frame advanced the world sweep cursor early");
                continue;
            }
            desktopClick(frontend, "okbutton 0 0 127.0.0.1", 20001);
            require(frontend.desktop()->buttons().get("linksscreen_link 0") &&
                        !frontend.desktop()->buttons().get("dontruntutorial 0 0 127.0.0.1"),
                    "Restored acknowledgement did not open Links directly");
            draw(frontend);
            require(snapshot(root / "active") == files, "Read-only desktop restore rewrote session files");
            desktopClick(frontend, "hud_speed 3", 20002);
            frontend.update(20003);
            require(frontend.session()->speed == 3 && frontend.session()->date == saved.date + 3903 &&
                        frontend.session()->worldNextUpdate == frontend.session()->date + 2,
                    "Restored clock or first world sweep did not advance once");
            expected = *frontend.session();
            desktopClick(frontend, "hud_mainmenu", 20004);
            require(frontend.login() && !frontend.desktop() && !frontend.session(),
                    "Restored Desktop could not log off");
            expected.generation++;
            auto loggedOff = shared->sessions->load(profile, *shared->content);
            require(loggedOff && encodeSessionRecord(loggedOff->state, *shared->content) ==
                                     encodeSessionRecord(expected, *shared->content),
                    "Restored logoff lost supported state");
            const auto after = snapshot(root / "active");
            expected.worldNextUpdate = 0;
            proceed(frontend, "Booted", 20005);
            require(frontend.desktop() && !frontend.desktop()->messages().visible() &&
                        encodeSessionRecord(*frontend.session(), *shared->content) ==
                            encodeSessionRecord(expected, *shared->content) &&
                        snapshot(root / "active") == after,
                    "Logoff followed by Proceed replayed boot or changed files");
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
    {
        auto shared = sharedData("session-destination");
        const auto profile = put(*shared, "RetryRoute", true, true, true);
        const auto saved = shared->sessions->load(profile, *shared->content)->state;
        const auto files = snapshot(root / "active");
        Frontend frontend(*window, *renderer, *shared, 0);
        proceed(frontend, "RetryRoute", 100);
        require(frontend.login() && frontend.login()->controls.messages.visible() && !frontend.boot() &&
                    !frontend.desktop() && !frontend.session() && snapshot(root / "active") == files,
                "A replacement replayed boot or changed the completed save");
        proceed(frontend, "RetryRoute", 200);
        require(frontend.desktop() && !frontend.login() && !frontend.boot() && frontend.session() &&
                    encodeSessionRecord(*frontend.session(), *shared->content) == encodeSessionRecord(saved, *shared->content) &&
                    snapshot(root / "active") == files, "Destination retry did not publish the saved desktop intact");
        removeAgent("RetryRoute");
    }
    {
        auto shared = sharedData("boot-route");
        put(*shared, "BootRoute", true, true);
        const auto files = snapshot(root / "active");
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto script = Detail::readFile(root / "boot_destination.lua", maxScriptSourceBytes);
        using enum ScriptKind;
        ScriptProgram scenario(std::string(script.begin(), script.end()), "boot_destination.lua", {
            {"proceed", {Integer}, Nil, [&](auto args) -> ScriptValue {
                proceed(frontend, "BootRoute", static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                return {};
            }},
            {"screen", {}, String, [&](auto) {
                if (frontend.boot()) return std::string(frontend.boot()->operation());
                return std::string(frontend.login() ? "login" : "");
            }},
            {"session", {}, Boolean, [&](auto) { return frontend.session() != nullptr; }},
            {"save_unchanged", {}, Boolean, [&](auto) { return snapshot(root / "active") == files; }},
        });
        scenario.invoke("run");
        leave(frontend, 300);
        removeAgent("BootRoute");
    }
    for (const auto navigation : {"custom", "failed"}) {
        auto shared = sharedData({}, "fr", true, navigation);
        put(*shared, "CustomDesktop", true, true, true);
        const auto files = snapshot(root / "active");
        Frontend frontend(*window, *renderer, *shared, 0);
        proceed(frontend, "CustomDesktop", 100);
        if (std::string_view(navigation) == "custom") {
            require(frontend.desktop() && frontend.desktop()->buttons().get("text2 0 0")->caption == "Écran du Gateway",
                    "Restoration bypassed the selected gateway translation");
            desktopClick(frontend, "okbutton 0 0 127.0.0.1", 101);
            require(frontend.desktop()->buttons().get("linksscreen_link 0") != nullptr,
                    "Translated restored page could not open Links");
            draw(frontend);
        } else {
            require(frontend.login() && !frontend.session() && !frontend.onboardingProfile() && frontend.failed(),
                    "Failed restored page published a session or fell back to default");
            frontend.update(20000);
            require(frontend.login() && !frontend.desktop(), "Failed restored page retried automatically");
            frontend.login()->controls.messages.close();
            click(frontend, frontend.login()->controls.buttons.get("newgame")->bounds, 20001);
            require(frontend.loading() && !frontend.session() && !frontend.onboardingProfile(),"New User retained failed desktop state on loading entry");
            Test::finishInitialLoading(frontend,20001);
            require(frontend.about() && !frontend.session() && !frontend.onboardingProfile(),
                    "New User retained failed desktop restoration ownership");
        }
        require(snapshot(root / "active") == files, "Restored gateway page changed saved files");
        removeAgent("CustomDesktop");
    }
    {
        auto shared = sharedData("state");
        put(*shared, "RequiredState");
        const auto files = snapshot(root / "active");
        Frontend frontend(*window, *renderer, *shared, 0);
        proceed(frontend, "RequiredState", 100);
        frontend.update(20000);
        require(frontend.login() && !frontend.session() && !frontend.onboardingProfile() && !frontend.failed()
            && frontend.login()->controls.messages.text() == "This content needs saved script state, which is not supported yet. Saved files are unchanged."
            && snapshot(root / "active") == files, "Required provider state was discarded or restored");
        removeAgent("RequiredState");
    }
    // Direct consumer checks establish one-shot intent, cancellation and modal ownership.
    {
        auto shared = sharedData();
        const auto profile = put(*shared, "Intent");
        Frontend frontend(*window, *renderer, *shared, 0);
        auto &login = *frontend.login();
        LoginLoading consumer(*shared->content, "en", login.controls.buttons, login.controls.messages,
                              &*shared->onboarding);
        consumer.load("Intent", 100);
        auto request = consumer.takeRestoreRequest();
        require(request == profile && !consumer.takeRestoreRequest() && !frontend.session(),
                "Restore intent was not owned and consumed once");
        consumer.load("Intent", 200);
        consumer.load("Absent", 201);
        require(!consumer.takeRestoreRequest() && !consumer.takeResult()->succeeded(), "Failed read retained an earlier restore intent");
        consumer.load("Intent", 202);
        consumer.reportRestoreFailure("destination_failed", 203);
        require(!consumer.takeRestoreRequest() && login.controls.messages.visible(), "Failed destination left a restore pending");
        consumer.load("Intent", 204);
        consumer.cancel();
        require(!consumer.takeRestoreRequest(), "Cancellation delivered a pending restore");
        login.controls.messages.show(
            shared->content->catalogs().lookup("en", "hacker-elite:login.retire.title"),
            shared->content->catalogs().lookup("en", "hacker-elite:ui.retirement.unavailable.body"), 300);
        const auto prior = login.controls.buttons.get("msgbox_title");
        LoginLoading other(*shared->content, "en", login.controls.buttons, login.controls.messages,
                           &*shared->onboarding);
        other.load("Intent", 400);
        require(!other.takeRestoreRequest() && login.controls.buttons.get("msgbox_title") == prior,
                "Restore bypassed an unrelated modal");
        removeAgent("Intent");
    }
    {
        auto shared = sharedData();
        Frontend frontend(*window, *renderer, *shared, 0);
        const auto files = snapshot(root / "active");
        proceed(frontend, "Agent", 100);
        require(frontend.login() && !frontend.onboardingProfile() && !frontend.failed() &&
                    snapshot(root / "active") == files,
                "Legacy data restored without identity");
    }
    {
        auto shared = sharedData();
        const auto profile = put(*shared, "EarlierBuild", true, true, true);
        shared.reset();
        auto changed = sharedData("changed");
        require(changed->content->sha256() != profile.identity->sha256, "Fixture did not change selected gameplay");
        Frontend frontend(*window, *renderer, *changed, 0);
        const auto files = snapshot(root / "active");
        proceed(frontend, "EarlierBuild", 100);
        require(!frontend.login() && !frontend.failed() && frontend.session() && frontend.desktop() &&
                    frontend.session()->profile == profile && frontend.session()->age == 123 &&
                    frontend.session()->account.balance == 4567,
                "Changed gameplay prevented restoring saved agent state");
        require(snapshot(root / "active") == files,
                "Restoring older gameplay rewrote saves");
        removeAgent("EarlierBuild");
    }
    require(snapshot(root / "active") == original, "Restoration changed unrelated agent data");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "Login restoration, retry, compatibility, Code independence and C++ load ownership passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        const bool quicksaves = argc == 6 && std::string_view(argv[5]) == "--quicksaves";
        if (argc != 5 && !quicksaves)
            throw std::invalid_argument("Expected ROOT DATA BASE FONT [--quicksaves]");
        const auto path = [](const char *value) {
            const std::string_view s(value);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        const std::array<std::string, 3> debug{"login-restore-contract", "-vv", "--debug=ui,saveload"};
        Debug::configure(Debug::parseArguments(debug).configuration);
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), quicksaves);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
