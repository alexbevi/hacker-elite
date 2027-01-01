// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/ip_lookup.h"
#include "engine/pack_rule.h"
#include "game/game_session.h"
#include "game/incoming_mail.h"
#include "game/security_system_text.h"
#include "debug/log.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace HackerElite {
namespace {
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
constexpr auto flowTarget = "hacker-elite:tools.ip-addressing-flow";
constexpr auto queryTarget = "hacker-elite:tools.ip-addressing-query";
constexpr std::int64_t unset = -1;
constexpr std::array<std::string_view, 3> phaseNames{"input", "pending", "result"};

enum class IpWork { Wait, Resolve, Clear };

struct IpTiming {
    IpLookupState status;
    std::int64_t wakeSecond = unset;
    bool operator==(const IpTiming &) const = default;
};

class IpTaskFlow {
  public:
    explicit IpTaskFlow(const ContentSet &content) {
        using enum ScriptKind;
        const auto selected = content.behavior(flowTarget);
        const auto &exports = selected.declaration.exports;
        const auto matches = [&](const char *name, std::vector<ScriptKind> args, ScriptKind result) {
            const auto entry = exports.find(name);
            return entry != exports.end() &&
                   entry->second.arguments == args &&
                   entry->second.result == result;
        };
        require(selected.requirements.contains("ip-addressing-flow-v1") &&
                    !selected.declaration.stateSchema && exports.size() == 3 &&
                    matches("go", {String, Integer, Integer, Integer}, Nil) &&
                    matches("poll", {String, Integer, Integer, Integer}, String) &&
                    matches("complete", {String, Integer, Integer}, Nil),
                "Invalid IP addressing flow contract");
        _rule = content.activate(flowTarget, {
            {"seconds", {}, Integer, [this](auto) -> ScriptValue {
                require(_call != nullptr, "IP addressing clock is unavailable");
                return _call->clock();
            }},
            {"transition", {String, Integer, Integer}, Nil, [this](auto args) -> ScriptValue {
                require(_call && _call->transition && !_call->next, "Invalid IP addressing transition");
                const auto phase = std::ranges::find(phaseNames, std::get<std::string>(args[0]));
                const auto result = std::get<std::int64_t>(args[1]);
                const auto wake = std::get<std::int64_t>(args[2]);
                require(phase != phaseNames.end() && result >= 0 && wake >= unset,
                        "Invalid IP addressing timing");
                _call->next = IpTiming{{static_cast<IpLookupPhase>(phase - phaseNames.begin()), result}, wake};
                return {};
            }},
        });
    }

    using Clock = std::function<std::int64_t()>;

    IpTiming go(const IpTiming &timing, std::int64_t delay, const Clock &clock) {
        return transition("go", phaseArgs(timing, delay), clock);
    }

    IpWork poll(const IpTiming &timing, std::int64_t cooldown, const Clock &clock) {
        Call call{clock, false, {}};
        const auto action = std::get<std::string>(invoke("poll", phaseArgs(timing, cooldown), call));
        if (action == "wait") return IpWork::Wait;
        if (action == "resolve") return IpWork::Resolve;
        require(action == "clear", "Invalid IP addressing work");
        return IpWork::Clear;
    }

    IpTiming complete(IpWork work, const IpTiming &timing, const Clock &clock) {
        const std::array<ScriptValue, 3> args{std::string(work == IpWork::Resolve ? "resolve" : "clear"),
                                             timing.status.resultSecond, timing.wakeSecond};
        return transition("complete", args, clock);
    }

  private:
    struct Call {
        const Clock &clock;
        bool transition;
        std::optional<IpTiming> next;
    };

    static std::array<ScriptValue, 4> phaseArgs(const IpTiming &timing, std::int64_t setting) {
        return {std::string(phaseNames[static_cast<std::size_t>(timing.status.phase)]),
                timing.status.resultSecond, timing.wakeSecond, setting};
    }

    IpTiming transition(std::string_view operation, std::span<const ScriptValue> args, const Clock &clock) {
        Call call{clock, true, {}};
        invoke(operation, args, call);
        require(call.next.has_value(), "Missing IP addressing transition");
        return *call.next;
    }

    ScriptValue invoke(std::string_view operation, std::span<const ScriptValue> args, Call &call) {
        require(!_call, "IP addressing flow is reentered");
        _call = &call;
        struct Leave {
            Call *&call;
            ~Leave() { call = nullptr; }
        } leave{_call};
        return _rule->invoke(operation, args);
    }

    Call *_call = nullptr;
    std::unique_ptr<BehaviorInstance> _rule;
};

struct TaskWork {
    explicit TaskWork(bool &busy) : busy(busy) { busy = true; }
    ~TaskWork() { busy = false; }
    bool &busy;
};

struct QueryResult {
    IpLookupChange change{IpLookupOutcome::Missing, {}};
    const SessionComputer *reportComputer = nullptr;
    bool found = false, added = false;
};

QueryResult resolveAddress(const ContentSet &content, SessionState &candidate, std::string_view text, bool probe) {
    using enum ScriptKind;
    const auto selected = content.behavior(queryTarget);
    const auto &exports = selected.declaration.exports;
    const auto resolve = exports.find("resolve");
    require(selected.requirements.contains("ip-addressing-query-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && resolve != exports.end() && resolve->second.result == Nil &&
                resolve->second.arguments == std::vector{String, Boolean},
            "Invalid IP addressing query contract");

    QueryResult result;
    SessionHost *location = nullptr;
    const SessionComputer *computer = nullptr;
    bool searched = false, linked = false, displaySet = false;
    const auto lookup = [&]() -> SessionHost & {
        require(!probe && location, "Discovery requires a located host in Lookup");
        return *location;
    };
    const std::array<ScriptValue, 2> args{std::string(text), probe};
    invokeCheckedPackFlow(content, queryTarget, "resolve", {
        {"locate", {String}, String, [&](auto values) -> ScriptValue {
            require(!std::exchange(searched, true), "IP query located more than once");
            const auto &address = std::get<std::string>(values[0]);
            const auto match = std::ranges::find(candidate.hosts, address, &SessionHost::address);
            if (match == candidate.hosts.end()) return std::string("missing");
            result.found = true;
            location = &*match;
            computer = candidate.computerAt(location->address);
            return std::string(computer ? "computer" : "location");
        }},
        {"add_link", {}, Nil, [&](auto) -> ScriptValue {
            const auto &address = lookup().address;
            require(!std::exchange(linked, true), "IP query requested the link twice");
            if (std::ranges::find(candidate.links, address) == candidate.links.end()) {
                candidate.links.insert(candidate.links.begin(), address);
                result.added = true;
            }
            return {};
        }},
        {"display", {}, Integer, [&](auto) -> ScriptValue { return std::int64_t(lookup().display); }},
        {"set_display", {Integer}, Nil, [&](auto values) -> ScriptValue {
            auto &host = lookup();
            const auto mode = std::get<std::int64_t>(values[0]);
            require(mode >= 0 && mode <= 2 && !std::exchange(displaySet, true), "Invalid IP query display mode");
            host.display = static_cast<unsigned>(mode);
            return {};
        }},
        {"located", {}, Nil, [&](auto) -> ScriptValue {
            require(result.change.outcome == IpLookupOutcome::Missing, "Duplicate IP query result");
            result.change = {IpLookupOutcome::Located, lookup().name};
            return {};
        }},
        {"report", {}, Nil, [&](auto) -> ScriptValue {
            require(probe && computer && result.change.outcome == IpLookupOutcome::Missing,
                    "IP Probe report requires one located computer");
            result.reportComputer = computer;
            result.change.outcome = IpLookupOutcome::Reported;
            return {};
        }},
    }, {}, args);
    require((!linked && !displaySet) || result.change.outcome == IpLookupOutcome::Located,
            "IP discovery effects require a located result");
    return result;
}

constexpr auto probeTarget = "hacker-elite:tools.ip-probe";
struct ProbePolicy {
    std::int64_t delay, cooldown, detail;
};
ProbePolicy probePolicy(const ContentSet &content, int version) {
    const auto selected = content.behavior(probeTarget);
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *name) {
        const auto entry = exports.find(name);
        return entry != exports.end() && entry->second.arguments == std::vector{ScriptKind::Integer} &&
               entry->second.result == ScriptKind::Integer;
    };
    require(selected.requirements.contains("ip-probe-v1") && !selected.declaration.stateSchema &&
                exports.size() == 3 && matches("delay") && matches("cooldown") && matches("detail"),
            "Invalid IP Probe contract");
    const auto rule = content.activate(probeTarget);
    const std::array<ScriptValue, 1> args{std::int64_t(version)};
    const ProbePolicy result{std::get<std::int64_t>(rule->invoke("delay", args)),
                             std::get<std::int64_t>(rule->invoke("cooldown", args)),
                             std::get<std::int64_t>(rule->invoke("detail", args))};
    require(result.delay >= 0 && result.delay <= UINT32_MAX && result.cooldown >= 0 &&
                result.cooldown <= UINT32_MAX && result.detail >= 1 && result.detail <= 3,
            "Invalid IP Probe policy");
    return result;
}
constexpr auto probeReportTarget = "hacker-elite:tools.ip-probe-report";

MailResponse probeReport(const ContentSet &content, const SessionComputer &computer, std::int64_t detail,
                         std::size_t inboxSize, const std::function<const SecuritySystemState &(std::size_t)> &effectiveDevice) {
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    const auto selected = content.behavior(probeReportTarget);
    const auto &exports = selected.declaration.exports;
    const auto compose = exports.find("compose");
    require(selected.requirements.contains("ip-probe-report-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && compose != exports.end() && compose->second.result == Nil &&
                compose->second.arguments == std::vector{Integer, Integer, String, String},
            "Invalid IP Probe report contract");

    const auto &systems = computer.security.systems;
    bool composing = false;
    const auto active = [&] { require(composing, "IP Probe report is outside composition"); };
    const auto slot = [&](const ScriptValue &value) {
        active();
        const auto index = std::get<std::int64_t>(value);
        require(index >= 1 && static_cast<std::uint64_t>(index) <= systems.size(), "Invalid IP Probe device slot");
        return static_cast<std::size_t>(index - 1);
    };
    MessageArguments arguments;
    const auto add = [&](const ScriptValue &key, MessageArgument value) -> ScriptValue {
        active();
        const auto &name = std::get<std::string>(key);
        require(mailReplyArgument(name) && arguments.size() < 32 &&
                    arguments.emplace(name, std::move(value)).second,
                "Invalid IP Probe message argument");
        return {};
    };
    std::vector<MailResponse> replies;
    auto hosts = mailReplyHosts({&content, probeReportTarget, active,
        [&]() -> auto & { return replies; },
        [&] { return inboxSize; }});
    hosts.insert(hosts.end(), {
        {"device_name", {Integer}, String, [&](Args args) {
            return content.lookup(probeReportTarget, "en", securitySystemNameId(systems[slot(args[0])].type)).message.text;
        }},
        {"device_level", {Integer}, Integer, [&](Args args) -> ScriptValue {
            return std::int64_t(systems[slot(args[0])].level);
        }},
        {"device_enabled", {Integer}, Boolean, [&](Args args) -> ScriptValue {
            return effectiveDevice(slot(args[0])).enabled;
        }},
        {"device_bypassed", {Integer}, Boolean, [&](Args args) -> ScriptValue {
            return effectiveDevice(slot(args[0])).bypassed;
        }},
        {"string_arg", {String, String}, Nil, [&](Args args) {
            return add(args[0], std::get<std::string>(args[1]));
        }},
        {"integer_arg", {String, Integer}, Nil, [&](Args args) {
            return add(args[0], std::get<std::int64_t>(args[1]));
        }},
        {"format", {String}, String, [&](Args args) {
            active();
            return content.format(probeReportTarget, "en", std::get<std::string>(args[0]),
                                  std::exchange(arguments, {})).message.text;
        }},
    });
    const auto rule = content.activate(probeReportTarget, std::move(hosts));
    const std::array<ScriptValue, 4> args{detail, std::int64_t(systems.size()), computer.address, computer.name};
    composing = true;
    rule->invoke("compose", args);
    require(replies.size() == 1 && arguments.empty(), "IP Probe requires one complete report");
    return std::move(replies.front());
}
} // namespace
class GameSession::IpLookupTask final : public Task {
  public:
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::IpLookup; }
    IpLookupTask(GameSession &session, const ContentSet &content, std::optional<int> probeVersion)
        : _session(session), _content(content), _registry(session._tasks), _revision(session._revision),
          _flow(content) {
        if (probeVersion) _probe = probePolicy(content, *probeVersion);
    }
    bool probe() const { return _probe.has_value(); }
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _cancelled = true; }
    const IpLookupState &state() const { return _timing.status; }
    bool current() const {
        const auto registry = _registry.lock();
        return !_cancelled && registry && registry == _session._tasks && registry->active() &&
               _session._state && _session._state->bootComplete && !_session._state->obituary &&
               _session._revision == _revision && registry->record(_handle);
    }
    void attach(std::shared_ptr<IpLookupPresentation> view) {
        require(current() && !_busy && _serial != UINT64_MAX, "IP Lookup attachment is stale or reentered");
        _view = std::move(view);
        ++_serial;
    }
    void go(std::optional<std::uint32_t> now) {
        require(current() && !_busy && _serial != UINT64_MAX, "IP Lookup control is stale or reentered");
        const TaskWork active(_busy);
        _timing = _flow.go(_timing, _probe ? _probe->delay : unset, [&] {
            require(now || !_probe, "IP Probe Go requires a wall-clock sample");
            return seconds(now);
        });
        ++_serial;
    }
    void tick(std::int32_t) override {
        try {
            advance();
        } catch (...) {
            throw std::runtime_error(_probe ? "IP Probe work failed" : "IP Lookup work failed");
        }
    }

  private:
    std::int64_t seconds(std::optional<std::uint32_t> now = {}) {
        require(now || _session._taskDispatchClock, "IP addressing tool requires a scoped clock sample");
        const auto sample = now ? *now : (*_session._taskDispatchClock)();
        const auto delta = sample - _sample;
        require(!_sampled || delta <= INT32_MAX,
                "IP Lookup clock regressed or exceeded its supported interval");
        require(!_sampled || _elapsed <= INT64_MAX - delta, "IP Lookup clock exhausted");
        _elapsed = _sampled ? _elapsed + delta : sample;
        _sample = sample;
        _sampled = true;
        return _elapsed / 1000;
    }
    void advance() {
        const auto view = _view.lock();
        if (!current() || !view || !view->active())
            return;
        require(!_busy && _serial != UINT64_MAX, "IP Lookup work is reentered or exhausted");
        const TaskWork active(_busy);
        const auto serial = _serial;
        const auto original = _timing;
        const IpTaskFlow::Clock clock = [&] { return seconds(); };
        const auto work = _flow.poll(original, _probe ? _probe->cooldown : unset, clock);
        if (work == IpWork::Wait)
            return;
        require(current() && view->active(), "IP Lookup work is stale");
        const auto before = *_session._state;
        auto after = before;
        QueryResult query{{IpLookupOutcome::Reset, {}}};
        const auto observedText = view->text();
        std::string probed;
        std::optional<SecurityComputer> effective;
        bool sampledDevices = false;
        const auto liveSystems = [&](std::string_view address) -> std::optional<SecurityComputer> {
            const auto &live = *_session._state;
            if (!live.connected || live.route.empty() || live.computerAddressAt(live.route.back()) != address)
                return {};
            const auto *security = _session.securityComputer();
            require(security, "IP Probe has no current security snapshot");
            return *security;
        };
        if (work == IpWork::Resolve) {
            query = resolveAddress(_content, after, observedText, _probe.has_value());
            if (query.reportComputer) {
                const auto &computer = *query.reportComputer;
                probed = computer.address;
                const auto &systems = computer.security.systems;
                const auto effectiveDevice = [&](std::size_t index) -> const SecuritySystemState & {
                    if (!sampledDevices) {
                        effective = liveSystems(probed);
                        if (effective) {
                            require(effective->systems.size() == systems.size(), "IP Probe cannot map current devices");
                            for (std::size_t i = 0; i < systems.size(); ++i) {
                                require(effective->systems[i].type == systems[i].type &&
                                            effective->systems[i].level == systems[i].level,
                                        "IP Probe cannot map current device identity");
                            }
                        }
                        sampledDevices = true;
                    }
                    return effective ? effective->systems[index] : systems[index];
                };
                auto report = probeReport(_content, computer, _probe->detail, after.messages.size(), effectiveDevice);
                appendActorNotice(after, PlayerActor{}, std::move(report));
            }
            after.validate(_content);
        }
        auto caption = view->prepare(query.change);
        require(bool(caption), "Missing IP Lookup presentation");
        const auto next = _flow.complete(work, original, clock);
        bool committed = false;
        const auto publish = [&] {
            require(!committed && current() && _serial == serial && _timing == original &&
                        _view.lock() == view && view->active() && caption->current() &&
                        view->text() == observedText && _session._state->sameWorld(before) &&
                        (!sampledDevices || liveSystems(probed) == effective),
                    "IP Lookup preparation is stale");
            if (_probe) {
                if (!probed.empty()) {
                    _session._state->messages.swap(after.messages);
                    _session._state->mail->nextMessageId = after.mail->nextMessageId;
                }
            } else {
                _session._state->links.swap(after.links);
                for (std::size_t i = 0; i < after.hosts.size(); ++i)
                    _session._state->hosts[i].display = after.hosts[i].display;
            }
            _timing = next;
            ++_serial;
            caption->publish();
            committed = true;
            if (!_probe && work == IpWork::Resolve)
                HE_DEBUG(2, Debug::Component::Connections,
                         "IP lookup published task=%llu found=%u added=%u links=%zu",
                         static_cast<unsigned long long>(_handle.instance), unsigned(query.found), unsigned(query.added),
                         _session._state->links.size());
        };
        if (!after.sameWorld(before))
            view->publishWorld(after, publish);
        else
            publish();
        require(committed, "IP Lookup publication was not performed");
    }
    GameSession &_session;
    const ContentSet &_content;
    std::weak_ptr<TaskRegistry> _registry;
    std::uint64_t _revision, _serial = 0;
    TaskHandle _handle;
    IpTaskFlow _flow;
    IpTiming _timing;
    std::optional<ProbePolicy> _probe;
    std::weak_ptr<IpLookupPresentation> _view;
    std::uint32_t _sample = 0;
    std::int64_t _elapsed = 0;
    bool _sampled = false, _cancelled = false, _busy = false;
};
TaskHandle GameSession::addIpLookupTask(const ContentSet &content, const std::string &title, float version, bool probe) {
    require(usesGameplay(content), "IP addressing tool requires active gameplay");
    require(!probe || std::trunc(version) == version, "IP Probe requires a whole-number version");
    auto task = std::make_unique<IpLookupTask>(*this, content,
        probe ? std::optional(static_cast<int>(version)) : std::nullopt);
    auto *payload = task.get();
    const auto handle = _tasks->add(title, version, std::move(task));
    payload->bind(handle);
    return handle;
}
const IpLookupState *GameSession::ipLookup(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const IpLookupTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
bool GameSession::ipProbe(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const IpLookupTask *>(entry->task.get()) : nullptr;
    return task && task->probe();
}
void GameSession::attachIpLookup(TaskHandle handle, std::shared_ptr<IpLookupPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<IpLookupTask *>(entry->task.get()) : nullptr;
    require(task, "IP Lookup handle is stale or foreign");
    task->attach(std::move(view));
}
void GameSession::goIpLookup(TaskHandle handle, std::optional<std::uint32_t> now) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<IpLookupTask *>(entry->task.get()) : nullptr;
    require(task, "IP Lookup handle is stale or foreign");
    task->go(now);
}
} // namespace HackerElite
