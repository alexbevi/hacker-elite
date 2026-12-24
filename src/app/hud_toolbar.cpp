// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/hud_toolbar.h"
#include "app/game_entry.h"
#include "app/view_canvas.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
struct Destination {
    HudAction action;
    std::string_view name;
};
constexpr Destination destinations[]{
    {HudAction::None, "none"}, {HudAction::Hardware, "hardware"}, {HudAction::Memory, "memory"},
    {HudAction::Status, "status"}, {HudAction::Finance, "finance"}, {HudAction::SendMail, "send-mail"},
    {HudAction::Software, "software"}, {HudAction::ConnectionAnalysis, "connection-analysis"}};

} // namespace

HudAction HudToolbar::destination(std::string_view name) {
    const auto it = std::ranges::find(destinations, name, &Destination::name);
    if (it == std::end(destinations)) throw std::runtime_error("Unknown toolbar destination");
    return it->action;
}
std::string_view HudToolbar::name(HudAction action) {
    const auto it = std::ranges::find(destinations, action, &Destination::action);
    if (it == std::end(destinations)) throw std::invalid_argument("Invalid toolbar destination");
    return it->name;
}

struct HudToolbar::State : std::enable_shared_from_this<State> {
    GameEntry::Form form;
    ButtonManager &buttons;
    MessageBox &messages;
    ScriptCancellation cancellation;
    std::unique_ptr<ViewCanvas> bar, analysis;
    std::optional<HudAction> request;
    std::optional<std::string> error;
    Destination selected = destinations[0];
    std::uint32_t now;
    bool updated = false, failed = false;

    State(const CatalogLoginData &shared, ButtonManager &manager, MessageBox &dialogs,
          std::uint32_t start, ScriptCancellation token)
        : form(*shared.content, "hud.toolbar", "", "HUD toolbar"), buttons(manager), messages(dialogs),
          cancellation(std::move(token)), now(start) {}

    bool stopped() const { return !bar || (cancellation && cancellation->load()); }

    bool installed() const {
        return analysis && !analysis->registrations().empty() && buttons.contains(analysis->registrations().front());
    }

    std::unique_ptr<ViewCanvas> compose(SDL_Renderer &renderer, const CatalogLoginData &shared, int height,
                                        bool upgrade) {
        using enum ScriptKind;
        auto view = std::make_unique<ViewCanvas>(renderer, ViewSource(shared, form.content), buttons, messages,
            form.target, now, [weak = weak_from_this()](const auto &button, std::string action) {
                button->on(PointerAction::Up, [weak, action = std::move(action)](Button &) {
                    if (auto state = weak.lock()) state->activate(action);
                });
            });
        auto host = view->bindings();
        std::erase_if(host, [](const auto &binding) {
            return binding.name != "image" && binding.name != "image_label" && binding.name != "slide";
        });
        host.push_back({"toggle_when", {String}, Nil, [&](auto a) -> ScriptValue {
            const auto pane = destination(std::get<std::string>(a[0]));
            if (pane == HudAction::Software || pane == HudAction::None)
                throw std::runtime_error("Selection requires a local pane");
            view->pressWhen(static_cast<int>(pane), true);
            return {};
        }});
        const std::array<ScriptValue, 3> args{form.page, std::int64_t(height), upgrade};
        if (form.content.invokeView(form.target, "compose", args, std::move(host)) != "form" ||
            (!upgrade && view->registrations().empty()))
            throw std::runtime_error("Incomplete HUD toolbar");
        return view;
    }

    void activate(const std::string &action) {
        if (stopped() || failed || request || messages.visible()) return;
        try {
            const std::string current(selected.name);
            const auto command = form.dispatch({"action", action}, installed(), false, current).command;
            if (!command || stopped()) return;
            if (command->name != "navigate") throw std::runtime_error("Invalid toolbar command");
            const auto pane = destination(command->argument);
            if (pane == HudAction::ConnectionAnalysis && !installed())
                throw std::runtime_error("Connection Analysis is unavailable");
            request = pane;
        } catch (const std::exception &failure) {
            if (stopped()) return;
            failed = true;
            error = failure.what();
            bar->showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", now);
        }
    }
};

HudToolbar::HudToolbar(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                       MessageBox &messages, int height, std::uint32_t now, ScriptCancellation cancellation)
    : _state(std::make_shared<State>(shared, buttons, messages, now, std::move(cancellation))) {
    _state->bar = _state->compose(renderer, shared, height, false);
    _state->analysis = _state->compose(renderer, shared, height, true);
    if (_state->stopped()) throw std::runtime_error("Toolbar preparation cancelled");
    removeConnectionAnalysis();
}

HudToolbar::~HudToolbar() { cancel(); }
void HudToolbar::cancel() {
    _state->request.reset();
    _state->analysis.reset();
    _state->bar.reset();
}
void HudToolbar::event(SDL_Renderer &renderer, const SDL_Event &event) {
    if (!_state->stopped()) _state->buttons.event(renderer, event);
}
void HudToolbar::update(std::uint32_t now, bool animations) {
    auto &state = *_state;
    if (state.stopped()) return;
    state.updated = true;
    state.now = now;
    state.bar->update(now, animations);
    if (state.installed()) state.analysis->update(now, animations);
}
void HudToolbar::rebaseClock(std::uint32_t now) noexcept {
    if (_state->stopped() || _state->updated) return;
    _state->now = now;
    _state->bar->restartSlides(now);
    if (_state->installed()) _state->analysis->restartSlides(now);
}
std::string_view HudToolbar::selection() const { return _state->selected.name; }

void HudToolbar::setSelection(HudAction action) {
    if (action == HudAction::Software) throw std::invalid_argument("Invalid toolbar selection");
    if (_state->stopped()) return;
    _state->selected = {action, name(action)};
    _state->bar->select(static_cast<int>(action));
    _state->analysis->select(static_cast<int>(action));
}
void HudToolbar::installConnectionAnalysis(std::uint32_t now) {
    auto &state = *_state;
    if (state.stopped() || state.installed()) return;
    ButtonManager::Replacement attachment(state.buttons, {});
    attachment.attach(state.analysis->registrations());
    state.analysis->restartSlides(now);
    state.now = now;
    attachment.commit(ButtonManager::Replacement::Interaction::Retain);
}
void HudToolbar::removeConnectionAnalysis() {
    auto &state = *_state;
    if (!state.analysis) return;
    for (const auto &button : state.analysis->registrations()) state.buttons.remove(button);
    if (state.request == HudAction::ConnectionAnalysis) state.request.reset();
    if (state.selected.action == HudAction::ConnectionAnalysis) setSelection(HudAction::None);
}
bool HudToolbar::animating() const {
    return !_state->stopped() && (_state->bar->animating(_state->now) ||
           (_state->installed() && _state->analysis->animating(_state->now)));
}
std::optional<HudAction> HudToolbar::takeRequest() {
    auto request = std::exchange(_state->request, {});
    return _state->stopped() ? std::nullopt : request;
}
std::optional<std::string> HudToolbar::takeError() { return std::exchange(_state->error, {}); }
void HudToolbar::draw() {
    if (_state->stopped()) return;
    _state->bar->draw();
    if (_state->installed()) _state->analysis->draw();
}
} // namespace HackerElite
