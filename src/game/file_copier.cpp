// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/file_copier.h"
#include "game/file_bank.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
constexpr std::string_view behavior = "hacker-elite:tasks.file-copier";
constexpr std::string_view reselectionBehavior = "hacker-elite:tasks.file-copier-reselect";
constexpr std::array actions{"none", "bind-source", "store", "attach", "clear-source", "retire"};
constexpr std::array kinds{"other", "bank", "message"};
void require(bool ok) {
    if (!ok) throw std::runtime_error("Invalid File Copier contract or outcome");
}
std::int32_t integer(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= 0 && n <= INT32_MAX);
    return static_cast<std::int32_t>(n);
}
void stateInput(const FileCopierState &state, bool bound) {
    require(static_cast<unsigned>(state.phase) <= 3 && state.required >= 0 && state.completed >= 0 &&
            state.completed <= std::max(1, state.required));
    require(bound || (state.phase == FileCopierPhase::Source && !state.required && !state.completed));
}
void sourceInput(FileCopierSource source) { require(source.bound || (!source.remote && !source.available)); }
} // namespace
std::string_view fileCopierActionName(FileCopierAction action) {
    return actions.at(static_cast<std::size_t>(action));
}
FileCopierRule::FileCopierRule(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(behavior);
    const auto evaluate = selected.declaration.exports.find("evaluate");
    require(selected.requirements.contains("file-copier-v1") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 1 && evaluate != selected.declaration.exports.end() &&
            evaluate->second.arguments ==
                std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer} &&
            evaluate->second.result == ScriptKind::Nil);
    const auto reselection = content.behavior(reselectionBehavior);
    const auto &reselectionExports = reselection.declaration.exports;
    const auto pickup = reselectionExports.find("pickup");
    require(reselection.requirements.contains("file-copier-v1") && !reselection.declaration.stateSchema &&
            pickup != reselectionExports.end() &&
            pickup->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::String} &&
            pickup->second.result == ScriptKind::Boolean);
    const auto select = reselectionExports.find("select_pickup");
    _selectsPickup = select != reselectionExports.end();
    require(reselectionExports.size() == (_selectsPickup ? 2u : 1u));
    if (_selectsPickup) {
        require(reselection.requirements.contains("file-copier-reselect-v2") &&
                select->second.arguments ==
                    std::vector{ScriptKind::Integer, ScriptKind::String, ScriptKind::Boolean, ScriptKind::Boolean} &&
                select->second.result == ScriptKind::Boolean);
    }
    auto hosts = _math.bindings();
    hosts.push_back(_math.binary32StoreBinding());
    const auto read = [&](std::string name, ScriptKind kind, Event event, auto getter) {
        hosts.push_back({std::move(name), {}, kind, [this, event, getter](std::span<const ScriptValue>) -> ScriptValue {
                             require(_event != Event::Idle && (event == Event::Idle || _event == event));
                             return getter();
                         }});
    };
    read("source_bound", ScriptKind::Boolean, Event::Idle, [this] { return _source.bound; });
    read("source_remote", ScriptKind::Boolean, Event::Idle, [this] { return _source.remote; });
    read("source_available", ScriptKind::Boolean, Event::Idle, [this] { return _source.available; });
    read("target_kind", ScriptKind::String, Event::Target,
         [this] { return std::string(kinds[static_cast<unsigned>(_target.kind)]); });
    read("target_available", ScriptKind::Boolean, Event::Target, [this] { return _target.available; });
    read("target_size", ScriptKind::Integer, Event::Target, [this] { return std::int64_t(_target.size); });
    read("placement_free", ScriptKind::Boolean, Event::Target, [this] { return _target.placementFree; });
    read("modem", ScriptKind::Integer, Event::Target, [this] { return std::int64_t(_bandwidth.modem); });
    read("bandwidth_limit", ScriptKind::Integer, Event::Target, [this] { return std::int64_t(_bandwidth.limit); });
    read("units", ScriptKind::Integer, Event::Tick, [this] { return std::int64_t(_work.units); });
    read("visible", ScriptKind::Boolean, Event::Tick, [this] { return _work.visible; });
    read("connected", ScriptKind::Boolean, Event::Tick, [this] { return _work.connected; });
    hosts.push_back(
        {"publish",
         {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String},
         ScriptKind::Nil,
         [this](std::span<const ScriptValue> a) -> ScriptValue {
             require(_event != Event::Idle && !_pending);
             const auto phase = integer(a[0]);
             require(phase <= 3);
             FileCopierEvaluation result{{static_cast<FileCopierPhase>(phase), integer(a[1]), integer(a[2])},
                                         FileCopierAction::None};
             const auto found = std::ranges::find(actions, std::get<std::string>(a[3]));
             require(found != actions.end());
             result.action = static_cast<FileCopierAction>(found - actions.begin());
             bool bound = _source.bound;
             switch (result.action) {
             case FileCopierAction::BindSource:
                 require(_event == Event::Target && _target.kind == FileCopierTargetKind::Bank && _target.available);
                 bound = true;
                 break;
             case FileCopierAction::Store:
                 require(_event == Event::Target && _source.bound && _source.available &&
                         _target.kind == FileCopierTargetKind::Bank && _target.placementFree);
                 break;
             case FileCopierAction::Attach:
                 require(_event == Event::Target && _source.bound && _source.available &&
                         _target.kind == FileCopierTargetKind::Message);
                 break;
             case FileCopierAction::ClearSource:
                 bound = false;
                 break;
             case FileCopierAction::Retire:
             case FileCopierAction::None:
                 break;
             }
             stateInput(result.state, bound);
             _pending = result;
             return {};
         }});
    _instance = content.activate(behavior, std::move(hosts), _cancellation);
    _reselection = content.activate(reselectionBehavior, {}, _cancellation);
}
void FileCopierRule::fail() noexcept {
    _failed = true;
    _event = Event::Idle;
    _pending.reset();
    _math.end();
    if (_instance) _instance->cancel();
    if (_reselection) _reselection->cancel();
}
bool FileCopierRule::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
FileCopierEvaluation FileCopierRule::invoke(const FileCopierState &current) {
    try {
        _pending.reset();
        if (_event == Event::Target) _math.begin();
        const std::array<ScriptValue, 4> args{std::string(_event == Event::Target ? "target" : "tick"),
                                              std::int64_t(current.phase), std::int64_t(current.required),
                                              std::int64_t(current.completed)};
        (void)_instance->invoke("evaluate", args, _cancellation);
        require(_pending.has_value() && checkActive());
        const auto result = *_pending;
        _pending.reset();
        _event = Event::Idle;
        _math.end();
        return result;
    } catch (...) {
        fail();
        throw std::runtime_error("File Copier evaluation failed: " + _instance->provider());
    }
}
FileCopierEvaluation FileCopierRule::target(const FileCopierState &current, FileCopierSource source,
                                            FileCopierTarget target, FileCopierBandwidth bandwidth) {
    sourceInput(source);
    stateInput(current, source.bound);
    require(static_cast<unsigned>(target.kind) <= 2 && target.size >= 0 &&
            std::size_t(target.size) <= FileBank::maxCapacity && bandwidth.modem > 0 && bandwidth.modem <= 100000 &&
            bandwidth.limit > 0);
    if (!checkActive()) throw std::runtime_error("File Copier rule is inactive");
    require(_event == Event::Idle);
    _source = source;
    _target = target;
    _bandwidth = bandwidth;
    _event = Event::Target;
    return invoke(current);
}
FileCopierEvaluation FileCopierRule::advance(const FileCopierState &current, FileCopierSource source,
                                             FileCopierWork work) {
    sourceInput(source);
    stateInput(current, source.bound);
    require(work.units >= 0);
    if (!checkActive()) throw std::runtime_error("File Copier rule is inactive");
    require(_event == Event::Idle);
    _source = source;
    _work = work;
    _event = Event::Tick;
    return invoke(current);
}
bool FileCopierRule::requestsPickup(const FileCopierEvaluation &result, bool visible, bool eligible) {
    const bool canPublish = visible && eligible && result.action != FileCopierAction::Retire;
    if (!_selectsPickup && !canPublish) return false;
    if (!checkActive()) throw std::runtime_error("File Copier rule is inactive");
    const auto phase = static_cast<unsigned>(result.state.phase);
    const auto action = static_cast<unsigned>(result.action);
    require(_event == Event::Idle && phase <= 3 && action < actions.size());
    try {
        const std::array<ScriptValue, 4> args{
            std::int64_t(phase), std::string(fileCopierActionName(result.action)), visible, eligible};
        const auto legacyArgs = std::span(args).first<2>();
        const auto value = _selectsPickup ? _reselection->invoke("select_pickup", args, _cancellation)
                                          : _reselection->invoke("pickup", legacyArgs, _cancellation);
        const auto pickup = std::get<bool>(value);
        require(checkActive() && (!pickup || canPublish));
        return pickup;
    } catch (...) {
        fail();
        throw std::runtime_error("File Copier reselection failed: " + _reselection->provider());
    }
}
} // namespace HackerElite
