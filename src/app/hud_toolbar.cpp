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
enum class HudUpgrade { ConnectionAnalysis, LanView };

struct UpgradePart {
    HudUpgrade upgrade;
    std::string_view name;
};
constexpr std::array upgradeParts{
    UpgradePart{HudUpgrade::ConnectionAnalysis, "connection-analysis"},
    UpgradePart{HudUpgrade::LanView, "lan-view"},
};

std::string selectUpgradeId(const ContentSet &content, std::string_view target, const char *invalid) {
    const auto rule = content.activateView(target);
    auto result = rule->invoke("select");
    auto *id = std::get_if<std::string>(&result);
    if (!id || id->empty() || id->size() > 127 || id->find('\0') != id->npos)
        throw std::runtime_error(invalid);
    return std::move(*id);
}

std::array<bool, 2> selectUpgradeParts(const ContentSet &content, std::span<const std::string> owned,
                                       const std::string &analysisUpgrade, const std::string &lanUpgrade) {
    using enum ScriptKind;
    std::array<bool, 2> selected{};
    const auto owns = [&](const std::string &id) { return std::ranges::find(owned, id) != owned.end(); };
    const auto result = content.invokeView("hacker-elite:hud-toolbar-upgrades", "handle", {}, {
        {"analysis_upgrade", {}, String, [&](auto) { return analysisUpgrade; }},
        {"lan_upgrade", {}, String, [&](auto) { return lanUpgrade; }},
        {"owns_upgrade", {String}, Boolean, [&](auto args) { return owns(std::get<std::string>(args[0])); }},
        {"show_part", {String, String}, Nil, [&](auto args) -> ScriptValue {
            const auto part = std::ranges::find(upgradeParts, std::get<std::string>(args[0]), &UpgradePart::name);
            if (part == upgradeParts.end() || !owns(std::get<std::string>(args[1])))
                throw std::runtime_error("Unavailable toolbar upgrade part");
            if (std::exchange(selected[part - upgradeParts.begin()], true))
                throw std::runtime_error("Duplicate toolbar upgrade part");
            return {};
        }},
    });
    if (result != "selected") throw std::runtime_error("Invalid toolbar upgrade selection");
    return selected;
}
} // namespace

struct HudToolbar::State : std::enable_shared_from_this<State> {
    SDL_Renderer &renderer;
    ViewSource source;
    GameEntry::Form form;
    ButtonManager &buttons;
    MessageBox &messages;
    ScriptCancellation cancellation;
    const std::string analysisUpgrade;
    const std::string lanUpgrade;
    std::unique_ptr<ViewCanvas> bar, analysis, lanView;
    bool lanRequested = false;
    struct PaneBinding {
        int index;
        bool inBase = false;
        bool selectsInBase = false;
        bool selectsWithUpgrade = false;
    };
    using FormBindings = std::map<std::string, PaneBinding, std::less<>>;
    FormBindings boundForms;
    std::optional<Request> request;
    std::optional<std::string> error;
    Request selected = ClosePane{};
    int height;
    std::uint32_t now;
    bool updated = false, failed = false;

    State(SDL_Renderer &target, ViewSource viewSource, ButtonManager &manager, MessageBox &dialogs, int screenHeight,
          std::uint32_t start, ScriptCancellation token)
        : renderer(target), source(std::move(viewSource)), form(source.content, operation, "", "HUD toolbar"),
          buttons(manager), messages(dialogs), cancellation(std::move(token)),
          analysisUpgrade(selectUpgradeId(source.content, "hacker-elite:hud-analysis-upgrade",
                                          "Invalid Connection Analysis upgrade ID")),
          lanUpgrade(selectUpgradeId(source.content, "hacker-elite:hud-lan-upgrade", "Invalid LAN View upgrade ID")),
          height(screenHeight), now(start) {}

    bool stopped() const { return !bar || (cancellation && cancellation->load()); }

    std::string_view selection() const {
        if (const auto *pane = std::get_if<PackPane>(&selected)) return pane->target;
        return "none";
    }

    static std::optional<int> selectionIndex(const Request &pane, const FormBindings &forms, bool analysisAttached) {
        const auto *pack = std::get_if<PackPane>(&pane);
        if (!pack) return 0;
        const auto found = forms.find(pack->target);
        if (found == forms.end() || !selectable(found->second, analysisAttached)) return {};
        return found->second.index;
    }

    [[noreturn]] static void rejectSelection(const Request &pane, const FormBindings &forms) {
        if (!forms.contains(std::get<PackPane>(pane).target))
            throw std::runtime_error("Selected pack pane is absent from the toolbar");
        throw std::runtime_error("Selected form has no available toolbar selection binding");
    }

    int registerForm(FormBindings &forms, const std::string &target, bool requiresUpgrade, bool selectable) const {
        if (!form.content.desktopForm(target))
            throw std::runtime_error("Toolbar selection requires a registered form");
        if (!form.content.canReferenceDesktopForm(form.target, target))
            throw std::runtime_error("Toolbar form requires a declared dependency on its pack");
        const auto index = static_cast<int>(forms.size() + 1);
        auto &binding = forms.try_emplace(target, PaneBinding{index}).first->second;
        if (requiresUpgrade) {
            binding.selectsWithUpgrade |= selectable;
        } else {
            binding.inBase = true;
            binding.selectsInBase |= selectable;
        }
        return binding.index;
    }

    bool available(const PaneBinding &binding) const {
        return binding.inBase || installed(HudUpgrade::ConnectionAnalysis);
    }

    static bool selectable(const PaneBinding &binding, bool analysisAttached) {
        return binding.selectsInBase || (binding.selectsWithUpgrade && analysisAttached);
    }

    auto &upgradeView(HudUpgrade upgrade) {
        return upgrade == HudUpgrade::ConnectionAnalysis ? analysis : lanView;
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

    std::unique_ptr<ViewCanvas> compose(const std::string &part, FormBindings &forms) {
        using enum ScriptKind;
        auto view = std::make_unique<ViewCanvas>(renderer, source, buttons, messages,
            form.target, now, [weak = weak_from_this()](const auto &button, std::string action) {
                button->on(PointerAction::Up, [weak, action = std::move(action)](Button &control) {
                    if (auto state = weak.lock(); state && state->buttons.get(control.id()).get() == &control)
                        state->activate(action);
                });
            });
        auto host = view->bindings();
        const bool lan = part == "lan-view";
        std::erase_if(host, [lan](const auto &binding) {
            if (lan) return binding.name != "text";
            return binding.name != "image" && binding.name != "image_label" && binding.name != "slide";
        });
        if (!lan) {
            const bool requiresUpgrade = part == "connection-analysis";
            host.push_back({"toggle_when", {String}, Nil, [&, requiresUpgrade](auto a) -> ScriptValue {
                const auto &target = std::get<std::string>(a[0]);
                view->pressWhen(registerForm(forms, target, requiresUpgrade, true), true);
                return {};
            }});
            host.push_back({"bind_form", {String}, Nil, [&, requiresUpgrade](auto a) -> ScriptValue {
                registerForm(forms, std::get<std::string>(a[0]), requiresUpgrade, false);
                return {};
            }});
        }
        const std::array<ScriptValue, 3> args{form.page, std::int64_t(height), part};
        if (form.content.invokeView(form.target, "compose", args, std::move(host)) != "form" ||
            (part == "base" && view->registrations().empty()) ||
            (part == "lan-view" && view->registrations().size() != 1))
            throw std::runtime_error("Incomplete HUD toolbar");
        return view;
    }

    Request resolve(std::string_view target) const {
        if (const auto found = boundForms.find(target); found != boundForms.end()) {
            if (!available(found->second))
                throw std::runtime_error("This toolbar form requires the purchased HUD upgrade");
            return PackPane{std::string(target)};
        }
        if (target == "none") return ClosePane{};
        throw std::runtime_error("Unknown toolbar destination");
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
                 std::move(cancellation)) {}

HudToolbar::HudToolbar(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                       MessageBox &messages, int height, std::uint32_t now, ScriptCancellation cancellation)
    : _state(std::make_shared<State>(renderer, std::move(source), buttons, messages, height, now, std::move(cancellation))) {
    _state->bar = _state->compose("base", _state->boundForms);
    if (_state->stopped()) throw std::runtime_error("Toolbar preparation cancelled");
}

std::vector<std::shared_ptr<Button>> HudToolbar::registrations() const {
    std::vector<std::shared_ptr<Button>> controls;
    for (const auto part : _state->attachedParts())
        controls.insert(controls.end(), part.begin(), part.end());
    return controls;
}

void HudToolbar::reload(SDL_Renderer &renderer, ViewSource source, std::uint32_t now,
                        std::span<const std::string> owned, bool lanHighlighted) {
    auto &state = *_state;
    if (state.stopped() || state.request || state.lanRequested)
        throw std::runtime_error("Toolbar cannot reload with an inactive view or pending action");
    using Replacement = ButtonManager::Replacement;
    const auto previous = state.attachedParts();
    Replacement replacement(state.buttons, registrations());
    HudToolbar next(renderer, std::move(source), state.buttons, state.messages, state.height, now, state.cancellation);
    next.configureParts(selectUpgradeParts(next._state->source.content, owned, next._state->analysisUpgrade,
                                           next._state->lanUpgrade),
                        now, {}, Replacement::Interaction::Defer);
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
    const auto found = _state->boundForms.find(target);
    return found != _state->boundForms.end() &&
           State::selectable(found->second, _state->installed(HudUpgrade::ConnectionAnalysis));
}
std::string_view HudToolbar::selection() const { return _state->selection(); }

void HudToolbar::setSelection(Request pane) {
    const auto index = _state->selectionIndex(pane, _state->boundForms, _state->installed(HudUpgrade::ConnectionAnalysis));
    if (!index) State::rejectSelection(pane, _state->boundForms);
    if (_state->stopped()) return;
    _state->selected = std::move(pane);
    _state->bar->select(*index);
    if (_state->analysis) _state->analysis->select(*index);
}
bool HudToolbar::configureUpgrades(std::span<const std::string> owned, std::uint32_t now,
                                  const std::function<void()> &publish, SelectionLoss loss) {
    return configureParts(selectUpgradeParts(_state->source.content, owned, _state->analysisUpgrade, _state->lanUpgrade),
                          now, publish,
                          ButtonManager::Replacement::Interaction::Retain, loss);
}

bool HudToolbar::ownsConnectionAnalysis(std::span<const std::string> upgrades) const {
    return std::ranges::find(upgrades, _state->analysisUpgrade) != upgrades.end();
}

bool HudToolbar::ownsLanView(std::span<const std::string> upgrades) const {
    return std::ranges::find(upgrades, _state->lanUpgrade) != upgrades.end();
}

bool HudToolbar::configureParts(std::array<bool, 2> parts, std::uint32_t now, const std::function<void()> &publish,
                               ButtonManager::Replacement::Interaction interaction, SelectionLoss loss) {
    auto &state = *_state;
    if (state.stopped()) throw std::runtime_error("Cannot configure an inactive toolbar");
    const std::array installed{state.installed(upgradeParts[0].upgrade), state.installed(upgradeParts[1].upgrade)};
    if (parts == installed) {
        if (publish) publish();
        return false;
    }

    std::vector<std::shared_ptr<Button>> removed;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (installed[i] && !parts[i]) {
            const auto &controls = state.upgradeView(upgradeParts[i].upgrade)->registrations();
            removed.insert(removed.end(), controls.begin(), controls.end());
        }
    }
    ButtonManager::Replacement replacement(state.buttons, removed);
    auto forms = state.boundForms;
    std::array<std::unique_ptr<ViewCanvas>, 2> prepared;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (!parts[i] || installed[i]) continue;
        prepared[i] = state.compose(std::string(upgradeParts[i].name), forms);
    }
    const auto selected = State::selectionIndex(state.selected, forms, parts[0]);
    if (!selected && loss == SelectionLoss::Reject)
        State::rejectSelection(state.selected, forms);
    if (publish) publish();

    state.boundForms.swap(forms);
    if (!selected) {
        state.selected = ClosePane{};
        state.request.reset();
    }
    for (std::size_t i = 0; i < parts.size(); ++i) {
        auto &view = state.upgradeView(upgradeParts[i].upgrade);
        if (!parts[i]) view.reset();
        if (prepared[i]) {
            view.swap(prepared[i]);
            view->restartSlides(now);
        }
    }
    if (!parts[1]) state.lanRequested = false;
    if (state.request) {
        const auto *requested = std::get_if<PackPane>(&*state.request);
        if (requested && !state.available(state.boundForms.at(requested->target)))
            state.request.reset();
    }
    state.now = now;
    state.bar->select(selected.value_or(0));
    if (state.analysis) state.analysis->select(selected.value_or(0));
    replacement.commit(interaction);
    return !selected;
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
