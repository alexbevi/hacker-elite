// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/session_creation.h"
#include "game/file_mission.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <fstream>
#include <iostream>
#include <cstring>
#include <map>
using namespace HackerElite;
namespace fs = std::filesystem;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
std::string utf8(const fs::path &path) {
    const auto bytes = path.u8string();
    return {bytes.begin(), bytes.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files files;
    for (const auto &entry : fs::recursive_directory_iterator(root))
        if (entry.is_regular_file())
            files[entry.path().lexically_relative(root)] = {Detail::readFile(entry.path(), 4 * 1024 * 1024),
                                                            entry.last_write_time()};
    return files;
}
void run(const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &font) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Mission", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto load = [&](std::string_view variant = {}) {
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(icu),    utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font)};
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("mission-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Mission" + std::to_string(++serial), "mission-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create mission checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        session.state()->bootComplete = true;
        session.state()->speed = 1;
        session.state()->route = {"127.0.0.1"};
        session.state()->connected = false;
        session.state()->validate(*shared.content);
        // Settle the initial world sweep before checking UI-only state changes.
        auto sweep = session.prepareSecurity(SecurityEvent::Update);
        session.commitSecurity(sweep);
    };
    const auto click = [&](Desktop &desktop, std::string_view name, std::uint32_t now,
                           Uint32 type = SDL_EVENT_MOUSE_BUTTON_UP) {
        auto control = desktop.buttons().get(name);
        if (!control)
            throw std::runtime_error("Missing mission control: " + std::string(name));
        SDL_Event event{};
        event.type = type;
        event.button.windowID = SDL_GetWindowID(window.get());
        event.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), control->bounds.x + 1.f, control->bounds.y + 1.f,
                                            &event.button.x, &event.button.y));
        desktop.event(event, now);
    };
    const auto open = [&](Desktop &desktop) {
        desktop.start(0);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_mission 0", 1001);
    };
    const auto draw = [&](Desktop &desktop) {
        desktop.draw();
        check(SDL_RenderPresent(renderer.get()));
    };
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        const auto record = encodeSessionRecord(model, *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        const auto title = desktop.buttons().get("mission_title");
        const SDL_Rect expectedTitle{728, 190, 289, 15};
        const SDL_Rect expectedBody{728, 285, 273, 413};
        require(title && SDL_RectsEqual(&title->bounds, &expectedTitle) &&
                    SDL_RectsEqual(&desktop.buttons().get("mission_details box")->bounds, &expectedBody),
                "Mission notification did not open the native detail geometry");
        require(desktop.buttons().get("mission_employer")->caption.empty(), "Mission header skipped reveal");
        desktop.update(1101);
        require(desktop.buttons().get("mission_employer")->caption == "Employer : Uplink" &&
                    desktop.buttons().get("mission_payment")->caption == "Payment : 0 credits",
                "Mission employer/payment captions differ from the initial contract");
        desktop.update(1201);
        const auto description = formatSessionText(*shared->content, "en", model.missions[0].description);
        require(desktop.buttons().get("mission_description")->caption == description,
                "Mission description was not resolved from its producer");
        const auto body = desktop.buttons().get("mission_details box")->caption;
        const auto host = formatSessionText(*shared->content, "en", model.findHost(model.missions[0].links[0])->name);
        require(body == formatSessionText(*shared->content, "en", model.missions[0].details) +
                    "\n\nLinks included : \n- " + host + "\n",
                "Mission details or attachment names differ from the stored contract");
        draw(desktop);
        click(desktop, "mission_abandon", 1202);
        require(desktop.buttons().get("mission_abandon")->caption == "! ABANDON !" &&
                    !desktop.messages().visible(), "Abandon did not require its second release");
        click(desktop, "mission_abandon", 1203);
        require(desktop.messages().visible() && model.missions.size() == 1 &&
                    encodeSessionRecord(model, *shared->content) == record,
                "Unsupported abandonment changed mission state");
        desktop.messages().close();
        click(desktop, "mission_close", 1204);
        require(!desktop.buttons().get("mission_title") && !desktop.buttons().get("mission_details box"),
                "Mission Close retained local controls");
        click(desktop, "hud_mission 0", 1205);
        click(desktop, "hud_mission 0", 1206);
        require(!desktop.buttons().get("mission_title"), "Selected mission notification did not close its pane");
        click(desktop, "hud_mission 0", 1207);
        click(desktop, "hud_hardware", 1208);
        require(!desktop.buttons().get("mission_title") && desktop.buttons().get("hw_title"),
                "Hardware did not replace the mission pane");
        click(desktop, "hud_mission 0", 1209);
        click(desktop, "worldmap_smallmap", 1210);
        require(!desktop.buttons().get("mission_title") && desktop.buttons().get("worldmap_largemap"),
                "Map expansion retained the mission pane");
        click(desktop, "hud_mission 0", 1211);
        click(desktop, "hud_message 0", 1212);
        require(!desktop.buttons().get("mission_title") && desktop.buttons().get("email_title"),
                "Mail did not replace the mission pane");
        click(desktop, "hud_mission 0", 1213);
        require(!desktop.buttons().get("email_title"), "Mission retained its preceding mail pane");
        click(desktop, "mission_reply", 1214);
        require(desktop.buttons().get("sendmail_title") && !desktop.buttons().get("mission_title") &&
                    !desktop.messages().visible(), "Mission Reply did not hand off to the composer");
        desktop.storeState();
        const std::vector<MissionClaim> claims{{model.missions[0].id, description}};
        require(model.draft.claims == claims, "Reply did not capture the description alongside its staged body");
        FileMissionRule evaluator(*shared->content);
        auto partial = model.draft;
        partial.attachment = FileData{"Uplink test data", 1, 6, 0, 0, 1, 0};
        require(evaluator.evaluate(model.missions[0], partial, claims[0]) == FileMissionOutcome::Unmatched,
                "Captured metadata awarded a mission before its description reached the visible body");
        desktop.update(3214);
        desktop.storeState();
        require(model.draft.to == model.missions[0].contact && model.draft.subject == "Mission completed" &&
                    model.draft.body == "I have completed the following mission:\n" + description +
                        "\n\nPlease credit my account with the remaining payment ASAP.\nAdditional requested data:\n" &&
                    model.draft.claims == claims && model.messages.size() == 1 && model.missions.size() == 1 &&
                    model.account.balance == 3000 &&
                    snapshot(root / "active") == files,
                "Mission Reply changed outcomes or failed to prefill the native claim draft");
    }
    {
        auto shared = load("translation");
        GameSession session;
        prepare(*shared, session);
        const auto profile = session.state()->profile;
        SessionDraft draft;
        std::string description;
        {
            Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
            open(desktop);
            click(desktop, "mission_reply", 1002);
            desktop.update(3002);
            desktop.storeState();
            draft = session.state()->draft;
            description = formatSessionText(*shared->content, "en", session.state()->missions[0].description);
            require(draft.claims == std::vector<MissionClaim>{{session.state()->missions[0].id, description}} &&
                        draft.body.find(description) != std::string::npos,
                    "Translated reply did not retain the actual composed description");
            session.save(*shared->sessions, *shared->content);
        }
        const auto saved = snapshot(root / "active");
        session.reset();
        shared->content = std::make_unique<const ContentSet>(ContentSet::load({base}, &shared->data));
        shared->locale = "fr";
        GameSession restored;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        restored.publish(opening, *shared->content);
        Desktop reloaded(*renderer, *shared, restored, *restored.state(), 0, Desktop::Entry::Restored);
        reloaded.start(0);
        click(reloaded, "okbutton 0 0 127.0.0.1", 1);
        reloaded.update(1000);
        click(reloaded, "hud_sendmail", 1001);
        reloaded.storeState();
        require(restored.state()->draft == draft &&
                    formatSessionText(*shared->content, shared->locale, restored.state()->missions[0].description) !=
                        description &&
                    snapshot(root / "active") == saved,
                "Reopening under another locale/catalog regenerated the saved claim or wrote storage");
        FileMissionRule evaluator(*shared->content);
        auto submission = restored.state()->draft;
        submission.attachment = FileData{"Uplink test data", 1, 6, 0, 0, 1, 0};
        require(evaluator.evaluate(restored.state()->missions[0], submission, submission.claims[0]) ==
                    FileMissionOutcome::Completed,
                "Selected rule rejected a retained translated claim after save/reload");
        submission.body = "edited reply without the mission description";
        require(evaluator.evaluate(restored.state()->missions[0], submission, submission.claims[0]) ==
                    FileMissionOutcome::Unmatched,
                "Deleting the claim text still satisfied native substring matching");
    }
    {
        auto shared = load();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        auto other = model.missions.front();
        require(bool(model.missionBoard), "Mission fixture needs the initialized board");
        other.id = static_cast<std::uint32_t>(model.missionBoard->nextMissionId++);
        model.missions.push_back(other);
        model.validate(*shared->content);
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(1101);
        model.missions.erase(model.missions.begin());
        desktop.update(2000);
        require(bool(desktop.buttons().get("mission_title")), "Mission poll ran before two whole seconds");
        model.speed = 0;
        desktop.update(4000);
        require(bool(desktop.buttons().get("mission_title")), "Paused mission identity poll ran");
        model.speed = 1;
        desktop.update(4001);
        require(!desktop.buttons().get("mission_title"), "Shifted mission did not retire on resumed poll");
        click(desktop, "hud_mission 0", 4002);
        model.missions.clear();
        click(desktop, "mission_reply", 4003);
        require(!desktop.buttons().get("mission_title") && !desktop.buttons().get("sendmail_title"),
                "A stale mission opened a reply draft");
    }
    for (const std::string_view variant : {"translation", "fallback", "bad-title", "bad-body", "bad-tip", "bad-reply"}) {
        auto shared = load(variant == "fallback" ? "" : variant);
        if (variant == "fallback")
            shared->locale = "fr";
        GameSession session;
        prepare(*shared, session);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_hardware", 1001);
        const auto preceding = desktop.buttons().get("hw_title");
        click(desktop, "hud_mission 0", 1002);
        if (variant == "translation") {
            require(ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                    "Mission translation changed gameplay selection");
            session.state()->speed = 0;
            desktop.update(1202);
            require(desktop.buttons().get("mission_title")->caption == "Contrat e\u0301" &&
                        desktop.buttons().get("mission_employer")->caption == "Employer : Société e\u0301" &&
                        desktop.buttons().get("scrolldown mission_details"),
                    "Mission lost translated producer text, paused reveals or scrolling");
            draw(desktop);
            click(desktop, "scrolldown mission_details", 1203);
            draw(desktop);
        } else if (variant == "fallback") {
            require(desktop.buttons().get("mission_title") &&
                        desktop.buttons().get("mission_title")->caption == "MISSION" &&
                        !desktop.messages().visible() && !desktop.takeError(),
                    "Fallback-localized mission could not prepare");
            desktop.update(1202);
            draw(desktop);
        } else if (variant == "bad-reply") {
            const auto mission = desktop.buttons().get("mission_title");
            click(desktop, "mission_reply", 1003);
            require(desktop.messages().visible() && desktop.takeError() &&
                        desktop.buttons().get("mission_title") == mission &&
                        !desktop.buttons().get("sendmail_title"),
                    "Failed reply preparation retired its mission pane");
        } else {
            require(desktop.messages().visible() && desktop.takeError() &&
                        desktop.buttons().get("hw_title") == preceding && !desktop.buttons().get("mission_title"),
                    "Failed mission preparation retired its preceding pane");
        }
        require(snapshot(root / "active") == files, "Mission view performed an unsolicited save");
    }
    std::cout << "Mission detail/reply, captured identity, localization and rollback passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("mission-pane-contract ROOT ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string value = argv[i];
            return fs::path(std::u8string(value.begin(), value.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Mission: " << why.what() << '\n';
        return 1;
    }
}
