// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "session_record_frame.h"
#include "app/desktop.h"
#include "actor_world_fixture.h"
#include "financial_world_fixture.h"
#include "game/caught_response.h"
#include "game/game_date.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <source_location>
#include <nlohmann/json.hpp>

using namespace HackerElite;
namespace {
namespace fs = std::filesystem;
constexpr std::uint32_t period = 2592000;
// Fast steps stop at security sweeps, daily fine checks and weekly expiry.
constexpr unsigned framesPerMonth = period / 28800 + period / 86400 + period / 604800 + 8;
constexpr std::array nativeLoans{3050, 3151, 3256, 3364, 3476, 3591};
constexpr std::array cappedLoans{3005, 3010, 3015, 3020, 3025, 3030};
void require(bool value, std::string_view why) {
    if (!value)
        throw std::runtime_error(std::string(why));
}
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F operation, const std::source_location caller = std::source_location::current()) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected recurring rejection at line " + std::to_string(caller.line()));
}
std::string utf8(const fs::path &path) {
    const auto bytes = path.u8string();
    return {bytes.begin(), bytes.end()};
}
auto disk(const fs::path &root) {
    std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>> result;
    for (const auto &entry : fs::directory_iterator(root))
        if (entry.is_regular_file())
            result.emplace(entry.path().filename(),
                           std::pair{Detail::readFile(entry.path(), 4 * 1024 * 1024), entry.last_write_time()});
    return result;
}
struct Fixture {
    using Seed = void (*)(SessionState &);
    CatalogLoginData *shared;
    std::unique_ptr<const ContentSet> content;
    std::unique_ptr<GameSession> session = std::make_unique<GameSession>();
    std::vector<fs::path> packs;
    fs::path home;
    SessionStorage storage;
    std::uint32_t wall = 0;
    Fixture(CatalogLoginData &services, std::vector<fs::path> selection, fs::path directory, bool create = true,
            Seed seed = nullptr)
        : shared(&services), content(std::make_unique<const ContentSet>(ContentSet::load(selection, &services.data))),
          packs(std::move(selection)), home(std::move(directory)), storage(home) {
        fs::create_directories(home);
        if (!create) {
            OnboardingProfile profile;
            require(OnboardingProfiles(home).load("Agent", profile).succeeded(),
                    "Saved recurring checkpoint is missing");
            auto opening = prepareSession(storage, *content, profile, {});
            session->publish(opening, *content);
            return;
        }
        OnboardingProfile profile{{"Agent", "recurring-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*content)};
        require(OnboardingProfiles(home).create(profile).succeeded() &&
                    OnboardingProfiles(home).complete(profile).succeeded(),
                "Cannot create recurring checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const auto createWorld = [&](ScriptCancellation token) {
            return createSession(*content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                 SessionRandom(12345), token);
        };
        if (seed) {
            auto captured = createWorld({});
            seed(captured);
            storage.save(captured, *content);
        }
        auto opening = prepareSession(storage, *content, profile, createWorld);
        session->publish(opening, *content);
        session->state()->bootComplete = true;
        session->state()->speed = 4;
    }
    auto encoded() const { return encodeSessionRecord(*session->state(), *content); }
    void save() { session->save(storage, *content); }
    void saveLegacyRecurring(std::initializer_list<std::string_view> names) {
        save();
        const auto selected = storage.load(session->state()->profile, *content);
        require(selected.has_value(), "Cannot read saved recurring fixture");
        auto body = nlohmann::json::parse(selected->record.begin() + 8, selected->record.end() - 4);
        for (const auto name : names) {
            bool found = false;
            for (auto &row : body["state"]["world_schedule"]["events"]) {
                if (row["kind"] != "pack-stateless" || row["pack"]["owner"] != "hacker-elite" ||
                    row["pack"]["name"] != name) continue;
                require(row["pack"]["payload"] == "", "Legacy recurring fixture carries a payload");
                row["kind"] = name;
                row.erase("pack");
                found = true;
            }
            require(found, "Missing recurring event in saved fixture");
        }
        const auto record = Test::wireTextFrame(body.dump());
        std::ofstream output(home / ("Agent.state" + std::to_string(selected->slot)), std::ios::binary);
        output.write(reinterpret_cast<const char *>(record.data()), record.size());
        output.close();
        require(!output.fail(), "Cannot write historical recurring fixture");
    }
    void restart(std::vector<fs::path> selection = {}, const SessionState *expected = nullptr) {
        const auto files = disk(home);
        const auto before = expected ? encodeSessionRecord(*expected, *content) : encoded();
        auto selected =
            std::make_unique<const ContentSet>(ContentSet::load(selection.empty() ? packs : selection, &shared->data));
        const auto profile = session->state()->profile;
        auto opening = prepareSession(storage, *selected, profile, {});
        auto replacement = std::make_unique<GameSession>();
        replacement->publish(opening, *selected);
        session.reset();
        content = std::move(selected);
        session = std::move(replacement);
        if (!selection.empty())
            packs = std::move(selection);
        wall = 0;
        require(encoded() == before && disk(home) == files, "Restart changed saved world state or wrote profiles");
    }
    void clock() {
        wall += 151;
        session->updateClock(wall);
    }
    void world() {
        auto change = session->prepareWorldUpdate();
        session->commitSecurity(change);
    }
};
ScriptProgram interestReplay(const fs::path &root, Fixture &continuous, Fixture *restarted = nullptr,
                             fs::path translation = {}) {
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    const auto fixture = [&continuous, restarted](Args args) -> Fixture & {
        if (!std::get<bool>(args[0])) return continuous;
        if (!restarted) throw std::logic_error("Replay has no restarted fixture");
        return *restarted;
    };
    const auto state = [fixture](Args args) -> const SessionState & { return *fixture(args).session->state(); };
    const auto message = [state](Args args) -> const SessionMessage & {
        return state(args).messages.at(std::get<std::int64_t>(args[1]) - 1);
    };
    const auto integer = [](auto value) -> ScriptValue { return std::int64_t(value); };
    const auto random = continuous.session->state()->randomSeed;
    const auto files = std::make_shared<decltype(disk(continuous.home))>();
    const auto source = Detail::readFile(root / "loan_interest_replay.lua", 65536);
    return ScriptProgram(std::string(source.begin(), source.end()), "loan interest replay", {
        {"step_clock", {Boolean}, Nil, [fixture](Args args) -> ScriptValue {
            fixture(args).clock();
            return {};
        }},
        {"dispatch", {Boolean}, Nil, [fixture](Args args) -> ScriptValue {
            fixture(args).world();
            return {};
        }},
        {"save", {Boolean}, Nil, [fixture](Args args) -> ScriptValue {
            fixture(args).save();
            return {};
        }},
        {"restore", {Boolean}, Nil, [restarted, translation = std::move(translation)](Args args) -> ScriptValue {
            if (!restarted) throw std::logic_error("Replay has no restarted fixture");
            if (std::get<bool>(args[0])) {
                auto packs = restarted->packs;
                packs.push_back(translation);
                restarted->restart(std::move(packs));
            } else {
                restarted->restart();
            }
            return {};
        }},
        {"same_record", {}, Boolean, [&continuous, restarted](Args) {
            return restarted && continuous.encoded() == restarted->encoded();
        }},
        {"same_gameplay", {}, Boolean, [&continuous, restarted](Args) {
            return restarted && continuous.content->sha256() == restarted->content->sha256();
        }},
        {"capture_files", {Boolean}, Nil, [fixture, files](Args args) -> ScriptValue {
            *files = disk(fixture(args).home);
            return {};
        }},
        {"files_match", {Boolean}, Boolean, [fixture, files](Args args) {
            return disk(fixture(args).home) == *files;
        }},
        {"date", {Boolean}, Integer, [=](Args args) { return integer(state(args).date); }},
        {"deadline", {Boolean}, Integer, [=](Args args) { return integer(state(args).loanInterestNext.value()); }},
        {"loan", {Boolean}, Integer, [=](Args args) { return integer(state(args).account.loan); }},
        {"balance", {Boolean}, Integer, [=](Args args) { return integer(state(args).account.balance); }},
        {"log_count", {Boolean}, Integer, [=](Args args) { return integer(state(args).account.logs.size()); }},
        {"same_rng", {Boolean}, Boolean, [=](Args args) { return random == state(args).randomSeed; }},
        {"notice_count", {Boolean}, Integer, [=](Args args) { return integer(state(args).messages.size()); }},
        {"next_notice_id", {Boolean}, Integer, [=](Args args) { return integer(state(args).mail->nextMessageId); }},
        {"pending_count", {Boolean}, Integer, [=](Args args) { return integer(state(args).mail->pending.size()); }},
        {"mission_count", {Boolean}, Integer, [=](Args args) { return integer(state(args).missions.size()); }},
        {"schema_count", {Boolean}, Integer, [=](Args args) { return integer(state(args).profile.identity->stateSchemas.size()); }},
        {"message_id", {Boolean, Integer}, Integer, [=](Args args) { return integer(message(args).id); }},
        {"message_date", {Boolean, Integer}, Integer, [=](Args args) { return integer(message(args).date); }},
        {"recipient", {Boolean, Integer}, String, [=](Args args) { return message(args).to; }},
        {"sender", {Boolean, Integer}, String, [=](Args args) { return message(args).sender; }},
        {"subject_provider", {Boolean, Integer}, String, [=](Args args) { return message(args).subject.behavior; }},
        {"body_provider", {Boolean, Integer}, String, [=](Args args) { return message(args).body.behavior; }},
        {"loan_argument", {Boolean, Integer}, Integer, [=](Args args) {
            return integer(std::get<std::int64_t>(message(args).body.arguments.at("loan")));
        }},
    }, {.hostCalls = 8192});
}
void processExpectations(Fixture &continuous, const Fixture &restarted, const fs::path &root, bool custom) {
    fs::copy(restarted.home, root / "process-resumed", fs::copy_options::recursive);
    auto replay = interestReplay(root.parent_path(), continuous);
    for (unsigned count : {5u, 6u}) {
        const std::array<ScriptValue, 2> args{custom, std::int64_t(count)};
        replay.invoke("next_boundary", args);
        const auto bytes = continuous.encoded();
        std::ofstream output(root / ("expected-" + std::to_string(count) + ".bin"), std::ios::binary);
        output.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        output.close();
        require(!output.fail(), "Could not write private process-comparison fixture");
    }
}
void failedReplacement(Fixture &f, const fs::path &base, const fs::path &broken) {
    const auto before = f.encoded();
    const auto files = disk(f.home);
    const auto profile = f.session->state()->profile;
    const auto missing = ContentSet::load({base}, &f.shared->data);
    bool factory = false;
    rejects([&] {
        prepareSession(f.storage, missing, profile, [&](ScriptCancellation) -> SessionState {
            factory = true;
            throw std::runtime_error("Must not create a replacement world");
        });
    });
    require(!factory && f.encoded() == before && disk(f.home) == files,
            "Missing custom content silently replaced or rewrote its saved world");
    const auto selected = ContentSet::load({base, broken}, &f.shared->data);
    auto opening = prepareSession(f.storage, selected, profile, {});
    GameSession failed;
    failed.publish(opening, selected);
    std::uint32_t wall = 0;
    for (unsigned frame=0;frame<framesPerMonth*2&&failed.state()->date<=*failed.state()->loanInterestNext;++frame) {
        failed.updateClock(wall += 151);
        if (failed.state()->date <= *failed.state()->loanInterestNext) {
            auto otherEvents = failed.prepareWorldUpdate();
            failed.commitSecurity(otherEvents);
        }
    }
    require(failed.state()->date>*failed.state()->loanInterestNext,"Failed-provider scenario did not reach interest after other events");
    const auto pending = encodeSessionRecord(*failed.state(), selected);
    rejects([&] { failed.prepareWorldUpdate(); });
    rejects([&] { failed.prepareWorldUpdate(); });
    require(encodeSessionRecord(*failed.state(), selected) == pending && disk(f.home) == files && f.encoded() == before,
            "Restored custom error published its candidate, fell back or damaged another session");
}
void click(Desktop &desktop, SDL_Renderer &renderer, std::string_view id, std::uint32_t now) {
    const auto button = desktop.buttons().get(id);
    require(bool(button), "Required Desktop control is missing: " + std::string(id));
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    event.button.button = SDL_BUTTON_LEFT;
    check(SDL_RenderCoordinatesToWindow(&renderer, button->bounds.x + 1.f, button->bounds.y + 1.f, &event.button.x,
                                        &event.button.y));
    desktop.event(event, now);
}
std::string caption(Desktop &desktop, std::string_view id) {
    const auto button = desktop.buttons().get(id);
    require(bool(button), "Expected caption is missing: " + std::string(id));
    return button->caption;
}
void view(SDL_Renderer &renderer, Fixture &f, bool custom, bool live) {
    const auto files = disk(f.home);
    auto &s = *f.session->state();
    const auto &loans = custom ? cappedLoans : nativeLoans;
    const auto count = live ? 4u : 5u;
    require(s.account.loan == loans[count - 1], "UI fixture lost the accepted recurring loan");
    f.shared->content = std::make_unique<const ContentSet>(ContentSet::load(f.packs, &f.shared->data));
    f.shared->sessions.emplace(f.home);
    Desktop desktop(renderer, *f.shared, *f.session, s, 0, Desktop::Entry::Restored);
    desktop.start(0);
    click(desktop, renderer, "okbutton 0 0 127.0.0.1", 1);
    desktop.update(1000);
    click(desktop, renderer, "hud_finance", 1001);
    click(desktop, renderer, "finance_account 0", 1002);
    std::uint32_t now = 1100;
    for (unsigned i = 0; i < 64 && desktop.buttons().get("dialler.number"); ++i) {
        now = 1100 + i * 110;
        desktop.update(now);
    }
    desktop.update(now += 1000);
    require(bool(desktop.buttons().get("bank_maintitle")), "Recurring UI did not reach the bank menu");
    click(desktop, renderer, "bank_option0", ++now);
    require(caption(desktop, "accountscreen_loan") == std::to_string(loans[count - 1]) &&
                caption(desktop, "accountscreen_loanrate") == "(40% apr)" &&
                caption(desktop, "accountscreen_balance") == "3000" && !desktop.takeError(),
            "Existing account view did not display the retained custom/default loan and rate");
    if (live) {
        desktop.takeSoundCommands();
        for (unsigned i = 0; i < framesPerMonth && s.messages.size() == 5; ++i) {
            f.session->updateClock(now += 151);
            desktop.update(now);
        }
        require(s.messages.size() == 6 && s.account.loan == loans[4],
                "Live Desktop did not apply the fifth selected charge");
        desktop.update(now += 7000);
        require(caption(desktop, "accountscreen_loan") == std::to_string(loans[4]) && !desktop.takeError(),
                "Existing account poll did not refresh after a recurring charge");
    }
    click(desktop, renderer, "hud_message " + std::to_string(s.messages.size() - 1), ++now);
    desktop.update(now += 7000);
    const auto &mail = s.messages.back();
    const auto from = formatSessionText(*f.content, "en", mail.from);
    const auto subject = formatSessionText(*f.content, "en", mail.subject);
    const auto body = formatSessionText(*f.content, "en", mail.body);
    require(from.starts_with("Localized ") && subject.starts_with("Localized ") &&
                caption(desktop, "email_from").find(from) != std::string::npos &&
                caption(desktop, "email_subject").find(subject) != std::string::npos &&
                caption(desktop, "email_body box").find(body) != std::string::npos &&
                body.find(std::to_string(loans[4])) != std::string::npos &&
                mail.sender == "Uplink International Bank" && !desktop.takeError() && !desktop.messages().visible() &&
                disk(f.home) == files,
            "Existing reader lost localized recurring text, captured amount or canonical sender");
    desktop.draw();
    check(SDL_RenderPresent(&renderer));
    desktop.storeState();
}
std::unique_ptr<CatalogLoginData> services(const fs::path &root, const fs::path &icu, const fs::path &base,
                                           const fs::path &font) {
    std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                  utf8(icu),    utf8(base), "--profiles", utf8(root / "active"),
                                  "--fallback", utf8(font)};
    std::vector<char *> argv;
    for (auto &value : args)
        argv.push_back(value.data());
    return loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
}

void editablePack(SDL_Renderer &renderer, const fs::path &root, const fs::path &icu, const fs::path &base,
                  const fs::path &font, bool seed) {
    auto shared = services(root, icu, base, font);
    Fixture fixture(*shared, {base}, root / "checkpoint", seed);
    auto &state = *fixture.session->state();
    if (seed) {
        for (unsigned frame = 0; frame < framesPerMonth; ++frame) {
            fixture.clock();
            if (state.date > state.loanInterestNext.value()) {
                fixture.save();
                return;
            }
            fixture.world();
        }
        throw std::runtime_error("No interest boundary for the edit checkpoint");
    }

    const auto previous = state.messages.size();
    fixture.world();
    require(state.messages.size() == previous + 1 && state.messages.back().subject.behavior == loanInterestTarget,
            "The restored update did not produce one interest notice");

    shared->sessions.emplace(fixture.home);
    Desktop desktop(renderer, *shared, *fixture.session, state, 0, Desktop::Entry::Restored);
    desktop.start(0);
    click(desktop, renderer, "okbutton 0 0 127.0.0.1", 1);
    desktop.update(1000);
    click(desktop, renderer, "hud_message " + std::to_string(previous), 1001);
    desktop.update(8001);
    desktop.draw();
    check(SDL_RenderPresent(&renderer));
    const auto presented = std::chrono::system_clock::now().time_since_epoch();
    require(!desktop.takeError() && !desktop.messages().visible(), "Could not present the interest notice");

    const auto subject = caption(desktop, "email_subject");
    const auto body = caption(desktop, "email_body box");
    require(body.find(std::to_string(state.account.loan)) != std::string::npos, "Displayed loan differs from the account");
    std::cout << nlohmann::json{{"presented_ns", std::chrono::duration_cast<std::chrono::nanoseconds>(presented).count()},
                               {"gameplay", fixture.content->sha256()},
                               {"loan", state.account.loan},
                               {"original", subject.find("Interest charged") != std::string::npos},
                               {"edited", subject.find("Monthly charge") != std::string::npos}} << '\n';
}

void seedMembershipWorld(SessionState &state) {
    Test::addFinancialWorld(state);
    Test::addActorWorld(state);
    state.account.balance = 1000;
    state.uplinkRating = 2;
    auto &people = state.population->people;
    people[0].ratings.uplink = 1;
    people[1].ratings.uplink = 0;
    auto accountless = people[1];
    accountless.id = state.population->nextPersonId++;
    accountless.name = "Member without an account";
    accountless.ratings.uplink = 1;
    state.actorWorld->order.push_back(PersonActor{accountless.id});
    state.financial->people.push_back({accountless.id, {}, {}});
    people.push_back(std::move(accountless));
    for (auto &person : people) person.incomingMail.emplace();
    state.actorWorld->mailboxes.front().incomingMail.emplace();
    state.actorWorld->mailboxes.front().ratings.uplink = 0;
}

bool isMembershipFee(const WorldEvent &event) {
    return isStatelessPackEvent(event, "hacker-elite", "membership-fee");
}

bool isCompanyGrowth(const WorldEvent &event) {
    return isStatelessPackEvent(event, "hacker-elite", "company-growth");
}

void checkNpcDebitReplay(CatalogLoginData &shared, const fs::path &base, const fs::path &root) {
    Fixture fixture(shared, {base}, root / "membership-debit-replay", true, seedMembershipWorld);
    auto &state = *fixture.session->state();
    const auto findAccount = [](const SessionState &world) -> const OwnedFinancialAccount & {
        const auto *bank = world.findFinancialBank(Test::companyInternal);
        return std::get<OwnedFinancialAccount>(bank->find(50)->value);
    };
    auto &queue = *state.worldSchedule;
    const auto fee = std::ranges::find_if(queue.events, isMembershipFee);
    require(fee != queue.events.end(), "Membership debit fixture has no pending fee");
    const auto due = fee->date;
    for (auto &event : queue.events)
        if (!isMembershipFee(event)) event.date = due + 3 * period;
    std::ranges::sort(queue.events, [](const auto &a, const auto &b) {
        return std::pair{a.date, a.sequence} < std::pair{b.date, b.sequence};
    });
    queue.insertPack(due, Test::basePackEvent("membership-fee"));
    const auto sequence = queue.nextSequence;
    state.loanInterestNext = due + 3 * period;
    state.date = due + 1;
    state.worldNextUpdate = due;
    fixture.save();
    const auto original = disk(fixture.home);
    const auto receiptCount = findAccount(state).logs.entries().size();
    const auto noticeCount = state.findPerson(7)->incomingMail->messages.size();
    std::optional<SessionState> result;
    bool unchanged = false;
    const auto source = Detail::readFile(root / "membership_debit.lua", maxScriptSourceBytes);
    using enum ScriptKind;
    ScriptProgram replay(std::string(source.begin(), source.end()), "membership_debit.lua", {
        {"replay", {String, Boolean}, String, [&](auto args) {
            const auto &provider = std::get<std::string>(args[0]);
            std::vector<fs::path> packs{base};
            if (provider != "default") packs.push_back(root / provider);
            if (std::get<bool>(args[1])) {
                packs.push_back(root / "membership-compat");
                packs.push_back(root / "membership-legacy-debit-event");
            }
            Fixture resumed(shared, std::move(packs), fixture.home, false);
            require(resumed.session->state()->sameWorld(state), "Membership debit replay changed the pending save");
            const auto before = resumed.encoded();
            try {
                resumed.world();
            } catch (const std::exception &error) {
                unchanged = resumed.encoded() == before;
                return std::string(error.what());
            }
            result = *resumed.session->state();
            return std::string{};
        }},
        {"npc_balance", {}, Integer, [&](auto) { return std::int64_t(findAccount(*result).balance); }},
        {"player_balance", {}, Integer, [&](auto) { return std::int64_t(result->account.balance); }},
        {"npc_receipts", {}, Integer, [&](auto) { return std::int64_t(findAccount(*result).logs.entries().size() - receiptCount); }},
        {"npc_notices", {}, Integer, [&](auto) {
            return std::int64_t(result->findPerson(7)->incomingMail->messages.size() - noticeCount);
        }},
        {"notice_fee", {Integer}, Integer, [&](auto args) {
            const auto &messages = result->findPerson(7)->incomingMail->messages;
            return std::get<std::int64_t>(messages.at(noticeCount + std::get<std::int64_t>(args[0])).body.arguments.at("fee"));
        }},
        {"notice_sender", {Integer}, String, [&](auto args) {
            const auto &messages = result->findPerson(7)->incomingMail->messages;
            return messages.at(noticeCount + std::get<std::int64_t>(args[0])).sender;
        }},
        {"deadline", {Integer}, Integer, [&](auto args) {
            return std::int64_t(result->worldSchedule->events.at(std::get<std::int64_t>(args[0])).date);
        }},
        {"sequence", {Integer}, Integer, [&](auto args) {
            return std::int64_t(result->worldSchedule->events.at(std::get<std::int64_t>(args[0])).sequence);
        }},
        {"world_unchanged", {}, Boolean, [&](auto) { return unchanged; }},
        {"same_save", {}, Boolean, [&](auto) { return disk(fixture.home) == original; }},
        {"same_rng", {}, Boolean, [&](auto) { return result->randomSeed == state.randomSeed; }},
    });
    const std::array<ScriptValue, 2> args{std::int64_t(due), std::int64_t(sequence)};
    std::get<std::monostate>(replay.invoke("run", args));
}

const WorldEvent &scheduledEvent(const SessionState &state, bool (*matches)(const WorldEvent &)) {
    const auto &events = state.worldSchedule->events;
    const auto at = std::ranges::find_if(events, matches);
    require(at != events.end(), "Expected fixture event is absent");
    return *at;
}

void checkSettlementRejections(Fixture &fixture, const char *scriptName, bool (*matches)(const WorldEvent &)) {
    const auto root = fixture.home.parent_path();
    const auto saved = disk(fixture.home);
    const auto script = Detail::readFile(root / scriptName, 65536);
    using enum ScriptKind;
    bool unchanged = false;
    ScriptProgram scenario(std::string(script.begin(), script.end()), scriptName, {
        {"prepare", {String}, Boolean, [&](std::span<const ScriptValue> args) {
            const auto &provider = std::get<std::string>(args[0]);
            Fixture rejected(*fixture.shared, {fixture.packs.front(), root / provider}, fixture.home, false);
            auto &state = *rejected.session->state();
            state.date = scheduledEvent(state, matches).date + 1;
            state.worldNextUpdate = state.date - 1;
            const auto before = rejected.encoded();
            try {
                (void)rejected.session->prepareWorldUpdate();
                return true;
            } catch (const std::exception &) {
                unchanged = rejected.encoded() == before && disk(fixture.home) == saved;
                return false;
            }
        }},
        {"unchanged", {}, Boolean, [&](auto) { return unchanged; }},
    });
    scenario.invoke("run");
}

void membershipNotice(SDL_Renderer &renderer, Fixture &fixture, int fee) {
    auto &state = *fixture.session->state();
    fixture.shared->content = std::make_unique<const ContentSet>(
        ContentSet::load(fixture.packs, &fixture.shared->data));
    fixture.shared->sessions.emplace(fixture.home);
    const auto saved = disk(fixture.home);
    Desktop desktop(renderer, *fixture.shared, *fixture.session, state, 0, Desktop::Entry::Restored);
    desktop.start(0);
    click(desktop, renderer, "okbutton 0 0 127.0.0.1", 1);
    desktop.update(1000);
    click(desktop, renderer, "hud_message " + std::to_string(state.messages.size() - 1), 1001);
    desktop.update(8001);
    require(caption(desktop, "email_subject").find("Localized monthly membership fee") != std::string::npos &&
                caption(desktop, "email_body box").find(std::to_string(fee) + " credits") != std::string::npos &&
                caption(desktop, "email_from").find("Uplink Corporation") != std::string::npos &&
                !desktop.takeError() && disk(fixture.home) == saved,
            "Existing mail reader lost the saved membership charge");
    desktop.draw();
    check(SDL_RenderPresent(&renderer));
}

void checkMembershipWorld(const SessionState &state, int fee, int payments, SessionRandomState random,
                          std::size_t playerMessages, bool replacement) {
    const auto &member = *state.findPerson(7);
    const auto &accountless = *state.findPerson(10);
    const auto *bank = state.findFinancialBank(Test::companyInternal);
    const auto &charge = std::get<OwnedFinancialAccount>(bank->find(50)->value);
    const int personFee = replacement ? 130 : fee;
    require(state.account.balance == 1000 - fee * payments && state.randomSeed == random &&
                charge.balance == -200 - personFee * payments && charge.loan == 3000 &&
                state.financialAccount({Test::companyInternal, 6})->balance == INT32_MIN &&
                state.financialAccount({Test::companyInternal, 3})->balance == INT32_MAX,
            "Membership payment used the wrong balance owner, account or RNG");
    const auto &receipt = charge.logs.entries().back();
    const auto &mail = state.messages.back();
    const auto receiptText = replacement ? "Replacement membership receipt" : "Uplink membership fee";
    const auto argument = replacement ? "amount" : "fee";
    require(receipt.visible && receipt.visible == receipt.original && receipt.visible->date == state.date &&
                receipt.visible->type == 1 && receipt.visible->suspicious == 0 &&
                receipt.visible->source == "unknown" && receipt.visible->owner == member.name &&
                receipt.visible->data[0] == receiptText &&
                state.messages.size() == playerMessages + payments && mail.sender == "Uplink Corporation" &&
                mail.date == state.date && std::get<std::int64_t>(mail.body.arguments.at(argument)) == fee,
            "Membership payment lost its receipt or notice");
    require(member.incomingMail->messages.size() == 1 && accountless.incomingMail->messages.size() == 1 &&
                member.incomingMail->messages.back().id == std::uint32_t(payments) &&
                accountless.incomingMail->messages.back().body == mail.body &&
                state.findPerson(9)->incomingMail->messages.empty() &&
                state.actorWorld->mailboxes.front().incomingMail->messages.empty(),
            "Membership notices lost accountless members or reached zero-rank recipients");
}

void checkRegisteredRecurringEvent(Fixture &fixture, std::string_view provider, const char *scriptName,
                                    bool (*matches)(const WorldEvent &)) {
    const auto root = fixture.home.parent_path();
    const auto selected = root / provider;
    const auto saved = disk(fixture.home);
    const auto script = Detail::readFile(root / scriptName, maxScriptSourceBytes);
    const auto secondTiedEvent = [matches](WorldSchedule &schedule) -> WorldEvent & {
        auto &events = schedule.events;
        const auto first = std::ranges::find_if(events, matches);
        require(first != events.end(), "The first recurring event is missing");
        const auto second = std::find_if(first + 1, events.end(), matches);
        require(second != events.end() && first->date == second->date, "The second recurring event is missing or staggered");
        return *second;
    };
    Fixture canonical(*fixture.shared, {fixture.packs.front(), selected}, fixture.home, false);
    auto &reference = *canonical.session->state();
    const auto due = secondTiedEvent(*reference.worldSchedule).date;
    const auto initialRandom = reference.randomSeed;
    reference.date = due + 1;
    reference.worldNextUpdate = due;
    canonical.world();
    using enum ScriptKind;
    ScriptProgram scenario(std::string(script.begin(), script.end()), scriptName, {
        {"balance", {}, Integer, [&](auto) { return std::int64_t(reference.account.balance); }},
        {"rng_advanced", {}, Boolean, [&](auto) { return reference.randomSeed != initialRandom; }},
        {"replay", {Boolean}, Boolean, [&](auto args) {
            const bool registered = std::get<bool>(args[0]);
            Fixture replay(*fixture.shared, {fixture.packs.front(), selected}, fixture.home, false);
            auto &state = *replay.session->state();
            const PackEvent identity{"org.example.flow", registered ? "registered" : "unregistered", "", true};
            secondTiedEvent(*state.worldSchedule).pack = identity;
            state.date = due + 1;
            state.worldNextUpdate = due;
            const auto before = replay.encoded();
            if (!registered) {
                rejects([&] { (void)replay.session->prepareWorldUpdate(); });
                return replay.encoded() == before && disk(fixture.home) == saved;
            }

            auto candidate = replay.session->prepareWorldUpdate();
            require(replay.encoded() == before, "Preparing a registered event changed the live world");
            replay.session->commitSecurity(candidate);
            auto expected = reference;
            secondTiedEvent(*expected.worldSchedule).pack = identity;
            const auto decoded = decodeSessionRecord(replay.encoded(), state.profile, *replay.content);
            return state.sameWorld(expected) && decoded.sameWorld(expected) && disk(fixture.home) == saved;
        }},
    });
    scenario.invoke("run");
}

void runMembership(SDL_Renderer &renderer, const fs::path &root, const fs::path &icu, const fs::path &base,
                   const fs::path &font, bool resume) {
    using enum WorldEventKind;
    auto shared = services(root, icu, base, font);
    for (const bool custom : {false, true}) {
        const std::string name = custom ? "fee-custom" : "fee-default";
        const auto home = root / name;
        const auto expectations = root / (name + ".bin");
        std::vector packs{base};
        if (custom) packs.push_back(root / "membership-custom");
        if (resume) packs.push_back(root / "membership-translation");
        const auto charge = custom ? 125 : 300;
        const auto cadence = period + (custom ? 19 : 0);
        Fixture fixture(*shared, packs, home, !resume, seedMembershipWorld);
        auto &state = *fixture.session->state();
        const auto due = scheduledEvent(state, isMembershipFee).date;
        const auto random = state.randomSeed;
        const auto advance = [&](std::uint32_t now) {
            state.date = now;
            state.worldNextUpdate = now - 1;
            fixture.world();
        };
        if (resume) {
            const auto saved = disk(home);
            advance(due + 1);
            require(fixture.encoded() == Detail::readFile(expectations, maxSessionRecordBytes) && disk(home) == saved,
                    "Fresh process changed membership fee, recipient order, RNG or queue");
            membershipNotice(renderer, fixture, charge);
            continue;
        }

        const auto initialDate = GameDate(state.date).fields();
        const auto expected = GameDate::fromFields({initialDate.year + (initialDate.month == 12),
            initialDate.month % 12 + 1, 1, 1, 1, 1})->seconds();
        const auto &openingEvents = state.worldSchedule->events;
        const auto recent = std::ranges::find_if(openingEvents, [](const auto &event) {
            return isStatelessPackEvent(event, "hacker-elite", "recent-hack-check");
        });
        require(scheduledEvent(state, isMembershipFee).kind == Pack &&
                    due == expected && recent != openingEvents.end() && recent->date == due &&
                    recent->sequence < scheduledEvent(state, isMembershipFee).sequence,
                "Membership fee has the wrong initial date or equal-date order");
        if (!custom) {
            auto older = state;
            std::erase_if(older.worldSchedule->events, [](const auto &event) {
                return isMembershipFee(event);
            });
            auto unknown = older;
            unknown.population->people.back().ratings.uplink.reset();
            require(prepareWorldSchedule(*fixture.content, unknown, false).sameWorld(unknown),
                    "Opening inferred an unknown membership rating or seeded an unusable fee");
            const auto decline = ContentSet::load({base, root / "membership-seed-off"}, &shared->data);
            require(prepareWorldSchedule(decline, older, false).sameWorld(older),
                    "The selected eligibility rule could not decline an otherwise valid fee");
            const auto invalid = ContentSet::load({base, root / "membership-seed-invalid"}, &shared->data);
            require(prepareWorldSchedule(invalid, state, false).sameWorld(state),
                    "Opening evaluated eligibility for a saved fee or changed its queue entry");
            bool rejectedIncomplete = false;
            try {
                (void)prepareWorldSchedule(invalid, unknown, false);
            } catch (const std::exception &error) {
                rejectedIncomplete = std::string_view(error.what()).find("Membership fee requires known ratings") !=
                                     std::string_view::npos;
            }
            require(rejectedIncomplete, "Opening accepted an unusable fee or passed incorrect readiness facts");
            const PackEvent order{"hacker-elite", "hardware-install", R"({"category":"memory","amount":1,"price":100})", true};
            while (older.worldSchedule->events.size() < 257)
                older.worldSchedule->insertPack(due + 3 * period, order);
            const auto migrated = prepareWorldSchedule(*fixture.content, older, false);
            require(migrated.worldSchedule->events.size() == 258 && scheduledEvent(migrated, isMembershipFee).date == due &&
                        decodeSessionRecord(encodeSessionRecord(migrated, *fixture.content), state.profile,
                                            *fixture.content).sameWorld(migrated),
                    "Membership migration could not retain a full body-81 queue");
            auto repeat = *migrated.worldSchedule;
            rejects([&] { repeat.insertPack(due, Test::basePackEvent("membership-fee")); });
            require(repeat == *migrated.worldSchedule, "Extra fee took another reserved slot or consumed a sequence ID");
            repeat.events.erase(std::ranges::find_if(repeat.events, isHardwareOrderEvent));
            repeat.insertPack(due, Test::basePackEvent("membership-fee"));
            repeat.validate();
        }
        const auto initialMessages = state.messages.size();
        for (auto &event : state.worldSchedule->events) {
            if (!isMembershipFee(event) && !isStatelessPackEvent(event, "hacker-elite", "recent-hack-check"))
                event.date = due + 3 * period;
        }
        std::ranges::sort(state.worldSchedule->events, {}, [](const auto &event) {
            return std::pair{event.date, event.sequence};
        });
        state.loanInterestNext = due + 3 * period;
        // Isolate the second month after checking the initial type-5/7 tie.
        advance(due);
        require(state.account.balance == 1000 && scheduledEvent(state, isMembershipFee).date == due, "Membership fee ran at equality");
        state.date = due + 1;
        state.worldNextUpdate = due;
        const auto before = fixture.encoded();
        auto stale = fixture.session->prepareWorldUpdate();
        auto accepted = fixture.session->prepareWorldUpdate();
        require(fixture.encoded() == before, "Membership preparation mutated the live world");
        fixture.session->commitSecurity(accepted);
        rejects([&] { fixture.session->commitSecurity(stale); });
        checkMembershipWorld(state, charge, 1, random, initialMessages, custom);
        require(scheduledEvent(state, isMembershipFee).date == due + cadence, "Fee recurrence used the processing date");
        for (auto &event : state.worldSchedule->events)
            if (isStatelessPackEvent(event, "hacker-elite", "recent-hack-check")) event.date = due + 3 * period;
        std::ranges::sort(state.worldSchedule->events, {}, [](const auto &event) {
            return std::pair{event.date, event.sequence};
        });
        fixture.save();
        advance(due + cadence + 1);
        checkMembershipWorld(state, charge, 2, random, initialMessages, custom);
        const auto bytes = fixture.encoded();
        std::ofstream out(expectations, std::ios::binary);
        out.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());

        if (!custom) {
            checkNpcDebitReplay(*shared, base, root);
            Fixture insolvent(*shared, packs, root / "fee-overdraft", true, seedMembershipWorld);
            auto &player = *insolvent.session->state();
            for (auto &event : player.worldSchedule->events)
                if (!isMembershipFee(event)) event.date = due + 3 * period;
            std::ranges::sort(player.worldSchedule->events, {}, [](const auto &event) {
                return std::pair{event.date, event.sequence};
            });
            player.worldSchedule->insertPack(due, Test::basePackEvent("membership-fee"));
            const auto pending = *player.worldSchedule;
            player.loanInterestNext = due + 3 * period;
            player.account.balance = 100;
            player.findPerson(7)->ratings.uplink = 0;
            player.date = due;
            player.worldNextUpdate = due - 1;
            const auto missions = player.missions.size();
            const auto messages = player.messages.size();
            const auto receipts = player.account.logs.size();
            insolvent.saveLegacyRecurring({"membership-fee"});
            insolvent.restart();
            auto &restored = *insolvent.session->state();
            insolvent.world();
            require(restored.account.balance == 100 && *restored.worldSchedule == pending,
                    "Tied fees ran at their saved deadline");
            restored.date = due + 1;
            restored.worldNextUpdate = due;
            const auto savedBeforeCollection = disk(insolvent.home);
            const auto nextNotice = restored.findPerson(10)->incomingMail->nextMessageId;
            restored.findPerson(10)->incomingMail->nextMessageId = UINT32_MAX;
            const auto beforeRejectedNotice = insolvent.encoded();
            rejects([&] { (void)insolvent.session->prepareWorldUpdate(); });
            require(insolvent.encoded() == beforeRejectedNotice && disk(insolvent.home) == savedBeforeCollection,
                    "An exhausted recipient inbox published a debit, fine, notice or successor");
            restored.findPerson(10)->incomingMail->nextMessageId = nextNotice;

            insolvent.world();
            const auto &accountless = *restored.findPerson(10);
            require(restored.account.balance == -500 && restored.missions.size() == missions + 2 &&
                        restored.account.logs.size() == receipts + 2 && restored.messages.size() == messages + 2 &&
                        accountless.incomingMail->messages.size() == 2,
                    "Tied fees lost a debit, fine, receipt or notice");
            const auto checkNotice = [&](const SessionMessage &notice, std::string_view recipient) {
                require(notice.sender == "Uplink Corporation" && notice.to == recipient && notice.date == restored.date &&
                            std::get<std::int64_t>(notice.body.arguments.at("fee")) == 300,
                        "Tied fees lost the amount, delivery date or recipient");
            };
            for (unsigned i = 0; i < 2; ++i) {
                const auto &fine = restored.missions[missions + i];
                require(fine.type == 20 && fine.fine && fine.fine->amount == 500 &&
                            fine.fine->dueDate == (due / 86400 + 7) * 86400,
                        "Tied fee overdraft lost the fine amount or midnight deadline");
                const auto &receipt = restored.account.logs.entries()[receipts + i];
                const auto *log = receipt.visible ? std::get_if<SessionAccountLog>(&*receipt.visible) : nullptr;
                require(log && receipt.visible == receipt.original && log->date == restored.date &&
                            log->type == 1 && log->source == "unknown" && log->suspicious == 0 &&
                            log->owner == restored.profile.registration.name,
                        "Tied fees lost the paired receipt metadata");
                checkNotice(restored.messages[messages + i], "PLAYER");
                checkNotice(accountless.incomingMail->messages[i], accountless.name);
            }
            const auto &events = restored.worldSchedule->events;
            require(events.size() == pending.events.size() && isMembershipFee(events[0]) && isMembershipFee(events[1]) &&
                        events[0].date == due + period && events[1].date == due + period &&
                        std::equal(events.begin() + 2, events.end(), pending.events.begin() + 2, pending.events.end()),
                    "Tied fees lost a successor or changed unrelated pending events");

            const auto saved = disk(insolvent.home);
            Fixture selection(*shared, {base, root / "membership-index-selection"}, insolvent.home, false);
            auto &selected = *selection.session->state();
            selected.date = due + 1;
            selected.worldNextUpdate = due;
            const auto selectedSeed = selected.randomSeed;
            selection.world();
            const auto script = Detail::readFile(root / "registered_membership_fee.lua", maxScriptSourceBytes);
            using enum ScriptKind;
            ScriptProgram replay(std::string(script.begin(), script.end()), "registered_membership_fee.lua", {
                {"legacy_replay", {String}, Boolean, [&](auto args) {
                    const auto &provider = std::get<std::string>(args[0]);
                    Fixture compatibility(*shared, {base, root / provider, root / "membership-combined-event"},
                                          insolvent.home, false);
                    auto &world = *compatibility.session->state();
                    world.date = due + 1;
                    world.worldNextUpdate = due;
                    compatibility.world();
                    return world.sameWorld(restored) && disk(insolvent.home) == saved;
                }},
                {"balance", {}, Integer, [&](auto) { return std::int64_t(selected.account.balance); }},
                {"player_unchanged", {}, Boolean, [&](auto) {
                    return selected.account.logs.entries().size() == receipts &&
                           selected.messages.size() == messages && selected.missions.size() == missions;
                }},
                {"same_recipient_inbox", {}, Boolean, [&](auto) {
                    return selected.findPerson(10)->incomingMail == accountless.incomingMail;
                }},
                {"same_queue", {}, Boolean, [&](auto) { return selected.worldSchedule == restored.worldSchedule; }},
                {"same_rng", {}, Boolean, [&](auto) { return selected.randomSeed == selectedSeed; }},
                {"same_save", {}, Boolean, [&](auto) { return disk(insolvent.home) == saved; }},
            });
            replay.invoke("verify_legacy_traversal");
            replay.invoke("verify_indices");

            checkSettlementRejections(insolvent, "membership_fee_settlement.lua", isMembershipFee);
            checkRegisteredRecurringEvent(insolvent, "membership-registered", "registered_membership_fee.lua",
                                          isMembershipFee);

            insolvent.save();
            insolvent.restart();
        } else {
            Fixture broken(*shared, {base, root / "membership-error"}, root / "fee-broken", true, seedMembershipWorld);
            auto &player = *broken.session->state();
            player.worldSchedule = state.worldSchedule;
            player.loanInterestNext = state.loanInterestNext;
            player.date = scheduledEvent(player, isMembershipFee).date + 1;
            player.worldNextUpdate = player.date - 1;
            const auto snapshot = broken.encoded();
            rejects([&] { broken.session->prepareWorldUpdate(); });
            require(broken.encoded() == snapshot, "Late selected fee failure published a partial world");
        }
    }
}

void seedGrowthWorld(SessionState &state, bool withFee = false) {
    if (withFee) {
        seedMembershipWorld(state);
    } else {
        Test::addFinancialWorld(state);
        Test::addActorWorld(state);
    }
    state.date = GameDate::fromFields({2010, 2, 24, 1, 6, 2})->seconds();
    auto &companies = state.companyWorld->companies;
    companies.front().size = 19;
    companies.front().growth = 30;
    companies.front().stock = CompanyStockHistory{{0, 0, 0, 11, 12, 13, 14, 15, 16, 17, 18, 19}, 1};
    companies.push_back({"Zulu", "", "", 2, 19, -350, 0, false, {}, {}, CompanyStockHistory{}});
    companies.push_back({"Alpha", "", "", 2, 14, 11, 0, false, {}, {}, CompanyStockHistory{}});
    state.companyWorld->computers[1].security.action = 4;
    state.randomSeed = 12345;
}

void checkGrowth(const SessionState &state, const nlohmann::json &expected) {
    require(state.randomSeed == expected.at("seed").get<std::uint32_t>() &&
                scheduledEvent(state, isCompanyGrowth).date == expected.at("next").get<std::uint32_t>(),
            "Company growth shifted the draw tape or scheduled from processing time");
    for (const auto &entry : expected.at("companies")) {
        const auto company = std::ranges::find(state.companyWorld->companies, entry.at("name").get<std::string>(),
                                               &SessionCompany::name);
        require(company != state.companyWorld->companies.end() && company->stock &&
                    company->size == entry.at("size").get<std::int32_t>() &&
                    company->growth == entry.at("growth").get<std::int32_t>() &&
                    company->stock->month == entry.at("month").get<unsigned>() &&
                    company->stock->prices == entry.at("prices").get<std::array<std::int32_t, 12>>(),
                "Company traversal, signed growth, variation or quote history differs");
    }
}

void checkTiedGrowth(Fixture &fixture, const nlohmann::json &expected) {
    using enum WorldEventKind;
    auto &state = *fixture.session->state();
    state.randomSeed = 12345;
    const auto deadline = expected.at("deadline").get<std::uint32_t>();
    require(scheduledEvent(state, isCompanyGrowth).date == deadline, "Tied growth fixture seeded the wrong date");
    for (auto &event : state.worldSchedule->events) {
        if (isMembershipFee(event)) event.date = deadline;
        else if (!isCompanyGrowth(event)) event.date = deadline + 3 * period;
    }
    std::ranges::sort(state.worldSchedule->events, {}, [](const auto &event) {
        return std::pair{event.date, event.sequence};
    });
    state.worldSchedule->insertPack(deadline, Test::basePackEvent("company-growth"));
    state.loanInterestNext = deadline + 3 * period;
    state.date = deadline;
    state.worldNextUpdate = deadline - 1;
    const auto pending = *state.worldSchedule;
    const auto before = state.companyWorld->companies;
    const auto balance = state.account.balance;
    const auto messages = state.messages.size();
    fixture.saveLegacyRecurring({"company-growth", "membership-fee"});
    fixture.restart();
    auto &restored = *fixture.session->state();
    fixture.world();
    require(restored.randomSeed == 12345 && restored.companyWorld->companies == before &&
                restored.account.balance == balance && *restored.worldSchedule == pending,
            "Tied growth and fee changed the world at equality");
    restored.date = deadline + 1;
    restored.worldNextUpdate = deadline;
    fixture.world();
    checkGrowth(restored, expected);
    require(restored.account.balance == balance - 300 && restored.messages.size() == messages + 1,
            "Tied membership fee did not publish its balance change and notice");
    const auto &events = restored.worldSchedule->events;
    require(events.size() == pending.events.size() && isCompanyGrowth(events[0]) &&
                isMembershipFee(events[1]) && isCompanyGrowth(events[2]) &&
                events[1].date == events[0].date && events[2].date == events[0].date &&
                events[0].sequence == pending.nextSequence && events[1].sequence == pending.nextSequence + 1 &&
                events[2].sequence == pending.nextSequence + 2 &&
                std::equal(events.begin() + 3, events.end(), pending.events.begin() + 3, pending.events.end()),
            "Tied growth and fee changed successors or unrelated pending rows");

    const auto saved = disk(fixture.home);
    const auto verifyReplacement = [&](std::string_view provider, auto verify) {
        Fixture replacement(*fixture.shared, {fixture.packs.front(), fixture.home.parent_path() / provider}, fixture.home, false);
        auto &loaded = *replacement.session->state();
        loaded.date = deadline + 1;
        loaded.worldNextUpdate = deadline;
        replacement.world();
        verify(loaded);
        require(disk(fixture.home) == saved, "A replacement handler wrote the saved checkpoint");
    };
    const auto source = Detail::readFile(fixture.home.parent_path() / "registered_company_growth.lua", 65536);
    const auto verifyLegacy = [&](std::string_view provider, const SessionState &named) {
        verifyReplacement(provider, [&](const SessionState &loaded) {
            ScriptProgram replay(std::string(source.begin(), source.end()), "registered_company_growth.lua", {
                {"same_world", {}, ScriptKind::Boolean, [&](auto) { return loaded.sameWorld(named); }},
            });
            replay.invoke("verify_legacy_rules");
        });
    };
    verifyLegacy("growth-handler-legacy", restored);
    std::optional<SessionState> namedGrowth;
    verifyReplacement("growth-custom", [&](const SessionState &loaded) { namedGrowth = loaded; });
    verifyLegacy("growth-legacy-selected", *namedGrowth);
    verifyReplacement("growth-handler-combined", [&](const SessionState &loaded) {
        require(loaded.sameWorld(restored), "The combined handler diverged on tied growth");
    });
    verifyReplacement("growth-handler-defer", [&](const SessionState &loaded) {
        require(loaded.randomSeed == 12345 && loaded.companyWorld->companies == before &&
                    loaded.account.balance == balance - 300 && loaded.messages.size() == messages + 1 &&
                    scheduledEvent(loaded, isCompanyGrowth).date == events.front().date + 45 &&
                    std::ranges::count_if(loaded.worldSchedule->events, isCompanyGrowth) == 2,
                "The replacement handler could not defer growth while the tied fee ran");
    });
    const auto verifyTraversal = [&](const SessionState &loaded, const SessionState &reference, const char *entry,
                                     std::span<const ScriptValue> args = {}) {
        using enum ScriptKind;
        ScriptProgram replay(std::string(source.begin(), source.end()), "registered_company_growth.lua", {
            {"company_changed", {Integer}, Boolean, [&](auto args) {
                const auto index = std::get<std::int64_t>(args[0]) - 1;
                return loaded.companyWorld->companies.at(index) != before.at(index);
            }},
            {"same_other_effects", {}, Boolean, [&](auto) {
                auto expectedWorld = reference;
                expectedWorld.companyWorld->companies = loaded.companyWorld->companies;
                expectedWorld.randomSeed = loaded.randomSeed;
                return loaded.sameWorld(expectedWorld);
            }},
            {"same_companies", {}, Boolean, [&](auto) {
                return loaded.companyWorld->companies == reference.companyWorld->companies;
            }},
            {"same_rng", {}, Boolean, [&](auto) { return loaded.randomSeed == reference.randomSeed; }},
        });
        replay.invoke(entry, args);
    };
    verifyReplacement("growth-index-selection", [&](const SessionState &loaded) {
        verifyTraversal(loaded, restored, "verify_indices");
    });
    for (const std::string_view provider : {"growth-explicit-traversal", "growth-implicit-traversal",
                                            "growth-reverse-traversal"}) {
        verifyReplacement(provider, [&](const SessionState &loaded) {
            const std::array<ScriptValue, 1> args{provider == "growth-reverse-traversal"};
            verifyTraversal(loaded, restored, "verify_traversal", args);
        });
    }
    verifyReplacement("growth-advance-reverse", [&](const SessionState &loaded) {
        const std::array<ScriptValue, 1> args{true};
        verifyTraversal(loaded, *namedGrowth, "verify_traversal", args);
    });
    verifyReplacement("growth-alternate-month", [&](const SessionState &loaded) {
        using enum ScriptKind;
        ScriptProgram replay(std::string(source.begin(), source.end()), "registered_company_growth.lua", {
            {"matches_month_offset", {Integer}, Boolean, [&](auto args) {
                const auto offset = std::get<std::int64_t>(args[0]);
                require(offset >= 0 && offset < 12, "Invalid active stock month offset");
                auto expectedWorld = restored;
                for (auto &company : expectedWorld.companyWorld->companies) {
                    auto &stock = company.stock.value();
                    stock.month = static_cast<std::uint8_t>((stock.month + offset) % stock.prices.size());
                }
                return loaded.sameWorld(expectedWorld);
            }},
        });
        replay.invoke("verify_active_month");
    });
    verifyReplacement("fee-handler-legacy", [&](const SessionState &loaded) {
        require(loaded.sameWorld(restored), "The legacy handler diverged on the tied membership fee");
    });
    verifyReplacement("fee-handler-defer", [&](const SessionState &loaded) {
        checkGrowth(loaded, expected);
        require(loaded.account.balance == balance && loaded.messages.size() == messages &&
                    scheduledEvent(loaded, isMembershipFee).date == events[1].date + 45 &&
                    scheduledEvent(loaded, isMembershipFee).sequence == events[1].sequence,
                "The replacement handler could not defer collection while both tied growth events ran");
    });
    checkRegisteredRecurringEvent(fixture, "growth-registered", "registered_company_growth.lua", isCompanyGrowth);
    fixture.save();
    fixture.restart();
}

void growthFine(SDL_Renderer &renderer, Fixture &fixture, const fs::path &home, int amount) {
    auto after = prepareCaughtResponse(*fixture.content, *fixture.session->state(), PlayerActor{}, Test::companyInternal,
        [](std::string_view) { return std::vector<std::uint8_t>{'o','n','e','\n','t','w','o','\n'}; });
    const auto index = after.missions.size() - 1;
    require(after.missions.back().fine && after.missions.back().fine->amount == amount,
            "Caught response did not use the grown company size");
    fs::create_directories(home);
    auto profile = after.profile;
    profile.stage = OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create growth fine profile");
    profile = after.profile;
    SessionStorage storage(home);
    after.generation = 0;
    storage.save(after, *fixture.content);
    auto opening = prepareSession(storage, *fixture.content, profile, {});
    GameSession restored;
    restored.publish(opening, *fixture.content);
    auto &state = *restored.state();
    fixture.shared->content = std::make_unique<const ContentSet>(ContentSet::load(fixture.packs, &fixture.shared->data));
    fixture.shared->sessions.emplace(home);
    Desktop desktop(renderer, *fixture.shared, restored, state, 0, Desktop::Entry::Restored);
    desktop.start(0);
    click(desktop, renderer, "okbutton 0 0 127.0.0.1", 1);
    desktop.update(1000);
    click(desktop, renderer, "hud_mission " + std::to_string(index), 1001);
    desktop.update(7001);
    const auto details = formatSessionText(*fixture.content, "en", state.missions.back().details);
    require(details.find(std::to_string(amount)) != std::string::npos &&
                caption(desktop, "mission_details box").find(details) != std::string::npos && !desktop.takeError(),
            "Mission pane did not render the retained size-derived fine");
    desktop.draw();
    check(SDL_RenderPresent(&renderer));
}

void runCompanyGrowth(SDL_Renderer &renderer, const fs::path &root, const fs::path &icu, const fs::path &base,
                      const fs::path &font, bool resume) {
    using enum WorldEventKind;
    auto shared = services(root, icu, base, font);
    nlohmann::json vectors;
    std::ifstream(root / "growth.json") >> vectors;
    for (const std::string name : {"default", "custom", "storage"}) {
        std::vector packs{base};
        if (name != "default") packs.push_back(root / ("growth-" + name));
        const auto home = root / ("growth-" + name + "-profiles");
        const auto expectedRecord = root / ("growth-" + name + ".bin");
        const auto &expected = vectors.at(name);
        Fixture fixture(*shared, packs, home, !resume, [](SessionState &state) { seedGrowthWorld(state); });
        auto &state = *fixture.session->state();
        if (!resume) state.randomSeed = 12345;
        const auto deadline = scheduledEvent(state, isCompanyGrowth).date;
        const auto advance = [&](std::uint32_t now) {
            state.date = now;
            state.worldNextUpdate = now - 1;
            fixture.world();
        };
        if (resume) {
            const auto saved = disk(home);
            advance(deadline + 1);
            checkGrowth(state, expected.at(1));
            require(fixture.encoded() == Detail::readFile(expectedRecord, maxSessionRecordBytes) && disk(home) == saved,
                    "Fresh process changed recurring company state or wrote the profile");
            growthFine(renderer, fixture, root / ("growth-fine-" + name), expected.at(1).at("fine").get<int>());
            continue;
        }

        auto fresh = state;
        fresh.worldSchedule.reset();
        const auto initial = prepareWorldSchedule(*fixture.content, fresh, true);
        require(isCompanyGrowth(initial.worldSchedule->events.front()) &&
                    initial.worldSchedule->events.front().kind == Pack &&
                    initial.worldSchedule->events.front().date == state.date && initial.randomSeed == state.randomSeed,
                "New session did not queue growth before generation");
        auto older = state;
        std::erase_if(older.worldSchedule->events, isCompanyGrowth);
        auto incomplete = older;
        incomplete.companyWorld->companies.front().stock.reset();
        if (name == "default") {
            const auto legacy = ContentSet::load({base, root / "growth-legacy-opening"}, &shared->data);
            const auto seeded = prepareWorldSchedule(*fixture.content, older, false);
            require(prepareWorldSchedule(legacy, older, false).sameWorld(seeded),
                    "Legacy registration did not preserve company growth seeding");
            const auto selected = ContentSet::load({base, root / "growth-seed-override"}, &shared->data);
            require(prepareWorldSchedule(selected, older, false).sameWorld(older),
                    "The growth provider could not decline seeding with complete histories");
            require(prepareWorldSchedule(selected, state, false).sameWorld(state),
                    "The growth provider changed an existing saved event during opening");
            const auto named = ContentSet::load({base, root / "growth-named-opening"}, &shared->data);
            require(prepareWorldSchedule(named, older, false).sameWorld(older),
                    "The opening schedule could not select an eligibility rule in its own pack");
            const auto snapshot = encodeSessionRecord(incomplete, selected);
            rejects([&] { (void)prepareWorldSchedule(selected, incomplete, false); });
            require(encodeSessionRecord(incomplete, selected) == snapshot,
                    "An invalid growth seed changed the original state");
        }
        require(prepareWorldSchedule(*fixture.content, incomplete, false).sameWorld(incomplete),
                "Loading an unknown past quote history inferred its state or activated growth");
        require(deadline == expected.at(0).at("deadline").get<std::uint32_t>(), "Restored growth phase seeded the wrong date");
        for (auto &event : state.worldSchedule->events)
            if (!isCompanyGrowth(event)) event.date = deadline + 3 * period;
        std::ranges::sort(state.worldSchedule->events, {}, [](const auto &event) {
            return std::pair{event.date, event.sequence};
        });
        state.loanInterestNext = deadline + 3 * period;
        advance(deadline);
        require(state.randomSeed == 12345 && scheduledEvent(state, isCompanyGrowth).date == deadline, "Growth ran at equality");
        state.date = deadline + 1;
        state.worldNextUpdate = deadline;
        const auto before = fixture.encoded();
        const auto *identity = &state.companyWorld->companies.front();
        auto stale = fixture.session->prepareWorldUpdate();
        auto growth = fixture.session->prepareWorldUpdate();
        require(fixture.encoded() == before, "Growth preparation mutated live company facts");
        fixture.session->commitSecurity(growth);
        rejects([&] { fixture.session->commitSecurity(stale); });
        require(identity == &state.companyWorld->companies.front(), "Growth moved the existing company owner");
        checkGrowth(state, expected.at(0));
        fixture.save();
        advance(scheduledEvent(state, isCompanyGrowth).date + 1);
        checkGrowth(state, expected.at(1));
        const auto bytes = fixture.encoded();
        std::ofstream(expectedRecord, std::ios::binary).write(reinterpret_cast<const char *>(bytes.data()), bytes.size());

        if (name == "default") {
            Fixture wide(*shared, {base, root / "growth-handler-legacy"}, root / "growth-wide-profiles", true,
                         [](SessionState &candidate) {
                seedGrowthWorld(candidate);
                auto &companies = candidate.companyWorld->companies;
                const auto sample = companies.back();
                while (companies.size() < 256) {
                    auto company = sample;
                    company.name = "Growth Fixture " + std::to_string(companies.size());
                    companies.push_back(std::move(company));
                }
                for (auto &company : companies) {
                    company.size = 120;
                    company.growth = 150;
                }
            });
            auto &world = *wide.session->state();
            const auto due = scheduledEvent(world, isCompanyGrowth).date;
            for (auto &event : world.worldSchedule->events)
                if (!isCompanyGrowth(event)) event.date = due + 3 * period;
            std::ranges::sort(world.worldSchedule->events, {}, [](const auto &event) {
                return std::pair{event.date, event.sequence};
            });
            world.loanInterestNext = due + 3 * period;
            world.date = due + 1;
            world.worldNextUpdate = due;
            auto wideUpdate = wide.session->prepareWorldUpdate();
            wide.session->commitSecurity(wideUpdate);
            require(std::ranges::all_of(world.companyWorld->companies, [](const auto &company) {
                        return company.size == 180;
                    }), "Legacy growth did not process the maximum company count within its script budget");

            Fixture tied(*shared, packs, root / "growth-tied-profiles", true,
                         [](SessionState &state) { seedGrowthWorld(state, true); });
            checkTiedGrowth(tied, vectors.at("tied"));

            checkSettlementRejections(fixture, "company_growth_settlement.lua", isCompanyGrowth);
        }
    }
}

void run(SDL_Renderer &renderer, const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &font,
         const fs::path &example) {
    auto shared = services(root, icu, base, font);
    for (const bool custom : {false, true}) {
        const std::string name = custom ? "custom" : "default";
        std::vector<fs::path> packs{base};
        if (custom)
            packs.push_back(example);
        Fixture continuous(*shared, packs, root / name / "continuous");
        Fixture restarted(*shared, packs, root / name / "restarted");
        {
            auto replay = interestReplay(root, continuous, &restarted, root / ("translation-" + name));
            const std::array<ScriptValue, 1> args{custom};
            replay.invoke("compare", args);
        }
        processExpectations(continuous, restarted, root / name, custom);
        if (custom)
            failedReplacement(restarted, base, root / "failing-custom");
        view(renderer, restarted, custom, true);
        restarted.save();
        // Live navigation is intentionally transient at restore; retain all game
        // facts while allowing the recovered disconnected-route policy.
        const auto loan = restarted.session->state()->account.loan;
        const auto deadline = restarted.session->state()->loanInterestNext;
        const auto random = restarted.session->state()->randomSeed;
        auto profile = restarted.session->state()->profile;
        auto opening = prepareSession(restarted.storage, *restarted.content, profile, {});
        auto fresh = std::make_unique<GameSession>();
        fresh->publish(opening, *restarted.content);
        restarted.session = std::move(fresh);
        require(restarted.session->state()->account.loan == loan &&
                    restarted.session->state()->loanInterestNext == deadline &&
                    restarted.session->state()->randomSeed == random &&
                    restarted.session->state()->messages.size() == 6,
                "Restart after live UI lost or repeated a recurring consequence");
        view(renderer, restarted, custom, false);
        std::cout << name << ": four-boundary state/RNG/order equivalence, fifth live charge and restarted UI passed\n";
    }
}
void processResume(const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &font,
                   const fs::path &example, std::string_view name, unsigned count) {
    require((name == "default" || name == "custom") && (count == 5 || count == 6), "Invalid process case");
    auto shared = services(root, icu, base, font);
    std::vector<fs::path> packs{base};
    if (name == "custom")
        packs.push_back(example);
    packs.push_back(root / ("translation-" + std::string(name)));
    Fixture resumed(*shared, std::move(packs), root / name / "process-resumed", false);
    auto replay = interestReplay(root, resumed);
    const std::array<ScriptValue, 2> args{name == "custom", std::int64_t(count)};
    replay.invoke("next_boundary", args);
    const auto expected =
        Detail::readFile(root / name / ("expected-" + std::to_string(count) + ".bin"), maxSessionRecordBytes);
    require(resumed.encoded() == expected, "Separate process differs from uninterrupted state/RNG/schedule/order");
    std::cout << name << ": separate process boundary " << count << " matches uninterrupted execution\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        require(argc == 6 || argc == 7 || argc == 9, "Expected resources, ICU, base, font and test case");
        check(SDL_Init(SDL_INIT_VIDEO));
        struct Quit {
            ~Quit() { SDL_Quit(); }
        } quit;
        std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Recurring", 1024, 768, 0),
                                                                         SDL_DestroyWindow);
        check(bool(window));
        std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
            SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
        check(bool(renderer));
        check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
        const auto path = [](const char *value) {
            const std::string_view s(value);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        if (argc == 7) {
            const std::string_view mode(argv[5]);
            const std::string_view phase(argv[6]);
            require(phase == "live" || phase == "resume", "Invalid recurring mode");
            if (mode == "--editable-pack")
                editablePack(*renderer, path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), phase == "live");
            else if (mode == "--membership")
                runMembership(*renderer, path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), phase == "resume");
            else if (mode == "--company-growth")
                runCompanyGrowth(*renderer, path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), phase == "resume");
            else require(false, "Invalid recurring rule");
        } else if (argc == 9) {
            require(std::string_view(argv[6]) == "--process-resume", "Unknown process mode");
            processResume(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), path(argv[5]), argv[7],
                          static_cast<unsigned>(std::stoul(argv[8])));
        } else
            run(*renderer, path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), path(argv[5]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
