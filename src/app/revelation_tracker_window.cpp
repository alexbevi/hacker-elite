// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/revelation_tracker_window.h"
#include "app/view_arguments.h"
#include "engine/view.h"
#include "game/game_date.h"
#include "game/game_session.h"
#include "game/world_limits.h"
#include <utility>

namespace HackerElite {

RevelationTrackerWindow::RevelationTrackerWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                                 MessageBox &messages, GameSession &session, TaskHandle task,
                                                 std::uint32_t now, std::string target,
                                                 std::shared_ptr<const ContentSet> accepted, TaskWindowActionHandler routeAction)
    : _renderer(renderer), _shared(shared), _session(session), _buttons(buttons), _messages(messages),
      _task(task), _target(std::move(target)), _accepted(std::move(accepted)), _routeAction(std::move(routeAction)) {
    using enum ScriptKind;
    if (!active()) throw std::logic_error("Revelation Tracker requires a live task");
    const std::array<ScriptValue, 1> args{std::int64_t(now)};
    _state = content().invokeView(_target, "open", args, {
        {"wake_at", {Integer}, Nil, [&](auto values) -> ScriptValue {
            const auto date = std::get<std::int64_t>(values[0]);
            if (_wake || date < 0 || date > UINT32_MAX || std::uint32_t(date) - now >= 0x80000000u)
                throw std::runtime_error("Invalid Revelation Tracker wake time");
            _wake = std::uint32_t(date);
            return {};
        }}
    });
    if (!_wake) throw std::runtime_error("Missing Revelation Tracker wake time");
    compose(content(), now);
}

const ContentSet &RevelationTrackerWindow::content() const {
    return _accepted ? *_accepted : *_shared.content;
}

bool RevelationTrackerWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    return button && active() && std::ranges::find(_page.controls, button) != _page.controls.end();
}

void RevelationTrackerWindow::reload(std::shared_ptr<const ContentSet> source, std::uint32_t now) {
    compose(*source, now);
    _accepted = std::move(source);
}

void RevelationTrackerWindow::compose(const ContentSet &source, std::uint32_t now) {
    using enum ScriptKind;
    using namespace ViewArguments;
    ButtonManager::Replacement replacement(_buttons, _page.controls);
    Page next;
    next.action = std::make_shared<std::optional<std::string>>();
    next.canvas = std::make_unique<ViewCanvas>(_renderer, ViewSource(_shared, source), _buttons, _messages, _target, now,
        [action = std::weak_ptr(next.action)](const auto &button, std::string name) {
            button->on(PointerAction::Up, [action, name = std::move(name)](Button &) {
                if (auto pending = action.lock()) *pending = name;
            });
        });
    auto hosts = next.canvas->bindings();
    const auto caption = [&](const ScriptValue &key) { return source.viewText(_target, _shared.locale, string(key)); };
    hosts.push_back({"document", {String, Integer, Integer, Integer, Integer, String, String, String, String}, Nil,
        [&](auto args) -> ScriptValue {
            if (next.document) throw std::runtime_error("Duplicate Revelation Tracker document");
            const auto &assets = *_shared.assets;
            next.document = std::make_unique<ScrollText>(_renderer, _shared.data, assets.fonts, assets.theme, _buttons,
                *_shared.resources, string(args[0]), region(args.subspan(1, 4)),
                wrappedTextInput(caption(args[5]), !_shared.localized),
                ScrollBarText{caption(args[6]).message.text, caption(args[7]).message.text, caption(args[8]).message.text},
                ScrollTextOptions{.panelBackground = true});
            return {};
        }});
    const std::array<ScriptValue, 2> args{_state, std::to_string(_task.instance)};
    if (source.invokeView(_target, "compose", args, std::move(hosts)) != "window" || !next.document)
        throw std::runtime_error("Incomplete Revelation Tracker layout");
    next.controls = next.canvas->registrations();
    const auto documentControls = next.document->registrations();
    next.controls.insert(next.controls.end(), documentControls.begin(), documentControls.end());
    for (const auto &button : next.controls) _buttons.bringToFront(button->id());

    if (!_wake)
        _state = publishReport(source, *next.document, _displayed, _page.document->scrollIndex());
    replacement.commit(ButtonManager::Replacement::Interaction::Retain,
                       ButtonManager::Replacement::Placement::PreviousLayer);
    _page = std::move(next);
}

std::string RevelationTrackerWindow::publishReport(const ContentSet &source, ScrollText &view,
        const std::optional<std::vector<RevelationTrackerSite>> &sites, int scroll) const {
    using enum ScriptKind;
    using namespace ViewArguments;
    const int count = sites ? static_cast<int>(sites->size()) : 0;
    const auto site = [&](const ScriptValue &index) -> const RevelationTrackerSite & {
        const auto offset = number(index, 1, count) - 1;
        return (*sites)[offset];
    };
    std::optional<WrappedTextInput> document;
    bool reset = false;
    const std::array<ScriptValue, 4> args{_state, "report", sites.has_value(), std::int64_t(count)};
    ScriptLimits limits;
    limits.hostCalls = 3 * maxWorldHosts + 8;
    auto state = source.invokeView(_target, "handle", args, {
        {"version", {Integer}, Number, [&](auto values) -> ScriptValue { return double(site(values[0]).version); }},
        {"dated", {Integer}, Boolean, [&](auto values) -> ScriptValue { return site(values[0]).date.has_value(); }},
        {"format", {String, Integer}, String, [&](auto values) -> ScriptValue {
            MessageArguments named;
            if (const auto index = number(values[1], 0, count); index > 0) {
                const auto &entry = (*sites)[index - 1];
                named.emplace("address", entry.address);
                if (entry.date) {
                    const auto time = GameDate(*entry.date).fields();
                    named.emplace("hour", std::to_string(time.hour));
                    named.emplace("minute", std::to_string(time.minute));
                }
            }
            return source.viewText(_target, _shared.locale, string(values[0]), named).message.text;
        }},
        {"report", {String, Boolean}, Nil, [&](auto values) -> ScriptValue {
            if (document) throw std::runtime_error("Duplicate Revelation Tracker report");
            document.emplace(string(values[0]), _shared.locale, !_shared.localized && _shared.locale == "en");
            reset = std::get<bool>(values[1]);
            return {};
        }}
    }, limits);
    if (!document) throw std::runtime_error("Missing Revelation Tracker report");
    view.setText(std::move(*document));
    view.scrollToLine(reset ? 0 : scroll);
    return state;
}

bool RevelationTrackerWindow::active() const { return _session.revelationTracker(_task); }

void RevelationTrackerWindow::event(const SDL_Event &event) {
    if (active()) _page.document->event(event);
}

void RevelationTrackerWindow::update(std::uint32_t now) {
    if (!active()) return;
    if (auto action = std::exchange(*_page.action, {})) {
        std::optional<Engine::ViewCommand> command;
        const std::array<ScriptValue, 2> args{_state, std::move(*action)};
        auto state = content().invokeView(_target, "handle", args, {Engine::commandBinding(command)});
        if (command) {
            if (!command->argument.empty()) throw std::runtime_error("Unexpected Revelation Tracker command argument");
            if (command->name == "close") _routeAction(content(), TaskWindowAction::Close);
            else if (command->name == "select") _routeAction(content(), TaskWindowAction::Select);
            else throw std::runtime_error("Unknown Revelation Tracker command");
            if (!active()) return;
        }
        _state = std::move(state);
    }

    _page.canvas->update(now);
    if (_wake && now - *_wake >= 0x80000000u) return;
    auto sites = sessionRevelationTrackerSites(*_session.state());
    if (!_wake && sites == _displayed) return;
    _state = publishReport(content(), *_page.document, sites, _page.document->scrollIndex());
    _displayed = std::move(sites);
    _wake.reset();
}

void RevelationTrackerWindow::draw() {
    if (active()) _page.canvas->draw(false, [this] { _page.document->draw(); });
}

void RevelationTrackerWindow::raise() {
    if (!active()) return;
    for (const auto &button : _page.controls) _buttons.bringToFront(button->id());
}
} // namespace HackerElite
