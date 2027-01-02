// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/recent_hack_event.h"

#include "content/content_set.h"
#include "engine/legacy_recurring_event.h"
#include "engine/pack_rule.h"
#include "game/game_date.h"
#include "game/session_state.h"

#include <algorithm>
#include <array>
#include <functional>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
void validateRecentHacks(const ResolvedBehavior &selected) {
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
}

std::int32_t recentHackInteger(const ScriptValue &input) {
    const auto value = std::get<std::int64_t>(input);
    if (value < INT32_MIN || value > INT32_MAX) throw std::runtime_error("Invalid recent-hack rule integer");
    return static_cast<std::int32_t>(value);
}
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

namespace {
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
    validateRecentHacks(selected);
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
        auto rule = content.activate(target, std::move(hosts), cancellation);
        invoking = true;
        rule->invoke("update_hosts", std::array<ScriptValue, 2>{day, std::int64_t(computers.size())}, cancellation);
        return;
    }

    std::optional<RecentHacks> after;
    auto rule = content.activate(target, {{"counters", {Integer, Integer, Integer}, Nil,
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
}

RecentHackEvent::RecentHackEvent(const ContentSet &content, SessionState &candidate,
                                 const PackCadenceCalendar &calendar, ScriptCancellation cancellation)
    : _content(content), _candidate(candidate), _calendar(calendar), _cancellation(std::move(cancellation)) {}

RecentHackEvent::~RecentHackEvent() = default;

bool RecentHackEvent::bind(std::vector<ScriptHostFunction> &actions, std::string_view owner,
                           const ResolvedBehavior &handler, std::string_view effect) {
    using enum ScriptKind;
    const bool effectRegistered = effect == "recent-hack-update";
    if (handler.requirements.contains("recent-hack-event-counters-v1")) {
        addRecentHackCounterBindings(actions, [this](bool write) -> RecentHackCounters & {
            if (write && _started)
                throw std::runtime_error("Direct recent-hack writes cannot follow the selected rule");
            if (!_direct) _direct = std::make_unique<RecentHackCounters>(_candidate);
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
        return effectRegistered;
    }
    actions.push_back(applyBinding());
    return effectRegistered;
}

void RecentHackEvent::bindLegacy(std::vector<ScriptHostFunction> &actions, std::optional<std::uint32_t> originalDate) {
    bindLegacyRecurringEvent(actions, {"update_recent_hacks", "recent_hack_deadline",
        [this] { applyLegacy(); }, [this] { return _started; },
        [this](auto previous) {
            const auto rule = legacyRule();
            validateRecentHacks(_content.behavior(rule));
            return packEventCadence(_content, rule, {previous, false}, &_calendar, _cancellation);
        }}, originalDate);
}

void RecentHackEvent::finish() const {
    if (_prepared && !_prepared->finished())
        throw ScriptError(ScriptFailure::Runtime, "Prepared recent-hack update was not completed");
}

std::int64_t RecentHackEvent::day() const { return GameDate(_candidate.date).fields().day; }

std::int64_t RecentHackEvent::computerCount() const {
    if (!_candidate.companyWorld) throw std::runtime_error("Recent-hack update requires canonical computers");
    return std::int64_t(_candidate.companyWorld->computers.size());
}

std::string_view RecentHackEvent::legacyRule() {
    if (!_legacyRule) {
        std::array<std::string, 1> selection;
        selectPackPolicyTargets(_content, "hacker-elite:world.recent-hacks-compatibility",
                                "recent-hack-rule-selector-v1", selection, _cancellation);
        _legacyRule = std::move(selection.front());
    }
    return *_legacyRule;
}

void RecentHackEvent::beginUpdates() {
    if ((_direct && _direct->changed()) || std::exchange(_started, true))
        throw std::runtime_error("Invalid or duplicate recent-hack update");
}

ScriptValue RecentHackEvent::prepare(std::string_view rule) {
    beginUpdates();
    _prepared = std::make_unique<RecentHackCounters>(_candidate, RecentHackCounters::Publication::Staged);
    selectRecentHackCounters(_content, *_prepared, _candidate.date, rule, _cancellation);
    return std::int64_t(_prepared->pendingCount());
}

ScriptHostFunction RecentHackEvent::prepareLegacyBinding() {
    return {"prepare_recent_hack_updates", {}, ScriptKind::Integer,
        [this](auto) { return prepare(legacyRule()); }};
}

ScriptHostFunction RecentHackEvent::applyBinding() {
    return {"apply_recent_hack_update", {}, ScriptKind::Nil, [this](auto) -> ScriptValue {
        if (!_prepared) throw std::runtime_error("Recent-hack effects require preparation");
        _prepared->applyNext();
        return {};
    }};
}

void RecentHackEvent::applyLegacy() {
    if (_started) throw std::runtime_error("Duplicate recent-hack update");
    invokeCheckedPackEffect(_content, "hacker-elite:world.recent-hacks-legacy-flow", "legacy-recent-hack-flow-v1",
                            {prepareLegacyBinding(), applyBinding()}, _cancellation);
    if (!_prepared || !_prepared->finished())
        throw ScriptError(ScriptFailure::Runtime, "Incomplete legacy recent-hack update");
}

}
