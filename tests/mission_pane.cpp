// SPDX-License-Identifier: GPL-3.0-or-later
#include "inspection_scenario.h"
#include "game/session_creation.h"
#include "game/file_mission.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "company_world_fixture.h"
#include <SDL3/SDL_main.h>
#include <fstream>
#include <iostream>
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
        if (variant == "reload")
            args.insert(args.end(), {"--pack", utf8(root / "alternate-mission"), "--dev-pack", utf8(base)});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (!variant.empty() && variant != "reload")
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
    const Test::InspectionScenario suite(*renderer, *window, root, "mission.lua");
    const auto inspect = [&](const std::string &name, const CatalogLoginData &shared, GameSession &session,
                             std::string variant = {}) {
        using enum ScriptKind;
        using Test::Scenario::text;
        using Test::Scenario::number;
        const auto &content = *shared.content;
        auto &state = *session.state();
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, shared, session, state, 0, Desktop::Entry::Restored);
        desktop.start(0);
        Test::Scenario::Snapshots<std::vector<std::uint8_t>> records;
        const auto resolve = [&](const SessionText &field) { return formatSessionText(content, shared.locale, field); };
        suite(name, desktop, shared, 0, {
            {"variant", {}, String, [&](auto) { return variant; }},
            {"record", {}, Integer, [&](auto) { return records.capture(encodeSessionRecord(state, content)); }},
            {"number", {String}, Integer, [&](auto a) -> std::int64_t {
                const auto &key = text(a[0]);
                if (key == "messages") return state.messages.size();
                if (key == "missions") return state.missions.size();
                if (key == "speed") return state.speed;
                if (key == "balance") return state.account.balance;
                if (key == "logs") return state.account.logs.size();
                if (key == "rating") return state.uplinkRating;
                if (key == "score") return state.mail->uplinkScore;
                throw std::runtime_error("Unknown scenario number");
            }},
            {"field", {String}, String, [&](auto a) {
                const auto &key = text(a[0]);
                if (key == "from") return resolve(state.messages.back().from);
                if (key == "sender") return state.messages.back().sender;
                if (key == "company") return state.companyWorld.value().companies.at(0).name;
                const auto &mission = state.missions.at(0);
                if (key == "employer") return resolve(mission.employer);
                if (key == "description") return resolve(mission.description);
                if (key == "details") return resolve(mission.details);
                if (key == "contact") return mission.contact;
                if (key == "link") return resolve(state.findHost(mission.links.at(0))->name);
                throw std::runtime_error("Unknown scenario text");
            }},
            {"clock", {Integer}, Nil, [&](auto a) -> ScriptValue {
                session.updateClock(number(a[0]));
                return {};
            }},
            {"set_speed", {Integer}, Nil, [&](auto a) -> ScriptValue {
                state.speed = number(a[0]);
                return {};
            }},
            {"shift", {}, Nil, [&](auto) -> ScriptValue {
                require(!state.missions.empty(), "No assignment to remove");
                state.missions.erase(state.missions.begin());
                return {};
            }},
            {"store", {}, Nil, [&](auto) -> ScriptValue {
                desktop.storeState();
                return {};
            }},
            {"draft", {String}, String, [&](auto a) {
                const auto &key = text(a[0]);
                if (key == "to") return state.draft.to;
                if (key == "subject") return state.draft.subject;
                if (key == "body") return state.draft.body;
                throw std::runtime_error("Unknown draft field");
            }},
            {"claim_matches", {}, Boolean, [&](auto) {
                const auto &mission = state.missions.at(0);
                return state.draft.claims == std::vector<MissionClaim>{{mission.id, resolve(mission.description)}};
            }},
            {"claim_count", {}, Integer, [&](auto) { return std::int64_t(state.draft.claims.size()); }},
            {"evaluate", {String}, String, [&](auto a) -> std::string {
                auto submission = state.draft;
                submission.body = text(a[0]);
                submission.attachment = FileData{"Uplink test data", 1, 6, 0, 0, 1, 0};
                FileMissionRule evaluator(content);
                const auto outcome = evaluator.evaluate(state.missions.at(0), submission, submission.claims.at(0));
                if (outcome == FileMissionOutcome::Completed) return "completed";
                if (outcome == FileMissionOutcome::Unmatched) return "unmatched";
                throw std::runtime_error("Unexpected file mission outcome");
            }},
            {"cues", {Integer}, String, [&](auto a) {
                std::string result;
                for (const auto &command : desktop.takeSoundCommands()) {
                    const auto *cue = std::get_if<PlaySound>(&command);
                    require(cue && cue->gain == number(a[0]) / 100.f, "Unexpected sound or gain");
                    if (!result.empty()) result += " ";
                    result += cue->resource;
                }
                return result;
            }},
        });
        require(snapshot(root / "active") == files, "Mission view wrote profile storage");
        if (auto error = desktop.takeError()) throw std::runtime_error(*error);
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
        inspect("resumed", *shared, session, resume);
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
        inspect("timed", *shared, session);
        require(state.missions.back().id == survivor && state.missions.back().ruleState == 7,
                "Abandonment changed the other authored assignment");
        const auto deadline = [&](const SessionState &current, std::uint32_t id) {
            return std::ranges::any_of(current.worldSchedule->events,
                [&](const auto &event) { return missionDeadlineAssignment(content, event) == id; });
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
        inspect("details", *shared, session);
    }
    {
        auto shared = load("translation");
        GameSession session;
        prepare(*shared, session);
        const auto profile = session.state()->profile;
        inspect("translated_claim", *shared, session);
        const auto draft = session.state()->draft;
        const auto description = draft.claims.at(0).description;
        session.save(*shared->sessions, *shared->content);
        const auto saved = snapshot(root / "active");
        session.reset();
        shared->content = std::make_unique<const ContentSet>(ContentSet::load({base}, &shared->data));
        shared->locale = "fr";
        GameSession restored;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        restored.publish(opening, *shared->content);
        inspect("reload_claim", *shared, restored);
        require(restored.state()->draft == draft &&
                    formatSessionText(*shared->content, shared->locale, restored.state()->missions[0].description) !=
                        description &&
                    snapshot(root / "active") == saved,
                "Reopening under another locale/catalog regenerated the saved claim or wrote storage");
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
        inspect("stale", *shared, session);
    }
    {
        auto shared = load("reload");
        GameSession session;
        prepare(*shared, session);
        inspect("reload_confirmation", *shared, session);
    }
    {
        const auto pack = root / "alternate-mission";
        fs::copy_file(pack / "original.json", pack / "manifest.json", fs::copy_options::overwrite_existing);
        auto shared = load("reload");
        GameSession session;
        prepare(*shared, session);
        inspect("poll_reload", *shared, session);
    }
    {
        auto shared = load("reader-form");
        GameSession session;
        prepare(*shared, session);
        inspect("invalid_reader_form", *shared, session);
    }
    for (const std::string variant : {"translation", "fallback", "bad-title", "bad-body", "bad-tip",
                                      "bad-header", "bad-confirm", "bad-reply", "alternate"}) {
        auto shared = load(variant == "fallback" ? "" : variant);
        if (variant == "fallback") shared->locale = "fr";
        GameSession session;
        prepare(*shared, session);
        if (variant == "translation" || variant == "alternate")
            require(ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                    "Mission presentation changed gameplay selection");
        inspect(variant == "alternate" ? "replacement" : "localized", *shared, session, variant);
    }
    {
        auto shared = load("notification-handoff");
        GameSession session;
        prepare(*shared, session, true);
        auto &state = *session.state();
        state.uplinkRating = 3;
        state.mail->uplinkScore = 6;
        state.missions.front().difficulty = 1;
        inspect("notification_handoff", *shared, session);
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
                mission.contact = "survey-team@example.test";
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
        const auto before = state;
        inspect("failure", *shared, session, scenario);
        if (scenario == "stale" || scenario == "error" || scenario == "unsupported") continue;
        require(state.missionBoard == before.missionBoard && state.draft == before.draft &&
                    state.progress == before.progress && state.neuromancerRating == before.neuromancerRating &&
                    state.mail->neuromancerScore == before.mail->neuromancerScore &&
                    state.links == before.links && state.codes == before.codes &&
                    state.findHost(Test::companyInternal)->display == before.findHost(Test::companyInternal)->display &&
                    *state.findHost(Test::companyInternal)->files == *before.findHost(Test::companyInternal)->files &&
                    state.worldSchedule == before.worldSchedule && state.randomSeed == before.randomSeed,
                "Abandonment modified unrelated session data");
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
