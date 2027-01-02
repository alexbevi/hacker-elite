// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_limits.h"
#include "game/game_session.h"
#include "game/access_log_rule.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "game/opening_steps.h"
#include "engine/pack_rule.h"
#include "game/terminal_session.h"
#include "game/high_security.h"
#include "game/lan_script_facts.h"
#include "game/player_runtime.h"
#include "game/player_financial.h"
#include "game/gateway_locations.h"
#include "resources/gateway_definitions.h"
#include "game/world_population.h"
#include "game/npc_mission_dispatch.h"
#include "game/actor_world.h"
#include "game/actor_history.h"
#include "game/incoming_mail.h"
#include "game/initialized_computers.h"
#include "game/mission_generation.h"
#include "game/mission_contact_facts.h"
#include "debug/log.h"
#include "game/session_files.h"
#include "game/session_mail.h"
#include "game/mission_board.h"
#include "game/bank_loan_interest.h"
#include "game/company_world.h"
#include "game/pack_simulation.h"
#include "game/plot.h"
#include "game/company_administrators.h"
#include "game/person_legal.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <exception>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace HackerElite {
namespace {
bool bankAdministrationOperation(const SessionState &state, RemoteOperation operation) {
    const auto *computer=state.route.empty()?nullptr:state.findComputer(state.route.back());
    return computer && computer->security.type==8 &&
        (operation==RemoteOperation::ReadLogs || operation==RemoteOperation::ReadRecords ||
         operation==RemoteOperation::AdministerHost);
}
// Canonical vectors have bounded saved sizes. Reserve before any view borrows
// their elements so later checked births can append without moving old owners.
void reserveWorldOwners(SessionState &state) {
    state.hosts.reserve(maxWorldHosts);
    if (state.companyWorld) {
        state.companyWorld->companies.reserve(256);
        state.companyWorld->computers.reserve(maxWorldHosts);
    }
    if (state.population) state.population->people.reserve(256);
    if (state.npcWorld) state.npcWorld->people.reserve(256);
    if (state.actorWorld) {
        state.actorWorld->order.reserve(SessionActorWorld::maxActors);
        state.actorWorld->mailboxes.reserve(256);
    }
}
void disconnect(SessionState &state) {
    state.connected = false;
    state.route = {"127.0.0.1"};
}

enum class GatewayRestore { Keep, Exchanged, Recovered };

GatewayRestore restoreGateway(const ContentSet &content, SessionState &state, SessionOrigin origin,
                              const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:gateway.restore";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto restore = exports.find("restore");
    if (!selected.requirements.contains("gateway-restore-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || restore == exports.end() || restore->second.result != String ||
        !std::ranges::equal(restore->second.arguments, std::array{Boolean, Boolean, Boolean}))
        throw std::runtime_error("Invalid gateway restore contract");

    const bool restored = origin == SessionOrigin::Restored;
    const bool ready = state.gateway.readyExchange.has_value();
    const bool destroyed = state.gateway.selfDestructed;
    const std::array<ScriptValue, 3> args{restored, ready, destroyed};
    const auto provider = content.activate(target, {}, cancellation);
    const auto choice = std::get<std::string>(provider->invoke("restore", args, cancellation));
    if (choice == "keep") return GatewayRestore::Keep;
    if (choice == "exchange" && restored && ready) {
        installGatewayExchange(content, state, cancellation);
        return GatewayRestore::Exchanged;
    }
    if (choice == "recover" && restored && destroyed) {
        state.gateway.selfDestructed = false;
        return GatewayRestore::Recovered;
    }
    throw std::runtime_error("Gateway restore selected an unavailable transition");
}

SessionState completeOpeningRegistration(const ContentSet &content, SessionState state,
                                         std::int32_t rank, const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:session.registration-flow";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto registration = exports.find("register");
    if (!selected.requirements.contains("opening-registration-flow-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || registration == exports.end() || registration->second.result != Nil ||
        !std::ranges::equal(registration->second.arguments, std::array{Boolean}))
        throw std::runtime_error("Invalid opening registration flow contract");

    constexpr unsigned account = 1u << 0, rating = 1u << 1, delivery = 1u << 2;
    const bool pendingBank = state.pendingPlayerBank.has_value();
    const unsigned required = rating | delivery | (pendingBank ? account : 0);
    OpeningSteps steps("Opening registration", required, cancellation);
    auto rule = content.activate(target, {
        steps.bind("open_account", account, 0, [&] {
            state = prepareOpeningRegistration(content, state, cancellation);
            state = preparePlayerFinancial(content, state, true, cancellation);
        }),
        steps.bind("set_rank", rating, 0, [&] { state.uplinkRating = rank; }),
        steps.bind("deliver", delivery, required & ~delivery, [&] {
            state = prepareOpeningDelivery(content, state, cancellation);
        }),
    }, cancellation);
    const std::array<ScriptValue, 1> args{pendingBank};
    steps.invoke(*rule, "register", args);
    return state;
}

class SessionActorSteps {
public:
    SessionActorSteps(const ContentSet &content, SessionState &state, ActorWorldContext context,
                      bool seedAgentBankCodes, const ScriptCancellation &cancellation)
        : _content(content), _state(state), _context(context), _seedAgentBankCodes(seedAgentBankCodes),
          _cancellation(cancellation), _needsNpcFacts(!state.npcWorld && state.population.has_value()) {}

    bool needsNpcFacts() const { return _needsNpcFacts; }

    unsigned required() const {
        return npcStep() | index | ratings | connections | incoming;
    }

    std::vector<ScriptHostFunction> bind(OpeningSteps &steps) {
        return {
            steps.bind("prepare_npc_facts", npc, 0, [this] {
                _state = prepareNpcWorld(_content, _state, _cancellation, _seedAgentBankCodes);
            }),
            steps.bind("index_actors", index, npcStep(), [this] {
                _state = prepareActorWorld(_content, _state, _cancellation, _context);
                _history.emplace(_content, std::move(_state), _cancellation);
            }),
            steps.bind("prepare_ratings", ratings, index, [this] { _history->prepareRatings(); }),
            steps.bind("prepare_connections", connections, index, [this] { _history->prepareConnections(); }),
            steps.bind("prepare_incoming_mail", incoming, index, [this] { _history->prepareIncomingMail(); }),
        };
    }

    void finish() { _state = _history->takeState(); }

private:
    static constexpr unsigned npc = 1u << 0, index = 1u << 1, ratings = 1u << 2, connections = 1u << 3, incoming = 1u << 4;
    unsigned npcStep() const { return _needsNpcFacts ? npc : 0; }

    const ContentSet &_content;
    SessionState &_state;
    ActorWorldContext _context;
    bool _seedAgentBankCodes;
    const ScriptCancellation &_cancellation;
    bool _needsNpcFacts;
    std::optional<ActorHistoryPreparation> _history;
};

void prepareOpeningActors(const ContentSet &content, SessionState &state, ActorWorldContext context,
                          bool seedAgentBankCodes, const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:session.opening-actors";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto prepare = exports.find("prepare");
    if (!selected.requirements.contains("opening-actors-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || prepare == exports.end() || prepare->second.result != Nil ||
        !std::ranges::equal(prepare->second.arguments, std::array{Boolean}))
        throw std::runtime_error("Invalid opening actors contract");

    SessionActorSteps actors(content, state, context, seedAgentBankCodes, cancellation);
    OpeningSteps steps("Opening actors", actors.required(), cancellation);
    auto rule = content.activate(target, actors.bind(steps), cancellation);
    const std::array<ScriptValue, 1> args{actors.needsNpcFacts()};
    steps.invoke(*rule, "prepare", args);
    actors.finish();
}

std::string prepareOpeningMissions(const ContentSet &content, SessionState &state, const CompanyWorldSource *source,
                            const Resources::Reader &resources, const InitialOfferObserver &beforeInitialOffers,
                            const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:session.opening-missions";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto prepare = exports.find("prepare");
    if (!selected.requirements.contains("opening-missions-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || prepare == exports.end() || prepare->second.result != Nil ||
        !std::ranges::equal(prepare->second.arguments, std::array{Boolean}))
        throw std::runtime_error("Invalid opening missions contract");

    constexpr unsigned board = 1u << 0, offers = 1u << 1;
    const bool canGenerate = state.companyWorld.has_value();
    OpeningSteps steps("Opening missions", board | (canGenerate ? offers : 0), cancellation);
    const bool selectsRules = selected.requirements.contains("opening-mission-rules-v1");
    std::string contactRule(missionContactFactsTarget);
    std::vector<ScriptHostFunction> hosts{
        steps.bind("prepare_board", board, 0, [&] {
            state = prepareMissionBoard(content, state, cancellation);
        }),
    };
    const auto generate = [&](std::span<const ScriptValue> args) {
        std::optional<Image> mask;
        const CompanyWorldSource generationSource{[&] {
            if (!mask) mask = loadSessionMask(content, resources, state.profile.gateway.defcon, cancellation);
            return *mask;
        }, [&](std::string_view key) { return resources.read(key); }};
        const auto *worldSource = source ? source : &generationSource;

        const auto resolve = [&](const auto &arg) {
            return requirePackBehavior(std::get<std::string>(arg), "hacker-elite", selected.provider,
                                       "Unavailable initial mission rule");
        };
        const auto generationRule = selectsRules ? resolve(args[0]) : std::string(missionGenerationTarget);
        if (selectsRules) contactRule = resolve(args[1]);
        if (beforeInitialOffers) beforeInitialOffers(state);
        state = prepareInitialMissionOffers(content, state, {generationRule, contactRule}, cancellation, worldSource);
    };
    hosts.push_back(steps.bind("generate_initial_offers", offers, board,
        selectsRules ? std::vector{String, String} : std::vector<ScriptKind>{}, generate));
    auto rule = content.activate(target, std::move(hosts), cancellation);
    const std::array<ScriptValue, 1> args{canGenerate};
    steps.invoke(*rule, "prepare", args);
    return contactRule;
}

void prepareLateOpeningWorld(const ContentSet &content, SessionState &state, const CompanyWorldSource &source,
                             const Resources::Reader &resources, const ScriptCancellation &cancellation) {
    constexpr auto target = "hacker-elite:session.late-world-opening";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto prepare = exports.find("prepare");
    if (!selected.requirements.contains("late-world-opening-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || prepare == exports.end() || !prepare->second.arguments.empty() ||
        prepare->second.result != ScriptKind::Nil)
        throw std::runtime_error("Invalid late world opening contract");

    constexpr unsigned lans = 1u << 0, companies = 1u << 1, logs = 1u << 2;
    OpeningSteps steps("Late world opening", lans | companies | logs, cancellation);
    auto rule = content.activate(target, {
        steps.bind("import_mounted_lans", lans, 0, [&] {
            state = prepareAuthoredLans(content, state, source, resources, cancellation);
        }),
        steps.bind("create_plot_companies", companies, 0, [&] {
            state = preparePlotCompanies(content, state, source, cancellation);
        }),
        steps.bind("prepare_log_banks", logs, lans | companies, [&] {
            state = prepareComputerLogs(content, state, cancellation);
        }),
    }, cancellation);
    steps.invoke(*rule, "prepare");
}

void prepareOpeningSchedule(const ContentSet &content, SessionState &state, bool campaignAvailable,
                            const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:session.opening-schedule";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto prepare = exports.find("prepare");
    if (!selected.requirements.contains("opening-schedule-flow-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || prepare == exports.end() || prepare->second.result != Nil ||
        !std::ranges::equal(prepare->second.arguments, std::array{Boolean}))
        throw std::runtime_error("Invalid opening schedule flow contract");

    constexpr unsigned interest = 1u << 0, notifications = 1u << 1, campaign = 1u << 2, authoredEvents = 1u << 3;
    const unsigned builtIn = interest | notifications | (campaignAvailable ? campaign : 0);
    const bool sequencesAuthoredEvents = selected.requirements.contains("opening-authored-events-flow-v1");
    OpeningSteps steps("Opening schedule", builtIn | (sequencesAuthoredEvents ? authoredEvents : 0), cancellation);
    const bool selectsInitializer = selected.requirements.contains("opening-campaign-rule-v1");
    const auto prepareCampaign = [&](std::span<const ScriptValue> args) {
        std::array<std::string, 1> initializer;
        if (selectsInitializer) {
            initializer.front() = requirePackBehavior(std::get<std::string>(args[0]), "hacker-elite", selected.provider,
                                                      "Unavailable campaign initializer");
        } else {
            selectPackPolicyTargets(content, "hacker-elite:session.legacy-campaign-initializer",
                                    "legacy-campaign-initializer-v1", initializer, cancellation);
        }
        state = prepareOpeningPlot(content, state, initializer.front(), cancellation);
        selectPlotSceneDispatch(content, *state.worldSchedule, cancellation);
    };
    const auto seedAuthoredEvents = [&] {
        seedPackOpeningEvents(content, *state.worldSchedule, state.date, cancellation);
    };
    std::vector<ScriptHostFunction> hosts{
        steps.bind("prepare_interest_deadline", interest, 0, [&] {
            state = prepareLoanInterestSchedule(content, state, cancellation);
        }),
        steps.bind("prepare_notifications", notifications, interest, [&] {
            state = prepareWorldSchedule(content, state, true, cancellation);
        }),
        steps.bind("prepare_campaign", campaign, notifications,
            selectsInitializer ? std::vector{String} : std::vector<ScriptKind>{}, prepareCampaign),
    };
    if (sequencesAuthoredEvents)
        hosts.push_back(steps.bind("seed_authored_opening_events", authoredEvents, builtIn, seedAuthoredEvents));

    auto rule = content.activate(target, std::move(hosts), cancellation);
    const std::array<ScriptValue, 1> args{campaignAvailable};
    steps.invoke(*rule, "prepare", args);
    if (sequencesAuthoredEvents) return;

    bool seeded = false;
    invokeCheckedPackEffect(content, "hacker-elite:session.legacy-authored-opening",
                            "legacy-authored-opening-v1", {
        {"seed_authored_opening_events", {}, Nil, [&](auto) -> ScriptValue {
            checkOpeningCancellation(cancellation);
            if (std::exchange(seeded, true))
                throw std::runtime_error("Legacy authored opening events already seeded");
            seedAuthoredEvents();
            return {};
        }},
    }, cancellation);
    checkOpeningCancellation(cancellation);
    if (!seeded) throw std::runtime_error("Legacy opening flow omitted authored event seeding");
}

void closeOpeningRoute(const ContentSet &content, SessionState &state, std::string_view entry,
                       ScriptCancellation cancellation = {}) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:session.opening-route-handoff";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto close = exports.find("close");
    if (!selected.requirements.contains("opening-route-handoff-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || close == exports.end() || close->second.result != Boolean ||
        !std::ranges::equal(close->second.arguments, std::array{String}))
        throw std::runtime_error("Invalid opening route handoff contract");

    const std::array<ScriptValue, 1> args{std::string(entry)};
    const auto rule = content.activate(target, {}, cancellation);
    if (std::get<bool>(rule->invoke("close", args, cancellation)))
        AccessLogRule(content, std::move(cancellation)).recordOpeningEvent(state, AccessLogEvent::Disconnect);
}

struct OpeningFinalization {
    std::int32_t registeredRank;
    std::optional<WorldPoint> selectedGateway;
    bool publicRouteOpened;
};

void finalizeOpeningWorld(const ContentSet &content, SessionState &state, const CompanyWorldSource &source,
                          const Resources::Reader &resources, const OpeningFinalization &opening,
                          const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:session.opening-finalization";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto finish = exports.find("finish");
    if (!selected.requirements.contains("opening-finalization-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || finish == exports.end() || finish->second.result != Nil ||
        !std::ranges::equal(finish->second.arguments, std::array{Boolean, Boolean, Boolean, Boolean}))
        throw std::runtime_error("Invalid opening finalization contract");

    constexpr unsigned warmup = 1u << 0, sweep = 1u << 1, registration = 1u << 2, gateway = 1u << 3, route = 1u << 4;
    const bool atCheckpoint = !state.unregisteredOpening();
    const bool checkFirstSweep = atCheckpoint && state.pendingPlayerBank.has_value();
    const auto placeGateway = opening.selectedGateway ? gateway : 0;
    const unsigned required = warmup | placeGateway | (checkFirstSweep ? sweep : 0) |
        (atCheckpoint ? registration : 0) | (atCheckpoint && opening.publicRouteOpened ? route : 0);

    SessionSecurity security(content, state, cancellation, resources);
    OpeningSteps steps("Opening finalization", required, cancellation);
    auto rule = content.activate(target, {
        steps.bind("warm_up", warmup, 0, [&] { security.warmUp(state, source); }),
        steps.bind("check_first_sweep", sweep, warmup, [&] { security.advanceOpening(state, source); }),
        steps.bind("register_player", registration, warmup | (required & sweep), [&] {
            state = completeOpeningRegistration(content, std::move(state), opening.registeredRank, cancellation);
        }),
        steps.bind("place_selected_gateway", gateway, warmup | (required & registration), [&] {
            state.hosts.front().location = *opening.selectedGateway;
        }),
        steps.bind("close_opening_route", route, registration | placeGateway, [&] {
            closeOpeningRoute(content, state, "connected-checkpoint", cancellation);
        }),
    }, cancellation);
    const std::array<ScriptValue, 4> args{
        atCheckpoint, checkFirstSweep, opening.selectedGateway.has_value(), opening.publicRouteOpened,
    };
    steps.invoke(*rule, "finish", args);
}

void prepareSessionSecurityAndMail(const ContentSet &content, SessionState &state,
                                   const ScriptCancellation &cancellation) {
    validateIncomingMailGameplay(state);
    state = prepareHighSecurityFacts(content, state, cancellation);
    state = prepareComputerLogs(content, state, cancellation);
    state = prepareMailState(content, state, cancellation);
}

void prepareSessionContacts(const ContentSet &content, SessionState &state, bool newWorld,
                            const ScriptCancellation &cancellation, std::string_view rule = missionContactFactsTarget) {
    if (!state.news) state = prepareLegalNews(content, state, newWorld, cancellation);
    state = prepareMissionContactFacts(content, std::move(state), cancellation, rule);
}

void finishSessionSchedule(SessionState &state) {
    state.loanInterestNext = state.worldSchedule->firstLoanInterestDeadline();
    disconnect(state);
}

void repairRestoredWorld(const ContentSet &content, SessionState &state,
                         const CompanyWorldSource *source, const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:session.restore-repairs";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto prepare = exports.find("prepare");
    if (!selected.requirements.contains("restore-world-repairs-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || prepare == exports.end() || prepare->second.result != Nil ||
        !std::ranges::equal(prepare->second.arguments, std::array{Boolean, Boolean}))
        throw std::runtime_error("Invalid restored world repair contract");

    constexpr unsigned files = 1u << 0, companies = 1u << 1, people = 1u << 2, social = 1u << 3,
        computers = 1u << 4, criminal = 1u << 5, financial = 1u << 6, challenges = 1u << 7,
        roles = 1u << 8, accounts = 1u << 9, administration = 1u << 10;
    struct SavedFact {
        std::string_view name;
        unsigned step;
        bool present;
    };
    const std::array facts{
        SavedFact{"remote_files", files, state.remoteFilesInitialized},
        SavedFact{"companies", companies, state.companyWorld.has_value()},
        SavedFact{"population", people, state.population.has_value()},
        SavedFact{"social_security", social, state.socialSecurity.has_value()},
        SavedFact{"initialized_computers", computers, state.initializedWorld.has_value()},
        SavedFact{"criminal_records", criminal, state.criminal.has_value()},
        SavedFact{"financial_records", financial, state.financial.has_value()},
    };
    const bool registered = !state.pendingPlayerBank;
    unsigned repairs = source ? challenges : 0;
    for (const auto &fact : facts)
        if (!fact.present && (source || fact.step == files)) repairs |= fact.step;
    const unsigned accountStep = registered ? accounts : 0;
    OpeningSteps steps("Restored world repair", repairs | roles | accountStep | administration, cancellation);
    const auto before = [repairs](unsigned prerequisites) { return repairs & prerequisites; };
    auto flow = content.activate(target, {
        {"has_saved_fact", {String}, Boolean, [&](auto args) -> ScriptValue {
            const auto &name = std::get<std::string>(args[0]);
            const auto fact = std::ranges::find(facts, name, &SavedFact::name);
            if (fact == facts.end()) throw std::runtime_error("Unknown saved world fact");
            return fact->present;
        }},
        steps.bind("repair_remote_files", files, 0, [&] {
            state = prepareRemoteFiles(content, state, cancellation);
        }),
        steps.bind("repair_companies", companies, before(files), [&] {
            state = prepareCompanyWorld(content, state, *source, cancellation);
        }),
        steps.bind("repair_population", people, before(files | companies), [&] {
            state = preparePopulation(content, state, *source, cancellation);
        }),
        steps.bind("repair_social_security", social, before(files | companies | people), [&] {
            state = prepareSocialSecurity(content, state, *source, cancellation);
        }),
        steps.bind("repair_initialized_computers", computers, before(files | companies | people | social), [&] {
            state = prepareInitializedComputers(content, state, source->read, false, cancellation);
        }),
        steps.bind("repair_criminal_records", criminal, before(files | companies | people), [&] {
            state = prepareCriminalWorld(content, state, *source, cancellation);
        }),
        steps.bind("repair_financial_records", financial, before(files | companies | people | computers), [&] {
            state = prepareFinancialWorld(content, state, *source, false, cancellation);
        }),
        steps.bind("prepare_password_challenges", challenges, before(~challenges), [&] {
            state = preparePasswordChallenges(content, state, source->read, cancellation);
        }),
        steps.bind("recover_service_roles", roles, repairs, [&] {
            recoverServiceRoles(content, state, cancellation);
        }),
        steps.bind("prepare_player_accounts", accounts, roles, [&] {
            state = preparePlayerFinancial(content, state, false, cancellation);
        }),
        steps.bind("prepare_administration", administration, roles | accountStep, [&] {
            state = prepareAdministrationCypher(content, state, cancellation);
        }),
    }, cancellation);
    const std::array<ScriptValue, 2> args{source != nullptr, registered};
    steps.invoke(*flow, "prepare", args);
}

struct RestoredSessionPreparation {
    GatewayRestore gateway;
    std::chrono::steady_clock::duration actorElapsed;
};

RestoredSessionPreparation prepareRestoredSessionWorld(const ContentSet &content, SessionState &state,
        const CompanyWorldSource *source, ActorWorldContext actorContext, const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:session.restore-world";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto prepare = exports.find("prepare");
    if (!selected.requirements.contains("restore-session-world-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || prepare == exports.end() || prepare->second.result != Nil ||
        !std::ranges::equal(prepare->second.arguments, std::array{Boolean}))
        throw std::runtime_error("Invalid restored session world contract");

    constexpr unsigned services = 1u << 5, gateway = 1u << 6, board = 1u << 7,
        officials = 1u << 8, contacts = 1u << 9, schedule = 1u << 10;
    RestoredSessionPreparation result{GatewayRestore::Keep, {}};
    SessionActorSteps actors(content, state, actorContext, false, cancellation);
    OpeningSteps steps("Restored session world", actors.required() | services | gateway | board | officials |
                       contacts | schedule, cancellation);
    auto hosts = actors.bind(steps);
    std::chrono::steady_clock::time_point actorStarted;
    hosts.push_back(steps.bind("prepare_security_and_mail", services, actors.required(), [&] {
        actors.finish();
        result.actorElapsed = std::chrono::steady_clock::now() - actorStarted;
        prepareSessionSecurityAndMail(content, state, cancellation);
    }));
    hosts.push_back(steps.bind("restore_gateway", gateway, services, [&] {
        result.gateway = restoreGateway(content, state, SessionOrigin::Restored, cancellation);
    }));
    hosts.push_back(steps.bind("prepare_board", board, services, [&] {
        state = prepareMissionBoard(content, state, cancellation);
    }));
    hosts.push_back(steps.bind("restore_company_officials", officials, board, [&] {
        state = prepareCompanyAdministrators(content, state, source ? *source : CompanyWorldSource{}, cancellation);
        state = prepareCompanyAdministratorRepair(content, state, source ? *source : CompanyWorldSource{}, cancellation);
    }));
    hosts.push_back(steps.bind("prepare_contacts", contacts, officials, [&] {
        prepareSessionContacts(content, state, false, cancellation);
    }));
    hosts.push_back(steps.bind("restore_schedule", schedule, contacts | gateway, [&] {
        state = prepareLoanInterestSchedule(content, state, cancellation);
        state = prepareWorldSchedule(content, state, false, cancellation);
        finishSessionSchedule(state);
    }));
    auto rule = content.activate(target, std::move(hosts), cancellation);
    const std::array<ScriptValue, 1> args{actors.needsNpcFacts()};
    actorStarted = std::chrono::steady_clock::now();
    steps.invoke(*rule, "prepare", args);
    return result;
}

struct NewSessionContext {
    const CompanyWorldSource *worldSource;
    const Resources::Reader &resources;
    const InitialOfferObserver &beforeInitialOffers;
    bool newMailboxes;
    std::optional<std::int32_t> registeredRank;
    std::optional<WorldPoint> selectedGateway;
    bool publicRouteOpened;
};

void prepareNewWorldData(const ContentSet &content, SessionState &state,
                         const CompanyWorldSource *source, const ScriptCancellation &cancellation) {
    constexpr unsigned social = 1u << 0, computers = 1u << 1, criminal = 1u << 2,
        financial = 1u << 3, challenges = 1u << 4, accounts = 1u << 5, administration = 1u << 6;
    constexpr auto records = social | computers | criminal | financial;
    struct Step {
        const char *name;
        unsigned operation, prerequisites;
        bool needed;
        std::function<void()> apply;
    };
    const std::array operations{
        Step{"prepare_social_security", social, 0, source && !state.socialSecurity, [&] {
            state = prepareSocialSecurity(content, state, *source, cancellation);
        }},
        Step{"prepare_initialized_computers", computers, social, source && !state.initializedWorld, [&] {
            state = prepareInitializedComputers(content, state, source->read, true, cancellation);
        }},
        Step{"prepare_criminal_records", criminal, social, source && !state.criminal, [&] {
            state = prepareCriminalWorld(content, state, *source, cancellation);
        }},
        Step{"prepare_financial_records", financial, social | computers, source && !state.financial, [&] {
            state = prepareFinancialWorld(content, state, *source, true, cancellation);
        }},
        Step{"prepare_password_challenges", challenges, records, source != nullptr, [&] {
            state = preparePasswordChallenges(content, state, source->read, cancellation);
        }},
        Step{"prepare_player_accounts", accounts, challenges, !state.pendingPlayerBank, [&] {
            state = preparePlayerFinancial(content, state, true, cancellation);
        }},
        Step{"prepare_administration", administration, records | challenges | accounts, true, [&] {
            state = prepareAdministrationCypher(content, state, cancellation);
        }},
    };
    constexpr auto target = "hacker-elite:session.new-world-data";
    if (!content.providers().contains(target)) {
        for (const auto &operation : operations)
            if (operation.needed) operation.apply();
        return;
    }

    unsigned required = 0;
    for (const auto &operation : operations)
        if (operation.needed) required |= operation.operation;

    using enum ScriptKind;
    OpeningSteps steps("New session data", required, cancellation);
    std::vector<ScriptHostFunction> hosts{{"needs_step", {String}, Boolean, [&](auto args) -> ScriptValue {
        const auto &name = std::get<std::string>(args[0]);
        const auto operation = std::ranges::find_if(operations, [&](const auto &step) { return name == step.name; });
        if (operation == operations.end()) throw std::runtime_error("Unknown new session data step");
        return operation->needed;
    }}};
    for (const auto &operation : operations)
        hosts.push_back(steps.bind(operation.name, operation.operation, operation.prerequisites & required,
                                   operation.apply));

    const auto selected = content.behavior(target);
    const auto prepare = selected.declaration.exports.find("prepare");
    if (!selected.requirements.contains("new-session-world-data-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 1 || prepare == selected.declaration.exports.end() ||
        !prepare->second.arguments.empty() || prepare->second.result != Nil)
        throw std::runtime_error("Invalid new session data contract");
    auto rule = content.activate(target, std::move(hosts), cancellation);
    steps.invoke(*rule, "prepare");
}

std::chrono::steady_clock::duration prepareNewSessionWorld(const ContentSet &content, SessionState &state,
    const NewSessionContext &context, const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:session.new-world";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto prepare = exports.find("prepare");
    if (!selected.requirements.contains("new-session-world-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || prepare == exports.end() || prepare->second.result != Nil ||
        !std::ranges::equal(prepare->second.arguments, std::array{Boolean, Boolean, Boolean}))
        throw std::runtime_error("Invalid new session world contract");

    constexpr unsigned actors = 1u << 0, services = 1u << 1, missions = 1u << 2, officials = 1u << 3,
        lateWorld = 1u << 4, contacts = 1u << 5, schedule = 1u << 6, finalization = 1u << 7, contributions = 1u << 8;
    const bool hasLateWorld = context.newMailboxes && context.resources.mounted();
    const bool hasWarmup = context.registeredRank.has_value();
    const bool hasContributions = !content.registeredBehaviors().empty();
    const unsigned required = actors | services | missions | officials | contacts | schedule |
        (hasLateWorld ? lateWorld : 0) | (hasWarmup ? finalization : 0) | (hasContributions ? contributions : 0);

    std::chrono::steady_clock::duration actorElapsed{};
    std::string contactRule(missionContactFactsTarget);
    OpeningSteps steps("New session world", required, cancellation);
    auto rule = content.activate(target, {
        steps.bind("prepare_actors", actors, 0, [&] {
            const auto started = std::chrono::steady_clock::now();
            prepareOpeningActors(content, state, {.newMailboxes = context.newMailboxes},
                                 hasWarmup && context.newMailboxes, cancellation);
            actorElapsed = std::chrono::steady_clock::now() - started;
        }),
        steps.bind("prepare_security_and_mail", services, actors, [&] {
            prepareSessionSecurityAndMail(content, state, cancellation);
            (void)restoreGateway(content, state, SessionOrigin::Created, cancellation);
        }),
        steps.bind("prepare_missions", missions, services, [&] {
            contactRule = prepareOpeningMissions(content, state, context.worldSource, context.resources,
                                                 context.beforeInitialOffers, cancellation);
        }),
        steps.bind("assign_company_officials", officials, missions, [&] {
            state = prepareCompanyAdministrators(content, state,
                context.worldSource ? *context.worldSource : CompanyWorldSource{}, cancellation);
        }),
        steps.bind("prepare_late_world", lateWorld, officials, [&] {
            prepareLateOpeningWorld(content, state, *context.worldSource, context.resources, cancellation);
        }),
        steps.bind("prepare_contacts", contacts, officials | (required & lateWorld), [&] {
            prepareSessionContacts(content, state, true, cancellation, contactRule);
        }),
        steps.bind("prepare_schedule", schedule, contacts, [&] {
            prepareOpeningSchedule(content, state, hasLateWorld, cancellation);
            finishSessionSchedule(state);
        }),
        steps.bind("finalize_opening", finalization, schedule, [&] {
            if (!context.worldSource) throw std::logic_error("Opening warm-up requires world resources");
            finalizeOpeningWorld(content, state, *context.worldSource, context.resources,
                                 {*context.registeredRank, context.selectedGateway, context.publicRouteOpened}, cancellation);
        }),
        steps.bind("prepare_mission_contributions", contributions, schedule | (required & finalization), [&] {
            state = prepareMissionContributions(content, state, cancellation);
        }),
    }, cancellation);
    const std::array<ScriptValue, 3> args{hasLateWorld, hasWarmup, hasContributions};
    steps.invoke(*rule, "prepare", args);
    return actorElapsed;
}

constexpr std::string_view softwareLaunchRouter = "hacker-elite:software.launch-routing";

std::size_t softwareSelectorArity(const ResolvedBehavior &selected) {
    using enum ScriptKind;
    const auto &declaration = selected.declaration;
    const auto select = declaration.exports.find("select");
    if (!selected.requirements.contains("software-launch-v1") || declaration.stateSchema ||
        declaration.exports.size() != 1 || select == declaration.exports.end() ||
        select->second.result != String)
        throw std::runtime_error("Invalid installed software launch contract");

    const auto &arguments = select->second.arguments;
    if (std::ranges::equal(arguments, std::array{String, Number})) return 2;
    if (std::ranges::equal(arguments, std::array{String, Number, Integer})) return 3;
    throw std::runtime_error("Invalid installed software launch arguments");
}

constexpr std::string_view softwareLaunchCompatibility = "hacker-elite:software.launch-compatibility";

std::string selectSoftwareLaunch(const ContentSet &content, const SessionGateway &gateway, const FileData &program) {
    using enum ScriptKind;
    const std::array<ScriptValue, 3> args{program.title, double(program.version), std::int64_t(program.softwareType)};
    const auto router = content.behavior(softwareLaunchRouter);
    if (softwareSelectorArity(router) != args.size())
        throw std::runtime_error("Software launch router requires the installed category");

    const ScriptHostFunction hasUpgrade{
        "has_gateway_upgrade", {String}, Boolean, [&](std::span<const ScriptValue> input) -> ScriptValue {
            return std::ranges::find(gateway.upgrades, std::get<std::string>(input.front())) != gateway.upgrades.end();
        }
    };
    unsigned selections = 0;
    const auto rule = content.activate(softwareLaunchRouter, {
        hasUpgrade,
        {"select_provider", {String}, String, [&](std::span<const ScriptValue> input) -> ScriptValue {
            if (++selections > 16)
                throw std::runtime_error("Too many software launch selectors");

            const auto &target = std::get<std::string>(input.front());
            const auto selected = content.behavior(target);
            if (selected.provider == router.provider)
                throw std::runtime_error("Software launch router cannot select itself");

            const auto arity = softwareSelectorArity(selected);
            const auto provider = content.activate(target);
            return provider->invoke("select", std::span{args}.first(arity));
        }},
    });
    auto capability = rule->invoke("select", args);
    if (!router.requirements.contains("software-lan-launch-v1")) {
        const auto compatibility = content.activate(softwareLaunchCompatibility, {hasUpgrade});
        capability = compatibility->invoke("admit", std::span{&capability, 1});
    }
    return std::get<std::string>(std::move(capability));
}

constexpr std::string_view faithTarget = "hacker-elite:tasks.faith";
constexpr std::string_view faithSelectionTarget = "hacker-elite:tasks.faith-target";
struct RevelationCandidate {
    TaskHandle handle;
    float version;
};

class FaithTask final : public Task {
public:
    explicit FaithTask(const ContentSet &content) {
        using enum ScriptKind;
        const auto selected = content.behavior(faithTarget);
        const auto &exports = selected.declaration.exports;
        if (!selected.requirements.contains("faith-local-v1") || selected.declaration.stateSchema ||
            exports.size() != 1 || !exports.contains("tick") || exports.at("tick").arguments != std::vector{Number, Number} ||
            exports.at("tick").result != String)
            throw std::runtime_error("Faith requires a stateless tick(version, revelation_version) -> string rule");
        _rule = content.activate(faithTarget, {});
        const auto selection = content.behavior(faithSelectionTarget);
        const auto &choices = selection.declaration.exports;
        const auto select = choices.find("select");
        if (!selection.requirements.contains("faith-target-v1") || selection.declaration.stateSchema ||
            choices.size() != 1 || select == choices.end() || select->second.result != Integer ||
            !std::ranges::equal(select->second.arguments, std::array{Number, Integer}))
            throw std::runtime_error("Invalid Faith target selection contract");
        _selection = content.activate(faithSelectionTarget, {
            {"revelation_version", {Integer}, Number, [this](auto args) -> ScriptValue {
                const auto slot = std::get<std::int64_t>(args[0]);
                if (slot < 1 || std::uint64_t(slot) > _candidates.size())
                    throw std::runtime_error("Invalid Revelation candidate slot");
                return double(_candidates[slot - 1].version);
            }},
        });
    }
    void tick(std::int32_t) override { _ready = true; }
    void cancel() noexcept override { _ready = false; }
    bool pending() const noexcept { return _ready; }
    bool takeTick() { return std::exchange(_ready, false); }
    std::optional<RevelationCandidate> selectTarget(float version, std::span<const RevelationCandidate> candidates) {
        _candidates = candidates;
        struct ClearCandidates {
            std::span<const RevelationCandidate> &current;
            ~ClearCandidates() { current = {}; }
        } clear{_candidates};
        const std::array<ScriptValue, 2> input{double(version), std::int64_t(candidates.size())};
        const auto slot = std::get<std::int64_t>(_selection->invoke("select", input));
        if (slot < 0 || std::uint64_t(slot) > candidates.size() || (slot == 0 && !candidates.empty()))
            throw std::runtime_error("Faith selected an invalid Revelation target");
        if (slot == 0) return {};
        return candidates[slot - 1];
    }

    std::string outcome(float version, float revelation) {
        const std::array<ScriptValue, 2> input{double(version), double(revelation)};
        return std::get<std::string>(_rule->invoke("tick", input));
    }

private:
    std::unique_ptr<BehaviorInstance> _rule;
    std::unique_ptr<BehaviorInstance> _selection;
    std::span<const RevelationCandidate> _candidates;
    bool _ready = false;
};
class RevelationTrackerTask final : public Task {
public:
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::RevelationTracker; }
    void tick(std::int32_t) override {}
    void cancel() noexcept override {}
};
class TutorialTask final : public Task {
public:
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::Tutorial; }
    std::string_view targetKind() const noexcept override { return "tutorial"; }
    TutorialTask(const ContentSet &content, const GameSession &session, std::string locale,
                 const TutorialObservation &observation)
        : _cancellation(std::make_shared<std::atomic_bool>(false)),
          _rule(content, session, std::move(locale), observation, _cancellation), _observation(observation) {}
    void tick(std::int32_t) override { _rule.update(TutorialEvent::Tick, _observation); }
    void cancel() noexcept override { _cancellation->store(true); }
    void event(TutorialEvent event, TutorialObservation observation) { _rule.update(event, observation); }
    const TutorialSnapshot &snapshot() const { return _rule.snapshot(); }

private:
    std::shared_ptr<std::atomic_bool> _cancellation;
    TutorialProgression _rule;
    const TutorialObservation &_observation;
};
}
class GameSession::RevelationReleaseTask final : public Task {
public:
    RevelationReleaseTask(const ContentSet &content, const GameSession &session, std::optional<std::uint32_t> start)
        : _session(session) {
        constexpr auto target = "hacker-elite:tasks.revelation-clock";
        const auto selected = content.behavior(target);
        const auto &exports = selected.declaration.exports;
        const auto initialize = exports.find("initialize");
        const auto sample = exports.find("sample");
        using enum ScriptKind;
        const std::array signature{Integer};
        if (!selected.requirements.contains("revelation-clock-v1") || selected.declaration.stateSchema ||
            exports.size() != 2 || initialize == exports.end() || sample == exports.end() ||
            !std::ranges::equal(initialize->second.arguments, signature) || initialize->second.result != Nil ||
            !std::ranges::equal(sample->second.arguments, signature) || sample->second.result != Integer)
            throw std::runtime_error("Invalid Revelation clock contract");
        _clock = content.activate(target);
        const std::array<ScriptValue, 1> launchSample{start ? std::int64_t(*start) : std::int64_t{-1}};
        _clock->invoke("initialize", launchSample);
    }

    void tick(std::int32_t) override {
        const std::array<ScriptValue, 1> sample{std::int64_t((*_session._taskDispatchClock)())};
        const auto elapsed = std::get<std::int64_t>(_clock->invoke("sample", sample));
        constexpr auto maxSeconds = (std::int64_t(UINT32_MAX) + 999) / 1000;
        if (elapsed < -1 || elapsed > maxSeconds)
            throw std::runtime_error("Revelation clock observation is out of range");
        if (elapsed >= 0) _pending = elapsed;
    }
    void cancel() noexcept override { _pending.reset(); }
    bool pending() const noexcept { return _pending.has_value(); }
    std::optional<std::int64_t> takeElapsed() { return std::exchange(_pending, std::nullopt); }

private:
    const GameSession &_session;
    std::unique_ptr<BehaviorInstance> _clock;
    std::optional<std::int64_t> _pending;
};
bool GameSession::PublicationScope::matches(const GameSession &session) const noexcept {
    return owner == &session && session._state && session._state->bootComplete && revision == session._revision &&
           (!access || *access == session._accessEpoch) && (!cancellation || !cancellation->load());
}
GameSession::PublicationScope GameSession::publicationScope(PublicationAccess access,
                                                             ScriptCancellation cancellation) const {
    return {this, _revision, access == PublicationAccess::Connection ? std::optional(_accessEpoch) : std::nullopt,
            std::move(cancellation)};
}

struct SessionPersonalMailCancel::Data {
    GameSession::PublicationScope scope;
    std::vector<SessionPersonalMail> before;
    SessionState after;
};
SessionPersonalMailCancel::SessionPersonalMailCancel(std::unique_ptr<Data> data) : _data(std::move(data)) {}
SessionPersonalMailCancel::SessionPersonalMailCancel(SessionPersonalMailCancel &&) noexcept = default;
SessionPersonalMailCancel::~SessionPersonalMailCancel() = default;
const SessionState &SessionPersonalMailCancel::state() const {
    if (!_data) throw std::logic_error("Personal mail cancellation was consumed");
    return _data->after;
}
SessionPersonalMailCancel GameSession::preparePersonalMailCancel(std::uint32_t id) {
    if (!_state || !_state->bootComplete || !_state->connected || !_security || !remotePrincipal() ||
        !permitsRemote(RemoteOperation::BrowsePersonalComputer))
        throw std::logic_error("Personal mail requires current computer access");
    const auto *computer = _state->computerAt(_state->route.back());
    if (!computer || computer->layout != ComputerLayout::PlotPersonal)
        throw std::logic_error("Personal mail requires a personal computer");
    auto after = *_state;
    const auto message = std::ranges::find_if(after.personalMail, [&](const auto &entry) {
        return entry.computer == computer->address && entry.id == id && entry.pending();
    });
    if (message == after.personalMail.end()) throw std::logic_error("Personal mail is no longer pending");
    message->retirePending(SessionPersonalMail::Status::Cancelled);
    const auto scope = publicationScope(PublicationAccess::Connection, _security->_cancellation);
    return SessionPersonalMailCancel(std::make_unique<SessionPersonalMailCancel::Data>(
        SessionPersonalMailCancel::Data{scope, _state->personalMail, std::move(after)}));
}
void GameSession::commitPersonalMailCancel(SessionPersonalMailCancel &change) {
    if (!change._data || !change._data->scope.matches(*this) || !remotePrincipal() ||
        !permitsRemote(RemoteOperation::BrowsePersonalComputer) || change._data->before != _state->personalMail)
        throw std::logic_error("Personal mail cancellation is stale");
    _state->personalMail.swap(change._data->after.personalMail);
    change._data.reset();
}

GameSession::~GameSession() { reset(); }
void GameSession::reset() {
    interruptMissionContact();
    if (_security) {
        _security->logTraceRetirement("session-reset", _state ? _state->date : 0);
        _security->cancel();
    }
    _security.reset();
    if (_tasks) _tasks->cancel();
    _tasks.reset();
    _taskObservation = {};
    _revelationReleases = 0;
    _remoteAccess.reset(); _authentication.reset(); _accessEpoch = 0;
    resetLanTraversal();
    _lanPursuit = {};
    _board.reset(); _market.reset(); _linkPolicy.reset(); _autosave.reset(); _clock.reset(); _state.reset();
    _gameplayFingerprint.clear();
    ++_revision;
}
SessionOpening::SessionOpening(SessionStorage storage, std::unique_ptr<SessionState> state, SessionOrigin origin,
                               std::optional<StoredSession> stored, std::string gameplayFingerprint,
                               std::unique_ptr<SessionClock> clock, std::unique_ptr<SessionAutosave> autosave,
                               std::unique_ptr<WorldLinkPolicy> linkPolicy,
                               std::shared_ptr<TaskRegistry> tasks, std::unique_ptr<WorldAuthentication> authentication,
                               std::unique_ptr<SoftwareMarket> market, std::shared_ptr<SessionSecurity> security,
                               std::unique_ptr<MissionBoardRule> board)
    : _storage(std::move(storage)), _state(std::move(state)), _origin(origin), _stored(std::move(stored)),
      _gameplayFingerprint(std::move(gameplayFingerprint)), _clock(std::move(clock)), _autosave(std::move(autosave)),
      _linkPolicy(std::move(linkPolicy)), _tasks(std::move(tasks)),
      _authentication(std::move(authentication)), _market(std::move(market)), _board(std::move(board)), _security(std::move(security)) {}
std::array<SessionOpening::OpeningMenus::Step, 2>
SessionOpening::OpeningMenus::selectOrder(const ContentSet &content) {
    constexpr auto target = "hacker-elite:session.opening-menu-update";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto order = exports.find("order");
    if (!selected.requirements.contains("opening-menu-update-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || order == exports.end() || !order->second.arguments.empty() ||
        order->second.result != ScriptKind::String)
        throw std::runtime_error("Invalid opening menu update contract");

    const auto rule = content.activate(target, {});
    const auto choice = std::get<std::string>(rule->invoke("order", {}));
    if (choice == "clock sweep") return {Step::Clock, Step::Sweep};
    if (choice == "sweep clock") return {Step::Sweep, Step::Clock};
    throw std::runtime_error("Invalid opening menu update order");
}

SessionOpening prepareUnregisteredOpening(const SessionStorage &storage, const ContentSet &content,
    bool defcon, SessionRandom random,
    const Resources::Reader &resources, std::uint32_t now, const InitialOfferObserver &beforeInitialOffers) {
    if (!supportsOpeningBeforeGatewaySelection(content))
        throw std::logic_error("The selected initializer needs the gateway choice");
    const auto order = SessionOpening::OpeningMenus::selectOrder(content);
    const OnboardingProfile profile{{std::string(SessionState::unregisteredPlayerName), {}}, {0, defcon},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    std::optional<Image> mask;
    const CompanyWorldSource source{[&] {
        if (!mask) mask = loadSessionMask(content, resources, defcon);
        return *mask;
    }, [read = resources](std::string_view path) { return read.read(path); }};
    auto opening = prepareLoadedSession(storage, content, profile, {}, [&](ScriptCancellation cancellation) {
        return createOpeningSession(content, profile, source.mask(), random, std::move(cancellation));
    }, {}, &source, resources, beforeInitialOffers);
    opening._clock->rebase(now);
    opening._menus.emplace(SessionOpening::OpeningMenus{resources, order});
    return opening;
}
void SessionOpening::updateOpeningMenus(std::uint32_t now) {
    if (!_menus || !_state->speed) return;
    try {
        for (const auto step : _menus->order) {
            switch (step) {
            case OpeningMenus::Step::Clock: _clock->update(*_state, now); break;
            case OpeningMenus::Step::Sweep: _security->advanceOpening(*_state); break;
            }
        }
    } catch (...) {
        _state->speed = 0;
        throw;
    }
}
void SessionOpening::registerOpeningPlayer(const AgentRegistration &registration, const ContentSet &content) {
    if (!_pendingRegisteredRank) return;
    auto candidate = *_state;
    candidate.profile.registration = registration;
    if (_gameplayFingerprint != content.sha256() || !validStandaloneOnboarding(candidate.profile))
        throw std::logic_error("Opening registration requires a valid Player profile");
    *_state = completeOpeningRegistration(content, std::move(candidate), *_pendingRegisteredRank, {});
    _pendingRegisteredRank.reset();
}
void SessionOpening::selectOpeningGateway(const GatewaySelection &gateway, WorldPoint location) noexcept {
    if (!_menus) return;
    _state->profile.gateway = gateway;
    _state->hosts.front().location = location;
    _openingGatewaySelected = true;
}
void SessionOpening::finishOpeningMenus(const OnboardingProfile &profile, const ContentSet &content) {
    if (!_menus) return;
    if (_pendingRegisteredRank || !_openingGatewaySelected || !_state->profile.identity || !profile.identity ||
        !_state->profile.identity->sameSavedGameplay(*profile.identity) ||
        profile.registration != _state->profile.registration || profile.gateway != _state->profile.gateway ||
        profile.stage != OnboardingProfile::Stage::GatewayConnected || _gameplayFingerprint != content.sha256())
        throw std::logic_error("Opening menus require their connected checkpoint");
    auto candidate = *_state;
    if (_openingPublicRoute) closeOpeningRoute(content, candidate, "menus");
    candidate.validate(content);
    reserveWorldOwners(candidate);
    auto authentication = std::make_unique<WorldAuthentication>(content, ScriptCancellation{},
        &*candidate.companyWorld, &*candidate.initializedWorld, &*candidate.criminal);
    auto security = std::make_shared<SessionSecurity>(content, candidate, ScriptCancellation{}, _menus->resources);
    *_state = std::move(candidate);
    _authentication = std::move(authentication);
    _security = std::move(security);
    _menus.reset();
}
SessionOpening prepareSession(const SessionStorage &storage, const ContentSet &content,
    const OnboardingProfile &profile, const NewSessionFactory &makeNew, ScriptCancellation cancellation,
    const CompanyWorldSource *worldSource, Resources::Reader runtimeResources) {
    checkOpeningCancellation(cancellation);
    return prepareLoadedSession(storage, content, profile, storage.load(profile, content), makeNew,
                          std::move(cancellation), worldSource, std::move(runtimeResources));
}
SessionOpening prepareLoadedSession(const SessionStorage &storage, const ContentSet &content,
    const OnboardingProfile &profile, std::optional<StoredSession> stored, const NewSessionFactory &makeNew,
    ScriptCancellation cancellation, const CompanyWorldSource *worldSource, Resources::Reader runtimeResources,
    const InitialOfferObserver &beforeInitialOffers) {
    checkOpeningCancellation(cancellation);
    const auto started = std::chrono::steady_clock::now();
    auto state = std::make_unique<SessionState>();
    auto origin = SessionOrigin::Restored;
    std::optional<std::int32_t> registeredRank;
    if (stored) {
        *state = std::move(stored->state);
    } else {
        if (!makeNew) throw std::logic_error("New session preparation requires a factory");
        auto candidate = makeNew(cancellation);
        *state = std::move(candidate.state);
        if (candidate.openingRank) {
            registeredRank = state->uplinkRating;
            state->uplinkRating = *candidate.openingRank;
        }
        const auto &created = state->profile;
        if (state->generation != 0 || state->bootComplete || created.registration != profile.registration
            || created.gateway != profile.gateway || created.stage != profile.stage)
            throw std::runtime_error("New session factory returned a different checkpoint or existing state");
        origin = SessionOrigin::Created;
    }
    if (state->obituary) throw std::runtime_error("Terminal session presentation is unavailable");
    if (state->worldSchedule) state->worldSchedule->selectInsertion(content);
    const auto fine = [](const SessionMission &mission) { return mission.type == 20; };
    if ((state->missionBoard && std::ranges::any_of(state->missionBoard->offers,
            [&](const auto &offer) { return fine(offer.mission); })) ||
        (state->npcWorld && std::ranges::any_of(state->npcWorld->people,
            [&](const auto &person) { return std::ranges::any_of(person.missions, fine); })))
        throw std::runtime_error("Fine offer or NPC execution is unavailable");
    GatewayValueSource gatewayValue;
    if (state->gateway.snapshot)
        gatewayValue = [cost = state->gateway.snapshot->cost](std::string_view) { return std::int32_t(cost); };
    else if (runtimeResources.mounted()) gatewayValue = [read = runtimeResources](std::string_view key) {
        GatewayDefinitions definitions;
        definitions.load(read);
        const auto *definition = definitions.find(key);
        if (!definition) throw std::runtime_error("Current gateway definition is unavailable");
        return std::int32_t(definition->cost);
    };
    *state = preparePlayerRuntime(content, *state, origin == SessionOrigin::Created, gatewayValue, cancellation);

    std::optional<WorldPoint> selectedGateway;
    if (registeredRank && state->pendingPlayerBank && !state->companyWorld && state->hosts.size() == 1) {
        auto &localHost = state->hosts.front();
        if (!state->unregisteredOpening()) selectedGateway = localHost.location;
        // The native world reserves localhost here until the gateway selection screen.
        localHost.location = resolveOpeningLocalhost(content, profile.gateway.defcon, cancellation);
    }

    const bool newMailboxes = worldSource && !state->companyWorld;
    bool publicRouteOpened = false;
    auto gatewayRestore = GatewayRestore::Keep;
    std::chrono::steady_clock::duration actorElapsed{};
    if (origin == SessionOrigin::Created) {
        if (worldSource) {
            const auto mode = registeredRank ? WorldOpeningMode::Warmup : WorldOpeningMode::DateOnly;
            auto world = prepareOpeningWorld(content, *state, *worldSource, mode, cancellation);
            *state = std::move(world.state);
            publicRouteOpened = world.publicRouteOpened;
        }
        prepareNewWorldData(content, *state, worldSource, cancellation);
        actorElapsed = prepareNewSessionWorld(content, *state,
            {.worldSource = worldSource, .resources = runtimeResources, .beforeInitialOffers = beforeInitialOffers,
             .newMailboxes = newMailboxes, .registeredRank = registeredRank, .selectedGateway = selectedGateway,
             .publicRouteOpened = publicRouteOpened}, cancellation);
    } else {
        repairRestoredWorld(content, *state, worldSource, cancellation);
        const auto restored = prepareRestoredSessionWorld(content, *state, worldSource,
                                                          {.newMailboxes = newMailboxes}, cancellation);
        actorElapsed = restored.actorElapsed;
        gatewayRestore = restored.gateway;
    }
    state->validate(content);
    reserveWorldOwners(*state);
    const auto runtimeStarted = std::chrono::steady_clock::now();
    HE_DEBUG(2, Debug::Component::World, "Session candidate prepared elapsed-us=%lld actor-preparation-us=%lld",
             static_cast<long long>(std::chrono::duration_cast<std::chrono::microseconds>(runtimeStarted - started).count()),
             static_cast<long long>(std::chrono::duration_cast<std::chrono::microseconds>(actorElapsed).count()));
    auto clock = std::make_unique<SessionClock>(content, cancellation);
    auto autosave = std::make_unique<SessionAutosave>(content, cancellation);
    auto linkPolicy = std::make_unique<WorldLinkPolicy>(content, cancellation);
    auto tasks = std::make_shared<TaskRegistry>(content, cancellation);
    auto authentication = std::make_unique<WorldAuthentication>(content, cancellation,
        state->companyWorld ? &*state->companyWorld : nullptr, state->initializedWorld ? &*state->initializedWorld : nullptr,
        state->criminal ? &*state->criminal : nullptr);
    auto market = std::make_unique<SoftwareMarket>(content, cancellation);
    auto security = std::make_shared<SessionSecurity>(content, *state, cancellation, std::move(runtimeResources));
    auto board = std::make_unique<MissionBoardRule>(content, cancellation);
    checkOpeningCancellation(cancellation);
    HE_DEBUG(2, Debug::Component::World, "Session runtime prepared elapsed-us=%lld",
             static_cast<long long>(std::chrono::duration_cast<std::chrono::microseconds>(
                 std::chrono::steady_clock::now() - runtimeStarted).count()));
    auto opening = SessionOpening(storage, std::move(state), origin, std::move(stored), content.sha256(), std::move(clock),
                          std::move(autosave), std::move(linkPolicy), std::move(tasks),
                          std::move(authentication), std::move(market), std::move(security), std::move(board));
    opening._gatewayExchanged = gatewayRestore == GatewayRestore::Exchanged;
    opening._gatewayRecovered = gatewayRestore == GatewayRestore::Recovered;
    opening._openingPublicRoute = publicRouteOpened;
    if (opening._state->unregisteredOpening()) opening._pendingRegisteredRank = registeredRank;
    return opening;
}
SessionOpenResult GameSession::publish(SessionOpening &opening, const ContentSet &content, ScriptCancellation cancellation) {
    return publishOpening(opening, content, std::move(cancellation), nullptr);
}
SessionOpenResult GameSession::publishLogin(SessionOpening &opening, const ContentSet &content) {
    const auto *candidate = opening.state();
    if (!candidate || opening._origin != SessionOrigin::Restored || content.sha256() != opening._gameplayFingerprint)
        return publish(opening, content);

    const std::array<ScriptValue, 2> facts{std::int64_t(candidate->date), std::int64_t(candidate->worldNextUpdate)};
    const auto rule = content.activate("hacker-elite:session.login-world-cursor");
    const auto cursor = std::get<std::int64_t>(rule->invoke("select", facts));
    if (cursor < 0 || cursor > UINT32_MAX)
        throw std::runtime_error("Invalid Login world cursor");

    const auto result = publish(opening, content);
    _state->worldNextUpdate = static_cast<std::uint32_t>(cursor);
    return result;
}
SessionOpenResult GameSession::recoverQuicksave(SessionOpening &opening, const TerminalSessionOpening &terminal,
                                              const ContentSet &content) {
    return publishOpening(opening, content, {}, &terminal);
}
SessionOpenResult GameSession::publishOpening(SessionOpening &opening, const ContentSet &content,
                                             ScriptCancellation cancellation, const TerminalSessionOpening *terminal) {
    checkOpeningCancellation(cancellation);
    if (!opening._state) throw std::logic_error("Session preparation was already consumed");
    if (opening.runningInMenus() || opening._pendingRegisteredRank)
        throw std::logic_error("Session preparation is still in the opening menus");
    if (content.sha256() != opening._gameplayFingerprint)
        throw std::logic_error("Session preparation used different gameplay content");
    const bool quicksave = opening._stored && opening._stored->isQuicksave();
    if (terminal) {
        if (_state || !quicksave || terminal->_fingerprint != content.sha256() ||
            terminal->obituary().demo || terminal->obituary().warez)
            throw std::logic_error("Recovery requires a quicksave and the current retired agent report");
        opening._state->generation = terminal->generation();
    } else if (quicksave) {
        if (!_state || !_state->bootComplete || _state->obituary || !usesGameplay(content) ||
            _state->profile.registration != opening._state->profile.registration ||
            _state->profile.gateway != opening._state->profile.gateway)
            throw std::logic_error("Quickload requires the current agent");
        opening._state->generation = _state->generation;
    }
    opening._state->validate(content);
    SessionOpenResult result{opening._origin, false, {}};
    if (opening._origin == SessionOrigin::Restored) {
        result.recovered = opening._storage.verifyCurrent(opening._state->profile, content, *opening._stored);
        if (terminal)
            opening._storage.verifyCurrent(opening._state->profile, content, terminal->_stored);
        checkOpeningCancellation(cancellation);
    } else {
        checkOpeningCancellation(cancellation);
        result.cleanup = opening._storage.save(*opening._state, content).cleanup;
    }
    // State allocation and destination preparation precede storage. Ownership
    // transfer cannot fail after a successful first save.
    interruptMissionContact();
    if (_tasks) _tasks->cancel();
    if (_security) {
        _security->logTraceRetirement(opening._origin == SessionOrigin::Restored ? "restore" : "session-replaced",
                                      _state ? _state->date : 0);
        _security->cancel();
    }
    _security = std::move(opening._security);
    _state = std::move(opening._state);
    _revelationReleases = 0;
    _gameplayFingerprint = std::move(opening._gameplayFingerprint);
    _clock = std::move(opening._clock);
    _autosave = std::move(opening._autosave);
    _linkPolicy = std::move(opening._linkPolicy);
    _tasks = std::move(opening._tasks);
    _remoteAccess.reset();
    _authentication = std::move(opening._authentication);
    _market = std::move(opening._market);
    _board = std::move(opening._board);
    _accessEpoch = 0;
    resetLanTraversal();
    _lanPursuit = {};
    _taskObservation = {};
    ++_revision;
    HE_DEBUG(1, Debug::Component::Mission, "Mission state published assigned=%zu offers=%zu",
             _state->missions.size(), _state->missionBoard ? _state->missionBoard->offers.size() : std::size_t{0});
    HE_DEBUG(1, Debug::Component::World, "Session published origin=%u hosts=%zu missions=%zu messages=%zu speed=%u",
             static_cast<unsigned>(result.origin), _state->hosts.size(), _state->missions.size(), _state->messages.size(), _state->speed);
    return result;
}
void GameSession::updateClock(std::uint32_t now) {
    if (_state && !_state->obituary && _state->bootComplete && _clock) _clock->update(*_state, now);
}
SessionConnectionChange GameSession::prepareBankConnection(const FinancialAccountReference &account,
                                                           const ContentSet &content) {
    if (!_state || _state->connected || _state->route.size() != 1 || !_state->financial ||
        !_state->financial->playerAccounts ||
        std::ranges::find(*_state->financial->playerAccounts, account) ==
            _state->financial->playerAccounts->end() ||
        _accessEpoch >= UINT64_MAX - 1 || !_authentication || !_authentication->checkActive())
        throw std::logic_error("Bank dial completion requires a reset route and a known Player account");
    auto route = _state->route;
    route.push_back(account.bank);
    auto change = prepareConnection(std::move(route), true, content);
    if (!change.connected())
        return change;
    const auto *candidate = change.state();
    const auto *computer = candidate ? candidate->findComputer(account.bank) : nullptr;
    const auto *record =
        computer ? computer->records.first("Account Number", std::to_string(account.number)) : nullptr;
    const auto *name = record ? record->field("Name") : nullptr;
    const auto *security = record ? record->field("Security") : nullptr;
    if (!name || name->empty() || name->size() > 127 || !security ||
        !_authentication->matchesWorld(candidate->companyWorld, candidate->initializedWorld,
                                       candidate->criminal))
        throw std::runtime_error("Bank dial identity is unavailable");
    std::int32_t level = -1;
    const auto parsed = std::from_chars(security->data(), security->data() + security->size(), level);
    if (parsed.ec != std::errc{} || parsed.ptr != security->data() + security->size() || level < 0)
        throw std::runtime_error("Bank dial security is invalid");
    BankConnectionIdentity identity{{*name, level}};
    identity.readAccount =
        _authentication->permits(account.bank, identity.principal, RemoteOperation::ReadBankAccount);
    identity.manageAccount =
        _authentication->permits(account.bank, identity.principal, RemoteOperation::ManageBankAccount);
    identity.readStatement =
        _authentication->permits(account.bank, identity.principal, RemoteOperation::ReadBankStatement);
    if (!_authentication->checkActive())
        throw std::runtime_error("Bank dial authority is inactive");
    change._bank.emplace(SessionConnectionChange::BankLogin{
        std::move(identity), candidate->profile.registration, candidate->route});
    return change;
}
void GameSession::commitConnection(SessionConnectionChange &change) {
    if (!_state || !_state->bootComplete || change._owner != this || change._revision != _revision ||
        change._epoch != _accessEpoch || change._before != _state->route ||
        change._connectedBefore != _state->connected ||
        _accessEpoch == std::numeric_limits<std::uint64_t>::max() ||
        (_security && _security->_epoch == UINT64_MAX))
        throw std::logic_error("Connection preparation is stale or consumed");
    for (const auto &address : change._after)
        if (!_state->findHost(address))
            throw std::logic_error("Connection host changed before publication");
    if (change._bank &&
        (_accessEpoch >= UINT64_MAX - 1 || !_authentication || !_authentication->checkActive() ||
         !_authentication->matchesWorld(_state->companyWorld, _state->initializedWorld, _state->criminal)))
        throw std::logic_error("Bank connection authority changed before publication");
    if (change._security)
        commitSecurity(*change._security);
    else if (_security) {
        _security->logTraceRetirement("connection-replaced", _state->date);
        _security->connectionChanged();
    }
    if (change._connectedBefore)
        endSecurityBypasses(change._connectedAfter ? BypassConnectionEvent::Replaced : BypassConnectionEvent::Disconnected);
    if (change._security && !change._connectedAfter)
        _security->connectionChanged();
    _state->route.swap(change._after);
    _state->connected = change._connectedAfter;
    change._owner = nullptr;
    revokeAuthentication();
    resetLanTraversal();
    if (_state->connected) _lanPursuit = {};
    _lanConnectionEpoch = connectedLan() ? _accessEpoch : 0;
    if (const auto *entry = lanEntryNode(); entry && entry->visibility < 2) {
        const auto address = _state->computerAddressAt(_state->route.back());
        auto &computer = *std::ranges::find(_state->companyWorld->computers, address, &SessionComputer::address);
        computer.lanTopology->find(entry->id)->visibility = 2;
    }
    if (change._bank) {
        auto &login = *change._bank;
        auto accepted = SessionAuthentication(this, _revision, _accessEpoch, std::move(login.registration),
                                              std::move(login.route), std::move(login.identity.principal));
        publishAuthentication(accepted);
    }
    HE_DEBUG(1, Debug::Component::Connections, "Route committed connected=%u hops=%zu target=%s",
             static_cast<unsigned>(_state->connected), _state->route.size(),
             _state->route.empty() ? "none" : _state->route.back().c_str());
}
const LanTopology *GameSession::connectedLan() const noexcept {
    if (!_state || !_state->connected || _state->route.size() < 2 || _state->obituary) return nullptr;
    const auto *computer = _state->computerAt(_state->route.back());
    return computer && computer->layout == ComputerLayout::LanRouter && computer->lanTopology
        ? &*computer->lanTopology : nullptr;
}
std::optional<std::uint64_t> GameSession::lanConnectionEpoch() const noexcept {
    if (!_lanConnectionEpoch || !connectedLan()) return {};
    return _lanConnectionEpoch;
}
const LanNode *GameSession::lanEntryNode() const noexcept {
    const auto *lan = connectedLan();
    if (!_lanConnectionEpoch || !lan) return nullptr;
    const auto *endpoint = _state->findHost(_state->route.back());
    return endpoint && endpoint->lanDialUp ? lan->find(endpoint->lanDialUp->node) : &lan->entry();
}
const LanNode *GameSession::currentLanNode() const noexcept {
    if (!_lanNode) return lanEntryNode();
    const auto *lan = connectedLan();
    return lan && _lanConnectionEpoch ? lan->find(*_lanNode) : nullptr;
}
bool GameSession::retainsLanPage(std::uint32_t node) const noexcept {
    const auto *active = currentLanNode();
    return active && active->kind == LanNodeKind::FileServer && _lanRetainedPage == node;
}
const LanNode *GameSession::lanPageNode() const noexcept {
    const auto *node = currentLanNode();
    if (node && node->kind == LanNodeKind::FileServer && _lanRetainedPage)
        return connectedLan()->find(*_lanRetainedPage);
    return node;
}
const LanNode *GameSession::lanAuthenticationPage() const noexcept {
    const auto *node = lanPageNode();
    return node && node->authentication ? node : nullptr;
}
const LanNode *GameSession::lanMainServerPage() const noexcept {
    const auto *node = lanPageNode();
    return node && node->kind == LanNodeKind::MainServer ? node : nullptr;
}
const LanNode *GameSession::lanPasswordPage() const noexcept {
    const auto *node = lanPageNode();
    return node && node->passwordChallenge ? node : nullptr;
}
const LanNode *GameSession::lanLogServerPage() const noexcept {
    const auto *node = lanPasswordPage();
    return node && node->kind == LanNodeKind::LogServer ? node : nullptr;
}
bool GameSession::beginLanLogServerPassword() noexcept {
    if (_remoteAccess || _lanPasswordPending || !lanLogServerPage()) return false;
    _lanPasswordPending = true;
    return true;
}
const LanNode *GameSession::lanPasswordNode() const noexcept {
    return _lanPasswordPending ? lanPasswordPage() : nullptr;
}
bool GameSession::usesScopedChallengePassword() const {
    if (!_state || !_state->connected || _state->route.size() < 2) return false;
    const auto *computer = _state->computerAt(_state->route.back());
    return computer && (lanMainServerPage() || lanAuthenticationPage() ||
                        hasBankAdministration(*_state, computer->address));
}
const SessionPasswordChallenge *GameSession::passwordScreenChallenge() const {
    if (!_state || !_state->connected || _state->route.size() < 2) return nullptr;
    if (const auto *node = lanPasswordNode()) return &*node->passwordChallenge;
    if (const auto *node = lanAuthenticationPage()) return &node->authentication->password;
    if (const auto *node = lanMainServerPage(); node && node->mainServerSecurity)
        return &node->mainServerSecurity->password;
    const auto *computer = _state->computerAt(_state->route.back());
    return computer && computer->passwordChallenge ? &*computer->passwordChallenge : nullptr;
}
std::string_view GameSession::passwordScreenKey() const {
    if (!_state || !_state->connected || _state->route.size() < 2) return {};
    if (lanAuthenticationPage()) return _state->route.back();
    if (const auto *node = lanPasswordNode()) {
        if (node->kind == LanNodeKind::Modem) return lanModemPasswordKey(*_state, node->id);
        return _state->route.back();
    }
    return _state->computerAddressAt(_state->route.back());
}
std::string_view GameSession::lanModemPasswordKey(const SessionState &snapshot, std::uint32_t node) {
    const auto computer = snapshot.computerAddressAt(snapshot.route.back());
    const auto entry = std::ranges::find_if(snapshot.hosts, [&](const auto &host) {
        return host.lanDialUp && host.lanDialUp->computer == computer && host.lanDialUp->node == node;
    });
    if (entry == snapshot.hosts.end()) throw std::logic_error("Modem has no captured dial-up address");
    return entry->address;
}
std::optional<std::uint32_t> GameSession::passwordScreenNodeScope() const noexcept {
    const auto *node = lanMainServerPage();
    return node && node->mainServerSecurity ? std::optional(node->id) : std::nullopt;
}
bool GameSession::atLanMainServer() const noexcept {
    const auto *node = currentLanNode();
    return node && node->kind == LanNodeKind::MainServer;
}
bool GameSession::atLanLogServer() const noexcept {
    const auto *node = currentLanNode();
    return node && node->kind == LanNodeKind::LogServer;
}
bool GameSession::atLanAuthentication() const noexcept {
    const auto *node = currentLanNode();
    return node && node->authentication.has_value();
}
const std::vector<SessionSecurityChallenge> *GameSession::highSecurityRequirements(const SessionState &snapshot) const {
    if (snapshot.route.empty()) return nullptr;
    const auto *computer = snapshot.computerAt(snapshot.route.back());
    if (!computer) return nullptr;
    const auto *current = lanPageNode();
    if (current && _state->route == snapshot.route) {
        const auto *node = computer->lanTopology ? computer->lanTopology->find(current->id) : nullptr;
        if (current->authentication)
            return node && node->authentication ? &node->authentication->requirements : nullptr;
        if (current->mainServerSecurity)
            return node && node->mainServerSecurity ? &node->mainServerSecurity->requirements : nullptr;
    }
    return computer->highSecurity ? &*computer->highSecurity : nullptr;
}
void GameSession::setHighSecurityRequirements(SessionState &snapshot, std::vector<SessionSecurityChallenge> requirements) const {
    auto &computer = *std::ranges::find(snapshot.companyWorld->computers, snapshot.computerAddressAt(snapshot.route.back()),
                                       &SessionComputer::address);
    const auto *current = lanPageNode();
    if (current && computer.lanTopology) {
        auto *node = computer.lanTopology->find(current->id);
        if (node && node->authentication) {
            node->authentication->requirements = std::move(requirements);
            return;
        }
        if (node && node->mainServerSecurity) {
            node->mainServerSecurity->requirements = std::move(requirements);
            return;
        }
    }
    computer.highSecurity = std::move(requirements);
}
std::optional<std::int32_t> GameSession::cypherDifficulty() const {
    if (!_state || _state->route.empty()) return {};
    if (const auto *node = lanAuthenticationPage()) return node->authentication->cypherDifficulty;
    const auto *computer = _state->computerAt(_state->route.back());
    return computer ? computer->cypherDifficulty : std::nullopt;
}
void GameSession::resetLanTraversal() noexcept {
    _lanConnectionEpoch = 0;
    _lanNode.reset();
    _lanRetainedPage.reset();
    _lanSpoof.reset();
    _lanPasswordPending = false;
    _lanRadioRetained = false;
    _lanPath.clear();
    _lanPursuit.hudHighlighted = false;
}
std::span<const std::uint32_t> GameSession::lanPath() const {
    const auto *entry = lanEntryNode();
    if (!entry) return {};
    if (!_lanPath.empty()) return _lanPath;
    return {&entry->id, 1};
}
bool GameSession::matchesLanSubnet(const LanNode &node) const {
    return _lanSpoof && std::ranges::find(node.validSubnets, *_lanSpoof) != node.validSubnets.end();
}
bool GameSession::lanSubnetAllowed(const LanNode &node) const {
    return node.validSubnets.empty() || matchesLanSubnet(node);
}
bool GameSession::validLanPath(const LanTopology &lan, std::span<const std::uint32_t> path) const {
    const auto *entry = lanEntryNode();
    if (!entry || path.empty() || path.front() != entry->id) return false;
    const auto retained = static_cast<std::size_t>(std::ranges::mismatch(path, _lanPath).in1 - path.begin());
    std::unique_ptr<BehaviorInstance> hopRule;
    for (std::size_t i = 1; i < path.size(); ++i) {
        const auto *node = lan.find(path[i]);
        if (!node || node->visibility != 2) return false;
        const auto prior = path.first(i);
        const bool newStep = i >= retained;
        if (newStep && std::ranges::find(prior, node->id) != prior.end()) return false;
        // Only a retained radio hop can revisit a node or reach it without a wire.
        if ((newStep || node->kind != LanNodeKind::RadioReceiver) &&
            std::ranges::none_of(lan.links, [&](const LanLink &link) {
                return link.visibility == 3 &&
                    ((link.from == path[i - 1] && link.to == node->id) ||
                     (link.to == path[i - 1] && link.from == node->id));
            })) return false;
        if (!newStep) continue;
        if (!hopRule) {
            constexpr auto target = "hacker-elite:world.lan-hop";
            const auto &content = *_security->_content;
            const auto selected = content.behavior(target);
            const auto &exports = selected.declaration.exports;
            const auto allow = exports.find("allow");
            using enum ScriptKind;
            if (!selected.requirements.contains("lan-hop-v1") || selected.declaration.stateSchema ||
                exports.size() != 1 || allow == exports.end() || allow->second.result != Boolean ||
                allow->second.arguments != std::vector{Boolean, Boolean, Boolean})
                throw std::runtime_error("LAN hop rule requires stateless allow(boolean, boolean, boolean) -> boolean");
            hopRule = content.activate(target, {}, _security->_cancellation);
        }
        const std::array<ScriptValue, 3> facts{lan.isLocked(*node), !node->validSubnets.empty(), matchesLanSubnet(*node)};
        if (!std::get<bool>(hopRule->invoke("allow", facts))) return false;
    }
    return true;
}
bool GameSession::stageLanPath(std::span<const std::uint32_t> path) {
    return _state && stageLanPath(path, *_state, [] {});
}
bool GameSession::stageLanPath(std::span<const std::uint32_t> path, const SessionState &snapshot,
                              const std::function<void()> &publish) {
    if (!connectedLan() || !_security || !_lanConnectionEpoch || !snapshot.connected ||
        snapshot.obituary || snapshot.route != _state->route) return false;

    const auto *computer = snapshot.computerAt(snapshot.route.back());
    if (!computer || computer->layout != ComputerLayout::LanRouter || !computer->lanTopology ||
        !validLanPath(*computer->lanTopology, path)) return false;

    if (std::ranges::equal(_lanPath, path)) {
        publish();
    } else {
        std::vector<std::uint32_t> next(path.begin(), path.end());
        publish();
        _lanPath.swap(next);
    }
    return true;
}
std::optional<GameSession::LanArrival> GameSession::enterLanNode(std::span<const std::uint32_t> path,
                                                               const LanArrivalPreparation &prepare) {
    const auto *lan = connectedLan();
    const auto *current = currentLanNode();
    if (!lan || !current || !_security || !_lanConnectionEpoch || path.empty() ||
        path.back() == current->id || _accessEpoch == UINT64_MAX || !validLanPath(*lan, path))
        return std::nullopt;
    const auto &destination = *lan->find(path.back());

    constexpr auto target = "hacker-elite:world.lan-arrival";
    const auto &content = *_security->_content;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto select = exports.find("select");
    using enum ScriptKind;
    if (!selected.requirements.contains("lan-arrival-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || select == exports.end() || select->second.result != String ||
        select->second.arguments != std::vector{String, String, Boolean})
        throw std::runtime_error("LAN arrival rule requires stateless select(string, string, boolean) -> string");

    const bool challenge = destination.passwordChallenge.has_value();
    const bool requiresAdmission = challenge && destination.kind != LanNodeKind::LogServer;
    const std::array<ScriptValue, 3> facts{lanNodeScriptKind(current->kind), lanNodeScriptKind(destination.kind),
                                          challenge};
    auto rule = content.activate(target, {}, _security->_cancellation);
    const auto choice = std::get<std::string>(rule->invoke("select", facts));

    std::optional<LanArrival> arrival;
    if (destination.kind == LanNodeKind::FileServer) {
        if (choice == "retain") arrival = LanArrival::Retain;
    } else if (choice == "status" && !requiresAdmission) {
        arrival = LanArrival::Status;
    } else if (choice == "pending" && requiresAdmission) {
        arrival = LanArrival::Pending;
    } else if (choice == "password" && requiresAdmission && destination.kind == LanNodeKind::Modem) {
        arrival = LanArrival::Password;
    }
    if (!arrival) throw std::runtime_error("Invalid LAN arrival decision");

    if (!publishLanArrival({path.begin(), path.end()}, destination, *arrival, prepare)) return std::nullopt;
    return arrival;
}
bool GameSession::publishLanArrival(std::vector<std::uint32_t> next, const LanNode &destination, LanArrival arrival,
                                   const LanArrivalPreparation &prepare, LanNode *receiver) {
    const auto &current = *currentLanNode();
    const bool retain = arrival == LanArrival::Retain;
    const bool showingRadio = _lanRadioRetained || current.kind == LanNodeKind::RadioTransmitter;
    const auto page = _lanRetainedPage.value_or(current.id);
    const auto node = destination.id;
    const auto revision = _revision;
    const auto access = _accessEpoch;
    const auto staged = lanPath();
    const std::vector previous(staged.begin(), staged.end());
    bool published = false;
    const auto publish = [&] {
        if (published || _revision != revision || _accessEpoch != access || !std::ranges::equal(lanPath(), previous))
            throw std::logic_error("LAN arrival became stale");
        if (receiver) {
            const auto *lan = connectedLan();
            if (!lan || lan->find(node) != receiver) throw std::logic_error("LAN receiver became stale");
            receiver->visibility = 2;
        }
        _lanPath.swap(next);
        _lanNode = node;
        _lanRetainedPage = retain ? std::optional(page) : std::nullopt;
        if (!retain) _lanPasswordPending = arrival == LanArrival::Pending || arrival == LanArrival::Password;
        _lanRadioRetained = retain && showingRadio;
        revokeAuthentication();
        published = true;
    };
    if (prepare) prepare(arrival, destination, publish);
    else publish();
    return published;
}
bool GameSession::resetLanPath() {
    const auto *entry = lanEntryNode();
    if (!entry || _accessEpoch == UINT64_MAX) return false;
    _lanNode.reset();
    _lanRetainedPage.reset();
    _lanSpoof.reset();
    _lanPath.clear();
    _lanPursuit = {};
    _lanPasswordPending = entry->passwordChallenge.has_value();
    _lanRadioRetained = false;
    revokeAuthentication();
    return true;
}
void GameSession::adjustLanRadioFrequency(int step) {
    _lanRadioFrequency = std::clamp(_lanRadioFrequency + std::clamp(step, -10, 10),
                                   lanRadioMinFrequency, lanRadioMaxFrequency);
}
bool GameSession::connectLanRadio(const ContentSet &content, const LanArrivalPreparation &prepare) {
    const auto *source = currentLanNode();
    if (!source || (!_lanRadioRetained && source->kind != LanNodeKind::RadioTransmitter) ||
        _accessEpoch == UINT64_MAX) return false;
    const auto &nodes = connectedLan()->nodes;
    constexpr auto target = "hacker-elite:world.lan-radio";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto entry = exports.find("select_receiver");
    if (!selected.requirements.contains("lan-radio-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || entry == exports.end() ||
        entry->second.arguments != std::vector{ScriptKind::Integer, ScriptKind::Integer} ||
        entry->second.result != ScriptKind::Integer)
        throw std::logic_error("Invalid LAN radio rule");

    bool invoking = false;
    auto rule = content.activate(target, {
        {"receiver_frequency", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                const auto ordinal = std::get<std::int64_t>(args[0]);
                if (!invoking || ordinal < 0 || std::uint64_t(ordinal) >= nodes.size())
                    throw std::logic_error("Unknown LAN radio node ordinal");
                return std::int64_t(nodes[ordinal].receiverFrequency.value_or(-1));
            }}
    });
    const std::array<ScriptValue, 2> args{std::int64_t(_lanRadioFrequency), std::int64_t(nodes.size())};
    invoking = true;
    const auto ordinal = std::get<std::int64_t>(rule->invoke("select_receiver", args));
    if (ordinal == -1) return false;
    if (ordinal < 0 || std::uint64_t(ordinal) >= nodes.size() ||
        nodes[ordinal].kind != LanNodeKind::RadioReceiver || !nodes[ordinal].receiverFrequency)
        throw std::logic_error("LAN radio rule selected an invalid receiver");

    const auto id = nodes[ordinal].id;
    const auto path = lanPath();
    std::vector<std::uint32_t> next(path.begin(), path.end());
    next.push_back(id);
    const auto address = _state->computerAddressAt(_state->route.back());
    auto &computer = *std::ranges::find(_state->companyWorld->computers, address, &SessionComputer::address);
    auto *receiver = computer.lanTopology->find(id);
    return publishLanArrival(std::move(next), *receiver, LanArrival::Status, prepare, receiver);
}
void GameSession::revokeAuthentication() noexcept {
    interruptMissionContact();
    if (_remoteAccess) HE_DEBUG(2, Debug::Component::Connections, "Remote authentication revoked");
    _remoteAccess.reset();
    if (_accessEpoch != std::numeric_limits<std::uint64_t>::max()) ++_accessEpoch;
}
bool GameSession::currentAuthentication(const SessionAuthentication &value) const {
    if (value._voiceSource) {
        const auto source = value._voiceSource->lock();
        if (!source || !source->active() || !source->belongsTo(*this) ||
            source->challenge() != SecurityChallengeKind::Voice) return false;
    }
    if (value._passwordSource) {
        const auto source = value._passwordSource->lock();
        if (!source || !source->active() || !source->belongsTo(*this) ||
            source->challenge() != SecurityChallengeKind::Password) return false;
    }
    return _state && _authentication && _authentication->matchesWorld(_state->companyWorld, _state->initializedWorld, _state->criminal) &&
        _state->bootComplete && _state->connected && _state->route.size() >= 2 &&
        _state->findHost(_state->route.back()) && value._owner == this && value._revision == _revision &&
        value._epoch == _accessEpoch && value._route == _state->route && value._registration == _state->profile.registration &&
        currentCypherAuthentication(value);
}
std::optional<SessionAuthentication> GameSession::prepareAuthentication(std::string_view name, std::string_view code,
        std::shared_ptr<HighSecurityPresentation> passwordChild) {
    if (!_state || !_state->bootComplete || !_state->connected || _state->route.size() < 2 ||
        !_state->findHost(_state->route.back()) || !_authentication || !_authentication->matchesWorld(_state->companyWorld, _state->initializedWorld, _state->criminal) ||
        _accessEpoch == std::numeric_limits<std::uint64_t>::max())
        throw std::logic_error("Authentication requires a live remote connection");
    const auto revision = _revision, epoch = _accessEpoch;
    if (const auto *computer = _state->computerAt(_state->route.back());
        computer && computer->layout == ComputerLayout::LanRouter)
        throw std::logic_error("LAN main servers use a separate PasswordScreen challenge");
    const bool configured = highSecurityRequired();
    const auto role = _state->initializedWorld ? _state->initializedWorld->role(_state->route.back()) : std::nullopt;
    const bool customer = _state->findFinancialBank(_state->route.back()) || role == InitializedComputerRole::PlayerBank;
    const bool high = bool(passwordChild);
    if (high) {
        const auto *computer = _state->computerAt(_state->route.back());
        if (!passwordChild->active() || !passwordChild->belongsTo(*this) ||
            passwordChild->challenge() != SecurityChallengeKind::Password ||
            !configured || customer || usesScopedChallengePassword() || !computer || !computer->highSecurity ||
            std::ranges::none_of(*computer->highSecurity,
                [](const auto &value) { return value.kind == SecurityChallengeKind::Password; }))
            throw std::logic_error("Password authentication requires its current account challenge page");
    } else if (configured && !customer)
        throw std::logic_error("Protected account authentication requires its child page");
    auto registration = _state->profile.registration;
    auto route = _state->route;
    std::optional<RemotePrincipal> result;
    try {
        result = _authentication->authenticate(route.back(), name, code, registration.name, registration.password);
    } catch (...) {
        if (!_authentication->checkActive()) revokeAuthentication();
        throw;
    }
    if (!result) {
        HE_DEBUG(2, Debug::Component::Connections, "Authentication rejected target=%s", route.back().c_str());
        return {};
    }
    auto security =
        std::make_unique<SessionSecurityChange>(prepareSecurity(SecurityEvent::Login, *_state, result->name,
            SecurityPreparation::SecurityOnly, result->security));
    auto accepted =
        SessionAuthentication(this, revision, epoch, std::move(registration), std::move(route), std::move(*result));
    accepted._security = std::move(security);
    accepted._access = high ? SessionAuthentication::Access::PasswordChild : SessionAuthentication::Access::Full;
    if (high) accepted._passwordSource = passwordChild;
    if (!currentAuthentication(accepted)) throw std::runtime_error("Account authentication became stale");
    return accepted;
}
void GameSession::commitAuthentication(SessionAuthentication &value) {
    if (!currentAuthentication(value) || !_authentication || !_authentication->checkActive() ||
        _accessEpoch == std::numeric_limits<std::uint64_t>::max())
        throw std::logic_error("Authentication preparation is stale, consumed or inactive");
    if (value._security) commitSecurity(*value._security);
    if (value._access == SessionAuthentication::Access::LanNode || value._access == SessionAuthentication::Access::LanLogs)
        _lanPasswordPending = false;
    publishAuthentication(value);
}
void GameSession::publishAuthentication(SessionAuthentication &value) noexcept {
    value._cypherTarget.reset();
    value._passwordSource.reset();
    value._voiceSource.reset();
    value._lanVoiceNode.reset();
    _remoteAccess.emplace(std::move(value));
    _remoteAccess->_epoch = ++_accessEpoch;
    HE_DEBUG(1, Debug::Component::Connections, "Authentication committed target=%s access=%s",
             _state->route.back().c_str(), _remoteAccess->_access == SessionAuthentication::Access::Full ? "full" :
                _remoteAccess->_access == SessionAuthentication::Access::BankAdministration?"bank-administration":"child");
}
const RemotePrincipal *GameSession::remoteIdentity() {
    if (!_state || _state->obituary || !_remoteAccess) return nullptr;
    if (!currentAuthentication(*_remoteAccess) || !_authentication || !_authentication->checkActive()) {
        revokeAuthentication();
        return nullptr;
    }
    return &_remoteAccess->_principal;
}
const RemotePrincipal *GameSession::remotePrincipal() {
    const auto *identity = remoteIdentity();
    return identity && (_remoteAccess->_access == SessionAuthentication::Access::Full ||
        _remoteAccess->_access == SessionAuthentication::Access::BankAdministration ||
        _remoteAccess->_access == SessionAuthentication::Access::LanLogs) ? identity : nullptr;
}
bool GameSession::permitsRemote(RemoteOperation operation) {
    (void)remoteOperationName(operation);
    return remotePrincipal() && permitsRemote(*_remoteAccess, operation);
}
SessionRankings GameSession::prepareRankings() {
    if (!_state || !_state->bootComplete || !_security || !usesGameplay(*_security->_content))
        throw std::logic_error("Rankings require a live session");
    const auto *principal = remotePrincipal();
    if (!principal || !permitsRemote(*_remoteAccess, RemoteOperation::ReadRankings))
        throw std::logic_error("Rankings require the current authenticated menu");
    SessionRankings rankings(this, _revision, _accessEpoch, *principal, _state->route, _state->randomSeed);
    rankings._standings = prepareAgentRankings(*_security->_content, *_state);
    return rankings;
}
void GameSession::commitRankings(SessionRankings &rankings) {
    if (rankings._owner != this || !_state || !_state->bootComplete || rankings._revision != _revision ||
        rankings._epoch != _accessEpoch || rankings._route != _state->route || rankings._seed != _state->randomSeed)
        throw std::logic_error("Rankings changed before publication");
    const auto *principal = remotePrincipal();
    if (!principal || *principal != rankings._principal || !permitsRemote(*_remoteAccess, RemoteOperation::ReadRankings))
        throw std::logic_error("Rankings changed before publication");
    _state->randomSeed = rankings._standings.random;
    rankings._owner = nullptr;
}
bool GameSession::permitsRemote(const SessionAuthentication &authentication, RemoteOperation operation) {
    (void)remoteOperationName(operation);
    if (!currentAuthentication(authentication) || !_authentication || !_authentication->checkActive())
        throw std::logic_error("Permission preview requires a current authentication preparation");
    std::optional<LanNodeKind> lanSite;
    if (authentication._access == SessionAuthentication::Access::LanLogs) {
        if (operation != RemoteOperation::ReadLogs || !lanLogServerPage()) return false;
        lanSite = LanNodeKind::LogServer;
    } else {
        if (authentication._access != SessionAuthentication::Access::Full &&
            authentication._access != SessionAuthentication::Access::BankAdministration) return false;
        if (connectedLan()) {
            if (!lanMainServerPage()) return false;
            lanSite = LanNodeKind::MainServer;
        }
    }
    if(bankAdministrationOperation(*_state,operation) && authentication._access!=SessionAuthentication::Access::BankAdministration)
        return false;
    try {
        return _authentication->permits(_state->computerAddressAt(authentication._route.back()),
                                        authentication._principal, operation, lanSite);
    } catch (...) {
        if (!_authentication->checkActive()) revokeAuthentication();
        throw;
    }
}
RetainedLanMenuChoice::RetainedLanMenuChoice(const GameSession &session, RemoteOperation operation,
                                            std::uint32_t owner, std::uint64_t connection)
    : _session(&session), _operation(operation), _owner(owner), _connection(connection),
      _revision(session.revision()), _access(session.remoteAccessEpoch()) {}

bool GameSession::permitsRetainedLanEntry(const RetainedLanMenuChoice &choice, RemoteOperation operation) {
    return choice._session == this && choice._operation == operation && choice._revision == _revision &&
        choice._access == _accessEpoch && lanConnectionEpoch() == choice._connection &&
        retainsLanPage(choice._owner) && lanMainServerPage() && !remoteIdentity();
}

std::optional<RemoteComputerLogs> GameSession::remoteComputerLogs(const SessionAuthentication *pending,
                                                                 const RetainedLanMenuChoice *choice) {
    if (!_state || !_state->connected || _state->route.size() < 2) return {};
    if (choice ? pending || !permitsRetainedLanEntry(*choice, RemoteOperation::ReadLogs) :
        pending ? !permitsRemote(*pending, RemoteOperation::ReadLogs) : !permitsRemote(RemoteOperation::ReadLogs)) return {};
    const auto &snapshot = pending && pending->_security ? pending->_security->state() : *_state;
    const auto *computer = snapshot.computerAt(snapshot.route.back());
    if (!computer || !computer->logs) return {};
    return RemoteComputerLogs{computer->address, computer->name, *computer->logs};
}
std::optional<RemoteBankAccount> GameSession::remoteBankAccount() {
    return readRemoteBankAccount(RemoteOperation::ReadBankAccount);
}
std::optional<RemoteBankAccount> GameSession::readRemoteBankAccount(RemoteOperation operation) {
    if (!permitsRemote(operation)) return {};
    const auto &address = _state->route.back();
    const auto *computer = _state->findComputer(address);
    if (!computer || !_state->findFinancialBank(address)) return {};
    auto name = _remoteAccess->_principal.name;
    std::replace(name.begin(), name.end(), ';', '.');
    const auto *record = computer->records.first("Name", name);
    const auto *key = record ? record->field("Account Number") : nullptr;
    if (!key) return {};
    std::int32_t number;
    const auto parsed = std::from_chars(key->data(), key->data() + key->size(), number);
    if (parsed.ec != std::errc{} || parsed.ptr != key->data() + key->size() || *key != std::to_string(number))
        return {};
    const FinancialAccountReference reference{address, number};
    const auto account = _state->financialAccount(reference);
    if (!account) return {};
    return RemoteBankAccount{reference, std::string(account->owner), computer->company, account->balance, account->loan};
}
std::optional<RemoteBankStatement> GameSession::remoteBankStatement() {
    const auto account = readRemoteBankAccount(RemoteOperation::ReadBankStatement);
    if (!account) return {};
    const auto *bank = _state->findFinancialBank(account->reference.bank);
    const auto *entry = bank->find(account->reference.number);
    if (const auto *owned = std::get_if<OwnedFinancialAccount>(&entry->value))
        return RemoteBankStatement{account->reference, account->company, owned->logs};
    if (const auto *player = std::get_if<PlayerFinancialAccount>(&entry->value))
        return RemoteBankStatement{account->reference, account->company, player->logs};
    return RemoteBankStatement{account->reference, account->company, _state->account.logs};
}
TaskHandle GameSession::startTutorial(const ContentSet &content, std::string locale) {
    if (!_state || !_state->bootComplete || !_tasks)
        throw std::logic_error("Tutorial requires an active booted session");
    if (!_tasks->active()) throw std::runtime_error("Task registry is inactive");
    return _tasks->add("Tutorial", 1.0f, std::make_unique<TutorialTask>(content, *this, std::move(locale), _taskObservation));
}
RevelationReleaseBatch GameSession::dispatchRevelationReleases(const ContentSet &content, const TaskClock &clock) {
    RevelationReleaseBatch batch;
    if (!_revelationReleases || !_state || !_state->bootComplete)
        return batch;

    auto pending = std::exchange(_revelationReleases, 0);
    const auto revision = _revision;
    const bool terminal = bool(_state->obituary);
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:tasks.revelation-dispatch";
    try {
        const auto selected = content.behavior(target);
        if (!selected.requirements.contains("revelation-dispatch-v1") || selected.declaration.stateSchema ||
            !usesGameplay(content))
            throw std::runtime_error("Invalid Revelation dispatch contract");

        const auto dispatcher = content.activate(target, {
            {"start_next", {}, Boolean, [&](auto) -> ScriptValue {
                if (!pending || terminal || _revision != revision)
                    throw std::logic_error("No authorized Revelation release");
                --pending;
                try {
                    startRevelationRelease(content, clock());
                    ++batch.launched;
                    return true;
                } catch (const std::exception &error) {
                    batch.launchError = error.what();
                    pending = 0;
                    return false;
                }
            }},
        });
        const std::array<ScriptValue, 2> args{std::int64_t(pending), terminal};
        (void)std::get<std::monostate>(dispatcher->invoke("dispatch", args));
        if (pending && !terminal)
            throw std::runtime_error("Incomplete Revelation release dispatch");
    } catch (const std::exception &) {
        batch.dispatchFailed = true;
    }
    return batch;
}
void GameSession::startRevelationRelease(const ContentSet &content, std::uint32_t now) {
    if (!_state || !_state->bootComplete || _state->obituary || !_tasks || !usesGameplay(content))
        throw std::logic_error("Revelation release requires an active session with matching gameplay content");

    using enum ScriptKind;
    constexpr auto target = "hacker-elite:tasks.revelation-launch";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto prepare = exports.find("prepare");
    if (!selected.requirements.contains("revelation-launch-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || prepare == exports.end() || prepare->second.result != Nil ||
        !prepare->second.arguments.empty())
        throw std::runtime_error("Invalid Revelation launch contract");

    struct Launch {
        std::string title;
        float version;
    };
    std::optional<Launch> launch;
    const auto rule = content.activate(target, {
        {"launch", {String, String}, Nil, [&](auto args) -> ScriptValue {
            if (launch) throw std::runtime_error("Repeated Revelation launch declaration");
            const auto &title = std::get<std::string>(args[0]);
            const auto &program = std::get<std::string>(args[1]);
            const auto version = _state->campaignProgramVersion(program);
            if (!version) throw std::runtime_error("Revelation release has no campaign version");
            launch = Launch{title, *version};
            return {};
        }},
    });
    rule->invoke("prepare", {});
    if (!launch) throw std::runtime_error("Missing Revelation launch declaration");

    _tasks->add(std::move(launch->title), launch->version, std::make_unique<RevelationReleaseTask>(content, *this, now));
}
void GameSession::requireSoftwareLaunch() {
    if (!_state || _state->obituary || !_state->bootComplete || !_tasks)
        throw std::logic_error("Software launch requires an active booted session");
    if (!_tasks->active()) throw std::runtime_error("Task registry is inactive");
}

const FileInstance *GameSession::installedSoftwareFile(InstalledSoftwareSelection selection) const {
    const auto *file = _state ? _state->gateway.files.find(selection.id) : nullptr;
    if (!file || file->data.type != 2 || file->data.title != selection.title || file->data.version != selection.version)
        return nullptr;
    return file;
}

bool GameSession::hasInstalledSoftware(InstalledSoftwareSelection selection) const {
    return installedSoftwareFile(selection) != nullptr;
}

std::optional<TaskHandle> GameSession::runInstalledSoftware(InstalledSoftwareSelection selection, const ContentSet &content,
                                                            std::string locale, const GatewayDefinitions *gateways,
                                                            const TaskClock &launchClock, Resources::Reader resources) {
    requireSoftwareLaunch();
    const auto *file = installedSoftwareFile(selection);
    if (!file)
        throw std::runtime_error("Software selection is stale");
    if (!std::isfinite(selection.version) || selection.version <= 0 || selection.version > 1000)
        return {};
    return startInstalledSoftware(file->data, content, std::move(locale), gateways, launchClock, resources);
}

std::optional<TaskHandle> GameSession::runInstalledSoftware(std::string_view title, float version,
                                                            const ContentSet &content, std::string locale,
                                                            const GatewayDefinitions *gateways,
                                                            const TaskClock &launchClock,
                                                            Resources::Reader resources) {
    requireSoftwareLaunch();
    const auto &files = _state->gateway.files.entries();
    if (!std::isfinite(version) || version <= 0 || version > 1000) return {};
    const auto found = std::ranges::find_if(files, [&](const auto &software) {
        return software && software->data.type == 2 && software->data.title == title && software->data.version == version;
    });
    if (found == files.end()) return {};
    return startInstalledSoftware((*found)->data, content, std::move(locale), gateways, launchClock, resources);
}

std::optional<TaskHandle> GameSession::startInstalledSoftware(const FileData &program, const ContentSet &content,
                                                              std::string locale, const GatewayDefinitions *gateways,
                                                              const TaskClock &launchClock, Resources::Reader resources) {
    const auto capability = selectSoftwareLaunch(content, _state->gateway, program);
    if (capability == "password-breaker")
        return addPasswordTask(content, program, false, resources);
    if (capability == "dictionary-hacker")
        return addPasswordTask(content, program, true, resources);
    if (capability == "firewall-disable")
        return addSecurityDisableTask(content, SecurityDisableKind::Firewall, program);
    if (capability == "proxy-disable")
        return addSecurityDisableTask(content, SecurityDisableKind::Proxy, program);
    using LanTool = std::pair<std::string_view, LanDiscoveryKind>;
    constexpr LanTool lanTools[] = {
        {"lan-scan", LanDiscoveryKind::Scan}, {"lan-probe", LanDiscoveryKind::Probe},
        {"lan-spoof", LanDiscoveryKind::Spoof}, {"lan-force", LanDiscoveryKind::Force},
    };
    const auto lan = std::ranges::find(lanTools, capability, &LanTool::first);
    if (lan != std::end(lanTools))
        return addLanDiscoveryTask(content, program, lan->second);
    if (capability == "tutorial")
        return _tasks->add(program.title, program.version,
                           std::make_unique<TutorialTask>(content, *this, std::move(locale), _taskObservation));
    if (capability == "decrypter") return addDecrypterTask(content, program);
    if (capability == "decypher") return addDecypherTask(content, program);
    if (capability == "log-deleter") return addLogDeleterTask(content, program);
    if (capability == "log-undeleter") return addLogUndeleterTask(content, program);
    if (capability == "log-modifier") return addLogModifierTask(content, program);
    if (capability == "revelation-release") {
        if (!content.behavior(gatewayDeviceTarget).requirements.contains("gateway-revelation-v1")) return {};
        const auto start = launchClock ? std::optional{launchClock()} : std::nullopt;
        return _tasks->add(program.title, program.version, std::make_unique<RevelationReleaseTask>(content, *this, start));
    }
    if (capability == "faith")
        return _tasks->add(program.title, program.version, std::make_unique<FaithTask>(content));
    if (capability == "motion-sensor")
        return addGatewayDeviceTask(GatewaySecurityDevice::MotionSensor, content, program);
    if (capability == "self-destruct")
        return addGatewayDeviceTask(GatewaySecurityDevice::SelfDestruct, content, program);
    if (capability == "ip-lookup")
        return addIpLookupTask(content, program.title, program.version, false);
    if (capability == "ip-probe")
        return addIpLookupTask(content, program.title, program.version, true);
    if (capability == "file-deleter")
        return addFileDeleterTask(content, program);
    if (capability == "defrag")
        return addDefragTask(content, program);
    if (capability == "file-copier" || capability == "voice-analyser") {
        GatewayDefinitions loaded;
        const auto *definitions = gateways;
        if (!definitions || definitions->entries().empty()) {
            if (!_state->gateway.snapshot) {
                if (!resources.mounted())
                    throw std::runtime_error("Software launch requires gateway definitions");
                loaded.load(resources);
            }
            definitions = &loaded;
        }
        if (capability == "file-copier")
            return addFileCopierTask(content, program, *definitions);
        return addVoiceAnalyserTask(content, program, *definitions);
    }
    if (capability == "agent-directory")
        return addAgentDirectoryTask(content, program);
    if (capability == "revelation-tracker")
        return _tasks->add(program.title, program.version, std::make_unique<RevelationTrackerTask>());
    if (capability == "trace-tracker")
        return addTraceTrackerTask(content, program);
    if (capability == "proxy-bypass")
        return addSecurityBypassTask(content, program, SecurityBypassKind::Proxy);
    if (capability == "firewall-bypass")
        return addSecurityBypassTask(content, program, SecurityBypassKind::Firewall);
    if (capability == "monitor-bypass")
        return addSecurityBypassTask(content, program, SecurityBypassKind::Monitor);
    if (capability == "unavailable" || capability == "legacy")
        return {};
    throw std::runtime_error("Unknown installed software task capability");
}
void GameSession::completeTaskStartup(TaskHandle handle, TaskHandle previous, const ContentSet &content) {
    if (!_state || !_state->bootComplete || _state->obituary || !_tasks || !_tasks->active() || !usesGameplay(content))
        throw std::logic_error("Task startup requires an active session with matching gameplay content");
    auto &tasks = *_tasks;
    const auto task = tasks.record(handle);
    if (!task)
        throw std::runtime_error("Task disappeared during presentation");

    using enum ScriptKind;
    constexpr auto target = "hacker-elite:tasks.startup";
    const auto selected = content.behavior(target);
    if (!selected.requirements.contains("task-startup-v1") || selected.declaration.stateSchema)
        throw std::runtime_error("Invalid task startup contract");

    const bool directory = task->window == TaskWindowKind::AgentDirectory;
    const std::array<ScriptValue, 3> facts{task->title, tasks.contains(previous), directory};
    bool openDirectory = false;
    const auto startup = content.activate(target, {
        {"open_directory", {}, Nil, [&](auto) -> ScriptValue {
            if (!directory || openDirectory)
                throw std::runtime_error("Unavailable or repeated task startup effect");
            openDirectory = true;
            return {};
        }},
    });
    const auto selection = std::get<std::string>(startup->invoke("prepare", facts));
    auto next = tasks.selected();
    if (selection == "select-new") next = handle;
    else if (selection == "keep-previous") next = previous;
    else if (selection != "keep-selection") throw std::runtime_error("Unknown task startup selection");

    if (next != tasks.selected()) {
        if (tasks.contains(next)) tasks.select(next);
        else tasks.deselect();
    }
    if (openDirectory)
        openAgentDirectory(handle, content);
}

bool GameSession::rollbackTaskStartup(TaskHandle handle, TaskHandle previous) {
    const auto tasks = _tasks;
    if (!tasks || !handle || handle.owner != tasks->_owner || !tasks->active())
        return false;

    tasks->remove(handle, TaskRetirement::Failed);
    if (tasks->contains(previous))
        tasks->select(previous);
    return true;
}

bool GameSession::revelationTracker(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    return entry && dynamic_cast<const RevelationTrackerTask *>(entry->task.get());
}
GameSession::CampaignTaskKind GameSession::pendingCampaignTaskKind(const Task &task) {
    if (const auto *release = dynamic_cast<const RevelationReleaseTask *>(&task); release && release->pending())
        return CampaignTaskKind::Revelation;
    if (const auto *faith = dynamic_cast<const FaithTask *>(&task); faith && faith->pending())
        return CampaignTaskKind::Faith;
    return CampaignTaskKind::None;
}
void GameSession::dispatchDeferredCampaignTasks(const CampaignTaskServices &services) {
    const auto revision = _revision;
    const auto tasks = _tasks;
    if (_failedDeferredCampaignRevision == revision || !tasks || !_state || !_state->bootComplete)
        return;

    struct Pending {
        TaskHandle handle;
        CampaignTaskKind kind;
    };
    std::vector<Pending> pending;
    for (const auto &entry : tasks->_entries) {
        const auto kind = pendingCampaignTaskKind(*entry->task);
        if (kind != CampaignTaskKind::None)
            pending.push_back({entry->record.handle, kind});
    }
    if (pending.empty() || !tasks->active())
        return;

    using enum ScriptKind;
    constexpr auto target = "hacker-elite:tasks.campaign-deferred";
    const auto &content = services.content;
    std::vector<TaskHandle> ordered;
    ordered.reserve(pending.size());
    try {
        const auto rule = content.behavior(target);
        if (!rule.requirements.contains("campaign-deferred-v1") || rule.declaration.stateSchema || !usesGameplay(content))
            throw std::runtime_error("Invalid deferred campaign task contract");

        const auto slot = [&](auto args) -> Pending & {
            const auto index = std::get<std::int64_t>(args[0]);
            if (index < 1 || std::uint64_t(index) > pending.size() || !pending[index - 1].handle)
                throw std::runtime_error("Invalid deferred campaign task slot");
            return pending[index - 1];
        };
        const auto dispatcher = content.activate(target, {
            {"kind", {Integer}, String, [&](auto args) -> ScriptValue {
                return std::string(slot(args).kind == CampaignTaskKind::Faith ? "faith" : "revelation");
            }},
            {"visit", {Integer}, Nil, [&](auto args) -> ScriptValue {
                ordered.push_back(std::exchange(slot(args).handle, {}));
                return {};
            }},
        });
        const std::array<ScriptValue, 1> args{std::int64_t(pending.size())};
        (void)std::get<std::monostate>(dispatcher->invoke("dispatch", args));
        if (ordered.size() != pending.size())
            throw std::runtime_error("Incomplete deferred campaign task order");
    } catch (const std::exception &) {
        _failedDeferredCampaignRevision = revision;
        services.present(CampaignTaskFailure{CampaignTaskStage::DeferredOrder, "Deferred campaign task dispatch failed", {}});
        return;
    }

    for (auto handle : ordered) {
        if (_revision != revision || !tasks->active())
            break;
        serviceCampaignTask(handle, services, CampaignTaskTrigger::Deferred);
    }
}
void GameSession::serviceCampaignTask(TaskHandle handle, const CampaignTaskServices &services, CampaignTaskTrigger trigger) {
    const auto result = dispatchCampaignTask(handle, services, trigger);
    if (!std::holds_alternative<std::monostate>(result))
        services.present(result);
}

CampaignTaskResult GameSession::dispatchCampaignTask(TaskHandle handle, const CampaignTaskServices &services,
                                                     CampaignTaskTrigger trigger) {
    const auto tasks = _tasks;
    const auto entry = tasks ? tasks->find(handle) : nullptr;
    if (!entry || !_state)
        return {};
    const auto kind = pendingCampaignTaskKind(*entry->task);
    if (kind == CampaignTaskKind::None || !tasks->active())
        return {};

    const auto &content = services.content;
    const bool worldPending = services.worldPending();
    const bool terminal = bool(_state->obituary);
    const auto revision = _revision;
    const bool faith = kind == CampaignTaskKind::Faith;
    const std::array<ScriptValue, 4> args{
        std::string(faith ? "faith" : "revelation"), worldPending, terminal, trigger == CampaignTaskTrigger::AfterTick,
    };

    auto stage = CampaignTaskStage::Routing;
    try {
        constexpr auto target = "hacker-elite:tasks.campaign-routing";
        const auto selected = content.behavior(target);
        const bool modern = selected.requirements.contains("campaign-task-routing-v2");
        if ((!modern && !selected.requirements.contains("campaign-task-routing-v1")) ||
            selected.declaration.stateSchema || !usesGameplay(content))
            throw std::runtime_error("Invalid campaign task routing contract");

        const auto router = content.activate(target);
        const std::string_view expected = faith ? "apply-faith" : "replace-gateway";
        std::string effect;
        if (modern) {
            effect = std::get<std::string>(router->invoke("select", args));
        } else if (std::get<bool>(router->invoke("allow", args))) {
            effect = expected;
        }
        if (effect.empty())
            return {};
        if (effect != expected || worldPending || terminal)
            throw std::runtime_error("Invalid campaign task route");

        if (effect == "apply-faith") {
            stage = CampaignTaskStage::Faith;
            if (const auto outcome = applyFaithTick(handle))
                return *outcome;
        } else {
            stage = CampaignTaskStage::GatewayLoss;
            if (auto change = prepareRevelationDestruction(handle, content)) {
                services.publishGatewayLoss(*change);
                if (_revision == revision && tasks->active())
                    tasks->remove(handle, TaskRetirement::Finished);
            }
        }
        return {};
    } catch (const std::exception &error) {
        CampaignTaskFailure failure{stage, error.what(), {}};
        if (!worldPending && !terminal && _revision == revision && tasks->active()) {
            try {
                tasks->remove(handle, TaskRetirement::Failed);
            } catch (const std::exception &cleanup) {
                failure.cleanupError = cleanup.what();
            }
        }
        return failure;
    }
}
std::optional<SessionSecurityChange> GameSession::prepareRevelationDestruction(TaskHandle handle, const ContentSet &content) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<RevelationReleaseTask *>(entry->task.get()) : nullptr;
    if (!task) return {};
    const auto elapsed = task->takeElapsed();
    if (!elapsed) return {};
    return prepareGatewayReplacement(content, elapsed);
}
std::optional<FaithOutcome> GameSession::applyFaithTick(TaskHandle handle) {
    const auto faith = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = faith ? dynamic_cast<FaithTask *>(faith->task.get()) : nullptr;
    if (!task || !task->takeTick()) return {};
    std::vector<RevelationCandidate> candidates;
    for (const auto &entry : _tasks->_entries)
        if (dynamic_cast<const RevelationReleaseTask *>(entry->task.get()))
            candidates.push_back({entry->record.handle, entry->record.version});
    const auto revelation = task->selectTarget(faith->record.version, candidates);
    const auto outcome = task->outcome(faith->record.version, revelation ? revelation->version : 0.f);
    if (outcome == "wait") return FaithOutcome::Waiting;
    if (outcome == "absent" && !revelation && _tasks->remove(handle, TaskRetirement::Finished))
        return FaithOutcome::NoRevelation;
    if (outcome == "purge" && revelation && _tasks->removeTogether(revelation->handle, handle, TaskRetirement::Finished))
        return FaithOutcome::Purged;
    throw std::runtime_error("Faith returned an invalid local task outcome");
}
const TutorialSnapshot *GameSession::tutorial(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const TutorialTask *>(entry->task.get()) : nullptr;
    return task ? &task->snapshot() : nullptr;
}
void GameSession::tutorialEvent(TaskHandle handle, TutorialEvent event, TutorialObservation observation) {
    validateTutorialObservation(observation);
    if (event == TutorialEvent::Tick ||
        static_cast<unsigned>(event) > static_cast<unsigned>(TutorialEvent::SelectFuture))
        throw std::invalid_argument("Tutorial intent cannot dispatch Tick or an unknown event");
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<TutorialTask *>(entry->task.get()) : nullptr;
    if (!task) throw std::invalid_argument("Tutorial handle is stale or foreign");
    if (!_tasks->active()) throw std::runtime_error("Task registry is inactive");
    try { task->event(event, observation); }
    catch (...) { if (_tasks->active()) _tasks->remove(handle, TaskRetirement::Failed); else task->cancel(); throw; }
}
void GameSession::updateTasks(const TaskClock &clock, TutorialObservation observation,
                              const CampaignTaskServices *campaign) {
    if (!_state || _state->obituary || !_state->bootComplete || !_tasks) return;
    if (_taskDispatchClock) throw std::logic_error("Task dispatch cannot be reentered");
    _taskDispatchClock = &clock;
    struct DispatchClock {
        const TaskClock *&value;
        ~DispatchClock() { value = nullptr; }
    } dispatchClock{_taskDispatchClock};
    validateTutorialObservation(observation);
    std::uint64_t speed = 0;
    for (const auto cpu : _state->gateway.cpus) speed += cpu;
    if (speed > INT32_MAX) throw std::invalid_argument("Gateway CPU total exceeds task range");
    _taskObservation = observation;
    const auto tasks = _tasks;
    const auto revision = _revision;
    TaskTickCompletion afterTick;
    if (campaign) {
        afterTick = [this, campaign, revision](const TaskRecord &task) {
            if (_revision == revision)
                serviceCampaignTask(task.handle, *campaign, CampaignTaskTrigger::AfterTick);
        };
    }
    tasks->update(static_cast<std::int32_t>(speed), _state->speed, clock, afterTick);
}
std::int32_t GameSession::bankLoanRate(std::int32_t loan) {
    if (!_state || !_security) throw std::logic_error("Loan terms require an active session");
    return _security->_loanTerms.annualRate(loan);
}
void GameSession::setHostDisplay(std::string_view address, std::uint64_t revision, unsigned expectedDisplay,
                                 unsigned display) {
    if (!_state || !_state->bootComplete || _state->obituary || revision != _revision ||
        expectedDisplay > 2 || display > 2)
        throw std::runtime_error("Host display change requires a current session and display mode");
    const auto host = std::ranges::find(_state->hosts, address, &SessionHost::address);
    if (host == _state->hosts.end() || host->display != expectedDisplay)
        throw std::runtime_error("Host display changed before publication");
    host->display = display;
}
std::optional<SessionLinkRemoval> GameSession::prepareLinkRemoval(std::size_t index, std::string_view address) {
    if (!_state || !_state->bootComplete || !_linkPolicy || index >= _state->links.size() ||
        _state->links[index] != address)
        throw std::runtime_error("Link removal requires a current saved address");
    if (!_linkPolicy->canRemove(address))
        return {};
    auto original = _state->links;
    auto remaining = original;
    remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(index));
    return SessionLinkRemoval(this, _revision, std::move(original), std::move(remaining));
}
void GameSession::commitLinkRemoval(SessionLinkRemoval &removal) {
    if (removal._owner != this || !_state || !_state->bootComplete || removal._revision != _revision ||
        !_linkPolicy || !_linkPolicy->checkActive() || _state->links != removal._original) {
        removal._owner = nullptr;
        throw std::runtime_error("Link removal preparation is no longer current");
    }
    _state->links.swap(removal._remaining);
    removal._owner = nullptr;
}
SessionCompletion GameSession::prepareCompletion(const ContentSet &content) const {
    if (!_state || _state->bootComplete)
        throw std::logic_error("Boot completion requires an unfinished live session");
    auto candidate = std::make_unique<SessionState>(*_state);
    candidate->bootComplete = true;
    reserveWorldOwners(*candidate);
    candidate->validate(content);
    return SessionCompletion(std::move(candidate), encodeSessionRecord(*_state, content), _revision);
}
bool GameSession::missionOfferVisible(std::uint32_t id, const SessionState *preview) {
    if (!_state || !_state->bootComplete || !_state->missionBoard || !_board ||
        !_state->connected || _state->route.size() < 2 || !_state->isInternalServices(_state->route.back()) ||
        !permitsRemote(RemoteOperation::ListMissions))
        throw std::logic_error("Mission visibility requires current Internal Services access");
    const auto &source = preview ? *preview : *_state;
    if (!source.missionBoard || source.route != _state->route || source.profile.registration != _state->profile.registration)
        throw std::logic_error("Mission visibility preview has a different connection or agent");
    const auto &offers = source.missionBoard->offers;
    const auto offer = std::ranges::find_if(offers, [id](const auto &value) { return value.mission.id == id; });
    if (offer == offers.end()) throw std::invalid_argument("Mission offer is no longer available");
    return _board->visible(source.uplinkRating, offer->minimumRating);
}
const std::vector<SoftwareProduct> &GameSession::softwareCatalogue() const {
    if (!_state || !_market) throw std::logic_error("Software catalogue requires a prepared session");
    return _market->products();
}
std::int32_t GameSession::softwarePrice(const SoftwareProduct &product, const SoftwareVersion &version,
                                        const SessionState &preview, const ContentSet &content,
                                        std::optional<std::int32_t> previewBalance) const {
    if (!_market || !usesGameplay(content)) throw std::logic_error("Software quote requires a prepared market");
    if (!_market->hasQuotes()) return version.cost;
    const bool canPlace = preview.gateway.files.findPlacement(product.file(version)).has_value();
    const auto balance = previewBalance ? *previewBalance
        : preview.financial ? playerBalance(content, preview) : preview.account.balance;
    return _market->quote(content, product.id, version.version, balance, canPlace, preview.gateway.upgrades).price;
}
SessionSoftwarePurchase GameSession::prepareSoftwarePurchase(std::string_view offer, std::int32_t version,
    const ContentSet &content, ScriptCancellation cancellation) {
    checkOpeningCancellation(cancellation);
    if (!_state || !_state->bootComplete || !usesGameplay(content) || !_market ||
        !permitsRemote(RemoteOperation::PurchaseSoftware))
        throw std::logic_error("Software purchase requires current remote authorization");
    auto before = std::make_unique<SessionState>(*_state);
    auto after = std::make_unique<SessionState>(*before);
    const auto receipt = _market->checkout(content, *after, offer, version, cancellation);
    after->validate(content);
    checkOpeningCancellation(cancellation);
    return SessionSoftwarePurchase(this, _revision, _accessEpoch, std::move(before), std::move(after),
                                   receipt.outcome, receipt.file);
}
void GameSession::commitSoftwarePurchase(SessionSoftwarePurchase &purchase, const ContentSet &content,
                                        ScriptCancellation cancellation) {
    const auto owner = std::exchange(purchase._owner, nullptr);
    checkOpeningCancellation(cancellation);
    if (owner != this || !_state || !_state->bootComplete || purchase._revision != _revision ||
        purchase._epoch != _accessEpoch || !usesGameplay(content) || !_market || !_market->checkActive() ||
        !purchase._before || !purchase._after || !purchase._before->sameWorld(*_state) ||
        !permitsRemote(RemoteOperation::PurchaseSoftware))
        throw std::runtime_error("Software purchase preparation is stale, consumed or unauthorized");
    purchase._after->validate(content);
    checkOpeningCancellation(cancellation);
    using std::swap;
    static_assert(std::is_nothrow_swappable_v<SessionGateway> && std::is_nothrow_swappable_v<SessionAccount> &&
                  std::is_nothrow_swappable_v<decltype(_state->missionBoard)>);
    swap(_state->gateway, purchase._after->gateway);
    swap(_state->account, purchase._after->account);
    _state->missions.swap(purchase._after->missions);
    _state->missionBoard.swap(purchase._after->missionBoard);
    swap(_state->randomSeed, purchase._after->randomSeed);
    HE_DEBUG(1, Debug::Component::World, "Software purchase published balance=%d previous=%d files=%zu",
             _state->account.balance, purchase._after->account.balance, _state->gateway.files.entries().size());
    purchase._after.reset();
    purchase._before.reset();
}
SessionPublication GameSession::complete(SessionCompletion &completion, const SessionStorage &storage,
                                          const ContentSet &content, ScriptCancellation cancellation) {
    checkOpeningCancellation(cancellation);
    if (!completion._state || !_state || _revision != completion._revision)
        throw SessionStorageError(SessionStorageCode::Stale);
    // Local saves advance transport generation while the prepared destination waits.
    auto current = *_state;
    current.generation = completion._originalGeneration;
    if (encodeSessionRecord(current, content) != completion._original)
        throw SessionStorageError(SessionStorageCode::Stale);
    completion._state->generation = _state->generation;
    const auto result = storage.save(*completion._state, content);
    _state = std::move(completion._state);
    _revelationReleases = 0;
    revokeAuthentication();
    ++_revision;
    return result;
}
SessionPublication GameSession::save(const SessionStorage &storage, const ContentSet &content) {
    if (!_state) throw std::logic_error("Save requires an active session");
    return storage.save(*_state, content);
}
void GameSession::acknowledgeAutosave(std::uint32_t generation) {
    if (!_state || generation == 0 || _state->generation != generation - 1)
        throw std::logic_error("Autosave completion does not match the live save generation");
    _state->generation = generation;
}
SessionPublication GameSession::logoff(const SessionStorage &storage, const ContentSet &content,
                                        ScriptCancellation cancellation) {
    checkOpeningCancellation(cancellation);
    if (!_state || !_state->bootComplete)
        throw std::logic_error("Logoff requires a completed live session");
    auto candidate = *_state;
    if (candidate.connected) {
        auto connection = prepareConnection({"127.0.0.1"},false,content);
        candidate = *connection.state();
    }
    disconnect(candidate);
    checkOpeningCancellation(cancellation);
    const auto result = storage.save(candidate, content);
    reset();
    return result;
}
} // namespace HackerElite
