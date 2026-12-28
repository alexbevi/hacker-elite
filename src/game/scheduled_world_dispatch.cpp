// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_security.h"

#include "engine/state_key.h"

#include "game/mission_generation_version.h"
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
#include "game/incoming_mail.h"
#include "game/mail_response.h"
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
#include <exception>
#include <functional>
#include <map>
#include <span>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view missionDeadlineTarget = "hacker-elite:missions.deadline";
constexpr std::string_view recentHackTarget = "hacker-elite:world.recent-hacks";

struct RecurringEventOperations {
    std::string_view originalName;
    bool available;
    const char *effectName;
    const char *deadlineName;
    bool &applied;
    std::function<void()> apply;
    std::function<std::uint32_t(std::uint32_t)> deadline;
};

void addRecurringEventBindings(std::vector<ScriptHostFunction> &actions, const WorldEvent &event,
                               RecurringEventOperations operations) {
    const bool legacy = event.pack->owner == "hacker-elite" && event.pack->name == operations.originalName;
    if (!legacy && !operations.available) return;

    using enum ScriptKind;
    const auto effect = [&applied = operations.applied, apply = std::move(operations.apply)](auto) -> ScriptValue {
        if (std::exchange(applied, true)) throw std::runtime_error("Duplicate pack event effect");
        apply();
        return {};
    };
    const auto next = [deadline = std::move(operations.deadline)](std::int64_t date) -> ScriptValue {
        if (date <= 0 || date > UINT32_MAX) throw std::runtime_error("Invalid recurring event date");
        return std::int64_t(deadline(static_cast<std::uint32_t>(date)));
    };
    actions.push_back({operations.effectName, {}, Nil, effect});
    actions.push_back({operations.deadlineName, {Integer}, Integer, [next](auto args) -> ScriptValue {
        return next(std::get<std::int64_t>(args[0]));
    }});
    if (legacy) {
        actions.push_back({"apply", {}, Nil, effect});
        actions.push_back({"next_deadline", {}, Integer,
            [next, &applied = operations.applied, date = event.date](auto) -> ScriptValue {
                if (!applied) throw std::runtime_error("Recurring deadline requires the event effect");
                return next(date);
            }});
    }
}

std::unique_ptr<BehaviorInstance> activateRecentHacks(const ContentSet &content,
        std::vector<ScriptHostFunction> hosts, ScriptCancellation cancellation) {
    const auto selected = content.behavior(recentHackTarget);
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *name, std::vector<ScriptKind> arguments, ScriptKind result) {
        const auto at = exports.find(name);
        return at != exports.end() && at->second.arguments == arguments && at->second.result == result;
    };
    using enum ScriptKind;
    const bool batch = exports.contains("update_hosts");
    const bool single = exports.contains("update");
    if (!selected.requirements.contains("recent-hacks-v1") || selected.declaration.stateSchema ||
        exports.size() != 1u + batch + single || (!batch && !single) ||
        !matches("next_deadline", {Integer, Integer, Integer, Integer, Boolean}, Integer) ||
        (single && !matches("update", {Integer, Integer, Integer, Integer}, Nil)) ||
        (batch && !matches("update_hosts", {Integer, Integer}, Nil)))
        throw std::runtime_error("Invalid recent-hack rule contract");
    return content.activate(recentHackTarget, std::move(hosts), std::move(cancellation));
}

std::int32_t recentHackInteger(const ScriptValue &input) {
    const auto value = std::get<std::int64_t>(input);
    if (value < INT32_MIN || value > INT32_MAX) throw std::runtime_error("Invalid recent-hack rule integer");
    return static_cast<std::int32_t>(value);
}

ScriptHostFunction calendarDateBinding(const bool &invoking) {
    using enum ScriptKind;
    return {"date", std::vector(6, Integer), Integer, [&invoking](std::span<const ScriptValue> args) -> ScriptValue {
        if (!invoking) throw std::runtime_error("Calendar conversion requires a deadline invocation");
        const auto field = [&](std::size_t index) {
            const auto value = std::get<std::int64_t>(args[index]);
            if (value < INT32_MIN || value > INT32_MAX) throw std::runtime_error("Invalid calendar field");
            return static_cast<std::int32_t>(value);
        };
        const auto chosen = GameDate::fromFields({field(0), field(1), field(2), field(3), field(4), field(5)});
        if (!chosen) throw std::runtime_error("Invalid deadline date");
        return std::int64_t(chosen->seconds());
    }};
}

std::array<ScriptValue, 5> calendarDeadlineInputs(std::uint32_t date, bool initial) {
    const auto fields = GameDate(date).fields();
    return {std::int64_t(date), std::int64_t(fields.year), std::int64_t(fields.month),
            std::int64_t(fields.day), initial};
}

struct ScheduleId {
    std::string_view owner, name;
};

std::optional<ScheduleId> resolveScheduleId(std::string_view id, std::string_view defaultOwner,
                                           std::string_view provider) {
    const auto separator = id.find(':');
    const auto owner = separator == id.npos ? defaultOwner : id.substr(0, separator);
    const auto name = separator == id.npos ? id : id.substr(separator + 1);
    const auto providerOwner = provider.substr(0, provider.find(':'));
    if ((owner != defaultOwner && owner != providerOwner) || name.empty() || name.find(':') != name.npos)
        return {};
    return ScheduleId{owner, name};
}

std::int64_t eventCadence(const ContentSet &content, std::string_view target, std::uint32_t date,
                          bool initial, bool calendarAllowed, bool initializesPhase, ScriptCancellation cancellation) {
    using enum ScriptKind;
    const auto exportName = initializesPhase ? "initialize" : "next_deadline";
    const auto provider = content.behavior(target);
    const auto deadline = provider.declaration.exports.find(exportName);
    if (provider.declaration.stateSchema || deadline == provider.declaration.exports.end() ||
        deadline->second.result != Integer)
        throw std::runtime_error("Invalid event cadence");
    const auto &arguments = deadline->second.arguments;
    const bool calendar = calendarAllowed && !initializesPhase &&
        arguments == std::vector{Integer, Integer, Integer, Integer, Boolean};
    if (!calendar && arguments != std::vector{Integer, Boolean})
        throw std::runtime_error("Invalid event cadence");

    bool invoking = false;
    std::vector<ScriptHostFunction> bindings;
    if (calendar) bindings.push_back(calendarDateBinding(invoking));
    auto cadence = content.activate(target, std::move(bindings), cancellation);
    const std::array<ScriptValue, 2> inputs{std::int64_t(date), initial};
    invoking = true;
    const auto result = calendar
        ? cadence->invoke(exportName, calendarDeadlineInputs(date, initial), cancellation)
        : cadence->invoke(exportName, inputs, cancellation);
    const auto next = std::get<std::int64_t>(result);
    const bool invalidCadence = next == 0 || next < date || ((!initial || calendar) && next == date);
    if (next < 0 || next > UINT32_MAX || (!initializesPhase && invalidCadence))
        throw std::runtime_error("Invalid event deadline");
    return next;
}

std::uint32_t recentHackDeadline(const ContentSet &content, std::uint32_t date, bool initial,
                                ScriptCancellation cancellation) {
    bool invoking = false;
    auto rule = activateRecentHacks(content, {calendarDateBinding(invoking)}, cancellation);
    const auto args = calendarDeadlineInputs(date, initial);
    invoking = true;
    const auto next = std::get<std::int64_t>(rule->invoke("next_deadline", args, cancellation));
    if (next <= date || next > UINT32_MAX) throw std::runtime_error("Recent-hack deadline did not advance");
    return static_cast<std::uint32_t>(next);
}

class RecentHackCounters {
public:
    enum class Publication { Immediate, Staged };

    explicit RecentHackCounters(SessionState &candidate, Publication publication = Publication::Immediate)
        : _candidate(candidate), _publication(publication) {
        if (!candidate.companyWorld) throw std::runtime_error("Recent-hack update requires canonical computers");
        _computers.reserve(candidate.companyWorld->computers.size());
        for (const auto &computer : candidate.companyWorld->computers) {
            const auto host = std::ranges::find(candidate.hosts, computer.address, &SessionHost::address);
            if (host == candidate.hosts.end()) throw std::runtime_error("Recent-hack computer has no canonical host");
            _computers.push_back({static_cast<std::size_t>(host - candidate.hosts.begin()), computer.address});
        }
    }

    std::size_t size() const { return _computers.size(); }
    bool changed() const { return _changed; }
    std::size_t pendingCount() const { return _pending.size(); }
    bool finished() const { return _next == _pending.size(); }

    const RecentHacks &read(std::int64_t index) {
        const auto &current = at(index);
        const auto &entry = _computers[index - 1];
        return entry.pending ? *entry.pending : current;
    }

    void write(std::int64_t index, RecentHacks counters) {
        auto &target = at(index);
        auto &entry = _computers[index - 1];
        if (entry.written) throw std::runtime_error("Duplicate recent-hack counters");
        if (_publication == Publication::Staged) {
            _pending.push_back({index, target, counters});
            entry.pending = counters;
        } else {
            target = counters;
        }
        entry.written = true;
        _changed = true;
    }

    void applyNext() {
        if (finished()) throw std::runtime_error("No prepared recent-hack counters remain");
        const auto &change = _pending[_next];
        auto &target = at(change.index);
        if (target != change.before) throw std::runtime_error("Prepared recent-hack counters have changed");
        target = change.after;
        ++_next;
    }

private:
    RecentHacks &at(std::int64_t index) {
        if (index <= 0 || std::uint64_t(index) > _computers.size())
            throw std::runtime_error("Invalid recent-hack computer index");
        const auto &entry = _computers[index - 1];
        auto &host = _candidate.hosts.at(entry.slot);
        if (host.address != entry.address)
            throw std::runtime_error("Recent-hack computer changed during dispatch");
        return host.recentHacks;
    }

    struct Computer {
        std::size_t slot;
        std::string address;
        bool written = false;
        std::optional<RecentHacks> pending{};
    };
    struct Change {
        std::int64_t index;
        RecentHacks before, after;
    };

    SessionState &_candidate;
    Publication _publication;
    std::vector<Computer> _computers;
    std::vector<Change> _pending;
    std::size_t _next = 0;
    bool _changed = false;
};

RecentHacks recentHackValues(std::span<const ScriptValue> args) {
    return {recentHackInteger(args[0]), recentHackInteger(args[1]), recentHackInteger(args[2])};
}

void addRecentHackCounterBindings(std::vector<ScriptHostFunction> &hosts,
                                  std::function<RecentHackCounters &(bool)> access) {
    using enum ScriptKind;
    const auto read = [access](auto field) {
        return [access, field](auto args) -> ScriptValue {
            return std::int64_t(access(false).read(std::get<std::int64_t>(args[0])).*field);
        };
    };
    hosts.push_back({"recent", {Integer}, Integer, read(&RecentHacks::recent)});
    hosts.push_back({"current_period", {Integer}, Integer, read(&RecentHacks::currentPeriod)});
    hosts.push_back({"previous_period", {Integer}, Integer, read(&RecentHacks::previousPeriod)});
    hosts.push_back({"set_counters", {Integer, Integer, Integer, Integer}, Nil, [access](auto args) -> ScriptValue {
        access(true).write(std::get<std::int64_t>(args[0]), recentHackValues(args.subspan(1)));
        return {};
    }});
}

void selectRecentHackCounters(const ContentSet &content, RecentHackCounters &computers, std::uint32_t date,
                              ScriptCancellation cancellation) {
    using enum ScriptKind;
    const std::int64_t day = GameDate(date).fields().day;
    bool invoking = false;
    if (content.behavior(recentHackTarget).declaration.exports.contains("update_hosts")) {
        std::vector<ScriptHostFunction> hosts;
        addRecentHackCounterBindings(hosts, [&](bool) -> RecentHackCounters & {
            if (!invoking) throw std::runtime_error("Recent-hack counters require an update invocation");
            return computers;
        });
        auto rule = activateRecentHacks(content, std::move(hosts), cancellation);
        invoking = true;
        rule->invoke("update_hosts", std::array<ScriptValue, 2>{day, std::int64_t(computers.size())}, cancellation);
        return;
    }

    std::optional<RecentHacks> after;
    auto rule = activateRecentHacks(content, {{"counters", {Integer, Integer, Integer}, Nil,
        [&](std::span<const ScriptValue> args) -> ScriptValue {
            if (!invoking || after) throw std::runtime_error("Recent-hack update requires one set of counters");
            after = recentHackValues(args);
            return {};
        }}}, cancellation);
    invoking = true;
    for (std::size_t index = 1; index <= computers.size(); ++index) {
        const auto &before = computers.read(index);
        const std::array<ScriptValue, 4> args{day, std::int64_t(before.recent), std::int64_t(before.currentPeriod),
            std::int64_t(before.previousPeriod)};
        after.reset();
        rule->invoke("update", args, cancellation);
        if (!after) throw std::runtime_error("Recent-hack rule omitted counters");
        computers.write(index, *after);
    }
}

void updateRecentHacks(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) {
    RecentHackCounters counters(candidate);
    selectRecentHackCounters(content, counters, candidate.date, cancellation);
}

std::optional<std::uint32_t> legacyOpeningDeadline(const ContentSet &content, const SessionState &state,
                                                  std::string_view event, bool initial,
                                                  const ScriptCancellation &cancellation) {
    if (event == "company-growth") return companyGrowthDeadline(content, state.date, initial, cancellation);
    if (event == "mission-generation") return MissionGeneration(content, cancellation).nextDeadline(state.date, initial);
    if (event == "recent-hack-check") return recentHackDeadline(content, state.date, true, cancellation);
    if (event == "security-reset") return SecurityResetRule(content, cancellation).nextDeadline(state.date, initial);
    if (event == "mission-due-check") return fineExpiryInitialDeadline(content, state.date, initial, cancellation);
    if (event == "npc-dispatch") return NpcMissionDispatchRule(content, cancellation).nextDeadline(state.date, initial);
    if (event == "membership-fee") return membershipFeeDeadline(content, state.date, true, cancellation);
    if (event == "offer-expiry") return MissionExpiry(content, cancellation).nextDeadline(state.date, initial);
    if (event == loanInterestEventName) return state.loanInterestNext;
    throw std::runtime_error("Unknown legacy opening event");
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
    queue.selectInsertion(content);
    struct OpeningEvent {
        std::string_view name;
        std::string_view statelessFeature;
        bool hasInputs;
    };
    const bool companyWorld = state.companyWorld.has_value();
    const bool npcWorld = state.npcWorld.has_value();
    const bool membershipData = membershipFeeFactsKnown(state);
    constexpr std::string_view fineDueEvent = "mission-due-check";
    const bool finePhaseKnown = queue.missionDueEnabled.has_value();
    constexpr std::string_view baseOwner = "hacker-elite";
    const auto hasPackEvent = [&](std::string_view owner, std::string_view name) {
        return std::ranges::any_of(queue.events, [&](const auto &event) {
            return isStatelessPackEvent(event, owner, name);
        });
    };
    std::optional<bool> growthAllowed;
    const auto growthSeedAllowed = [&] {
        if (!growthAllowed)
            growthAllowed = !hasPackEvent(baseOwner, "company-growth") &&
                companyGrowthSeedAllowed(content, state, cancellation);
        return *growthAllowed;
    };
    constexpr std::string_view target = "hacker-elite:world.schedule";
    const auto selected = content.behavior(target);
    const auto &contract = selected.declaration;
    const auto prepare = contract.exports.find("prepare");
    if (contract.stateSchema || contract.exports.size() != 1 || prepare == contract.exports.end() ||
        !prepare->second.arguments.empty() || prepare->second.result != ScriptKind::Nil)
        throw std::runtime_error("Invalid world schedule rule");
    using enum ScriptKind;
    const bool selectsRegisteredEvents = selected.requirements.contains("world-schedule-stateless-v9");
    const bool selectsFromFacts = selectsRegisteredEvents || selected.requirements.contains("world-schedule-facts-v1");
    const bool selectsDeadlines = selectsRegisteredEvents || selected.requirements.contains("world-schedule-deadlines-v1");
    const bool seedsStateless = selectsRegisteredEvents || selected.requirements.contains("world-schedule-stateless-v1");
    const bool supportsCalendarCadence =
        selectsRegisteredEvents || selected.requirements.contains("world-schedule-stateless-v7");

    const auto legacyEvents = [&]() -> std::vector<OpeningEvent> {
        if (selectsRegisteredEvents) return {};
        return {
            {"company-growth", "world-schedule-stateless-v1", companyGrowthFactsKnown(state)},
            {"mission-generation", "world-schedule-stateless-v3", companyWorld},
            {"recent-hack-check", "world-schedule-stateless-v7", companyWorld},
            {"security-reset", "world-schedule-stateless-v4", true},
            {fineDueEvent, "world-schedule-stateless-v6", !finePhaseKnown},
            {"npc-dispatch", "world-schedule-stateless-v5", npcWorld},
            {"membership-fee", "world-schedule-stateless-v1", membershipData},
            {"offer-expiry", "world-schedule-stateless-v2", true},
            {loanInterestEventName, "world-schedule-stateless-v8", true},
        };
    }();
    const auto usesStatelessSeed = [&](const OpeningEvent &event) {
        return selected.requirements.contains(std::string(event.statelessFeature));
    };
    const auto findEvent = [&](std::string_view name) {
        return std::ranges::find(legacyEvents, name, &OpeningEvent::name);
    };
    const auto canSeed = [&](const OpeningEvent &event) {
        return event.hasInputs &&
            (selectsFromFacts || event.name != "company-growth" || growthSeedAllowed());
    };

    if (!selectsFromFacts) (void)growthSeedAllowed();
    bool usesLegacyRegistration = false;
    std::map<std::string_view, const OpeningEvent *> legacyMissing;
    for (const auto &event : legacyEvents) {
        if (usesStatelessSeed(event)) continue;
        usesLegacyRegistration = true;
        if (!hasPackEvent(baseOwner, event.name)) legacyMissing.emplace(event.name, &event);
    }
    const std::map<std::string_view, bool> facts{
        {"company-world", companyWorld},
        {"npc-world", npcWorld},
        {"membership-data", membershipData},
        {"fine-phase-unknown", !finePhaseKnown},
        {"new-world", newWorld},
    };
    struct Request {
        std::variant<const OpeningEvent *, PackEvent> event;
        std::uint32_t date;
    };
    std::vector<Request> requests;
    std::set<std::string, std::less<>> seededEvents;
    struct SeedTarget {
        std::string_view owner, name;
        std::string handler;
    };
    const auto missingStateless = [&](std::string_view id) -> std::optional<SeedTarget> {
        const auto resolved = resolveScheduleId(id, baseOwner, selected.provider);
        if (!seedsStateless || !resolved || !validStateKey(resolved->name)) return {};
        const auto [owner, name] = *resolved;
        if (owner == baseOwner) {
            const auto event = findEvent(name);
            if (event != legacyEvents.end() && !usesStatelessSeed(*event)) return {};
        }
        auto handler = std::string(owner) + ":events." + std::string(name);
        if (seededEvents.contains(handler) || !content.providers().contains(handler) || hasPackEvent(owner, name))
            return {};
        return SeedTarget{owner, name, std::move(handler)};
    };
    std::exception_ptr seedFailure;
    bool preparing = false;
    const auto verifyPhase = [&] {
        if (!preparing) throw std::runtime_error("World schedule is inactive");
    };
    std::vector<ScriptHostFunction> hosts;
    if (usesLegacyRegistration) {
        const auto requestedRegistration = [&](const ScriptValue &name) -> const OpeningEvent & {
            verifyPhase();
            const auto entry = legacyMissing.find(std::get<std::string>(name));
            if (entry == legacyMissing.end() || !canSeed(*entry->second))
                throw std::runtime_error("Unavailable world event registration");
            return *entry->second;
        };
        const auto registerArgs = selectsDeadlines ? std::vector{String, Integer} : std::vector{String};
        hosts.push_back({"register", registerArgs, Nil, [&, requestedRegistration](auto args) -> ScriptValue {
            const auto &event = requestedRegistration(args[0]);
            std::uint32_t date = 0;
            if (selectsDeadlines) {
                const auto chosen = std::get<std::int64_t>(args[1]);
                if (chosen < 0 || chosen > UINT32_MAX || (!chosen && event.name != fineDueEvent) ||
                    (event.name == loanInterestEventName && chosen != *state.loanInterestNext))
                    throw std::runtime_error("Invalid opening world event deadline");
                date = static_cast<std::uint32_t>(chosen);
            }
            legacyMissing.erase(event.name);
            requests.push_back({&event, date});
            return {};
        }});
        if (selectsDeadlines) {
            hosts.push_back({"deadline", {String, Boolean}, Integer, [&, requestedRegistration](auto args) -> ScriptValue {
                const auto &event = requestedRegistration(args[0]);
                try {
                    return std::int64_t(legacyOpeningDeadline(content, state, event.name, std::get<bool>(args[1]),
                                                              cancellation).value_or(0));
                } catch (const ScriptError &) {
                    seedFailure = std::current_exception();
                    throw;
                }
            }});
        }
    }
    if (selectsDeadlines) {
        hosts.push_back({"date", {}, Integer, [&](auto) -> ScriptValue {
            verifyPhase();
            return std::int64_t(state.date);
        }});
    }
    if (seedsStateless) {
        const auto openingDate = [&](std::span<const ScriptValue> args, bool initializesPhase) -> ScriptValue {
            verifyPhase();
            const auto id = resolveScheduleId(std::get<std::string>(args[0]), baseOwner, selected.provider);
            if (!id) throw std::runtime_error("Unavailable opening cadence");
            const auto target = std::string(id->owner) + ":" + std::string(id->name);
            try {
                return eventCadence(content, target, state.date, std::get<bool>(args[1]),
                                    supportsCalendarCadence, initializesPhase, cancellation);
            } catch (const ScriptError &) {
                seedFailure = std::current_exception();
                throw;
            }
        };
        hosts.push_back({"event_deadline", {String, Boolean}, Integer, [openingDate](auto args) {
            return openingDate(args, false);
        }});
        if (selectsRegisteredEvents || selected.requirements.contains("world-schedule-stateless-v6")) {
            hosts.push_back({"event_initial_date", {String, Boolean}, Integer, [openingDate](auto args) {
                return openingDate(args, true);
            }});
        }
        if (selectsRegisteredEvents || selected.requirements.contains("world-schedule-stateless-v8")) {
            hosts.push_back({"interest_deadline", {}, Integer, [&](auto) -> ScriptValue {
                verifyPhase();
                return std::int64_t(*state.loanInterestNext);
            }});
        }
        hosts.push_back({"seed_event", {String, String, Integer}, Nil, [&](auto args) -> ScriptValue {
            verifyPhase();
            auto seed = missingStateless(std::get<std::string>(args[0]));
            const auto &payload = std::get<std::string>(args[1]);
            const auto date = std::get<std::int64_t>(args[2]);
            if (!seed || date < 0 || date > UINT32_MAX)
                throw std::runtime_error("Unavailable stateless opening event or deadline");
            const bool baseEvent = seed->owner == baseOwner;
            const auto event = baseEvent ? findEvent(seed->name) : legacyEvents.end();
            if (event != legacyEvents.end() && !canSeed(*event))
                throw std::runtime_error("Unavailable stateless opening event or deadline");
            const bool finePhase = baseEvent && seed->name == fineDueEvent;
            const bool interest = baseEvent && seed->name == loanInterestEventName;
            if (finePhase && finePhaseKnown)
                throw std::runtime_error("Opening cannot reset the fine-check phase");
            if ((finePhase || interest) && !payload.empty())
                throw std::runtime_error("Unexpected opening event payload");
            if (interest && (date == 0 || date != *state.loanInterestNext))
                throw std::runtime_error("Opening interest must keep its prepared deadline");
            if (!finePhase && !interest && (date == 0 || date < state.date))
                throw std::runtime_error("Opening event deadline precedes the session");
            seededEvents.insert(std::move(seed->handler));
            requests.push_back({PackEvent{std::string(seed->owner), std::string(seed->name), payload, true},
                                static_cast<std::uint32_t>(date)});
            return {};
        }});
    }
    if (selectsFromFacts) {
        hosts.push_back({"missing", {String}, Boolean, [&](auto args) -> ScriptValue {
            verifyPhase();
            const auto &name = std::get<std::string>(args[0]);
            return legacyMissing.contains(name) || missingStateless(name).has_value();
        }});
        hosts.push_back({"fact", {String}, Boolean, [&](auto args) -> ScriptValue {
            verifyPhase();
            const auto &name = std::get<std::string>(args[0]);
            if (name == "growth-seed-allowed") return growthSeedAllowed();
            const auto fact = facts.find(name);
            if (fact == facts.end()) throw std::runtime_error("Unknown world schedule fact");
            return fact->second;
        }});
    } else {
        hosts.push_back({"available", {String}, Boolean, [&](auto args) -> ScriptValue {
            verifyPhase();
            const auto entry = legacyMissing.find(std::get<std::string>(args[0]));
            return entry != legacyMissing.end() && canSeed(*entry->second);
        }});
    }
    auto rule = content.activate(target, std::move(hosts), cancellation);
    preparing = true;
    try {
        rule->invoke("prepare", {}, cancellation);
    } catch (...) {
        if (seedFailure) std::rethrow_exception(seedFailure);
        throw;
    }
    for (auto &[event, requestedDate] : requests) {
        if (auto *stateless = std::get_if<PackEvent>(&event)) {
            if (stateless->owner == baseOwner && stateless->name == fineDueEvent)
                queue.missionDueEnabled = requestedDate != 0;
            if (requestedDate) queue.insertPack(requestedDate, std::move(*stateless));
            continue;
        }
        const auto &legacy = *std::get<const OpeningEvent *>(event);
        auto date = requestedDate;
        if (!selectsDeadlines)
            date = legacyOpeningDeadline(content, state, legacy.name, newWorld, cancellation).value_or(0);
        if (legacy.name == fineDueEvent) queue.missionDueEnabled = date != 0;
        if (!date) continue;
        queue.insertPack(date, {"hacker-elite", std::string(legacy.name), "", true});
    }
    selectPlotSceneDispatch(content, queue);
    preparePackSimulations(content, queue, state.date, cancellation);
    if (cancellation && cancellation->load()) throw std::runtime_error("World schedule preparation cancelled");
    result.loanInterestNext = result.worldSchedule->firstLoanInterestDeadline();
    result.validate(content);
    return result;
}

class SessionSecurity::ScheduledDispatch {
public:
    ScheduledDispatch(SessionSecurity &security, SessionState &after, std::vector<SecurityBreachObservation> &breaches,
                      const CaughtPlayerDisconnect &disconnectPlayer, const CompanyWorldSource &source,
                      LoanInterestAccounts interestAccounts)
        : _security(security), _after(after), _breaches(breaches), _disconnectPlayer(disconnectPlayer),
          _interestAccounts(interestAccounts), _schedule(detachSchedule(after)), _source(source) {
        _schedule.selectInsertion(*_security._content);
    }

    EventEffects run();

private:
    friend class SessionSecurity;
    static WorldSchedule detachSchedule(SessionState &candidate);
    void sequenceBatches(std::span<const WorldEvent> firstBatch);
    void dispatchDue(std::span<const WorldEvent> due);
    void dispatchEvent(const WorldEvent &event);
    void evaluate(const WorldEvent &event);
    void addNpcAttemptBindings(std::vector<ScriptHostFunction> &actions, const WorldEvent &event, bool staged,
                               bool &npcAttempted, std::optional<NpcAttemptObservation> &pendingNpcAttempt);
    void addLoanInterestBindings(std::vector<ScriptHostFunction> &actions, const WorldEvent &event, bool available, bool staged,
                                 std::optional<BankLoanInterest::Settlement> &pending,
                                 std::optional<std::uint32_t> &nextDeadline);
    void addHardwareDeliveryBindings(std::vector<ScriptHostFunction> &actions, const WorldEvent &event,
                                     const ResolvedBehavior &handler, const std::string &target,
                                     std::optional<bool> &requiredEffect, std::optional<HardwareDeliveryText> &deliveryText,
                                     bool &installStaged, std::optional<PreparedHardwareDelivery> &preparedDelivery);
    void addGatewayExchangeBindings(std::vector<ScriptHostFunction> &actions, const WorldEvent &event,
                                    const ResolvedBehavior &handler, const std::string &target,
                                    std::optional<bool> &requiredEffect, bool &exchangeStaged);
    void addGatewaySeizureBindings(std::vector<ScriptHostFunction> &actions, const WorldEvent &event,
                                   const ResolvedBehavior &handler, const std::string &target,
                                   std::optional<bool> &requiredEffect, std::optional<GatewaySeizureOutcome> &prepared);
    void addPlotSceneBindings(std::vector<ScriptHostFunction> &actions, PlotScene scene, bool staged,
                              std::optional<bool> &requiredEffect, std::optional<PreparedPlotScene> &pendingPlotScene);
    void publishPlotScene(PreparedPlotScene prepared);
    void addBankRobberyBindings(std::vector<ScriptHostFunction> &actions, const WorldEvent &event, std::optional<bool> &requiredEffect);
    void addPersonLegalBindings(std::vector<ScriptHostFunction> &actions, const WorldEvent &event, std::optional<bool> &requiredEffect);
    bool missionExpiryAllowed(const SessionMission &mission, std::uint32_t deadline) const;
    NpcDispatchObservation stageNpcMission(const WorldEvent &event);
    void completeNpcMission(const WorldEvent &event, NpcDispatchObservation observation);
    NpcAttemptObservation stageNpcAttempt(std::string_view investigator);
    void completeNpcAttempt(const WorldEvent &event, NpcAttemptObservation observation);
    void warnGatewaySeizure(const GatewaySeizureEventData &payload);
    GatewaySeizureOutcome resolveGatewaySeizure(const GatewaySeizureEventData &payload);
    void applyGatewayEscape(const GatewaySeizureOutcome &outcome);
    void captureGatewayDisavowal(const GatewaySeizureEventData &payload, std::string producer, std::string key);
    std::size_t prepareMissionGeneration();
    void completeMissionGeneration(std::size_t previousPeople);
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

WorldSchedule SessionSecurity::ScheduledDispatch::detachSchedule(SessionState &candidate) {
    // Pending callbacks see a valid candidate without a half-detached queue.
    // The complete queue is validated and published with all of their effects.
    auto schedule = std::move(*candidate.worldSchedule);
    candidate.worldSchedule.reset();
    return schedule;
}

void SessionSecurity::ScheduledDispatch::dispatchDue(std::span<const WorldEvent> due) {
    if (due.empty()) return;
    if (std::ranges::any_of(due, [](const WorldEvent &event) { return !event.pack; }))
        throw std::runtime_error("World dispatch requires pack event identities");

    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.scheduler-order";
    const auto &content = *_security._content;
    const auto cancellation = _security._cancellation;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto operation = exports.find("order");
    if (selected.declaration.stateSchema || exports.size() != 1 || operation == exports.end() ||
        operation->second.arguments != std::vector{Integer} || operation->second.result != Nil)
        throw std::runtime_error("Invalid due world-event order contract");

    const auto indexOf = [due](auto args) {
        const auto index = std::get<std::int64_t>(args[0]);
        if (index < 1 || index > static_cast<std::int64_t>(due.size()))
            throw std::runtime_error("Due world-event order index is out of range");
        return static_cast<std::size_t>(index - 1);
    };
    const bool direct = selected.requirements.contains("world-scheduler-dispatch-v1");
    std::vector<std::size_t> legacyOrder;
    std::vector<bool> visited(due.size(), false);
    std::size_t count = 0;
    std::exception_ptr failure;
    auto rule = content.activate(target, {
        {"event_key", {Integer}, String, [&](auto args) -> ScriptValue {
            const auto &event = *due[indexOf(args)].pack;
            return event.owner + ":" + event.name;
        }},
        {"event_deadline", {Integer}, Integer, [&](auto args) -> ScriptValue {
            return std::int64_t(due[indexOf(args)].date);
        }},
        {direct ? "dispatch_event" : "append_event", {Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto index = indexOf(args);
            if (visited[index]) throw std::runtime_error("Due world-event order repeats an index");
            visited[index] = true;
            ++count;
            if (!direct) {
                legacyOrder.push_back(index);
                return {};
            }
            try {
                dispatchEvent(due[index]);
            } catch (...) {
                failure = std::current_exception();
                throw;
            }
            return {};
        }},
    }, cancellation);
    const std::array<ScriptValue, 1> args{static_cast<std::int64_t>(due.size())};
    try {
        rule->invoke("order", args, cancellation);
    } catch (const ScriptError &) {
        if (failure) std::rethrow_exception(failure);
        throw;
    }
    if (count != due.size()) throw std::runtime_error("Due world-event order omits an event");
    for (const auto index : legacyOrder) dispatchEvent(due[index]);
}

void SessionSecurity::ScheduledDispatch::dispatchEvent(const WorldEvent &event) {
    const WorldDispatchTiming timing(event.pack->name);
    const bool preserveNpcFailure = isNpcAttemptEvent(event) ||
        isStatelessPackEvent(event, "hacker-elite", "npc-dispatch");
    try {
        evaluate(event);
    } catch (const ComputerDestructionNewsError &) {
        throw;
    } catch (const AllDeletionNewsError &) {
        throw;
    } catch (const ScriptError &error) {
        if (preserveNpcFailure) throw;
        throw ScriptError(error.reason, "Scheduled world event evaluation failed");
    } catch (...) {
        if (preserveNpcFailure) throw;
        throw std::runtime_error("Scheduled world event evaluation failed");
    }
}

void SessionSecurity::ScheduledDispatch::sequenceBatches(std::span<const WorldEvent> firstBatch) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.scheduler-flow";
    const auto &content = *_security._content;
    const auto cancellation = _security._cancellation;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto operation = exports.find("run");
    if (selected.declaration.stateSchema || exports.size() != 1 || operation == exports.end() ||
        !operation->second.arguments.empty() || operation->second.result != Nil)
        throw std::runtime_error("Invalid world scheduler flow contract");

    const auto remaining = _schedule.events.size();
    unsigned batches = 0;
    bool consulted = false;
    std::exception_ptr failure;
    const auto checked = [&](auto action) {
        return [&, action](auto) -> ScriptValue {
            try {
                return action();
            } catch (...) {
                failure = std::current_exception();
                throw;
            }
        };
    };
    try {
        auto flow = content.activate(target, {
            {"dispatch_batch", {}, Nil, checked([&]() -> ScriptValue {
                switch (++batches) {
                case 1:
                    dispatchDue(firstBatch);
                    break;
                case 2:
                    dispatchDue(_schedule.detachDue(_after.date));
                    break;
                default:
                    throw std::runtime_error("World scheduler flow exceeds two batches");
                }
                return {};
            })},
            {"follow_up_requested", {}, Boolean, checked([&] {
                if (batches != 1 || std::exchange(consulted, true))
                    throw std::runtime_error("World scheduler flow consulted the pass rule out of sequence");
                const std::array<ScriptValue, 2> counts{std::int64_t(remaining), std::int64_t(_schedule.events.size())};
                auto rule = content.activate("hacker-elite:world.scheduler-pass", {}, cancellation);
                return rule->invoke("second_pass", counts, cancellation);
            })},
        }, cancellation);
        flow->invoke("run", {}, cancellation);
    } catch (const ScriptError &error) {
        if (failure) std::rethrow_exception(failure);
        throw ScriptError(error.reason, "World scheduler flow evaluation failed");
    }
    if (batches == 0) throw std::runtime_error("World scheduler flow omitted the first batch");
}

SessionSecurity::EventEffects SessionSecurity::ScheduledDispatch::run() {
    const auto due = _schedule.detachDue(_after.date);
    if (!due.empty()) sequenceBatches(due);
    _after.loanInterestNext = _schedule.firstLoanInterestDeadline();
    _after.worldSchedule = std::move(_schedule);
    if (_after.obituary) _after.speed = 0;
    _after.validate(*_security._content);
    return std::move(_effects);
}

void SessionSecurity::ScheduledDispatch::addNpcAttemptBindings(
    std::vector<ScriptHostFunction> &actions, const WorldEvent &event, bool staged,
    bool &npcAttempted, std::optional<NpcAttemptObservation> &pendingNpcAttempt) {
    using enum ScriptKind;
    const auto investigator = npcAttemptInvestigator(event);
    const auto prepare = [this, &npcAttempted, investigator](std::string_view name) {
        if (name != investigator) throw std::runtime_error("NPC attempt requires the saved investigator");
        if (std::exchange(npcAttempted, true)) throw std::runtime_error("Duplicate pack event effect");
        return stageNpcAttempt(name);
    };
    const auto attempt = [this, &event, prepare](std::string_view name) -> ScriptValue {
        completeNpcAttempt(event, prepare(name));
        return {};
    };
    actions.push_back({"attempt_npc_mission", {String}, Nil, [attempt](auto args) {
        return attempt(std::get<std::string>(args[0]));
    }});
    actions.push_back({"apply", {}, Nil, [attempt, investigator](auto) { return attempt(investigator); }});
    if (staged) {
        actions.push_back({"prepare_npc_attempt", {String}, Boolean, [prepare, &pendingNpcAttempt](auto args) -> ScriptValue {
            pendingNpcAttempt.emplace(prepare(std::get<std::string>(args[0])));
            return pendingNpcAttempt->consumed;
        }});
        actions.push_back({"complete_npc_attempt", {Boolean}, Nil, [this, &event, &pendingNpcAttempt](auto args) -> ScriptValue {
            if (!pendingNpcAttempt || pendingNpcAttempt->consumed != std::get<bool>(args[0]))
                throw std::runtime_error("NPC attempt completion requires the selected queue-head outcome");
            completeNpcAttempt(event, std::move(*pendingNpcAttempt));
            pendingNpcAttempt.reset();
            return {};
        }});
    }
}

void SessionSecurity::ScheduledDispatch::addLoanInterestBindings(
    std::vector<ScriptHostFunction> &actions, const WorldEvent &event, bool available, bool staged,
    std::optional<BankLoanInterest::Settlement> &pending, std::optional<std::uint32_t> &nextDeadline) {
    const bool legacy = isStatelessPackEvent(event, "hacker-elite", loanInterestEventName);
    if (!legacy && !available) return;

    using enum ScriptKind;
    const auto prepare = [this, &pending, &nextDeadline, deadline = event.date](auto) -> ScriptValue {
        if (pending || nextDeadline) throw std::runtime_error("Duplicate pack event effect");
        pending.emplace(_security._interest.stageEvent(_after, deadline, _interestAccounts));
        return std::int64_t(pending->nextDeadline());
    };
    const auto settle = [this, &pending, &nextDeadline](auto) -> ScriptValue {
        if (!pending) throw std::runtime_error("Loan interest requires one staged settlement");
        const auto next = pending->nextDeadline();
        _security._interest.settleEvent(_after, std::move(*pending));
        pending.reset();
        nextDeadline = next;
        return {};
    };
    if (staged) {
        actions.push_back({"prepare_loan_interest", {}, Integer, prepare});
        actions.push_back({"settle_loan_interest", {}, Nil, settle});
        return;
    }

    const auto charge = [prepare, settle](auto args) -> ScriptValue {
        auto next = prepare(args);
        settle(args);
        return next;
    };
    actions.push_back({"charge_loan_interest", {}, Integer, charge});
    if (legacy) {
        actions.push_back({"apply", {}, Nil, [charge](auto args) -> ScriptValue {
            (void)charge(args);
            return {};
        }});
        actions.push_back({"next_deadline", {}, Integer, [&nextDeadline](auto) -> ScriptValue {
            if (!nextDeadline) throw std::runtime_error("Interest deadline requires the event effect");
            return std::int64_t(*nextDeadline);
        }});
    }
}

void SessionSecurity::ScheduledDispatch::addHardwareDeliveryBindings(std::vector<ScriptHostFunction> &actions,
    const WorldEvent &event, const ResolvedBehavior &handler, const std::string &target,
    std::optional<bool> &requiredEffect, std::optional<HardwareDeliveryText> &deliveryText,
    bool &installStaged, std::optional<PreparedHardwareDelivery> &preparedDelivery) {
    auto &applied = requiredEffect.emplace(false);
    using enum ScriptKind;
    const auto order = hardwareEventOrder(event);
    const auto category = hardwareKindName(order.kind);
    const bool warning = isHardwareWarningEvent(event);
    const bool authoredWarning = warning && handler.requirements.contains("hardware-warning-notice-v1");
    const bool authoredInstall = !warning && handler.requirements.contains("hardware-install-notice-v1");
    const auto noticeText = [](auto args) {
        return HardwareDeliveryText{std::get<std::string>(args[0]), std::get<std::string>(args[1]),
                                    std::get<std::string>(args[2]), std::get<std::string>(args[3])};
    };
    if (authoredWarning) {
        actions.push_back({"warning_notice", {String, String, String, String}, Nil,
            [&deliveryText, &applied, noticeText](auto args) -> ScriptValue {
                if (deliveryText || applied) throw std::runtime_error("Hardware warning requires one notice before delivery");
                deliveryText = noticeText(args);
                return {};
            }});
    }
    if (authoredInstall) {
        actions.push_back({"installation_notice", {String, String, String, String}, Nil,
            [this, target, order, &installStaged, &applied, &preparedDelivery, &deliveryText, noticeText](auto args) -> ScriptValue {
                if (applied || deliveryText || (!installStaged && !preparedDelivery))
                    throw std::runtime_error("Installation requires one notice after its effect");
                if (preparedDelivery) {
                    deliveryText = noticeText(args);
                    return {};
                }
                appendHardwareDeliveryNotice(_after, order, target, noticeText(args));
                applied = true;
                return {};
            }});
    }
    const auto deliver = [this, &applied, &event, &deliveryText, &installStaged, &preparedDelivery, target, order,
                          authoredWarning, authoredInstall]() -> ScriptValue {
        if (authoredWarning && !deliveryText) throw std::runtime_error("Missing hardware warning notice");
        if (applied || installStaged || preparedDelivery) throw std::runtime_error("Duplicate pack event effect");
        const auto outcome = deliverHardware(*_security._content, _after, event, _security._resources,
                                             _security._cancellation);
        if (authoredInstall) {
            installStaged = true;
            return outcome == HardwareDeliveryOutcome::Refunded;
        }
        if (deliveryText)
            appendHardwareDeliveryNotice(_after, order, target, *deliveryText);
        else
            appendLegacyHardwareDeliveryNotice(_after, order, outcome);
        applied = true;
        return {};
    };
    actions.push_back({"hardware_warning", {}, Boolean, [warning](auto) -> ScriptValue { return warning; }});
    actions.push_back({"order_kind", {}, String, [category](auto) -> ScriptValue { return std::string(category); }});
    actions.push_back({"order_amount", {}, Integer, [order](auto) -> ScriptValue { return std::int64_t(order.amount); }});
    actions.push_back({"order_price", {}, Integer, [order](auto) -> ScriptValue { return std::int64_t(order.price); }});
    const auto checkOrder = [order, category](auto args) {
        if (std::get<std::string>(args[0]) != category || std::get<std::int64_t>(args[1]) != order.amount ||
            std::get<std::int64_t>(args[2]) != order.price)
            throw std::runtime_error("Hardware delivery requires the saved order");
    };
    actions.push_back({warning ? "warn_hardware_order" : "install_hardware_order",
        {String, Integer, Integer}, authoredInstall ? Boolean : Nil,
        [deliver, checkOrder](auto args) -> ScriptValue {
            checkOrder(args);
            return deliver();
        }});
    if (handler.requirements.contains("hardware-delivery-effects-v1")) {
        actions.push_back({"prepare_hardware_delivery", {String, Integer, Integer}, Boolean,
            [this, &event, &preparedDelivery, &applied, &installStaged, checkOrder](auto args) -> ScriptValue {
                checkOrder(args);
                if (applied || installStaged || preparedDelivery) throw std::runtime_error("Duplicate pack event effect");
                preparedDelivery.emplace(*_security._content, _after, event, _security._resources, _security._cancellation);
                return preparedDelivery->outcome() == HardwareDeliveryOutcome::Refunded;
            }});
        actions.push_back({"complete_hardware_delivery", {}, Nil,
            [this, &preparedDelivery, &deliveryText, &applied, order, target](auto) -> ScriptValue {
                if (applied || !preparedDelivery || !deliveryText)
                    throw std::runtime_error("Hardware delivery completion requires a prepared outcome and notice");
                preparedDelivery->apply(*_security._content, _after, _security._cancellation);
                appendHardwareDeliveryNotice(_after, order, target, *deliveryText);
                applied = true;
                return {};
            }});
    }
    if (!authoredInstall)
        actions.push_back({"apply", {}, Nil, [deliver](auto) { return deliver(); }});
}

void SessionSecurity::ScheduledDispatch::addGatewayExchangeBindings(std::vector<ScriptHostFunction> &actions,
    const WorldEvent &event, const ResolvedBehavior &handler, const std::string &target,
    std::optional<bool> &requiredEffect, bool &exchangeStaged) {
    auto &applied = requiredEffect.emplace(false);
    using enum ScriptKind;
    const auto order = gatewayExchangeOrder(event);
    const bool authoredNotice = handler.requirements.contains("gateway-ready-notice-v1");
    const auto stage = [this, &event] {
        stageGatewayExchange(*_security._content, _after, event, _security._cancellation);
    };
    const auto sendNotice = [this, target](std::span<const ScriptValue> args) {
        const auto field = [&target](const ScriptValue &key) {
            return SessionText{target, std::get<std::string>(key), {}};
        };
        appendActorNotice(_after, PlayerActor{}, {"Uplink Corporation", field(args[0]), field(args[1]), field(args[2])});
    };
    const auto checkDefinition = [name = order.definition](const ScriptValue &definition) {
        if (std::get<std::string>(definition) != name)
            throw std::runtime_error("Gateway exchange requires the saved definition");
    };
    actions.push_back({"exchange_definition", {}, String, [name = order.definition](auto) -> ScriptValue { return name; }});
    actions.push_back({"exchange_cpu_limit", {}, Integer,
        [limit = order.maxCpus](auto) -> ScriptValue { return std::int64_t(limit); }});
    actions.push_back({"exchange_memory_limit", {}, Integer,
        [limit = order.maxMemory](auto) -> ScriptValue { return std::int64_t(limit); }});
    actions.push_back({"exchange_security_limit", {}, Integer,
        [limit = order.maxSecurity](auto) -> ScriptValue { return std::int64_t(limit); }});
    actions.push_back({"exchange_value", {}, Integer, [value = order.value](auto) -> ScriptValue { return std::int64_t(value); }});
    if (handler.requirements.contains("gateway-ready-effects-v1")) {
        actions.push_back({"stage_gateway_exchange", {String}, Nil,
            [&exchangeStaged, stage, checkDefinition](auto args) -> ScriptValue {
                checkDefinition(args[0]);
                if (exchangeStaged) throw std::runtime_error("Duplicate pack event effect");
                stage();
                exchangeStaged = true;
                return {};
            }});
        actions.push_back({"send_gateway_ready_notice", {String, String, String}, Nil,
            [&exchangeStaged, &applied, sendNotice](auto args) -> ScriptValue {
                if (applied || !exchangeStaged)
                    throw std::runtime_error("A Gateway Ready notice requires one staged exchange");
                sendNotice(args);
                applied = true;
                return {};
            }});
        return;
    }

    const auto deliver = [this, &applied, stage, sendNotice](std::span<const ScriptValue> notice) -> ScriptValue {
        if (applied) throw std::runtime_error("Duplicate pack event effect");
        stage();
        if (notice.empty())
            sendLegacyGatewayReadyNotice(*_security._content, _after, _security._cancellation);
        else
            sendNotice(notice);
        applied = true;
        return {};
    };
    const auto deliveryArgs = authoredNotice ? std::vector(4, String) : std::vector{String};
    actions.push_back({"deliver_gateway_exchange", deliveryArgs, Nil,
        [deliver, checkDefinition](auto args) -> ScriptValue {
            checkDefinition(args[0]);
            return deliver(args.subspan(1));
        }});
    if (!authoredNotice)
        actions.push_back({"apply", {}, Nil, [deliver](auto) { return deliver({}); }});
}

void SessionSecurity::ScheduledDispatch::addGatewaySeizureBindings(std::vector<ScriptHostFunction> &actions,
    const WorldEvent &event, const ResolvedBehavior &handler, const std::string &target,
    std::optional<bool> &requiredEffect, std::optional<GatewaySeizureOutcome> &prepared) {
    auto &applied = requiredEffect.emplace(false);
    using enum ScriptKind;
    const auto &payload = event.seizure.value();
    const bool warning = isGatewaySeizureWarningEvent(event);
    const bool scriptedEffects = handler.requirements.contains("gateway-seizure-effects-v1");
    const auto checkIdentity = [&payload](auto args) {
        if (std::get<std::string>(args[0]) != payload.name || std::get<std::int64_t>(args[1]) != payload.gatewayId)
            throw std::runtime_error("Gateway seizure requires the saved subject and gateway");
    };
    actions.push_back({"seizure_warning", {}, Boolean, [warning](auto) -> ScriptValue { return warning; }});
    actions.push_back({"seizure_subject", {}, String, [&payload](auto) -> ScriptValue { return payload.name; }});
    actions.push_back({"seizure_gateway_id", {}, Integer,
        [&payload](auto) -> ScriptValue { return std::int64_t(payload.gatewayId); }});
    if (scriptedEffects && !warning) {
        actions.push_back({"prepare_gateway_seizure", {String, Integer}, String,
            [this, &prepared, &payload, checkIdentity](auto args) -> ScriptValue {
                checkIdentity(args);
                if (prepared) throw std::runtime_error("Duplicate Gateway seizure preparation");
                prepared = resolveGatewaySeizure(payload);
                switch (prepared->kind) {
                case GatewaySeizureKind::None: return std::string("none");
                case GatewaySeizureKind::Escaped: return std::string("escape");
                case GatewaySeizureKind::Disavowed: return std::string("disavow");
                }
                throw std::logic_error("Unknown Gateway seizure outcome");
            }});
        const auto requiresOutcome = [&prepared, &applied](GatewaySeizureKind kind) -> const GatewaySeizureOutcome & {
            if (applied || !prepared || prepared->kind != kind)
                throw std::runtime_error("Gateway seizure effect must match its prepared outcome");
            return *prepared;
        };
        actions.push_back({"finish_gateway_seizure", {}, Nil, [&applied, requiresOutcome](auto) -> ScriptValue {
            requiresOutcome(GatewaySeizureKind::None);
            applied = true;
            return {};
        }});
        actions.push_back({"apply_gateway_escape", {}, Nil, [this, &applied, requiresOutcome](auto) -> ScriptValue {
            applyGatewayEscape(requiresOutcome(GatewaySeizureKind::Escaped));
            applied = true;
            return {};
        }});
        actions.push_back({"capture_gateway_disavowal", {String}, Nil,
            [this, &applied, &payload, requiresOutcome, target](auto args) -> ScriptValue {
                requiresOutcome(GatewaySeizureKind::Disavowed);
                captureGatewayDisavowal(payload, target, std::get<std::string>(args[0]));
                applied = true;
                return {};
            }});
        return;
    }

    const auto apply = [this, &applied, &payload, warning]() -> ScriptValue {
        if (applied) throw std::runtime_error("Duplicate pack event effect");
        if (warning) {
            warnGatewaySeizure(payload);
        } else {
            const auto outcome = resolveGatewaySeizure(payload);
            if (outcome.kind == GatewaySeizureKind::Escaped)
                applyGatewayEscape(outcome);
            if (outcome.kind == GatewaySeizureKind::Disavowed)
                captureGatewayDisavowal(payload, std::string(gatewaySeizureTarget), "hacker-elite:seizure.disavowed.reason");
        }
        applied = true;
        return {};
    };
    actions.push_back({warning ? "warn_gateway_seizure" : "resolve_gateway_seizure", {String, Integer}, Nil,
        [apply, checkIdentity](auto args) -> ScriptValue {
            checkIdentity(args);
            return apply();
        }});
    if (!scriptedEffects)
        actions.push_back({"apply", {}, Nil, [apply](auto) { return apply(); }});
}

namespace {
class EventNotice {
public:
    void bind(std::vector<ScriptHostFunction> &actions, SessionState &state, const std::string &producer,
              bool namedArguments) {
        using enum ScriptKind;
        if (namedArguments) {
            actions.push_back({"notice_text", {String, String, String}, Nil,
                [this](auto args) -> ScriptValue {
                    addArgument(args, std::get<std::string>(args[2]));
                    return {};
                }});
            actions.push_back({"notice_integer", {String, String, Integer}, Nil,
                [this](auto args) -> ScriptValue {
                    addArgument(args, std::get<std::int64_t>(args[2]));
                    return {};
                }});
        }
        actions.push_back({"deliver_notice", {String, String, String}, Nil,
            [this, &state, producer](auto args) -> ScriptValue {
                _pending.from.behavior = _pending.subject.behavior = _pending.body.behavior = producer;
                _pending.from.key = std::get<std::string>(args[0]);
                _pending.subject.key = std::get<std::string>(args[1]);
                _pending.body.key = std::get<std::string>(args[2]);
                appendPlayerNotice(state, std::move(_pending.from), std::move(_pending.subject),
                                   std::move(_pending.body));
                _pending = {};
                return {};
            }});
    }

    void finish() const {
        if (!_pending.from.arguments.empty() || !_pending.subject.arguments.empty() ||
            !_pending.body.arguments.empty())
            throw std::runtime_error("Pack event left inbox notice arguments without delivery");
    }

private:
    void addArgument(std::span<const ScriptValue> args, MessageArgument value) {
        auto &field = mailTextField(_pending, std::get<std::string>(args[0]));
        addMailTextArgument(field, std::get<std::string>(args[1]), std::move(value));
    }

    MailResponse _pending;
};
}

void SessionSecurity::ScheduledDispatch::evaluate(const WorldEvent &event) {
    std::vector<ScriptHostFunction> actions;
    bool growthApplied = false;
    std::optional<CompanyGrowthPlan> companyGrowth;
    bool feeApplied = false;
    std::optional<MembershipFeePlan> membershipFee;
    bool recentHacksApplied = false;
    std::optional<RecentHackCounters> recentCounters;
    std::optional<RecentHackCounters> pendingRecentCounters;
    std::optional<BankLoanInterest::Settlement> pendingInterest;
    std::optional<std::uint32_t> interestDeadline;
    bool offerExpiryApplied = false;
    std::optional<MissionExpiryPlan> offerExpiry;
    bool generationApplied = false;
    std::optional<std::size_t> generationPeopleBefore;
    bool fineExpiryApplied = false;
    std::optional<FineExpiryPlan> fineExpiry;
    bool resetApplied = false;
    std::optional<PreparedReset> pendingReset;
    bool npcDispatchApplied = false;
    bool npcAttemptQueued = false;
    bool npcAttempted = false;
    std::optional<bool> expiryAllowed;
    std::optional<NpcAttemptObservation> pendingNpcAttempt;
    std::optional<NpcDispatchObservation> pendingNpcDispatch;
    EventNotice notice;
    std::optional<HardwareDeliveryText> deliveryText;
    bool installStaged = false;
    bool exchangeStaged = false;
    std::optional<bool> requiredEffect;
    std::optional<PreparedPlotScene> pendingPlotScene;
    std::optional<GatewaySeizureOutcome> seizureOutcome;
    std::optional<PreparedHardwareDelivery> preparedDelivery;
    if (event.pack->stateless) {
        const auto &content = *_security._content;
        const auto cancellation = _security._cancellation;
        const auto target = event.pack->owner + ":events." + event.pack->name;
        const auto handler = content.behavior(target);
        const bool sharedCadence = handler.requirements.contains("pack-event-cadence-v1");
        if (sharedCadence) {
            using enum ScriptKind;
            actions.push_back({"event_deadline", {String}, Integer,
                [&content, &event, cancellation, provider = handler.provider](auto args) -> ScriptValue {
                    const auto id = resolveScheduleId(std::get<std::string>(args[0]), event.pack->owner, provider);
                    if (!id) throw std::runtime_error("Unavailable recurring cadence");
                    const auto target = std::string(id->owner) + ":" + std::string(id->name);
                    try {
                        return eventCadence(content, target, event.date, false, true, false, cancellation);
                    } catch (const ScriptError &error) {
                        throw ScriptError(error.reason, "Scheduled event cadence failed: " + content.behavior(target).provider);
                    }
                }});
        }
        addLoanInterestBindings(actions, event, handler.requirements.contains("bank-loan-interest-v3"),
                                handler.requirements.contains("bank-loan-interest-staged-v1"),
                                pendingInterest, interestDeadline);
        if (isStatelessPackEvent(event, "hacker-elite", npcAttemptEventName))
            addNpcAttemptBindings(actions, event, handler.requirements.contains("npc-attempt-effects-v1"),
                                  npcAttempted, pendingNpcAttempt);
        if (const auto assignment = missionDeadlineAssignment(event)) {
            using enum ScriptKind;
            const auto mission = std::ranges::find(_after.missions, *assignment, &SessionMission::id);
            const auto check = [this, &expiryAllowed, mission, deadline = event.date](std::span<const ScriptValue>) -> ScriptValue {
                if (expiryAllowed) throw std::runtime_error("Duplicate assignment expiry evaluation");
                expiryAllowed = false;
                if (mission != _after.missions.end()) expiryAllowed = missionExpiryAllowed(*mission, deadline);
                return *expiryAllowed;
            };
            const auto remove = [this, &expiryAllowed, mission](std::span<const ScriptValue>) -> ScriptValue {
                if (!expiryAllowed.value_or(false)) throw std::runtime_error("Assignment expiry requires approval");
                _effects.expiredContributions.push_back(mission->id);
                _after.missions.erase(mission);
                expiryAllowed = false;
                return {};
            };
            actions.push_back({"expiry_allowed", {}, Boolean, check});
            actions.push_back({"expire_assignment", {}, Nil, remove});
            actions.push_back({"apply", {}, Nil, [check, remove](auto) -> ScriptValue {
                if (std::get<bool>(check({}))) remove({});
                return {};
            }});
        }
        if (isGatewayExchangeEvent(event))
            addGatewayExchangeBindings(actions, event, handler, target, requiredEffect, exchangeStaged);
        if (isHardwareOrderEvent(event))
            addHardwareDeliveryBindings(actions, event, handler, target, requiredEffect, deliveryText,
                                        installStaged, preparedDelivery);
        if (isBankRobberyEvent(event))
            addBankRobberyBindings(actions, event, requiredEffect);
        if (const auto scene = event.plotScene())
            addPlotSceneBindings(actions, *scene, handler.requirements.contains("plot-scene-effects-v1"),
                                 requiredEffect, pendingPlotScene);
        const bool namedNotice = handler.requirements.contains("pack-event-notice-v2");
        if (namedNotice || handler.requirements.contains("pack-event-notice-v1"))
            notice.bind(actions, _after, target, namedNotice);
        addRecurringEventBindings(actions, event,
            {"company-growth", handler.requirements.contains("company-growth-v1"),
             "grow_companies", "company_growth_deadline", growthApplied,
             [this, &content, cancellation] { applyMonthlyCompanyGrowth(content, _after, cancellation); },
             [&content, cancellation](auto date) { return companyGrowthDeadline(content, date, false, cancellation); }});
        if (handler.requirements.contains("company-growth-effects-v1")) {
            using enum ScriptKind;
            actions.push_back({"prepare_company_growth", {}, Integer, [this, &companyGrowth, &growthApplied, &content, cancellation](auto) -> ScriptValue {
                if (std::exchange(growthApplied, true)) throw std::runtime_error("Duplicate company growth preparation");
                companyGrowth.emplace(content, _after, cancellation);
                return std::int64_t(companyGrowth->size());
            }});
            const auto prepared = [&companyGrowth]() -> CompanyGrowthPlan & {
                if (!companyGrowth) throw std::runtime_error("Company growth effects require preparation");
                return *companyGrowth;
            };
            actions.push_back({"apply_company_growth", {}, Nil, [this, prepared](auto) -> ScriptValue {
                prepared().applyNext(_after);
                return {};
            }});
            actions.push_back({"publish_company_growth_rng", {}, Nil, [this, prepared](auto) -> ScriptValue {
                prepared().publishRandom(_after);
                return {};
            }});
        }
        addRecurringEventBindings(actions, event,
            {"membership-fee", handler.requirements.contains("membership-fee-v1"),
             "collect_membership_fee", "membership_fee_deadline", feeApplied,
             [this, &content, cancellation] { collectMembershipFee(content, _after, cancellation); },
             [&content, cancellation](auto date) { return membershipFeeDeadline(content, date, false, cancellation); }});
        if (handler.requirements.contains("membership-fee-effects-v1")) {
            using enum ScriptKind;
            actions.push_back({"prepare_membership_fee", {}, Integer, [this, &membershipFee, &feeApplied, &content, cancellation](auto) -> ScriptValue {
                if (std::exchange(feeApplied, true)) throw std::runtime_error("Duplicate membership fee preparation");
                membershipFee.emplace(content, _after, cancellation);
                return std::int64_t(membershipFee->size());
            }});
            actions.push_back({"apply_membership_fee_effect", {}, Nil, [this, &membershipFee, &content, cancellation](auto) -> ScriptValue {
                if (!membershipFee) throw std::runtime_error("Membership fee effects require preparation");
                membershipFee->applyNext(content, _after, cancellation);
                return {};
            }});
        }
        const auto applyRecentHacks = [this, &content, cancellation, &recentCounters] {
            if (recentCounters && recentCounters->changed())
                throw std::runtime_error("Recent-hack rule cannot follow direct writes");
            updateRecentHacks(content, _after, cancellation);
        };
        if (!sharedCadence) {
            addRecurringEventBindings(actions, event,
                {"recent-hack-check", handler.requirements.contains("recent-hacks-v1"),
                 "update_recent_hacks", "recent_hack_deadline", recentHacksApplied, applyRecentHacks,
                 [&content, cancellation](auto date) { return recentHackDeadline(content, date, false, cancellation); }});
        }
        if (handler.requirements.contains("recent-hack-event-counters-v1")) {
            using enum ScriptKind;
            const auto counters = [this, &recentCounters, &recentHacksApplied](bool write) -> RecentHackCounters & {
                if (write && recentHacksApplied)
                    throw std::runtime_error("Direct recent-hack writes cannot follow the selected rule");
                if (!recentCounters) recentCounters.emplace(_after);
                return *recentCounters;
            };
            addRecentHackCounterBindings(actions, counters);
            const auto observedDay = [this] { return GameDate(_after.date).fields().day; };
            actions.push_back({"recent_hack_day", {}, Integer, [observedDay](auto) -> ScriptValue {
                return std::int64_t(observedDay());
            }});
            const auto computerCount = [this] {
                if (!_after.companyWorld) throw std::runtime_error("Recent-hack update requires canonical computers");
                return std::int64_t(_after.companyWorld->computers.size());
            };
            actions.push_back({"recent_hack_count", {}, Integer, [computerCount](auto) -> ScriptValue {
                return computerCount();
            }});
            actions.push_back({"apply_recent_hack_rule", {Integer, Integer}, Nil,
                [observedDay, computerCount, applyRecentHacks, &recentHacksApplied](auto args) -> ScriptValue {
                    if (std::get<std::int64_t>(args[0]) != observedDay() ||
                        std::get<std::int64_t>(args[1]) != computerCount() || std::exchange(recentHacksApplied, true))
                        throw std::runtime_error("Invalid or duplicate recent-hack update");
                    applyRecentHacks();
                    return {};
                }});
        }
        if (handler.requirements.contains("recent-hack-effects-v1")) {
            using enum ScriptKind;
            actions.push_back({"prepare_recent_hack_updates", {}, Integer,
                [this, &recentCounters, &pendingRecentCounters, &recentHacksApplied, &content, cancellation](auto) -> ScriptValue {
                    if ((recentCounters && recentCounters->changed()) || std::exchange(recentHacksApplied, true))
                        throw std::runtime_error("Invalid or duplicate recent-hack update");
                    pendingRecentCounters.emplace(_after, RecentHackCounters::Publication::Staged);
                    selectRecentHackCounters(content, *pendingRecentCounters, _after.date, cancellation);
                    return std::int64_t(pendingRecentCounters->pendingCount());
                }});
            actions.push_back({"apply_recent_hack_update", {}, Nil, [&pendingRecentCounters](auto) -> ScriptValue {
                if (!pendingRecentCounters) throw std::runtime_error("Recent-hack effects require preparation");
                pendingRecentCounters->applyNext();
                return {};
            }});
        }
        addRecurringEventBindings(actions, event,
            {"offer-expiry", handler.requirements.contains("mission-expiry-v1"),
             "expire_offers", "offer_expiry_deadline", offerExpiryApplied,
             [this] {
                 auto expiry = _security._expiry.expire(_after);
                 _effects.agedComputerLogs |= expiry.logsChanged;
                 _after = std::move(expiry.state);
             },
             [this](auto date) { return _security._expiry.nextDeadline(date); }});
        if (handler.requirements.contains("offer-expiry-effects-v1")) {
            using enum ScriptKind;
            actions.push_back({"prepare_offer_expiry", {}, Nil, [this, &offerExpiry, &offerExpiryApplied](auto) -> ScriptValue {
                if (std::exchange(offerExpiryApplied, true)) throw std::runtime_error("Duplicate offer expiry preparation");
                offerExpiry.emplace(_security._expiry.prepare(_after));
                return {};
            }});
            const auto prepared = [&offerExpiry]() -> MissionExpiryPlan & {
                if (!offerExpiry) throw std::runtime_error("Offer expiry effects require preparation");
                return *offerExpiry;
            };
            actions.push_back({"prune_offer_expiry_logs", {}, Nil, [this, prepared](auto) -> ScriptValue {
                _effects.agedComputerLogs |= prepared().pruneLogs(_after);
                return {};
            }});
            actions.push_back({"prune_offer_expiry_news", {}, Nil, [this, prepared](auto) -> ScriptValue {
                prepared().pruneNews(_after);
                return {};
            }});
            actions.push_back({"remove_expired_offers", {}, Nil, [this, prepared](auto) -> ScriptValue {
                prepared().removeOffers(_after);
                _after.validate(*_security._content);
                return {};
            }});
        }
        addRecurringEventBindings(actions, event,
            {"mission-generation", missionGenerationVersion(handler.requirements) != 0,
             "generate_mission_offer", "mission_generation_deadline", generationApplied,
             [this] { completeMissionGeneration(prepareMissionGeneration()); },
             [this](auto date) { return _security._generation.nextDeadline(date); }});
        if (handler.requirements.contains("mission-generation-effects-v1")) {
            using enum ScriptKind;
            actions.push_back({"prepare_mission_generation", {}, Nil, [this, &generationApplied, &generationPeopleBefore](auto) -> ScriptValue {
                if (std::exchange(generationApplied, true)) throw std::runtime_error("Duplicate mission generation preparation");
                generationPeopleBefore = prepareMissionGeneration();
                return {};
            }});
            actions.push_back({"complete_mission_generation", {}, Nil, [this, &generationPeopleBefore](auto) -> ScriptValue {
                if (!generationPeopleBefore) throw std::runtime_error("Mission generation requires a prepared attempt");
                completeMissionGeneration(*generationPeopleBefore);
                generationPeopleBefore.reset();
                return {};
            }});
        }
        addRecurringEventBindings(actions, event,
            {"mission-due-check", handler.requirements.contains("fine-expiry-v2"),
             "expire_due_fines", "fine_expiry_deadline", fineExpiryApplied,
             [this] { applyMissionDueCheck(); },
             [&content, cancellation](auto date) { return fineExpiryDeadline(content, date, false, cancellation); }});
        if (handler.requirements.contains("fine-expiry-effects-v1")) {
            using enum ScriptKind;
            actions.push_back({"prepare_fine_expiry", {}, Integer, [this, &fineExpiry, &fineExpiryApplied, cancellation](auto) -> ScriptValue {
                if (std::exchange(fineExpiryApplied, true))
                    throw std::runtime_error("Duplicate fine expiry preparation");
                fineExpiry.emplace(*_security._content, _after, cancellation);
                return std::int64_t(fineExpiry->size());
            }});
            actions.push_back({"schedule_fine_followup", {}, Nil, [this, &fineExpiry, cancellation](auto) -> ScriptValue {
                if (!fineExpiry) throw std::runtime_error("Fine follow-up requires a prepared expiry");
                const auto queued = _schedule.events.size();
                fineExpiry->scheduleNext(*_security._content, _after, _schedule, cancellation);
                _effects.fineRequests += _schedule.events.size() - queued;
                return {};
            }});
            actions.push_back({"remove_expired_fine", {}, Nil, [this, &fineExpiry](auto) -> ScriptValue {
                if (!fineExpiry) throw std::runtime_error("Fine removal requires a prepared expiry");
                _effects.expiredFines.push_back(fineExpiry->removeNext(_after));
                return {};
            }});
        }
        addRecurringEventBindings(actions, event,
            {"security-reset", handler.requirements.contains("security-reset-v3"),
             "sweep_security", "security_reset_deadline", resetApplied,
             [this] {
                 (void)_security.prepareReset(_after, std::nullopt, {}, &_breaches, &_schedule, &_source.read);
                 _effects.reset = true;
             },
             [this](auto date) { return _security._reset.nextDeadline(date); }});
        if (handler.requirements.contains("security-reset-effects-v1")) {
            using enum ScriptKind;
            actions.push_back({"prepare_security_reset", {}, Nil, [this, &resetApplied, &pendingReset](auto) -> ScriptValue {
                if (std::exchange(resetApplied, true)) throw std::runtime_error("Duplicate security reset preparation");
                pendingReset.emplace(_security.prepareResetEffects(_after, std::nullopt, {}, &_schedule, &_source.read));
                return {};
            }});
            actions.push_back({"complete_security_reset", {}, Nil, [this, &pendingReset](auto) -> ScriptValue {
                if (!pendingReset) throw std::runtime_error("Security reset requires a prepared sweep");
                _security.completeReset(_after, *pendingReset, &_breaches);
                pendingReset.reset();
                _effects.reset = true;
                return {};
            }});
        }
        addRecurringEventBindings(actions, event,
            {"npc-dispatch", false, "dispatch_npc_mission", "npc_dispatch_deadline", npcDispatchApplied,
             [this, &event, &content, cancellation] {
                 auto observed = stageNpcMission(event);
                 if (observed.mission) queueNpcDispatchAttempt(content, _after, _schedule, observed, cancellation);
                 completeNpcMission(event, std::move(observed));
             },
             [&content, cancellation](auto date) {
                 return NpcMissionDispatchRule(content, cancellation).nextDeadline(date);
             }});
        if (handler.requirements.contains("npc-dispatch-effects-v1") &&
            event.pack->owner == "hacker-elite" && event.pack->name == "npc-dispatch") {
            using enum ScriptKind;
            actions.push_back({"prepare_npc_dispatch", {}, Boolean, [this, &event, &npcDispatchApplied, &pendingNpcDispatch](auto) -> ScriptValue {
                if (std::exchange(npcDispatchApplied, true)) throw std::runtime_error("Duplicate NPC dispatch preparation");
                pendingNpcDispatch.emplace(stageNpcMission(event));
                return pendingNpcDispatch->mission != 0;
            }});
            actions.push_back({"queue_npc_dispatch_attempt", {}, Nil, [this, &content, &npcAttemptQueued, &pendingNpcDispatch, cancellation](auto) -> ScriptValue {
                if (!pendingNpcDispatch || npcAttemptQueued) throw std::runtime_error("NPC attempt requires a fresh assignment");
                queueNpcDispatchAttempt(content, _after, _schedule, *pendingNpcDispatch, cancellation);
                npcAttemptQueued = true;
                return {};
            }});
            actions.push_back({"complete_npc_dispatch", {}, Nil, [this, &event, &npcAttemptQueued, &pendingNpcDispatch](auto) -> ScriptValue {
                if (!pendingNpcDispatch || npcAttemptQueued != (pendingNpcDispatch->mission != 0))
                    throw std::runtime_error("NPC dispatch completion requires its scheduled attempt");
                completeNpcMission(event, std::move(*pendingNpcDispatch));
                pendingNpcDispatch.reset();
                return {};
            }});
        }
        if (isGatewaySeizureEvent(event))
            addGatewaySeizureBindings(actions, event, handler, target, requiredEffect, seizureOutcome);
        if (isPersonLegalEvent(event))
            addPersonLegalBindings(actions, event, requiredEffect);
    }
    const auto successor = dispatchPackEvent(*_security._content, _schedule, event, _after.date,
                                             _security._cancellation, std::move(actions));
    if (pendingPlotScene) throw ScriptError(ScriptFailure::Runtime, "Prepared plot scene was not completed");
    if (pendingRecentCounters && !pendingRecentCounters->finished())
        throw ScriptError(ScriptFailure::Runtime, "Prepared recent-hack update was not completed");
    if (pendingNpcAttempt)
        throw ScriptError(ScriptFailure::Runtime, "Prepared NPC attempt was not completed");
    if (pendingNpcDispatch)
        throw ScriptError(ScriptFailure::Runtime, "Prepared NPC dispatch was not completed");
    if (pendingReset) throw std::runtime_error("Prepared security reset was not completed");
    if (generationPeopleBefore) throw std::runtime_error("Prepared mission generation was not completed");
    if (companyGrowth && !companyGrowth->finished()) throw std::runtime_error("Prepared company growth was not completed");
    if (offerExpiry && !offerExpiry->finished()) throw std::runtime_error("Prepared offer expiry was not completed");
    if (membershipFee && !membershipFee->finished()) throw std::runtime_error("Prepared membership fee was not completed");
    if (pendingInterest) throw std::runtime_error("Prepared loan interest was not settled");
    if (fineExpiry && !fineExpiry->finished()) throw std::runtime_error("Prepared fine expiry was not completed");
    notice.finish();
    _effects.companyGrowth |= growthApplied;
    if (requiredEffect.has_value() && (!*requiredEffect || successor))
        throw std::runtime_error("Pack event must apply once and consume its entry");
    if (npcDispatchApplied)
        _effects.npcDispatches.back().nextDate = successor.value_or(0);
}

bool SessionSecurity::ScheduledDispatch::missionExpiryAllowed(const SessionMission &mission,
                                                              std::uint32_t deadline) const {
    if (!mission.definition) throw std::runtime_error("Mission deadline requires an authored assignment");

    const auto &content = *_security._content;
    const auto selected = content.behavior(missionDeadlineTarget);
    const auto &exports = selected.declaration.exports;
    const auto expire = exports.find("expire");
    using enum ScriptKind;
    if (!selected.requirements.contains("mission-deadline-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || expire == exports.end() ||
        expire->second.arguments != std::vector{Integer, String, Integer, Integer} || expire->second.result != Boolean)
        throw std::runtime_error("Invalid mission deadline policy contract");

    const std::array<ScriptValue, 4> args{std::int64_t(mission.id), *mission.definition,
                                          std::int64_t(_after.date), std::int64_t(deadline)};
    auto rule = content.activate(missionDeadlineTarget, {}, _security._cancellation);
    return std::get<bool>(rule->invoke("expire", args, _security._cancellation));
}

void SessionSecurity::ScheduledDispatch::addPlotSceneBindings(
    std::vector<ScriptHostFunction> &actions, PlotScene scene, bool staged,
    std::optional<bool> &requiredEffect, std::optional<PreparedPlotScene> &pendingPlotScene) {
    using enum ScriptKind;
    auto &applied = requiredEffect.emplace(false);
    const auto prepare = [this, &applied, &pendingPlotScene, scene] {
        if (applied || pendingPlotScene) throw std::runtime_error("Duplicate pack event effect");
        pendingPlotScene.emplace(preparePlotScene(*_security._content, _after, _schedule, scene, _source, _security._cancellation));
    };
    const auto complete = [this, &applied, &pendingPlotScene]() -> ScriptValue {
        if (!pendingPlotScene) throw std::runtime_error("Plot scene completion requires a prepared scene");
        publishPlotScene(std::move(*pendingPlotScene));
        pendingPlotScene.reset();
        applied = true;
        return {};
    };
    const auto checkIdentity = [scene](auto args) {
        if (std::get<std::int64_t>(args[0]) != scene.act || std::get<std::int64_t>(args[1]) != scene.scene)
            throw std::runtime_error("Plot dispatch requires the saved act and scene");
    };
    const auto play = [prepare, complete]() -> ScriptValue {
        prepare();
        return complete();
    };
    actions.push_back({"plot_act", {}, Integer, [scene](auto) -> ScriptValue { return std::int64_t(scene.act); }});
    actions.push_back({"plot_scene", {}, Integer, [scene](auto) -> ScriptValue { return std::int64_t(scene.scene); }});
    actions.push_back({"run_plot_scene", {Integer, Integer}, Nil, [play, checkIdentity](auto args) -> ScriptValue {
        checkIdentity(args);
        return play();
    }});
    actions.push_back({"apply", {}, Nil, [play](auto) { return play(); }});
    if (staged) {
        actions.push_back({"prepare_plot_scene", {Integer, Integer}, Nil, [prepare, checkIdentity](auto args) -> ScriptValue {
            checkIdentity(args);
            prepare();
            return {};
        }});
        actions.push_back({"complete_plot_scene", {}, Nil, [complete](auto) { return complete(); }});
    }
}

void SessionSecurity::ScheduledDispatch::publishPlotScene(PreparedPlotScene prepared) {
    const bool hostsAdded = prepared.hostsAdded;
    _effects.plot.merge(completePlotScene(*_security._content, _schedule, std::move(prepared)));
    _effects.generated |= hostsAdded;
}

void SessionSecurity::ScheduledDispatch::addBankRobberyBindings(std::vector<ScriptHostFunction> &actions,
                                                                const WorldEvent &event, std::optional<bool> &requiredEffect) {
    auto &applied = requiredEffect.emplace(false);
    using enum ScriptKind;
    const auto resolve = [this, &event, &applied](std::string_view payload) -> ScriptValue {
        if (payload != event.pack->payload) throw std::runtime_error("Bank robbery requires the saved payload");
        if (applied) throw std::runtime_error("Duplicate pack event effect");
        const auto captured = bankRobberyEventData(event).value();
        auto resolved = prepareBankRobberyOutcome(*_security._content, _after, captured, _security._cancellation);
        if (resolved.outcome == BankRobberyOutcome::Unsupported)
            throw std::runtime_error("Bank robbery outcome is unavailable");
        _after = std::move(resolved.state);
        applied = true;
        return {};
    };
    actions.push_back({"resolve_bank_robbery", {String}, Nil, [resolve](auto args) {
        return resolve(std::get<std::string>(args[0]));
    }});
    actions.push_back({"apply", {}, Nil, [resolve, &event](auto) { return resolve(event.pack->payload); }});
}

void SessionSecurity::ScheduledDispatch::addPersonLegalBindings(std::vector<ScriptHostFunction> &actions,
                                                                const WorldEvent &event, std::optional<bool> &requiredEffect) {
    auto &applied = requiredEffect.emplace(false);
    using enum ScriptKind;
    const auto &name = event.pack->name;
    const auto &payload = event.legal.value();
    const bool warning = isPersonLegalWarningEvent(event);
    const auto apply = [this, &name, &payload, &applied](std::string_view subject) -> ScriptValue {
        if (subject != payload.name) throw std::runtime_error("Person legal event requires the saved subject");
        if (applied) throw std::runtime_error("Duplicate pack event effect");
        _after = preparePersonLegal(*_security._content, _after, _source, name, payload, _security._cancellation);
        _effects.legal = true;
        applied = true;
        return {};
    };
    actions.push_back({"legal_event_kind", {}, String, [&name](auto) -> ScriptValue {
        return name;
    }});
    actions.push_back({"legal_subject", {}, String, [&payload](auto) -> ScriptValue { return payload.name; }});
    actions.push_back({warning ? "warn_person_legal" : "resolve_person_legal", {String}, Nil, [apply](auto args) {
        return apply(std::get<std::string>(args[0]));
    }});
    actions.push_back({"apply", {}, Nil, [apply, &payload](auto) { return apply(payload.name); }});
}

NpcDispatchObservation SessionSecurity::ScheduledDispatch::stageNpcMission(const WorldEvent &event) {
    return stageNpcMissionDispatch(*_security._content, _after, _schedule, event.date, _source,
                                   _security._cancellation);
}

void SessionSecurity::ScheduledDispatch::completeNpcMission(const WorldEvent &event, NpcDispatchObservation observation) {
    observation.eventSequence = event.sequence;
    observation.scheduledDate = event.date;
    _effects.npcBorn |= observation.created;
    _effects.generated |= observation.created;
    _effects.npcDispatches.push_back(std::move(observation));
}

NpcAttemptObservation SessionSecurity::ScheduledDispatch::stageNpcAttempt(std::string_view investigator) {
    return stageNpcMissionAttempt(*_security._content, _after, _schedule, investigator,
                                  _source.read, _disconnectPlayer, _security._cancellation, _source);
}

void SessionSecurity::ScheduledDispatch::completeNpcAttempt(const WorldEvent &event, NpcAttemptObservation observation) {
    completeNpcAttemptHead(*_security._content, _after, _schedule, observation, _security._cancellation);
    _effects.generated |= observation.connection && observation.connection->computersAdded;
    observation.eventSequence = event.sequence;
    observation.scheduledDate = event.date;
    _effects.npcCaught |= observation.caught;
    _effects.npcAttempts.push_back(std::move(observation));
}

void SessionSecurity::ScheduledDispatch::warnGatewaySeizure(const GatewaySeizureEventData &payload) {
    if (!_after.gateway.proximity) throw std::runtime_error("Gateway proximity history is unknown");
    GatewaySeizureRule rule(*_security._content, _security._cancellation);
    const auto delta = rule.warning({payload.name == "PLAYER", payload.gatewayId, _after.gateway.instanceId},
                                    *_after.gateway.proximity);
    _after.gateway.proximity = std::bit_cast<std::int32_t>(
        std::uint32_t(*_after.gateway.proximity) + std::uint32_t(delta));
}

GatewaySeizureOutcome SessionSecurity::ScheduledDispatch::resolveGatewaySeizure(const GatewaySeizureEventData &payload) {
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
    return outcome;
}

void SessionSecurity::ScheduledDispatch::applyGatewayEscape(const GatewaySeizureOutcome &outcome) {
    _after = _security._mail.prepareGatewayEscape(_after, {outcome.uplinkDelta, outcome.neuromancerDelta});
}

void SessionSecurity::ScheduledDispatch::captureGatewayDisavowal(const GatewaySeizureEventData &payload,
                                                                std::string producer, std::string key) {
    SessionText reason{std::move(producer), std::move(key),
        {{"date", formatGameDate(_security._content->catalogs(), "en", GameDate(_after.date)).longText.message.text},
         {"reason", formatSessionText(*_security._content, "en", payload.reason)}}};
    _after.obituary = captureObituary(*_security._content, _after, std::move(reason), _security._cancellation);
}

std::size_t SessionSecurity::ScheduledDispatch::prepareMissionGeneration() {
    const auto people = _after.population ? _after.population->people.size() : 0;
    _security._generation.prepareOffers(_after, false, &_source, _security.connectedEventSystems(_after));
    return people;
}

void SessionSecurity::ScheduledDispatch::completeMissionGeneration(std::size_t previousPeople) {
    _security._generation.captureOfferContacts(_after);
    _effects.generated = true;
    _effects.npcBorn |= _after.population && _after.population->people.size() > previousPeople;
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
