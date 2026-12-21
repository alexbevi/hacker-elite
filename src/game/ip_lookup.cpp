// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/ip_lookup.h"
#include "game/game_session.h"
#include "game/incoming_mail.h"
#include "game/security_system_text.h"
#include <array>
#include "debug/log.h"
#include <algorithm>

namespace HackerElite {
namespace {
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
constexpr auto probeTarget = "org.hackerelite.base:tools.ip-probe";
constexpr std::string_view probeCatalog = "org.hackerelite.base:ip-probe.report.";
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
SessionText reportText(std::string_view key, MessageArguments args = {}) {
    return {probeTarget, std::string(probeCatalog) + std::string(key), std::move(args)};
}
MailResponse probeReport(const ContentSet &content, const SessionComputer &computer,
                         std::span<const SecuritySystemState> systems, std::int64_t detail) {
    std::string rows;
    for (const auto &system : systems) {
        MessageArguments args{{"type", content.lookup(probeTarget, "en", securitySystemNameId(system.type)).message.text}};
        if (detail >= 2) args.emplace("level", std::int64_t(system.level));
        if (detail >= 3) {
            args.emplace("enabled", std::string(system.enabled ? "yes" : "no"));
            args.emplace("bypassed", std::string(system.bypassed ? "yes" : "no"));
        }
        if (!rows.empty()) rows += '\n';
        rows += formatSessionText(content, "en", reportText("row-" + std::to_string(detail), std::move(args)));
    }
    if (rows.empty()) rows = formatSessionText(content, "en", reportText("empty"));
    return {"IP_Probe", reportText("from"), reportText("subject"),
            reportText("body", {{"address", computer.address}, {"name", computer.name}, {"rows", std::move(rows)}})};
}
} // namespace
class GameSession::IpLookupTask final : public Task {
  public:
    IpLookupTask(GameSession &session, const ContentSet &content, std::optional<int> probeVersion)
        : _session(session), _content(content), _registry(session._tasks), _revision(session._revision) {
        if (probeVersion) _probe = probePolicy(content, *probeVersion);
    }
    bool probe() const { return _probe.has_value(); }
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _cancelled = true; }
    const IpLookupState &state() const { return _state; }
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
        if (_probe && _state.phase == IpLookupPhase::Input) {
            require(now.has_value(), "IP Probe Go requires a wall-clock sample");
            _deadline = seconds(now) + _probe->delay;
        }
        _state.phase = _state.phase == IpLookupPhase::Input ? IpLookupPhase::Pending : IpLookupPhase::Input;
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
        if (!current() || !view || !view->active() || _state.phase == IpLookupPhase::Input)
            return;
        if (_state.phase == IpLookupPhase::Result &&
            seconds() <= _state.resultSecond + (_probe ? _probe->cooldown : 5))
            return;
        if (_probe && _state.phase == IpLookupPhase::Pending && seconds() < _deadline)
            return;
        require(!_busy && _serial != UINT64_MAX, "IP Lookup work is reentered or exhausted");
        _busy = true;
        struct Leave {
            bool &value;
            ~Leave() { value = false; }
        } leave{_busy};
        const auto serial = _serial;
        const auto original = _state;
        const auto before = *_session._state;
        auto after = before;
        auto next = _state;
        IpLookupChange change{IpLookupCaption::Enter, {}};
        bool found = false, added = false;
        std::string observedText, probed;
        std::optional<SecurityComputer> effective;
        const auto liveSystems = [&](std::string_view address) -> std::optional<SecurityComputer> {
            const auto &live = *_session._state;
            if (!live.connected || live.route.empty() || live.computerAddressAt(live.route.back()) != address)
                return {};
            const auto *security = _session.securityComputer();
            require(security, "IP Probe has no current security snapshot");
            return *security;
        };
        if (_state.phase == IpLookupPhase::Pending) {
            observedText = view->text();
            auto address = observedText;
            if (const auto newline = address.find('\n'); newline != address.npos)
                address.resize(newline);
            const auto host = std::ranges::find(after.hosts, address, &SessionHost::address);
            found = host != after.hosts.end();
            change.caption = found ? IpLookupCaption::Host : IpLookupCaption::NotFound;
            if (_probe) {
                const auto *computer = found ? after.computerAt(address) : nullptr;
                change.caption = computer ? IpLookupCaption::Preserve : IpLookupCaption::NotFound;
                if (computer) {
                    auto systems = computer->security.systems;
                    probed = computer->address;
                    if (_probe->detail >= 3) effective = liveSystems(probed);
                    if (effective) {
                        require(effective->systems.size() == systems.size(), "IP Probe cannot map current devices");
                        for (std::size_t i = 0; i < systems.size(); ++i) {
                            require(effective->systems[i].type == systems[i].type &&
                                        effective->systems[i].level == systems[i].level,
                                    "IP Probe cannot map current device identity");
                            systems[i].enabled = effective->systems[i].enabled;
                            systems[i].bypassed = effective->systems[i].bypassed;
                        }
                    }
                    appendActorNotice(after, PlayerActor{}, probeReport(_content, *computer, systems, _probe->detail));
                }
            } else if (found) {
                change.name = host->name;
                if (std::ranges::find(after.links, address) == after.links.end()) {
                    after.links.insert(after.links.begin(), address);
                    added = true;
                }
                if (!host->display)
                    host->display = 1;
            }
            after.validate(_content);
            next.phase = IpLookupPhase::Result;
        } else {
            observedText = view->text();
            next.phase = IpLookupPhase::Input;
        }
        auto caption = view->prepare(change);
        require(bool(caption), "Missing IP Lookup presentation");
        if (next.phase == IpLookupPhase::Result)
            next.resultSecond = seconds();
        bool committed = false;
        const auto publish = [&] {
            require(!committed && current() && _serial == serial && _state == original &&
                        _view.lock() == view && view->active() && caption->current() &&
                        view->text() == observedText && _session._state->sameWorld(before) &&
                        (probed.empty() || _probe->detail < 3 || liveSystems(probed) == effective),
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
            _state = next;
            ++_serial;
            caption->publish();
            committed = true;
            if (!_probe && original.phase == IpLookupPhase::Pending)
                HE_DEBUG(2, Debug::Component::Connections,
                         "IP lookup published task=%llu found=%u added=%u links=%zu",
                         static_cast<unsigned long long>(_handle.instance), unsigned(found), unsigned(added),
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
    IpLookupState _state;
    std::optional<ProbePolicy> _probe;
    std::int64_t _deadline = 0;
    std::weak_ptr<IpLookupPresentation> _view;
    std::uint32_t _sample = 0;
    std::int64_t _elapsed = 0;
    bool _sampled = false, _cancelled = false, _busy = false;
};
TaskHandle GameSession::addIpLookupTask(const ContentSet &content, float version, bool probe) {
    require(usesGameplay(content), "IP addressing tool requires active gameplay");
    auto task = std::make_unique<IpLookupTask>(*this, content,
        probe ? std::optional(static_cast<int>(version)) : std::nullopt);
    auto *payload = task.get();
    const auto handle = _tasks->add(probe ? "IP_Probe" : "IP_Lookup", version, std::move(task));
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
