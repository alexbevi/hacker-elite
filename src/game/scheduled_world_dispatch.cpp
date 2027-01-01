// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_security.h"

#include "game/mission_generation_version.h"
#include "game/all_deletion_news.h"
#include "game/bank_robbery_outcome.h"
#include "game/bank_loan_interest_event.h"
#include "game/company_stock.h"
#include "game/company_world.h"
#include "game/computer_activity.h"
#include "game/computer_destruction_news.h"
#include "game/fine_expiry.h"
#include "game/fine_failure.h"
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
#include "game/opening_steps.h"
#include "engine/legacy_recurring_event.h"
#include "engine/state_key.h"
#include "engine/stateless_event.h"
#include "game/pack_simulation.h"
#include "game/person_legal.h"
#include "game/session_creation.h"
#include "game/world_dispatch_timing.h"

#include <algorithm>
#include <array>
#include <exception>
#include <functional>
#include <iterator>
#include <map>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

namespace HackerElite {
namespace {
unsigned postDispatchSpeed(const ContentSet &content, std::string_view target, unsigned speed, bool terminal,
                           const ScriptCancellation &cancellation) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto operation = exports.find("select_speed");
    using enum ScriptKind;
    if (selected.declaration.stateSchema || exports.size() != 1 || operation == exports.end() ||
        operation->second.arguments != std::vector{Integer, Boolean} || operation->second.result != Integer)
        throw std::runtime_error("Invalid post-dispatch speed policy contract");

    const std::array<ScriptValue, 2> args{std::int64_t(speed), terminal};
    auto policy = content.activate(target, {}, cancellation);
    const auto next = std::get<std::int64_t>(policy->invoke("select_speed", args, cancellation));
    if (next < 0 || next > 4) throw std::runtime_error("Invalid post-dispatch speed");
    return static_cast<unsigned>(next);
}

std::string selectEventRule(const ContentSet &content, std::string_view selector, std::string_view feature,
                            const ScriptCancellation &cancellation, std::span<const ScriptValue> arguments = {}) {
    std::array<std::string, 1> selection;
    selectPackPolicyTargets(content, selector, feature, selection, cancellation, arguments);
    return std::move(selection.front());
}

struct RecurringCompatibilityBinding {
    std::string_view name;
    std::function<void(std::optional<std::uint32_t>)> bind;
};

template<class... Facts>
void bindRecurringCompatibility(const ContentSet &content, const WorldEvent &event, const ResolvedBehavior &handler,
                                std::span<RecurringCompatibilityBinding> operations,
                                const ScriptCancellation &cancellation, std::string_view target,
                                Facts &&... extraFacts) {
    using enum ScriptKind;
    const auto selector = content.behavior(target);
    if (selector.declaration.stateSchema)
        throw std::runtime_error("Recurring compatibility selection must be stateless");

    bool selecting = false;
    auto rule = content.activate(target, {
        {"has_feature", {String}, Boolean, [&](auto args) -> ScriptValue {
            return handler.requirements.contains(std::get<std::string>(args[0]));
        }},
        {"bind", {String, Boolean}, Nil, [&](auto args) -> ScriptValue {
            const auto operation = std::ranges::find(operations, std::get<std::string>(args[0]),
                                                     &RecurringCompatibilityBinding::name);
            const bool original = std::get<bool>(args[1]);
            if (!selecting || operation == operations.end() || !operation->bind ||
                (original && !isStatelessPackEvent(event, "hacker-elite", operation->name)))
                throw std::runtime_error("Invalid recurring compatibility binding");
            auto bind = std::exchange(operation->bind, {});
            bind(original ? std::optional{event.date} : std::nullopt);
            return {};
        }},
    }, cancellation);
    const std::array<ScriptValue, 2 + sizeof...(Facts)> facts{
        event.pack.owner, event.pack.name, std::forward<Facts>(extraFacts)...,
    };
    selecting = true;
    rule->invoke("bind", facts, cancellation);
}

std::unique_ptr<BehaviorInstance> activateRecentHacks(const ContentSet &content, std::string_view target,
        std::vector<ScriptHostFunction> hosts, ScriptCancellation cancellation) {
    const auto selected = content.behavior(target);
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
        (batch && !matches("update_hosts", {Integer, Integer}, Nil)) ||
        (!batch && selected.requirements.contains("recent-hack-host-selection-v1")))
        throw std::runtime_error("Invalid recent-hack rule contract");
    return content.activate(target, std::move(hosts), std::move(cancellation));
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

constexpr PackCadenceCalendar eventCalendar{calendarDeadlineInputs, calendarDateBinding};

std::uint32_t recentHackDeadline(const ContentSet &content, std::string_view target, std::uint32_t date,
                                ScriptCancellation cancellation) {
    bool invoking = false;
    auto rule = activateRecentHacks(content, target, {calendarDateBinding(invoking)}, cancellation);
    const auto args = calendarDeadlineInputs(date, false);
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
        _hosts.reserve(candidate.companyWorld->computers.size());
        for (const auto &computer : candidate.companyWorld->computers) {
            const auto host = std::ranges::find(candidate.hosts, computer.address, &SessionHost::address);
            if (host == candidate.hosts.end()) throw std::runtime_error("Recent-hack computer has no canonical host");
            _hosts.push_back({static_cast<std::size_t>(host - candidate.hosts.begin()), computer.address});
        }
        _computerCount = _hosts.size();
    }

    void includeOtherHosts() {
        std::vector<bool> captured(_candidate.hosts.size());
        for (const auto &entry : _hosts) captured[entry.slot] = true;
        for (std::size_t i = 0; i < captured.size(); ++i) {
            if (!captured[i]) _hosts.push_back({i, _candidate.hosts[i].address});
        }
    }

    std::string address(std::int64_t index) { return hostAt(index).address; }
    bool isComputer(std::int64_t index) {
        (void)hostAt(index);
        return std::size_t(index) <= _computerCount;
    }

    std::size_t size() const { return _hosts.size(); }
    bool changed() const { return _changed; }
    std::size_t pendingCount() const { return _pending.size(); }
    bool finished() const { return _next == _pending.size(); }

    const RecentHacks &read(std::int64_t index) {
        const auto &current = hostAt(index).recentHacks;
        const auto &entry = _hosts[index - 1];
        return entry.pending ? *entry.pending : current;
    }

    void write(std::int64_t index, RecentHacks counters) {
        auto &target = hostAt(index).recentHacks;
        auto &entry = _hosts[index - 1];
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
        auto &target = hostAt(change.index).recentHacks;
        if (target != change.before) throw std::runtime_error("Prepared recent-hack counters have changed");
        target = change.after;
        ++_next;
    }

private:
    SessionHost &hostAt(std::int64_t index) {
        if (index <= 0 || std::uint64_t(index) > _hosts.size())
            throw std::runtime_error("Invalid recent-hack host index");
        const auto &entry = _hosts[index - 1];
        auto &host = _candidate.hosts.at(entry.slot);
        if (host.address != entry.address)
            throw std::runtime_error("Recent-hack host changed during dispatch");
        return host;
    }

    struct Host {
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
    std::vector<Host> _hosts;
    std::size_t _computerCount = 0;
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
                              std::string_view target, ScriptCancellation cancellation) {
    using enum ScriptKind;
    const std::int64_t day = GameDate(date).fields().day;
    bool invoking = false;
    const auto selected = content.behavior(target);
    if (selected.declaration.exports.contains("update_hosts")) {
        std::vector<ScriptHostFunction> hosts;
        const auto active = [&](bool) -> RecentHackCounters & {
            if (!invoking) throw std::runtime_error("Recent-hack counters require an update invocation");
            return computers;
        };
        addRecentHackCounterBindings(hosts, active);
        if (selected.requirements.contains("recent-hack-host-selection-v1")) {
            computers.includeOtherHosts();
            hosts.push_back({"host_address", {Integer}, String, [&](auto args) -> ScriptValue {
                return active(false).address(std::get<std::int64_t>(args[0]));
            }});
            hosts.push_back({"is_computer", {Integer}, Boolean, [&](auto args) -> ScriptValue {
                return active(false).isComputer(std::get<std::int64_t>(args[0]));
            }});
        }
        auto rule = activateRecentHacks(content, target, std::move(hosts), cancellation);
        invoking = true;
        rule->invoke("update_hosts", std::array<ScriptValue, 2>{day, std::int64_t(computers.size())}, cancellation);
        return;
    }

    std::optional<RecentHacks> after;
    auto rule = activateRecentHacks(content, target, {{"counters", {Integer, Integer, Integer}, Nil,
        [&](std::span<const ScriptValue> args) -> ScriptValue {
            if (!invoking || after) throw std::runtime_error("Recent-hack update requires one set of counters");
            after = recentHackValues(args);
            return {};
        }}}, cancellation);
    std::size_t updated = 0;
    const std::array<ScriptValue, 1> facts{std::int64_t(computers.size())};
    invokeCheckedPackEffect(content, "hacker-elite:world.recent-hack-traversal", "recent-hack-traversal-v1", {
        {"update_counter", {Integer}, Nil, [&](auto values) -> ScriptValue {
            const auto index = std::get<std::int64_t>(values[0]);
            const auto &before = computers.read(index);
            const std::array<ScriptValue, 4> args{day, std::int64_t(before.recent), std::int64_t(before.currentPeriod),
                std::int64_t(before.previousPeriod)};
            after.reset();
            invoking = true;
            rule->invoke("update", args, cancellation);
            invoking = false;
            if (!after) throw std::runtime_error("Recent-hack rule omitted counters");
            computers.write(index, *after);
            ++updated;
            return {};
        }},
    }, cancellation, facts);
    if (updated != computers.size()) throw std::runtime_error("Incomplete recent-hack traversal");
}

class RecentHackEvent {
public:
    RecentHackEvent(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation)
        : _content(content), _candidate(candidate), _cancellation(std::move(cancellation)) {}

    void bind(std::vector<ScriptHostFunction> &actions, std::string_view owner,
              const ResolvedBehavior &handler, bool effectRegistered) {
        using enum ScriptKind;
        if (handler.requirements.contains("recent-hack-event-counters-v1")) {
            addRecentHackCounterBindings(actions, [this](bool write) -> RecentHackCounters & {
                if (write && _started)
                    throw std::runtime_error("Direct recent-hack writes cannot follow the selected rule");
                if (!_direct) _direct.emplace(_candidate);
                return *_direct;
            });
            actions.push_back({"recent_hack_day", {}, Integer, [this](auto) { return day(); }});
            actions.push_back({"recent_hack_count", {}, Integer, [this](auto) { return computerCount(); }});
            actions.push_back({"apply_recent_hack_rule", {Integer, Integer}, Nil, [this](auto args) -> ScriptValue {
                if (std::get<std::int64_t>(args[0]) != day() || std::get<std::int64_t>(args[1]) != computerCount())
                    throw std::runtime_error("Recent-hack update facts changed");
                applyLegacy();
                return {};
            }});
        }
        if (effectRegistered && handler.requirements.contains("pack-recent-hack-effects-v2")) {
            actions.push_back(packRuleOperation("update_recent_hack_counters", Nil, owner, handler,
                "Unavailable recent-hack provider", [this](std::string_view rule) -> ScriptValue {
                    beginUpdates();
                    RecentHackCounters counters(_candidate);
                    selectRecentHackCounters(_content, counters, _candidate.date, rule, _cancellation);
                    return {};
                }));
        }
        if (effectRegistered && handler.requirements.contains("pack-recent-hack-effects-v1")) {
            actions.push_back(packRuleOperation("select_recent_hack_updates", Integer, owner, handler,
                "Unavailable recent-hack provider", [this](std::string_view rule) { return prepare(rule); }));
        } else if (handler.requirements.contains("recent-hack-effects-v1")) {
            actions.push_back(prepareLegacyBinding());
        } else {
            return;
        }
        actions.push_back(applyBinding());
    }

    void bindLegacy(std::vector<ScriptHostFunction> &actions, std::optional<std::uint32_t> originalDate) {
        bindLegacyRecurringEvent(actions, {"update_recent_hacks", "recent_hack_deadline",
            [this] { applyLegacy(); }, [this] { return _started; },
            [this](auto previous) {
                return recentHackDeadline(_content, legacyRule(), previous, _cancellation);
            }}, originalDate);
    }

    void finish() const {
        if (_prepared && !_prepared->finished())
            throw ScriptError(ScriptFailure::Runtime, "Prepared recent-hack update was not completed");
    }

private:
    std::int64_t day() const { return GameDate(_candidate.date).fields().day; }

    std::int64_t computerCount() const {
        if (!_candidate.companyWorld) throw std::runtime_error("Recent-hack update requires canonical computers");
        return std::int64_t(_candidate.companyWorld->computers.size());
    }

    std::string_view legacyRule() {
        if (!_legacyRule)
            _legacyRule = selectEventRule(_content, "hacker-elite:world.recent-hacks-compatibility",
                                          "recent-hack-rule-selector-v1", _cancellation);
        return *_legacyRule;
    }

    void beginUpdates() {
        if ((_direct && _direct->changed()) || std::exchange(_started, true))
            throw std::runtime_error("Invalid or duplicate recent-hack update");
    }

    ScriptValue prepare(std::string_view rule) {
        beginUpdates();
        _prepared.emplace(_candidate, RecentHackCounters::Publication::Staged);
        selectRecentHackCounters(_content, *_prepared, _candidate.date, rule, _cancellation);
        return std::int64_t(_prepared->pendingCount());
    }

    ScriptHostFunction prepareLegacyBinding() {
        return {"prepare_recent_hack_updates", {}, ScriptKind::Integer,
            [this](auto) { return prepare(legacyRule()); }};
    }

    ScriptHostFunction applyBinding() {
        return {"apply_recent_hack_update", {}, ScriptKind::Nil, [this](auto) -> ScriptValue {
            if (!_prepared) throw std::runtime_error("Recent-hack effects require preparation");
            _prepared->applyNext();
            return {};
        }};
    }

    void applyLegacy() {
        if (_started) throw std::runtime_error("Duplicate recent-hack update");
        invokeCheckedPackEffect(_content, "hacker-elite:world.recent-hacks-legacy-flow", "legacy-recent-hack-flow-v1",
                                {prepareLegacyBinding(), applyBinding()}, _cancellation);
        if (!_prepared || !_prepared->finished())
            throw ScriptError(ScriptFailure::Runtime, "Incomplete legacy recent-hack update");
    }

    const ContentSet &_content;
    SessionState &_candidate;
    ScriptCancellation _cancellation;
    std::optional<RecentHackCounters> _direct;
    std::optional<RecentHackCounters> _prepared;
    std::optional<std::string> _legacyRule;
    bool _started = false;
};

constexpr std::string_view openingScheduleOwner = "hacker-elite";
constexpr std::string_view fineDueEvent = "mission-due-check";

bool openingSeedAllowed(const ContentSet &content, std::string_view target, const std::vector<ScriptKind> &signature,
                        std::span<const ScriptValue> facts, const ScriptCancellation &cancellation) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto seed = exports.find("seed_allowed");
    if (selected.declaration.stateSchema || exports.size() != 1 || seed == exports.end() ||
        seed->second.arguments != signature || seed->second.result != ScriptKind::Boolean)
        throw std::runtime_error("Invalid opening seed rule: " + std::string(target));

    auto rule = content.activate(target, {}, cancellation);
    return std::get<bool>(rule->invoke("seed_allowed", facts, cancellation));
}

struct OpeningRequest {
    PackEvent event;
    std::optional<std::uint32_t> date;
    std::optional<bool> finePhase{};
};

void verifySchedulePreparation(bool preparing) {
    if (!preparing) throw std::runtime_error("World schedule is inactive");
}

enum class OpeningCapability {
    Facts, DatedRegistration, StatelessEvents, InitialDate, Calendar, PreparedInterest,
    NamedRegistration, FinePhase, Completion, GrowthSeed, FeeSeed, RecentHacksSeed, MissionSeed, NpcSeed, Count
};

auto selectOpeningCapabilities(const ContentSet &content, const ResolvedBehavior &provider,
                               const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    using enum OpeningCapability;
    constexpr auto names = std::to_array<std::string_view>({
        "facts", "dated-registration", "stateless-events", "initial-date", "calendar", "prepared-interest",
        "named-registration", "fine-phase", "completion", "growth-seed", "membership-fee-seed",
        "recent-hacks-seed", "mission-seed", "npc-seed",
    });
    static_assert(names.size() == static_cast<std::size_t>(Count));
    std::array<bool, names.size()> enabled{};
    invokeCheckedPackEffect(content, "hacker-elite:world.opening-capabilities", "opening-host-capabilities-v1", {
        {"has_feature", {String}, Boolean, [&](auto args) -> ScriptValue {
            return provider.requirements.contains(std::get<std::string>(args[0]));
        }},
        {"enable", {String}, Nil, [&](auto args) -> ScriptValue {
            const auto name = std::ranges::find(names, std::get<std::string>(args[0]));
            if (name == names.end() || std::exchange(enabled[name - names.begin()], true))
                throw std::runtime_error("Unknown or duplicate opening schedule capability");
            return {};
        }},
    }, cancellation);
    const auto has = [&](OpeningCapability capability) { return enabled[static_cast<std::size_t>(capability)]; };
    if ((has(DatedRegistration) && !has(Facts)) ||
        (has(StatelessEvents) && !has(DatedRegistration)) ||
        ((has(InitialDate) || has(Calendar) || has(PreparedInterest) || has(NamedRegistration)) && !has(StatelessEvents)) ||
        (has(FinePhase) && !has(NamedRegistration)) || (has(Completion) && !has(FinePhase)))
        throw std::runtime_error("Incompatible opening schedule capabilities");
    return enabled;
}

class LegacyOpeningRegistration {
public:
    LegacyOpeningRegistration(const ContentSet &content, const SessionState &state, const WorldSchedule &queue,
                              const ResolvedBehavior *namedProvider, bool dated, bool growthAllowed,
                              const ScriptCancellation &cancellation)
        : _content(content), _state(state), _selectsDeadlines(dated) {
        declareEvents(cancellation);
        if (namedProvider) selectNamed(*namedProvider, cancellation);
        for (auto &entry : _events) {
            entry.queued = std::ranges::any_of(queue.events, [&](const auto &event) {
                return isStatelessPackEvent(event, openingScheduleOwner, entry.name);
            });
            entry.missing = !entry.named && !entry.queued;
        }
        if (!std::ranges::all_of(_events, &Event::queued))
            selectEligibility(queue, growthAllowed, cancellation);
    }

    bool allowsNamedEvent(std::string_view name) const {
        const auto event = std::ranges::find(_events, name, &Event::name);
        return event == _events.end() || event->named;
    }

    bool eligible(std::string_view name) const {
        const auto event = std::ranges::find(_events, name, &Event::name);
        return event == _events.end() || event->eligible;
    }

    bool missing(std::string_view name) const {
        const auto event = std::ranges::find(_events, name, &Event::name);
        return event != _events.end() && event->missing;
    }

    void bind(std::vector<ScriptHostFunction> &hosts, std::vector<OpeningRequest> &requests, const bool &preparing,
              std::exception_ptr &seedFailure, const ScriptCancellation &cancellation) {
        if (std::ranges::all_of(_events, &Event::named)) return;

        using enum ScriptKind;
        hosts.push_back({"register", _selectsDeadlines ? std::vector{String, Integer} : std::vector{String},
            Nil, [this, &requests, &preparing](auto args) -> ScriptValue {
                auto &event = requested(args[0], preparing);
                std::optional<std::uint32_t> date;
                if (_selectsDeadlines) {
                    const auto chosen = std::get<std::int64_t>(args[1]);
                    if (chosen < 0 || chosen > UINT32_MAX || (!chosen && event.name != fineDueEvent) ||
                        (event.name == loanInterestEventName && chosen != *_state.loanInterestNext))
                        throw std::runtime_error("Invalid opening world event deadline");
                    date = static_cast<std::uint32_t>(chosen);
                }
                event.missing = false;
                requests.push_back({PackEvent{std::string(openingScheduleOwner), std::string(event.name), "", true}, date});
                return {};
            }});
        if (_selectsDeadlines) {
            hosts.push_back({"deadline", {String, Boolean}, Integer,
                [this, &preparing, &seedFailure, &cancellation](auto args) -> ScriptValue {
                    const auto &event = requested(args[0], preparing);
                    try {
                        return std::int64_t(deadline(event.name, std::get<bool>(args[1]), cancellation).value_or(0));
                    } catch (const ScriptError &) {
                        seedFailure = std::current_exception();
                        throw;
                    }
                }});
        }
    }

    std::optional<std::uint32_t> deadline(std::string_view event, bool initial,
                                          const ScriptCancellation &cancellation) const {
        using enum ScriptKind;
        constexpr auto target = "hacker-elite:world.legacy-opening-deadline";
        const auto selected = _content.behavior(target);
        if (selected.declaration.stateSchema)
            throw std::runtime_error("Legacy opening deadline must be stateless");

        bool active = false;
        std::exception_ptr cadenceFailure;
        const auto cadence = [&](std::span<const ScriptValue> args, PackCadenceOperation operation) -> ScriptValue {
            verifySchedulePreparation(active);
            const auto rule = requirePackBehavior(std::get<std::string>(args[0]), openingScheduleOwner,
                                                  selected.provider, "Unavailable legacy opening cadence");
            try {
                const PackCadenceRequest request{_state.date, std::get<bool>(args[1]), operation};
                return std::int64_t(packEventCadence(_content, rule, request, &eventCalendar, cancellation));
            } catch (const ScriptError &) {
                cadenceFailure = std::current_exception();
                throw;
            }
        };
        auto selector = _content.activate(target, {
            {"event_deadline", {String, Boolean}, Integer, [&](auto args) {
                return cadence(args, PackCadenceOperation::Deadline);
            }},
            {"event_initial_date", {String, Boolean}, Integer, [&](auto args) {
                return cadence(args, PackCadenceOperation::InitializePhase);
            }},
            {"date", {}, Integer, [&](auto) -> ScriptValue {
                verifySchedulePreparation(active);
                return std::int64_t(_state.date);
            }},
            {"interest_deadline", {}, Integer, [&](auto) -> ScriptValue {
                verifySchedulePreparation(active);
                return std::int64_t(*_state.loanInterestNext);
            }},
        }, cancellation);

        const std::array<ScriptValue, 2> facts{std::string(event), initial};
        active = true;
        std::int64_t date;
        try {
            date = std::get<std::int64_t>(selector->invoke("deadline", facts, cancellation));
        } catch (...) {
            if (cadenceFailure) std::rethrow_exception(cadenceFailure);
            throw;
        }
        if (date < 0 || date > UINT32_MAX || (event == loanInterestEventName && date != *_state.loanInterestNext) ||
            (event != fineDueEvent && event != loanInterestEventName && date < std::int64_t(_state.date) + !initial))
            throw std::runtime_error("Invalid legacy opening event deadline");
        return date ? std::optional{static_cast<std::uint32_t>(date)} : std::nullopt;
    }

private:
    struct Event {
        std::string name;
        bool eligible = false;
        bool named = false, missing = false, queued = false;
    };

    bool declared(std::string_view name) const {
        return std::ranges::find(_events, name, &Event::name) != _events.end();
    }

    void declareEvents(const ScriptCancellation &cancellation) {
        using enum ScriptKind;
        invokeCheckedPackEffect(_content, "hacker-elite:world.opening-event-inventory", "opening-event-inventory-v1", {
            {"declare", {String}, Nil, [&](auto args) -> ScriptValue {
                const auto &name = std::get<std::string>(args[0]);
                if (!validStateKey(name) || !_content.providers().contains(statelessEventTarget(openingScheduleOwner, name)) ||
                    declared(name))
                    throw std::runtime_error("Invalid or duplicate legacy opening event declaration");
                _events.push_back({name});
                return {};
            }},
        }, cancellation);
    }

    void selectNamed(const ResolvedBehavior &provider, const ScriptCancellation &cancellation) {
        using enum ScriptKind;
        constexpr auto target = "hacker-elite:world.opening-compatibility";
        if (_content.behavior(target).declaration.stateSchema)
            throw std::runtime_error("Opening compatibility selection must be stateless");

        bool selecting = false;
        auto rule = _content.activate(target, {
            {"declared", {String}, Boolean, [&](auto args) -> ScriptValue {
                return declared(std::get<std::string>(args[0]));
            }},
            {"has_feature", {String}, Boolean, [&](auto args) -> ScriptValue {
                return provider.requirements.contains(std::get<std::string>(args[0]));
            }},
            {"allow_named", {String}, Nil, [&](auto args) -> ScriptValue {
                const auto entry = std::ranges::find(_events, std::get<std::string>(args[0]), &Event::name);
                if (!selecting || entry == _events.end() || entry->named)
                    throw std::runtime_error("Invalid named opening compatibility binding");
                entry->named = true;
                return {};
            }},
        }, cancellation);
        selecting = true;
        rule->invoke("select", {}, cancellation);
    }

    void selectEligibility(const WorldSchedule &queue, bool growthAllowed, const ScriptCancellation &cancellation) {
        using enum ScriptKind;
        const auto membership = membershipFeeOpeningFacts(_state);
        const bool finePhaseKnown = queue.missionDueEnabled.has_value();
        const std::map<std::string_view, bool> facts{
            {"growth-facts-known", companyGrowthFactsKnown(_state)},
            {"growth-seed-allowed", growthAllowed},
            {"company-world", _state.companyWorld.has_value()},
            {"npc-world", _state.npcWorld.has_value()},
            {"fine-phase-unknown", !finePhaseKnown},
            {"membership-data", membership.complete()},
        };
        const auto event = [&](const ScriptValue &name) -> Event & {
            const auto entry = std::ranges::find(_events, std::get<std::string>(name), &Event::name);
            if (entry == _events.end()) throw std::runtime_error("Unknown legacy opening event");
            return *entry;
        };
        invokeCheckedPackEffect(_content, "hacker-elite:world.legacy-opening-eligibility",
                                "legacy-opening-eligibility-v1", {
            {"declared", {String}, Boolean, [&](auto args) -> ScriptValue {
                return declared(std::get<std::string>(args[0]));
            }},
            {"fact", {String}, Boolean, [&](auto args) -> ScriptValue {
                const auto found = facts.find(std::get<std::string>(args[0]));
                if (found == facts.end()) throw std::runtime_error("Unknown legacy opening fact");
                return found->second;
            }},
            {"queued", {String}, Boolean, [&](auto args) -> ScriptValue { return event(args[0]).queued; }},
            {"allow", {String}, Nil, [&](auto args) -> ScriptValue {
                auto &entry = event(args[0]);
                if (entry.queued || entry.eligible || (entry.name == fineDueEvent && finePhaseKnown))
                    throw std::runtime_error("Invalid legacy opening eligibility");
                if (entry.name == "membership-fee") membership.requireComplete();
                entry.eligible = true;
                return {};
            }},
        }, cancellation, {}, "Legacy opening eligibility evaluation failed");
    }

    Event &requested(const ScriptValue &name, bool preparing) {
        verifySchedulePreparation(preparing);
        const auto event = std::ranges::find(_events, std::get<std::string>(name), &Event::name);
        if (event == _events.end() || !event->missing || !event->eligible)
            throw std::runtime_error("Unavailable world event registration");
        return *event;
    }

    const ContentSet &_content;
    const SessionState &_state;
    bool _selectsDeadlines;
    std::vector<Event> _events;
};
} // namespace

SessionState prepareWorldSchedule(const ContentSet &content, const SessionState &state, bool newWorld,
                                 ScriptCancellation cancellation) {
    if (cancellation && cancellation->load()) throw std::runtime_error("World schedule preparation cancelled");
    state.validate(content);
    if (!state.loanInterestNext || !state.missionBoard)
        throw std::runtime_error("World schedule requires prepared interest and board facts");

    std::array<std::string, 1> registration;
    selectPackPolicyTargets(content, "hacker-elite:world.schedule-selector", "opening-schedule-selection-v1",
                            registration, cancellation);
    const auto &target = registration.front();
    const auto selected = content.behavior(target);
    const auto &contract = selected.declaration;
    const auto prepare = contract.exports.find("prepare");
    if (contract.stateSchema || contract.exports.size() != 1 || prepare == contract.exports.end() ||
        !prepare->second.arguments.empty() || prepare->second.result != ScriptKind::Nil)
        throw std::runtime_error("Invalid world schedule rule");

    auto result = state;
    if (!result.worldSchedule) result.worldSchedule.emplace();
    auto &queue = *result.worldSchedule;
    queue.selectInsertion(content);
    const bool finePhaseKnown = queue.missionDueEnabled.has_value();
    const auto hasPackEvent = [&](std::string_view owner, std::string_view name) {
        return std::ranges::any_of(queue.events, [&](const auto &event) {
            return isStatelessPackEvent(event, owner, name);
        });
    };
    std::optional<bool> growthAllowed;
    const auto growthSeedAllowed = [&] {
        if (!growthAllowed)
            growthAllowed = !hasPackEvent(openingScheduleOwner, "company-growth") &&
                companyGrowthSeedAllowed(content, companyGrowthTarget, state, cancellation);
        return *growthAllowed;
    };
    using enum ScriptKind;
    using enum OpeningCapability;
    const auto capabilities = selectOpeningCapabilities(content, selected, cancellation);
    const auto has = [&](OpeningCapability capability) { return capabilities[static_cast<std::size_t>(capability)]; };

    std::optional<LegacyOpeningRegistration> legacy;
    if (!has(NamedRegistration)) {
        const auto *namedProvider = has(StatelessEvents) ? &selected : nullptr;
        legacy.emplace(content, state, queue, namedProvider, has(DatedRegistration),
                       has(Facts) || growthSeedAllowed(), cancellation);
    }
    std::optional<MembershipFeeOpeningFacts> feeFacts;
    const auto feeOpeningFacts = [&] {
        if (!feeFacts) feeFacts = membershipFeeOpeningFacts(state);
        return *feeFacts;
    };
    const std::map<std::string_view, bool> facts{
        {"company-world", state.companyWorld.has_value()},
        {"npc-world", state.npcWorld.has_value()},
        {"fine-phase-unknown", !finePhaseKnown},
        {"new-world", newWorld},
    };
    std::vector<OpeningRequest> requests;
    NamedPackOpeningEvents named(content, queue, openingScheduleOwner, selected.provider, [&](const PackBehaviorId &id) {
        return !legacy || id.owner != openingScheduleOwner || legacy->allowsNamedEvent(id.name);
    });
    std::exception_ptr seedFailure;
    bool preparing = false;
    std::vector<ScriptHostFunction> hosts;
    if (legacy) legacy->bind(hosts, requests, preparing, seedFailure, cancellation);
    const auto bindSeedRule = [&](const char *name, const char *unavailable, auto evaluate) {
        hosts.push_back(packRuleOperation(name, Boolean, openingScheduleOwner, selected, unavailable,
            [&, evaluate](std::string_view rule) -> ScriptValue {
                verifySchedulePreparation(preparing);
                try {
                    return evaluate(rule);
                } catch (const ScriptError &) {
                    seedFailure = std::current_exception();
                    throw;
                }
            }));
    };
    if (has(GrowthSeed)) {
        bindSeedRule("company_growth_seed_allowed", "Unavailable company growth seed rule", [&](std::string_view rule) {
            return companyGrowthSeedAllowed(content, rule, state, cancellation);
        });
    }
    if (has(FeeSeed)) {
        bindSeedRule("membership_fee_seed_allowed", "Unavailable membership fee seed rule", [&](std::string_view rule) {
            const auto fee = feeOpeningFacts();
            const std::array<ScriptValue, 3> args{fee.ratings, fee.accounts, fee.inboxes};
            const auto allowed = openingSeedAllowed(content, rule, {Boolean, Boolean, Boolean}, args, cancellation);
            if (allowed) fee.requireComplete();
            return allowed;
        });
    }
    if (has(RecentHacksSeed)) {
        bindSeedRule("recent_hack_seed_allowed", "Unavailable recent-hack seed rule", [&](std::string_view rule) {
            const bool known = state.companyWorld.has_value();
            const auto count = known ? state.companyWorld->computers.size() : 0;
            const std::array<ScriptValue, 2> args{known, std::int64_t(count)};
            const auto allowed = openingSeedAllowed(content, rule, {Boolean, Integer}, args, cancellation);
            if (allowed && !known)
                throw std::runtime_error("Recent-hack opening event requires canonical computers");
            return allowed;
        });
    }
    if (has(MissionSeed)) {
        bindSeedRule("mission_generation_seed_allowed", "Unavailable mission-generation seed rule", [&](std::string_view rule) {
            const bool companyKnown = state.companyWorld.has_value();
            const bool boardKnown = state.missionBoard.has_value();
            const auto offers = boardKnown ? state.missionBoard->offers.size() : 0;
            const std::array<ScriptValue, 3> args{companyKnown, boardKnown, std::int64_t(offers)};
            const auto allowed = openingSeedAllowed(content, rule, {Boolean, Boolean, Integer}, args, cancellation);
            if (allowed && (!companyKnown || !boardKnown))
                throw std::runtime_error("Mission generation requires a known company world and mission board");
            return allowed;
        });
    }
    if (has(NpcSeed)) {
        bindSeedRule("npc_dispatch_seed_allowed", "Unavailable NPC dispatch seed rule", [&](std::string_view rule) {
            const bool known = state.npcWorld.has_value();
            const auto count = known ? state.npcWorld->people.size() : 0;
            const std::array<ScriptValue, 2> args{known, std::int64_t(count)};
            const auto allowed = openingSeedAllowed(content, rule, {Boolean, Integer}, args, cancellation);
            if (allowed && !known)
                throw std::runtime_error("NPC dispatch opening event requires a known NPC world");
            return allowed;
        });
    }
    if (has(DatedRegistration)) {
        hosts.push_back({"date", {}, Integer, [&](auto) -> ScriptValue {
            verifySchedulePreparation(preparing);
            return std::int64_t(state.date);
        }});
    }
    if (has(FinePhase)) {
        hosts.push_back({"mission_due_phase", {}, String, [&](auto) -> ScriptValue {
            verifySchedulePreparation(preparing);
            if (!finePhaseKnown) return std::string("unknown");
            return std::string(*queue.missionDueEnabled ? "enabled" : "disabled");
        }});
        hosts.push_back({"initialize_mission_due_phase", {Boolean, Integer}, Nil, [&](auto args) -> ScriptValue {
            verifySchedulePreparation(preparing);
            const bool enabled = std::get<bool>(args[0]);
            const auto date = std::get<std::int64_t>(args[1]);
            if (finePhaseKnown || enabled != (date > 0) || date < 0)
                throw std::runtime_error("Invalid opening mission-due phase");
            auto [event, deadline] = named.seed(fineDueEvent, "", date, [](const PackEvent &, std::uint32_t) {});
            requests.push_back({std::move(event), deadline, enabled});
            return {};
        }});
    }
    if (has(StatelessEvents)) {
        const auto openingDate = [&](std::span<const ScriptValue> args, PackCadenceOperation operation) -> ScriptValue {
            verifySchedulePreparation(preparing);
            try {
                const PackCadenceRequest request{state.date, std::get<bool>(args[1]), operation};
                const auto *calendar = has(Calendar) ? &eventCalendar : nullptr;
                return std::int64_t(named.cadence(std::get<std::string>(args[0]), request, calendar, cancellation));
            } catch (const ScriptError &) {
                seedFailure = std::current_exception();
                throw;
            }
        };
        hosts.push_back({"event_deadline", {String, Boolean}, Integer, [openingDate](auto args) {
            return openingDate(args, PackCadenceOperation::Deadline);
        }});
        if (has(InitialDate)) {
            hosts.push_back({"event_initial_date", {String, Boolean}, Integer, [openingDate](auto args) {
                return openingDate(args, PackCadenceOperation::InitializePhase);
            }});
        }
        if (has(PreparedInterest)) {
            hosts.push_back({"interest_deadline", {}, Integer, [&](auto) -> ScriptValue {
                verifySchedulePreparation(preparing);
                return std::int64_t(*state.loanInterestNext);
            }});
        }
        const auto validateSeed = [&](const PackEvent &event, std::uint32_t date) {
            const bool baseEvent = event.owner == openingScheduleOwner;
            if (legacy && baseEvent && !legacy->eligible(event.name))
                throw std::runtime_error("Unavailable stateless opening event or deadline");
            if (baseEvent && event.name == fineDueEvent) {
                if (finePhaseKnown) throw std::runtime_error("Opening cannot reset the fine-check phase");
                if (has(FinePhase))
                    throw std::runtime_error("Opening must initialize the mission-due phase explicitly");
                if (!event.payload.empty()) throw std::runtime_error("Unexpected opening event payload");
                return;
            }
            if (!date) throw std::runtime_error("Opening event requires a positive deadline");
            const std::array<ScriptValue, 5> arguments{
                event.owner, event.name, event.payload, std::int64_t(date), std::int64_t(state.date),
            };
            try {
                invokeCheckedPackEffect(content, "hacker-elite:world.opening-event-admission",
                                        "opening-event-admission-v1", {
                    {"require_membership_data", {}, Nil, [&](auto) -> ScriptValue {
                        feeOpeningFacts().requireComplete();
                        return {};
                    }},
                    {"prepared_interest_deadline", {}, Integer, [&](auto) -> ScriptValue {
                        return std::int64_t(state.loanInterestNext.value_or(0));
                    }},
                }, cancellation, arguments);
            } catch (const ScriptError &) {
                seedFailure = std::current_exception();
                throw;
            }
        };
        hosts.push_back({"seed_event", {String, String, Integer}, Nil, [&, validateSeed](auto args) -> ScriptValue {
            verifySchedulePreparation(preparing);
            auto [pendingEvent, deadline] = named.seed(std::get<std::string>(args[0]), std::get<std::string>(args[1]),
                std::get<std::int64_t>(args[2]), validateSeed);
            requests.push_back({std::move(pendingEvent), deadline});
            return {};
        }});
    }
    if (has(Facts)) {
        hosts.push_back({"missing", {String}, Boolean, [&](auto args) -> ScriptValue {
            verifySchedulePreparation(preparing);
            const auto &name = std::get<std::string>(args[0]);
            return (legacy && legacy->missing(name)) || (has(StatelessEvents) && named.missing(name));
        }});
        hosts.push_back({"fact", {String}, Boolean, [&](auto args) -> ScriptValue {
            verifySchedulePreparation(preparing);
            const auto &name = std::get<std::string>(args[0]);
            if (name == "growth-seed-allowed") return growthSeedAllowed();
            if (name == "membership-data") return feeOpeningFacts().complete();
            const auto fact = facts.find(name);
            if (fact == facts.end()) throw std::runtime_error("Unknown world schedule fact");
            return fact->second;
        }});
    } else {
        hosts.push_back({"available", {String}, Boolean, [&](auto args) -> ScriptValue {
            verifySchedulePreparation(preparing);
            const auto &name = std::get<std::string>(args[0]);
            return legacy->missing(name) && legacy->eligible(name);
        }});
    }
    const auto applyRequest = [&](OpeningRequest &request) {
        auto &[event, date, finePhase] = request;
        if (!date) throw std::runtime_error("Opening request is missing its deadline");
        if (finePhase.has_value())
            queue.missionDueEnabled = finePhase;
        else if (event.owner == openingScheduleOwner && event.name == fineDueEvent)
            queue.missionDueEnabled = *date != 0;
        if (*date) queue.insertPack(*date, std::move(event));
    };
    const auto applyRequests = [&] {
        preparing = false;
        if (requests.empty()) return;

        const auto index = [&](const ScriptValue &value) {
            const auto position = std::get<std::int64_t>(value);
            if (position < 1 || std::uint64_t(position) > requests.size())
                throw std::runtime_error("Unknown opening request");
            return std::size_t(position - 1);
        };
        std::size_t applied = 0;
        const auto count = std::int64_t(requests.size());
        const ScriptHostFunction apply{"apply_request", {Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto position = index(args[0]);
            if (position != applied)
                throw std::runtime_error("Opening requests must apply in registration order");
            applyRequest(requests[position]);
            ++applied;
            return {};
        }};
        const bool needsDeadlines = std::ranges::any_of(requests, [](const auto &request) { return !request.date; });
        const std::array<ScriptValue, 2> arguments{count, needsDeadlines};
        invokeCheckedPackEffect(content, "hacker-elite:world.opening-queue-application", "opening-queue-application-v1", {
            apply,
            {"apply_legacy_requests", {}, Nil, [&](auto) -> ScriptValue {
                if (!needsDeadlines || applied)
                    throw std::runtime_error("Legacy opening request application is unavailable");
                const std::array<ScriptValue, 1> legacyArguments{count};
                invokeCheckedPackEffect(content, "hacker-elite:world.legacy-opening-requests", "legacy-opening-requests-v1", {
                    {"resolve_deadline", {Integer}, Nil, [&](auto args) -> ScriptValue {
                        auto &request = requests[index(args[0])];
                        if (!legacy || request.date) throw std::runtime_error("Opening deadline is already resolved");
                        request.date = legacy->deadline(request.event.name, newWorld, cancellation).value_or(0);
                        return {};
                    }},
                    apply,
                }, cancellation, legacyArguments);
                if (applied != requests.size()) throw std::runtime_error("Legacy opening flow omitted requests");
                return {};
            }},
        }, cancellation, arguments);
        if (applied != requests.size()) throw std::runtime_error("Opening queue flow omitted requests");
    };
    const auto admitScenes = [&] { selectPlotSceneDispatch(content, queue, cancellation); };
    const auto prepareSimulations = [&] { preparePackSimulations(content, queue, state.date, cancellation); };

    constexpr unsigned recurring = 1u << 0, scenes = 1u << 1, simulations = 1u << 2;
    OpeningSteps steps("World schedule completion", recurring | scenes | simulations, cancellation);
    std::vector<ScriptHostFunction> completionHosts{
        steps.bind("apply_recurring_events", recurring, 0, applyRequests),
        steps.bind("admit_campaign_scenes", scenes, recurring, admitScenes),
        steps.bind("prepare_pack_simulations", simulations, scenes, prepareSimulations),
    };
    if (has(Completion))
        std::ranges::move(completionHosts, std::back_inserter(hosts));

    auto rule = content.activate(target, std::move(hosts), cancellation);
    preparing = true;
    try {
        if (has(Completion)) {
            steps.invoke(*rule, "prepare");
        } else {
            rule->invoke("prepare", {}, cancellation);
            preparing = false;
            constexpr auto completion = "hacker-elite:world.legacy-opening-completion";
            const auto provider = content.behavior(completion);
            const auto &exports = provider.declaration.exports;
            const auto run = exports.find("run");
            if (!provider.requirements.contains("legacy-opening-completion-v1") || provider.declaration.stateSchema ||
                exports.size() != 1 || run == exports.end() || !run->second.arguments.empty() || run->second.result != Nil)
                throw std::runtime_error("Invalid legacy world schedule completion contract");

            auto flow = content.activate(completion, std::move(completionHosts), cancellation);
            steps.invoke(*flow, "run");
        }
    } catch (...) {
        if (seedFailure) std::rethrow_exception(seedFailure);
        throw;
    }
    if (cancellation && cancellation->load()) throw std::runtime_error("World schedule preparation cancelled");
    result.loanInterestNext = result.worldSchedule->firstLoanInterestDeadline();
    result.validate(content);
    return result;
}

class SessionSecurity::ScheduledDispatch {
public:
    ScheduledDispatch(SessionSecurity &security, SessionState &after, std::vector<SecurityBreachObservation> &breaches,
                      const CaughtPlayerDisconnect &disconnectPlayer, const CompanyWorldSource &source,
                      LoanInterestPhase interestPhase)
        : _security(security), _after(after), _breaches(breaches), _disconnectPlayer(disconnectPlayer),
          _interestPhase(interestPhase), _schedule(detachSchedule(after)), _source(source) {
        _schedule.selectInsertion(*_security._content);
    }

    EventEffects run(std::string_view target);

private:
    friend class SessionSecurity;
    class ResetEvent;
    class NpcUptakeEvent;
    class NpcAttemptEvent;
    class HardwareDeliveryEvent;
    class GatewayExchangeEvent;
    class GatewaySeizureEvent;
    class PlotSceneEvent;
    class OneShotEvent;
    static WorldSchedule detachSchedule(SessionState &candidate);
    void dispatchEvent(const WorldEvent &event);
    void evaluate(const WorldEvent &event);
    void bindAssignmentDeadline(std::vector<ScriptHostFunction> &actions, const WorldEvent &event,
                                const ResolvedBehavior &handler, std::optional<bool> &expiryAllowed);
    bool missionExpiryAllowed(std::string_view target, const SessionMission &mission, std::uint32_t deadline) const;
    SessionSecurity &_security;
    SessionState &_after;
    std::vector<SecurityBreachObservation> &_breaches;
    const CaughtPlayerDisconnect &_disconnectPlayer;
    LoanInterestPhase _interestPhase;
    WorldSchedule _schedule;
    EventEffects _effects;
    const CompanyWorldSource &_source;
};

class SessionSecurity::ScheduledDispatch::ResetEvent {
public:
    explicit ResetEvent(ScheduledDispatch &dispatch) : _dispatch(dispatch) {}

    void bind(std::vector<ScriptHostFunction> &actions, std::string_view owner, const ResolvedBehavior &handler,
              bool effectRegistered) {
        const bool selectsSweep = handler.requirements.contains("pack-security-reset-effects-v2")
            ? effectRegistered : handler.requirements.contains("pack-security-reset-effects-v1");
        if (selectsSweep) {
            actions.push_back(packRuleOperation("select_security_reset", ScriptKind::Nil, owner, handler,
                "Unavailable security reset provider", [this](std::string_view rule) { return prepare(rule); }));
        } else if (handler.requirements.contains("security-reset-effects-v1")) {
            actions.push_back(prepareLegacyBinding());
        } else {
            return;
        }
        actions.push_back(completeBinding());
    }

    void bindLegacy(std::vector<ScriptHostFunction> &actions, std::optional<std::uint32_t> originalDate) {
        bindLegacyRecurringEvent(actions, {"sweep_security", "security_reset_deadline",
            [this] {
                invokeCheckedPackEffect(*_dispatch._security._content, "hacker-elite:world.security-reset-legacy-flow",
                    "legacy-security-reset-flow-v1", {prepareLegacyBinding(), completeBinding()},
                    _dispatch._security._cancellation);
                if (!_started || _prepared)
                    throw std::runtime_error("Incomplete legacy security reset");
            },
            [this] { return _started; },
            [this](auto previous) {
                const auto target = legacyRule();
                auto &security = _dispatch._security;
                if (target == securityResetTarget) return security._reset.nextDeadline(previous);
                if (!security._reset.checkActive())
                    throw std::runtime_error("Selected reset cadence is unavailable");
                return SecurityResetRule(*security._content, security._cancellation, target).nextDeadline(previous);
            }}, originalDate);
    }

    void finish() const {
        if (_prepared) throw std::runtime_error("Prepared security reset was not completed");
    }

private:
    std::string_view legacyRule() {
        const auto &security = _dispatch._security;
        if (!_legacyRule)
            _legacyRule = selectEventRule(*security._content, "hacker-elite:world.security-reset-compatibility",
                                          "security-reset-rule-selector-v1", security._cancellation);
        return *_legacyRule;
    }

    ScriptValue prepare(std::string_view rule) {
        if (std::exchange(_started, true)) throw std::runtime_error("Duplicate security reset preparation");
        _prepared.emplace(_dispatch._security.prepareResetEffects(_dispatch._after, std::nullopt, {},
            &_dispatch._schedule, &_dispatch._source.read, rule));
        return {};
    }

    ScriptHostFunction prepareLegacyBinding() {
        return {"prepare_security_reset", {}, ScriptKind::Nil, [this](auto) { return prepare(legacyRule()); }};
    }

    ScriptHostFunction completeBinding() {
        return {"complete_security_reset", {}, ScriptKind::Nil, [this](auto) -> ScriptValue {
            if (!_prepared) throw std::runtime_error("Security reset requires a prepared sweep");
            _dispatch._security.completeReset(_dispatch._after, *_prepared, &_dispatch._breaches);
            _prepared.reset();
            _dispatch._effects.reset = true;
            return {};
        }};
    }

    ScheduledDispatch &_dispatch;
    std::optional<PreparedReset> _prepared;
    std::optional<std::string> _legacyRule;
    bool _started = false;
};

class SessionSecurity::ScheduledDispatch::NpcUptakeEvent {
public:
    NpcUptakeEvent(ScheduledDispatch &dispatch, const WorldEvent &event) : _dispatch(dispatch), _event(event) {}

    void bind(std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler, bool selectsRule) {
        if (selectsRule) {
            actions.push_back(packRuleOperation("select_npc_dispatch", ScriptKind::Boolean, _event.pack.owner, handler,
                "Unavailable NPC dispatch provider", [this](std::string_view rule) { return prepare(rule); }));
        } else {
            actions.push_back(prepareLegacyBinding());
        }
        actions.push_back(queueBinding());
        if (handler.requirements.contains("pack-npc-dispatch-attempt-v1")) {
            using enum ScriptKind;
            actions.push_back({"queue_npc_attempt", {String}, Nil,
                [this, provider = handler.provider](auto args) -> ScriptValue {
                    const auto event = resolvePackBehavior(std::get<std::string>(args[0]), _event.pack.owner, provider);
                    if (!event) throw std::runtime_error("Unavailable NPC attempt event");
                    queueAttempt(*event);
                    return {};
                }});
        }
        actions.push_back(completeBinding());
    }

    void bindLegacy(std::vector<ScriptHostFunction> &actions, std::optional<std::uint32_t> originalDate) {
        bindLegacyRecurringEvent(actions, {"dispatch_npc_mission", "npc_dispatch_deadline",
            [this] {
                const auto &security = _dispatch._security;
                invokeCheckedPackEffect(*security._content, "hacker-elite:missions.npc-dispatch-legacy-flow",
                    "legacy-npc-dispatch-flow-v1", {prepareLegacyBinding(), queueBinding(), completeBinding()},
                    security._cancellation, {}, "NPC dispatch effects evaluation failed");
                if (!_started || _prepared)
                    throw ScriptError(ScriptFailure::Runtime, "Incomplete legacy NPC dispatch");
            },
            [this] { return _started; },
            [this](auto previous) {
                const auto &security = _dispatch._security;
                return NpcMissionDispatchRule(*security._content, security._cancellation, legacyRule())
                    .nextDeadline(previous);
            }}, originalDate);
    }

    void finish() const {
        if (_prepared)
            throw ScriptError(ScriptFailure::Runtime, "Prepared NPC dispatch was not completed");
    }

    void recordSuccessor(std::optional<std::uint32_t> successor) {
        if (_started) _dispatch._effects.npcDispatches.back().nextDate = successor.value_or(0);
    }

private:
    std::string_view legacyRule() {
        const auto &security = _dispatch._security;
        if (!_legacyRule)
            _legacyRule = selectEventRule(*security._content, "hacker-elite:missions.npc-dispatch-compatibility",
                                          "npc-dispatch-rule-selector-v1", security._cancellation);
        return *_legacyRule;
    }

    ScriptValue prepare(std::string_view rule) {
        if (std::exchange(_started, true)) throw std::runtime_error("Duplicate NPC dispatch preparation");
        const auto &security = _dispatch._security;
        _prepared.emplace(stageNpcMissionDispatch(*security._content, _dispatch._after, _dispatch._schedule,
            _event.date, _dispatch._source, security._cancellation, rule));
        return _prepared->mission != 0;
    }

    ScriptHostFunction prepareLegacyBinding() {
        return {"prepare_npc_dispatch", {}, ScriptKind::Boolean, [this](auto) { return prepare(legacyRule()); }};
    }

    void queueAttempt(PackBehaviorId event) {
        if (!_prepared || _attemptQueued) throw std::runtime_error("NPC attempt requires a fresh assignment");
        const auto &security = _dispatch._security;
        queueNpcDispatchAttempt(*security._content, _dispatch._after, _dispatch._schedule, *_prepared,
                                security._cancellation, event);
        _attemptQueued = true;
    }

    ScriptHostFunction queueBinding() {
        return {"queue_npc_dispatch_attempt", {}, ScriptKind::Nil, [this](auto) -> ScriptValue {
            queueAttempt({basePackId, npcAttemptEventName});
            return {};
        }};
    }

    ScriptHostFunction completeBinding() {
        return {"complete_npc_dispatch", {}, ScriptKind::Nil, [this](auto) -> ScriptValue {
            if (!_prepared || _attemptQueued != (_prepared->mission != 0))
                throw std::runtime_error("NPC dispatch completion requires its scheduled attempt");
            _prepared->eventSequence = _event.sequence;
            _prepared->scheduledDate = _event.date;
            auto &effects = _dispatch._effects;
            effects.npcBorn |= _prepared->created;
            effects.generated |= _prepared->created;
            effects.npcDispatches.push_back(std::move(*_prepared));
            _prepared.reset();
            return {};
        }};
    }

    ScheduledDispatch &_dispatch;
    const WorldEvent &_event;
    std::optional<NpcDispatchObservation> _prepared;
    std::optional<std::string> _legacyRule;
    bool _started = false;
    bool _attemptQueued = false;
};

class SessionSecurity::ScheduledDispatch::NpcAttemptEvent {
public:
    NpcAttemptEvent(ScheduledDispatch &dispatch, const WorldEvent &event) : _dispatch(dispatch), _event(event) {}

    void bind(std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler) {
        using enum ScriptKind;
        _investigator = _event.pack.payload;
        if (_investigator.empty()) throw std::runtime_error("NPC attempt effect requires a saved investigator");
        if (handler.requirements.contains("pack-npc-attempt-effects-v1")) {
            actions.push_back(packRuleOperation("select_npc_attempt", Boolean, _event.pack.owner, handler,
                "Unavailable NPC attempt provider", [this](std::string_view rule) { return stage({.attempt = rule}); }));
            actions.push_back({"select_npc_attempt_rules", {String, String}, Boolean,
                [this, provider = handler.provider](auto args) -> ScriptValue {
                    const auto &owner = _event.pack.owner;
                    const auto attempt = requirePackBehavior(std::get<std::string>(args[0]), owner, provider,
                                                             "Unavailable NPC attempt provider");
                    const auto queue = requirePackBehavior(std::get<std::string>(args[1]), owner, provider,
                                                           "Unavailable NPC attempt queue provider");
                    return stage({.attempt = attempt, .queue = queue});
                }});
        } else {
            actions.push_back({"attempt_npc_mission", {String}, Nil, [this](auto args) {
                checkName(std::get<std::string>(args[0]));
                return applyLegacy();
            }});
            actions.push_back({"apply", {}, Nil, [this](auto) { return applyLegacy(); }});
            if (!handler.requirements.contains("npc-attempt-effects-v1")) return;
            actions.push_back({"prepare_npc_attempt", {String}, Boolean, [this](auto args) {
                checkName(std::get<std::string>(args[0]));
                return stage({.attempt = legacyRule()});
            }});
        }
        actions.push_back(completionBinding());
    }

    void finish() const {
        if (_prepared)
            throw ScriptError(ScriptFailure::Runtime, "Prepared NPC attempt was not completed");
    }

private:
    void checkName(std::string_view name) const {
        if (name != _investigator) throw std::runtime_error("NPC attempt requires the saved investigator");
    }

    std::string legacyRule() const {
        const auto &security = _dispatch._security;
        return selectEventRule(*security._content, "hacker-elite:missions.npc-attempt-compatibility",
                               "npc-attempt-rule-selector-v1", security._cancellation);
    }

    NpcAttemptObservation prepare(NpcAttemptRules rules) {
        if (std::exchange(_started, true)) throw std::runtime_error("Duplicate pack event effect");
        const auto &security = _dispatch._security;
        return stageNpcMissionAttempt(*security._content, _dispatch._after, _dispatch._schedule, _investigator,
            _dispatch._source.read, _dispatch._disconnectPlayer, security._cancellation, _dispatch._source, rules);
    }

    ScriptValue stage(NpcAttemptRules rules) {
        _prepared.emplace(prepare(rules));
        return _prepared->consumed;
    }

    ScriptValue applyLegacy() {
        if (_started) throw std::runtime_error("Duplicate pack event effect");
        using enum ScriptKind;
        const auto &security = _dispatch._security;
        invokeCheckedPackEffect(*security._content, "hacker-elite:missions.npc-attempt-legacy-flow",
            "legacy-npc-attempt-flow-v1", {
                {"prepare_npc_attempt", {}, Boolean, [this](auto) { return stage({.attempt = legacyRule()}); }},
                completionBinding(),
            }, security._cancellation, {}, "NPC attempt effects evaluation failed");
        if (!_started || _prepared)
            throw ScriptError(ScriptFailure::Runtime, "Incomplete legacy NPC attempt");
        return {};
    }

    ScriptHostFunction completionBinding() {
        using enum ScriptKind;
        return {"complete_npc_attempt", {Boolean}, Nil, [this](auto args) -> ScriptValue {
            if (!_prepared || _prepared->consumed != std::get<bool>(args[0]))
                throw std::runtime_error("NPC attempt completion requires the selected mission outcome");
            complete(std::move(*_prepared));
            _prepared.reset();
            return {};
        }};
    }

    void complete(NpcAttemptObservation observation) {
        const auto &security = _dispatch._security;
        completeNpcMissionAttempt(*security._content, _dispatch._after, _dispatch._schedule, observation,
                               security._cancellation);
        observation.eventSequence = _event.sequence;
        observation.scheduledDate = _event.date;
        auto &effects = _dispatch._effects;
        effects.generated |= observation.connection && observation.connection->computersAdded;
        effects.npcCaught |= observation.caught;
        effects.npcAttempts.push_back(std::move(observation));
    }

    ScheduledDispatch &_dispatch;
    const WorldEvent &_event;
    std::string_view _investigator;
    std::optional<NpcAttemptObservation> _prepared;
    bool _started = false;
};

WorldSchedule SessionSecurity::ScheduledDispatch::detachSchedule(SessionState &candidate) {
    // Pending callbacks see a valid candidate without a half-detached queue.
    // The complete queue is validated and published with all of their effects.
    auto schedule = std::move(*candidate.worldSchedule);
    candidate.worldSchedule.reset();
    return schedule;
}

void SessionSecurity::ScheduledDispatch::dispatchEvent(const WorldEvent &event) {
    const WorldDispatchTiming timing(event.pack.name);
    const auto preserveNpcFailure = [&] {
        const auto effect = registeredEventEffect(*_security._content, event.pack);
        return effect == npcAttemptEventName || effect == "npc-dispatch";
    };
    try {
        evaluate(event);
    } catch (const ComputerDestructionNewsError &) {
        throw;
    } catch (const AllDeletionNewsError &) {
        throw;
    } catch (const ScriptError &error) {
        if (preserveNpcFailure()) throw;
        throw ScriptError(error.reason, "Scheduled world event evaluation failed");
    } catch (...) {
        if (preserveNpcFailure()) throw;
        throw std::runtime_error("Scheduled world event evaluation failed");
    }
}

SessionSecurity::EventEffects SessionSecurity::ScheduledDispatch::run(std::string_view target) {
    using enum ScriptKind;
    const auto &content = *_security._content;
    const auto &cancellation = _security._cancellation;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto run = exports.find("run");
    if (!selected.requirements.contains("world-dispatch-update-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || run == exports.end() || !run->second.arguments.empty() || run->second.result != Nil)
        throw std::runtime_error("Invalid world dispatch update contract");

    bool evaluated = false;
    bool appliedSpeed = false;
    const auto date = _after.date;
    const auto dispatchBefore = [&](std::string_view rule, std::int64_t before) -> ScriptValue {
        if (std::exchange(evaluated, true)) throw std::runtime_error("World dispatch evaluated the queue twice");
        if (before < 0 || before > date) throw std::runtime_error("Invalid world dispatch cutoff");
        return dispatchPackBatches(content, _schedule, static_cast<std::uint32_t>(before), rule, cancellation,
                                  [&](const WorldEvent &event) { dispatchEvent(event); });
    };
    constexpr auto unavailable = "World dispatch selected an unavailable batch policy";
    std::vector<ScriptHostFunction> hosts{
        packRuleOperation("dispatch_due", Boolean, "hacker-elite", selected,
                          unavailable, [&](std::string_view rule) {
            return dispatchBefore(rule, date);
        }),
        {"is_terminal", {}, Boolean, [&](auto) { return _after.obituary.has_value(); }},
        packRuleOperation("apply_speed", Nil, "hacker-elite", selected,
                          "World dispatch selected an unavailable speed rule", [&](std::string_view rule) -> ScriptValue {
            if (!evaluated || std::exchange(appliedSpeed, true))
                throw std::runtime_error("World dispatch applied speed out of sequence");
            _after.speed = postDispatchSpeed(content, rule, _after.speed, _after.obituary.has_value(), cancellation);
            return {};
        }),
    };
    if (selected.requirements.contains("world-dispatch-cutoff-v1")) {
        hosts.push_back({"dispatch_date", {}, Integer, [date](auto) { return std::int64_t(date); }});
        hosts.push_back({"dispatch_due_before", {String, Integer}, Boolean, [&](auto args) {
            const auto rule = requirePackBehavior(std::get<std::string>(args[0]), "hacker-elite", selected.provider, unavailable);
            return dispatchBefore(rule, std::get<std::int64_t>(args[1]));
        }});
    }
    invokeCheckedPackFlow(content, target, "run", std::move(hosts), cancellation, {}, "World dispatch update evaluation failed");
    if (!evaluated) throw std::runtime_error("World dispatch omitted queue evaluation");
    _after.loanInterestNext = _schedule.firstLoanInterestDeadline();
    _after.worldSchedule = std::move(_schedule);
    _after.validate(*_security._content);
    return std::move(_effects);
}

namespace {
void requireConsumedEffect(bool applied, std::optional<std::uint32_t> successor) {
    if (!applied || successor)
        throw std::runtime_error("Pack event must apply once and consume its entry");
}
} // namespace

class SessionSecurity::ScheduledDispatch::HardwareDeliveryEvent {
public:
    HardwareDeliveryEvent(ScheduledDispatch &dispatch, const WorldEvent &event, std::string_view target)
        : _dispatch(dispatch), _event(event), _target(target), _order(hardwareEventOrder(event)),
          _warning(isHardwareWarningEvent(event)) {}

    void bind(std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler) {
        using enum ScriptKind;
        const bool selectsDelivery = handler.requirements.contains("pack-hardware-delivery-rule-v1");
        const bool authoredWarning = _warning && handler.requirements.contains("hardware-warning-notice-v1");
        const bool authoredInstall = !_warning && handler.requirements.contains("hardware-install-notice-v1");
        if (authoredWarning) {
            actions.push_back({"warning_notice", {String, String, String, String}, Nil, [this](auto args) -> ScriptValue {
                if (_text || _applied) throw std::runtime_error("Hardware warning requires one notice before delivery");
                _text = HardwareDeliveryText::fromScript(args);
                return {};
            }});
        }
        if (authoredInstall) {
            actions.push_back({"installation_notice", {String, String, String, String}, Nil,
                [this](auto args) -> ScriptValue {
                    if (_applied || _text || (!_installStaged && !_prepared))
                        throw std::runtime_error("Installation requires one notice after its effect");
                    auto text = HardwareDeliveryText::fromScript(args);
                    if (_installStaged) {
                        appendHardwareDeliveryNotice(_dispatch._after, _order, _target, text);
                        _applied = true;
                    } else {
                        _text = std::move(text);
                    }
                    return {};
                }});
        }
        actions.push_back({"hardware_warning", {}, Boolean, [this](auto) { return _warning; }});
        actions.push_back({"order_kind", {}, String, [this](auto) { return std::string(hardwareKindName(_order.kind)); }});
        actions.push_back({"order_amount", {}, Integer, [this](auto) { return std::int64_t(_order.amount); }});
        actions.push_back({"order_price", {}, Integer, [this](auto) { return std::int64_t(_order.price); }});
        if (!selectsDelivery) {
            actions.push_back({_warning ? "warn_hardware_order" : "install_hardware_order",
                {String, Integer, Integer}, authoredInstall ? Boolean : Nil,
                [this, authoredWarning, authoredInstall](auto args) {
                    checkOrder(args);
                    return deliverLegacy(authoredWarning, authoredInstall);
                }});
            if (!authoredInstall)
                actions.push_back({"apply", {}, Nil, [this, authoredWarning](auto) {
                    return deliverLegacy(authoredWarning, false);
                }});
        }
        if (!handler.requirements.contains("hardware-delivery-effects-v1")) return;
        if (selectsDelivery) {
            actions.push_back(packRuleOperation("select_hardware_delivery", Boolean, _event.pack.owner, handler,
                "Unavailable hardware delivery rule", [this](std::string_view rule) { return prepare(rule); }));
        } else {
            actions.push_back({"prepare_hardware_delivery", {String, Integer, Integer}, Boolean, [this](auto args) {
                checkOrder(args);
                return prepare(legacyRule());
            }});
        }
        if (handler.requirements.contains(defaultHardwareNoticeFeature))
            actions.push_back({"default_hardware_notice", {}, Nil, [this](auto) { return describe(); }});
        actions.push_back({"complete_hardware_delivery", {}, Nil, [this](auto) { return complete(_target); }});
    }

    void finish(std::optional<std::uint32_t> successor) const { requireConsumedEffect(_applied, successor); }

private:
    void checkOrder(std::span<const ScriptValue> args) const {
        if (std::get<std::string>(args[0]) != hardwareKindName(_order.kind) ||
            std::get<std::int64_t>(args[1]) != _order.amount || std::get<std::int64_t>(args[2]) != _order.price)
            throw std::runtime_error("Hardware delivery requires the saved order");
    }

    std::string legacyRule() const {
        const auto &security = _dispatch._security;
        const std::array<ScriptValue, 1> args{_warning};
        return selectEventRule(*security._content, "hacker-elite:hardware.delivery-compatibility",
                               "hardware-delivery-selector-v1", security._cancellation, args);
    }

    ScriptValue prepare(std::string_view rule) {
        if (_applied || _prepared) throw std::runtime_error("Duplicate pack event effect");
        const auto &security = _dispatch._security;
        _prepared.emplace(*security._content, _dispatch._after, _event, security._resources, security._cancellation, rule);
        return _prepared->outcome() == HardwareDeliveryOutcome::Refunded;
    }

    ScriptValue describe() {
        if (_applied || _installStaged || !_prepared || _text)
            throw std::runtime_error("Default hardware notice requires a prepared delivery");
        const auto &security = _dispatch._security;
        _text = defaultHardwareDeliveryNotice(*security._content, _order.kind, _prepared->outcome(),
                                              _prepared->partialRefund(), security._cancellation);
        return {};
    }

    ScriptValue complete(std::string_view producer) {
        if (_applied || _installStaged || !_prepared || !_text)
            throw std::runtime_error("Hardware delivery completion requires a prepared outcome and notice");
        const auto &security = _dispatch._security;
        _prepared->apply(*security._content, _dispatch._after, security._cancellation);
        appendHardwareDeliveryNotice(_dispatch._after, _order, producer, *_text);
        _applied = true;
        return {};
    }

    ScriptValue deliverLegacy(bool authoredWarning, bool authoredInstall) {
        using enum ScriptKind;
        if (authoredWarning && !_text) throw std::runtime_error("Missing hardware warning notice");
        if (_applied || _prepared) throw std::runtime_error("Duplicate pack event effect");
        std::vector<ScriptHostFunction> effects{
            {"prepare_hardware_delivery", {}, Boolean, [this](auto) { return prepare(legacyRule()); }},
        };
        if (authoredInstall) {
            effects.push_back({"stage_hardware_installation", {}, Nil, [this](auto) -> ScriptValue {
                if (_installStaged || !_prepared)
                    throw std::runtime_error("Installation requires one prepared hardware delivery");
                const auto &security = _dispatch._security;
                _prepared->apply(*security._content, _dispatch._after, security._cancellation);
                _installStaged = true;
                return {};
            }});
        } else {
            if (!authoredWarning)
                effects.push_back({"default_hardware_notice", {}, Nil, [this](auto) { return describe(); }});
            effects.push_back({"complete_hardware_delivery", {}, Nil, [this, authoredWarning](auto) {
                return complete(authoredWarning ? std::string_view(_target) : hardwareMarketTarget);
            }});
        }
        const auto &security = _dispatch._security;
        const std::array<ScriptValue, 2> args{authoredWarning, authoredInstall};
        invokeCheckedPackEffect(*security._content, "hacker-elite:hardware.delivery-legacy-effects",
                                "legacy-hardware-delivery-v1", std::move(effects), security._cancellation, args);
        if (authoredInstall && _installStaged) return _prepared->outcome() == HardwareDeliveryOutcome::Refunded;
        if (!_applied) throw std::runtime_error("Legacy hardware delivery omitted its effect");
        return {};
    }

    ScheduledDispatch &_dispatch;
    const WorldEvent &_event;
    std::string _target;
    HardwareOrder _order;
    std::optional<HardwareDeliveryText> _text;
    std::optional<PreparedHardwareDelivery> _prepared;
    bool _warning;
    bool _installStaged = false;
    bool _applied = false;
};

class SessionSecurity::ScheduledDispatch::GatewayExchangeEvent {
public:
    GatewayExchangeEvent(ScheduledDispatch &dispatch, const WorldEvent &event, std::string_view target)
        : _dispatch(dispatch), _event(event), _target(target), _order(gatewayExchangeOrder(event)) {}

    void bind(std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler) {
        using enum ScriptKind;
        actions.push_back({"exchange_definition", {}, String, [this](auto) { return _order.definition; }});
        actions.push_back({"exchange_cpu_limit", {}, Integer, [this](auto) { return std::int64_t(_order.maxCpus); }});
        actions.push_back({"exchange_memory_limit", {}, Integer, [this](auto) { return std::int64_t(_order.maxMemory); }});
        actions.push_back({"exchange_security_limit", {}, Integer, [this](auto) { return std::int64_t(_order.maxSecurity); }});
        actions.push_back({"exchange_value", {}, Integer, [this](auto) { return std::int64_t(_order.value); }});
        if (handler.requirements.contains("gateway-ready-effects-v1")) {
            if (handler.requirements.contains("pack-gateway-delivery-rule-v1")) {
                actions.push_back(packRuleOperation("select_gateway_delivery", Nil, _event.pack.owner, handler,
                    "Unavailable gateway delivery rule", [this](std::string_view rule) { return stage(rule); }));
            } else {
                actions.push_back({"stage_gateway_exchange", {String}, Nil, [this](auto args) {
                    checkDefinition(args[0]);
                    return stage(legacyRule());
                }});
            }
            const bool senderIdentity = handler.requirements.contains("gateway-ready-sender-v1");
            if (handler.requirements.contains("gateway-exchange-sender-v1")) {
                actions.push_back({"gateway_exchange_sender", {}, String, [this](auto) -> ScriptValue {
                    const auto &security = _dispatch._security;
                    return gatewayExchangeSender(*security._content, security._cancellation);
                }});
            }
            actions.push_back({"send_gateway_ready_notice", std::vector(senderIdentity ? 4 : 3, String), Nil,
                [this, senderIdentity](auto args) {
                    if (senderIdentity) return complete(args.subspan(1), std::get<std::string>(args[0]));
                    return complete(args);
                }});
            return;
        }

        const bool authoredNotice = handler.requirements.contains("gateway-ready-notice-v1");
        const auto deliveryArgs = authoredNotice ? std::vector(4, String) : std::vector{String};
        actions.push_back({"deliver_gateway_exchange", deliveryArgs, Nil, [this](auto args) {
            checkDefinition(args[0]);
            return deliverLegacy(args.subspan(1));
        }});
        if (!authoredNotice)
            actions.push_back({"apply", {}, Nil, [this](auto) { return deliverLegacy({}); }});
    }

    void finish(std::optional<std::uint32_t> successor) const { requireConsumedEffect(_applied, successor); }

private:
    void checkDefinition(const ScriptValue &definition) const {
        if (std::get<std::string>(definition) != _order.definition)
            throw std::runtime_error("Gateway exchange requires the saved definition");
    }

    std::string legacyRule() const {
        const auto &security = _dispatch._security;
        return selectEventRule(*security._content, "hacker-elite:gateway.delivery-compatibility",
                               "gateway-delivery-selector-v1", security._cancellation);
    }

    ScriptValue stage(std::string_view rule) {
        if (_staged) throw std::runtime_error("Duplicate pack event effect");
        const auto &security = _dispatch._security;
        stageGatewayExchange(*security._content, _dispatch._after, _event, rule, security._cancellation);
        _staged = true;
        return {};
    }

    ScriptValue complete(std::span<const ScriptValue> notice, std::optional<std::string> sender = {}) {
        if (_applied || !_staged)
            throw std::runtime_error("A Gateway Ready notice requires one staged exchange");
        const auto &security = _dispatch._security;
        if (notice.empty()) {
            sendLegacyGatewayReadyNotice(*security._content, _dispatch._after, security._cancellation);
        } else {
            if (!sender) sender = gatewayExchangeSender(*security._content, security._cancellation);
            const auto field = [this](const ScriptValue &key) {
                return SessionText{_target, std::get<std::string>(key), {}};
            };
            appendActorNotice(_dispatch._after, PlayerActor{},
                {std::move(*sender), field(notice[0]), field(notice[1]), field(notice[2])});
        }
        _applied = true;
        return {};
    }

    ScriptValue deliverLegacy(std::span<const ScriptValue> notice) {
        using enum ScriptKind;
        if (_applied) throw std::runtime_error("Duplicate pack event effect");
        const bool authored = !notice.empty();
        const std::array<ScriptValue, 1> args{authored};
        const auto &security = _dispatch._security;
        invokeCheckedPackEffect(*security._content, "hacker-elite:gateway.delivery-legacy-effects",
            "legacy-gateway-ready-effects-v1", {
                {"stage_gateway_exchange", {}, Nil, [this](auto) { return stage(legacyRule()); }},
                {"send_gateway_ready_notice", {}, Nil, [this, notice](auto) {
                    if (notice.empty()) throw std::runtime_error("Gateway Ready notice keys are unavailable");
                    return complete(notice);
                }},
                {"send_legacy_gateway_ready_notice", {}, Nil, [this, authored](auto) {
                    if (authored) throw std::runtime_error("Gateway Ready notice requires the supplied keys");
                    return complete({});
                }},
            }, security._cancellation, args);
        if (!_applied) throw std::runtime_error("Legacy gateway delivery omitted its Ready notice");
        return {};
    }

    ScheduledDispatch &_dispatch;
    const WorldEvent &_event;
    std::string _target;
    GatewayExchange _order;
    bool _staged = false;
    bool _applied = false;
};

class SessionSecurity::ScheduledDispatch::GatewaySeizureEvent {
public:
    GatewaySeizureEvent(ScheduledDispatch &dispatch, const WorldEvent &event)
        : _dispatch(dispatch), _payload(savedCapture(event)), _warning(isGatewaySeizureWarningEvent(event)) {}

    void bind(std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler, std::string_view target,
              std::string_view owner) {
        using enum ScriptKind;
        const bool scriptedEffects = handler.requirements.contains("gateway-seizure-effects-v1");
        const bool selectsRule = handler.requirements.contains("pack-gateway-seizure-selector-v1");
        actions.push_back({"seizure_warning", {}, Boolean, [this](auto) { return _warning; }});
        actions.push_back({"seizure_subject", {}, String, [this](auto) { return _payload.name; }});
        actions.push_back({"seizure_gateway_id", {}, Integer,
            [this](auto) { return std::int64_t(_payload.gatewayId); }});
        if (_warning && handler.requirements.contains("pack-gateway-warning-effects-v1")) {
            actions.push_back(packRuleOperation("prepare_gateway_warning", Nil, owner, handler,
                "Unavailable Gateway warning selector", [this](std::string_view selector) { return stageWarning(selector); }));
            actions.push_back(warningProjectionBinding(owner, handler));
        }
        if (_warning && selectsRule) {
            actions.push_back(packRuleOperation("select_gateway_warning", Nil, owner, handler,
                "Unavailable Gateway warning selector", [this](std::string_view selector) { return warn(selector); }));
            return;
        }
        if (_warning) {
            actions.push_back({"warn_gateway_seizure", {String, Integer}, Nil, [this](auto args) {
                checkIdentity(args);
                return warn();
            }});
            if (!scriptedEffects)
                actions.push_back({"apply", {}, Nil, [this](auto) { return warn(); }});
            return;
        }

        if (scriptedEffects) {
            auto effects = completionBindings(target);
            if (selectsRule) {
                actions.push_back(packRuleOperation("select_gateway_seizure", String, owner, handler,
                    "Unavailable Gateway seizure selector", [this](std::string_view selector) { return prepare(selector); }));
            } else {
                actions.push_back({"prepare_gateway_seizure", {String, Integer}, String, [this](auto args) {
                    checkIdentity(args);
                    return prepare();
                }});
            }
            actions.insert(actions.end(), std::make_move_iterator(effects.begin()), std::make_move_iterator(effects.end()));
            return;
        }

        actions.push_back({"resolve_gateway_seizure", {String, Integer}, Nil, [this](auto args) {
            checkIdentity(args);
            return applyLegacy();
        }});
        actions.push_back({"apply", {}, Nil, [this](auto) { return applyLegacy(); }});
    }

    void finish(std::optional<std::uint32_t> successor) const { requireConsumedEffect(_applied, successor); }

private:
    static const GatewaySeizureEventData &savedCapture(const WorldEvent &event) {
        if (!isGatewaySeizureEvent(event) || !event.seizure)
            throw std::runtime_error("Gateway seizure effect requires a saved seizure capture");
        return *event.seizure;
    }

    void checkIdentity(std::span<const ScriptValue> args) const {
        if (std::get<std::string>(args[0]) != _payload.name || std::get<std::int64_t>(args[1]) != _payload.gatewayId)
            throw std::runtime_error("Gateway seizure requires the saved subject and gateway");
    }

    static constexpr std::string_view legacySelector = "hacker-elite:world.gateway-seizure-selector";

    std::string selectRule(std::string_view selector) const {
        const auto &security = _dispatch._security;
        const std::array<ScriptValue, 1> args{_warning};
        return selectEventRule(*security._content, selector,
                               "gateway-seizure-selector-v1", security._cancellation, args);
    }

    ScriptHostFunction warningProjectionBinding(std::string_view owner, const ResolvedBehavior &handler) {
        return packRuleOperation("apply_gateway_warning", ScriptKind::Nil, owner, handler,
            "Unavailable Gateway warning proximity rule", [this](std::string_view rule) { return applyWarning(rule); });
    }

    ScriptValue warn(std::string_view selector = legacySelector) {
        const auto &security = _dispatch._security;
        constexpr auto flow = "hacker-elite:world.gateway-warning-legacy-effects";
        const auto &content = *security._content;
        invokeCheckedPackEffect(content, flow, "pack-gateway-warning-effects-v1", {
            {"prepare_gateway_warning", {}, ScriptKind::Nil, [this, selector](auto) { return stageWarning(selector); }},
            warningProjectionBinding("hacker-elite", content.behavior(flow)),
        }, security._cancellation);
        if (!_applied) throw std::runtime_error("Legacy Gateway warning omitted its effect");
        return {};
    }

    ScriptValue prepare(std::string_view selector = legacySelector) {
        if (_prepared) throw std::runtime_error("Duplicate Gateway seizure preparation");
        _prepared = resolve(selectRule(selector));
        switch (_prepared->kind) {
        case GatewaySeizureKind::None: return std::string("none");
        case GatewaySeizureKind::Escaped: return std::string("escape");
        case GatewaySeizureKind::Disavowed: return std::string("disavow");
        }
        throw std::logic_error("Unknown Gateway seizure outcome");
    }

    const GatewaySeizureOutcome &requireOutcome(GatewaySeizureKind kind) const {
        if (_applied || !_prepared || _prepared->kind != kind)
            throw std::runtime_error("Gateway seizure effect must match its prepared outcome");
        return *_prepared;
    }

    std::vector<ScriptHostFunction> completionBindings(std::string_view producer) {
        using enum ScriptKind;
        return {
            {"finish_gateway_seizure", {}, Nil, [this](auto) -> ScriptValue {
                requireOutcome(GatewaySeizureKind::None);
                _applied = true;
                return {};
            }},
            {"apply_gateway_escape", {}, Nil, [this](auto) -> ScriptValue {
                applyEscape(requireOutcome(GatewaySeizureKind::Escaped));
                _applied = true;
                return {};
            }},
            {"capture_gateway_disavowal", {String}, Nil, [this, producer = std::string(producer)](auto args) -> ScriptValue {
                requireOutcome(GatewaySeizureKind::Disavowed);
                captureDisavowal(producer, std::get<std::string>(args[0]));
                _applied = true;
                return {};
            }},
        };
    }

    ScriptValue applyLegacy() {
        if (_applied) throw std::runtime_error("Duplicate pack event effect");
        auto effects = completionBindings(gatewaySeizureTarget);
        effects.push_back({"prepare_gateway_seizure", {}, ScriptKind::String, [this](auto) { return prepare(); }});
        const auto &security = _dispatch._security;
        invokeCheckedPackEffect(*security._content, "hacker-elite:world.gateway-seizure-legacy-effects",
                                "legacy-seizure-effects-v1", std::move(effects), security._cancellation);
        if (!_applied) throw std::runtime_error("Legacy Gateway seizure omitted its effect");
        return {};
    }

    bool playerSubject() const;
    ScriptValue stageWarning(std::string_view selector);
    ScriptValue applyWarning(std::string_view target);
    GatewaySeizureOutcome resolve(std::string_view target);
    void applyEscape(const GatewaySeizureOutcome &outcome);
    void captureDisavowal(std::string producer, std::string key);

    ScheduledDispatch &_dispatch;
    const GatewaySeizureEventData &_payload;
    const bool _warning;
    struct Warning {
        std::int32_t proximity, increment;
    };
    std::optional<Warning> _preparedWarning;
    std::optional<GatewaySeizureOutcome> _prepared;
    bool _applied = false;
};

bool SessionSecurity::ScheduledDispatch::GatewaySeizureEvent::playerSubject() const {
    constexpr auto target = "hacker-elite:world.gateway-seizure-subject";
    const auto &security = _dispatch._security;
    const auto &content = *security._content;
    if (content.behavior(target).declaration.stateSchema)
        throw std::runtime_error("Gateway seizure subject policy must be stateless");
    const auto rule = content.activate(target, {}, security._cancellation);
    const std::array<ScriptValue, 1> args{_payload.name};
    return std::get<bool>(rule->invoke("classify", args, security._cancellation));
}

ScriptValue SessionSecurity::ScheduledDispatch::GatewaySeizureEvent::stageWarning(std::string_view selector) {
    if (_applied || _preparedWarning) throw std::runtime_error("Duplicate Gateway warning preparation");
    const auto &gateway = _dispatch._after.gateway;
    if (!gateway.proximity) throw std::runtime_error("Gateway proximity history is unknown");
    const auto &security = _dispatch._security;
    const auto target = selectRule(selector);
    GatewaySeizureRule rule(*security._content, target, security._cancellation);
    const auto delta = rule.warning({playerSubject(), _payload.gatewayId, gateway.instanceId}, *gateway.proximity);
    _preparedWarning = Warning{*gateway.proximity, delta};
    return {};
}

ScriptValue SessionSecurity::ScheduledDispatch::GatewaySeizureEvent::applyWarning(std::string_view target) {
    auto &gateway = _dispatch._after.gateway;
    if (_applied || !_preparedWarning || gateway.proximity != _preparedWarning->proximity)
        throw std::runtime_error("Gateway warning requires its prepared proximity");
    const auto &security = _dispatch._security;
    gateway.proximity = applyGatewayWarningProximity(*security._content, target, _preparedWarning->proximity,
                                                     _preparedWarning->increment, security._cancellation);
    _preparedWarning.reset();
    _applied = true;
    return {};
}

GatewaySeizureOutcome SessionSecurity::ScheduledDispatch::GatewaySeizureEvent::resolve(std::string_view target) {
    const auto &candidate = _dispatch._after;
    const bool player = playerSubject();
    if (!player && !candidate.findActor(_payload.name))
        throw std::runtime_error("Seizure person is unavailable");
    const auto &security = _dispatch._security;
    GatewaySeizureRule rule(*security._content, target, security._cancellation);
    const auto outcome = rule.resolve({player, _payload.gatewayId, candidate.gateway.instanceId});
    if (outcome.kind != GatewaySeizureKind::Escaped && (outcome.uplinkDelta || outcome.neuromancerDelta))
        throw std::runtime_error("Non-escape seizure rating effects are unavailable");
    return outcome;
}

void SessionSecurity::ScheduledDispatch::GatewaySeizureEvent::applyEscape(const GatewaySeizureOutcome &outcome) {
    auto &candidate = _dispatch._after;
    candidate = _dispatch._security._mail.prepareGatewayEscape(candidate, {outcome.uplinkDelta, outcome.neuromancerDelta});
}

void SessionSecurity::ScheduledDispatch::GatewaySeizureEvent::captureDisavowal(std::string producer, std::string key) {
    const auto &security = _dispatch._security;
    auto &candidate = _dispatch._after;
    const auto &content = *security._content;
    SessionText reason{std::move(producer), std::move(key),
        {{"date", formatGameDate(content.catalogs(), "en", GameDate(candidate.date)).longText.message.text},
         {"reason", formatSessionText(content, "en", _payload.reason)}}};
    candidate.obituary = captureObituary(content, candidate, std::move(reason), security._cancellation);
}

class SessionSecurity::ScheduledDispatch::PlotSceneEvent {
public:
    PlotSceneEvent(ScheduledDispatch &dispatch, const WorldEvent &event)
        : _dispatch(dispatch), _scene(savedScene(event)), _owner(event.pack.owner) {}

    void bind(std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler) {
        using enum ScriptKind;
        actions.push_back({"plot_act", {}, Integer, [this](auto) { return std::int64_t(_scene.act); }});
        actions.push_back({"plot_scene", {}, Integer, [this](auto) { return std::int64_t(_scene.scene); }});
        if (handler.requirements.contains("plot-event-admission-v1")) {
            actions.push_back(packRuleOperation("select_plot_scene", Boolean, _owner, handler,
                "Unavailable plot scene rule", [this](std::string_view rule) {
                    prepare(rule);
                    return _prepared->queueChanged;
                }));
            actions.push_back({"complete_plot_scene", {String}, Nil, [this, provider = handler.provider](auto args) {
                return complete({std::get<std::string>(args[0]), _owner, provider});
            }});
            return;
        }

        const ScriptHostFunction completion{"complete_plot_scene", {}, Nil, [this](auto) { return complete(); }};
        if (handler.requirements.contains("pack-plot-scene-rule-v1")) {
            actions.push_back(packRuleOperation("select_plot_scene", Nil, _owner, handler,
                "Unavailable plot scene rule", [this](std::string_view rule) { return prepare(rule); }));
            actions.push_back(completion);
            return;
        }

        actions.push_back({"run_plot_scene", {Integer, Integer}, Nil, [this, completion](auto args) {
            checkIdentity(args);
            return playLegacy(completion);
        }});
        actions.push_back({"apply", {}, Nil, [this, completion](auto) { return playLegacy(completion); }});
        if (handler.requirements.contains("plot-scene-effects-v1")) {
            actions.push_back({"prepare_plot_scene", {Integer, Integer}, Nil, [this](auto args) {
                checkIdentity(args);
                return prepare(legacyRule());
            }});
            actions.push_back(completion);
        }
    }

    void checkPrepared() const {
        if (_prepared) throw ScriptError(ScriptFailure::Runtime, "Prepared plot scene was not completed");
    }

    void finish(std::optional<std::uint32_t> successor) const { requireConsumedEffect(_applied, successor); }

private:
    static PlotScene savedScene(const WorldEvent &event) {
        const auto captured = event.plotScene();
        if (!captured) throw std::runtime_error("Plot dispatch requires a saved scene");
        return *captured;
    }

    void checkIdentity(std::span<const ScriptValue> args) const {
        if (std::get<std::int64_t>(args[0]) != _scene.act || std::get<std::int64_t>(args[1]) != _scene.scene)
            throw std::runtime_error("Plot dispatch requires the saved act and scene");
    }

    std::string legacyRule() const {
        const auto &security = _dispatch._security;
        const std::array<ScriptValue, 2> args{std::int64_t(_scene.act), std::int64_t(_scene.scene)};
        return selectEventRule(*security._content, "hacker-elite:world.plot-scene-compatibility",
                               "plot-scene-rule-selector-v1", security._cancellation, args);
    }

    ScriptValue prepare(std::string_view rule) {
        if (_applied || _prepared) throw std::runtime_error("Duplicate pack event effect");
        const auto &security = _dispatch._security;
        _prepared.emplace(preparePlotScene(*security._content, _dispatch._after, _dispatch._schedule, _scene,
                                           _dispatch._source, security._cancellation, rule));
        return {};
    }

    PreparedPlotScene &preparedScene() {
        if (!_prepared) throw std::runtime_error("Plot scene completion requires a prepared scene");
        return *_prepared;
    }

    ScriptValue complete(PlotCompletionAdmission admission = {}) {
        const auto &security = _dispatch._security;
        auto &scene = preparedScene();
        return publish(completePlotScene(*security._content, _dispatch._schedule, std::move(scene),
                                         security._cancellation, admission));
    }

    ScriptValue publish(const PlotEffects &effects) {
        _dispatch._effects.plot.merge(effects);
        _dispatch._effects.generated |= _prepared->hostsAdded;
        _prepared.reset();
        _applied = true;
        return {};
    }

    ScriptValue playLegacy(const ScriptHostFunction &completion) {
        const auto &security = _dispatch._security;
        invokeCheckedPackEffect(*security._content, "hacker-elite:world.plot-scene-legacy-dispatch",
                                "legacy-plot-scene-dispatch-v1", {
            {"prepare_plot_scene", {}, ScriptKind::Nil, [this](auto) { return prepare(legacyRule()); }},
            completion,
        }, security._cancellation);
        if (!_applied) throw std::runtime_error("Legacy plot scene omitted its effect");
        return {};
    }

    ScheduledDispatch &_dispatch;
    const PlotScene _scene;
    const std::string &_owner;
    std::optional<PreparedPlotScene> _prepared;
    bool _applied = false;
};

class SessionSecurity::ScheduledDispatch::OneShotEvent {
public:
    bool bind(std::string_view effect, ScheduledDispatch &dispatch, const WorldEvent &event,
              std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler, std::string_view target) {
        if (effect == "gateway-exchange")
            _binding.emplace<GatewayExchangeEvent>(dispatch, event, target).bind(actions, handler);
        else if (effect == "hardware-delivery")
            _binding.emplace<HardwareDeliveryEvent>(dispatch, event, target).bind(actions, handler);
        else if (effect == "bank-robbery")
            bindRobbery(_binding.emplace<RuleEffect>(), dispatch, event, actions, handler);
        else if (effect == "plot-scene")
            _binding.emplace<PlotSceneEvent>(dispatch, event).bind(actions, handler);
        else if (effect == "person-legal")
            bindPersonLegal(_binding.emplace<RuleEffect>(), dispatch, event, actions, handler);
        else if (effect == "gateway-seizure")
            _binding.emplace<GatewaySeizureEvent>(dispatch, event).bind(actions, handler, target, event.pack.owner);
        else
            return false;
        return true;
    }

    void checkPrepared() const {
        if (const auto *plot = std::get_if<PlotSceneEvent>(&_binding)) plot->checkPrepared();
    }

    void finish(std::optional<std::uint32_t> successor) const {
        std::visit([successor](const auto &effect) {
            using Effect = std::decay_t<decltype(effect)>;
            if constexpr (!std::is_same_v<Effect, std::monostate>) effect.finish(successor);
        }, _binding);
    }

private:
    class RuleEffect {
    public:
        template<class Apply>
        bool apply(Apply operation) {
            if (std::exchange(_attempted, true)) throw std::runtime_error("Duplicate pack event effect");
            _applied = operation();
            return _applied;
        }

        void finish(std::optional<std::uint32_t> successor) const { requireConsumedEffect(_applied, successor); }

    private:
        bool _attempted = false;
        bool _applied = false;
    };

    static void bindRobbery(RuleEffect &effect, ScheduledDispatch &dispatch, const WorldEvent &event,
                            std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler) {
        using enum ScriptKind;
        const auto &security = dispatch._security;
        const auto resolve = [&dispatch, &event, &security](std::string_view rule) {
            const auto attempt = bankRobberyEventData(event);
            if (!attempt) throw std::runtime_error("Bank robbery requires a saved attempt");
            auto result = prepareBankRobberyOutcome(*security._content, dispatch._after, *attempt, rule,
                                                    security._cancellation);
            if (result.outcome == BankRobberyOutcome::Unsupported) return false;
            dispatch._after = std::move(result.state);
            return true;
        };
        const auto requireSupported = [](bool applied) -> ScriptValue {
            if (!applied) throw std::runtime_error("Bank robbery outcome is unavailable");
            return {};
        };
        if (handler.requirements.contains("pack-robbery-event-flow-v1")) {
            actions.push_back(packRuleOperation("apply_robbery_outcome", Boolean, event.pack.owner, handler,
                "Unavailable bank robbery outcome rule", [&effect, resolve](std::string_view rule) {
                    return effect.apply([&] { return resolve(rule); });
                }));
        }
        if (handler.requirements.contains("pack-robbery-outcome-rule-v1")) {
            actions.push_back(packRuleOperation("select_robbery_outcome", Nil, event.pack.owner, handler,
                "Unavailable bank robbery outcome rule", [&effect, resolve, requireSupported](std::string_view rule) {
                    return requireSupported(effect.apply([&] { return resolve(rule); }));
                }));
        }
        const auto legacy = [&effect, &security, resolve, requireSupported] {
            return requireSupported(effect.apply([&] {
                const auto rule = selectEventRule(*security._content, "hacker-elite:bank.robbery-outcome-compatibility",
                                                  "robbery-outcome-selector-v1", security._cancellation);
                return resolve(rule);
            }));
        };
        actions.push_back({"resolve_bank_robbery", {String}, Nil, [&event, legacy](auto args) {
            if (std::get<std::string>(args[0]) != event.pack.payload)
                throw std::runtime_error("Bank robbery requires the saved payload");
            return legacy();
        }});
        actions.push_back({"apply", {}, Nil, [legacy](auto) { return legacy(); }});
    }

    static void bindPersonLegal(RuleEffect &effect, ScheduledDispatch &dispatch, const WorldEvent &event,
                                std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler) {
        using enum ScriptKind;
        if (!isPersonLegalEvent(event) || !event.legal)
            throw std::runtime_error("Person legal effect requires a saved legal capture");
        const auto &security = dispatch._security;
        actions.push_back({"legal_event_kind", {}, String, [&event](auto) { return event.pack.name; }});
        actions.push_back({"legal_subject", {}, String, [&event](auto) { return event.legal->name; }});
        const auto resolve = [&dispatch, &event, &security](std::string_view rule) {
            auto &candidate = dispatch._after;
            candidate = preparePersonLegal(*security._content, candidate, dispatch._source, rule, event.pack.name,
                                           *event.legal, security._cancellation);
            dispatch._effects.legal = true;
            return true;
        };
        if (handler.requirements.contains("pack-person-legal-rule-v1")) {
            actions.push_back(packRuleOperation("select_person_legal", Nil, event.pack.owner, handler,
                "Unavailable person legal rule", [&effect, resolve](std::string_view rule) -> ScriptValue {
                    effect.apply([&] { return resolve(rule); });
                    return {};
                }));
            return;
        }
        const auto legacy = [&effect, &event, &security, resolve]() -> ScriptValue {
            effect.apply([&] {
                const std::array<ScriptValue, 1> args{event.pack.name};
                const auto rule = selectEventRule(*security._content, "hacker-elite:world.person-legal-compatibility",
                                                  "person-legal-rule-selector-v1", security._cancellation, args);
                return resolve(rule);
            });
            return {};
        };
        const auto *operation = isPersonLegalWarningEvent(event) ? "warn_person_legal" : "resolve_person_legal";
        actions.push_back({operation, {String}, Nil, [&event, legacy](auto args) {
            if (std::get<std::string>(args[0]) != event.legal->name)
                throw std::runtime_error("Person legal event requires the saved subject");
            return legacy();
        }});
        actions.push_back({"apply", {}, Nil, [legacy](auto) { return legacy(); }});
    }

    std::variant<std::monostate, GatewayExchangeEvent, HardwareDeliveryEvent,
                 PlotSceneEvent, GatewaySeizureEvent, RuleEffect> _binding;
};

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
    const auto &content = *_security._content;
    const auto &cancellation = _security._cancellation;
    if (!event.pack.stateless) {
        dispatchPackEvent(content, _schedule, event, _after.date, cancellation);
        return;
    }

    const auto target = statelessEventTarget(event.pack.owner, event.pack.name);
    const auto handler = content.behavior(target);
    const auto effect = content.eventEffect(target);
    const bool queueWithNotices = handler.requirements.contains("pack-event-queue-only-v2");
    const bool queueOnly = effect.empty() && !content.eventRequiresCapture(target) &&
        (queueWithNotices || handler.requirements.contains("pack-event-queue-only-v1"));
    std::vector<ScriptHostFunction> actions;
    EventNotice notice;
    const bool namedNotice = handler.requirements.contains("pack-event-notice-v2");
    if ((!queueOnly || queueWithNotices) &&
        (namedNotice || handler.requirements.contains("pack-event-notice-v1")))
        notice.bind(actions, _after, target, namedNotice);
    if (queueOnly) {
        dispatchPackEvent(content, _schedule, event, _after.date, cancellation, std::move(actions));
        notice.finish();
        return;
    }

    std::optional<CompanyGrowthPlan> companyGrowth;
    std::optional<ActorAccountEffects> actorAccounts;
    RecentHackEvent recentHacks(*_security._content, _after, _security._cancellation);
    ResetEvent reset(*this);
    LoanInterestEvent interest(_security._interest, _after, event, _interestPhase);
    std::optional<MissionExpiryPlan> offerExpiry;
    std::optional<std::string> legacyExpiryProvider;
    bool generationApplied = false;
    std::optional<std::size_t> generationPeopleBefore;
    std::optional<LegacyMissionOfferRules> legacyOfferRules;
    FineExpiryEffects fineExpiry(*_security._content, _after, _schedule, _security._cancellation);
    std::optional<std::string> legacyFineExpiryProvider;
    std::optional<std::string> legacyFineFollowupProvider;
    NpcUptakeEvent npcUptake(*this, event);
    NpcAttemptEvent npcAttempt(*this, event);
    std::optional<bool> expiryAllowed;
    OneShotEvent oneShot;
    const bool sharedCadence = handler.requirements.contains("pack-event-cadence-v1");
    if (sharedCadence) {
        using enum ScriptKind;
        actions.push_back(packRuleOperation("event_deadline", Integer, event.pack.owner, handler, "Unavailable recurring cadence",
            [&content, date = event.date, cancellation](std::string_view target) -> ScriptValue {
                try {
                    return std::int64_t(packEventCadence(content, target, {date, false}, &eventCalendar, cancellation));
                } catch (const ScriptError &error) {
                    throw ScriptError(error.reason, "Scheduled event cadence failed: " + content.behavior(target).provider);
                }
            }));
    }
    bool matchedEffect = effect.empty();
    const auto matchesEffect = [&](std::string_view id) {
        if (effect != id) return false;
        matchedEffect = true;
        return true;
    };
    interest.bindSelected(actions, handler, matchesEffect("loan-interest"));
    if (matchesEffect(assignmentExpiryEffect))
        bindAssignmentDeadline(actions, event, handler, expiryAllowed);
    else if (matchesEffect("npc-attempt"))
        npcAttempt.bind(actions, handler);
    else if (oneShot.bind(effect, *this, event, actions, handler, target))
        matchedEffect = true;
    const bool stockRegistered = matchesEffect("company-stock");
    const bool namedStock = handler.requirements.contains("pack-company-stock-effects-v2") ? stockRegistered
        : handler.requirements.contains("pack-company-stock-effects-v1");
    const auto bindStock = [&](bool named, std::optional<std::uint32_t> originalDate) {
        bindCompanyStockEvent(actions, companyGrowth, content, _after, event, handler, named, originalDate, cancellation);
    };
    if (namedStock) {
        bindStock(true, std::nullopt);
    } else if (!handler.requirements.contains("pack-company-stock-effects-v3")) {
        std::array<RecurringCompatibilityBinding, 1> legacy{{
            {"company-growth", [&](auto date) { bindStock(false, date); }},
        }};
        bindRecurringCompatibility(content, event, handler, legacy, cancellation,
                                   "hacker-elite:world.company-growth-compatibility");
    }
    bindActorAccountEvent(actions, actorAccounts, content, _after, event, handler,
                          matchesEffect("actor-account-settlement"), cancellation);
    const auto legacyRule = [&content, cancellation](std::optional<std::string> &provider,
                                                     std::string_view selector, std::string_view feature) {
        return [&content, cancellation, &provider, selector, feature]() -> std::string_view {
            if (!provider)
                provider = selectEventRule(content, selector, feature, cancellation);
            return *provider;
        };
    };
    recentHacks.bind(actions, event.pack.owner, handler, matchesEffect("recent-hack-update"));
    const bool bindsExpiry = _security._expiry.bindEvent(actions, offerExpiry, _after, event, handler,
        matchesEffect("board-housekeeping"), _effects.agedComputerLogs);
    const MissionOfferEvent offers{_after, _source, _security.connectedEventSystems(_after),
                                  _effects.generated, _effects.npcBorn, generationApplied, generationPeopleBefore, legacyOfferRules};
    const bool bindsGeneration = _security._generation.bindOfferEvent(actions, event, handler,
        matchesEffect("mission-offer-generation"), offers);
    const auto legacyFineExpiryRule = legacyRule(legacyFineExpiryProvider, "hacker-elite:missions.fine-expiry-compatibility",
                                                   "fine-expiry-rule-selector-v1");
    const auto legacyFineFollowupRule = [&content, cancellation, &legacyFineFollowupProvider]() -> std::string_view {
        if (!legacyFineFollowupProvider)
            legacyFineFollowupProvider = selectLegacyFineFollowup(content, cancellation);
        return *legacyFineFollowupProvider;
    };
    const bool fineExpiryEffect = matchesEffect("fine-expiry");
    const bool namedFineExpiry = handler.requirements.contains("pack-fine-expiry-effects-v1");
    const bool selectsFineRule = handler.requirements.contains("pack-fine-expiry-effects-v2")
        ? fineExpiryEffect : namedFineExpiry;
    if (fineExpiryEffect && handler.requirements.contains("pack-fine-expiry-flow-v1")) {
        actions.push_back(packRuleOperation("apply_fine_expiry", ScriptKind::Nil, event.pack.owner, handler,
            "Unavailable fine expiry flow", [&fineExpiry](std::string_view rule) -> ScriptValue {
                fineExpiry.run(rule, "fine-expiry-flow-v1");
                return {};
            }));
    }
    if (selectsFineRule || handler.requirements.contains("fine-expiry-effects-v1")) {
        const bool selectsFollowup = handler.requirements.contains("pack-fine-followup-rule-v1");
        using RuleSelector = std::function<std::string_view()>;
        fineExpiry.bind(actions, event.pack.owner, handler,
                        selectsFineRule ? RuleSelector{} : legacyFineExpiryRule,
                        selectsFollowup ? RuleSelector{} : legacyFineFollowupRule);
    }
    reset.bind(actions, event.pack.owner, handler, matchesEffect("security-reset"));
    const bool selectsDispatchRule = handler.requirements.contains("pack-npc-dispatch-effects-v1");
    const bool npcDispatchEffect = matchesEffect("npc-dispatch");
    if (!matchedEffect)
        throw std::runtime_error("Unavailable pack event effect: " + std::string(effect));

    if (!bindsExpiry && !handler.requirements.contains("pack-board-housekeeping-v3")) {
        std::array<RecurringCompatibilityBinding, 2> legacy{{
            {"offer-expiry", [&](auto date) {
                _security._expiry.bindLegacyEvent(actions, offerExpiry, _after, _effects.agedComputerLogs,
                                                 legacyExpiryProvider, date);
            }},
            {"offer-expiry-staged", [&](auto) {
                _security._expiry.bindLegacyEffects(actions, offerExpiry, _after, _effects.agedComputerLogs,
                                                   legacyExpiryProvider);
            }},
        }};
        bindRecurringCompatibility(content, event, handler, legacy, cancellation,
                                   "hacker-elite:world.offer-expiry-compatibility");
    }
    if (!bindsGeneration && !handler.requirements.contains("pack-mission-offer-effects-v3")) {
        std::array<RecurringCompatibilityBinding, 2> legacy{{
            {"mission-generation", [&](auto date) {
                _security._generation.bindLegacyOfferEvent(actions, offers, date);
            }},
            {"mission-generation-staged", [&](auto) {
                _security._generation.bindLegacyOfferEffects(actions, offers);
            }},
        }};
        bindRecurringCompatibility(content, event, handler, legacy, cancellation,
                                   "hacker-elite:world.offer-generation-compatibility",
                                   missionGenerationVersion(handler.requirements) != 0);
    }
    if (!sharedCadence || !namedFineExpiry || !handler.requirements.contains("pack-security-reset-effects-v1") ||
        !selectsDispatchRule ||
        !handler.requirements.contains("pack-loan-interest-rule-v1")) {
        using InterestMode = LoanInterestEvent::LegacyMode;
        const auto selectLegacyInterest = [&content, cancellation] {
            return selectEventRule(content, "hacker-elite:bank.loan-interest-compatibility",
                                   "loan-interest-rule-selector-v1", cancellation);
        };
        std::array<RecurringCompatibilityBinding, 6> legacy{{
            {"recent-hack-check", [&](auto date) { recentHacks.bindLegacy(actions, date); }},
            {"mission-due-check", [&](auto date) {
                bindLegacyRecurringEvent(actions, {"expire_due_fines", "fine_expiry_deadline",
                    [&fineExpiry, legacyFineExpiryRule, legacyFineFollowupRule] {
                        fineExpiry.run("hacker-elite:missions.fine-expiry-legacy-flow", "legacy-fine-expiry-flow-v1",
                                       legacyFineExpiryRule, legacyFineFollowupRule);
                    },
                    [&fineExpiry] { return fineExpiry.applied; },
                    [&content, cancellation, legacyFineExpiryRule](auto previous) {
                        return fineExpiryDeadline(content, legacyFineExpiryRule(), previous, false, cancellation);
                    }}, date);
            }},
            {"security-reset", [&](auto date) { reset.bindLegacy(actions, date); }},
            {"npc-dispatch", [&](auto date) { npcUptake.bindLegacy(actions, date); }},
            {loanInterestEventName, [&](auto date) {
                interest.bindLegacy(actions, date ? InterestMode::Original : InterestMode::Immediate, selectLegacyInterest);
            }},
            {"loan-interest-staged", [&](auto date) {
                if (date) throw std::runtime_error("Staged interest cannot bind original aliases");
                interest.bindLegacy(actions, InterestMode::Staged, selectLegacyInterest);
            }},
        }};
        bindRecurringCompatibility(content, event, handler, legacy, cancellation,
                                   "hacker-elite:world.recurring-compatibility");
    }
    if (npcDispatchEffect && (selectsDispatchRule || handler.requirements.contains("npc-dispatch-effects-v1")))
        npcUptake.bind(actions, handler, selectsDispatchRule);
    const auto successor = dispatchPackEvent(content, _schedule, event, _after.date, cancellation,
                                             std::move(actions));
    oneShot.checkPrepared();
    recentHacks.finish();
    npcAttempt.finish();
    npcUptake.finish();
    reset.finish();
    if (generationPeopleBefore) throw std::runtime_error("Prepared mission generation was not completed");
    if (companyGrowth && !companyGrowth->finished()) throw std::runtime_error("Prepared company growth was not completed");
    if (offerExpiry && !offerExpiry->finished()) throw std::runtime_error("Prepared offer expiry was not completed");
    if (actorAccounts && !actorAccounts->finished())
        throw std::runtime_error("Prepared actor account effects were not completed");
    interest.finish();
    fineExpiry.finish();
    if (!fineExpiry.removed().empty()) {
        const auto &removed = fineExpiry.removed();
        _effects.expiredFines.insert(_effects.expiredFines.end(), removed.begin(), removed.end());
        _effects.fineRequests += fineExpiry.requestCount();
        _effects.recordFineExpiryProvider(fineExpiry.provider());
    }
    notice.finish();
    _effects.companyGrowth |= companyGrowth.has_value();
    oneShot.finish(successor);
    npcUptake.recordSuccessor(successor);
}

void SessionSecurity::ScheduledDispatch::bindAssignmentDeadline(
        std::vector<ScriptHostFunction> &actions, const WorldEvent &event, const ResolvedBehavior &handler,
        std::optional<bool> &expiryAllowed) {
    const auto assignment = parseMissionAssignmentId(event.pack.payload);
    if (!assignment) throw std::runtime_error("Invalid assignment expiry payload");
    const auto &content = *_security._content;
    const auto cancellation = _security._cancellation;
    using enum ScriptKind;
    const auto mission = std::ranges::find(_after.missions, *assignment, &SessionMission::id);
    const bool present = mission != _after.missions.end();
    actions.push_back({"assignment_present", {}, Boolean, [present](auto) -> ScriptValue { return present; }});

    const auto check = [this, &content, cancellation, &expiryAllowed, mission, present, deadline = event.date]
                       (std::optional<std::string_view> rule) -> ScriptValue {
        if (expiryAllowed) throw std::runtime_error("Duplicate assignment expiry evaluation");
        expiryAllowed = false;
        if (!present) return false;

        std::array<std::string, 1> compatibility;
        if (!rule) {
            selectPackPolicyTargets(content, "hacker-elite:missions.deadline-compatibility",
                                    "deadline-compatibility-v1", compatibility, cancellation);
            rule = compatibility.front();
        }
        expiryAllowed = missionExpiryAllowed(*rule, *mission, deadline);
        return *expiryAllowed;
    };
    const ScriptHostFunction remove{"expire_assignment", {}, Nil, [this, &expiryAllowed, mission](auto) -> ScriptValue {
        if (!expiryAllowed.value_or(false)) throw std::runtime_error("Assignment expiry requires approval");
        _effects.expiredContributions.push_back(mission->id);
        _after.missions.erase(mission);
        expiryAllowed = false;
        return {};
    }};
    if (handler.requirements.contains("pack-mission-deadline-rule-v1")) {
        actions.push_back(packRuleOperation("select_assignment_expiry", Boolean, event.pack.owner, handler,
                                           "Unavailable assignment expiry rule", check));
    } else {
        const ScriptHostFunction approve{"expiry_allowed", {}, Boolean, [check](auto) {
            return check(std::nullopt);
        }};
        actions.push_back(approve);
        actions.push_back({"apply", {}, Nil, [&content, cancellation, &expiryAllowed, approve, remove](auto) -> ScriptValue {
            if (expiryAllowed) throw std::runtime_error("Duplicate assignment expiry evaluation");
            invokeCheckedPackEffect(content, "hacker-elite:missions.deadline-legacy-effects", "legacy-assignment-expiry-v1",
                               {approve, remove}, cancellation);
            if (!expiryAllowed || *expiryAllowed)
                throw std::runtime_error("Incomplete legacy assignment expiry");
            return {};
        }});
    }
    actions.push_back(remove);
}

bool SessionSecurity::ScheduledDispatch::missionExpiryAllowed(std::string_view target, const SessionMission &mission,
                                                              std::uint32_t deadline) const {
    if (!mission.definition) throw std::runtime_error("Mission deadline requires an authored assignment");

    const auto &content = *_security._content;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto expire = exports.find("expire");
    using enum ScriptKind;
    if (!selected.requirements.contains("mission-deadline-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || expire == exports.end() ||
        expire->second.arguments != std::vector{Integer, String, Integer, Integer} || expire->second.result != Boolean)
        throw std::runtime_error("Invalid mission deadline policy contract");

    const std::array<ScriptValue, 4> args{std::int64_t(mission.id), *mission.definition,
                                          std::int64_t(_after.date), std::int64_t(deadline)};
    auto rule = content.activate(target, {}, _security._cancellation);
    return std::get<bool>(rule->invoke("expire", args, _security._cancellation));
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
        LoanInterestPhase interestPhase) {
    if (!after.worldSchedule) throw std::runtime_error("World dispatch requires a prepared schedule");
    std::optional<Image> mask;
    const CompanyWorldSource mountedSource{[&] {
        if (!mask) mask = loadSessionMask(*_content, _resources, after.profile.gateway.defcon, _cancellation);
        return *mask;
    }, [read = _resources](std::string_view key) { return read.read(key); }};
    const auto &source = openingSource ? *openingSource : mountedSource;
    std::array<std::string, 1> targets;
    selectPackPolicyTargets(*_content, "hacker-elite:world.dispatch-update-selector",
                            "dispatch-update-selection-v1", targets, _cancellation);
    return ScheduledDispatch(*this, after, breaches, disconnectPlayer, source, interestPhase).run(targets.front());
}

} // namespace HackerElite
