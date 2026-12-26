// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/revelation_tracker_window.h"
#include "app/view_arguments.h"
#include "engine/view.h"
#include "game/game_date.h"
#include "game/game_session.h"
#include "game/world_limits.h"
#include <utility>

namespace HackerElite {
namespace {
constexpr auto target = "hacker-elite:revelation-tracker-window";
}

RevelationTrackerWindow::RevelationTrackerWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                                                 MessageBox &messages, GameSession &session, TaskHandle task,
                                                 std::uint32_t now)
    : _source(std::move(source)), _session(session), _buttons(buttons), _task(task) {
    using enum ScriptKind;
    if (!active()) throw std::logic_error("Revelation Tracker requires a live task");
    const std::array<ScriptValue, 1> args{std::int64_t(now)};
    _state = _source.content.invokeView(target, "open", args, {
        {"wake_at", {Integer}, Nil, [&](auto values) -> ScriptValue {
            const auto date = std::get<std::int64_t>(values[0]);
            if (_wake || date < 0 || date > UINT32_MAX || std::uint32_t(date) - now >= 0x80000000u)
                throw std::runtime_error("Invalid Revelation Tracker wake time");
            _wake = std::uint32_t(date);
            return {};
        }}
    });
    if (!_wake) throw std::runtime_error("Missing Revelation Tracker wake time");
    compose(renderer, messages, now);
}

CatalogSelection RevelationTrackerWindow::caption(std::string_view key, const MessageArguments &arguments) const {
    return _source.content.viewText(target, _source.locale, key, arguments);
}

void RevelationTrackerWindow::compose(SDL_Renderer &renderer, MessageBox &messages, std::uint32_t now) {
    using enum ScriptKind;
    using namespace ViewArguments;
    ButtonManager::Replacement replacement(_buttons, {});
    _canvas = std::make_unique<ViewCanvas>(renderer, _source, _buttons, messages, target, now,
        [action = std::weak_ptr(_action)](const auto &button, std::string name) {
            button->on(PointerAction::Up, [action, name = std::move(name)](Button &) {
                if (auto pending = action.lock()) *pending = name;
            });
        });
    auto hosts = _canvas->bindings();
    hosts.push_back({"document", {String, Integer, Integer, Integer, Integer, String, String, String, String}, Nil,
        [&](auto args) -> ScriptValue {
            if (_document) throw std::runtime_error("Duplicate Revelation Tracker document");
            const auto &assets = _source.assets;
            _document = std::make_unique<ScrollText>(renderer, _source.data, assets.fonts, assets.theme, _buttons,
                _source.resources, string(args[0]), region(args.subspan(1, 4)),
                wrappedTextInput(caption(string(args[5])), !_source.localized),
                ScrollBarText{caption(string(args[6])).message.text, caption(string(args[7])).message.text,
                              caption(string(args[8])).message.text},
                ScrollTextOptions{.panelBackground = true});
            return {};
        }});
    const std::array<ScriptValue, 2> args{_state, std::to_string(_task.instance)};
    if (_source.content.invokeView(target, "compose", args, std::move(hosts)) != "window" || !_document)
        throw std::runtime_error("Incomplete Revelation Tracker layout");
    raise();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

void RevelationTrackerWindow::publishReport(const std::optional<std::vector<RevelationTrackerSite>> &sites) {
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
    auto state = _source.content.invokeView(target, "handle", args, {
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
            return caption(string(values[0]), named).message.text;
        }},
        {"report", {String, Boolean}, Nil, [&](auto values) -> ScriptValue {
            if (document) throw std::runtime_error("Duplicate Revelation Tracker report");
            document.emplace(string(values[0]), _source.locale, !_source.localized && _source.locale == "en");
            reset = std::get<bool>(values[1]);
            return {};
        }}
    }, limits);
    if (!document) throw std::runtime_error("Missing Revelation Tracker report");
    _document->setText(std::move(*document));
    if (reset) _document->scrollToTop();
    _state = std::move(state);
}

bool RevelationTrackerWindow::active() const { return _session.revelationTracker(_task); }

void RevelationTrackerWindow::event(const SDL_Event &event) {
    if (active()) _document->event(event);
}

void RevelationTrackerWindow::update(std::uint32_t now) {
    if (!active()) return;
    if (auto action = std::exchange(*_action, {})) {
        std::optional<Engine::ViewCommand> command;
        const std::array<ScriptValue, 2> args{_state, std::move(*action)};
        auto state = _source.content.invokeView(target, "handle", args, {Engine::commandBinding(command)});
        if (command) {
            if (!command->argument.empty()) throw std::runtime_error("Unexpected Revelation Tracker command argument");
            if (command->name == "close") {
                _session.tasks()->remove(_task, TaskRetirement::Closed);
                return;
            }
            if (command->name != "select") throw std::runtime_error("Unknown Revelation Tracker command");
            _session.tasks()->select(_task);
        }
        _state = std::move(state);
    }

    _canvas->update(now);
    if (_wake && now - *_wake >= 0x80000000u) return;
    auto sites = sessionRevelationTrackerSites(*_session.state());
    if (!_wake && sites == _displayed) return;
    publishReport(sites);
    _displayed = std::move(sites);
    _wake.reset();
}

void RevelationTrackerWindow::draw() {
    if (active()) _canvas->draw(false, [this] { _document->draw(); });
}

void RevelationTrackerWindow::raise() {
    if (!active()) return;
    for (const auto &button : _canvas->registrations()) _buttons.bringToFront(button->id());
    for (const auto &button : _document->registrations()) _buttons.bringToFront(button->id());
}
} // namespace HackerElite
