// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/connection_analysis_pane.h"
#include "app/view_audio.h"
#include "game/game_session.h"

namespace HackerElite {
ConnectionAnalysisPane::ConnectionAnalysisPane(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                               const ContentSet &views, ButtonManager &buttons, MessageBox &messages,
                                               GameSession &session, std::uint32_t now, std::string_view route,
                                               std::shared_ptr<const ContentSet> retainedContent)
    : ConnectionAnalysisPane(renderer, shared, views, buttons, messages, now, route, std::move(retainedContent)) {
    update(session, now);
}

ConnectionAnalysisPane::ConnectionAnalysisPane(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                               const ContentSet &views, ButtonManager &buttons, MessageBox &messages,
                                               std::uint32_t now, std::string_view route,
                                               std::shared_ptr<const ContentSet> retainedContent)
    : _shared(shared), _buttons(buttons), _messages(messages),
      _retainedContent(std::move(retainedContent)),
      _form(std::make_shared<GameEntry::Form>(views, route, GameEntry::Form::Direct::Desktop, snapshot)),
      _frame(renderer, ViewSource(shared, _form->content), buttons, messages, _form->target, now,
             [this](const auto &button, std::string action) {
                 button->on(PointerAction::Up, [this, live = std::weak_ptr(_form), action](Button &control) {
                     if (live.lock() && _buttons.get(control.id()).get() == &control && !_messages.visible())
                         activate(action, control);
                 });
             }),
      _diagram(_frame), _now(now) {}

std::unique_ptr<ConnectionAnalysisPane> ConnectionAnalysisPane::prepareReload(
    SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &views, std::uint32_t now) const {
    if (_close || _targetRequest) throw std::runtime_error("Connection Analysis has a pending action");
    auto next = std::unique_ptr<ConnectionAnalysisPane>(
        new ConnectionAnalysisPane(renderer, shared, views, _buttons, _messages, now, _form->operation));
    next->_scan = _scan;
    if (_scan.phase == _form->page) next->_scan.phase = next->_form->page;
    next->compose(true);
    if (_scan.delay && !next->_scan.delay)
        throw std::runtime_error("Replacement Connection Analysis has no transition for the active scan");
    next->_scan.delay = _scan.delay;
    next->_scan.deadlineRetained = true;
    return next;
}

void ConnectionAnalysisPane::activate(const std::string &action, const Button &button) {
    try {
        const int row = _diagram.row(button);
        const std::array<ScriptValue, 4> args{_form->page, action, false, std::int64_t(row)};
        const auto command = _form->submit(args).command;
        if (!command) return;
        if (!command->argument.empty()) throw std::runtime_error("Unexpected diagram argument");
        if (command->name == "close") _close = true;
        else if (command->name == "target" && row > 0 && std::size_t(row) <= _scan.systems.size() && acceptsDevices())
            _targetRequest = TargetRequest{_scan.target, std::size_t(row - 1), button.bounds};
        else throw std::runtime_error("Invalid diagram command");
    } catch (const std::exception &error) {
        _error = error.what();
    }
}

void ConnectionAnalysisPane::update(GameSession &session, std::uint32_t now) {
    _now = now;
    const auto &state = *session.state();
    const auto target = state.connected && !state.route.empty() ? std::string_view(state.route.back()) : std::string_view{};
    const auto *security = target.empty() ? nullptr : session.securityComputer();
    const auto *binding = target.empty() ? nullptr : session.security();
    const int monitor = binding ? binding->progress.monitor : 0;
    const int flagged = binding ? binding->progress.flagged : -1;
    const bool initial = _scan.phase.empty();
    const bool available = security && security->systems.size() <= _capacity;
    const bool changed = initial || _scan.target != target || acceptsDevices() != available;
    const bool due = _scan.delay && now - _scan.started >= _scan.delay;
    if (!changed && !due && _scan.monitor == monitor && _scan.flagged == flagged) return;
    _scan.monitor = monitor;
    _scan.flagged = flagged;
    if (changed || due) {
        _scan.started = now;
        _scan.deadlineRetained = false;
        _scan.phase = changed ? _form->page : _scan.next;
        _scan.target = target;
        _scan.available = security != nullptr;
        _scan.systems.clear();
        if (security) _scan.systems = security->systems;
        const auto *computer = state.computerAt(target);
        const auto *host = state.findHost(target);
        _scan.name = _scan.target;
        if (computer && !computer->name.empty()) _scan.name = computer->name;
        else if (host) _scan.name = formatSessionText(*_shared.content, _shared.locale, host->name);
    }
    const auto delay = _scan.delay;
    compose(initial);
    if (_scan.deadlineRetained) _scan.delay = delay;
}

void ConnectionAnalysisPane::compose(bool initial) {
    using enum ScriptKind;
    using namespace ViewArguments;
    auto host = _diagram.bindings(initial);
    if (initial) {
        host.push_back(ViewAudio::cue("close_sound", _closeSound));
        host.push_back({"capacity", {Integer}, Nil, [this](auto a) -> ScriptValue {
            if (_capacity) throw std::runtime_error("Duplicate diagram capacity");
            _capacity = number(a[0], 1, 64);
            return {};
        }});
    }
    _scan.delay = 0;
    host.push_back({"after", {Integer, String}, Nil, [this](auto a) -> ScriptValue {
        if (_scan.delay) throw std::runtime_error("Duplicate diagram timer");
        _scan.delay = number(a[0], 1, 3600000);
        _scan.next = string(a[1]);
        if (_scan.next.empty() || _scan.next.size() > 256) throw std::runtime_error("Invalid diagram phase");
        return {};
    }});
    const auto device = [&](auto a) -> const SecuritySystemState & {
        return _scan.systems.at(number(a[0], 1, int(_scan.systems.size())) - 1);
    };
    host.push_back({"device_type", {Integer}, Integer, [&](auto a) { return std::int64_t(device(a).type); }});
    host.push_back({"enabled", {Integer}, Boolean, [&](auto a) { return device(a).enabled; }});
    host.push_back({"bypassed", {Integer}, Boolean, [&](auto a) { return device(a).bypassed; }});
    const std::array<ScriptValue, 9> args{_scan.phase, initial, std::int64_t(_scan.started), !_scan.target.empty(), _scan.name,
        _scan.available, std::int64_t(_scan.systems.size()), std::int64_t(_scan.monitor), std::int64_t(_scan.flagged)};
    if (_form->content.invokeView(_form->target, "compose", args, std::move(host)) != "diagram" || !_capacity)
        throw std::runtime_error("Expected a diagram with device capacity");
}
}
