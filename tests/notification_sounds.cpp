// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_tooltip.h"
#include "app/hud_notifications.h"
#include "app/frontend.h"
#include "desktop_input.h"
#include "gateway_boot_fixture.h"
#include "initial_loading_fixture.h"
#include "gateway_connection_fixture.h"
#include "audio/effect_playback.h"
#include <atomic>
#include <cmath>
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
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
template <class F> void rejects(F call) {
    try {
        call();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected notification rejection");
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
std::string utf8(const fs::path &p) {
    auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files files;
    for (const auto &e : fs::directory_iterator(root))
        files[e.path().filename()] = {Detail::readFile(e.path(), 4 * 1024 * 1024), e.last_write_time()};
    return files;
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite notifications", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en") {
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(data),   utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font), "--locale",   locale};
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("arrival-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned next = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Notice" + std::to_string(++next), "notification-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create notification fixture");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        session.state()->bootComplete = true;
    };
    const auto cues = [&](std::vector<SoundCommand> values, std::size_t count,
                          std::string_view resource = "sounds/newmail.wav", float gain = .25f) {
        require(values.size() == count, "Wrong notification arrival cue count");
        for (const auto &value : values) {
            const auto &cue = std::get<PlaySound>(value);
            require(cue.resource == resource && cue.gain == gain, "Arrival resource/gain changed");
        }
    };
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        const auto files = snapshot(root / "active");
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        HudNotifications hud(*renderer, *shared->content, "en", buttons, messages, sessionHudNotifications(model), *shared->resources, 1024, 768,
                             0);
        cues(hud.takeSoundCommands(), 0);
        hud.start();
        cues(hud.takeSoundCommands(), 2);
        cues(hud.takeSoundCommands(), 0);
        hud.update(1001, true);
        cues(hud.takeSoundCommands(), 0);
        model.speed = 0;
        auto mail = model.messages.front();
        mail.id = model.mail->nextMessageId++;
        model.messages.push_back(mail);
        hud.update(1100, false);
        require(!buttons.get("hud_message 1"), "Paused refresh created a row");
        cues(hud.takeSoundCommands(), 0);
        model.speed = 1;
        hud.update(1101, true, sessionHudNotifications(model));
        require(bool(buttons.get("hud_message 1")), "Resumed arrival did not publish");
        cues(hud.takeSoundCommands(), 1);
        hud.update(2500, true);
        cues(hud.takeSoundCommands(), 0);
        model.messages.erase(model.messages.begin());
        hud.update(2501, true, sessionHudNotifications(model));
        cues(hud.takeSoundCommands(), 0);
        require(!buttons.get("hud_message 1"), "Compaction retained the trailing row");
        hud.update(3000, true);
        cues(hud.takeSoundCommands(), 0);
        // Recreating a missing control is an arrival even when its item already exists.
        buttons.remove(buttons.get("hud_message 0"));
        hud.update(3001, true);
        cues(hud.takeSoundCommands(), 1);
        model.messages.push_back(mail);
        model.messages.back().id = model.mail->nextMessageId++;
        hud.update(3002, true, sessionHudNotifications(model));
        hud.cancel();
        cues(hud.takeSoundCommands(), 0);
        require(snapshot(root / "active") == files, "Notification cues wrote storage");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        session.state()->messages.clear();
        session.state()->missions.clear();
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        HudNotifications h(*renderer, *shared->content, "en", buttons, messages, sessionHudNotifications(*session.state()), *shared->resources,
                           1024, 768, 0);
        h.start();
        h.update(1001, true);
        cues(h.takeSoundCommands(), 0);
        require(buttons.drawing().empty(), "Empty lists created notification controls");
    }
    {
        auto shared = sharedData("bad-mission");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        const auto mission = model.missions.front();
        model.missions.clear();
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en",
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), false);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        HudNotifications hud(*renderer, *shared->content, "en", buttons, messages, sessionHudNotifications(model), *shared->resources, 1024, 768, 0);
        hud.start();
        cues(hud.takeSoundCommands(), 1);
        const auto old = buttons.get("hud_message 0");
        buttons.activate("hud_message 0");
        model.messages.push_back(model.messages.front());
        model.messages.back().id = model.mail->nextMessageId++;
        model.missions.push_back(mission);
        const auto record = encodeSessionRecord(model, *shared->content);
        const auto files = snapshot(root / "active");
        hud.update(500, true, sessionHudNotifications(model));
        require(hud.takeError() && !hud.takeError() && messages.visible() && !hud.takeRequest() &&
                    buttons.get("hud_message 0") == old && !buttons.get("hud_message 1") &&
                    !buttons.get("hud_mission 0") && encodeSessionRecord(model, *shared->content) == record,
                "Late text failure published partial rows, changed state or retained pending navigation");
        cues(hud.takeSoundCommands(), 0);
        hud.update(1000, true);
        require(old->bounds.x == 994, "Late failure stopped accepted movement");
        messages.close();
        buttons.activate("hud_message 0");
        hud.update(2000, true);
        require(!messages.visible() && !hud.takeRequest() && !buttons.get("hud_message 1"),
                "Failed notification owner retried or fell back");
        cues(hud.takeSoundCommands(), 0);
        require(snapshot(root / "active") == files, "Failed notification wrote storage");
    }
    for (const bool overflow : {false, true}) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        const auto mail = model.messages.front();
        const auto mission = model.missions.front();
        model.messages.clear();
        model.missions.clear();
        for (unsigned i = 1; i <= 256; ++i) {
            auto a = mail;
            a.id = i;
            model.messages.push_back(a);
            auto b = mission;
            b.id = i;
            model.missions.push_back(b);
        }
        model.mail->nextMessageId = 257;
        model.missionBoard->nextMissionId = 257;
        model.validate(*shared->content);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        HudNotifications h(*renderer, *shared->content, "en", buttons, messages, sessionHudNotifications(model), *shared->resources, 1024, 768, 0);
        h.start();
        if (overflow) {
            buttons.remove(buttons.get("hud_message 0"));
            h.update(1001, true);
            require(h.takeError() && !buttons.get("hud_message 0") && buttons.get("hud_mission 255"),
                    "Pending bound published a partial arrival");
            cues(h.takeSoundCommands(), 0);
            continue;
        }
        cues(h.takeSoundCommands(), 512);
        h.update(1001, true);
        cues(h.takeSoundCommands(), 0);
        buttons.remove(buttons.get("hud_message 0"));
        h.update(1002, true);
        h.cancel();
        session.reset();
        cues(h.takeSoundCommands(), 0);
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        const auto token = std::make_shared<std::atomic<bool>>(false);
        HudNotifications h(*renderer, *shared->content, "en", buttons, messages, sessionHudNotifications(*session.state()), *shared->resources,
                           1024, 768, 0, token);
        h.start();
        token->store(true);
        cues(h.takeSoundCommands(), 0);
    }
    const auto soundOrder = Detail::readFile(root / "desktop_sound_order.lua", maxScriptSourceBytes);
    for (const std::string_view variant : {"", "sound-order", "bad-sound-order"}) {
        auto shared = sharedData(variant);
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        std::uint32_t now = 0;
        Test::Scenario::DesktopInput input{renderer.get(), window.get(), &desktop, now, {}};
        auto hosts = input.bindings(shared->assets->theme, root, "");
        hosts.push_back({"take_dialog_cues", {}, ScriptKind::String, [&](auto) -> ScriptValue {
            std::string names;
            for (const auto &command : desktop.takeSoundCommands()) {
                const auto *cue = std::get_if<PlaySound>(&command);
                if (!cue || (cue->resource != "sounds/close.wav" && cue->resource != "sounds/newmail.wav")) continue;
                if (!names.empty()) names += "\n";
                names += cue->resource;
            }
            return names;
        }});
        ScriptProgram scenario(std::string(soundOrder.begin(), soundOrder.end()), "desktop_sound_order.lua", std::move(hosts));
        const std::array<ScriptValue, 2> args{variant == "sound-order", variant == "bad-sound-order"};
        scenario.invoke("run", args);
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        cues(desktop.takeSoundCommands(), 0);
        desktop.start(0);
        auto commands = desktop.takeSoundCommands();
        cues(commands, 2);
        cues(desktop.takeSoundCommands(), 0);
        struct Tap {
            std::atomic<unsigned> matches{0};
            static void SDLCALL observe(void *p, const SDL_AudioSpec *, float *samples, int bytes) {
                auto &tap = *static_cast<Tap *>(p);
                for (int i = 0; i < bytes / int(sizeof(float)); ++i)
                    if (std::abs(samples[i] - .25f) < .0001f)
                        ++tap.matches;
            }
        } tap;
        AudioOutput output;
        EffectPlayback playback(*shared->resources, output);
        for (const auto &command : commands)
            require(playback.execute(command).status == SoundStatus::Playing, "Arrival did not reach shared output");
        check(SDL_SetAudioPostmixCallback(output.deviceId(), Tap::observe, &tap));
        output.start();
        const auto start = SDL_GetTicks();
        while (tap.matches < 512 && SDL_GetTicks() - start < 4000) {
            output.update();
            SDL_Delay(2);
        }
        output.pause();
        check(SDL_SetAudioPostmixCallback(output.deviceId(), nullptr, nullptr));
        require(tap.matches >= 512, "Two quarter-gain arrivals absent from dummy-device PCM");
        output.stopEffects();
        require(playback.execute(PlaySound{"sounds/absent.wav", .25f}).firstUnavailable,
                "Missing cue did not report first failure");
        require(!playback.execute(PlaySound{"sounds/absent.wav", .25f}).firstUnavailable, "Missing cue was retried");
    }
    {
        auto shared = sharedData();
        shared->content = std::make_unique<const ContentSet>(
            ContentSet::load({base}, &shared->data));
        Frontend f(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
        f.audioOutput().pause();
        f.audioOutput().loadEffect("spare", shared->resources->read("sounds/custom.wav"));
        const auto click = [&](const ButtonManager &buttons, std::string_view id, unsigned now) {
            auto b = buttons.get(id);
            require(bool(b), "Missing frontend sound-flow control");
            SDL_Event e{};
            e.type = SDL_EVENT_MOUSE_BUTTON_UP;
            e.button.windowID = SDL_GetWindowID(window.get());
            e.button.button = SDL_BUTTON_LEFT;
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                                &e.button.y));
            f.event(e, now);
        };
        const auto voices = [&](std::string_view phase, unsigned count) {
            unsigned free = 0;
            while (f.audioOutput().playEffect("spare", 0))
                ++free;
            const auto actual = effectVoiceCount - free;
            if (actual != count)
                throw std::runtime_error(std::string(phase) + " notification voices expected " +
                                         std::to_string(count) + ", got " + std::to_string(actual));
            f.audioOutput().stopEffects();
        };
        const auto quietDesktopUpdate = [&](std::string_view phase, unsigned now) {
            // Keep scheduled arrivals from sharing a check for replayed startup cues.
            click(f.desktop()->buttons(), "hud_speed 0", now);
            require(f.session()->speed == 0, "Cannot pause notification replay fixture");
            f.update(now);
            voices(phase, 0);
            click(f.desktop()->buttons(), "msgbox_close", now);
        };
        click(f.login()->controls.buttons, "newgame",Test::initialTime(Test::onboardingTime(Test::bootTime(100))));
        Test::finishInitialLoading(f,Test::initialTime(Test::onboardingTime(Test::bootTime(100))));
        click(f.about()->buttons, "publicserver_ok",Test::onboardingTime(Test::bootTime(102)));
        f.update(Test::onboardingTime(Test::bootTime(1102)));
        click(f.publicMenu()->buttons, "publicserver_option1",Test::onboardingTime(Test::bootTime(1103)));
        click(f.membership()->buttons, "publicserver_continue",Test::onboardingTime(Test::bootTime(1104)));
        auto input = f.registration()->input();
        require(input->replace("registration_name", "ArrivalAgent") &&
                    input->replace("registration_password", "arrival-private-key") &&
                    input->replace("registration_password2", "arrival-private-key"),
                "Cannot register arrival fixture");
        click(f.registration()->buttons, "registration_done",Test::onboardingTime(Test::bootTime(1105)));
        click(f.gateway()->buttons, "nearestgateway_location 0",Test::onboardingTime(Test::bootTime(1106)));
        click(f.explanation()->buttons, "gateway_done",Test::onboardingTime(Test::bootTime(1107)));
        Test::finishGatewayConnection(f,Test::onboardingTime(Test::bootTime(1107)),[&] { f.audioOutput().stopEffects(); });
        require(f.boot(), "Arrival fixture did not enter boot");
        const auto blocker = root / "active/ArrivalAgent.state1";
        fs::create_directory(blocker);
        Test::finishGatewayBoot(f,Test::bootTime(1107),[&] { f.audioOutput().stopEffects(); });
        require(f.boot() && !f.desktop(), "Failed publication replaced boot");
        voices("rejected boot publication", 0);
        // Gateway arrival already cached this sample; voice counts check publication silence.
        fs::remove(blocker);
        click(f.boot()->buttons, "msgbox_yes", 1111);
        require(f.desktop(), "Desktop publication retry failed");
        voices("boot publication retry", 2);
        quietDesktopUpdate("booted Desktop update", 2000);
        click(f.desktop()->buttons(), "hud_mainmenu", 2001);
        require(f.login(), "Arrival fixture did not log off");
        require(f.login()->input.replace("userid_name", "ArrivalAgent") &&
                    f.login()->input.replace("userid_code", "ignored"),
                "Cannot select arrival fixture");
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.windowID = SDL_GetWindowID(window.get());
        e.key.key = SDLK_RETURN;
        f.event(e, 2002);
        require(f.desktop() && !f.boot(), "Restored arrival fixture replayed boot");
        voices("restored login", 2);
        quietDesktopUpdate("restored Desktop update", 3000);
    }
    std::cout
        << "Notification arrival staging, fixed cues, preflight failure, publication retry and shared dummy PCM passed\n";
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
