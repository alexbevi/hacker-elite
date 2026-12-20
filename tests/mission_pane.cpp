// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/session_creation.h"
#include "game/file_mission.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "company_world_fixture.h"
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
void run(const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &font,
         std::string resume = {}) {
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
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, variant.starts_with("abandon-") ? root / "failure-rules" / variant :
                                                                      root / ("mission-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session, bool company = false) {
        OnboardingProfile profile{{"Mission" + std::to_string(++serial), "mission-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create mission checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            auto state = createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
            if (company) { Test::addCompanyWorld(state); Test::useCompanyMission(state); }
            return state;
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
    constexpr auto campaignContact = "survey-team@example.test";
    const auto viewFailure = [&](Desktop &desktop, GameSession &session, const ContentSet &content,
                                 bool custom, std::uint32_t now, bool unmappedContact = false) {
        const auto &state = *session.state();
        const auto caption = [&](std::string_view id) {
            const auto control = desktop.buttons().get(id);
            require(bool(control), "Failure outcome view is missing its control");
            return control->caption;
        };
        click(desktop, "hud_status", ++now); desktop.update(now += 6000);
        require(caption("status_uplinkrating").ends_with("Rating: Beginner"),
                "Status did not display the retained failure rating");
        click(desktop, "hud_finance", ++now); desktop.update(now += 6000);
        require(caption("finance_balance") == (custom ? "Balance : 3017 credits" : "Balance : 3000 credits"),
                "Finance did not display the selected failure consequence");
        click(desktop, "hud_message 2", ++now); desktop.update(now += 6000);
        require(caption("email_from") == "From : " + formatSessionText(content, "en", state.messages.back().from) &&
                    caption("email_subject").find("Mission FAILED") != std::string::npos &&
                    caption("email_body box").find("You abandoned the mission.") != std::string::npos &&
                    state.messages.back().sender == (unmappedContact ? campaignContact : state.companyWorld->companies.front().name) &&
                    !desktop.messages().visible() && !desktop.takeError(),
                "MailReader lost failure text or canonical employer sender");
        draw(desktop);
    };
    if (!resume.empty()) {
        const bool custom = resume == "custom";
        auto shared = load(custom ? "abandon-custom" : "");
        std::string name; std::ifstream(root / ("abandon-" + resume + ".profile")) >> name;
        OnboardingProfile profile;
        require(shared->onboarding->load(name, profile).succeeded(), "Cannot load failure checkpoint");
        const auto files = snapshot(root / "active");
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        GameSession session; session.publish(opening, *shared->content);
        const auto record = encodeSessionRecord(*session.state(), *shared->content);
        require(record == Detail::readFile(root / ("abandon-" + resume + ".expected"), maxSessionRecordBytes),
                "Fresh process repeated failure or changed the saved canonical world");
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0); click(desktop, "okbutton 0 0 127.0.0.1", 1); desktop.update(1000);
        require(!desktop.buttons().get("hud_mission 0") && session.state()->missions.empty(),
                "Fresh UI restored a retired assignment");
        viewFailure(desktop, session, *shared->content, custom, 1001, resume == "campaign-contact");
        require(encodeSessionRecord(*session.state(), *shared->content) == record && snapshot(root / "active") == files,
                "Fresh failure presentation changed the world or wrote storage");
        std::cout << resume << " failure world and existing UI retained in a fresh process\n";
        return;
    }
    {
        auto shared = load("timed");
        const auto &content = *shared->content;
        GameSession session;
        prepare(*shared, session);
        auto &state = *session.state();
        state = prepareMissionContributions(content, state);
        auto copy = state.missionBoard->offers.back();
        const auto abandoned = copy.mission.id;
        copy.mission.id = static_cast<std::uint32_t>(state.missionBoard->nextMissionId++);
        const auto survivor = copy.mission.id;
        state.missionBoard->offers.push_back(std::move(copy));
        assignMissionOffer(content, state, abandoned, std::nullopt, {});
        const auto retiredDeadline = state.date + 5;
        ++state.date;
        assignMissionOffer(content, state, survivor, std::nullopt, {});
        state.missions.back().ruleState = 7;
        {
            Desktop desktop(*renderer, *shared, session, state, 0, Desktop::Entry::Restored);
            desktop.start(0);
            click(desktop, "okbutton 0 0 127.0.0.1", 1);
            desktop.update(1000);
            click(desktop, "hud_mission 1", 1001);
            desktop.update(1100);
            click(desktop, "mission_abandon", 1101);
            require(desktop.buttons().get("mission_abandon")->caption == "! ABANDON !" &&
                        state.missions.size() == 3,
                    "Authored abandonment skipped confirmation");
            click(desktop, "mission_abandon", 1102);
            require(state.missions.size() == 2 && state.missions.back().id == survivor &&
                        state.missions.back().ruleState == 7,
                    "Abandonment removed or reset the other authored assignment");
        }
        const auto deadline = [&](const SessionState &current, std::uint32_t id) {
            return std::ranges::any_of(current.worldSchedule->events,
                [id](const auto &event) { return event.mission == id; });
        };
        require(!deadline(state, abandoned) && deadline(state, survivor),
                "Abandonment did not retire only the abandoned assignment's callback");
        const auto profile = state.profile;
        session.save(*shared->sessions, content);
        auto opening = prepareSession(*shared->sessions, content, profile, {});
        GameSession reopened;
        reopened.publish(opening, content);
        auto &resumed = *reopened.state();
        const auto balance = resumed.account.balance;
        const auto notices = resumed.messages.size();
        resumed.date = retiredDeadline + 1;
        resumed.worldNextUpdate = retiredDeadline;
        auto update = reopened.prepareWorldUpdate();
        reopened.commitSecurity(update);
        require(resumed.missions.size() == 2 && resumed.missions.back().id == survivor &&
                    resumed.missions.back().ruleState == 7 && deadline(resumed, survivor) &&
                    !deadline(resumed, abandoned) && resumed.account.balance == balance &&
                    resumed.messages.size() == notices,
                "A retired deadline fired after reopening or changed the surviving job");
    }
    {
        auto shared = load();
        shared->assets->theme.load(
            "NAME: Mission footer\nAUTHOR: Tests\nCOMMENT: Distinct button states\n"
            "ButtonNormalA 0 0 1\nButtonNormalB 0 0 1\n"
            "ButtonHighlightedA 1 0 0\nButtonHighlightedB 1 0 0\n"
            "ButtonClickedA 0 1 0\nButtonClickedB 0 1 0\n");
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
        constexpr std::array footerIds{"mission_close", "mission_reply", "mission_abandon"};
        constexpr SDL_Rect footer{728, 703, 289, 15};
        for (std::size_t i = 0; i < footerIds.size(); ++i) {
            const SDL_Rect expected{footer.x + 97 * static_cast<int>(i), footer.y, 95, footer.h};
            const auto button = desktop.buttons().get(footerIds[i]);
            require(button && SDL_RectsEqual(&button->bounds, &expected), "Mission footer button geometry changed");
        }
        const auto checkFooter = [&](std::string_view selected, Rgb active) {
            desktop.draw();
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
                SDL_RenderReadPixels(renderer.get(), &footer), SDL_DestroySurface);
            check(bool(pixels));
            for (const auto id : footerIds) {
                const auto bounds = desktop.buttons().get(id)->bounds;
                Uint8 r, g, b, a;
                check(SDL_ReadSurfacePixel(pixels.get(), bounds.x - footer.x + 2, 2, &r, &g, &b, &a));
                const auto expected = selected == id ? active : Rgb{0, 0, 255};
                require(r == expected.r && g == expected.g && b == expected.b && a == 255,
                        "Mission footer did not render its button state background");
            }
            check(SDL_RenderPresent(renderer.get()));
        };
        checkFooter({}, {});
        for (const auto id : footerIds) {
            const auto bounds = desktop.buttons().get(id)->bounds;
            desktop.buttons().pointer(PointerAction::Move, bounds.x + 2, bounds.y + 2);
            checkFooter(id, {255, 0, 0});
            click(desktop, id, 1201, SDL_EVENT_MOUSE_BUTTON_DOWN);
            checkFooter(id, {0, 255, 0});
            desktop.buttons().pointer(PointerAction::Up, -1, -1);
        }
        desktop.buttons().pointer(PointerAction::Move, -1, -1);
        click(desktop, "mission_abandon", 1202);
        require(desktop.buttons().get("mission_abandon")->caption == "! ABANDON !" &&
                    !desktop.messages().visible() && model.missions.size() == 1 &&
                    encodeSessionRecord(model, *shared->content) == record,
                "Abandon did not require its second release");
        click(desktop, "mission_close", 1204);
        require(!desktop.buttons().get("mission_title") && !desktop.buttons().get("mission_details box"),
                "Mission Close retained local controls");
        click(desktop, "hud_mission 0", 1205);
        require(desktop.buttons().get("mission_abandon")->caption == "Abandon", "Reopening retained armed confirmation");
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
    for (const std::string scenario : {"default", "custom", "preflight", "error", "unsupported", "stale",
                                       "campaign", "campaign-contact"}) {
        const auto variant = scenario == "custom" ? "abandon-custom" : scenario == "error" ? "abandon-error" :
                             scenario == "unsupported" ? "abandon-unsupported" : "";
        auto shared = load(variant);
        GameSession session; prepare(*shared, session, true);
        auto &state = *session.state();
        state.uplinkRating = 3; state.mail->uplinkScore = 6; state.missions.front().difficulty = 1;
        const bool campaign = scenario.starts_with("campaign");
        if (campaign) {
            auto &mission = state.missions.front();
            mission.type = 0;
            mission.specialMission = 29;
            mission.target.clear();
            mission.data.clear();
            mission.displayFile.clear();
            if (scenario == "campaign-contact") {
                mission.contact = campaignContact;
                mission.details.arguments["contact"] = mission.contact;
            }
            state.progress = SessionProgress{4, 7, 1 << 11};
        }
        const auto assigned = state.missions.front();
        state.draft = {assigned.contact, "Retained subject", "Retained draft", FileData{"Fixture data",1,2},
                       {{assigned.id,formatSessionText(*shared->content,"en",assigned.description)}}};
        if (scenario == "stale") {
            auto other = assigned; other.id = state.missionBoard->nextMissionId++;
            state.missions.push_back(other);
        }
        Desktop desktop(*renderer, *shared, session, state, 0, Desktop::Entry::Restored);
        open(desktop); desktop.update(1201);
        const auto files = snapshot(root / "active");
        const auto record = encodeSessionRecord(state, *shared->content);
        const auto before = state;
        const auto title = desktop.buttons().get("mission_title");
        click(desktop, "hud_speed 0", 1202);
        require(state.speed == 0 && desktop.messages().visible(), "Pause did not capture input");
        const auto paused = encodeSessionRecord(state, *shared->content);
        click(desktop, "mission_abandon", 1203); session.updateClock(100000); desktop.update(1300);
        require(encodeSessionRecord(state, *shared->content) == paused &&
                    desktop.buttons().get("mission_abandon")->caption == "Abandon",
                "Pause modal admitted confirmation or changed the world");
        click(desktop, "msgbox_close", 1301);
        click(desktop, "mission_abandon", 1302);
        require(encodeSessionRecord(state, *shared->content) == record &&
                    desktop.buttons().get("mission_abandon")->caption == "! ABANDON !",
                "First confirmation applied failure effects");
        click(desktop, "hud_speed 0", 1303);
        click(desktop, "mission_abandon", 1304);
        require(state.missions.front() == assigned && state.messages.size() == 1 && desktop.messages().visible(),
                "Paused confirmation submitted abandonment");
        click(desktop, "msgbox_close", 1305); desktop.takeSoundCommands();
        if (scenario == "stale") {
            state.missions.erase(state.missions.begin());
            const auto shifted = encodeSessionRecord(state, *shared->content);
            click(desktop, "mission_abandon", 1306);
            require(!desktop.buttons().get("mission_title") && !desktop.messages().visible() &&
                        encodeSessionRecord(state, *shared->content) == shifted && snapshot(root / "active") == files,
                    "Confirmed stale selection failed the replacement assignment");
            continue;
        }
        const auto foreign = scenario == "preflight" ? desktop.buttons().add("hud_message 1", {0,0,1,1}) : nullptr;
        click(desktop, "mission_abandon", 1306);
        if (scenario == "error" || scenario == "unsupported" || foreign) {
            require(desktop.messages().visible() && desktop.takeError() &&
                        desktop.buttons().get("mission_title") == title &&
                        encodeSessionRecord(state, *shared->content) == record && snapshot(root / "active") == files &&
                        desktop.takeSoundCommands().empty(),
                    "Failed abandonment published effects/cues or lost its preceding pane");
            click(desktop, "msgbox_close", 1307);
            require(!desktop.messages().visible() && encodeSessionRecord(state, *shared->content) == record,
                    "Acknowledgement retried the abandonment command");
            if (!foreign) continue;
            desktop.buttons().remove(foreign);
            click(desktop, "mission_abandon", 1308);
        }
        require(state.missions.empty() && !desktop.buttons().get("mission_title") && !desktop.buttons().get("hud_mission 0") &&
                    state.messages.size() == 3 && state.uplinkRating == 2 &&
                    state.mail->uplinkScore == (scenario == "custom" ? 5 : 4) &&
                    state.account.balance == before.account.balance + (scenario == "custom" ? 17 : 0) &&
                    state.account.logs.size() == before.account.logs.size() + (scenario == "custom" ? 1 : 0) &&
                    state.missionBoard == before.missionBoard && state.draft == before.draft &&
                    state.progress == before.progress && state.neuromancerRating == before.neuromancerRating &&
                    state.mail->neuromancerScore == before.mail->neuromancerScore &&
                    state.links == before.links && state.codes == before.codes &&
                    state.findHost(Test::companyInternal)->display == before.findHost(Test::companyInternal)->display &&
                    *state.findHost(Test::companyInternal)->files == *before.findHost(Test::companyInternal)->files &&
                    state.worldSchedule == before.worldSchedule && state.randomSeed == before.randomSeed &&
                    !desktop.messages().visible() && !desktop.takeError() && snapshot(root / "active") == files,
                "Confirmed abandonment failed to publish exactly one selected outcome and close the pane");
        const auto commands = desktop.takeSoundCommands();
        require(commands.size() == 3, "Abandonment lost close/arrival cues or replayed completion");
        for (unsigned i = 0; i < commands.size(); ++i) {
            const auto *cue = std::get_if<PlaySound>(&commands[i]);
            require(cue && cue->gain == .25f && cue->resource == (i ? "sounds/newmail.wav" : "sounds/close.wav"),
                    "Abandonment cue order, gain or resource differs");
        }
        const auto after = encodeSessionRecord(state, *shared->content);
        desktop.update(1500);
        require(encodeSessionRecord(state, *shared->content) == after && desktop.takeSoundCommands().empty(),
                "Failure outcome repeated without another action");
        viewFailure(desktop, session, *shared->content, scenario == "custom", 1501, scenario == "campaign-contact");
        require(encodeSessionRecord(state, *shared->content) == after && snapshot(root / "active") == files,
                "Live failure views changed the world or wrote storage");
        if (scenario == "default" || scenario == "custom" || campaign) {
            session.save(*shared->sessions, *shared->content);
            const auto saved = encodeSessionRecord(state, *shared->content);
            std::ofstream profile(root / ("abandon-" + scenario + ".profile")); profile << state.profile.registration.name; profile.close();
            std::ofstream expected(root / ("abandon-" + scenario + ".expected"), std::ios::binary);
            expected.write(reinterpret_cast<const char *>(saved.data()), saved.size()); expected.close();
            require(!profile.fail() && !expected.fail(), "Cannot write private failure expectations");
        }
    }
    std::cout << "Mission details/reply, abandonment, captured identity, localization and rollback passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5 && argc != 6)
            throw std::runtime_error("mission-pane-contract ROOT ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string value = argv[i];
            return fs::path(std::u8string(value.begin(), value.end()));
        };
        run(path(1), path(2), path(3), path(4), argc == 6 ? argv[5] : "");
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Mission: " << why.what() << '\n';
        return 1;
    }
}
