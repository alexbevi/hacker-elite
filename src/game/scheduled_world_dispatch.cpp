// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_security.h"

#include "game/all_deletion_news.h"
#include "game/bank_robbery_outcome.h"
#include "game/company_stock.h"
#include "game/company_world.h"
#include "game/computer_activity.h"
#include "game/computer_destruction_news.h"
#include "game/fine_expiry.h"
#include "game/game_date.h"
#include "game/game_date_text.h"
#include "game/gateway_exchange.h"
#include "game/gateway_seizure.h"
#include "game/hardware_market.h"
#include "game/membership_fee.h"
#include "game/npc_mission_attempt.h"
#include "game/obituary.h"
#include "game/pack_simulation.h"
#include "game/person_legal.h"
#include "game/session_creation.h"
#include "game/world_dispatch_timing.h"

#include <algorithm>
#include <array>
#include <bit>
#include <functional>
#include <map>
#include <set>
#include <span>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view missionDeadlineTarget = "hacker-elite:missions.deadline";
constexpr std::string_view recentHackTarget = "hacker-elite:world.recent-hacks";

std::unique_ptr<BehaviorInstance> activateRecentHacks(const ContentSet &content,
        std::vector<ScriptHostFunction> hosts, ScriptCancellation cancellation) {
    const auto selected = content.behavior(recentHackTarget);
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *name, std::vector<ScriptKind> arguments, ScriptKind result) {
        const auto at = exports.find(name);
        return at != exports.end() && at->second.arguments == arguments && at->second.result == result;
    };
    using enum ScriptKind;
    if (!selected.requirements.contains("recent-hacks-v1") || selected.declaration.stateSchema || exports.size() != 2 ||
        !matches("next_deadline", {Integer, Integer, Integer, Integer, Boolean}, Integer) ||
        !matches("update", {Integer, Integer, Integer, Integer}, Nil))
        throw std::runtime_error("Invalid recent-hack rule contract");
    return content.activate(recentHackTarget, std::move(hosts), std::move(cancellation));
}

std::int32_t recentHackInteger(const ScriptValue &input) {
    const auto value = std::get<std::int64_t>(input);
    if (value < INT32_MIN || value > INT32_MAX) throw std::runtime_error("Invalid recent-hack rule integer");
    return static_cast<std::int32_t>(value);
}

std::uint32_t recentHackDeadline(const ContentSet &content, std::uint32_t date, bool initial,
                                ScriptCancellation cancellation) {
    bool invoking = false;
    auto rule = activateRecentHacks(content, {{"date", std::vector(6, ScriptKind::Integer), ScriptKind::Integer,
        [&](std::span<const ScriptValue> args) -> ScriptValue {
            if (!invoking) throw std::runtime_error("Recent-hack date requires a deadline invocation");
            const auto chosen = GameDate::fromFields({recentHackInteger(args[0]), recentHackInteger(args[1]),
                recentHackInteger(args[2]), recentHackInteger(args[3]), recentHackInteger(args[4]), recentHackInteger(args[5])});
            if (!chosen) throw std::runtime_error("Invalid recent-hack deadline date");
            return std::int64_t(chosen->seconds());
        }}}, cancellation);
    const auto fields = GameDate(date).fields();
    const std::array<ScriptValue, 5> args{std::int64_t(date), std::int64_t(fields.year), std::int64_t(fields.month),
        std::int64_t(fields.day), initial};
    invoking = true;
    const auto next = std::get<std::int64_t>(rule->invoke("next_deadline", args, cancellation));
    if (next <= date || next > UINT32_MAX) throw std::runtime_error("Recent-hack deadline did not advance");
    return static_cast<std::uint32_t>(next);
}

void updateRecentHacks(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) {
    if (!candidate.companyWorld) throw std::runtime_error("Recent-hack update requires canonical computers");
    bool invoking = false;
    std::optional<RecentHacks> after;
    auto rule = activateRecentHacks(content, {{"counters", std::vector(3, ScriptKind::Integer), ScriptKind::Nil,
        [&](std::span<const ScriptValue> args) -> ScriptValue {
            if (!invoking || after) throw std::runtime_error("Recent-hack update requires one set of counters");
            after = RecentHacks{recentHackInteger(args[0]), recentHackInteger(args[1]), recentHackInteger(args[2])};
            return {};
        }}}, cancellation);
    const std::int64_t day = GameDate(candidate.date).fields().day;
    invoking = true;
    for (const auto &computer : candidate.companyWorld->computers) {
        auto host = std::ranges::find(candidate.hosts, computer.address, &SessionHost::address);
        if (host == candidate.hosts.end()) throw std::runtime_error("Recent-hack computer has no canonical host");
        const auto &before = host->recentHacks;
        const std::array<ScriptValue, 4> args{day, std::int64_t(before.recent), std::int64_t(before.currentPeriod),
            std::int64_t(before.previousPeriod)};
        after.reset();
        rule->invoke("update", args, cancellation);
        if (!after) throw std::runtime_error("Recent-hack rule omitted counters");
        host->recentHacks = *after;
    }
}
} // namespace

SessionState prepareWorldSchedule(const ContentSet &content, const SessionState &state, bool newWorld,
                                 ScriptCancellation cancellation) {
    if (cancellation && cancellation->load()) throw std::runtime_error("World schedule preparation cancelled");
    state.validate(content);
    if (!state.loanInterestNext || !state.missionBoard)
        throw std::runtime_error("World schedule requires prepared interest and board facts");
    auto result = state;
    if (!result.worldSchedule) result.worldSchedule.emplace();
    auto &queue = *result.worldSchedule;
    queue.migrateLegacyPackEvents();
    using Kind = WorldEventKind;
    using Deadline = std::function<std::optional<std::uint32_t>()>;
    struct Registration {
        Kind kind;
        Deadline seed;
    };
    std::map<std::string_view, Registration> available;
    const auto offer = [&](Kind kind, Deadline deadline) {
        if (std::ranges::find(queue.events, kind, worldEventKind) == queue.events.end())
            available.emplace(worldEventKindName(kind), Registration{kind, std::move(deadline)});
    };
    if (companyGrowthFactsKnown(state))
        offer(Kind::CompanyGrowth, [&] { return companyGrowthDeadline(content, state.date, newWorld, cancellation); });
    if (state.companyWorld) {
        offer(Kind::MissionGeneration, [&] {
            return MissionGeneration(content, cancellation).nextDeadline(state.date, newWorld);
        });
        offer(Kind::RecentHackCheck, [&] { return recentHackDeadline(content, state.date, true, cancellation); });
    }
    offer(Kind::SecurityReset, [&] { return SecurityResetRule(content, cancellation).nextDeadline(state.date, newWorld); });
    if (!queue.missionDueEnabled.has_value())
        offer(Kind::MissionDueCheck, [&] { return fineExpiryInitialDeadline(content, state.date, newWorld, cancellation); });
    if (state.npcWorld)
        offer(Kind::NpcMissionDispatch, [&] {
            return NpcMissionDispatchRule(content, cancellation).nextDeadline(state.date, newWorld);
        });
    if (membershipFeeFactsKnown(state))
        offer(Kind::MembershipFee, [&] { return membershipFeeDeadline(content, state.date, true, cancellation); });
    offer(Kind::OfferExpiry, [&] { return MissionExpiry(content, cancellation).nextDeadline(state.date, newWorld); });
    offer(Kind::LoanInterest, [&] { return *state.loanInterestNext; });

    constexpr std::string_view target = "hacker-elite:world.schedule";
    const auto &contract = content.behavior(target).declaration;
    const auto prepare = contract.exports.find("prepare");
    if (contract.stateSchema || contract.exports.size() != 1 || prepare == contract.exports.end() ||
        !prepare->second.arguments.empty() || prepare->second.result != ScriptKind::Nil)
        throw std::runtime_error("Invalid world schedule rule");
    using enum ScriptKind;
    std::vector<Registration> requests;
    bool preparing = false;
    auto rule = content.activate(target, {
        {"available", {String}, Boolean, [&](auto args) -> ScriptValue {
            if (!preparing) throw std::runtime_error("World schedule is inactive");
            return available.contains(std::get<std::string>(args[0]));
        }},
        {"register", {String}, Nil, [&](auto args) -> ScriptValue {
            auto request = available.extract(std::get<std::string>(args[0]));
            if (!preparing || request.empty()) throw std::runtime_error("Unavailable world event registration");
            requests.push_back(std::move(request.mapped()));
            return {};
        }},
    }, cancellation);
    preparing = true;
    rule->invoke("prepare", {}, cancellation);
    for (const auto &[kind, seed] : requests) {
        const auto deadline = seed();
        if (kind == Kind::MissionDueCheck) queue.missionDueEnabled = deadline.has_value();
        if (deadline) queue.insert(kind, *deadline);
    }
    selectPlotSceneDispatch(content, queue);
    preparePackSimulations(content, queue, state.date, cancellation);
    if (cancellation && cancellation->load()) throw std::runtime_error("World schedule preparation cancelled");
    result.loanInterestNext = result.worldSchedule->firstDeadline(WorldEventKind::LoanInterest);
    result.validate(content);
    return result;
}

class SessionSecurity::ScheduledDispatch {
public:
    ScheduledDispatch(SessionSecurity &security, SessionState &after, std::vector<SecurityBreachObservation> &breaches,
                      const CaughtPlayerDisconnect &disconnectPlayer, const CompanyWorldSource &source,
                      LoanInterestAccounts interestAccounts)
        : _security(security), _after(after), _breaches(breaches), _disconnectPlayer(disconnectPlayer),
          _interestAccounts(interestAccounts), _schedule(detachSchedule(after)), _source(source) {}

    EventEffects run();

private:
    friend class SessionSecurity;
    static WorldSchedule detachSchedule(SessionState &candidate);
    void evaluate(const WorldEvent &event);
    struct PackEventAdapter {
        WorldEventKind kind;
        std::string_view rule;
        void (*apply)(ScheduledDispatch &, const WorldEvent &);
        std::uint32_t (*deadline)(ScheduledDispatch &, std::uint32_t) = nullptr;
        bool mustConsume = false;
    };
    static std::span<const PackEventAdapter> packEventAdapters();
    void applyPlotScene(const WorldEvent &event);
    void applyBankRobbery(const WorldEvent &event);
    void dispatchPersonLegal(const WorldEvent &event);
    void applyMissionDeadline(const WorldEvent &event);
    void applyNpcMission(const WorldEvent &event);
    void applyNpcMissionAttempt(const WorldEvent &event);
    void warnGatewaySeizure(const WorldEvent &event);
    void resolveGatewaySeizure(const WorldEvent &event);
    void applyMissionGeneration();
    void applyMissionDueCheck();

    SessionSecurity &_security;
    SessionState &_after;
    std::vector<SecurityBreachObservation> &_breaches;
    const CaughtPlayerDisconnect &_disconnectPlayer;
    LoanInterestAccounts _interestAccounts;
    WorldSchedule _schedule;
    EventEffects _effects;
    const CompanyWorldSource &_source;
};

std::span<const SessionSecurity::ScheduledDispatch::PackEventAdapter>
SessionSecurity::ScheduledDispatch::packEventAdapters() {
    static constexpr auto hardwareDelivery = [](ScheduledDispatch &dispatch, const WorldEvent &event) {
        auto &security = dispatch._security;
        deliverHardware(*security._content, dispatch._after, event, security._resources, security._cancellation);
    };
    static constexpr PackEventAdapter events[]{
        {WorldEventKind::MembershipFee, membershipFeeTarget,
            [](ScheduledDispatch &dispatch, const WorldEvent &) {
                dispatch._after = prepareMembershipFee(*dispatch._security._content, dispatch._after,
                                                       dispatch._security._cancellation);
            },
            [](ScheduledDispatch &dispatch, std::uint32_t date) {
                return membershipFeeDeadline(*dispatch._security._content, date, false, dispatch._security._cancellation);
            }},
        {WorldEventKind::CompanyGrowth, companyGrowthTarget,
            [](ScheduledDispatch &dispatch, const WorldEvent &) {
                applyMonthlyCompanyGrowth(*dispatch._security._content, dispatch._after, dispatch._security._cancellation);
                dispatch._effects.companyGrowth = true;
            },
            [](ScheduledDispatch &dispatch, std::uint32_t date) {
                return companyGrowthDeadline(*dispatch._security._content, date, false, dispatch._security._cancellation);
            }},
        {WorldEventKind::OfferExpiry, missionExpiryTarget,
            [](ScheduledDispatch &dispatch, const WorldEvent &) {
                auto expiry = dispatch._security._expiry.expire(dispatch._after);
                dispatch._effects.agedComputerLogs |= expiry.logsChanged;
                dispatch._after = std::move(expiry.state);
            },
            [](ScheduledDispatch &dispatch, std::uint32_t date) {
                return dispatch._security._expiry.nextDeadline(date);
            }},
        {WorldEventKind::MissionDueCheck, fineExpiryTarget,
            [](ScheduledDispatch &dispatch, const WorldEvent &) { dispatch.applyMissionDueCheck(); },
            [](ScheduledDispatch &dispatch, std::uint32_t date) {
                return fineExpiryDeadline(*dispatch._security._content, date, false, dispatch._security._cancellation);
            }},
        {WorldEventKind::RecentHackCheck, recentHackTarget,
            [](ScheduledDispatch &dispatch, const WorldEvent &) {
                updateRecentHacks(*dispatch._security._content, dispatch._after, dispatch._security._cancellation);
            },
            [](ScheduledDispatch &dispatch, std::uint32_t date) {
                return recentHackDeadline(*dispatch._security._content, date, false, dispatch._security._cancellation);
            }},
        {WorldEventKind::SecurityReset, securityResetTarget,
            [](ScheduledDispatch &dispatch, const WorldEvent &) {
                (void)dispatch._security.prepareReset(dispatch._after, std::nullopt, {}, &dispatch._breaches,
                                                      &dispatch._schedule, &dispatch._source.read);
                dispatch._effects.reset = true;
            },
            [](ScheduledDispatch &dispatch, std::uint32_t date) {
                return dispatch._security._reset.nextDeadline(date);
            }},
        {WorldEventKind::MissionGeneration, missionGenerationTarget,
            [](ScheduledDispatch &dispatch, const WorldEvent &) { dispatch.applyMissionGeneration(); },
            [](ScheduledDispatch &dispatch, std::uint32_t date) {
                return dispatch._security._generation.nextDeadline(date);
            }},
        {WorldEventKind::LoanInterest, loanInterestTarget,
            [](ScheduledDispatch &dispatch, const WorldEvent &event) {
                dispatch._after.loanInterestNext = event.date;
                dispatch._after = dispatch._security._interest.prepareEvent(dispatch._after, dispatch._interestAccounts);
            },
            [](ScheduledDispatch &dispatch, std::uint32_t) {
                return dispatch._after.loanInterestNext.value();
            }},
        {WorldEventKind::NpcMissionDispatch, npcMissionDispatchTarget,
            [](ScheduledDispatch &dispatch, const WorldEvent &event) { dispatch.applyNpcMission(event); },
            [](ScheduledDispatch &dispatch, std::uint32_t) {
                return dispatch._effects.npcDispatches.back().nextDate;
            }},
        {WorldEventKind::NpcMissionAttempt, npcMissionAttemptTarget,
            [](ScheduledDispatch &dispatch, const WorldEvent &event) { dispatch.applyNpcMissionAttempt(event); }},
        {WorldEventKind::MissionDeadline, missionDeadlineTarget,
            [](ScheduledDispatch &dispatch, const WorldEvent &event) { dispatch.applyMissionDeadline(event); }},
        {.kind = WorldEventKind::GatewayExchange, .rule = gatewayExchangeTarget,
            .apply = [](ScheduledDispatch &dispatch, const WorldEvent &event) {
                deliverGatewayExchange(*dispatch._security._content, dispatch._after, event, dispatch._security._cancellation);
            }, .mustConsume = true},
        {.kind = WorldEventKind::HardwareWarning, .rule = hardwareMarketTarget,
            .apply = hardwareDelivery, .mustConsume = true},
        {.kind = WorldEventKind::HardwareInstall, .rule = hardwareMarketTarget,
            .apply = hardwareDelivery, .mustConsume = true},
        {.kind = WorldEventKind::PlotScene, .rule = plotSceneTarget,
            .apply = [](ScheduledDispatch &dispatch, const WorldEvent &event) { dispatch.applyPlotScene(event); },
            .mustConsume = true},
        {.kind = WorldEventKind::GatewaySeizureWarning, .rule = gatewaySeizureTarget,
            .apply = [](ScheduledDispatch &dispatch, const WorldEvent &event) { dispatch.warnGatewaySeizure(event); },
            .mustConsume = true},
        {.kind = WorldEventKind::GatewaySeizure, .rule = gatewaySeizureTarget,
            .apply = [](ScheduledDispatch &dispatch, const WorldEvent &event) { dispatch.resolveGatewaySeizure(event); },
            .mustConsume = true},
        {.kind = WorldEventKind::BankRobbery, .rule = bankRobberyOutcomeTarget,
            .apply = [](ScheduledDispatch &dispatch, const WorldEvent &event) { dispatch.applyBankRobbery(event); },
            .mustConsume = true},
    };
    return events;
}

SessionSecurity::ScheduledHandlers SessionSecurity::prepareScheduledHandlers(const ContentSet &content,
                                                                                ScriptCancellation cancellation) {
    constexpr std::string_view target = "hacker-elite:world.event-handlers";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto prepare = exports.find("prepare");
    using enum ScriptKind;
    if (!selected.requirements.contains("world-event-handlers-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || prepare == exports.end() || !prepare->second.arguments.empty() ||
        prepare->second.result != Nil)
        throw std::runtime_error("Invalid world event handler registration contract");

    struct Adapter {
        WorldEventKind kind;
        std::string_view target;
        ScheduledHandler invoke;
    };
    constexpr std::array available{
        Adapter{WorldEventKind::ArrestWarning, personLegalTarget, &ScheduledDispatch::dispatchPersonLegal},
        Adapter{WorldEventKind::Arrest, personLegalTarget, &ScheduledDispatch::dispatchPersonLegal},
        Adapter{WorldEventKind::ShotByFedsWarning, personLegalTarget, &ScheduledDispatch::dispatchPersonLegal},
        Adapter{WorldEventKind::ShotByFeds, personLegalTarget, &ScheduledDispatch::dispatchPersonLegal},
    };
    ScheduledHandlers handlers;
    bool preparing = false;
    std::set<WorldEventKind> legacyRegistrations;
    const auto packEvents = ScheduledDispatch::packEventAdapters();
    auto rule = content.activate(target, {{"register_handler", {String, String}, Nil, [&](auto args) -> ScriptValue {
        if (!preparing) throw std::runtime_error("World event handler registration is inactive");
        const auto &kind = std::get<std::string>(args[0]);
        const auto &requested = std::get<std::string>(args[1]);
        const auto migrated = std::ranges::find(packEvents, kind, [](const auto &entry) {
            return worldEventKindName(entry.kind);
        });
        if (migrated != packEvents.end() && requested == migrated->rule) {
            if (!legacyRegistrations.insert(migrated->kind).second)
                throw std::runtime_error("Duplicate world event handler");
            return {};
        }
        const auto adapter = std::ranges::find_if(available, [&](const Adapter &entry) {
            return worldEventKindName(entry.kind) == kind && entry.target == requested;
        });
        if (adapter == available.end())
            throw std::runtime_error("Incompatible world event handler");
        if (!handlers.emplace(adapter->kind, adapter->invoke).second)
            throw std::runtime_error("Duplicate world event handler");
        return {};
    }}}, cancellation);
    preparing = true;
    rule->invoke("prepare", {}, cancellation);
    if (handlers.size() != available.size())
        throw std::runtime_error("Required world event handler is missing");
    return handlers;
}

WorldSchedule SessionSecurity::ScheduledDispatch::detachSchedule(SessionState &candidate) {
    // Pending callbacks see a valid candidate without a half-detached queue.
    // The complete queue is validated and published with all of their effects.
    auto schedule = std::move(*candidate.worldSchedule);
    candidate.worldSchedule.reset();
    schedule.migrateLegacyPackEvents();
    return schedule;
}

SessionSecurity::EventEffects SessionSecurity::ScheduledDispatch::run() {
    for (unsigned pass = 0; pass < 2; ++pass) {
        const auto oldCount = _schedule.events.size();
        const auto due = _schedule.detachDue(_after.date);
        for (const auto &event : due) {
            const auto kind = worldEventKind(event);
            const WorldDispatchTiming timing(worldEventKindName(kind));
            try {
                evaluate(event);
            } catch (const ComputerDestructionNewsError &) {
                throw;
            } catch (const AllDeletionNewsError &) {
                throw;
            } catch (const ScriptError &error) {
                if (kind == WorldEventKind::NpcMissionAttempt || kind == WorldEventKind::NpcMissionDispatch) throw;
                throw ScriptError(error.reason, "Scheduled world event evaluation failed");
            } catch (...) {
                if (kind == WorldEventKind::NpcMissionAttempt || kind == WorldEventKind::NpcMissionDispatch) throw;
                throw std::runtime_error("Scheduled world event evaluation failed");
            }
        }
        if (oldCount - due.size() == _schedule.events.size()) break;
    }
    _after.loanInterestNext = _schedule.firstDeadline(WorldEventKind::LoanInterest);
    _after.worldSchedule = std::move(_schedule);
    if (_after.obituary) _after.speed = 0;
    _after.validate(*_security._content);
    return std::move(_effects);
}

void SessionSecurity::ScheduledDispatch::evaluate(const WorldEvent &event) {
    const auto handler = _security._scheduledHandlers.find(event.kind);
    if (handler != _security._scheduledHandlers.end()) {
        (this->*handler->second)(event);
    } else if (event.pack) {
        std::vector<ScriptHostFunction> actions;
        bool applied = false;
        const auto packEvents = packEventAdapters();
        const auto kind = worldEventKind(event);
        const auto entry = std::ranges::find(packEvents, kind, &PackEventAdapter::kind);
        if (entry != packEvents.end()) {
            using enum ScriptKind;
            actions.push_back({"apply", {}, Nil, [&](auto) -> ScriptValue {
                if (std::exchange(applied, true)) throw std::runtime_error("Duplicate pack event effect");
                entry->apply(*this, event);
                return {};
            }});
            if (entry->deadline) {
                actions.push_back({"next_deadline", {}, Integer, [&](auto) -> ScriptValue {
                    if (!applied) throw std::runtime_error("Recurring deadline requires the event effect");
                    return std::int64_t(entry->deadline(*this, event.date));
                }});
            }
        }
        const auto successor = dispatchPackEvent(*_security._content, _schedule, event, _after.date,
                                                 _security._cancellation, std::move(actions));
        if (entry != packEvents.end() && entry->mustConsume && (!applied || successor))
            throw std::runtime_error("Pack event must apply once and consume its entry");
        if (applied && kind == WorldEventKind::NpcMissionDispatch)
            _effects.npcDispatches.back().nextDate = successor.value_or(0);
    } else {
        throw std::runtime_error("Unknown scheduled world event");
    }
}

void SessionSecurity::ScheduledDispatch::applyMissionDeadline(const WorldEvent &event) {
    const auto mission = std::ranges::find(_after.missions, missionDeadlineAssignment(event).value(), &SessionMission::id);
    if (mission == _after.missions.end()) return;
    if (!mission->definition) throw std::runtime_error("Mission deadline requires an authored assignment");

    const auto &content = *_security._content;
    const auto selected = content.behavior(missionDeadlineTarget);
    const auto &exports = selected.declaration.exports;
    const auto expire = exports.find("expire");
    using enum ScriptKind;
    if (!selected.requirements.contains("mission-deadline-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || expire == exports.end() ||
        expire->second.arguments != std::vector{Integer, String, Integer, Integer} || expire->second.result != Boolean)
        throw std::runtime_error("Invalid mission deadline policy contract");

    const std::array<ScriptValue, 4> args{std::int64_t(mission->id), *mission->definition,
                                          std::int64_t(_after.date), std::int64_t(event.date)};
    auto rule = content.activate(missionDeadlineTarget, {}, _security._cancellation);
    if (std::get<bool>(rule->invoke("expire", args, _security._cancellation))) {
        _effects.expiredContributions.push_back(mission->id);
        _after.missions.erase(mission);
    }
}

void SessionSecurity::ScheduledDispatch::applyPlotScene(const WorldEvent &event) {
    const auto hosts = _after.hosts.size();
    _effects.plot.merge(runPlotScene(*_security._content, _after, _schedule, event.plotScene().value(), _source,
                                     _security._cancellation));
    _effects.generated = _effects.generated || _after.hosts.size() > hosts;
}

void SessionSecurity::ScheduledDispatch::applyBankRobbery(const WorldEvent &event) {
    const auto captured = bankRobberyEventData(event);
    auto resolved = prepareBankRobberyOutcome(*_security._content, _after, captured.value(), _security._cancellation);
    if (resolved.outcome == BankRobberyOutcome::Unsupported)
        throw std::runtime_error("Bank robbery outcome is unavailable");
    _after = std::move(resolved.state);
}

void SessionSecurity::ScheduledDispatch::dispatchPersonLegal(const WorldEvent &event) {
    _after = preparePersonLegal(*_security._content, _after, _source, event.kind, *event.legal, _security._cancellation);
    _effects.legal = true;
}

void SessionSecurity::ScheduledDispatch::applyNpcMission(const WorldEvent &event) {
    auto dispatched = prepareNpcMissionDispatch(*_security._content, _after, _schedule, event.date, _source,
                                                _security._cancellation);
    _after = std::move(dispatched.state);
    _schedule = std::move(dispatched.schedule);
    dispatched.observation.eventSequence = event.sequence;
    dispatched.observation.scheduledDate = event.date;
    _effects.npcBorn = _effects.npcBorn || dispatched.observation.created;
    _effects.generated = _effects.generated || dispatched.observation.created;
    _effects.npcDispatches.push_back(std::move(dispatched.observation));
}

void SessionSecurity::ScheduledDispatch::applyNpcMissionAttempt(const WorldEvent &event) {
    auto attempt = prepareNpcMissionAttempt(*_security._content, _after, _schedule, npcAttemptInvestigator(event),
                                            _source.read, _disconnectPlayer, _security._cancellation, _source);
    _after = std::move(attempt.state);
    _effects.generated = _effects.generated ||
        (attempt.observation.connection && attempt.observation.connection->computersAdded);
    _schedule = std::move(attempt.schedule);
    attempt.observation.eventSequence = event.sequence;
    attempt.observation.scheduledDate = event.date;
    _effects.npcCaught = _effects.npcCaught || attempt.observation.caught;
    _effects.npcAttempts.push_back(std::move(attempt.observation));
}

void SessionSecurity::ScheduledDispatch::warnGatewaySeizure(const WorldEvent &event) {
    if (!_after.gateway.proximity) throw std::runtime_error("Gateway proximity history is unknown");
    GatewaySeizureRule rule(*_security._content, _security._cancellation);
    const auto &payload = *event.seizure;
    const auto delta = rule.warning({payload.name == "PLAYER", payload.gatewayId, _after.gateway.instanceId},
                                    *_after.gateway.proximity);
    _after.gateway.proximity = std::bit_cast<std::int32_t>(
        std::uint32_t(*_after.gateway.proximity) + std::uint32_t(delta));
}

void SessionSecurity::ScheduledDispatch::resolveGatewaySeizure(const WorldEvent &event) {
    const auto &payload = *event.seizure;
    bool resolved = payload.name == "PLAYER";
    if (!resolved && _after.actorWorld)
        for (const auto &actor : _after.actorWorld->order) {
            const auto person = _after.actorFacts(actor);
            if (person && person->name == payload.name) {
                resolved = true;
                break;
            }
        }
    if (!resolved) throw std::runtime_error("Seizure person is unavailable");
    GatewaySeizureRule rule(*_security._content, _security._cancellation);
    const auto outcome = rule.resolve({payload.name == "PLAYER", payload.gatewayId, _after.gateway.instanceId});
    if (outcome.kind != GatewaySeizureKind::Escaped && (outcome.uplinkDelta || outcome.neuromancerDelta))
        throw std::runtime_error("Non-escape seizure rating effects are unavailable");
    if (outcome.kind == GatewaySeizureKind::Escaped)
        _after = _security._mail.prepareGatewayEscape(_after, {outcome.uplinkDelta, outcome.neuromancerDelta});
    if (outcome.kind == GatewaySeizureKind::Disavowed) {
        SessionText reason{std::string(gatewaySeizureTarget),
            "hacker-elite:seizure.disavowed.reason",
            {{"date", formatGameDate(_security._content->catalogs(), "en", GameDate(_after.date)).longText.message.text},
             {"reason", formatSessionText(*_security._content, "en", payload.reason)}}};
        _after.obituary = captureObituary(*_security._content, _after, std::move(reason), _security._cancellation);
    }
}

void SessionSecurity::ScheduledDispatch::applyMissionGeneration() {
    const auto people = _after.population ? _after.population->people.size() : 0;
    _after = _security._generation.generate(_after, false, &_source, _security.connectedEventSystems(_after));
    _effects.generated = true;
    _effects.npcBorn = _effects.npcBorn || (_after.population && _after.population->people.size() > people);
}

void SessionSecurity::ScheduledDispatch::applyMissionDueCheck() {
    std::vector<std::uint32_t> missionIds;
    missionIds.reserve(_after.missions.size());
    for (const auto &mission : _after.missions)
        missionIds.push_back(mission.id);
    const auto pendingCount = _schedule.events.size();
    stageFineExpiry(*_security._content, _after, _schedule, _security._cancellation);
    for (const auto id : missionIds)
        if (std::ranges::find(_after.missions, id, &SessionMission::id) == _after.missions.end())
            _effects.expiredFines.push_back(id);
    _effects.fineRequests += _schedule.events.size() - pendingCount;
}

std::span<const SecuritySystemState> SessionSecurity::connectedEventSystems(const SessionState &candidate) const {
    if (!candidate.connected)
        return {};
    const auto entry = _computers.find(candidate.computerAddressAt(candidate.route.back()));
    if (entry == _computers.end() || !entry->second)
        return {};
    return entry->second->systems;
}

SessionSecurity::EventEffects SessionSecurity::prepareEvents(SessionState &after, std::vector<SecurityBreachObservation> &breaches,
        const CaughtPlayerDisconnect &disconnectPlayer, const CompanyWorldSource *openingSource,
        LoanInterestAccounts interestAccounts) {
    if (!after.worldSchedule) throw std::runtime_error("World dispatch requires a prepared schedule");
    std::optional<Image> mask;
    const CompanyWorldSource mountedSource{[&] {
        if (!mask) mask = loadSessionMask(_resources, after.profile.gateway.defcon);
        return *mask;
    }, [read = _resources](std::string_view key) { return read.read(key); }};
    const auto &source = openingSource ? *openingSource : mountedSource;
    return ScheduledDispatch(*this, after, breaches, disconnectPlayer, source, interestAccounts).run();
}

} // namespace HackerElite
