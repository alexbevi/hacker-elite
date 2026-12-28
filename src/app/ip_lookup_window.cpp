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
    struct Presentation {
        std::shared_ptr<const ContentSet> accepted;
        std::shared_ptr<std::optional<std::string>> action = std::make_shared<std::optional<std::string>>();
        std::unique_ptr<ViewCanvas> canvas;
        std::shared_ptr<Button> field;
        std::unique_ptr<LoginInput> input;
        std::string viewState, prompt, missing;
        int revealRate = 0;
    };
    SDL_Renderer &renderer;
    ViewSource source;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    TaskHandle handle;
    std::uint64_t revision;
    std::uint32_t now;
    bool probe, alive = true;
    std::string target;
    std::unique_ptr<Presentation> view;
    std::function<void(const SessionState &, const std::function<void()> &)> publish;
    TaskWindowActionHandler routeAction;

    State(SDL_Renderer &r, ViewSource shared, ButtonManager &manager, MessageBox &m, GameSession &game,
          TaskHandle task, std::uint32_t time, std::string layout, decltype(publish) operation, TaskWindowActionHandler route)
        : renderer(r), source(std::move(shared)), buttons(manager), messages(m), session(game), handle(task),
          revision(game.revision()), now(time), probe(game.ipProbe(task)), target(std::move(layout)),
          publish(std::move(operation)), routeAction(std::move(route)) {}
    ~State() { retire(); }
    void retire() noexcept {
        alive = false;
        view.reset();
    }
    const ContentSet &content(const Presentation &page) const {
        return page.accepted ? *page.accepted : source.content;
    }
    std::unique_ptr<Presentation> compose(std::shared_ptr<const ContentSet> accepted, std::uint32_t time);
    bool active() const noexcept override {
        return alive && view && session.revision() == revision && session.ipLookup(handle) &&
               std::ranges::all_of(view->canvas->registrations(), [&](const auto &button) { return buttons.contains(button); });
    }
    std::string text() const override {
        if (!active()) throw std::runtime_error("IP Lookup view is inactive");
        return view->field->caption;
    }
    std::unique_ptr<IpLookupPresentationCommit> prepare(const IpLookupChange &change) override {
        if (!active()) throw std::runtime_error("IP Lookup view is inactive");
        if (change.caption == IpLookupCaption::Preserve) return std::make_unique<Commit>();
        if (change.caption == IpLookupCaption::Host && !change.name)
            throw std::logic_error("IP Lookup result lacks a name");
        auto value = change.caption == IpLookupCaption::Enter ? view->prompt : view->missing;
        if (change.caption == IpLookupCaption::Host)
            value = formatSessionText(content(*view), source.locale, *change.name);
        TextBuffer text(source.data, value);
        const auto rate = static_cast<std::size_t>(view->revealRate);
        if (text.graphemes() > std::size_t(INT32_MAX) / rate)
            throw std::runtime_error("IP Lookup caption is too long");
        const auto duration = static_cast<std::uint32_t>(text.graphemes() * rate);
        const std::array edits{InputFieldReplacement{view->field->id(), value}};
        return std::make_unique<Commit>(view->input->prepareReplacements(
            edits, InputFieldReveal{view->field->id(), value, duration, now}));
    }
    void publishWorld(const SessionState &preview, const std::function<void()> &operation) override {
        if (!active() || !publish) throw std::runtime_error("IP Lookup publication is unavailable");
        publish(preview, operation);
    }
    void dispatch(const std::string &requested, bool blocked) {
        const std::array<ScriptValue, 4> args{view->viewState, requested, probe, blocked};
        auto next = handleView(content(*view), target, args);
        if (next.command) {
            const auto &[name, argument] = *next.command;
            if (!argument.empty()) throw std::runtime_error("Unexpected IP Lookup command argument");
            if (name == "go") session.goIpLookup(handle, now);
            else if (name == "focus") buttons.highlight(view->field);
            else if (name == "close") {
                routeAction(content(*view), TaskWindowAction::Close);
                if (!active()) {
                    retire();
                    return;
                }
            } else throw std::runtime_error("Unknown IP Lookup command");
        }
        if (!next.state.empty()) view->viewState = std::move(next.state);
    }
};

std::unique_ptr<IpLookupWindow::State::Presentation> IpLookupWindow::State::compose(
        std::shared_ptr<const ContentSet> accepted, std::uint32_t time) {
    using enum ScriptKind;
    using namespace ViewArguments;
    auto next = std::make_unique<Presentation>();
    next->accepted = std::move(accepted);
    const auto &selection = content(*next);
    if (view) {
        next->viewState = view->viewState;
    } else {
        const std::array<ScriptValue, 1> opening{probe};
        next->viewState = selection.invokeView(target, "open", opening, {});
    }
    next->canvas = std::make_unique<ViewCanvas>(renderer,
        ViewSource(source.data, selection, source.assets, source.resources, source.locale, source.localized),
        buttons, messages, target, time,
        [weak = std::weak_ptr(next->action)](const auto &button, std::string action) {
            button->on(PointerAction::Up, [weak, action = std::move(action)](Button &) {
                if (auto request = weak.lock()) *request = action;
            });
        });
    auto hosts = next->canvas->bindings();
    std::string inputId;
    hosts.push_back({"input", {String, String, String, Integer}, Nil, [&](auto args) -> ScriptValue {
        if (!inputId.empty() || string(args[0]).empty())
            throw std::runtime_error("Expected one IP Lookup input");
        const auto caption = [&](std::size_t index) {
            return selection.viewText(target, source.locale, string(args[index])).message.text;
        };
        inputId = string(args[0]);
        next->prompt = caption(1);
        next->missing = caption(2);
        next->revealRate = number(args[3], 1, 1000);
        return {};
    }});
    const std::array<ScriptValue, 3> args{next->viewState, std::to_string(handle.instance), probe};
    if (selection.invokeView(target, "compose", args, std::move(hosts)) != "window" ||
        !next->canvas->inputRegion(inputId))
        throw std::runtime_error("Incomplete IP Lookup layout");
    next->field = buttons.get(inputId);
    next->field->caption = view ? view->field->caption : next->prompt;
    buttons.makeEditable(inputId);
    next->input = std::make_unique<LoginInput>(*SDL_GetRenderWindow(&renderer), renderer, source.data, source.assets.fonts,
        buttons, messages, selection.catalogs(), source.assets.theme, source.locale,
        !source.localized && source.locale == "en",
        InputConfiguration{{{inputId, InputFieldStyle::OverlayText}}, {}, InputReturnAction::Newline});
    return next;
}

IpLookupWindow::IpLookupWindow(
    SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages, GameSession &session,
    TaskHandle task, std::uint32_t now, std::string target,
    std::function<void(const SessionState &, const std::function<void()> &)> publishWorld, TaskWindowActionHandler routeAction,
    std::shared_ptr<const ContentSet> accepted)
    : _state(std::make_shared<State>(renderer, std::move(source), buttons, messages, session, task, now,
                                     std::move(target), std::move(publishWorld), std::move(routeAction))) {
    if (!session.ipLookup(task)) throw std::runtime_error("IP Lookup task is unavailable");
    ButtonManager::Replacement replacement(buttons, {});
    _state->view = _state->compose(std::move(accepted), now);
    session.attachIpLookup(task, _state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

IpLookupWindow::~IpLookupWindow() { _state->retire(); }
TaskHandle IpLookupWindow::task() const { return _state->handle; }
bool IpLookupWindow::active() const { return _state->active(); }
bool IpLookupWindow::animating() const { return active() && (_state->view->input->animating() || _state->view->canvas->animating(_state->now)); }

std::string_view IpLookupWindow::layoutView() const { return _state->target; }
bool IpLookupWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    if (!button || !active()) return false;
    const auto &controls = _state->view->canvas->registrations();
    return std::ranges::find(controls, button) != controls.end();
}
void IpLookupWindow::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.active() || *s.view->action || s.view->input->composing())
        throw std::runtime_error("IP Lookup reload is busy or inactive");

    const auto focused = s.buttons.highlighted() == s.view->field;
    auto reveal = s.view->input->committedReveal(s.view->field->id());
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, s.view->canvas->registrations());
    auto next = s.compose(std::move(content), now);
    if (reveal) {
        reveal->id = next->field->id();
        auto pending = next->input->prepareReplacements({}, std::move(reveal));
        pending->publish();
    }
    s.view = std::move(next);
    s.now = now;
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
    if (focused) s.buttons.highlight(s.view->field);
}

bool IpLookupWindow::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.active() || !s.session.state()->speed) return false;
    const bool windowEvent = event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST;
    if (s.messages.visible() && !windowEvent) return false;
    return s.view->input->event(event);
}

void IpLookupWindow::update(std::uint32_t now, bool blocked) {
    auto &s = *_state;
    if (!s.active()) return;
    s.now = now;
    if (auto action = std::exchange(*s.view->action, {})) s.dispatch(*action, blocked);
    if (!s.active()) return;
    s.view->canvas->update(now);
    s.view->input->updateCaptions(now, !blocked && s.session.state()->speed);
}

void IpLookupWindow::draw() {
    auto &s = *_state;
    if (s.active()) s.view->canvas->draw(false, [&] { s.view->input->draw(s.now / 1000); });
}

void IpLookupWindow::raise() {
    if (active())
        for (const auto &button : _state->view->canvas->registrations()) _state->buttons.bringToFront(button->id());
}
} // namespace HackerElite
