// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/lan_discovery.h"
#include "engine/pack_rule.h"
#include "game/game_session.h"
#include "game/lan_script_facts.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <string>
#include <utility>

namespace HackerElite {
std::string lanDiscoveryPhaseId(LanDiscoveryPhase phase) {
    switch (phase) {
    case LanDiscoveryPhase::Idle: return "idle";
    case LanDiscoveryPhase::Targeted: return "targeted";
    case LanDiscoveryPhase::Scanning: return "scanning";
    case LanDiscoveryPhase::ScanningLinks: return "links";
    case LanDiscoveryPhase::Finished: return "finished";
    case LanDiscoveryPhase::Unavailable: return "unavailable";
    case LanDiscoveryPhase::Failed: return "failed";
    }
    throw std::logic_error("Unknown LAN tool phase");
}

std::string lanDiscoveryKindId(LanDiscoveryKind kind) {
    constexpr std::array kinds{"scan", "probe", "spoof", "force"};
    return kinds.at(static_cast<std::size_t>(kind));
}

namespace {
void require(bool valid) {
    if (!valid) throw std::runtime_error("Invalid LAN discovery rule or stale task");
}
std::string_view probeStage(LanDiscoveryPhase phase) {
    return phase == LanDiscoveryPhase::ScanningLinks ? "links" : "system";
}
bool incident(const LanLink &link, std::uint32_t node) { return link.from == node || link.to == node; }

std::unique_ptr<BehaviorInstance> activateDecisionRule(const ContentSet &content, std::string_view target,
                                                       std::string_view feature, std::initializer_list<ScriptKind> args,
                                                       const ScriptCancellation &cancel,
                                                       std::vector<ScriptHostFunction> hosts = {}) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto choose = exports.find("choose");
    using enum ScriptKind;
    require(selected.requirements.contains(std::string(feature)) && !selected.declaration.stateSchema &&
            exports.size() == 1 && choose != exports.end() &&
            std::ranges::equal(choose->second.arguments, args) &&
            choose->second.result == String);
    return content.activate(target, std::move(hosts), cancel);
}
}

class GameSession::LanDiscoveryTask final : public Task {
public:
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::ProgressTool; }
    LanDiscoveryTask(GameSession &session, const ContentSet &content, float version, LanDiscoveryKind kind)
        : _session(session), _content(content), _registry(session._tasks), _revision(session._revision), _version(version),
          _kind(kind), _probe(kind == LanDiscoveryKind::Probe), _spoof(kind == LanDiscoveryKind::Spoof),
          _force(kind == LanDiscoveryKind::Force) {
        using enum ScriptKind;
        require(std::isfinite(version) && version > 0);
        const std::array<ScriptValue, 2> facts{lanDiscoveryKindId(kind), double(version)};
        const bool scans = kind == LanDiscoveryKind::Scan;
        std::array<std::string, 4> targets;
        selectPackPolicyTargets(content, "hacker-elite:tasks.lan-tool-selector", "lan-tool-selection-v1",
                                std::span(targets).first(scans ? 3 : 4), _cancel, facts);
        auto &[work, phase, admission, targetAdmission] = targets;
        _behavior = std::move(work);
        _admission = activateDecisionRule(content, admission, "lan-discovery-admission-v1",
            {String, String, Boolean, Boolean, Boolean, Integer, Integer}, _cancel);
        if (scans) {
            _scanFlow = activateDecisionRule(content, phase, "lan-scan-flow-v1",
                {Boolean, String, Boolean, Boolean, Integer, Integer}, _cancel);
        } else {
            _targetAdmission = activateDecisionRule(content, targetAdmission, "lan-target-admission-v1",
                {String, String, String, Integer, Integer, Boolean, Boolean}, _cancel);
        }
        const auto selected = content.behavior(_behavior);
        const auto &exports = selected.declaration.exports;
        const auto matches = [&](std::string_view name, std::vector<ScriptKind> arguments, ScriptKind result) {
            const auto at = exports.find(std::string(name));
            return at != exports.end() && at->second.arguments == arguments && at->second.result == result;
        };
        require(!selected.declaration.stateSchema && exports.size() == (_force ? 3 : 2) &&
                matches("required", _probe ? std::vector{ScriptKind::String} : std::vector<ScriptKind>{}, ScriptKind::Integer));
        if (_spoof) {
            require(selected.requirements.contains("lan-spoof-v1") &&
                    matches("succeeds", {ScriptKind::Number, ScriptKind::Integer}, ScriptKind::Boolean));
            _spoofFlow = activateDecisionRule(content, phase, "lan-spoof-flow-v1",
                {Integer, Integer, Integer, Number, Integer}, _cancel, {
                    {"set_completed", {Integer}, Nil, [this](auto args) -> ScriptValue {
                        require(_spoofDispatch && !_spoofDispatch->completed);
                        _spoofDispatch->completed = std::get<std::int64_t>(args[0]);
                        return {};
                    }},
                    {"succeeds", {}, Boolean, [this](auto) {
                        require(_spoofDispatch.has_value());
                        const auto rule = _content.activate(_behavior, {}, _cancel);
                        const std::array<ScriptValue, 2> args{double(_version), std::int64_t(_spoofDispatch->difficulty)};
                        return rule->invoke("succeeds", args, _cancel);
                    }},
                });
            return;
        }
        auto advanceArguments = std::vector{ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Number};
        if (_probe) {
            _probeFlow = activateDecisionRule(content, phase, "lan-probe-flow-v1",
                {String, String, Boolean, Boolean, Integer, Integer}, _cancel);
            _probeUsesMonitor = selected.requirements.contains("lan-probe-v2");
            advanceArguments.insert(advanceArguments.begin(), ScriptKind::String);
            advanceArguments.insert(advanceArguments.end(), 2, ScriptKind::Integer);
        }
        require((_probeUsesMonitor || selected.requirements.contains(_force ? "lan-force-v1" :
                    _probe ? "lan-probe-v1" : "lan-scan-v1")) &&
                matches("advance", std::move(advanceArguments), ScriptKind::Integer));
        if (_force) {
            require(matches("succeeds", {Number}, Boolean));
            _forceFlow = activateDecisionRule(content, phase, "lan-force-flow-v1",
                {Integer, Integer, Number, Boolean, Boolean}, _cancel, {
                    {"succeeds", {}, Boolean, [this](auto) {
                        require(_forceOutcome);
                        const std::array<ScriptValue, 1> args{double(_version)};
                        return _forceOutcome->invoke("succeeds", args, _cancel);
                    }},
                });
        }
    }
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _cancel->store(true); }
    const LanDiscoveryState &state() const { return _state; }
    LanDiscoveryKind kind() const { return _kind; }
    void attach(std::shared_ptr<LanDiscoveryPresentation> view) {
        require(current() && !_busy);
        _view = std::move(view);
    }
    void go() { require(!_probe && !_spoof && !_force); execute(0, true); }
    void tick(std::int32_t units) override { execute(units, false); }
    bool target(const LanNode &system, LanProbePlacement placement) {
        if (!_targetAdmission || !current() || _busy) return false;
        const auto view = _view.lock();
        if (!view || !view->active()) return false;
        _busy = true;
        struct Leave { bool &busy; ~Leave() { busy = false; } } leave{_busy};
        const bool lockTarget = system.kind == LanNodeKind::Lock && system.lock.has_value();
        const std::array<ScriptValue, 7> facts{lanDiscoveryKindId(_kind), lanDiscoveryPhaseId(_state.phase), lanNodeScriptKind(system.kind),
            std::int64_t(system.id), std::int64_t(system.visibility), bool(system.scan), lockTarget};
        const auto action = std::get<std::string>(_targetAdmission->invoke("choose", facts, _cancel));
        if (action == "ignore") return false;
        if (action == "clear" && _state.phase == LanDiscoveryPhase::Targeted) {
            clearTarget();
            return false;
        }
        const bool retainResult = action == "retain-result" &&
            (_state.phase == LanDiscoveryPhase::Finished || _state.phase == LanDiscoveryPhase::Failed);
        if (scanning() || (_spoof && !system.scan) || (_force && !lockTarget) || (action != "place" && !retainResult))
            throw std::runtime_error("Invalid LAN target admission action");

        const auto before = system;
        const auto registry = _registry.lock();
        const auto access = _session.lanConnectionEpoch();
        const auto &world = *_session._state;
        auto computer = std::string(world.computerAddressAt(world.route.back()));
        const auto phase = retainResult ? _state.phase : LanDiscoveryPhase::Targeted;
        const LanDiscoveryState next{phase, required(LanDiscoveryPhase::Scanning), 0};
        const auto presentation = view->prepare(next, LanDiscoveryCue::None, placement);
        require(presentation && current() && view->active() && _view.lock() == view &&
                registry->selected() == _handle && _session.lanConnectionEpoch() == access);
        const auto *lan = _session.connectedLan();
        const auto *node = lan ? lan->find(before.id) : nullptr;
        require(node && *node == before);
        _node = before.id;
        _state = next;
        _targetComputer = std::move(computer);
        presentation->publish();
        return true;
    }

private:
    bool current() const {
        const auto registry = _registry.lock();
        return !_cancel->load() && registry && registry == _session._tasks && registry->active() &&
               _session._revision == _revision && _session._state && _session._state->bootComplete &&
               !_session._state->obituary && registry->record(_handle);
    }
    LanTopology *topologyAt(std::string_view location) const {
        auto &world = *_session._state;
        if (!world.companyWorld) return nullptr;
        auto &computers = world.companyWorld->computers;
        const auto at = std::ranges::find(computers, world.computerAddressAt(location), &SessionComputer::address);
        if (at == computers.end() || !at->lanTopology) return nullptr;
        return &*at->lanTopology;
    }
    LanTopology *topology() const {
        return _session.lanEntryNode() ? topologyAt(_session._state->route.back()) : nullptr;
    }
    bool knownNonLan(std::string_view location) const {
        const auto &world = *_session._state;
        if (location == world.route.front()) return true;
        const auto *computer = world.computerAt(location);
        return computer && computer->security.type != 0x40;
    }
    bool canScan(const LanTopology &lan) const {
        return std::ranges::all_of(lan.nodes, [](const LanNode &node) {
            return node.visibility == 2 || node.scan.has_value();
        });
    }
    std::optional<std::uint32_t> currentLanNodeId() const {
        const auto *node = _session.currentLanNode();
        return node ? std::optional(node->id) : std::nullopt;
    }
    bool probeCanReach(const LanTopology *monitor, std::optional<std::uint32_t> current) const {
        const auto *node = monitor ? monitor->find(_node) : nullptr;
        if (!node || node->visibility < 2 || monitor->isLocked(*node) || !_session.lanSubnetAllowed(*node)) return false;
        return current == _node || std::ranges::any_of(monitor->links, [this](const LanLink &link) {
            return (link.from == _node && (link.visibility & 1)) ||
                   (link.to == _node && (link.visibility & 2));
        });
    }
    bool probeLinksAvailable(const LanTopology &captured, bool accessible) const {
        return !accessible || std::ranges::all_of(captured.links, [this](const LanLink &link) {
            return !incident(link, _node) || link.visibility == 3 || link.probe.has_value();
        });
    }
    bool scanning() const {
        return _state.phase == LanDiscoveryPhase::Scanning || _state.phase == LanDiscoveryPhase::ScanningLinks;
    }
    void clearTarget() {
        _state = {};
        _node = 0;
        _targetComputer.clear();
    }
    std::int32_t required(LanDiscoveryPhase phase) const {
        const auto script = _content.activate(_behavior, {}, _cancel);
        const std::array<ScriptValue, 1> args{std::string(probeStage(phase))};
        const auto value = std::get<std::int64_t>(script->invoke("required", _probe ? std::span<const ScriptValue>(args)
                                                                                  : std::span<const ScriptValue>{}, _cancel));
        require(value > 0 && value <= INT32_MAX);
        return static_cast<std::int32_t>(value);
    }
    unsigned advance(LanTopology &candidate, LanDiscoveryState &next, std::int32_t units,
                     std::optional<std::uint32_t> currentNode, bool accessible) const {
        const auto entry = _probe && !_probeUsesMonitor ? std::optional{_session.lanEntryNode()->id} : std::nullopt;
        const auto &nodes = candidate.nodes;
        auto result = std::vector<std::optional<std::uint32_t>>(nodes.size());
        auto linkResult = std::vector<std::optional<std::uint32_t>>(_probe ? candidate.links.size() : 0);
        const bool probingLinks = next.phase == LanDiscoveryPhase::ScanningLinks;
        bool running = false;
        unsigned cues = 0;
        const auto index = [&](const ScriptValue &value, std::size_t limit) {
            const auto i = std::get<std::int64_t>(value);
            require(running && i >= 0 && static_cast<std::uint64_t>(i) < limit);
            return static_cast<std::size_t>(i);
        };
        const auto ordinal = [&](std::uint32_t id) {
            const auto *node = candidate.find(id);
            require(node);
            return std::int64_t(node - nodes.data());
        };
        std::vector<ScriptHostFunction> hosts{
            {"node_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
                require(running);
                return std::int64_t(nodes.size());
            }},
            {"node_value", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
             [&](std::span<const ScriptValue> args) -> ScriptValue {
                const auto i = index(args[0], nodes.size());
                const auto &node = nodes[i];
                const auto &field = std::get<std::string>(args[1]);
                if (field == "visibility") {
                    if (node.id == entry) return std::int64_t(2);
                    return std::int64_t(probingLinks ? result[i].value_or(node.visibility) : node.visibility);
                }
                if (_probe && field == "locked") return std::int64_t(candidate.isLocked(node));
                if (_probe && field == "subnet_allowed") return std::int64_t(_session.lanSubnetAllowed(node));
                require(node.scan.has_value());
                if (field == "threshold") return std::int64_t(node.scan->threshold);
                require(field == "difficulty");
                return std::int64_t(node.scan->difficulty);
            }},
            {"reveal", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
             [&](std::span<const ScriptValue> args) -> ScriptValue {
                const auto i = index(args[0], nodes.size());
                const auto value = std::get<std::int64_t>(args[1]);
                const auto &node = nodes[i];
                const bool mayReveal = !_probe ? node.scan.has_value() :
                    !probingLinks ? node.id == _node && value == 2 : value == 1 &&
                    std::ranges::any_of(candidate.links, [&](const LanLink &link) {
                        return incident(link, node.id) && incident(link, _node) && node.id != _node &&
                            linkResult[&link - candidate.links.data()] == 3;
                    });
                require(node.id != entry && mayReveal && node.visibility < 2 && !result[i] &&
                        value >= 1 && value >= nodes[i].visibility && value <= 2);
                result[i] = static_cast<std::uint32_t>(value);
                if (!_probe) ++cues;
                return {};
            }}
        };
        auto args = std::vector<ScriptValue>{std::int64_t(next.required), std::int64_t(next.completed),
                                             std::int64_t(units), double(_version)};
        if (_probe) {
            args.insert(args.begin(), std::string(probeStage(next.phase)));
            args.emplace_back(ordinal(_node));
            args.emplace_back(currentNode && candidate.find(*currentNode) ? ordinal(*currentNode) : -1);
            if (_probeUsesMonitor)
                hosts.push_back({"target_accessible", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
                    require(running && probingLinks);
                    return accessible;
                }});
            hosts.push_back({"link_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
                require(running && probingLinks);
                return std::int64_t(candidate.links.size());
            }});
            hosts.push_back({"link_value", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
              [&](std::span<const ScriptValue> fields) -> ScriptValue {
                require(probingLinks);
                const auto &link = candidate.links[index(fields[0], candidate.links.size())];
                const auto &field = std::get<std::string>(fields[1]);
                if (field == "from") return ordinal(link.from);
                if (field == "to") return ordinal(link.to);
                if (field == "visibility") return std::int64_t(link.visibility);
                require(link.probe.has_value());
                if (field == "threshold") return std::int64_t(link.probe->threshold);
                require(field == "difficulty");
                return std::int64_t(link.probe->difficulty);
            }});
            hosts.push_back({"reveal_link", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
              [&](std::span<const ScriptValue> fields) -> ScriptValue {
                require(probingLinks);
                const auto i = index(fields[0], candidate.links.size());
                const auto &link = candidate.links[i];
                const auto value = std::get<std::int64_t>(fields[1]);
                const auto end = link.from == _node ? 1 : 2;
                require(accessible && incident(link, _node) && link.probe && link.visibility < 3 && !linkResult[i] &&
                        (value == 3 || value == std::max<std::int64_t>(end, link.visibility)));
                linkResult[i] = static_cast<std::uint32_t>(value);
                ++cues;
                return {};
            }});
        }
        auto script = _content.activate(_behavior, std::move(hosts), _cancel);
        running = true;
        const auto completed = std::get<std::int64_t>(script->invoke("advance", args, _cancel));
        require(completed >= next.completed && completed <= next.required &&
                completed - next.completed <= units);
        next.completed = static_cast<std::int32_t>(completed);
        for (std::size_t i = 0; i < result.size(); ++i)
            if (result[i]) candidate.nodes[i].visibility = *result[i];
        for (std::size_t i = 0; i < linkResult.size(); ++i)
            if (linkResult[i]) candidate.links[i].visibility = *linkResult[i];
        return cues;
    }
    struct SpoofDispatch {
        std::int32_t difficulty;
        std::optional<std::int64_t> completed;
    };
    LanDiscoveryState advanceSpoof(LanDiscoveryState next, std::int32_t units, std::int32_t difficulty) {
        _spoofDispatch.emplace(SpoofDispatch{difficulty, {}});
        struct Clear {
            std::optional<SpoofDispatch> &dispatch;
            ~Clear() { dispatch.reset(); }
        } clear{_spoofDispatch};
        const std::array<ScriptValue, 5> args{std::int64_t(next.required), std::int64_t(next.completed),
            std::int64_t(units), double(_version), std::int64_t(difficulty)};
        const auto result = std::get<std::string>(_spoofFlow->invoke("choose", args, _cancel));
        const auto completed = _spoofDispatch->completed;
        if (!completed || *completed < next.completed || *completed > next.required ||
            *completed - next.completed > units)
            throw std::runtime_error("Invalid LAN Spoof work result");

        next.completed = static_cast<std::int32_t>(*completed);
        if (result == "succeeded") next.phase = LanDiscoveryPhase::Finished;
        else if (result == "failed") next.phase = LanDiscoveryPhase::Failed;
        else if (result != "continue") throw std::runtime_error("Invalid LAN Spoof phase action");
        return next;
    }
    std::string chooseForceOutcome(BehaviorInstance &rule, const LanDiscoveryState &work, bool locked, bool dormant) {
        _forceOutcome = &rule;
        struct Clear {
            BehaviorInstance *&outcome;
            ~Clear() { outcome = nullptr; }
        } clear{_forceOutcome};
        const std::array<ScriptValue, 5> args{std::int64_t(work.required), std::int64_t(work.completed),
            double(_version), locked, dormant};
        return std::get<std::string>(_forceFlow->invoke("choose", args, _cancel));
    }
    void force(const std::shared_ptr<LanDiscoveryPresentation> &view, LanDiscoveryState next, std::int32_t units,
               std::uint64_t access) {
        // The captured lock and the Player's current connection have separate lifetimes.
        const auto *lan = topologyAt(_targetComputer);
        const auto *node = lan ? lan->find(_node) : nullptr;
        require(node && node->kind == LanNodeKind::Lock && node->lock);
        const auto lock = *node->lock;
        const auto pursuit = _session._lanPursuit;
        const auto random = _session._state->randomSeed;
        LanPursuitStep wake{pursuit, random};
        const auto rule = _content.activate(_behavior, {}, _cancel);
        const std::array<ScriptValue, 4> work{std::int64_t(next.required), std::int64_t(next.completed),
                                              std::int64_t(units), double(_version)};
        const auto completed = std::get<std::int64_t>(rule->invoke("advance", work, _cancel));
        require(completed >= next.completed && completed <= next.required && completed - next.completed <= units);
        next.completed = static_cast<std::int32_t>(completed);
        const bool dormant = pursuit.phase == LanPursuitPhase::Dormant;
        const auto result = chooseForceOutcome(*rule, next, lock.enabled, dormant);
        const bool armAlert = result == "succeeded-alert";
        if (result == "succeeded" || armAlert) next.phase = LanDiscoveryPhase::Finished;
        else if (result == "failed") next.phase = LanDiscoveryPhase::Failed;
        else if (result != "continue") throw std::runtime_error("Invalid LAN Force phase action");

        if (armAlert) {
            if (!dormant) throw std::runtime_error("LAN Force cannot arm an active pursuit");
            require(_session._taskDispatchClock);
            const auto now = (*_session._taskDispatchClock)();
            require(current() && _session._accessEpoch == access);
            wake = advanceLanPursuit(_content, pursuit, now, currentLanNodeId(), true, _session.lanPath(), random, _cancel);
        }
        const auto presentation = view->prepare(next, LanDiscoveryCue::None, {});
        require(presentation && current() && view->active() && _view.lock() == view && _session._accessEpoch == access);
        auto *targetLan = topologyAt(_targetComputer);
        auto *targetLock = targetLan ? targetLan->find(_node) : nullptr;
        require(targetLock && targetLock->kind == LanNodeKind::Lock && targetLock->lock == lock &&
                _session._lanPursuit == pursuit && _session._state->randomSeed == random);
        if (next.phase == LanDiscoveryPhase::Finished) {
            targetLock->lock->enabled = false;
            _session._lanPursuit = wake.state;
            _session._state->randomSeed = wake.random;
        }
        _state = next;
        presentation->publish();
    }
    void execute(std::int32_t units, bool start) {
        if (!current()) return;
        const auto view = _view.lock();
        if (!view || !view->active()) return;
        const bool scan = !_probe && !_spoof && !_force;
        const auto &world = *_session._state;
        const auto access = _session.lanConnectionEpoch();
        const auto connection = _session.remoteAccessEpoch();
        auto *captured = (_probe || _spoof) && !_targetComputer.empty() ? topologyAt(_targetComputer) : nullptr;
        const auto *capturedNode = captured ? captured->find(_node) : nullptr;
        const bool connected = world.connected &&
            (!scan || world.route.back() == _scanEndpoint) &&
            (!(_probe || _spoof) || capturedNode) &&
            (!_probe || _probeUsesMonitor || (access && world.computerAddressAt(world.route.back()) == _targetComputer));
        const std::array<ScriptValue, 7> facts{lanDiscoveryKindId(_kind),
            lanDiscoveryPhaseId(_state.phase), start, connected, !_targetComputer.empty(),
            std::int64_t(_state.completed), std::int64_t(units)};
        require(!_busy && units >= 0);
        _busy = true;
        struct Leave { bool &busy; ~Leave() { busy = false; } } leave{_busy};
        const auto action = std::get<std::string>(_admission->invoke("choose", facts, _cancel));
        if (action == "hold") return;
        if (action == "retire" && !start && !connected) {
            require(_session._tasks->remove(_handle, TaskRetirement::ConnectionChanged));
            return;
        }
        if (action == "clear-target" && !start && _state.phase == LanDiscoveryPhase::Finished) {
            clearTarget();
            return;
        }
        const bool beginScan = action == "start-scan" && start && scan;
        const bool beginTarget = action == "start-target" && !start && !scan && _state.phase == LanDiscoveryPhase::Targeted;
        const bool advanceWork = action == "advance" && !start && scanning() && (scan || connected);
        if (!(beginScan || beginTarget || advanceWork))
            throw std::runtime_error("Invalid LAN discovery admission action");
        if (_force && advanceWork) {
            force(view, _state, units, connection);
            return;
        }
        auto *target = _probe ? captured : scan && !beginScan ? topologyAt(_scanEndpoint) : topology();
        std::string scanEndpoint;
        const auto currentNode = _probe ? currentLanNodeId() : std::nullopt;
        const auto *monitor = _probe ? topology() : nullptr;
        const bool accessible = _probe && probeCanReach(monitor, currentNode);
        const auto spoof = _session._lanSpoof;
        auto next = _state;
        bool scanCompleting = _scanCompleting;
        std::optional<LanDiscoveryState> finalSystemWork;
        std::optional<std::int32_t> spoofDifficulty;
        std::optional<LanTopology> before, after;
        unsigned cues = 0;
        const auto discover = [&] {
            after = *before;
            cues = advance(*after, next, units, currentNode, accessible);
        };
        if (scan) {
            if (beginScan) scanEndpoint = world.connected ? world.route.back() : world.route.front();
            const auto &endpoint = beginScan ? scanEndpoint : _scanEndpoint;
            const bool nonLan = !target && knownNonLan(endpoint);
            const bool ready = target && canScan(*target);
            const std::array<ScriptValue, 6> scanFacts{beginScan,
                std::string(target ? "lan" : nonLan ? "non-lan" : "unknown"), ready, scanCompleting,
                std::int64_t(next.required), std::int64_t(next.completed)};
            const auto step = std::get<std::string>(_scanFlow->invoke("choose", scanFacts, _cancel));
            if (step == "start" && beginScan && (ready || nonLan)) {
                next = {LanDiscoveryPhase::Scanning, required(LanDiscoveryPhase::Scanning), 0};
                scanCompleting = false;
            } else if (step == "unavailable") {
                next = {LanDiscoveryPhase::Unavailable, 0, 0};
                scanCompleting = false;
            } else if (step == "settle-empty" && !beginScan && nonLan) {
                scanCompleting = true;
            } else if (step == "finish-empty" && !beginScan && (scanCompleting || nonLan)) {
                next = {LanDiscoveryPhase::Finished, 0, 0};
                scanCompleting = false;
            } else if (step == "finish" && !beginScan) {
                next.phase = LanDiscoveryPhase::Finished;
                scanCompleting = false;
            } else if (step == "discover" && !beginScan && ready) {
                before = *target;
                discover();
            } else {
                throw std::runtime_error("Invalid LAN Scan phase action");
            }
        } else if (beginTarget) {
            next.phase = LanDiscoveryPhase::Scanning;
        } else if (_spoof) {
            require(capturedNode && capturedNode->scan);
            spoofDifficulty = capturedNode->scan->difficulty;
            next = advanceSpoof(next, units, *spoofDifficulty);
        } else {
            const auto *capturedSystem = target ? target->find(_node) : nullptr;
            require(capturedSystem);
            before = *target;
            const bool linkWork = next.phase == LanDiscoveryPhase::ScanningLinks;
            const auto choosePhase = [&](const char *moment, bool identified, bool linksReady) {
                const std::array<ScriptValue, 6> probeFacts{std::string(moment), std::string(probeStage(next.phase)),
                    identified, linksReady, std::int64_t(next.required), std::int64_t(next.completed)};
                return std::get<std::string>(_probeFlow->invoke("choose", probeFacts, _cancel));
            };
            const bool canAdvance = !linkWork || probeLinksAvailable(*before, accessible);
            const auto beforeWork = choosePhase("before", capturedSystem->visibility == 2, canAdvance);
            if (beforeWork == "unavailable") {
                next = {LanDiscoveryPhase::Unavailable, 0, 0};
            } else {
                if (beforeWork != "discover" || !canAdvance)
                    throw std::runtime_error("Invalid LAN Probe phase action before work");
                discover();
                const bool identified = after->find(_node)->visibility == 2;
                const auto *updatedMonitor = monitor == target ? &*after : monitor;
                const bool linksReady = linkWork ||
                    (identified && probeLinksAvailable(*after, probeCanReach(updatedMonitor, currentNode)));
                const auto afterWork = choosePhase("after", identified, linksReady);
                if (afterWork == "links" && !linkWork && identified && linksReady) {
                    finalSystemWork = next;
                    next = {LanDiscoveryPhase::ScanningLinks, required(LanDiscoveryPhase::ScanningLinks), 0};
                } else if (afterWork == "unavailable") {
                    next = {LanDiscoveryPhase::Unavailable, 0, 0};
                } else if (afterWork == "finish") {
                    next.phase = LanDiscoveryPhase::Finished;
                } else if (afterWork != "continue") {
                    throw std::runtime_error("Invalid LAN Probe phase action after work");
                }
            }
        }
        const auto presentation = view->prepare(next, cues ? LanDiscoveryCue::Discovery : LanDiscoveryCue::None,
                                                 {}, finalSystemWork);
        require(presentation && current() && view->active() && _view.lock() == view &&
                (_spoof || _probeUsesMonitor ? _session.remoteAccessEpoch() == connection : _session.lanConnectionEpoch() == access));
        if (beginScan) {
            const auto &live = *_session._state;
            require((live.connected ? live.route.back() : live.route.front()) == scanEndpoint);
        }
        if (spoofDifficulty) {
            const auto *capturedLan = topologyAt(_targetComputer);
            const auto *node = capturedLan ? capturedLan->find(_node) : nullptr;
            require(node && node->scan && node->scan->difficulty == *spoofDifficulty);
        }
        if (before) {
            target = topologyAt(scan ? _scanEndpoint : _targetComputer);
            require(target && *target == *before &&
                    (!_probe || (currentLanNodeId() == currentNode && _session._lanSpoof == spoof &&
                                 probeCanReach(topology(), currentNode) == accessible)));
        }
        if (after) {
            for (std::size_t i = 0; i < target->nodes.size(); ++i)
                target->nodes[i].visibility = after->nodes[i].visibility;
            if (_probe)
                for (std::size_t i = 0; i < target->links.size(); ++i)
                    target->links[i].visibility = after->links[i].visibility;
        }
        if (_spoof && next.phase == LanDiscoveryPhase::Finished) _session._lanSpoof = _node;
        if (beginScan) _scanEndpoint = std::move(scanEndpoint);
        _scanCompleting = scanCompleting;
        _state = next;
        presentation->publish();
    }
    GameSession &_session;
    const ContentSet &_content;
    std::weak_ptr<TaskRegistry> _registry;
    std::weak_ptr<LanDiscoveryPresentation> _view;
    std::shared_ptr<std::atomic_bool> _cancel = std::make_shared<std::atomic_bool>(false);
    std::uint64_t _revision;
    std::string _targetComputer, _scanEndpoint;
    float _version;
    std::string _behavior;
    std::uint32_t _node = 0;
    LanDiscoveryKind _kind;
    bool _probe, _spoof, _force;
    bool _probeUsesMonitor = false;
    std::optional<SpoofDispatch> _spoofDispatch;
    BehaviorInstance *_forceOutcome = nullptr;
    std::unique_ptr<BehaviorInstance> _admission, _targetAdmission, _scanFlow, _probeFlow, _spoofFlow, _forceFlow;
    TaskHandle _handle;
    LanDiscoveryState _state;
    bool _scanCompleting = false;
    bool _busy = false;
};

TaskHandle GameSession::addLanDiscoveryTask(const ContentSet &content, const FileData &program, LanDiscoveryKind kind) {
    auto task = std::make_unique<LanDiscoveryTask>(*this, content, program.version, kind);
    auto *payload = task.get();
    const auto handle = _tasks->add(program.title, program.version, std::move(task));
    payload->bind(handle);
    return handle;
}
const LanDiscoveryState *GameSession::lanDiscovery(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const LanDiscoveryTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
std::optional<LanDiscoveryKind> GameSession::lanDiscoveryKind(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const LanDiscoveryTask *>(entry->task.get()) : nullptr;
    if (!task) return {};
    return task->kind();
}
void GameSession::attachLanDiscovery(TaskHandle handle, std::shared_ptr<LanDiscoveryPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<LanDiscoveryTask *>(entry->task.get()) : nullptr;
    require(task);
    task->attach(std::move(view));
}
void GameSession::goLanScan(TaskHandle handle) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<LanDiscoveryTask *>(entry->task.get()) : nullptr;
    require(task);
    task->go();
}
bool GameSession::targetLanTool(TaskHandle handle, std::uint32_t node, LanProbePlacement placement) {
    if (!_tasks || !_tasks->active() || _tasks->selected() != handle) return false;
    const auto *entry = lanEntryNode();
    if (!entry) return false;
    const auto *system = connectedLan()->find(node);
    if (!system || (system->visibility == 0 && node != entry->id)) return false;
    const auto selected = _tasks->find(handle);
    if (!selected) return false;
    auto *task = dynamic_cast<LanDiscoveryTask *>(selected->task.get());
    const bool accepted = task && task->target(*system, placement);
    _tasks->completeTarget(handle);
    return accepted;
}
} // namespace HackerElite
