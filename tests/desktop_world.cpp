// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "app/desktop.h"
#include "notice_scenario.h"
#include "inspection_scenario.h"
#include "loan_interest_fixture.h"
#include "game/access_codes.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "company_world_fixture.h"
#include "npc_trace_fixture.h"
#include "active_caught_fixture.h"
#include "software_market_world_fixture.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <fstream>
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
        shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        std::vector<fs::path> packs{base};
        if (custom) packs.push_back(example);
        if (name == "bad-status" || name == "bad-finance" || name == "send-glyph" || name == "send-french" ||
            name == "send-provider" || name == "interest-glyph" || name == "reward-glyph" || name == "presentation-update" ||
            name == "duplicate-service" || name == "omitted-world-update" || name == "frame-development" ||
            name == "quiet-frames" || name == "quiet-redraw" ||
            name == "worker-speed" || name == "worker-invalid" || name == "worker-activity" || name.starts_with("world-refresh-"))
            packs.push_back(root / name);
        if (name == "reward-swap" || name == "reward-glyph") packs.push_back(root / "reward-silent");
        if (name == "worker") packs.push_back(root / "quiet-frames");
        if (name.starts_with("npc-program-")) {
            packs.push_back(root / "program-disconnect");
            if (name != "npc-program-disconnect") packs.push_back(root / "memory-preflight-only");
            if (name == "npc-program-deferred") packs.push_back(root / "world-presentation-memory-deferred");
        }
        if (name == "npc-bad-notice" || name == "npc-map-keep" || name == "npc-map-invalid" ||
            name == "remote-refresh-rejected" || name == "remote-replacement-rejected" ||
            name.starts_with("reset-map-") || name.starts_with("world-cues-") ||
            name.starts_with("world-presentation-") ||
            (name.starts_with("error-notices-") && name != "error-notices-default"))
            packs.push_back(root / name);
        if (name == "frame-development" || name == "error-notices-reload") shared->developmentPacks = packs;
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        OnboardingProfile profile{{std::string(name), "world-ui-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot prepare world UI profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const bool dedicatedFiles = name == "reset-dedicated" || name == "remote-refresh-rejected" ||
                                    name == "remote-replacement-rejected" || name.starts_with("reset-map-");
        const bool resetFiles = name == "reset-files" || dedicatedFiles;
        NewSessionFactory factory = [&](ScriptCancellation token) {
            auto state = createSession(*shared->content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 token);
            if (name == "send-company") { Test::addCompanyWorld(state); Test::useCompanyMission(state); }
            if (name == "worker-activity") {
                Test::addCompanyWorld(state);
                state.companyWorld->computers.push_back(
                    {"127.0.0.1", "Fixture Gateway", "Fixture Company", {16, 0, 0, {}}, 0, true, true, {}});
                state.initializedWorld.emplace();
                state.initializedWorld->roles[InitializedComputerRole::Gateway] = "127.0.0.1";
                std::ranges::find(state.hosts, "127.0.0.1", &SessionHost::address)->targetable = true;
            }
            if (resetFiles) {
                Test::addCompanyWorld(state);
                auto &server = state.companyWorld->computers.back();
                server.security.speed = -1;
                server.security.action = 0;
                if (dedicatedFiles) server.layout = ComputerLayout::FileServer;
                state.links.push_back(Test::companyInternal);
            }
            if(name.starts_with("caught"))Test::addCaughtTestMachine(state);
            if(name.starts_with("npc-")) {Test::addNpcTraceWorld(state,name=="npc-active-full" || name=="npc-active-collision" ? 31 : 9);Test::attributeNpcTraceToPlayer(state);state.bootComplete=false;state.generation=0;}
            return state;
        };
        if (name.starts_with("npc-") || name.starts_with("caught") || resetFiles) {
            auto saved=factory({}).state;saved.bootComplete=true;
            shared->sessions->save(saved,*shared->content);factory={};
        }
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,factory,{},nullptr,
            name.starts_with("npc-") || resetFiles ? shared->resources->reader() : Resources::Reader{});
        session.publish(opening, *shared->content);
        session.state()->bootComplete = true;
        session.state()->speed = 1;
        ++session.state()->date;
        auto initial = session.prepareWorldUpdate();
        session.commitSecurity(initial);
        if (name == "reward-swap" || name == "reward-glyph") {
            Test::addFinancialMarketWorld(*session.state());session.save(*shared->sessions,*shared->content);
            auto restored=prepareSession(*shared->sessions,*shared->content,profile,{});session.publish(restored,*shared->content);
            auto &state=*session.state();state.account.balance=0;state.speed=1;
            state.loanInterestNext=4000000000u;state.worldSchedule.emplace();
            state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
            state.worldSchedule->missionDueEnabled=true;
            state.worldSchedule->insertPack(4000000001u, Test::basePackEvent("mission-due-check"));
            state.worldSchedule->insertPack(4000000002u, Test::basePackEvent("mission-generation"));
            state.worldSchedule->insertPack(4000000003u, Test::basePackEvent("security-reset"));
            state.worldSchedule->insertPack(4000000004u, Test::basePackEvent("offer-expiry"));
        }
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
                mission.id = static_cast<std::uint32_t>(state.missionBoard->nextMissionId++);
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
const PlaySound defaultMissionCue{"sounds/success.wav", .25f};

void cues(Desktop &desktop, unsigned arrivals, const PlaySound &success = defaultMissionCue) {
    const auto commands = desktop.takeSoundCommands();
    require(commands.size() == arrivals + 1, "World cues were lost, duplicated or published on an earlier frame");
    for (std::size_t i = 0; i < commands.size(); ++i) {
        const auto *play = std::get_if<PlaySound>(&commands[i]);
        require(play && play->gain == (i == 0 ? success.gain : .25f) &&
                    play->resource == (i == 0 ? success.resource : "sounds/newmail.wav"),
                "World/HUD cue order, resource or gain differs");
    }
}
void completed(Fixture &f, Desktop &desktop, bool custom, const PlaySound &success = defaultMissionCue) {
    const auto &state = *f.session.state();
    require(state.mail->pending.empty() && state.missions.empty() && state.account.logs.size() == 1 &&
                state.messages.size() == (custom ? 2 : 3) && state.account.balance == (custom ? 3025 : 3000) &&
                state.uplinkRating == (custom ? 3 : 2) && desktop.buttons().get("hud_message 1") &&
                bool(desktop.buttons().get("hud_message 2")) == !custom && !desktop.buttons().get("hud_mission 0"),
            "Desktop did not publish the selected world result and notification set together");
    require(!desktop.takeError() && !desktop.messages().visible(), "World presentation failed");
    cues(desktop, custom ? 1 : 2, success);
}
void rewardIdentity(SDL_Renderer &renderer,const fs::path &root,const fs::path &data,const fs::path &base,
                    const fs::path &font,const fs::path &example) {
    for(const std::string name:{"reward-swap","reward-glyph"}) {
        Fixture f(root,data,base,font,example,name);
        Desktop desktop(renderer,*f.shared,f.session,*f.session.state(),0,Desktop::Entry::Restored);
        open(desktop,renderer);desktop.update(6001);desktop.takeSoundCommands();
        f.enqueue();const auto before=f.encoded();const auto files=disk(root/"active");
        const auto badge=desktop.buttons().get("hud_mission 0");
        const auto messages=f.session.state()->messages;const auto id=f.session.state()->missions.front().id;
        desktop.update(6002);
        if(name=="reward-glyph") {
            require(f.encoded()==before&&disk(root/"active")==files&&desktop.messages().visible()&&
                desktop.buttons().get("hud_mission 0")==badge&&desktop.takeSoundCommands().empty(),
                "Fine identity preflight published a silent reward, fine, queue, ID or cue");
            require(desktop.takeError().has_value(),"Missing fine identity preflight diagnostic");
        } else {
            const auto &state=*f.session.state();
            const auto error=desktop.takeError();
            require(!error,"Silent reward failed: "+error.value_or(""));
            require(state.account.balance==-1&&state.account.logs.size()==1&&state.mail->pending.empty(),
                "Silent reward did not publish its debit and consume its queue");
            require(state.missions.size()==1&&state.missions.front().type==20&&state.missions.front().id!=id,
                "Silent reward did not replace its completed mission with a fine");
            require(state.messages==messages&&desktop.buttons().get("hud_mission 0")==badge&&
                !desktop.messages().visible(),"Silent reward did not publish its replacement fine identity");
            cues(desktop,0);
            click(desktop,renderer,"hud_mission 0",6003);
            require(bool(desktop.buttons().get("mission_title")),"Replacement fine notification did not open");
            require(disk(root/"active")==files,"Silent reward forced a storage write");
        }
    }
}
void edit(Desktop &desktop, SDL_Renderer &renderer, std::string_view field, std::string value, std::uint32_t now) {
    const auto button = desktop.buttons().get(field);
    require(bool(button), "Expected editable composer field is missing");
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    check(SDL_RenderCoordinatesToWindow(&renderer, button->bounds.x + 1.f, button->bounds.y + 1.f, &event.motion.x,
                                        &event.motion.y));
    desktop.event(event, now);
    event = {};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    event.key.key = SDLK_ESCAPE;
    desktop.event(event, now);
    event = {};
    event.type = SDL_EVENT_TEXT_INPUT;
    event.text.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    event.text.text = value.c_str();
    desktop.event(event, now);
}
void sendFlows(SDL_Renderer &renderer, const fs::path &root, const fs::path &data, const fs::path &base,
               const fs::path &font, const fs::path &example) {
    for (const std::string name : {"send-default", "send-custom", "send-company", "send-partial", "send-edited", "send-missing",
                                   "send-wrong", "send-encrypted"}) {
        const bool custom = name == "send-custom", company = name == "send-company";
        const bool success = name == "send-default" || custom || company;
        Fixture f(root, data, base, font, example, name, custom);
        auto &state = *f.session.state();
        if (custom) {
            state.missions[0].contact = "training@example";
            state.missions[0].details.arguments["contact"] = state.missions[0].contact;
        }
        FileData attachment{company ? "Fixture data" : "Uplink test data", 1, company ? 2 : 6, 0, 0, 1, 0};
        if (name == "send-wrong") attachment.title = "Wrong data";
        if (name == "send-encrypted") attachment.encrypted = 2;
        const auto file = state.gateway.files.insert(attachment);
        require(bool(file), "Cannot prepare authored attachment");
        Desktop desktop(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        click(desktop, renderer, "hud_mission 0", 1001);
        click(desktop, renderer, "mission_reply", 1002);
        desktop.update(name == "send-partial" ? 1004 : 3002);
        if (name == "send-edited") edit(desktop, renderer, "sendmail_body box", "Edited without the claim", 3003);
        if (name != "send-missing" && name != "send-partial") {
            click(desktop, renderer, "sendmail_file", 3004);
            desktop.update(4004);
            std::string row;
            for (unsigned i = 0; i < state.gateway.files.entries().size(); ++i)
                if (const auto control = desktop.buttons().get("sendmail_file " + std::to_string(i));
                    control && control->caption == attachment.title)
                    row = control->id();
            require(!row.empty(), "Attachment picker lost the authored Data");
            click(desktop, renderer, row, 4005);
        }
        state.gateway.files.erase(*file);
        desktop.takeSoundCommands();
        std::optional<SessionSecurityChange> oldComputer;
        if (name == "send-default") {
            state.date = state.worldNextUpdate + 1;
            oldComputer.emplace(f.session.prepareSecurity(SecurityEvent::Update));
        }
        const auto cursor = state.worldNextUpdate;
        const auto random = state.randomSeed;
        const auto files = disk(root / "active");
        const auto send = desktop.buttons().get("sendmail_send");
        SDL_Event duplicate{};
        duplicate.type = SDL_EVENT_MOUSE_BUTTON_UP;
        duplicate.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
        duplicate.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(&renderer, send->bounds.x + 1.f, send->bounds.y + 1.f, &duplicate.button.x,
                                            &duplicate.button.y));
        click(desktop, renderer, "sendmail_send", name == "send-partial" ? 1005 : 4006);
        require(!desktop.buttons().get("sendmail_title") && !desktop.messages().visible() && !desktop.takeError() &&
                    state.draft == SessionDraft{} && state.mail->pending.size() == 1 && state.messages.size() == 1 &&
                    state.missions.size() == 1 && state.account.logs.empty() && state.worldNextUpdate == cursor &&
                    state.randomSeed == random && disk(root / "active") == files,
                "Send did not publish once, close cleanly or preserve deferred evaluation");
        const auto owned = state.mail->pending.front().draft;
        require(owned.attachment ==
                        (name == "send-missing" || name == "send-partial" ? std::optional<FileData>{} : attachment) &&
                    owned.to == state.missions[0].contact && owned.claims.size() == 1,
                "Click capture lost the reply claim or owned Data");
        if (company)
            require(state.mail->pending.front().mailbox == state.companyWorld->companies[0].mailbox,
                    "Ordinary Reply/Send used displayed employer text as its recipient identity");
        desktop.event(duplicate, 4007);
        desktop.storeState();
        require(state.mail->pending.size() == 1 && state.draft == SessionDraft{} && desktop.takeSoundCommands().empty(),
                "Duplicate click or retirement restored/sent the old draft or played premature success");
        if (oldComputer) {
            bool rejected = false;
            try {
                f.session.commitSecurity(*oldComputer);
            } catch (const std::exception &) {
                rejected = true;
            }
            require(rejected && state.worldNextUpdate == cursor && state.mail->pending.size() == 1,
                    "Held computer-only update consumed the world gate after Send admitted recipient mail");
        } else {
            state.date = state.worldNextUpdate;
            desktop.update(4008);
            require(state.mail->pending.size() == 1, "UI admission bypassed the strict shared world boundary");
            ++state.date;
        }
        desktop.update(4009);
        require(state.mail->pending.empty() && state.missions.empty() == success &&
                    state.account.logs.size() == (success ? 1 : 0) && state.account.balance == (company ? 3101 : custom ? 3025 : 3000) &&
                    !desktop.messages().visible() && !desktop.takeError(),
                "Actual Send did not reach selected mission processing or reported false completion");
        if (company)
            require(state.messages[1].sender == state.companyWorld->companies[0].mailbox &&
                        state.findHost(Test::companyInternal)->display == 0,
                    "Ordinary completion lost its raw reply sender or target hiding");
        const auto commands = desktop.takeSoundCommands();
        const auto replies = success ? (custom ? 1U : 2U) : name == "send-partial" || name == "send-edited" ? 0U : 1U;
        require(state.messages.size() == replies + 1 && commands.size() == replies + unsigned(success),
                "Accepted/rejected mail response or cue count differs");
        if (!commands.empty()) {
            const auto *cue = std::get_if<PlaySound>(&commands.front());
            require(cue && cue->gain == .25f &&
                        cue->resource == (success ? "sounds/success.wav" : "sounds/newmail.wav"),
                    "Send/result cues changed their order, resource or gain");
        }
        desktop.draw();
        check(SDL_RenderPresent(&renderer));
    }
    for (const std::string name : {"send-player", "send-unknown"}) {
        Fixture f(root, data, base, font, example, name);
        auto &state = *f.session.state();
        state.draft = {name == "send-player" ? "PLAYER" : "unknown@example",
                       "Visible {subject}",
                       "Committed {body} O'Connor",
                       {},
                       {}};
        Desktop desktop(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        click(desktop, renderer, "hud_sendmail", 1001);
        const auto body = state.draft.body;
        const auto files = disk(root / "active");
        if (name == "send-player") {
            edit(desktop, renderer, "sendmail_body box", body, 1002);
            SDL_Event preedit{};
            preedit.type = SDL_EVENT_TEXT_EDITING;
            preedit.edit.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
            preedit.edit.text = "Uncommitted IME text";
            desktop.event(preedit, 1003);
        }
        click(desktop, renderer, "sendmail_send", 1004);
        require(!desktop.buttons().get("sendmail_title") && !desktop.messages().visible() && !desktop.takeError() &&
                    state.mail->pending.empty() && state.messages.size() == 2 &&
                    formatSessionText(*f.shared->content, "en", state.messages.back().body) == body &&
                    state.messages.back().sender == (name == "send-player" ? "PLAYER" : "MAIL SERVER") &&
                    desktop.buttons().get("hud_message 1") && disk(root / "active") == files,
                "Immediate player delivery/bounce did not publish with its notification");
        desktop.storeState();
        require(state.draft == SessionDraft{}, "Successful Send retirement restored the old draft");
        f.session.save(*f.shared->sessions, *f.shared->content);
        GameSession restored;
        auto opening = prepareSession(*f.shared->sessions, *f.shared->content, state.profile, {});
        restored.publish(opening, *f.shared->content);
        require(encodeSessionRecord(*restored.state(), *f.shared->content) == f.encoded(),
                "Immediate UI Send changed after save/reload");
    }
    for (const std::string name : {"send-collision", "send-glyph", "send-data", "send-capacity", "send-provider"}) {
        Fixture f(root, data, base, font, example, name);
        auto &state = *f.session.state();
        state.draft = {name == "send-data"       ? "PLAYER"
                       : name == "send-capacity" ? "internal@Uplink.net"
                                                 : "unknown",
                       "Subject",
                       "Body",
                       {},
                       {}};
        if (name == "send-data") state.draft.attachment = FileData{"Uplink test data", 1, 6, 0, 0, 1, 0};
        if (name == "send-capacity")
            for (unsigned i = 0; i < 256; ++i)
                state.mail->pending.push_back(
                    {state.mail->nextQueueId++, state.date, "PLAYER", "internal@Uplink.net", state.draft});
        Desktop desktop(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        click(desktop, renderer, "hud_sendmail", 1001);
        const auto composer = desktop.buttons().get("sendmail_title");
        const auto mission = desktop.buttons().get("hud_mission 0");
        std::shared_ptr<Button> foreign;
        if (name == "send-collision") foreign = desktop.buttons().add("hud_message 1", {20, 30, 10, 10});
        const auto before = f.encoded();
        const auto files = disk(root / "active");
        desktop.takeSoundCommands();
        click(desktop, renderer, "sendmail_send", 1002);
        require(desktop.messages().visible() && desktop.takeError() && f.encoded() == before &&
                    disk(root / "active") == files && desktop.buttons().get("sendmail_title") == composer &&
                    desktop.buttons().get("hud_mission 0") == mission && desktop.takeSoundCommands().empty(),
                "Failed Send published fields/controls/cues or lost the accepted composer");
        desktop.messages().close();
        if (name == "send-provider") {
            edit(desktop, renderer, "sendmail_to", "PLAYER", 1003);
            click(desktop, renderer, "sendmail_send", 1004);
            require(desktop.messages().visible() && desktop.takeError() && f.encoded() == before &&
                        desktop.buttons().get("sendmail_title") == composer,
                    "Retired custom provider silently used default routing or discarded the composer");
            continue;
        }
        desktop.update(1003);
        require(f.encoded() == before && !desktop.takeError() && !desktop.messages().visible(),
                "Failed Send retried automatically");
        if (foreign) desktop.buttons().remove(foreign);
        if (name == "send-capacity")
            state.mail->pending.clear();
        else if (name != "send-collision")
            edit(desktop, renderer, "sendmail_to", "internal@Uplink.net", 1004);
        click(desktop, renderer, "sendmail_send", 1005);
        require(!desktop.buttons().get("sendmail_title") && !desktop.messages().visible() && !desktop.takeError() &&
                    state.draft == SessionDraft{} &&
                    (name == "send-collision" ? state.messages.size() == 2 : state.mail->pending.size() == 1),
                "Acknowledged failure did not permit editing/repair and explicit retry");
    }
}
void sendRestarts(SDL_Renderer &renderer, const fs::path &root, const fs::path &data, const fs::path &base,
                  const fs::path &font, const fs::path &example) {
    for (const std::string name : {"send-reload-default", "send-reload-custom", "send-french"}) {
        const bool custom = name == "send-reload-custom", french = name == "send-french";
        Fixture f(root, data, base, font, example, name, custom);
        auto &initial = *f.session.state();
        if (custom) {
            initial.missions[0].contact = "training@example";
            initial.missions[0].details.arguments["contact"] = initial.missions[0].contact;
        }
        const FileData attachment{"Uplink test data", 1, 6, 0, 0, 1, 0};
        require(initial.gateway.files.insert(attachment).has_value(), "Cannot prepare restart Data");
        const auto description = formatSessionText(*f.shared->content, "en", initial.missions[0].description);
        if (!french)
            initial.draft = {initial.missions[0].contact, "Manual subject", "Manual claim\n" + description, {}, {}};
        const auto profile = initial.profile;
        SessionDraft captured;
        {
            Desktop desktop(renderer, *f.shared, f.session, initial, 0, Desktop::Entry::Restored);
            open(desktop, renderer);
            if (french) {
                click(desktop, renderer, "hud_mission 0", 1001);
                click(desktop, renderer, "mission_reply", 1002);
            } else
                click(desktop, renderer, "hud_sendmail", 1001);
            desktop.update(3002);
            click(desktop, renderer, "sendmail_file", 3003);
            desktop.update(4003);
            std::string row;
            for (unsigned i = 0; i < initial.gateway.files.entries().size(); ++i)
                if (const auto control = desktop.buttons().get("sendmail_file " + std::to_string(i));
                    control && control->caption == attachment.title)
                    row = control->id();
            require(!row.empty(), "Saved submission lost its file picker entry");
            click(desktop, renderer, row, 4004);
            desktop.storeState();
            captured = initial.draft;
            require(captured.attachment == attachment && captured.body.find(description) != std::string::npos,
                    "Saved composer lost accepted text or Data");
            if (!french) {
                require(captured.claims.empty(), "Manual fixture already had reply metadata");
                click(desktop, renderer, "sendmail_send", 4005);
                require(initial.mail->pending.size() == 1 && initial.draft == SessionDraft{} &&
                            initial.mail->pending[0].draft.claims == std::vector<MissionClaim>{{1, description}},
                        "Actual manual Send did not capture the missing claim");
                const auto accepted = f.encoded();
                const auto files = disk(root / "active");
                bool failed = false;
                try {
                    f.session.save(SessionStorage(root / "missing"), *f.shared->content);
                } catch (const std::exception &) {
                    failed = true;
                }
                require(failed && f.encoded() == accepted && disk(root / "active") == files,
                        "Failed save changed or repeated accepted Send");
                desktop.reportSaveFailure(4006);
                require(desktop.messages().visible(), "Save failure had no UI feedback");
                desktop.messages().close();
                desktop.storeState();
                require(initial.mail->pending.size() == 1 && initial.draft == SessionDraft{},
                        "Save retry preparation restored or resubmitted the old draft");
            }
            f.session.save(*f.shared->sessions, *f.shared->content);
        }
        f.session.reset();
        if (french) f.shared->content = std::make_unique<const ContentSet>(ContentSet::load({base}, &f.shared->data));
        f.shared->locale = "fr";
        const auto stored = disk(root / "active");
        auto opening = prepareSession(*f.shared->sessions, *f.shared->content, profile, {});
        f.session.publish(opening, *f.shared->content);
        auto &state = *f.session.state();
        require(disk(root / "active") == stored, "Opening saved Send wrote the profile");
        Desktop reloaded(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored);
        open(reloaded, renderer);
        click(reloaded, renderer, "hud_sendmail", 1001);
        if (french) {
            require(state.draft == captured && formatSessionText(*f.shared->content, f.shared->locale,
                                                                 state.missions[0].description) != description,
                    "Locale/catalog change reformatted a saved reply claim");
            click(reloaded, renderer, "sendmail_send", 1002);
        } else {
            require(caption(reloaded, "sendmail_to").empty() && caption(reloaded, "sendmail_body box").empty() &&
                        state.draft == SessionDraft{},
                    "Restart reopened an already sent draft");
            click(reloaded, renderer, "sendmail_close", 1002);
        }
        require(state.mail->pending.size() == 1 && state.mail->pending[0].draft.attachment == attachment &&
                    state.mail->pending[0].draft.claims == std::vector<MissionClaim>{{1, description}},
                "Saved/manual/localized Send lost its original claim or Data");
        reloaded.takeSoundCommands();
        state.date = state.worldNextUpdate;
        reloaded.update(1003);
        require(state.mail->pending.size() == 1, "Restarted UI ignored the strict world boundary");
        ++state.date;
        reloaded.update(1004);
        completed(f, reloaded, custom);
        click(reloaded, renderer, "hud_finance", 1005);
        reloaded.update(7005);
        require(caption(reloaded, "finance_balance").find(custom ? "3025" : "3000") != std::string::npos,
                "Existing Finance UI did not display the selected Send consequence");
        f.session.save(*f.shared->sessions, *f.shared->content);
        GameSession final;
        auto accepted = prepareSession(*f.shared->sessions, *f.shared->content, profile, {});
        final.publish(accepted, *f.shared->content);
        final.state()->date = final.state()->worldNextUpdate + 1;
        auto sweep = final.prepareWorldUpdate();
        final.commitSecurity(sweep);
        require(final.state()->mail->pending.empty() && final.state()->missions.empty() &&
                    final.state()->account == state.account && final.state()->messages.size() == state.messages.size(),
                "Reload after accepted Send repeated its outcome");
    }
}
void interestFlows(SDL_Renderer &renderer, const fs::path &root, const fs::path &data, const fs::path &base,
                   const fs::path &font, const fs::path &example) {
    for (const auto name : {"interest-default", "interest-collision", "interest-glyph"}) {
        const std::string_view scenario(name);
        Fixture f(root, data, base, font, example, scenario);
        auto &state = *f.session.state();
        Desktop desktop(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        state.date = state.worldNextUpdate + 1;
        Test::setInterestDeadline(state, state.date - 1);
        const auto original = f.encoded();
        const auto random = state.randomSeed;
        const auto files = disk(root / "active");
        std::shared_ptr<Button> foreign;
        if (scenario == "interest-collision") foreign = desktop.buttons().add("hud_message 1", {20, 30, 10, 10});
        desktop.takeSoundCommands();
        desktop.update(1001);
        if (scenario != "interest-default") {
            require(f.encoded() == original && disk(root / "active") == files &&
                        desktop.takeSoundCommands().empty() && desktop.messages().visible(),
                    "Interest UI failure published loan, notice, deadline or cues");
            const auto error = desktop.takeError();
            require(error && error->starts_with("world:"), "Missing interest preflight failure diagnostic");
            if (!foreign) continue;
            require(desktop.buttons().contains(foreign), "Interest rollback removed an unrelated control");
            desktop.buttons().remove(foreign);
            desktop.messages().close();
            desktop.update(1002);
        }
        require(state.account.loan == 3050 && state.account.balance == 3000 && state.account.logs.empty() &&
                    state.messages.size() == 2 && *state.loanInterestNext > state.date && state.randomSeed == random &&
                    desktop.buttons().get("hud_message 1") && !desktop.messages().visible() && !desktop.takeError() &&
                    disk(root / "active") == files,
                "Desktop did not publish interest and its new inbox control together");
        const auto sounds = desktop.takeSoundCommands();
        require(sounds.size() == 1 && std::holds_alternative<PlaySound>(sounds[0]) &&
                    std::get<PlaySound>(sounds[0]).resource == "sounds/newmail.wav",
                "Interest lost its arrival cue or fabricated mission success audio");
        click(desktop, renderer, "hud_message 1", 1003);
        desktop.update(4003);
        require(desktop.buttons().get("email_title") && state.account.loan == 3050 && state.messages.size() == 2 &&
                    desktop.takeSoundCommands().empty() && !desktop.takeError(),
                "Interest notice could not open through the existing reader or was delivered twice");
        desktop.draw();
        check(SDL_RenderPresent(&renderer));
    }
}
void programDelivery(SDL_Renderer &renderer, const fs::path &root, const fs::path &data, const fs::path &base,
                     const fs::path &font, const fs::path &example) {
    const Test::InspectionScenario scenario(renderer, *SDL_GetRenderWindow(&renderer), root, "program_delivery.lua");
    for (const std::string mode : {"disconnect", "refresh", "deferred"}) {
        Fixture f(root, data, base, font, example, "npc-program-" + mode);
        auto &state = *f.session.state();
        Desktop desktop(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        const FileData program{"Survey tool", 2, 2, 0, 0, 1.25f, 24};
        const auto position = state.gateway.files.findPlacement(program);
        require(position && *position < 48, "The program must fit in the visible memory rows");
        const auto files = disk(root / "active");
        std::vector<std::uint8_t> before, expected;
        using enum ScriptKind;
        using Test::Scenario::Args;
        scenario(mode, desktop, *f.shared, 1000, {
            {"queue_delivery", {Integer}, Nil, [&](Args args) -> ScriptValue {
                const auto plotScene = static_cast<std::uint32_t>(Test::Scenario::number(args[0]));
                if (mode == "disconnect") {
                    auto connection = f.session.prepareConnection({"127.0.0.1", Test::npcTraceTarget}, true, *f.shared->content);
                    f.session.commitConnection(connection);
                }
                state.setCampaignProgramVersion("faith", 0.0f);
                state.worldNextUpdate = 0;
                state.worldSchedule->insertPlotScene(state.date - 1, {7, plotScene});
                if (mode == "disconnect")
                    state.worldSchedule->insertPack(state.date - 1,
                        Test::basePackEvent("npc-attempt", state.population->people[1].name));
                before = f.encoded();
                desktop.takeSoundCommands();
                return {};
            }},
            {"repair_delivery", {}, Nil, [&](Args) -> ScriptValue {
                const auto scene = std::ranges::find_if(state.worldSchedule->events, isPlotSceneEvent);
                require(scene != state.worldSchedule->events.end(), "The queued delivery is missing");
                scene->pack = plotScenePackEvent({scene->plotScene()->act, 1});
                return {};
            }},
            {"preview_delivery", {}, Nil, [&](Args) -> ScriptValue {
                const auto candidate = f.session.prepareWorldUpdate();
                expected = encodeSessionRecord(candidate.state(), *f.shared->content);
                return {};
            }},
            {"same_world", {}, Boolean, [&](Args) { return f.encoded() == before; }},
            {"published_preview", {}, Boolean, [&](Args) { return f.encoded() == expected; }},
            {"same_save", {}, Boolean, [&](Args) { return disk(root / "active") == files; }},
            {"connected", {}, Boolean, [&](Args) { return state.connected; }},
            {"slot", {}, Integer, [&](Args) { return std::int64_t(*position); }},
            {"installed", {}, Boolean, [&](Args) {
                const auto *stored = state.gateway.files.atMemory(*position);
                return stored && stored->data == program;
            }},
            {"delivery_badge", {}, String, [&](Args) -> std::string {
                const auto notice = std::ranges::find_if(state.messages, [&](const SessionMessage &message) {
                    return message.attachment == program;
                });
                return notice == state.messages.end() ? "" : "hud_message " + std::to_string(notice - state.messages.begin());
            }},
        });
    }
}
void npcTrace(SDL_Renderer &renderer,const fs::path &root,const fs::path &data,const fs::path &base,
              const fs::path &font,const fs::path &example) {
    for(const auto name:{"npc-connected","npc-draft","npc-collision","npc-active","npc-active-full","npc-active-collision",
                         "npc-bad-notice","npc-map-default","npc-map-keep","npc-map-invalid"}) {
        Fixture f(root,data,base,font,example,name);
        if (std::string_view(name) == "npc-connected") f.shared->developmentPacks = {base, root / "notice"};
        f.session.state()->rememberCode({Test::npcTraceTarget,userIdAccessCode("admin","ordinary-private-key")});
        Desktop desktop(renderer,*f.shared,f.session,*f.session.state(),0,Desktop::Entry::Restored);
        open(desktop,renderer);
        auto &state=*f.session.state();
        if(std::string_view(name)=="npc-draft")state.route={"127.0.0.1",Test::npcTraceTarget};
        else {
            auto connection=f.session.prepareConnection({"127.0.0.1",Test::npcTraceTarget},true,*f.shared->content);
            f.session.commitConnection(connection);
        }
        const bool active=std::string_view(name).starts_with("npc-active");
        if(active) {
            state.npcWorld->playerStatus=17;
            auto request=f.session.prepareSecurity(SecurityEvent::PasswordTarget);f.session.commitSecurity(request);
            state.date=f.session.security()->progress.deadline+1;
        } else state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("npc-attempt", state.population->people[1].name));
        state.worldNextUpdate=0;state.validate(*f.shared->content);
        const auto original=f.encoded();const auto files=disk(root/"active");
        if (std::string_view(name).starts_with("npc-map-")) {
            Test::noticeScenario(renderer, desktop, *f.shared, f.session, root, 1000, name);
            require(disk(root / "active") == files, "Map handoff wrote the save");
            continue;
        }
        std::shared_ptr<Button> collision;
        if(std::string_view(name).ends_with("collision"))collision=desktop.buttons().add(
            std::string_view(name)=="npc-collision" ? "disconnectedscreen_loginslost" : "disconnectedscreen_click 0 127.0.0.1",{20,30,10,10});
        desktop.takeSoundCommands();desktop.update(1001);
        if (std::string_view(name) == "npc-bad-notice") {
            const auto error = desktop.takeError();
            require(desktop.messages().visible() && error &&
                        error->find("Editable form cannot request a data source or parent") != std::string::npos &&
                        f.encoded() == original && disk(root / "active") == files &&
                        !desktop.buttons().get("disconnectedscreen_loginslost"),
                    "Rejected remote notice published a pending disconnect or its lost logins");
            continue;
        }
        if(collision) {
            require(f.encoded()==original && disk(root/"active")==files && desktop.buttons().contains(collision),
                "Rejected passive teardown changed world, storage or source controls");
            const auto error = desktop.takeError();
            require(desktop.messages().visible() && error && error->find(collision->id()) != std::string::npos,
                    "Teardown did not identify the conflicting control");
            desktop.messages().close();desktop.buttons().remove(collision);desktop.update(1002);
        }
        require(!state.connected && state.route==std::vector<std::string>{"127.0.0.1"} && !f.session.security() &&
            state.npcWorld->people[1].missions.empty()!=active && state.findHost(Test::npcTraceTarget)->recentHacks.recent==1 &&
            desktop.buttons().get("disconnectedscreen_click 0 127.0.0.1"),"Passive trace did not publish world and disconnected UI together");
        unsigned seizures=0,warnings=0;
        for(const auto &event:state.worldSchedule->events) {
            if(Test::matchesScheduledEvent(WorldEventKind::GatewaySeizure)(event)) {++seizures;require(event.seizure->gatewayId==17,"Passive seizure lost gateway identity");}
            if(isGatewaySeizureWarningEvent(event))++warnings;
        }
        const auto count=std::string_view(name)=="npc-active-full" || std::string_view(name)=="npc-active-collision" ? 2u : 1u;
        require(seizures==count && warnings==count,"Caught action lost its delayed consequences");
        if(count==2)require(std::ranges::count(state.missions,20,&SessionMission::type)==1,"Active UI publication lost the fine");
        state.speed = 0;
        Test::noticeScenario(renderer, desktop, *f.shared, f.session, root, collision ? 1002 : 1001,
                             std::string_view(name) == "npc-connected" ? "remote-preview" : "remote");
        desktop.draw();check(SDL_RenderPresent(&renderer));
    }
    programDelivery(renderer, root, data, base, font, example);
}
void rotateFilesAccess(SDL_Renderer &renderer, Fixture &f, const fs::path &root, std::string_view scenario) {
    const bool rejectsRefresh = scenario == "remote-refresh-rejected";
    const bool rejectsReplacement = scenario == "remote-replacement-rejected";
    const bool testsMapHandoff = scenario == "reset-dedicated" || scenario.starts_with("reset-map-");
    const bool rejectsMap = scenario == "reset-map-invalid";
    auto &state = *f.session.state();
    Desktop desktop(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored);
    open(desktop, renderer);
    std::uint32_t now = 1001;
    const auto link = std::ranges::find(state.links, Test::companyInternal);
    require(link != state.links.end(), "The fixture is missing its company link");
    click(desktop, renderer, "linksscreen_link " + std::to_string(link - state.links.begin()), now);
    for (int i = 0; i < 24 && !desktop.buttons().get("useridscreen_name"); ++i)
        desktop.update(now += 250);

    const auto signIn = [&](const std::string &password) {
        const auto name = desktop.buttons().get("useridscreen_name");
        const auto code = desktop.buttons().get("useridscreen_code");
        require(name && code, "The connection did not open the sign-in fields");
        name->caption = "admin";
        code->caption = password;
        click(desktop, renderer, "useridscreen_proceed", ++now);
        desktop.update(now += 1000);
    };
    signIn("ordinary-private-key");
    if (!state.findComputer(Test::companyInternal)->layout)
        click(desktop, renderer, std::string("menuscreentext 0 2 ") + Test::companyInternal, ++now);
    const auto row = desktop.buttons().get("fileserverscreen_file 0");
    require(row && f.session.permitsRemote(RemoteOperation::ListFiles), "Could not open authenticated company Files");
    const auto route = state.route;
    const auto oldEpoch = f.session.remoteAccessEpoch();
    const std::array<std::size_t, 1> device{0};
    auto disabled = f.session.prepareSystemDisable({device, false});
    f.session.commitSecurity(disabled);

    constexpr auto kind = WorldEventKind::SecurityReset;
    const auto deadline = state.date;
    auto &queue = *state.worldSchedule;
    std::erase_if(queue.events, Test::matchesScheduledEvent(kind));
    queue.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
    state.worldNextUpdate = deadline - 1;
    if (rejectsRefresh) f.enqueue();
    const auto before = f.encoded();
    desktop.takeSoundCommands();
    desktop.update(++now);
    if (rejectsRefresh) {
        const auto error = desktop.takeError();
        require(error && error->find("Invalid remote world refresh route") != std::string::npos,
                "Unexpected remote refresh diagnostic: " + error.value_or("none"));
        require(f.encoded() == before, "Rejected remote refresh changed the session record");
        require(desktop.takeSoundCommands().empty(), "Rejected remote refresh published a cue");
        require(f.session.remoteAccessEpoch() == oldEpoch, "Rejected remote refresh changed access");
        require(desktop.messages().visible(), "Rejected remote refresh left no error notice");
        desktop.messages().close();
    }
    require(f.session.permitsRemote(RemoteOperation::ListFiles) && desktop.buttons().contains(row) &&
                Test::firstScheduledDeadline(queue, kind) == deadline,
            "The reset retired the Files page at deadline equality");

    std::shared_ptr<Button> map;
    if (testsMapHandoff) {
        click(desktop, renderer, "worldmap_smallmap", ++now);
        map = desktop.buttons().get("worldmap_largemap");
        require(bool(map), "The map did not open before the scheduled reset");
    }
    state.date = std::max(deadline + 1, state.worldNextUpdate + 1);
    if (rejectsReplacement || rejectsMap) {
        f.enqueue();
        const auto pending = f.encoded();
        const auto saved = disk(root / "active");
        desktop.takeSoundCommands();
        desktop.update(++now);
        const auto error = desktop.takeError();
        const auto diagnostic = rejectsMap ? "Invalid remote page map handoff" : "Invalid remote sign-in replacement";
        require(error && error->find(diagnostic) != std::string::npos &&
                    f.encoded() == pending && disk(root / "active") == saved && desktop.takeSoundCommands().empty() &&
                    desktop.buttons().contains(row) && !desktop.buttons().get("useridscreen_name") &&
                    f.session.remoteAccessEpoch() == oldEpoch && f.session.permitsRemote(RemoteOperation::ListFiles),
                "Rejected handoff published the reset or retired the active Files page");
        if (rejectsMap)
            require(desktop.buttons().contains(map), "Rejected handoff retired the expanded map");
        return;
    }
    desktop.update(++now);
    const auto *host = state.findComputer(Test::companyInternal);
    const auto newPassword = *host->records.entries().front().field("Password");
    if (const auto error = desktop.takeError()) throw std::runtime_error(*error);
    require(state.connected && state.route == route, "The scheduled reset disconnected the route");
    require(!f.session.remotePrincipal() && f.session.remoteAccessEpoch() > oldEpoch,
            "The scheduled reset did not revoke authentication");
    require(host->security.systems.front().enabled && newPassword != "ordinary-private-key" &&
                Test::firstScheduledDeadline(queue, kind) == deadline + 28800, "The scheduled reset did not publish its effects");
    require(!desktop.buttons().contains(row) && desktop.buttons().get("useridscreen_name"),
            "The scheduled reset left the old Files page instead of reopening sign-in");
    if (map) {
        if (scenario == "reset-map-collapse") {
            require(!desktop.buttons().contains(map) && desktop.buttons().get("worldmap_smallmap"),
                    "Selected world handoff did not restore the compact map");
        } else {
            require(desktop.buttons().contains(map), "Bundled world handoff replaced the expanded map");
            click(desktop, renderer, "worldmap_close", ++now);
        }
    }
    if (rejectsRefresh)
        require(state.mail->pending.empty() && desktop.buttons().get("hud_message 1"),
                "Mandatory sign-in replacement did not publish the accepted mail");

    const auto next = state.worldNextUpdate;
    queue.insertPack(next, Test::basePackEvent(worldEventKindName(kind)));
    state.date = next + 1;
    desktop.update(++now);
    require(state.worldNextUpdate > next && Test::firstScheduledDeadline(queue, kind) == deadline + 28800 &&
                !desktop.takeError(), "The retired file view blocked a later sweep");
    signIn(newPassword);
    require(state.route == route && f.session.permitsRemote(RemoteOperation::ListFiles),
            "Could not renew access with the rotated credential on the same connection");
}

void errorNoticeOrder(SDL_Renderer &renderer, Fixture &fixture, const fs::path &root, std::string_view mode) {
    auto &shared = *fixture.shared;
    Desktop desktop(renderer, shared, fixture.session, *fixture.session.state(), 0, Desktop::Entry::Restored);
    auto &messages = desktop.messages();
    const auto source = Detail::readFile(root / "desktop_error_notices.lua", 65536);
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    const auto time = [](Args args) { return static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])); };
    Test::Scenario::Snapshots<std::vector<std::uint8_t>> records;
    Test::Scenario::Snapshots<std::shared_ptr<Button>> controls;
    ScriptProgram suite(std::string(source.begin(), source.end()), "desktop_error_notices.lua", {
        {"reload", {String, Integer}, Nil, [&](Args args) -> ScriptValue {
            const auto &variant = std::get<std::string>(args[0]);
            require(variant == "accepted" || variant == "rejected", "Unknown error notice reload fixture");
            const auto pack = root / "error-notices-reload";
            fs::copy_file(pack / (variant + ".json"), pack / "manifest.json", fs::copy_options::overwrite_existing);
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
            event.key.key = SDLK_F5;
            event.key.mod = SDL_KMOD_SHIFT | SDL_KMOD_ALT;
            desktop.event(event, static_cast<std::uint32_t>(std::get<std::int64_t>(args[1])));
            return {};
        }},
        {"record", {}, Integer, [&](Args) { return records.capture(fixture.encoded()); }},
        {"control", {String}, Integer, [&](Args args) {
            return controls.capture(desktop.buttons().get(std::get<std::string>(args[0])));
        }},
        {"error", {}, String, [&](Args) { return desktop.takeError().value_or(""); }},
        {"open", {}, Nil, [&](Args) -> ScriptValue { open(desktop, renderer); return {}; }},
        {"block", {Integer}, Nil, [&](Args args) -> ScriptValue {
            const auto title = shared.content->catalogs().lookup(shared.locale, "hacker-elite:ui.action.failed.title");
            require(messages.show(title, title, time(args)), "Could not open blocking modal");
            return {};
        }},
        {"clock_failure", {Integer}, Nil, [&](Args args) -> ScriptValue {
            desktop.reportClockFailure(time(args));
            return {};
        }},
        {"save_failure", {Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
            desktop.reportSaveFailure(time(args), static_cast<Debug::ErrorReference>(std::get<std::int64_t>(args[1])));
            return {};
        }},
        {"click", {Integer, String}, Nil, [&](Args args) -> ScriptValue {
            click(desktop, renderer, std::get<std::string>(args[1]), time(args));
            return {};
        }},
        {"has_control", {String}, Boolean, [&](Args args) { return bool(desktop.buttons().get(std::get<std::string>(args[0]))); }},
        {"update", {Integer}, Nil, [&](Args args) -> ScriptValue { desktop.update(time(args)); return {}; }},
        {"visible", {}, Boolean, [&](Args) { return messages.visible(); }},
        {"title", {}, String, [&](Args) { return caption(desktop, "msgbox_title"); }},
        {"body", {}, String, [&](Args) { return std::string(messages.text()); }},
        {"reference", {}, String, [&](Args) { return std::string(messages.errorReference()); }},
        {"close", {}, Nil, [&](Args) -> ScriptValue { messages.close(); return {}; }},
    });
    const std::array<ScriptValue, 1> args{std::string(mode)};
    std::get<std::monostate>(suite.invoke("run", args));
}

void frameReload(SDL_Renderer &renderer, const fs::path &root, const fs::path &data, const fs::path &base,
                 const fs::path &font, const fs::path &example) {
    Fixture fixture(root, data, base, font, example, "frame-development");
    auto &state = *fixture.session.state();
    std::uint32_t now = 1000;
    Desktop desktop(renderer, *fixture.shared, fixture.session, state, 0, Desktop::Entry::Restored,
                    [&] { return now; }, WorldUpdateExecution::Background);
    open(desktop, renderer);
    state.speed = 1;
    std::vector<std::uint8_t> before;
    std::optional<SessionState> expected;

    class MissionSample final : public Task {
    public:
        MissionSample(const SessionState &state, std::int64_t &seen) : _state(state), _seen(seen) {}
        void tick(std::int32_t) override { _seen = static_cast<std::int64_t>(_state.missions.size()); }
        void cancel() noexcept override {}

    private:
        const SessionState &_state;
        std::int64_t &_seen;
    };

    std::int64_t sample = -1;
    fixture.session.tasks()->add("MissionSample", 1, std::make_unique<MissionSample>(state, sample));
    using enum ScriptKind;
    const auto source = Detail::readFile(root / "desktop_frame_reload.lua", maxScriptSourceBytes);
    ScriptProgram scenario(std::string(source.begin(), source.end()), "desktop_frame_reload.lua", {
        {"sample_frame", {}, Integer, [&](auto) {
            sample = -1;
            now += 200;
            desktop.update(now);
            return sample;
        }},
        {"start_worker", {}, Nil, [&](auto) -> ScriptValue {
            state.speed = 3;
            fixture.enqueue();
            before = fixture.encoded();
            SessionWorldUpdates serial(fixture.session);
            const auto proposal = serial.propose(++now);
            require(proposal.has_value(), "Could not prepare inline frame reload baseline");
            expected.emplace(serial.preview(*proposal).state());
            desktop.update(now);
            return {};
        }},
        {"held", {}, Boolean, [&](auto) { return desktop.worldClockHeld(); }},
        {"worker_pending", {}, Boolean, [&](auto) { return desktop.worldWorkerPending(); }},
        {"animating", {}, Boolean, [&](auto) { return desktop.animating(); }},
        {"same_world", {}, Boolean, [&](auto) { return fixture.encoded() == before; }},
        {"completed_world", {}, Boolean, [&](auto) { return state.sameWorld(expected.value()); }},
        {"modal", {}, Boolean, [&](auto) { return desktop.messages().visible(); }},
        {"dismiss", {}, Nil, [&](auto) -> ScriptValue { desktop.messages().close(); return {}; }},
        {"contains", {String, String}, Boolean, [](auto args) {
            return std::get<std::string>(args[0]).find(std::get<std::string>(args[1])) != std::string::npos;
        }},
        {"diagnostic", {}, String, [&](auto) { return desktop.takeError().value_or(""); }},
        {"write_policy", {String, String}, Nil, [&](auto args) -> ScriptValue {
            const auto &name = std::get<std::string>(args[0]);
            require(name == "layout" || name == "frame" || name == "services" || name == "update" || name == "frame_activity",
                    "Unknown frame fixture source");
            std::ofstream file(root / "frame-development" / (name + ".lua"), std::ios::binary);
            file << std::get<std::string>(args[1]);
            file.close();
            require(!file.fail(), "Could not write frame fixture source");
            return {};
        }},
        {"reload", {}, Nil, [&](auto) -> ScriptValue {
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
            event.key.key = SDLK_F5;
            event.key.mod = SDL_KMOD_SHIFT | SDL_KMOD_ALT;
            desktop.event(event, ++now);
            return {};
        }},
        {"publish_worker", {}, Integer, [&](auto) -> ScriptValue {
            const auto deadline = SDL_GetTicks() + 10000;
            while (desktop.worldWorkerPending() && SDL_GetTicks() < deadline) {
                sample = -1;
                now += 2000;
                desktop.update(now);
                SDL_Delay(1);
            }
            return sample;
        }},
    });
    scenario.invoke("run");
}

void run(SDL_Renderer &renderer, const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         const fs::path &example) {
    frameReload(renderer, root, data, base, font, example);
    {
        Fixture f(root, data, base, font, example, "presentation-update");
        auto &state = *f.session.state();
        require(f.session.usesGameplay(ContentSet::load({base}, &f.shared->data)),
                "Desktop presentation replacement changed gameplay identity");
        Desktop desktop(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        state.speed = 0;
        const auto before = f.encoded();
        desktop.update(1001);
        const auto error = desktop.takeError();
        require(error == "desktop-update: Desktop presentation update failed" &&
                    desktop.messages().visible() && f.encoded() == before,
                "Retained presentation failure exposed details or changed the paused world");
        desktop.update(1002);
        require(!desktop.takeError(), "Failed presentation instance ran again");
    }
    {
        Fixture f(root, data, base, font, example, "duplicate-service");
        auto &state = *f.session.state();
        Desktop desktop(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        state.speed = 0;
        const auto before = f.encoded();
        desktop.update(1001);
        require(desktop.takeError() == "desktop-services: Desktop service update failed" &&
                    desktop.messages().visible() && f.encoded() == before,
                "Duplicate service ran or its diagnostic changed the paused world");
        desktop.update(1002);
        require(!desktop.takeError(), "Failed service instance ran again");
    }
    {
        Fixture f(root, data, base, font, example, "omitted-world-update");
        auto &state = *f.session.state();
        Desktop desktop(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored, {},
                        WorldUpdateExecution::Background);
        open(desktop, renderer);
        state.speed = 3;
        f.enqueue();
        const auto before = f.encoded();
        require(desktop.canAdvanceSessionClock(), "A live Desktop blocked the session clock without a worker");
        desktop.update(1001);
        require(desktop.worldClockHeld() && !desktop.canAdvanceSessionClock() && f.encoded() == before,
                "Lua world update did not hold the clock while its detached proposal was pending");
        desktop.update(1002);
        require(!desktop.worldClockHeld() && !desktop.canAdvanceSessionClock() &&
                    desktop.takeError() == "desktop-frame: Desktop frame update failed" &&
                    desktop.messages().visible() && f.encoded() == before,
                "A frame that omitted world update retained its worker or published the proposal");
        desktop.messages().close();
        desktop.update(1003);
        require(!desktop.takeError() && !desktop.animating() && f.encoded() == before,
                "A retired frame resumed simulation or kept requesting updates");
    }
    {
        Fixture f(root, data, base, font, example, "retired-service-frame");
        class RetiringTask final : public Task {
        public:
            explicit RetiringTask(GameSession &session) : _session(session) {}
            void tick(std::int32_t) override { _session.reset(); }
            void cancel() noexcept override {}

        private:
            GameSession &_session;
        };
        std::uint32_t now = 1000;
        Desktop desktop(renderer, *f.shared, f.session, *f.session.state(), 0, Desktop::Entry::Restored, [&] { return now; });
        open(desktop, renderer);
        f.session.tasks()->add("FixtureRetirement", 1, std::make_unique<RetiringTask>(f.session));
        now += 2000;
        desktop.update(now);
        require(!f.session.state() && !desktop.takeError(),
                "A service frame continued after its task owner retired");
    }
    {
        Fixture f(root, data, base, font, example, "world-proposals");
        auto &state = *f.session.state();
        SessionWorldUpdates updates(f.session);
        const auto rejects = [](const auto &attempt) {
            try {
                attempt();
            } catch (const std::logic_error &) {
                return true;
            }
            return false;
        };
        state.speed = 0;
        require(!updates.propose(1), "A paused tick created a proposal");
        prepareSessionCommand(f.session, SetSessionSpeed{3}).commit(f.session);
        state.date = state.worldNextUpdate + 1;
        const auto empty = updates.propose(1);
        require(empty && !updates.preview(*empty).preview(), "The empty tick was not a lightweight proposal");
        prepareSessionCommand(f.session, SetSessionSpeed{0}).commit(f.session);
        const auto paused = f.encoded();
        const auto cursor = state.worldNextUpdate;
        require(rejects([&] { updates.reply(*empty, WorldUpdateDecision::Accept); }) && f.encoded() == paused,
                "A lightweight proposal advanced the paused world");
        prepareSessionCommand(f.session, SetSessionSpeed{3}).commit(f.session);
        const auto resumed = updates.propose(2);
        require(resumed && !updates.preview(*resumed).preview() &&
                    updates.reply(*resumed, WorldUpdateDecision::Accept) && state.worldNextUpdate > cursor,
                "Resuming lost the pending world tick");
        f.enqueue();
        const auto original = f.encoded();
        const auto files = disk(root / "active");
        const auto first = updates.propose(2);
        require(first && first->revision == f.session.revision() && updates.preview(*first).preview(),
                "A due world tick did not produce a preview");
        require(rejects([&] { updates.propose(2); }), "A second tick replaced an unanswered proposal");
        require(f.encoded() == original && updates.reply(*first, WorldUpdateDecision::Reject) &&
                    f.encoded() == original,
                "Preparing or rejecting a tick changed the accepted world");

        const auto second = updates.propose(3);
        require(second && second->sequence > first->sequence &&
                    !updates.reply(*first, WorldUpdateDecision::Accept) &&
                    !updates.reply(*first, WorldUpdateDecision::Reject) && updates.preview(*second).preview(),
                "A late reply replaced or consumed a newer proposal");
        const auto expectedRandom = updates.preview(*second).state().randomSeed;
        const auto expectedCursor = updates.preview(*second).state().worldNextUpdate;
        require(updates.reply(*second, WorldUpdateDecision::Accept) && state.mail->pending.empty() &&
                    state.messages.size() == 3 && state.missions.empty() &&
                    state.randomSeed == expectedRandom && state.worldNextUpdate == expectedCursor,
                "Accepting the proposal did not publish the prepared mail and mission changes");
        const auto accepted = f.encoded();
        require(!updates.reply(*second, WorldUpdateDecision::Accept) && f.encoded() == accepted &&
                    disk(root / "active") == files,
                "A duplicate acceptance changed the accepted world or wrote storage");

        const auto superseded = updates.propose(4);
        require(superseded.has_value(), "An active tick had no proposal");
        ++state.date;
        const auto advanced = f.encoded();
        require(rejects([&] { updates.reply(*superseded, WorldUpdateDecision::Accept); }) &&
                    !updates.reply(*superseded, WorldUpdateDecision::Reject) && f.encoded() == advanced,
                "A stale proposal overwrote newer clock state in the same session");

        const auto stale = updates.propose(5);
        require(stale.has_value(), "A failed reply retained the proposal");
        f.session.reset();
        require(!updates.reply(*stale, WorldUpdateDecision::Accept) && !f.session.state(),
                "A reply to a retired session published a world update");
    }
    for (const std::string_view name : {"default-frames", "quiet-frames", "quiet-redraw"}) {
        Fixture f(root, data, base, font, example, name);
        auto &state = *f.session.state();
        Desktop desktop(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored);
        open(desktop, renderer);

        using enum ScriptKind;
        const auto source = Detail::readFile(root / "desktop_activity.lua", maxScriptSourceBytes);
        ScriptProgram scenario(std::string(source.begin(), source.end()), "desktop_activity.lua", {
            {"speed", {Integer}, Nil, [&](auto args) -> ScriptValue {
                state.speed = static_cast<unsigned>(std::get<std::int64_t>(args[0]));
                return {};
            }},
            {"update", {Integer}, Nil, [&](auto args) -> ScriptValue {
                desktop.update(static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                return {};
            }},
            {"animating", {}, Boolean, [&](auto) { return desktop.animating(); }},
            {"tooltip", {String, Integer}, Nil, [&](auto args) -> ScriptValue {
                desktop.buttons().requestTooltip(std::get<std::string>(args[0]),
                                                static_cast<std::uint32_t>(std::get<std::int64_t>(args[1])));
                return {};
            }},
            {"tooltip_animating", {}, Boolean, [&](auto) { return desktop.buttons().tooltipAnimating(); }},
            {"tooltip_at", {Integer, Integer}, Boolean, [&](auto args) {
                const auto tooltip = desktop.buttons().get("tooltip");
                return tooltip && tooltip->bounds.x == std::get<std::int64_t>(args[0]) &&
                    tooltip->bounds.w == std::get<std::int64_t>(args[1]);
            }},
            {"tooltip_caption", {}, String, [&](auto) { return caption(desktop, "tooltip"); }},
        });
        const std::array<ScriptValue, 2> args{name == "default-frames", name == "quiet-frames"};
        scenario.invoke("check_tooltip", args);
    }
    {
        Fixture f(root, data, base, font, example, "worker");
        auto &state = *f.session.state();
        Desktop desktop(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored, {},
                        WorldUpdateExecution::Background);
        open(desktop, renderer);
        state.speed = 3;
        f.enqueue();
        const auto accepted = f.encoded();
        SessionWorldUpdates serial(f.session);
        const auto inlineTick = serial.propose(1001);
        require(inlineTick.has_value(), "Inline baseline did not prepare a tick");
        const auto expected = serial.preview(*inlineTick).state();

        {
            SessionWorldUpdates retired(f.session, WorldUpdateExecution::Background);
            require(!retired.advance(1001) && retired.holdingClock(), "Worker did not start before retirement");
        }
        require(f.encoded() == accepted, "Destroying a pending worker published its proposal");

        SessionWorldUpdates cancelled(f.session, WorldUpdateExecution::Background);
        require(!cancelled.advance(1001) && cancelled.holdingClock(), "Worker did not capture the due tick");
        state.speed = 0;
        const auto paused = f.encoded();
        const auto cancelDeadline = SDL_GetTicks() + 10000;
        do {
            require(!cancelled.advance(1002), "A pause accepted the worker result");
            SDL_Delay(1);
        } while (cancelled.backgroundPending() && SDL_GetTicks() < cancelDeadline);
        require(!cancelled.backgroundPending() && !cancelled.holdingClock() && f.encoded() == paused,
                "A paused worker changed the session or kept its job");
        state.speed = 3;

        desktop.update(1003);
        require(desktop.worldClockHeld() && f.encoded() == accepted, "Worker submission changed the accepted world");
        state.speed = 0;
        require(!desktop.worldClockHeld() && desktop.animating(), "A pending worker lost its update after pause");
        state.speed = 3;
        click(desktop, renderer, "hud_finance", 1004);
        require(desktop.buttons().get("finance_balance") && f.encoded() == accepted,
                "Desktop could not process navigation while the world proposal was pending");
        desktop.draw();
        check(SDL_RenderPresent(&renderer));
        desktop.takeSoundCommands();
        const auto deadline = SDL_GetTicks() + 10000;
        std::uint32_t now = 1005;
        while (desktop.worldClockHeld() && SDL_GetTicks() < deadline) {
            SDL_Delay(1);
            desktop.update(now++);
        }
        require(!desktop.worldClockHeld() && state.sameWorld(expected),
                "Worker publication diverged from inline world evaluation");
        completed(f, desktop, false);

        f.session.reset();
        require(!desktop.worldClockHeld(), "Retiring the session held its clock");
    }
    for (const std::string_view name : {"worker-speed", "worker-invalid"}) {
        Fixture f(root, data, base, font, example, name);
        auto &state = *f.session.state();
        state.speed = 2;
        f.enqueue();
        SessionWorldUpdates serial(f.session);
        const auto baseline = serial.propose(1001);
        require(baseline.has_value(), "Missing inline baseline for worker policy");
        const auto expected = serial.preview(*baseline).state();
        const auto before = f.encoded();
        SessionWorldUpdates updates(f.session, WorldUpdateExecution::Background);
        std::optional<WorldUpdateId> proposal;
        if (name == "worker-invalid") {
            bool rejected = false;
            try {
                updates.advance(1001);
            } catch (const std::runtime_error &error) {
                rejected = std::string_view(error.what()) == "Invalid world worker eligibility result";
            }
            require(rejected && !updates.backgroundPending() && f.encoded() == before,
                    "Invalid worker policy started a job or changed the world");
            proposal = updates.advance(1001);
        } else {
            require(!updates.advance(1001) && updates.holdingClock(), "Worker policy did not admit speed two");
            const auto deadline = SDL_GetTicks() + 10000;
            do {
                proposal = updates.advance(1001);
                if (!proposal) SDL_Delay(1);
            } while (!proposal && updates.backgroundPending() && SDL_GetTicks() < deadline);
        }
        require(proposal && updates.preview(*proposal).state().sameWorld(expected) && f.encoded() == before,
                "Worker policy changed evaluation or published before acceptance");
        require(updates.reply(*proposal, WorldUpdateDecision::Accept) && state.sameWorld(expected),
                "Worker policy result did not publish like the inline update");
    }
    {
        Fixture f(root, data, base, font, example, "worker-activity");
        auto &state = *f.session.state();
        state.speed = 3;
        state.worldNextUpdate = state.date - 1;
        state.randomSeed = 12345;
        require(state.worldSchedule &&
                    (state.worldSchedule->events.empty() || state.date <= state.worldSchedule->events.front().date) &&
                    state.mail->pending.empty(),
                "Activity-only fixture has other work due");
        const auto before = f.encoded();
        const auto expected = f.session.prepareWorldUpdate(1001).state();
        require(expected.randomSeed != state.randomSeed && expected.worldNextUpdate > state.worldNextUpdate,
                "Activity-only inline tick did not prepare RNG and clock progress");
        SessionWorldUpdates updates(f.session, WorldUpdateExecution::Background);
        require(!updates.advance(1001) && updates.holdingClock(), "Lua did not admit the activity-only tick");
        const auto deadline = SDL_GetTicks() + 10000;
        std::optional<WorldUpdateId> proposal;
        do {
            proposal = updates.advance(1001);
            if (!proposal) SDL_Delay(1);
        } while (!proposal && updates.backgroundPending() && SDL_GetTicks() < deadline);
        require(proposal && !updates.preview(*proposal).preview() && f.encoded() == before,
                "Activity-only worker copied or published its result before acceptance");
        require(updates.reply(*proposal, WorldUpdateDecision::Accept) && state.sameWorld(expected),
                "Activity-only worker diverged from inline publication");
    }
    {
        Fixture f(root, data, base, font, example, "worker-connection");
        auto &state = *f.session.state();
        state.speed = 3;
        f.enqueue();
        SessionWorldUpdates updates(f.session, WorldUpdateExecution::Background);
        require(!updates.advance(1001) && updates.holdingClock(), "Worker did not start before connection");
        auto connection = f.session.prepareConnection({"127.0.0.1", "128.185.0.4"}, true, *f.shared->content);
        f.session.commitConnection(connection);
        require(!updates.holdingClock(), "Connecting retained a disconnected worker's clock hold");
        state.speed = 0;
        const auto connected = f.encoded();
        const auto deadline = SDL_GetTicks() + 10000;
        do {
            require(!updates.advance(1002), "Connecting published a disconnected worker's result");
            if (updates.backgroundPending()) SDL_Delay(1);
        } while (updates.backgroundPending() && SDL_GetTicks() < deadline);
        require(!updates.backgroundPending() && f.encoded() == connected,
                "Retiring the disconnected worker changed the connected state");
    }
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
    const Test::InspectionScenario statusScenario(renderer, *SDL_GetRenderWindow(&renderer), root, "status_world.lua");
    for (const std::string name : {"snapshot", "world-refresh-status-deferred", "world-refresh-status-rejected"}) {
        Fixture f(root, data, base, font, example, name);
        auto &state = *f.session.state();
        Desktop desktop(renderer, *f.shared, f.session, state, 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        const auto files = disk(root / "active");
        std::vector<std::uint8_t> before;
        const SDL_Rect clip{10, 20, 30, 40};
        using enum ScriptKind;
        using Test::Scenario::Args;
        statusScenario(name.ends_with("rejected") ? "rejected" : "accepted", desktop, *f.shared, 1000, {
            {"enqueue_completion", {}, Nil, [&](Args) -> ScriptValue {
                f.enqueue();
                before = f.encoded();
                desktop.takeSoundCommands();
                check(SDL_SetRenderClipRect(&renderer, &clip));
                return {};
            }},
            {"uplink_rating", {}, Integer, [&](Args) -> ScriptValue { return std::int64_t(state.uplinkRating); }},
            {"world_unchanged", {}, Boolean, [&](Args) -> ScriptValue { return f.encoded() == before; }},
            {"save_unchanged", {}, Boolean, [&](Args) -> ScriptValue { return disk(root / "active") == files; }},
            {"restore_clip", {}, Boolean, [&](Args) -> ScriptValue {
                SDL_Rect actual{};
                check(SDL_GetRenderClipRect(&renderer, &actual));
                const bool retained = SDL_RenderClipEnabled(&renderer) && SDL_RectsEqual(&clip, &actual);
                check(SDL_SetRenderClipRect(&renderer, nullptr));
                return retained;
            }},
        });
    }
    for (const auto name : {"collision", "bad-status", "bad-finance", "cue-capacity", "caught", "caught-collision",
                            "caught-gateway-collision", "world-refresh-reversed", "world-refresh-omitted",
                            "world-refresh-duplicate", "world-cues-custom", "world-cues-rejected",
                            "world-presentation-cues-first", "world-presentation-omitted", "world-presentation-wrong-route"}) {
        const std::string_view scenario(name);
        Fixture f(root, data, base, font, example, scenario, scenario == "bad-finance");
        if (scenario == "cue-capacity") {
            f.enqueue(34);
            f.session.state()->date = f.session.state()->worldNextUpdate;
        }
        Desktop desktop(renderer, *f.shared, f.session, *f.session.state(), 0, Desktop::Entry::Restored);
        open(desktop, renderer);
        const bool status = scenario == "bad-status" || scenario.starts_with("world-refresh-");
        if (status || scenario == "bad-finance") {
            click(desktop, renderer, status ? "hud_status" : "hud_finance", 1001);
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
        const auto local = status                    ? caption(desktop, "status_uplinkrating")
                           : scenario == "bad-finance" ? caption(desktop, "finance_balance")
                                                       : "";
        desktop.update(6002);
        if (scenario == "world-cues-custom") {
            completed(f, desktop, false, {"sounds/runsoftware.wav", .75f});
        } else if (scenario == "world-presentation-cues-first") {
            completed(f, desktop, false);
        } else if (scenario == "world-refresh-reversed") {
            completed(f, desktop, false);
            require(caption(desktop, "status_uplinkrating") == local,
                    "Reordered world refresh changed the Status entry snapshot");
        } else if (scenario == "caught") {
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
            if (scenario == "world-cues-rejected")
                require(error->find("World-update audio must return an empty string") != std::string::npos,
                        "Rejected cue selection did not reject the world candidate");
            if (scenario == "world-presentation-omitted")
                require(error->find("Incomplete world-update presentation") != std::string::npos,
                        "Omitted refresh did not reject the world candidate");
            if (scenario == "world-presentation-wrong-route")
                require(error->find("Invalid world-update presentation route") != std::string::npos,
                        "Incompatible pane did not reject the world candidate");
            if (scenario == "world-refresh-omitted")
                require(error->find("Incomplete world refresh preparation") != std::string::npos,
                        "Missing preflight did not reject the world candidate");
            if (scenario == "world-refresh-duplicate")
                require(error->find("Duplicate or unavailable world refresh") != std::string::npos,
                        "Duplicate preflight did not reject the world candidate");
            if (!local.empty())
                require(caption(desktop, status ? "status_uplinkrating" : "finance_balance") == local,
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
    for (const std::string_view name : {"error-notices-default", "error-notices-clock-first", "error-notices-invalid",
                                       "error-notices-custom-text", "error-notices-rejected-text", "error-notices-unrenderable-text",
                                       "error-notices-deferred", "error-notices-unavailable", "error-notices-reload"}) {
        Fixture fixture(root, data, base, font, example, name);
        errorNoticeOrder(renderer, fixture, root, name);
    }
    rewardIdentity(renderer,root,data,base,font,example);
    for (const std::string_view name : {"reset-files", "reset-dedicated", "remote-refresh-rejected",
                                         "remote-replacement-rejected", "reset-map-collapse", "reset-map-invalid"}) {
        Fixture fixture(root, data, base, font, example, name);
        rotateFilesAccess(renderer, fixture, root, name);
    }
    sendFlows(renderer, root, data, base, font, example);
    sendRestarts(renderer, root, data, base, font, example);
    interestFlows(renderer, root, data, base, font, example);
}
} // namespace
int main(int argc, char **argv) {
    try {
        require(argc == 6 || (argc==7 && std::string_view(argv[6])=="--npc"), "Expected resources, ICU, base, font and example paths");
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
        if(argc==7)npcTrace(*renderer,fs::u8path(argv[1]),fs::u8path(argv[2]),fs::u8path(argv[3]),fs::u8path(argv[4]),fs::u8path(argv[5]));
        else run(*renderer, fs::u8path(argv[1]), fs::u8path(argv[2]), fs::u8path(argv[3]), fs::u8path(argv[4]),
            fs::u8path(argv[5]));
        if(argc==7)std::cout << "Desktop active/passive caught effects, disconnected views and rollback passed\n";
        else std::cout << "Desktop world publication, native view timing, rollback, caught results and selected save/reload "
                          "passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
