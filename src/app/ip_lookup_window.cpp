// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/ip_lookup_window.h"
#include "app/view_arguments.h"
#include "app/view_canvas.h"
#include "content/view_action.h"
#include "game/game_session.h"
#include "ui/login_input.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
struct Commit final : IpLookupPresentationCommit {
    std::unique_ptr<InputFieldPublication> field;
    explicit Commit(std::unique_ptr<InputFieldPublication> value = {}) : field(std::move(value)) {}
    bool current() const noexcept override { return !field || field->current(); }
    void publish() noexcept override { if (field) field->publish(); }
};
} // namespace
struct IpLookupWindow::State final : IpLookupPresentation {
    ViewSource source;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    std::uint64_t revision;
    std::uint32_t now;
    bool probe, alive = true;
    std::string target, viewState, prompt, missing;
    int revealRate = 0;
    std::optional<std::string> action;
    std::unique_ptr<ViewCanvas> canvas;
    std::shared_ptr<Button> field;
    std::unique_ptr<LoginInput> input;
    std::function<void(const SessionState &, const std::function<void()> &)> publish;
    TaskWindowActionHandler routeAction;

    State(ViewSource shared, ButtonManager &manager, GameSession &game, TaskHandle task, std::uint32_t time,
          std::string layout, decltype(publish) operation, TaskWindowActionHandler route)
        : source(std::move(shared)), buttons(manager), session(game), handle(task), revision(game.revision()),
          now(time), probe(game.ipProbe(task)), target(std::move(layout)), publish(std::move(operation)),
          routeAction(std::move(route)) {}
    ~State() { retire(); }
    void retire() noexcept {
        alive = false;
        input.reset();
        canvas.reset();
        field.reset();
    }
    bool active() const noexcept override {
        return alive && input && session.revision() == revision && session.ipLookup(handle) &&
               std::ranges::all_of(canvas->registrations(), [&](const auto &button) { return buttons.contains(button); });
    }
    std::string text() const override {
        if (!active()) throw std::runtime_error("IP Lookup view is inactive");
        return field->caption;
    }
    std::unique_ptr<IpLookupPresentationCommit> prepare(const IpLookupChange &change) override {
        if (!active()) throw std::runtime_error("IP Lookup view is inactive");
        if (change.caption == IpLookupCaption::Preserve) return std::make_unique<Commit>();
        if (change.caption == IpLookupCaption::Host && !change.name)
            throw std::logic_error("IP Lookup result lacks a name");
        auto value = change.caption == IpLookupCaption::Enter ? prompt : missing;
        if (change.caption == IpLookupCaption::Host)
            value = formatSessionText(source.content, source.locale, *change.name);
        TextBuffer text(source.data, value);
        const auto rate = static_cast<std::size_t>(revealRate);
        if (text.graphemes() > std::size_t(INT32_MAX) / rate)
            throw std::runtime_error("IP Lookup caption is too long");
        const auto duration = static_cast<std::uint32_t>(text.graphemes() * rate);
        const std::array edits{InputFieldReplacement{field->id(), value}};
        return std::make_unique<Commit>(input->prepareReplacements(
            edits, InputFieldReveal{field->id(), value, duration, now}));
    }
    void publishWorld(const SessionState &preview, const std::function<void()> &operation) override {
        if (!active() || !publish) throw std::runtime_error("IP Lookup publication is unavailable");
        publish(preview, operation);
    }
    void dispatch(const std::string &requested, bool blocked) {
        const std::array<ScriptValue, 4> args{viewState, requested, probe, blocked};
        auto next = handleView(source.content, target, args);
        if (next.command) {
            const auto &[name, argument] = *next.command;
            if (!argument.empty()) throw std::runtime_error("Unexpected IP Lookup command argument");
            if (name == "go") session.goIpLookup(handle, now);
            else if (name == "focus") buttons.highlight(field);
            else if (name == "close") {
                routeAction(source.content, TaskWindowAction::Close);
                if (!active()) retire();
            } else throw std::runtime_error("Unknown IP Lookup command");
        }
        if (!next.state.empty()) viewState = std::move(next.state);
    }
};

IpLookupWindow::IpLookupWindow(
    SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages, GameSession &session,
    TaskHandle task, std::uint32_t now, std::string target,
    std::function<void(const SessionState &, const std::function<void()> &)> publishWorld, TaskWindowActionHandler routeAction)
    : _state(std::make_shared<State>(std::move(source), buttons, session, task, now,
                                     std::move(target), std::move(publishWorld), std::move(routeAction))) {
    using enum ScriptKind;
    using namespace ViewArguments;
    auto &s = *_state;
    if (!session.ipLookup(task)) throw std::runtime_error("IP Lookup task is unavailable");
    ButtonManager::Replacement replacement(buttons, {});
    const std::array<ScriptValue, 1> opening{s.probe};
    s.viewState = s.source.content.invokeView(s.target, "open", opening, {});
    s.canvas = std::make_unique<ViewCanvas>(renderer, s.source, buttons, messages, s.target, now,
        [weak = std::weak_ptr(_state)](const auto &button, std::string action) {
            button->on(PointerAction::Up, [weak, action = std::move(action)](Button &) {
                if (auto state = weak.lock(); state && state->active()) state->action = action;
            });
        });
    auto hosts = s.canvas->bindings();
    std::string inputId;
    hosts.push_back({"input", {String, String, String, Integer}, Nil, [&](auto args) -> ScriptValue {
        if (!inputId.empty() || string(args[0]).empty())
            throw std::runtime_error("Expected one IP Lookup input");
        const auto caption = [&](std::size_t index) {
            return s.source.content.viewText(s.target, s.source.locale, string(args[index])).message.text;
        };
        inputId = string(args[0]);
        s.prompt = caption(1);
        s.missing = caption(2);
        s.revealRate = number(args[3], 1, 1000);
        return {};
    }});
    const std::array<ScriptValue, 3> args{s.viewState, std::to_string(task.instance), s.probe};
    if (s.source.content.invokeView(s.target, "compose", args, std::move(hosts)) != "window" ||
        !s.canvas->inputRegion(inputId))
        throw std::runtime_error("Incomplete IP Lookup layout");
    s.field = buttons.get(inputId);
    s.field->caption = s.prompt;
    buttons.makeEditable(inputId);
    const auto &assets = s.source.assets;
    s.input = std::make_unique<LoginInput>(*SDL_GetRenderWindow(&renderer), renderer, s.source.data, assets.fonts,
        buttons, messages, s.source.content.catalogs(), assets.theme, s.source.locale,
        !s.source.localized && s.source.locale == "en",
        InputConfiguration{{{inputId, InputFieldStyle::OverlayText}}, {}, InputReturnAction::Newline});
    session.attachIpLookup(task, _state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

IpLookupWindow::~IpLookupWindow() { _state->retire(); }
TaskHandle IpLookupWindow::task() const { return _state->handle; }
bool IpLookupWindow::active() const { return _state->active(); }
bool IpLookupWindow::animating() const { return active() && (_state->input->animating() || _state->canvas->animating(_state->now)); }

bool IpLookupWindow::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    return s.active() && s.session.state()->speed && s.input->event(event);
}

void IpLookupWindow::update(std::uint32_t now, bool blocked) {
    auto &s = *_state;
    if (!s.active()) return;
    s.now = now;
    if (auto action = std::exchange(s.action, {})) s.dispatch(*action, blocked);
    if (!s.active()) return;
    s.canvas->update(now);
    s.input->updateCaptions(now, !blocked && s.session.state()->speed);
}

void IpLookupWindow::draw() {
    auto &s = *_state;
    if (s.active()) s.canvas->draw(false, [&] { s.input->draw(s.now / 1000); });
}

void IpLookupWindow::raise() {
    if (active())
        for (const auto &button : _state->canvas->registrations()) _state->buttons.bringToFront(button->id());
}
} // namespace HackerElite
