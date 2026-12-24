// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/connection_analysis_pane.h"
#include "app/view_audio.h"
#include "game/game_session.h"

namespace HackerElite {
ConnectionAnalysisPane::ConnectionAnalysisPane(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                               ButtonManager &buttons, MessageBox &messages,
                                               GameSession &session, std::uint32_t now)
    : _shared(shared), _buttons(buttons), _messages(messages),
      _form(std::make_shared<GameEntry::Form>(*shared.content, "pane.connection-analysis", "", "Connection Analysis")),
      _frame(renderer, ViewSource(shared, _form->content), buttons, messages, _form->target, now,
             [this](const auto &button, std::string action) {
                 button->on(PointerAction::Up, [this, live = std::weak_ptr(_form), action](Button &control) {
                     if (live.lock() && _buttons.get(control.id()).get() == &control && !_messages.visible())
                         activate(action, control);
                 });
             }),
      _diagram(_frame) {
    update(session, now);
}

void ConnectionAnalysisPane::activate(const std::string &action, const Button &button) {
    try {
        const int row = _diagram.row(button);
        const auto command = _form->dispatch({"action", action}, false, false, std::int64_t(row)).command;
        if (!command) return;
        if (!command->argument.empty()) throw std::runtime_error("Unexpected diagram argument");
        if (command->name == "close") _close = true;
        else if (command->name == "target" && row > 0 && std::size_t(row) <= _systems.size() && acceptsDevices())
            _targetRequest = TargetRequest{_target, std::size_t(row - 1), button.bounds};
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
    const bool initial = _phase.empty();
    const bool available = security && security->systems.size() <= _capacity;
    const bool changed = initial || _target != target || acceptsDevices() != available;
    const bool due = _delay && now - _started >= _delay;
    if (!changed && !due && _monitor == monitor && _flagged == flagged) return;
    _monitor = monitor;
    _flagged = flagged;
    if (changed || due) {
        _started = now;
        _phase = changed ? _form->page : _next;
        _target = target;
        _available = security != nullptr;
        _systems.clear();
        if (security) _systems = security->systems;
        const auto *computer = state.computerAt(target);
        const auto *host = state.findHost(target);
        _name = _target;
        if (computer && !computer->name.empty()) _name = computer->name;
        else if (host) _name = formatSessionText(*_shared.content, _shared.locale, host->name);
    }
    compose(initial);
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
    _delay = 0;
    host.push_back({"after", {Integer, String}, Nil, [this](auto a) -> ScriptValue {
        if (_delay) throw std::runtime_error("Duplicate diagram timer");
        _delay = number(a[0], 1, 3600000);
        _next = string(a[1]);
        if (_next.empty() || _next.size() > 256) throw std::runtime_error("Invalid diagram phase");
        return {};
    }});
    const auto device = [&](auto a) -> const SecuritySystemState & {
        return _systems.at(number(a[0], 1, int(_systems.size())) - 1);
    };
    host.push_back({"device_type", {Integer}, Integer, [&](auto a) { return std::int64_t(device(a).type); }});
    host.push_back({"enabled", {Integer}, Boolean, [&](auto a) { return device(a).enabled; }});
    host.push_back({"bypassed", {Integer}, Boolean, [&](auto a) { return device(a).bypassed; }});
    const std::array<ScriptValue, 9> args{_phase, initial, std::int64_t(_started), !_target.empty(), _name,
        _available, std::int64_t(_systems.size()), std::int64_t(_monitor), std::int64_t(_flagged)};
    if (_form->content.invokeView(_form->target, "compose", args, std::move(host)) != "diagram" || !_capacity)
        throw std::runtime_error("Expected a diagram with device capacity");
}
}
