// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/lan_scan.h"
#include "game/game_session.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:tasks.lan-scan";
void require(bool valid) {
    if (!valid) throw std::runtime_error("Invalid LAN Scan rule or stale task");
}
}

class GameSession::LanScanTask final : public Task {
public:
    LanScanTask(GameSession &session, const ContentSet &content, float version)
        : _session(session), _content(content), _registry(session._tasks), _revision(session._revision), _version(version) {
        const auto selected = content.behavior(behavior);
        const auto &exports = selected.declaration.exports;
        const auto matches = [&](std::string_view name, std::vector<ScriptKind> arguments) {
            const auto at = exports.find(std::string(name));
            return at != exports.end() && at->second.arguments == arguments && at->second.result == ScriptKind::Integer;
        };
        require(std::isfinite(version) && version > 0 && selected.requirements.contains("lan-scan-v1") &&
                !selected.declaration.stateSchema && exports.size() == 2 && matches("required", {}) &&
                matches("advance", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Number}));
    }
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _cancel->store(true); }
    const LanScanState &state() const { return _state; }
    void attach(std::shared_ptr<LanScanPresentation> view) {
        require(current() && !_busy);
        _view = std::move(view);
    }
    void go() { execute(0, true); }
    void tick(std::int32_t units) override { execute(units, false); }

private:
    bool current() const {
        const auto registry = _registry.lock();
        return !_cancel->load() && registry && registry == _session._tasks && registry->active() &&
               _session._revision == _revision && _session._state && _session._state->bootComplete &&
               !_session._state->obituary && registry->record(_handle);
    }
    LanTopology *topology() const {
        auto &world = *_session._state;
        if (!world.connected || !world.companyWorld) return nullptr;
        auto &computers = world.companyWorld->computers;
        const auto at = std::ranges::find(computers, world.route.back(), &SessionComputer::address);
        if (at == computers.end() || !at->lanTopology) return nullptr;
        return &*at->lanTopology;
    }
    bool canScan(const LanTopology &lan) const {
        const auto entry = lan.entry().id;
        return std::ranges::all_of(lan.nodes, [entry](const LanNode &node) {
            return node.id == entry || node.visibility == 2 || node.scan.has_value();
        });
    }
    std::int32_t required() const {
        const auto script = _content.activate(behavior, {}, _cancel);
        const auto value = std::get<std::int64_t>(script->invoke("required", {}, _cancel));
        require(value > 0 && value <= INT32_MAX);
        return static_cast<std::int32_t>(value);
    }
    unsigned advance(LanTopology &candidate, LanScanState &next, std::int32_t units) const {
        const auto entry = candidate.entry().id;
        const auto &nodes = candidate.nodes;
        auto result = std::vector<std::optional<std::uint32_t>>(nodes.size());
        bool running = false;
        unsigned cues = 0;
        const auto index = [&](const ScriptValue &value) {
            const auto i = std::get<std::int64_t>(value);
            require(running && i >= 0 && static_cast<std::uint64_t>(i) < nodes.size());
            return static_cast<std::size_t>(i);
        };
        std::vector<ScriptHostFunction> hosts{
            {"node_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
                require(running);
                return std::int64_t(nodes.size());
            }},
            {"node_value", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
             [&](std::span<const ScriptValue> args) -> ScriptValue {
                const auto &node = nodes[index(args[0])];
                const auto &field = std::get<std::string>(args[1]);
                if (field == "visibility") return std::int64_t(node.id == entry ? 2 : node.visibility);
                require(node.scan.has_value());
                if (field == "threshold") return std::int64_t(node.scan->threshold);
                require(field == "difficulty");
                return std::int64_t(node.scan->difficulty);
            }},
            {"reveal", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
             [&](std::span<const ScriptValue> args) -> ScriptValue {
                const auto i = index(args[0]);
                const auto value = std::get<std::int64_t>(args[1]);
                require(nodes[i].id != entry && nodes[i].scan && nodes[i].visibility < 2 && !result[i] &&
                        value >= 1 && value >= nodes[i].visibility && value <= 2);
                result[i] = static_cast<std::uint32_t>(value);
                ++cues;
                return {};
            }}
        };
        auto script = _content.activate(behavior, std::move(hosts), _cancel);
        const std::array<ScriptValue, 4> args{std::int64_t(next.required), std::int64_t(next.completed),
                                              std::int64_t(units), double(_version)};
        running = true;
        const auto completed = std::get<std::int64_t>(script->invoke("advance", args, _cancel));
        require(completed >= next.completed && completed <= next.required &&
                completed - next.completed <= units);
        next.completed = static_cast<std::int32_t>(completed);
        for (std::size_t i = 0; i < result.size(); ++i)
            if (result[i]) candidate.nodes[i].visibility = *result[i];
        return cues;
    }
    void execute(std::int32_t units, bool start) {
        if (!current()) return;
        const auto view = _view.lock();
        if (!view || !view->active() || (!start && _state.phase != LanScanPhase::Scanning)) return;
        if (!start && _session._accessEpoch != _access) {
            require(_session._tasks->remove(_handle));
            return;
        }
        require(!_busy && units >= 0);
        _busy = true;
        struct Leave { bool &busy; ~Leave() { busy = false; } } leave{_busy};
        const auto access = _session._accessEpoch;
        auto *target = topology();
        auto next = _state;
        std::optional<LanTopology> before, after;
        unsigned cues = 0;
        if (start) {
            next = target && canScan(*target) ? LanScanState{LanScanPhase::Scanning, required(), 0}
                                             : LanScanState{LanScanPhase::Unavailable, 0, 0};
        } else if (_state.completed == _state.required) {
            next.phase = LanScanPhase::Finished;
        } else {
            require(target && canScan(*target));
            before = *target;
            after = *before;
            cues = advance(*after, next, units);
        }
        const auto presentation = view->prepare(next, cues);
        require(presentation && current() && view->active() && _view.lock() == view && _session._accessEpoch == access);
        if (before) {
            target = topology();
            require(target && *target == *before);
            for (std::size_t i = 0; i < target->nodes.size(); ++i)
                target->nodes[i].visibility = after->nodes[i].visibility;
        }
        _state = next;
        _access = access;
        presentation->publish();
    }
    GameSession &_session;
    const ContentSet &_content;
    std::weak_ptr<TaskRegistry> _registry;
    std::weak_ptr<LanScanPresentation> _view;
    std::shared_ptr<std::atomic_bool> _cancel = std::make_shared<std::atomic_bool>(false);
    std::uint64_t _revision, _access = 0;
    float _version;
    TaskHandle _handle;
    LanScanState _state;
    bool _busy = false;
};

TaskHandle GameSession::addLanScanTask(const ContentSet &content, float version) {
    auto task = std::make_unique<LanScanTask>(*this, content, version);
    auto *payload = task.get();
    const auto handle = _tasks->add("LAN_Scan", version, std::move(task));
    payload->bind(handle);
    return handle;
}
const LanScanState *GameSession::lanScan(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const LanScanTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachLanScan(TaskHandle handle, std::shared_ptr<LanScanPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<LanScanTask *>(entry->task.get()) : nullptr;
    require(task);
    task->attach(std::move(view));
}
void GameSession::goLanScan(TaskHandle handle) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<LanScanTask *>(entry->task.get()) : nullptr;
    require(task);
    task->go();
}
} // namespace HackerElite
