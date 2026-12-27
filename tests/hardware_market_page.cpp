// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "sdl_wide_main.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <ranges>

using namespace HackerElite;
namespace {
void require(bool valid, const char *reason) {
    if (!valid) throw std::runtime_error(reason);
}
void sdl(bool valid) { require(valid, SDL_GetError()); }
std::string utf8(const std::filesystem::path &path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}
std::vector<WorldEvent> hardwareEvents(const SessionState &state) {
    std::vector<WorldEvent> found;
    for (const auto &event : state.worldSchedule->events)
        if (isHardwareEvent(worldEventKind(event))) found.push_back(event);
    return found;
}
void deferOtherEvents(SessionState &state, std::uint32_t until) {
    for (auto &event : state.worldSchedule->events) {
        if (isHardwareEvent(worldEventKind(event))) continue;
        event.date = until;
        if (worldEventKind(event) == WorldEventKind::LoanInterest) state.loanInterestNext = until;
    }
    std::ranges::sort(state.worldSchedule->events, {}, [](const auto &event) {
        return std::pair{event.date, event.sequence};
    });
}
void deviceJourney(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared,
                   GameSession &session, bool custom) {
    auto &state = *session.state();
    state.gateway.upgrades.push_back("HUD_ConnectionAnalysis");
    state.gateway.upgrades.push_back("HUD_LANView");
    Desktop desktop(renderer, shared, session, state, 0, Desktop::Entry::Restored);
    desktop.start(0);
    require(desktop.buttons().get("hud_analyser") && desktop.buttons().get("hud_lanview"),
            "An installed HUD upgrade was unavailable");
    std::uint32_t now = 1000;
    const auto click = [&](std::string_view id, bool hover = false) {
        const auto button = desktop.buttons().get(id);
        if (!button) throw std::runtime_error("Missing gateway device control: " + std::string(id));
        SDL_Event event{};
        float x = 0, y = 0;
        sdl(SDL_RenderCoordinatesToWindow(&renderer, button->bounds.x + 2.f, button->bounds.y + 2.f, &x, &y));
        if (hover) {
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.windowID = SDL_GetWindowID(&window);
            event.motion.x = x;
            event.motion.y = y;
        } else {
            event.type = SDL_EVENT_MOUSE_BUTTON_UP;
            event.button.windowID = SDL_GetWindowID(&window);
            event.button.button = SDL_BUTTON_LEFT;
            event.button.x = x;
            event.button.y = y;
        }
        desktop.event(event, ++now);
    };
    const auto launch = [&](std::string_view program, unsigned category = 2) {
        click("hud_software");
        desktop.update(now += 600);
        click("hud_swmenu " + std::to_string(category), true);
        desktop.update(now += 600);
        for (const auto &row : desktop.buttons().drawing()) {
            if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with(program)) {
                click(row.button->id());
                const auto task = session.tasks()->record(session.tasks()->selected());
                require(task && task->title == program, "Installed program did not launch from Software");
                return std::to_string(task->handle.instance);
            }
        }
        throw std::runtime_error(std::string(program) + " was absent from the Software menu");
    };

    click("okbutton 0 0 127.0.0.1");
    desktop.update(now += 1000);
    const auto reopen = [&] {
        desktop.update(++now);
        require(bool(desktop.buttons().get("svb_priority 0")), "Gateway device has no CPU row");
        desktop.buttons().activate("svb_priority 0");
        desktop.update(++now);
        require(!desktop.takeError(), "CPU reopen rejected the Gateway device route");
    };
    const auto sensor = "motionsensor_main " + launch("Motion_Sensor");
    if (custom) {
        require(!desktop.buttons().get(sensor), "Deferred indicator appeared on launch");
        reopen();
    }
    const auto sensorButton = desktop.buttons().get(sensor);
    const SDL_Rect expected = custom ? SDL_Rect{277, 35, 43, 7} : SDL_Rect{280, 20, 40, 5};
    require(sensorButton && SDL_RectsEqual(&sensorButton->bounds, &expected) &&
                sensorButton->tooltip == "Shows the status of the Motion Sensor on your gateway",
            "Motion Sensor did not open with its selected layout and initial tooltip");
    reopen();
    require(desktop.buttons().get(sensor) == sensorButton, "CPU reopen replaced the indicator");
    const auto pixel = [&](int x, int y) {
        desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer, nullptr),
                                                                          SDL_DestroySurface);
        require(bool(pixels), "Could not read the motion indicator");
        Uint8 r, g, b, a;
        sdl(SDL_ReadSurfacePixel(pixels.get(), x, y, &r, &g, &b, &a));
        sdl(SDL_RenderPresent(&renderer));
        return std::array{int(r), int(g), int(b)};
    };
    require(pixel(expected.x + 3, expected.y + 2) ==
                (custom ? std::array{32, 64, 96} : std::array{51, 51, 51}),
            "Motion Sensor did not apply its initial color");
    state.speed = 3;
    state.gateway.proximity = 2;
    desktop.update(now += 150);
    const auto tooltip = custom ? "Movement detected" : "There is more than one person near your gateway";
    require(state.speed == (custom ? 2u : 1u) && desktop.buttons().get(sensor) == sensorButton &&
                sensorButton->tooltip == tooltip,
            "Motion change did not update the existing indicator and apply the selected speed");
    require(pixel(expected.x + 3, expected.y + 2) ==
                (custom ? std::array{64, 128, 192} : std::array{255, 77, 77}),
            "Busy motion indicator did not apply its selected color");
    click(sensor);
    require(!desktop.buttons().get(sensor) && !session.tasks()->first("Motion_Sensor"),
            "Closing the indicator left the sensor driver running");

    const auto before = state.gateway;
    auto nuke = launch("Gateway_Nuke");
    const auto confirmation = desktop.buttons().get("gatenuke_title " + nuke);
    const SDL_Rect titleBounds = custom ? SDL_Rect{66, 20, 116, 15} : SDL_Rect{40, 20, 107, 15};
    require(confirmation && SDL_RectsEqual(&confirmation->bounds, &titleBounds) &&
                confirmation->caption == (custom ? "Confirm?" : "Nuke Gateway?"),
            "Gateway dialog ignored the selected confirmation layout");
    reopen();
    require(desktop.buttons().get(confirmation->id()) == confirmation, "CPU reopen replaced the confirmation");
    click("gatenuke_yes " + nuke);
    desktop.update(now += 500);
    const std::string_view armedCaption = custom ? "Continue?" : "Are you sure?";
    require(!confirmation->caption.empty() && confirmation->caption != armedCaption &&
                armedCaption.starts_with(confirmation->caption),
            "Armed caption did not honor its selected reveal timing");
    desktop.update(now += 400);
    require(state.gateway == before && confirmation->caption == armedCaption &&
                desktop.buttons().get(confirmation->id()) == confirmation,
            "The first confirmation changed the gateway or replaced the title control");
    click("gatenuke_no " + nuke);
    require(state.gateway == before && !session.tasks()->first("Gateway_Nuke"), "No did not cancel the driver");

    const auto installed = std::ranges::find(state.gateway.security, "Gateway Self Destruct");
    require(installed != state.gateway.security.end(), "Gateway Nuke driver opened without the test device");
    state.gateway.security.erase(installed);
    nuke = launch("Gateway_Nuke");
    click("gatenuke_yes " + nuke);
    click("gatenuke_yes " + nuke);
    const auto missingTitle = desktop.buttons().get("gatenuke_title " + nuke);
    const std::string_view missingCaption = custom ? "Device absent" : "No explosives found";
    desktop.update(now += 700);
    require(missingTitle && !missingTitle->caption.empty() && missingTitle->caption != missingCaption &&
                missingCaption.starts_with(missingTitle->caption),
            "Missing-device caption did not honor its selected reveal timing");
    desktop.update(now += 450);
    require(missingTitle->caption == missingCaption &&
                !state.gateway.selfDestructed && state.gateway.files == before.files,
            "A driver without the physical device changed the gateway");
    click("gatenuke_yes " + nuke);
    require(!session.tasks()->first("Gateway_Nuke"), "Missing-device confirmation did not close");

    state.gateway.security = before.security;
    const auto services = std::ranges::find(state.links, "128.185.0.8");
    require(services != state.links.end(), "Missing Internal Services link for the disconnect check");
    click("linksscreen_link " + std::to_string(services - state.links.begin()));
    for (unsigned i = 0; i < 15 && desktop.buttons().get("dialler.number"); ++i)
        desktop.update(now += 110);
    require(state.connected, "Gateway self destruct fixture could not dial Internal Services");
    state.gateway.instanceId = 7;
    const auto balance = state.account.balance;
    const auto oldFiles = state.gateway.files.entries();
    nuke = launch("Gateway_Nuke");
    click("gatenuke_yes " + nuke);
    click("gatenuke_yes " + nuke);
    const auto atSlot = [&](std::int32_t slot, std::string_view title) {
        const auto *file = state.gateway.files.atMemory(slot);
        return file && file->data.title == title;
    };
    require(state.gateway.selfDestructed && state.gateway.instanceId == 8 && state.account.balance == balance &&
                state.gateway.proximity == 0 &&
                !state.connected && state.route == std::vector<std::string>{"127.0.0.1"} &&
                state.gateway.security.empty() && state.gateway.upgrades.empty() &&
                state.gateway.definition == "Gateway ALPHA       " &&
                state.gateway.cpus == std::vector<std::uint32_t>{custom ? 80u : 60u} &&
                state.gateway.memory == 24 && state.gateway.modem == 1 &&
                atSlot(14, "File_Copier") && atSlot(15, "File_Deleter") && atSlot(17, "Tutorial") &&
                !session.tasks()->first("Gateway_Nuke") && !desktop.buttons().get("hud_analyser") &&
                !desktop.buttons().get("hud_lanview"),
            "Confirmed self destruct did not replace the gateway and restore starter files");
    for (const auto &file : oldFiles)
        require(!file || !state.gateway.files.find(file->id), "Replacement reused an old file identity");
    require(decodeSessionRecord(encodeSessionRecord(state, *shared.content), state.profile, *shared.content).sameWorld(state),
            "Replacement gateway state did not round trip");
    require(!desktop.takeError(), "Gateway device reported a controller error");

    click("disconnectedscreen_click 0 127.0.0.1");
    desktop.update(now += 1000);
    require(state.gateway.files.insert({"Revelation", 2, 3, 0, 0, 2.5f, 10}).has_value(),
            "Could not stage Revelation in gateway memory");
    state.gateway.proximity = 2;
    const auto infectedGateway = state.gateway;
    const auto destructionSecond = custom ? 13u : 11u;
    state.campaignState.set(baseCampaignOwner, "revelation-released", 1);
    (void)desktop.takeSoundCommands();
    launch("Revelation", 10);
    const auto launched = session.tasks()->record(session.tasks()->selected());
    const auto row = desktop.buttons().get("svb_priority 0");
    require(launched && launched->title == "Revelation" && launched->version == 2.5f && row && row->caption == "Revelation",
            "Revelation did not select the installed version in the CPU panel");
    std::vector<std::string> launchSounds;
    for (const auto &command : desktop.takeSoundCommands()) {
        if (const auto *sound = std::get_if<PlaySound>(&command);
            sound && (sound->resource == "sounds/revelation.wav" || sound->resource == "sounds/runsoftware.wav"))
            launchSounds.push_back(sound->resource);
    }
    require(launchSounds == std::vector<std::string>{"sounds/revelation.wav", "sounds/runsoftware.wav"},
            "The manual launch did not queue both launch sounds in order");
    state.speed = 1;
    desktop.update(now = (now / 1000 + destructionSecond) * 1000);
    require(state.gateway == infectedGateway && session.tasks()->contains(launched->handle),
            "Revelation reset the gateway with the campaign release flag set");
    session.tasks()->remove(launched->handle);

    state.campaignState.set(baseCampaignOwner, "revelation-released", 0);
    const auto installFaith = [&](float version) {
        return state.gateway.files.insert({"Faith", 2, 1, 0, 0, version, 10});
    };
    const auto faithCues = [&] {
        return std::ranges::count_if(desktop.takeSoundCommands(), [](const SoundCommand &command) {
            const auto *sound = std::get_if<PlaySound>(&command);
            return sound && sound->resource == "sounds/faith.wav";
        });
    };
    const auto oldFaithFile = installFaith(1.0f);
    require(oldFaithFile.has_value(), "Could not install the older Faith executable");
    launch("Faith", 10);
    require(faithCues() == 0, "Faith played its CPU cue before receiving work");
    desktop.update(now += 110);
    desktop.messages().update(now, false);
    require(faithCues() == 1 && !session.tasks()->first("Faith") && desktop.messages().visible() &&
                desktop.messages().text() == "No Revelation task is running on this gateway.",
            "Faith did not complete with its local-only notice when Revelation was absent");
    desktop.messages().close();

    launch("Revelation", 10);
    const auto firstRelease = session.tasks()->selected();
    launch("Revelation", 10);
    const auto nextRelease = session.tasks()->selected();
    require(nextRelease != firstRelease, "The second Revelation launch reused a live handle");
    launch("Faith", 10);
    const auto oldFaith = session.tasks()->selected();
    (void)faithCues();
    desktop.update(now += 110);
    desktop.update(now += 110);
    require(faithCues() == 2 && session.tasks()->contains(oldFaith) && session.tasks()->contains(firstRelease) &&
                session.tasks()->contains(nextRelease) && !desktop.messages().visible(),
            "Older Faith did not keep waiting and playing its cue on each CPU tick");

    const float purgeVersion = custom ? 2.0f : 2.5f;
    require(state.gateway.files.erase(*oldFaithFile) && installFaith(purgeVersion).has_value(),
            "Could not install the replacement Faith executable");
    const auto preparedGateway = state.gateway;
    launch("Faith", 10);
    const auto faith = session.tasks()->record(session.tasks()->selected());
    require(faith && faith->version == purgeVersion, "Faith did not retain the installed binary32 version");
    (void)faithCues();
    desktop.update(now += 110);
    desktop.messages().update(now, false);
    require(!session.tasks()->contains(faith->handle) && !session.tasks()->contains(firstRelease) &&
                session.tasks()->contains(nextRelease) && session.tasks()->contains(oldFaith) && faithCues() == 2 &&
                state.gateway == preparedGateway && desktop.messages().visible() &&
                desktop.messages().text() == "Faith purged the local Revelation task.",
            "Faith did not purge the first running Revelation at the selected version boundary");
    session.tasks()->remove(nextRelease);
    session.tasks()->remove(oldFaith);
    desktop.messages().close();
    desktop.update(now += 15000);
    require(state.gateway == preparedGateway && !desktop.takeError(), "A purged task left a pending gateway reset");

    struct WorkCounter final : Task {
        explicit WorkCounter(unsigned &work) : work(work) {}
        void tick(std::int32_t units) override { work += units; }
        void cancel() noexcept override {}
        unsigned &work;
    };
    launch("Revelation", 10);
    launch("Faith", 10);
    unsigned laterWork = 0;
    const auto laterTask = session.tasks()->add("Later_Task", 1, std::make_unique<WorkCounter>(laterWork));
    desktop.update(now += 110);
    require(!session.tasks()->first("Revelation") && !session.tasks()->first("Faith") &&
                session.tasks()->contains(laterTask) && laterWork == 0,
            "Faith's purge left work on a task whose index shifted behind the current CPU turn");
    desktop.update(now += 110);
    require(laterWork > 0 && state.gateway == preparedGateway, "The shifted task did not resume on the next CPU cycle");
    session.tasks()->remove(laterTask);
    desktop.messages().close();

    launch("Revelation", 10);
    const auto resetAt = (now / 1000 + destructionSecond) * 1000;
    desktop.update(now = resetAt - 100);
    require(state.gateway == preparedGateway && session.tasks()->first("Revelation"),
            "Revelation reset the gateway before its selected whole-second deadline");
    desktop.update(now = resetAt);
    require(state.gateway.selfDestructed && state.gateway.instanceId == 9 && state.gateway.proximity == 0 &&
                state.gateway.cpus == std::vector<std::uint32_t>{custom ? 80u : 60u} &&
                state.gateway.security.empty() && state.gateway.files != preparedGateway.files &&
                atSlot(14, "File_Copier") && atSlot(15, "File_Deleter") && atSlot(17, "Tutorial") &&
                !state.connected && !session.tasks()->first("Revelation") &&
                desktop.buttons().get("disconnectedscreen_click 0 127.0.0.1"),
            "Revelation did not replace the gateway and retire at its deadline without an installed device");
    desktop.update(now += 1000);
    require(state.gateway.instanceId == 9 && !desktop.takeError(), "Revelation repeated the reset or reported an error");
}
void gatewayLossJourney(SDL_Window &window, SDL_Renderer &renderer, CatalogLoginData &shared,
                        const OnboardingProfile &profile, bool custom) {
    Frontend front(window, renderer, shared, 0);
    std::uint32_t now = 0;
    const auto login = [&] {
        require(front.login() && front.login()->input.replace("userid_name", profile.registration.name) &&
                    front.login()->input.replace("userid_code", "irrelevant"),
                "Gateway loss fixture could not fill Login");
        SDL_Event enter{};
        enter.type = SDL_EVENT_KEY_DOWN;
        enter.key.key = SDLK_RETURN;
        enter.key.windowID = SDL_GetWindowID(&window);
        front.event(enter, ++now);
        require(front.desktop() && front.session() && !front.connectionLost(), "Profile did not open in Desktop");
    };
    const auto click = [&](ButtonManager &buttons, std::string_view id, bool hover = false) {
        const auto button = buttons.get(id);
        if (!button) throw std::runtime_error("Missing gateway loss control: " + std::string(id));
        float x = 0, y = 0;
        sdl(SDL_RenderCoordinatesToWindow(&renderer, button->bounds.x + 2.f, button->bounds.y + 2.f, &x, &y));
        SDL_Event event{};
        if (hover) {
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.windowID = SDL_GetWindowID(&window);
            event.motion.x = x;
            event.motion.y = y;
        } else {
            event.type = SDL_EVENT_MOUSE_BUTTON_UP;
            event.button.windowID = SDL_GetWindowID(&window);
            event.button.button = SDL_BUTTON_LEFT;
            event.button.x = x;
            event.button.y = y;
        }
        front.event(event, ++now);
    };
    login();
    click(front.desktop()->buttons(), "okbutton 0 0 127.0.0.1");
    const auto launch = [&] {
        auto &buttons = front.desktop()->buttons();
        click(buttons, "hud_software");
        front.update(now += 600);
        click(buttons, "hud_swmenu 2", true);
        front.update(now += 600);
        for (const auto &row : buttons.drawing()) {
            if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with("Gateway_Nuke")) {
                click(buttons, row.button->id());
                for (const auto &control : buttons.drawing())
                    if (control.button->id().starts_with("gatenuke_yes "))
                        return control.button->id().substr(std::string("gatenuke_yes ").size());
                break;
            }
        }
        throw std::runtime_error("Installed Gateway_Nuke did not open");
    };
    const auto generation = front.session()->generation;
    auto nuke = launch();
    click(front.desktop()->buttons(), "gatenuke_yes " + nuke);
    click(front.desktop()->buttons(), "gatenuke_no " + nuke);
    require(front.desktop() && front.session()->generation == generation && !front.session()->gateway.selfDestructed,
            "Cancellation changed or saved the gateway");
    nuke = launch();
    click(front.desktop()->buttons(), "gatenuke_yes " + nuke);
    click(front.desktop()->buttons(), "gatenuke_yes " + nuke);
    for (unsigned frame = 0; !front.connectionLost() && frame < 500; ++frame) {
        SDL_Delay(1);
        front.update(++now);
    }
    require(front.connectionLost() && !front.desktop() && !front.session() && !front.obituary(),
            "Confirmed destruction did not enter Connection Lost");
    auto &buttons = front.connectionLost()->buttons;
    require(buttons.get("connection_lost")->caption == " " && !buttons.get("connection_lost_mainmenu"),
            "Connection Lost did not start blank");
    const auto saved = shared.sessions->load(profile, *shared.content);
    require(saved && saved->state.gateway.selfDestructed && !saved->state.obituary &&
                saved->state.generation == generation + 1 &&
                saved->state.gateway.cpus == std::vector<std::uint32_t>{custom ? 80u : 60u},
            "Connection Lost did not save the playable replacement once");
    front.update(now += 4000);
    require(buttons.get("connection_lost")->caption == " " && !buttons.get("connection_lost_mainmenu"),
            "Connection Lost revealed at the four-second equality boundary");
    for (unsigned tick = 0; tick < 300 && buttons.get("connection_lost")->caption == " "; ++tick)
        front.update(now += 100);
    require(buttons.get("connection_lost")->caption != " " && !buttons.get("connection_lost_mainmenu"),
            "Connection Lost did not start revealing before Return");
    front.update(now += 4000);
    require(buttons.get("connection_lost")->caption == "Connection to the gateway lost.",
            "Connection Lost did not finish revealing its caption");
    require(!buttons.get("connection_lost_mainmenu"), "Return appeared within four seconds of the caption");
    front.update(now += 1000);
    click(buttons, "connection_lost_mainmenu");
    require(front.login() && !front.session() && !front.connectionLost(), "Return did not reach Login");
    login();
    require(!front.session()->gateway.selfDestructed &&
                front.desktop()->buttons().get("messagescreen_click 0 127.0.0.1"),
            "Reopening did not consume the flag and show Upgrade complete");
    require(front.session()->connected && front.session()->route.back() == "234.773.0.666",
            "Reopening did not connect to the Uplink Public Access Server");
}
void journey(SDL_Window &window, SDL_Renderer &renderer, const std::filesystem::path &root,
             const std::filesystem::path &icu, const std::filesystem::path &base,
             const std::filesystem::path &font, bool custom) {
    const auto profiles = root / (custom ? "custom-profiles" : "default-profiles");
    std::filesystem::create_directory(profiles);
    std::vector<std::string> arguments{"test", "--login", "macos", utf8(root), utf8(icu), utf8(base),
                                       "--profiles", utf8(profiles), "--fallback", utf8(font), "--locale", "en"};
    if (custom)
        arguments.insert(arguments.end(), {"--pack", utf8(root / "custom"), "--pack", utf8(root / "parts"),
                                           "--pack", utf8(root / "sensor-view"), "--pack", utf8(root / "confirmation-view"),
                                           "--pack", utf8(root / "device-router"), "--dev-pack", utf8(base)});
    std::vector<char *> argv;
    for (auto &value : arguments) argv.push_back(value.data());
    auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
    const auto &content = *shared->content;
    OnboardingProfile profile{{"Hardware Agent", "private-hardware-test-key"}, {3, true},
        OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)};
    require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
            "Could not complete authored profile");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    auto initial = createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                 SessionRandom(12345));
    initial.bootComplete = true;
    initial.speed = 1;
    initial.account.balance = 10000;
    initial.gateway.proximity = 0;
    const auto file = initial.gateway.files.insert({"Hardware test data", 1, 2});
    require(file.has_value(), "Test data could not be installed");
    const auto bank = initial.gateway.files;
    shared->sessions->save(initial, content);
    const auto restore = [&](GameSession &session) {
        auto opening = prepareSession(*shared->sessions, content, profile, {}, {}, nullptr, shared->resources->reader());
        session.publish(opening, content);
    };
    std::vector<WorldEvent> pending;
    auto expected = initial.account.balance;
    std::uint32_t date = 0;
    const auto warningDelay = custom ? 60u : 48600u;
    const auto installDelay = custom ? 90u : 50400u;
    {
        GameSession session;
        restore(session);
        auto &state = *session.state();
        date = state.date;
        deferOtherEvents(state, date + 172800);
        Desktop desktop(renderer, *shared, session, state, 0, Desktop::Entry::Restored);
        desktop.start(0);
        std::uint32_t now = 1000;
        const auto advance = [&](unsigned elapsed) {
            desktop.update(now += elapsed);
            desktop.draw();
            sdl(SDL_RenderPresent(&renderer));
        };
        const auto moveTo = [&](float x, float y) {
            SDL_FPoint point;
            sdl(SDL_RenderCoordinatesToWindow(&renderer, x, y, &point.x, &point.y));
            SDL_Event event{};
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.windowID = SDL_GetWindowID(&window);
            event.motion.x = point.x;
            event.motion.y = point.y;
            desktop.event(event, ++now);
            return point;
        };
        const auto mouseButton = [&](SDL_FPoint point, Uint32 type) {
            SDL_Event event{};
            event.type = type;
            event.button.windowID = SDL_GetWindowID(&window);
            event.button.button = SDL_BUTTON_LEFT;
            event.button.x = point.x;
            event.button.y = point.y;
            desktop.event(event, ++now);
        };
        const auto click = [&](std::string_view id) {
            auto button = desktop.buttons().get(id);
            if (!button) throw std::runtime_error("Missing " + std::string(id) + ": " + desktop.takeError().value_or("no controller error"));
            const auto point = moveTo(button->bounds.x + 2.f, button->bounds.y + 2.f);
            mouseButton(point, SDL_EVENT_MOUSE_BUTTON_DOWN);
            mouseButton(point, SDL_EVENT_MOUSE_BUTTON_UP);
        };
        require(!session.hasHardwareMarketAccess(content), "Disconnected session has hardware authority");
        click("okbutton 0 0 127.0.0.1");
        advance(1000);
        const auto link = std::ranges::find(state.links, "128.185.0.8");
        require(link != state.links.end(), "Missing Internal Services link");
        click("linksscreen_link " + std::to_string(link - state.links.begin()));
        for (unsigned i = 0; i < 15 && desktop.buttons().get("dialler.number"); ++i)
            advance(110);
        click("useridscreen_code 0");
        advance(5000);
        click("useridscreen_proceed");
        advance(1500);
        require(session.hasHardwareMarketAccess(content), "Internal Services did not grant hardware authority");
        click("menuscreentext 3 7 128.185.0.8");
        advance(1);
        const auto boundsOf = [&](std::string_view id) {
            auto button = desktop.buttons().get(id);
            require(bool(button), "A hardware screen control is missing");
            return button->bounds;
        };
        const auto selector = [&] {
            const auto cpu = boundsOf("hardware_market_category_cpu");
            const auto memory = boundsOf("hardware_market_category_memory");
            const auto modem = boundsOf("hardware_market_category_modem");
            const auto security = boundsOf("hardware_market_category_security");
            const auto back = boundsOf("hardware_market_menu");
            require(cpu.x == 80 && cpu.y == 180 && memory.x == 280 && memory.y == 180 &&
                        modem.x == cpu.x && modem.y == 230 && security.x == memory.x && security.y == 230 &&
                        back.x == memory.x && back.y == 320,
                    "Hardware selector does not have two category columns with the return below the right column");
            require(!desktop.buttons().get("hardware_market_order") && !desktop.buttons().get("hardware_market_cpu_60"),
                    "The selector exposed purchase controls");
        };
        selector();
        const auto readFrame = [&] {
            desktop.draw();
            auto frame = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
            sdl(bool(frame));
            return frame;
        };
        const auto ink = shared->assets->theme.color("DefaultText").rgb();
        const auto matchingPixels = [&](SDL_Surface &frame, SDL_Rect bounds, Rgb color) {
            int count = 0;
            for (int y = bounds.y; y < bounds.y + bounds.h; ++y)
                for (int x = bounds.x; x < bounds.x + bounds.w; ++x) {
                    Uint8 r, g, b, a;
                    sdl(SDL_ReadSurfacePixel(&frame, x, y, &r, &g, &b, &a));
                    if (std::abs(int(r) - color.r) <= 3 && std::abs(int(g) - color.g) <= 3 &&
                        std::abs(int(b) - color.b) <= 3)
                        ++count;
                }
            return count;
        };
        const auto textPixels = [&](SDL_Surface &frame, SDL_Rect bounds) {
            return matchingPixels(frame, {bounds.x + 8, bounds.y + 3, bounds.w - 16, bounds.h - 6}, ink);
        };
        const auto frame = readFrame();
        const auto symbolColor = shared->assets->theme.color("PanelBorder").rgb();
        const auto menuInk = shared->assets->theme.color("MenuText").rgb();
        constexpr std::array options{
            std::pair{"hardware_market_category_cpu", "Browse processor upgrades"},
            std::pair{"hardware_market_category_memory", "Browse memory upgrades"},
            std::pair{"hardware_market_category_modem", "Browse modem upgrades"},
            std::pair{"hardware_market_category_security", "Browse security upgrades"},
            std::pair{"hardware_market_menu", "Return to Internal Services"},
        };
        for (std::size_t i = 0; i < options.size(); ++i) {
            const auto &[id, tip] = options[i];
            const auto icon = boundsOf(id);
            const SDL_Rect imagePixels{icon.x + 8, icon.y + 8, 16, 16};
            const auto imageColor = [&](std::uint8_t green) -> Rgb {
                return {static_cast<std::uint8_t>(50 + 30 * i), green, static_cast<std::uint8_t>(210 - 16 * i)};
            };
            const auto captionId = std::string(id) + "_caption";
            const auto label = boundsOf(captionId);
            require(icon.w == 32 && icon.h == 32 && label.x > icon.x + icon.w && label.y == icon.y,
                    "A hardware icon and caption did not occupy separate adjacent bounds");
            require(matchingPixels(*frame, label, menuInk) > 8, "A hardware selector caption did not render");
            require(matchingPixels(*frame, imagePixels, imageColor(70)) == 256,
                    "The installed normal-state hardware bitmap did not render");
            moveTo(530.f, 420.f);
            click(captionId);
            require(desktop.buttons().tooltip().empty(), "A passive hardware caption requested a tooltip");
            selector();
            const auto point = moveTo(icon.x + 16.f, icon.y + 16.f);
            require(desktop.buttons().tooltip() == tip, "A hardware icon did not request its tooltip");
            require(matchingPixels(*readFrame(), imagePixels, imageColor(125)) == 256,
                    "The installed hover-state hardware bitmap did not render");
            mouseButton(point, SDL_EVENT_MOUSE_BUTTON_DOWN);
            require(matchingPixels(*readFrame(), imagePixels, imageColor(180)) == 256,
                    "The installed pressed-state hardware bitmap did not render");
            mouseButton(moveTo(530.f, 420.f), SDL_EVENT_MOUSE_BUTTON_UP);
        }
        const auto exitIcon = boundsOf("hardware_market_menu");
        moveTo(exitIcon.x + 16.f, exitIcon.y + 16.f);
        advance(1500);
        const auto tooltip = desktop.buttons().get("tooltip");
        require(tooltip && tooltip->caption == "Return to Internal Services" && tooltip->bounds.y == 753,
                "The hardware icon tooltip did not reveal in the bottom bar");
        require(textPixels(*readFrame(), tooltip->bounds) > 8, "The hardware icon tooltip did not render");
        moveTo(530.f, 420.f);
        require(desktop.buttons().tooltip().empty() && tooltip->caption == " ",
                "Leaving the hardware icon for blank space did not clear the tooltip");
        const auto start = encodeSessionRecord(state, content);
        click("hardware_market_category_security");
        require(desktop.buttons().get("hardware_market_back") && desktop.buttons().get("hardware_market_order") &&
                    !desktop.buttons().get("hardware_market_category_security") &&
                    desktop.buttons().get("hardware_market_security_1")->caption == "Gateway Self Destruct  20000c" &&
                    desktop.buttons().get("hardware_market_security_2")->caption == "Gateway Motion Sensor  10000c",
                "Security did not open its two offers in native order");
        click("hardware_market_security_2");
        advance(2000);
        require(desktop.buttons().get("hardware_market_details")->caption.starts_with("Gateway Motion Sensor\n\n"),
                "The selected device did not reveal its description");
        if (!custom) {
            while (state.gateway.files.insert({"Memory filler", 1, 1})) {}
            const auto full = encodeSessionRecord(state, content);
            click("hardware_market_order");
            require(encodeSessionRecord(state, content) == full &&
                        desktop.buttons().get("hardware_market_details")->caption.starts_with("Free at least 1Gq"),
                    "A security order with no room for the driver changed the world");
            state.gateway.files = bank;
        }
        click("hardware_market_back");
        selector();

        const auto selectorButton = desktop.buttons().get("hardware_market_category_modem");
        click("hardware_market_category_modem");
        require(desktop.buttons().get("hardware_market_modem_4") && !desktop.buttons().get("hardware_market_cpu_60") &&
                    !desktop.buttons().get("hardware_market_memory_8"),
                "Modem listing contains another category");
        constexpr std::array modemRows{
            std::pair{1, "Modem ( 1 Gq / s )  1000c"},
            std::pair{2, "Modem ( 2 Gq / s )  2000c"},
            std::pair{4, "Modem ( 4 Gq / s )  4000c"},
            std::pair{6, "Modem ( 6 Gq / s )  6000c"},
            std::pair{8, "Modem ( 8 Gq / s )  8000c"},
            std::pair{10, "Modem ( 10 Gq / s )  10000c"},
        };
        for (const auto &[bandwidth, caption] : modemRows) {
            const auto row = desktop.buttons().get("hardware_market_modem_" + std::to_string(bandwidth));
            require(row && row->caption == caption, "The modem row differs from the native sale title or cost");
        }
        click("hardware_market_order");
        require(encodeSessionRecord(state, content) == start, "Order without selection changed the world");
        click("hardware_market_modem_4");
        advance(2000);
        const auto &modemDetails = desktop.buttons().get("hardware_market_details")->caption;
        require(modemDetails.starts_with("Modem ( 4 Gq / s )\n\n") &&
                    modemDetails.ends_with("A midrange modem with a modest price."),
                "The selected modem did not reveal its sale title and model description");
        click("hardware_market_order");
        require(encodeSessionRecord(state, content) == start, "Over-capacity modem changed the world");
        const auto retiredOffer = desktop.buttons().get("hardware_market_modem_4");
        SDL_Event escape{};
        escape.type = SDL_EVENT_KEY_DOWN;
        escape.key.windowID = SDL_GetWindowID(&window);
        escape.key.key = SDLK_ESCAPE;
        escape.key.repeat = true;
        desktop.event(escape, ++now);
        require(desktop.buttons().contains(retiredOffer), "Holding Escape left the category");
        escape.key.repeat = false;
        desktop.event(escape, ++now);
        selector();
        require(desktop.buttons().contains(selectorButton), "Back rebuilt the hardware selector");
        require(!desktop.buttons().contains(retiredOffer) && encodeSessionRecord(state, content) == start,
                "Leaving a category retained a sale control or changed the world");

        click("hardware_market_category_cpu");
        const auto details = desktop.buttons().get("hardware_market_details");
        require(details && details->caption.empty(), "CPU market opened with a selected item");
        const auto inexpensive = desktop.buttons().get("hardware_market_cpu_20");
        const auto expensive = desktop.buttons().get("hardware_market_cpu_200");
        require(inexpensive && expensive && expensive->caption.find("12000c") != std::string::npos,
                "CPU market did not expose its price column");
        const auto up = boundsOf("hardware_market_scroll_up");
        const auto down = boundsOf("hardware_market_scroll_down");
        const auto orderButton = boundsOf("hardware_market_order");
        const auto backButton = boundsOf("hardware_market_back");
        require(desktop.buttons().get("hardware_market_order")->caption == "Purchase" &&
                    desktop.buttons().get("hardware_market_back")->caption == "Exit Market",
                "Hardware market action labels do not match the native labels");
        const auto body = details->bounds;
        require(inexpensive->bounds.x == 20 && inexpensive->bounds.y == 50 && inexpensive->bounds.h == 17 &&
                    expensive->bounds.y - inexpensive->bounds.y == 6 * 20 && up.y == inexpensive->bounds.y &&
                    up.x == down.x && up.x >= inexpensive->bounds.x + inexpensive->bounds.w &&
                    down.y + down.h < body.y && body.x == inexpensive->bounds.x && body.y == 290 &&
                    body.h == 110 && orderButton.x >= body.x + body.w && orderButton.y == body.y &&
                    backButton.x == orderButton.x && backButton.y + backButton.h == body.y + body.h,
                "Hardware market controls do not follow the table, rail, details and side actions layout");
        const auto marketFrame = readFrame();
        require(textPixels(*marketFrame, {20, 30, 330, 15}) > 8 &&
                    textPixels(*marketFrame, {354, 30, 72, 15}) > 8,
                "Hardware market did not render both column headers above its first row");
        for (const auto arrow : {up, down}) {
            require(matchingPixels(*marketFrame, {arrow.x + 2, arrow.y + 2, arrow.w - 4, arrow.h - 4}, symbolColor) > 5,
                    "A hardware market scroll arrow did not render");
        }
        require(matchingPixels(*marketFrame, {up.x, up.y + up.h + 2, 1, down.y - up.y - up.h - 4}, symbolColor) > 30 &&
                    matchingPixels(*marketFrame, {body.x, body.y, body.w, 1}, symbolColor) > 100,
                "Hardware market did not render the right rail or the details border");
        require(textPixels(*marketFrame, inexpensive->bounds) > 8 && textPixels(*marketFrame, expensive->bounds) == 0,
                "Hardware prices did not dim the unaffordable row");
        if (!custom) {
            click("hardware_market_scroll_down");
            require(desktop.buttons().contains(inexpensive) && details->caption.empty(),
                    "A short hardware list scrolled beyond its available offers");
        }
        moveTo(expensive->bounds.x + 2.f, expensive->bounds.y + 2.f);
        require(desktop.buttons().tooltip() == "View item details", "A dimmed offer did not request its tooltip");
        advance(1500);
        const auto offerTooltip = desktop.buttons().get("tooltip");
        require(offerTooltip && offerTooltip->caption == "View item details" && details->caption.empty(),
                "A dimmed offer did not show its tooltip without selecting the row");
        click("hardware_market_cpu_200");
        require(details->caption.empty(), "Selecting an item skipped the details reveal");
        advance(1000);
        const auto partial = details->caption;
        require(partial.find("200 GHz CPU") != std::string::npos, "Unaffordable rows cannot reveal details");
        advance(1000);
        require(details->caption.starts_with(partial) && details->caption.size() > partial.size() &&
                    details->caption == "200 GHz CPU\n\nAn accelerated processor for time-critical workloads.",
                "The selected CPU did not reveal its heading and model description in two seconds");
        require(textPixels(*readFrame(), {body.x, body.y + 22, body.w, body.h - 22}) > 8,
                "The selected offer description did not render below its heading");
        require(encodeSessionRecord(state, content) == start, "Browsing hardware changed the world");

        if (custom) {
            click("hardware_market_cpu_20");
            advance(2000);
            const auto selectedBeforeScroll = details->caption;
            require(!desktop.buttons().get("hardware_market_cpu_309"), "The viewport exceeded twelve rows");
            for (int i = 0; i < 5; ++i) click("hardware_market_scroll_down");
            require(!desktop.buttons().contains(inexpensive) && !desktop.buttons().get("hardware_market_cpu_20") &&
                        desktop.buttons().get("hardware_market_cpu_309") && details->caption == selectedBeforeScroll,
                    "Scrolling did not clamp or preserve the selected offer");
            click("hardware_market_cpu_309");
            advance(2000);
            require(details->caption == "309 GHz CPU\n\nFits a free slot or replaces the slowest installed processor.",
                    "A replacement catalogue model had no description fallback");
            click("hardware_market_scroll_up");
            require(!desktop.buttons().get("hardware_market_cpu_309"), "Scrolling up did not move one row");
        }
        click("hardware_market_back");
        selector();
        click("hardware_market_category_memory");
        const auto memoryDetails = desktop.buttons().get("hardware_market_details");
        for (const int amount : {8, 16}) {
            const auto capacity = std::to_string(amount);
            click("hardware_market_memory_" + capacity);
            advance(2000);
            require(memoryDetails->caption == capacity + " Gq memory\n\nAdds " + capacity + " Gigaquads of storage.",
                    "The selected memory offer did not reveal its own storage capacity");
        }
        click("hardware_market_back");
        selector();

        if (custom) {
            const auto reload = [&](const char *manifest) {
                std::filesystem::copy_file(root / manifest, root / "parts/manifest.json",
                                           std::filesystem::copy_options::overwrite_existing);
                SDL_Event event = escape;
                event.key.key = SDLK_F5;
                desktop.event(event, ++now);
            };
            const auto original = desktop.buttons().get("hardware_market_category_cpu");
            const auto before = encodeSessionRecord(state, content);
            reload("replacement.json");
            require(!desktop.buttons().contains(original) && boundsOf("processors").x == 40,
                    "Reload kept the original hardware selector");
            const auto processors = desktop.buttons().get("processors");
            click("bad_category");
            const auto diagnostic = desktop.takeError().value_or("");
            require(diagnostic.find("rejected category preview") != diagnostic.npos && desktop.messages().visible() &&
                        desktop.buttons().contains(processors) && !desktop.buttons().get("partial") &&
                        encodeSessionRecord(state, content) == before,
                    "Rejected category replaced the selector or changed the world");
            click("msgbox_close");
            click("processors");
            const auto offer = desktop.buttons().get("part_0");
            require(offer && offer->caption == "250c", "Replacement did not start at the first price");
            const auto track = boundsOf("scrollbar parts");
            mouseButton(moveTo(track.x + 2.f, track.y + 1.f), SDL_EVENT_MOUSE_BUTTON_DOWN);
            moveTo(track.x + 2.f, track.y + track.h - 1.f);
            require(offer->caption == "100c", "Dragging the replacement scrollbar did not reach the added offers");
            mouseButton(moveTo(track.x + 30.f, track.y - 15.f), SDL_EVENT_MOUSE_BUTTON_UP);
            click("scrolldown parts");
            require(offer->caption == "777c", "Replacement lost the selected gameplay provider's price");
            click("part_0");
            const auto preview = desktop.buttons().get("preview");
            require(preview && preview->caption == "Processors", "Edited preview did not select the offer");
            click("buy");
            const auto error = desktop.takeError().value_or("no diagnostic");
            if (error.find("rejected hardware preview") == error.npos)
                throw std::runtime_error("Unexpected hardware order error: " + error);
            require(desktop.messages().visible() && desktop.buttons().contains(offer) &&
                        preview->caption == "Processors" && encodeSessionRecord(state, content) == before,
                    "Failed preview published feedback, debit or delivery");
            click("msgbox_close");
            reload("original.json");
            selector();
            require(!desktop.buttons().contains(offer), "Reload retained the replacement offer");
        }

        const auto order = [&](std::string_view category, std::string_view id, int price) {
            const auto count = hardwareEvents(state).size();
            click(std::string("hardware_market_category_") + std::string(category));
            click("hardware_market_order");
            require(state.account.balance == expected && hardwareEvents(state).size() == count,
                    "A new category retained the previous selection");
            click(id);
            click("hardware_market_order");
            expected -= price;
            require(state.account.balance == expected && hardwareEvents(state).size() == count + 2,
                    "Order failed to charge exactly once and enqueue both stages");
            click("hardware_market_back");
            selector();
        };
        if (!custom) state.account.balance = expected = 50000;
        const auto oldCpus = state.gateway.cpus;
        order("cpu", "hardware_market_cpu_60", custom ? 777 : 1000);
        if (!custom) {
            auto stale = session.prepareHardwarePurchase(HardwareKind::Cpu, 80, content);
            order("memory", "hardware_market_memory_8", 3000);
            const auto memoryOrdered = encodeSessionRecord(state, content);
            bool rejected = false;
            try {
                session.commitHardwarePurchase(stale, content);
            } catch (const std::runtime_error &) {
                rejected = true;
            }
            require(rejected && encodeSessionRecord(state, content) == memoryOrdered,
                    "Stale order replaced a competing purchase");
            order("memory", "hardware_market_memory_8", 3000);
            order("modem", "hardware_market_modem_2", 2000);
            order("security", "hardware_market_security_2", 10000);
            order("security", "hardware_market_security_1", 20000);
            order("security", "hardware_market_security_2", 10000);
            const auto before = encodeSessionRecord(state, content);
            click("hardware_market_category_cpu");
            click("hardware_market_cpu_200");
            click("hardware_market_order");
            require(encodeSessionRecord(state, content) == before, "Insufficient credits changed the world");
            click("hardware_market_back");
            selector();
        }
        require(state.gateway.cpus == oldCpus && state.gateway.files == bank && state.gateway.modem == 1,
                "Ordering installed hardware prematurely");
        pending = hardwareEvents(state);
        const auto count = pending.size() / 2;
        for (std::size_t i = 0; i < count; ++i) {
            const auto &warning = pending[i];
            const auto &install = pending[i + count];
            require(warning.pack && install.pack &&
                        worldEventKind(warning) == WorldEventKind::HardwareWarning && warning.date == date + warningDelay &&
                        worldEventKind(install) == WorldEventKind::HardwareInstall && install.date == date + installDelay &&
                        hardwareEventOrder(warning) == hardwareEventOrder(install),
                    "Captured warning, delivery or purchase values differ from the contract");
        }
        click("hardware_market_menu");
        require(desktop.buttons().get("menuscreentext 3 7 128.185.0.8") && !desktop.buttons().get("hardware_market_order"),
                "Leaving the market retained its controls");
        require(!desktop.takeError(), "Hardware market reported a controller error");
        session.save(*shared->sessions, content);
        if (!custom) {
            const auto packed = shared->sessions->load(profile, content);
            require(packed && hardwareEvents(packed->state) == pending,
                    "Saved hardware pack events changed order or payload");
            auto legacy = packed->state;
            for (auto &event : legacy.worldSchedule->events) {
                const auto kind = worldEventKind(event);
                if (!isHardwareEvent(kind)) continue;
                event.hardware = hardwareEventOrder(event);
                event.kind = kind;
                event.pack.reset();
            }
            shared->sessions->save(legacy, content);
            const auto selected = shared->sessions->load(profile, content);
            require(selected && selected->state.generation == legacy.generation &&
                        selected->state.worldSchedule == legacy.worldSchedule,
                    "Storage did not select the legacy hardware order fixture");
        }
    }
    const auto count = pending.size() / 2;
    std::size_t messagesBeforeFill = 0;
    {
        GameSession session;
        restore(session);
        auto &state = *session.state();
        require(!state.connected && hardwareEvents(state) == pending && state.account.balance == expected,
                "Reopening changed pending work or its payment");
        const auto mailCount = state.messages.size();
        Desktop desktop(renderer, *shared, session, state, 0, Desktop::Entry::Restored);
        desktop.start(0);
        const auto sweep = [&](std::uint32_t time, std::uint32_t uiTime) {
            state.date = time;
            state.worldNextUpdate = 0;
            desktop.update(uiTime);
            desktop.draw();
            sdl(SDL_RenderPresent(&renderer));
        };
        sweep(date + warningDelay, 1000);
        require(state.messages.size() == mailCount && hardwareEvents(state) == pending, "Warning arrived at equality");
        sweep(date + warningDelay + 1, 1100);
        require(state.messages.size() == mailCount + count && state.gateway.proximity == int(count) &&
                    state.gateway.files == bank && hardwareEvents(state).size() == count &&
                    state.messages.back().subject.key.ends_with("warning.subject"),
                "Warning did not publish its mail and technician proximity");
        require(desktop.buttons().get("hud_message " + std::to_string(mailCount)) && !desktop.takeError(),
                "Warning did not publish a live mail notification");
        if (custom) {
            messagesBeforeFill = state.messages.size();
            auto notice = state.messages.back();
            while (state.messages.size() < 256) {
                notice.id = state.mail->nextMessageId++;
                state.messages.push_back(notice);
            }
        }
        session.save(*shared->sessions, content);
    }
    {
        GameSession session;
        restore(session);
        auto &state = *session.state();
        require(state.gateway.proximity == int(count) && hardwareEvents(state).size() == count &&
                    state.messages.back().subject.key.ends_with("warning.subject"), "Warning checkpoint was not saved");
        auto mailCount = state.messages.size();
        const auto sweep = [&](std::uint32_t time) {
            state.date = time;
            state.worldNextUpdate = 0;
            auto next = session.prepareWorldUpdate();
            session.commitSecurity(next);
        };
        sweep(date + installDelay);
        require(hardwareEvents(state).size() == count && state.messages.size() == mailCount, "Delivery occurred at equality");
        if (custom) {
            require(mailCount == 256 && hardwareEvents(state) == std::vector{pending.back()},
                    "Restore changed the full inbox or its paid installation");
            const auto requireRollback = [&](std::uint32_t time) {
                state.date = time;
                state.worldNextUpdate = 0;
                const auto before = encodeSessionRecord(state, content);
                const auto saved = shared->sessions->load(profile, content);
                bool refused = false;
                try {
                    (void)session.prepareWorldUpdate();
                } catch (const std::runtime_error &) {
                    refused = true;
                }
                const auto unchanged = shared->sessions->load(profile, content);
                require(refused && encodeSessionRecord(state, content) == before &&
                            saved && unchanged && saved->record == unchanged->record,
                        "A rejected installation changed the paid order, hardware, inbox or saved profile");
            };
            requireRollback(date + installDelay + 1);
            require(session.deleteInboxMessage(session.revision(), mailCount - 1, state.messages.back().id),
                    "Could not free an inbox slot for the pending installation");
            mailCount = state.messages.size();
            requireRollback(date + installDelay + 2);
        }
        sweep(date + installDelay + (custom ? 3 : 1));
        require(hardwareEvents(state).empty() && state.gateway.cpus == std::vector<std::uint32_t>{60} &&
                    state.gateway.proximity == 0 && state.messages.size() == mailCount + count,
                "Delivery did not replace the CPU, retire events and restore proximity");
        if (!custom) {
            require(state.gateway.security == std::vector<std::string>{"Gateway Motion Sensor", "Gateway Self Destruct"} &&
                        std::ranges::any_of(state.gateway.files.entries(), [](const auto &entry) {
                            return entry && entry->data == FileData{"Motion_Sensor", 2, 1, 0, 0, 1.f, 2};
                        }) && std::ranges::any_of(state.gateway.files.entries(), [](const auto &entry) {
                            return entry && entry->data == FileData{"Gateway_Nuke", 2, 1, 0, 0, 1.f, 2};
                        }) && state.messages.back().subject.key.ends_with("security-refunded.subject"),
                    "Contending security orders did not install both devices and refund the third");
            require(state.gateway.memory == 32 && state.gateway.files.memory().size() == 32 && state.gateway.modem == 2 &&
                        state.gateway.files.find(*file) && state.gateway.files.nextId() == bank.nextId() + 2 &&
                        std::ranges::equal(bank.memory(), state.gateway.files.memory() | std::views::take(bank.memory().size()),
                            [](int previous, int current) { return previous == -1 || previous == current; }) &&
                        state.account.balance == expected + 13000 &&
                        state.messages[mailCount + 2].subject.key.ends_with("refunded.subject"),
                    "Memory race/refund, file identity or modem delivery changed");
        } else {
            require(state.account.balance == expected && state.gateway.files == bank,
                    "Custom price or unrelated hardware changed at delivery");
        }
        sweep(date + installDelay + 2);
        require(state.messages.size() == mailCount + count, "A delivered order replayed");
        require(decodeSessionRecord(encodeSessionRecord(state, content), profile, content).sameWorld(state),
                "Installed hardware and notices did not round trip");
        if (custom) {
            state.messages.erase(state.messages.begin() + messagesBeforeFill, state.messages.end() - 1);
            state.gateway.security = {"Gateway Motion Sensor", "Gateway Self Destruct"};
            require(state.gateway.files.insert({"Motion_Sensor", 2, 1, 0, 0, 1.f, 2}) &&
                        state.gateway.files.insert({"Gateway_Nuke", 2, 1, 0, 0, 1.f, 2}),
                    "Could not stage the installed drivers for the replacement rule check");
        }
        session.save(*shared->sessions, content);
    }
    GameSession devices;
    restore(devices);
    deviceJourney(window, renderer, *shared, devices, custom);
    gatewayLossJourney(window, renderer, *shared, profile, custom);
}
} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
    SDL_SetMainReady();
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5) return 2;
        sdl(SDL_Init(SDL_INIT_VIDEO));
        struct Quit { ~Quit() { SDL_Quit(); } } quit;
        std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
            SDL_CreateWindow("Hardware market", 1024, 768, 0), SDL_DestroyWindow);
        sdl(bool(window));
        std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
            SDL_DestroyRenderer);
        sdl(bool(renderer));
        sdl(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
        for (const auto custom : {false, true})
            journey(*window, *renderer, argv[1], argv[2], argv[3], argv[4], custom);
        std::cout << "Authenticated hardware orders, warning and installation across saved checkpoints passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
