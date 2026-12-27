// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/hud_toolbar.h"
#include "app/game_entry.h"
#include "app/view_canvas.h"
#include <algorithm>
#include <array>
#include <map>
#include <utility>

namespace HackerElite {
namespace {
struct Destination {
    HudAction action;
    std::string_view name;
};
constexpr Destination destinations[]{
    {HudAction::None, "none"},
    {HudAction::Software, "software"}};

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
    std::unique_ptr<ViewCanvas> bar, analysis, lanView;
    bool lanRequested = false;
    struct PaneBinding {
        int index;
        bool requiresUpgrade;
    };
    std::map<std::string, PaneBinding, std::less<>> packPanes;
    std::optional<Request> request;
    std::optional<std::string> error;
    Request selected = HudAction::None;
    int height;
    std::uint32_t now;
    bool updated = false, failed = false;

    State(const ContentSet &content, ButtonManager &manager, MessageBox &dialogs, int screenHeight,
          std::uint32_t start, ScriptCancellation token)
        : form(content, operation, "", "HUD toolbar"), buttons(manager), messages(dialogs),
          cancellation(std::move(token)), height(screenHeight), now(start) {}

    bool stopped() const { return !bar || (cancellation && cancellation->load()); }

    std::string_view selection() const {
        if (const auto *pane = std::get_if<PackPane>(&selected)) return pane->target;
        return name(std::get<HudAction>(selected));
    }

    int selectionIndex(const Request &pane) const {
        if (const auto *pack = std::get_if<PackPane>(&pane)) {
            const auto found = packPanes.find(pack->target);
            if (found == packPanes.end())
                throw std::runtime_error("Selected pack pane is absent from the toolbar");
            if (!available(found->second))
                throw std::runtime_error("This toolbar form requires the purchased HUD upgrade");
            return found->second.index;
        }
        const auto action = std::get<HudAction>(pane);
        if (name(action) == "software") throw std::invalid_argument("Invalid toolbar selection");
        return static_cast<int>(action);
    }

    int registerPackPane(const std::string &target, bool requiresUpgrade) {
        if (!form.content.desktopForm(target))
            throw std::runtime_error("Toolbar selection requires a registered form");
        if (!form.content.canReferenceDesktopForm(form.target, target))
            throw std::runtime_error("Toolbar form requires a declared dependency on its pack");
        const auto index = static_cast<int>(std::size(destinations) + packPanes.size());
        auto &binding = packPanes.try_emplace(target, PaneBinding{index, requiresUpgrade}).first->second;
        if (!requiresUpgrade) binding.requiresUpgrade = false;
        return binding.index;
    }

    bool available(const PaneBinding &binding) const {
        return !binding.requiresUpgrade || installed(HudUpgrade::ConnectionAnalysis);
    }

    bool requiresAnalysis(const Request &pane) const {
        const auto *pack = std::get_if<PackPane>(&pane);
        return pack && packPanes.at(pack->target).requiresUpgrade;
    }

    const auto &upgradeView(HudUpgrade upgrade) const {
        return upgrade == HudUpgrade::ConnectionAnalysis ? analysis : lanView;
    }
    bool installed(HudUpgrade upgrade) const {
        const auto &view = upgradeView(upgrade);
        return view && !view->registrations().empty() && buttons.contains(view->registrations().front());
    }

    using Controls = std::span<const std::shared_ptr<Button>>;
    std::array<Controls, 3> attachedParts() const {
        if (stopped()) return {};
        return {bar->registrations(),
                installed(HudUpgrade::ConnectionAnalysis) ? Controls(analysis->registrations()) : Controls{},
                installed(HudUpgrade::LanView) ? Controls(lanView->registrations()) : Controls{}};
    }

    std::unique_ptr<ViewCanvas> compose(SDL_Renderer &renderer, ViewSource source, const std::string &part) {
        using enum ScriptKind;
        auto view = std::make_unique<ViewCanvas>(renderer, std::move(source), buttons, messages,
            form.target, now, [weak = weak_from_this()](const auto &button, std::string action) {
                button->on(PointerAction::Up, [weak, action = std::move(action)](Button &) {
                    if (auto state = weak.lock()) state->activate(action);
                });
            });
        auto host = view->bindings();
        const bool lan = part == "lan-view";
        std::erase_if(host, [lan](const auto &binding) {
            if (lan) return binding.name != "text";
            return binding.name != "image" && binding.name != "image_label" && binding.name != "slide";
        });
        if (!lan) host.push_back({"toggle_when", {String}, Nil, [&](auto a) -> ScriptValue {
            const auto &target = std::get<std::string>(a[0]);
            view->pressWhen(registerPackPane(target, part == "connection-analysis"), true);
            return {};
        }});
        const std::array<ScriptValue, 3> args{form.page, std::int64_t(height), part};
        if (form.content.invokeView(form.target, "compose", args, std::move(host)) != "form" ||
            (part == "base" && view->registrations().empty()) ||
            (part == "lan-view" && view->registrations().size() != 1))
            throw std::runtime_error("Incomplete HUD toolbar");
        return view;
    }

    Request resolve(std::string_view target) const {
        if (const auto found = packPanes.find(target); found != packPanes.end()) {
            if (!available(found->second))
                throw std::runtime_error("This toolbar form requires the purchased HUD upgrade");
            return PackPane{std::string(target)};
        }
        return destination(target);
    }

    void activate(const std::string &action) {
        if (stopped() || failed || request || lanRequested || messages.visible()) return;
        try {
            const std::string current(selection());
            const auto command = form.dispatch({"action", action}, installed(HudUpgrade::ConnectionAnalysis), false,
                                               current, installed(HudUpgrade::LanView)).command;
            if (!command || stopped()) return;
            if (command->name == "toggle-lan" && command->argument.empty() && installed(HudUpgrade::LanView)) {
                lanRequested = true;
                return;
            }
            if (command->name != "navigate") throw std::runtime_error("Invalid toolbar command");
            request = resolve(command->argument);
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
    : HudToolbar(renderer, ViewSource(shared, *shared.content), buttons, messages, height, now,
                 std::move(cancellation)) {
    removeUpgrade(HudUpgrade::ConnectionAnalysis);
    removeUpgrade(HudUpgrade::LanView);
}

HudToolbar::HudToolbar(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                       MessageBox &messages, int height, std::uint32_t now, ScriptCancellation cancellation)
    : _state(std::make_shared<State>(source.content, buttons, messages, height, now, std::move(cancellation))) {
    _state->bar = _state->compose(renderer, source, "base");
    _state->analysis = _state->compose(renderer, source, "connection-analysis");
    _state->lanView = _state->compose(renderer, source, "lan-view");
    if (_state->stopped()) throw std::runtime_error("Toolbar preparation cancelled");
}

std::vector<std::shared_ptr<Button>> HudToolbar::registrations() const {
    std::vector<std::shared_ptr<Button>> controls;
    for (const auto part : _state->attachedParts())
        controls.insert(controls.end(), part.begin(), part.end());
    return controls;
}

void HudToolbar::reload(SDL_Renderer &renderer, ViewSource source, std::uint32_t now, bool analysisOwned,
                        bool lanOwned, bool lanHighlighted) {
    auto &state = *_state;
    if (state.stopped() || state.request || state.lanRequested)
        throw std::runtime_error("Toolbar cannot reload with an inactive view or pending action");
    using Replacement = ButtonManager::Replacement;
    const auto previous = state.attachedParts();
    Replacement replacement(state.buttons, registrations());
    HudToolbar next(renderer, std::move(source), state.buttons, state.messages, state.height, now, state.cancellation);
    if (!analysisOwned) next.removeUpgrade(HudUpgrade::ConnectionAnalysis);
    if (!lanOwned) next.removeUpgrade(HudUpgrade::LanView);
    next.setSelection(state.selected);
    next.update(now, false);
    next.draw();
    next.drawLanView(lanHighlighted);

    const auto prepared = next._state->attachedParts();
    std::array<Replacement::Layer, 3> layers;
    for (std::size_t i = 0; i < layers.size(); ++i)
        layers[i] = {previous[i].empty() ? nullptr : previous[i].front(), prepared[i]};
    replacement.placeLayers(layers);
    _state.swap(next._state);
    replacement.commit(Replacement::Interaction::Retain);
}

HudToolbar::~HudToolbar() { cancel(); }
void HudToolbar::cancel() {
    _state->request.reset();
    _state->lanRequested = false;
    _state->analysis.reset();
    _state->lanView.reset();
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
    if (state.installed(HudUpgrade::ConnectionAnalysis)) state.analysis->update(now, animations);
}
void HudToolbar::rebaseClock(std::uint32_t now) noexcept {
    if (_state->stopped() || _state->updated) return;
    _state->now = now;
    _state->bar->restartSlides(now);
    if (_state->installed(HudUpgrade::ConnectionAnalysis)) _state->analysis->restartSlides(now);
}
HudToolbar::Request HudToolbar::resolve(std::string_view target) const { return _state->resolve(target); }
bool HudToolbar::bindsForm(std::string_view target) const {
    const auto found = _state->packPanes.find(target);
    return found != _state->packPanes.end() && _state->available(found->second);
}
std::string_view HudToolbar::selection() const { return _state->selection(); }

void HudToolbar::setSelection(Request pane) {
    const auto index = _state->selectionIndex(pane);
    if (_state->stopped()) return;
    _state->selected = std::move(pane);
    _state->bar->select(index);
    _state->analysis->select(index);
}
void HudToolbar::installUpgrade(HudUpgrade upgrade, std::uint32_t now) {
    auto &state = *_state;
    if (state.stopped() || state.installed(upgrade)) return;
    const auto &view = state.upgradeView(upgrade);
    ButtonManager::Replacement attachment(state.buttons, {});
    attachment.attach(view->registrations());
    view->restartSlides(now);
    state.now = now;
    attachment.commit(ButtonManager::Replacement::Interaction::Retain);
}
bool HudToolbar::removeUpgrade(HudUpgrade upgrade) {
    auto &state = *_state;
    const auto &view = state.upgradeView(upgrade);
    if (!view) return false;
    for (const auto &button : view->registrations()) state.buttons.remove(button);
    if (upgrade == HudUpgrade::LanView) {
        state.lanRequested = false;
        return false;
    }
    if (state.request && state.requiresAnalysis(*state.request)) state.request.reset();
    if (!state.requiresAnalysis(state.selected)) return false;
    setSelection(HudAction::None);
    return true;
}
bool HudToolbar::takeLanViewRequest() {
    return std::exchange(_state->lanRequested, false) && !_state->stopped();
}
bool HudToolbar::animating() const {
    return !_state->stopped() && (_state->bar->animating(_state->now) ||
           (_state->installed(HudUpgrade::ConnectionAnalysis) && _state->analysis->animating(_state->now)));
}
std::optional<HudToolbar::Request> HudToolbar::takeRequest() {
    auto request = std::exchange(_state->request, {});
    return _state->stopped() ? std::nullopt : request;
}
std::optional<std::string> HudToolbar::takeError() { return std::exchange(_state->error, {}); }
void HudToolbar::draw() {
    if (_state->stopped()) return;
    _state->bar->draw();
    if (_state->installed(HudUpgrade::ConnectionAnalysis)) _state->analysis->draw();
}
void HudToolbar::drawLanView(bool highlighted) {
    if (!_state->stopped() && _state->installed(HudUpgrade::LanView))
        _state->lanView->draw(false, {}, highlighted);
}
} // namespace HackerElite
