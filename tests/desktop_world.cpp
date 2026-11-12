// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/access_codes.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, std::string_view why) {
    if (!value) throw std::runtime_error(std::string(why));
}
void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
std::string utf8(const fs::path &path) {
    const auto bytes = path.u8string();
    return {bytes.begin(), bytes.end()};
}
auto disk(const fs::path &root) {
    std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>> result;
    for (const auto &entry : fs::recursive_directory_iterator(root))
        if (entry.is_regular_file())
            result.emplace(entry.path().lexically_relative(root),
                           std::pair{Detail::readFile(entry.path(), 4 * 1024 * 1024), entry.last_write_time()});
    return result;
}
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    GameSession session;
    Fixture(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
            const fs::path &example, std::string_view name, bool custom = false) {
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(data),   utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font)};
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        std::vector<fs::path> packs{base};
        if (custom) packs.push_back(example);
        if (name == "bad-status" || name == "bad-finance") packs.push_back(root / name);
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        OnboardingProfile profile{{std::string(name), "world-ui-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot prepare world UI profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, [&](ScriptCancellation token) {
            return createSession(*shared->content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 token);
        });
        session.publish(opening, *shared->content);
        session.state()->bootComplete = true;
        session.state()->speed = 1;
        auto initial = session.prepareWorldUpdate();
        session.commitSecurity(initial);
    }
    void enqueue(unsigned count = 1) {
        auto &state = *session.state();
        const auto claim = formatSessionText(*shared->content, "en", state.missions.front().description);
        SessionDraft draft{state.missions.front().contact,
                           "Ignored subject",
                           "Reply\n" + claim,
                           FileData{"Uplink test data", 1, 6, 0, 0, 1, 0},
                           {}};
        if (count > 1) {
            const auto first = state.missions.front();
            for (unsigned i = 1; i < count; ++i) {
                auto mission = first;
                mission.id += i;
                state.missions.push_back(std::move(mission));
            }
        }
        for (const auto &mission : state.missions)
            draft.claims.push_back({mission.id, claim});
        auto &mail = *state.mail;
        mail.pending.push_back({mail.nextQueueId++, state.date, "PLAYER", "internal@Uplink.net", std::move(draft)});
        state.date = std::max(state.date, state.worldNextUpdate + 1);
        state.validate(*shared->content);
    }
    auto encoded() const { return encodeSessionRecord(*session.state(), *shared->content); }
    void armCaught() {
        session.state()->rememberCode({"128.185.0.4", userIdAccessCode("admin", "rosebud")});
        auto connection = session.prepareConnection({"127.0.0.1", "128.185.0.4"}, true, *shared->content);
        session.commitConnection(connection);
        auto target = session.prepareSecurity(SecurityEvent::PasswordTarget);
        session.commitSecurity(target);
        session.state()->date += 3;
    }
};
void click(Desktop &desktop, SDL_Renderer &renderer, std::string_view name, std::uint32_t now) {
    const auto button = desktop.buttons().get(name);
    require(bool(button), "Expected Desktop control is missing: " + std::string(name));
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    event.button.button = SDL_BUTTON_LEFT;
    check(SDL_RenderCoordinatesToWindow(&renderer, button->bounds.x + 1.f, button->bounds.y + 1.f, &event.button.x,
                                        &event.button.y));
    desktop.event(event, now);
}
void open(Desktop &desktop, SDL_Renderer &renderer) {
    desktop.start(0);
    click(desktop, renderer, "okbutton 0 0 127.0.0.1", 1);
    desktop.update(1000);
    desktop.takeSoundCommands();
    require(!desktop.takeError() && !desktop.messages().visible(), "Desktop entry failed");
}
std::string caption(Desktop &desktop, std::string_view id) {
    const auto button = desktop.buttons().get(id);
    require(bool(button), "Expected caption is missing: " + std::string(id));
    return button->caption;
}
void cues(Desktop &desktop, unsigned arrivals) {
    const auto commands = desktop.takeSoundCommands();
    require(commands.size() == arrivals + 1, "World cues were lost, duplicated or published on an earlier frame");
    for (std::size_t i = 0; i < commands.size(); ++i) {
        const auto *play = std::get_if<PlaySound>(&commands[i]);
        require(play && play->gain == .25f && play->resource == (i == 0 ? "sounds/success.wav" : "sounds/newmail.wav"),
                "World/HUD cue order, resource or gain differs");
    }
}
void completed(Fixture &f, Desktop &desktop, bool custom) {
    const auto &state = *f.session.state();
    require(state.mail->pending.empty() && state.missions.empty() && state.account.logs.size() == 1 &&
                state.messages.size() == (custom ? 2 : 3) && state.account.balance == (custom ? 3025 : 3000) &&
                state.uplinkRating == (custom ? 3 : 2) && desktop.buttons().get("hud_message 1") &&
                bool(desktop.buttons().get("hud_message 2")) == !custom && !desktop.buttons().get("hud_mission 0"),
            "Desktop did not publish the selected world result and notification set together");
    require(!desktop.takeError() && !desktop.messages().visible(), "World presentation failed");
    cues(desktop, custom ? 1 : 2);
}
void run(SDL_Renderer &renderer, const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         const fs::path &example) {
    {
        Fixture f(root, data, base, font, example, "default");
        Desktop desktop(renderer, *f.shared, f.session, *f.session.state(), 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        f.enqueue();
        const auto files = disk(root / "active");
        auto *const model = f.session.state();
        model->speed = 0;
        const auto paused = f.encoded();
        desktop.update(1001);
        require(f.encoded() == paused && desktop.takeSoundCommands().empty(), "Paused Desktop delivered queued mail");
        model->speed = 1;
        desktop.update(1002);
        completed(f, desktop, false);
        require(f.session.state() == model && disk(root / "active") == files,
                "World publication replaced the session allocation or wrote profiles");
        desktop.draw();
        check(SDL_RenderPresent(&renderer));
        const auto accepted = f.encoded();
        desktop.update(1003);
        require(f.encoded() == accepted && desktop.takeSoundCommands().empty(),
                "Repeated frame repeated world effects");
        desktop.update(2103);
        click(desktop, renderer, "hud_message 1", 2104);
        desktop.update(5000);
        if (const auto error = desktop.takeError()) throw std::runtime_error("New message: " + *error);
        require(caption(desktop, "email_subject").find("Mission completed") != std::string::npos,
                "Accepted notification did not open its new message: " + caption(desktop, "email_subject"));
    }
    {
        Fixture f(root, data, base, font, example, "custom", true);
        Desktop desktop(renderer, *f.shared, f.session, *f.session.state(), 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        click(desktop, renderer, "hud_finance", 1001);
        desktop.update(1002);
        const auto balance = caption(desktop, "finance_balance");
        const auto links = f.session.state()->links;
        f.enqueue();
        desktop.update(1003);
        completed(f, desktop, true);
        require(caption(desktop, "finance_balance") == balance &&
                    f.session.state()->findHost("128.185.0.4")->display == 0 && f.session.state()->links == links,
                "Custom result bypassed Finance polling or deleted saved links");
        desktop.update(6999);
        require(caption(desktop, "finance_balance") == balance, "Finance polled at five integral seconds");
        desktop.update(7000);
        require(caption(desktop, "finance_balance") == "Balance : 3025 credits" &&
                    caption(desktop, "finance_account 0").ends_with("3025c     (+25c)"),
                "Accepted custom reward did not reach the native Finance poll");
        click(desktop, renderer, "hud_status", 7001);
        desktop.update(12001);
        require(caption(desktop, "status_uplinkrating").ends_with("Novice"), "Selected custom rank was not presented");
        desktop.draw();
        check(SDL_RenderPresent(&renderer));
        f.session.save(*f.shared->sessions, *f.shared->content);
        const auto files = disk(root / "active");
        GameSession restored;
        auto opening = prepareSession(*f.shared->sessions, *f.shared->content, f.session.state()->profile, {});
        restored.publish(opening, *f.shared->content);
        Desktop reloaded(renderer, *f.shared, restored, *restored.state(), 0, Desktop::Entry::Restored);
        open(reloaded, renderer);
        click(reloaded, renderer, "hud_finance", 1001);
        reloaded.update(1002);
        require(caption(reloaded, "finance_balance") == "Balance : 3025 credits" &&
                    restored.state()->mail->pending.empty() && restored.state()->account.logs.size() == 1 &&
                    disk(root / "active") == files,
                "Restored custom effects repeated or failed to reach unchanged Finance UI");
    }
    {
        Fixture f(root, data, base, font, example, "snapshot");
        Desktop desktop(renderer, *f.shared, f.session, *f.session.state(), 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        click(desktop, renderer, "hud_status", 1001);
        desktop.update(6000);
        const auto old = caption(desktop, "status_uplinkrating");
        require(old.ends_with("Registered"), "Initial Status snapshot failed");
        f.enqueue();
        desktop.takeSoundCommands();
        const SDL_Rect clip{10, 20, 30, 40};
        check(SDL_SetRenderClipRect(&renderer, &clip));
        desktop.update(6001);
        SDL_Rect afterClip{};
        check(SDL_GetRenderClipRect(&renderer, &afterClip));
        require(SDL_RenderClipEnabled(&renderer) && SDL_RectsEqual(&clip, &afterClip),
                "Prospective Status rendering changed the caller's clip");
        check(SDL_SetRenderClipRect(&renderer, nullptr));
        completed(f, desktop, false);
        require(caption(desktop, "status_uplinkrating") == old, "World update changed native Status entry snapshot");
        click(desktop, renderer, "hud_status", 6002);
        click(desktop, renderer, "hud_status", 6003);
        desktop.update(12003);
        require(caption(desktop, "status_uplinkrating").ends_with("Beginner"), "Reopened Status lost accepted rank");
    }
    for (const auto name : {"collision", "bad-status", "bad-finance", "cue-capacity", "caught", "caught-collision",
                            "caught-gateway-collision"}) {
        const std::string_view scenario(name);
        Fixture f(root, data, base, font, example, scenario, scenario == "bad-finance");
        if (scenario == "cue-capacity") {
            f.enqueue(34);
            f.session.state()->date = f.session.state()->worldNextUpdate;
        }
        Desktop desktop(renderer, *f.shared, f.session, *f.session.state(), 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        if (scenario == "bad-status" || scenario == "bad-finance") {
            click(desktop, renderer, scenario == "bad-status" ? "hud_status" : "hud_finance", 1001);
            desktop.update(6000);
        }
        if (scenario.starts_with("caught")) f.armCaught();
        if (scenario != "cue-capacity") f.enqueue();
        else f.session.state()->date = f.session.state()->worldNextUpdate + 1;
        if (scenario.starts_with("caught")) f.session.state()->date += 3;
        if (scenario.starts_with("caught"))
            require(f.session.prepareWorldUpdate().caught(), "Fixture did not reach its caught boundary");
        // Settle row motion without allowing delivery before the failure check.
        const auto speed = f.session.state()->speed;
        f.session.state()->speed = 0;
        desktop.update(6001);
        f.session.state()->speed = speed;
        const auto badge = desktop.buttons().get("hud_mission 0");
        std::shared_ptr<Button> foreign;
        if (scenario == "collision" || scenario == "caught-collision")
            foreign = desktop.buttons().add("hud_message 1", {20, 30, 10, 10});
        if (scenario == "caught-gateway-collision")
            foreign = desktop.buttons().add("disconnectedscreen_click 0 127.0.0.1", {20, 30, 10, 10});
        desktop.takeSoundCommands();
        const auto original = f.encoded();
        const auto files = disk(root / "active");
        const auto local = scenario == "bad-status"    ? caption(desktop, "status_uplinkrating")
                           : scenario == "bad-finance" ? caption(desktop, "finance_balance")
                                                       : "";
        desktop.update(6002);
        if (scenario == "caught") {
            completed(f, desktop, false);
            require(!f.session.state()->connected &&
                        f.session.state()->route == std::vector<std::string>{"127.0.0.1"} &&
                        f.session.state()->findHost("128.185.0.4")->recentHacks.recent == 1 &&
                        desktop.buttons().get("disconnectedscreen_click 0 127.0.0.1"),
                    "Combined caught/mail result did not publish the gateway and world together");
        } else {
            require(f.encoded() == original && disk(root / "active") == files && desktop.takeSoundCommands().empty() &&
                        desktop.buttons().get("hud_mission 0") == badge && !desktop.buttons().get("hud_message 2") &&
                        desktop.buttons().get("hud_message 1") ==
                            (scenario == "caught-gateway-collision" ? nullptr : foreign) &&
                        (!foreign || desktop.buttons().contains(foreign)) && desktop.messages().visible(),
                    "Failed world UI preparation changed model, queue, RNG, cursor, registrations or cues");
            const auto error = desktop.takeError();
            require(error && error->starts_with("world:") && error->find("world-ui-private-key") == std::string::npos,
                    "World failure diagnostic was missing or disclosed a credential");
            if (!local.empty())
                require(caption(desktop, scenario == "bad-status" ? "status_uplinkrating" : "finance_balance") == local,
                        "Rejected result changed a visible pane");
            desktop.messages().close();
            if (foreign) {
                desktop.buttons().remove(foreign);
                desktop.update(6003);
                completed(f, desktop, false);
            } else {
                click(desktop, renderer, "hud_mission 0", 6003);
                require(bool(desktop.buttons().get("mission_title")), "Rollback lost the previous mission callback");
            }
        }
        desktop.draw();
        check(SDL_RenderPresent(&renderer));
    }
}
} // namespace
int main(int argc, char **argv) {
    try {
        require(argc == 6, "Expected resources, ICU, base, font and example paths");
        check(SDL_Init(SDL_INIT_VIDEO));
        struct Quit {
            ~Quit() { SDL_Quit(); }
        } quit;
        std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("World", 1024, 768, 0),
                                                                         SDL_DestroyWindow);
        check(bool(window));
        std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
            SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
        check(bool(renderer));
        check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
        run(*renderer, fs::u8path(argv[1]), fs::u8path(argv[2]), fs::u8path(argv[3]), fs::u8path(argv[4]),
            fs::u8path(argv[5]));
        std::cout << "Desktop world publication, native view timing, rollback, caught results and selected save/reload "
                     "passed\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
