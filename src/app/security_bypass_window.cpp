// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/security_bypass_window.h"
#include "app/view_arguments.h"
#include "game/game_session.h"
#include "ui/message_box.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
SecurityBypassWindow::SecurityBypassWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                                           MessageBox &messages, GameSession &session, TaskHandle task,
                                           std::uint32_t now, std::string target, TaskWindowActionHandler routeAction,
                                           std::function<bool()> analysisVisible,
                                           std::shared_ptr<const ContentSet> accepted)
    : _renderer(renderer), _source(std::move(source)), _buttons(buttons), _messages(messages),
      _session(session), _task(task), _target(std::move(target)), _routeAction(std::move(routeAction)),
      _analysisVisible(std::move(analysisVisible)) {
    if (!_routeAction || !_analysisVisible)
        throw std::invalid_argument("Security Bypass window requires action and Analysis handlers");

    using Replacement = ButtonManager::Replacement;
    Replacement replacement(_buttons, {});
    _view = compose(std::move(accepted), now, _analysisVisible());
    position(_view->origin);
    replacement.commit(Replacement::Interaction::Retain);
}

std::unique_ptr<SecurityBypassWindow::Presentation> SecurityBypassWindow::compose(
        std::shared_ptr<const ContentSet> accepted, std::uint32_t now, bool analysisVisible) {
    const auto *device = _session.securityBypass(_task);
    if (!device) throw std::logic_error("Security bypass window requires a current task");

    auto next = std::make_unique<Presentation>();
    next->accepted = std::move(accepted);
    const auto &content = next->accepted ? *next->accepted : _source.content;
    next->facts = placementFacts(*device, analysisVisible);
    next->placement = resolvePlacement(content, next->facts);
    next->motion = resolveMotion(content, device->kind);
    auto source = ViewSource(_source.data, content, _source.assets, _source.resources, _source.locale, _source.localized);
    next->canvas = std::make_unique<ViewCanvas>(_renderer, std::move(source), _buttons, _messages, _target, now,
        [owner = std::weak_ptr(next->request), messages = &_messages](const auto &button, std::string action) {
            Request request;
            if (action == "select") request = Request::Select;
            else if (action == "pause") request = Request::Pause;
            else if (action == "close") request = Request::Close;
            else throw std::runtime_error("Unknown Security Bypass action");
            button->on(PointerAction::Up, [owner, messages, request](Button &) {
                if (auto pending = owner.lock(); pending && !messages->visible()) *pending = request;
            });
        });

    using enum ScriptKind;
    const auto state = content.invokeView(_target, "open", {}, {});
    if (state.empty() || state.size() > 256) throw std::runtime_error("Invalid Security Bypass view state");

    std::optional<std::string> program;
    auto hosts = next->canvas->bindings([&](const ScriptValue &key) {
        if (!program) throw std::runtime_error("Missing Security Bypass program label");
        return content.viewText(_target, _source.locale, ViewArguments::string(key), {{"program", *program}});
    });
    hosts.push_back({"program_name", {String}, Nil, [&](auto values) -> ScriptValue {
        if (program) throw std::runtime_error("Duplicate Security Bypass program label");
        program = content.viewText(_target, _source.locale, ViewArguments::string(values[0])).message.text;
        return {};
    }});
    const std::array<ScriptValue, 3> args{state, std::to_string(_task.instance), std::int64_t(device->kind)};
    const auto result = content.invokeView(_target, "compose", args, std::move(hosts));
    const auto &controls = next->canvas->registrations();
    if (result != "window" || controls.empty()) throw std::runtime_error("Incomplete Security Bypass layout");

    const auto first = controls.front()->bounds;
    next->origin = {first.x, first.y};
    next->offsets.reserve(controls.size());
    for (const auto &control : controls) {
        const auto bounds = control->bounds;
        next->offsets.push_back({bounds.x - first.x, bounds.y - first.y, bounds.w, bounds.h});
    }
    return next;
}

bool SecurityBypassWindow::active() const {
    const auto &controls = _view->canvas->registrations();
    return _session.securityBypass(_task) && !controls.empty() &&
           std::ranges::all_of(controls, [&](const auto &button) { return _buttons.contains(button); });
}

bool SecurityBypassWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    const auto &controls = _view->canvas->registrations();
    return button && _view->placement != Placement::Hidden && active() && std::ranges::find(controls, button) != controls.end();
}

void SecurityBypassWindow::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    if (!active() || _view->placement == Placement::Hidden || *_view->request)
        throw std::runtime_error("Security Bypass reload is inactive");

    using Replacement = ButtonManager::Replacement;
    Replacement replacement(_buttons, _view->canvas->registrations());
    auto next = compose(std::move(content), now, _view->facts.analysisVisible);
    place(*next, _origin);
    _view = std::move(next);
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}

const ContentSet &SecurityBypassWindow::actionContent() const {
    return _view->accepted ? *_view->accepted : _source.content;
}

void SecurityBypassWindow::serviceUpdate(std::uint32_t now, bool blocked) {
    if (!active()) return;
    const auto request = std::exchange(*_view->request, {});
    if (blocked) return;

    if (request && _session.tasks()->active()) {
        switch (*request) {
        case Request::Select:
            _routeAction(actionContent(), TaskWindowAction::Select);
            break;
        case Request::Pause:
            _session.toggleSecurityBypass(_task);
            break;
        case Request::Close:
            _routeAction(actionContent(), TaskWindowAction::Close);
            break;
        }
    }
    if (active() && !_messages.visible()) updatePlacement(now);
}

void SecurityBypassWindow::place(Presentation &view, SDL_Point origin) {
    const auto &controls = view.canvas->registrations();
    for (std::size_t i = 0; i < view.offsets.size(); ++i) {
        const auto &offset = view.offsets[i];
        controls[i]->bounds = view.placement == Placement::Hidden ? SDL_Rect{-1, -1, 0, 0} :
            SDL_Rect{origin.x + offset.x, origin.y + offset.y, offset.w, offset.h};
    }
}

void SecurityBypassWindow::position(SDL_Point origin) {
    _origin = origin;
    place(*_view, origin);
}

void SecurityBypassWindow::anchor(SDL_Rect device, std::uint32_t now) {
    const auto destination = offsetPanelPoint({device.x, device.y}, 0,
                                              std::int64_t(device.h) - _view->offsets.front().h);
    _movement.emplace(_origin, destination, now, _view->motion.duration, PanelMotion::Sampling::IntegerOffset);
}

SecurityBypassWindow::PlacementFacts SecurityBypassWindow::placementFacts(
        const SecurityBypassState &device, bool analysisVisible) const {
    return {device.phase, _session.tasks()->selected() == _task, _session.state()->speed, analysisVisible};
}

SecurityBypassWindow::MotionSettings SecurityBypassWindow::resolveMotion(const ContentSet &content, std::int32_t kind) {
    using enum ScriptKind;
    using ViewArguments::number;
    std::optional<MotionSettings> settings;
    auto policy = content.activateView("hacker-elite:security-bypass-motion", {
        {"motion", {Integer, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            if (settings) throw std::runtime_error("Duplicate Security Bypass motion settings");
            settings = MotionSettings{std::uint32_t(number(args[0], 1, 60000)),
                                      {number(args[1], -1024, 1024), number(args[2], -768, 768)}};
            return {};
        }},
    });
    static const std::array<std::string, 1> exports{"motion"};
    policy->requireExports(exports);
    const std::array<ScriptValue, 1> args{std::int64_t(kind)};
    if (!std::holds_alternative<std::monostate>(policy->invoke("motion", args)) || !settings)
        throw std::runtime_error("Incomplete Security Bypass motion settings");
    return *settings;
}

SecurityBypassWindow::Placement SecurityBypassWindow::resolvePlacement(
        const ContentSet &content, const PlacementFacts &facts) {
    static constexpr std::array<std::string_view, 3> phases{"idle", "active", "paused"};
    const std::array<ScriptValue, 4> args{
        std::string(phases.at(static_cast<std::size_t>(facts.phase))), facts.selected,
        std::int64_t(facts.speed), facts.analysisVisible,
    };
    auto policy = content.activateView("hacker-elite:security-bypass-placement");
    static const std::array<std::string, 1> exports{"placement"};
    policy->requireExports(exports);
    const auto choice = std::get<std::string>(policy->invoke("placement", args));
    if (choice == "hidden") return Placement::Hidden;
    if (choice == "fixed") return Placement::Fixed;
    if (choice == "follow") return Placement::Follow;
    throw std::runtime_error("Invalid Security Bypass placement");
}

void SecurityBypassWindow::updatePlacement(std::uint32_t now) {
    const auto *state = _session.securityBypass(_task);
    const auto facts = placementFacts(*state, _analysisVisible());
    if (_view->placementFailed) {
        _view->facts = facts;
        return;
    }
    if (_view->facts != facts) {
        _view->facts = facts;
        try {
            _view->placement = resolvePlacement(actionContent(), facts);
        } catch (...) {
            _view->placementFailed = true;
            throw;
        }
    }
    if (_view->placement == Placement::Hidden) {
        place(*_view, _origin);
        return;
    }
    if (_movement) {
        position(_movement->position(now));
        if (_movement->finished(now)) _movement.reset();
    } else {
        position(_origin);
    }
    if (_view->placement == Placement::Follow) {
        if (const auto point = _buttons.pointerPosition()) {
            const auto offset = _view->motion.pickupOffset;
            const auto origin = offsetPanelPoint(*point, offset.x, offset.y);
            _movement.reset();
            position(origin);
        }
    }
}

void SecurityBypassWindow::raise() {
    for (const auto &button : _view->canvas->registrations()) _buttons.bringToFront(button->id());
}

void SecurityBypassWindow::draw() {
    if (_view->placement == Placement::Hidden || !active()) return;
    _view->canvas->signals(0, _session.securityBypass(_task)->effective);
    _view->canvas->draw();
}
} // namespace HackerElite
