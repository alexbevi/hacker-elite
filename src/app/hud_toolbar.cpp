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
constexpr std::string_view basePart = "base";
constexpr std::string_view analysisPart = "connection-analysis";
constexpr std::string_view lanPart = "lan-view";

std::string selectUpgradeId(const ContentSet &content, std::string_view target, const char *invalid) {
    const auto rule = content.activateView(target);
    auto result = rule->invoke("select");
    auto *id = std::get_if<std::string>(&result);
    if (!id || id->empty() || id->size() > 127 || id->find('\0') != id->npos)
        throw std::runtime_error(invalid);
    return std::move(*id);
}

std::vector<std::string> selectUpgradeParts(const ContentSet &content, std::span<const std::string> owned,
                                           const std::string &analysisUpgrade, const std::string &lanUpgrade) {
    using enum ScriptKind;
    std::vector<std::string> selected;
    const auto owns = [&](const std::string &id) { return std::ranges::find(owned, id) != owned.end(); };
    const auto result = content.invokeView("hacker-elite:hud-toolbar-upgrades", "handle", {}, {
        {"analysis_upgrade", {}, String, [&](auto) { return analysisUpgrade; }},
        {"lan_upgrade", {}, String, [&](auto) { return lanUpgrade; }},
        {"owns_upgrade", {String}, Boolean, [&](auto args) { return owns(std::get<std::string>(args[0])); }},
        {"show_part", {String, String}, Nil, [&](auto args) -> ScriptValue {
            const auto &part = std::get<std::string>(args[0]);
            constexpr std::string_view characters = "abcdefghijklmnopqrstuvwxyz0123456789-";
            if (part.empty() || part.size() > 64 || part == basePart ||
                part.find_first_not_of(characters) != part.npos || !owns(std::get<std::string>(args[1])))
                throw std::runtime_error("Unavailable toolbar upgrade part");
            if (std::ranges::find(selected, part) != selected.end() || selected.size() == 16)
                throw std::runtime_error("Duplicate toolbar upgrade part or section limit exceeded");
            selected.push_back(part);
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
    std::unique_ptr<ViewCanvas> bar;
    struct Part {
        std::string name;
        std::unique_ptr<ViewCanvas> view;
    };
    std::vector<Part> parts;
    bool lanRequested = false;
    struct PaneBinding {
        int index;
        std::map<std::string, bool, std::less<>> parts;

        bool selectable() const {
            return std::ranges::any_of(parts, [](const auto &entry) { return entry.second; });
        }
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

    static std::optional<int> selectionIndex(const Request &pane, const FormBindings &forms) {
        const auto *pack = std::get_if<PackPane>(&pane);
        if (!pack) return 0;
        const auto found = forms.find(pack->target);
        if (found == forms.end() || !found->second.selectable()) return {};
        return found->second.index;
    }

    [[noreturn]] static void rejectSelection(const Request &pane, const FormBindings &forms) {
        if (!forms.contains(std::get<PackPane>(pane).target))
            throw std::runtime_error("Selected pack pane is absent from the toolbar");
        throw std::runtime_error("Selected form has no available toolbar selection binding");
    }

    int registerForm(FormBindings &forms, const std::string &target, const std::string &part, bool selectable) const {
        if (!form.content.desktopForm(target))
            throw std::runtime_error("Toolbar selection requires a registered form");
        if (!form.content.canReferenceDesktopForm(form.target, target))
            throw std::runtime_error("Toolbar form requires a declared dependency on its pack");
        const auto index = static_cast<int>(forms.size() + 1);
        auto &binding = forms.try_emplace(target, PaneBinding{index, {}}).first->second;
        binding.parts[part] |= selectable;
        return binding.index;
    }

    ViewCanvas *partView(std::string_view part) const {
        const auto found = std::ranges::find(parts, part, &Part::name);
        return found == parts.end() ? nullptr : found->view.get();
    }

    std::vector<std::string> attachmentOrder(std::vector<std::string> selected) const {
        auto next = selected.begin();
        for (const auto &part : parts) {
            const auto retained = std::find(next, selected.end(), part.name);
            if (retained == selected.end()) continue;
            std::rotate(next, retained, retained + 1);
            ++next;
        }
        return selected;
    }

    using Controls = std::span<const std::shared_ptr<Button>>;
    Controls controls(std::string_view part) const {
        const auto *view = part == basePart ? bar.get() : partView(part);
        return view ? Controls(view->registrations()) : Controls{};
    }

    bool attached(std::string_view part) const {
        const auto registered = controls(part);
        return !registered.empty() && buttons.contains(registered.front());
    }

    void select(int index) {
        bar->select(index);
        for (auto &part : parts) part.view->select(index);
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
        const bool lan = part == lanPart;
        std::erase_if(host, [lan](const auto &binding) {
            if (lan) return binding.name != "text";
            return binding.name != "image" && binding.name != "image_label" && binding.name != "slide";
        });
        if (!lan) {
            host.push_back({"toggle_when", {String}, Nil, [&](auto a) -> ScriptValue {
                const auto &target = std::get<std::string>(a[0]);
                view->pressWhen(registerForm(forms, target, part, true), true);
                return {};
            }});
            host.push_back({"bind_form", {String}, Nil, [&](auto a) -> ScriptValue {
                registerForm(forms, std::get<std::string>(a[0]), part, false);
                return {};
            }});
        }
        const std::array<ScriptValue, 3> args{form.page, std::int64_t(height), part};
        if (form.content.invokeView(form.target, "compose", args, std::move(host)) != "form" ||
            (part == basePart && view->registrations().empty()) ||
            (lan && view->registrations().size() != 1))
            throw std::runtime_error("Incomplete HUD toolbar");
        if (view->registrations().empty()) {
            for (auto &[target, binding] : forms) binding.parts.erase(part);
        }
        return view;
    }

    Request resolve(std::string_view target) const {
        if (const auto found = boundForms.find(target); found != boundForms.end()) {
            if (found->second.parts.empty())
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
            const auto command = form.dispatch({"action", action}, attached(analysisPart), false,
                                               current, attached(lanPart)).command;
            if (!command || stopped()) return;
            if (command->name == "toggle-lan" && command->argument.empty() && attached(lanPart)) {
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
    if (_state->stopped()) return controls;
    const auto append = [&](State::Controls part) { controls.insert(controls.end(), part.begin(), part.end()); };
    append(_state->controls(basePart));
    for (const auto &part : _state->parts) append(part.view->registrations());
    return controls;
}

void HudToolbar::reload(SDL_Renderer &renderer, ViewSource source, std::uint32_t now,
                        std::span<const std::string> owned, bool lanHighlighted) {
    auto &state = *_state;
    if (state.stopped() || state.request || state.lanRequested)
        throw std::runtime_error("Toolbar cannot reload with an inactive view or pending action");
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(state.buttons, registrations());
    HudToolbar next(renderer, std::move(source), state.buttons, state.messages, state.height, now, state.cancellation);
    auto parts = selectUpgradeParts(next._state->source.content, owned, next._state->analysisUpgrade,
                                    next._state->lanUpgrade);
    next.configureParts(state.attachmentOrder(std::move(parts)), now, {}, Replacement::Interaction::Defer);
    next.setSelection(state.selected);
    next.update(now, false);
    next.draw();
    next.drawLanView(lanHighlighted);

    std::vector<Replacement::Layer> layers{{state.controls(basePart).front(), next._state->controls(basePart)}};
    for (const auto &part : next._state->parts) {
        const auto previous = state.controls(part.name);
        if (!previous.empty()) layers.push_back({previous.front(), part.view->registrations()});
    }
    replacement.placeLayers(layers);
    _state.swap(next._state);
    replacement.commit(Replacement::Interaction::Retain);
}

HudToolbar::~HudToolbar() { cancel(); }
void HudToolbar::cancel() {
    _state->request.reset();
    _state->lanRequested = false;
    _state->parts.clear();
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
    for (auto &part : state.parts) part.view->update(now, animations);
}
void HudToolbar::rebaseClock(std::uint32_t now) noexcept {
    if (_state->stopped() || _state->updated) return;
    _state->now = now;
    _state->bar->restartSlides(now);
    for (auto &part : _state->parts) part.view->restartSlides(now);
}
HudToolbar::Request HudToolbar::resolve(std::string_view target) const { return _state->resolve(target); }
bool HudToolbar::bindsForm(std::string_view target) const {
    const auto found = _state->boundForms.find(target);
    return found != _state->boundForms.end() &&
           found->second.selectable();
}
std::string_view HudToolbar::selection() const { return _state->selection(); }

void HudToolbar::setSelection(Request pane) {
    const auto index = _state->selectionIndex(pane, _state->boundForms);
    if (!index) State::rejectSelection(pane, _state->boundForms);
    if (_state->stopped()) return;
    _state->selected = std::move(pane);
    _state->select(*index);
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

bool HudToolbar::configureParts(std::vector<std::string> parts, std::uint32_t now,
                               const std::function<void()> &publish,
                               ButtonManager::Replacement::Interaction interaction, SelectionLoss loss) {
    auto &state = *_state;
    if (state.stopped()) throw std::runtime_error("Cannot configure an inactive toolbar");
    parts = state.attachmentOrder(std::move(parts));
    if (std::ranges::equal(parts, state.parts, {}, std::identity{}, &State::Part::name)) {
        if (publish) publish();
        return false;
    }

    const auto retained = [&](std::string_view part) {
        return part == basePart || std::ranges::find(parts, part) != parts.end();
    };
    std::vector<std::shared_ptr<Button>> removed;
    for (const auto &part : state.parts) {
        if (retained(part.name)) continue;
        const auto &controls = part.view->registrations();
        removed.insert(removed.end(), controls.begin(), controls.end());
    }
    ButtonManager::Replacement replacement(state.buttons, removed);
    auto forms = state.boundForms;
    const auto retired = [&](const auto &entry) { return !retained(entry.first); };
    for (auto &[target, binding] : forms) std::erase_if(binding.parts, retired);
    std::vector<State::Part> prepared;
    prepared.reserve(parts.size());
    for (const auto &part : parts) {
        auto view = state.partView(part) ? nullptr : state.compose(part, forms);
        if (view) view->restartSlides(now);
        prepared.push_back({part, std::move(view)});
    }
    const auto selected = State::selectionIndex(state.selected, forms);
    if (!selected && loss == SelectionLoss::Reject)
        State::rejectSelection(state.selected, forms);
    if (publish) publish();

    state.boundForms.swap(forms);
    if (!selected) {
        state.selected = ClosePane{};
        state.request.reset();
    }
    for (auto &part : prepared) {
        if (part.view) continue;
        const auto previous = std::ranges::find(state.parts, part.name, &State::Part::name);
        part.view = std::move(previous->view);
    }
    state.parts.swap(prepared);
    if (!state.partView(lanPart)) state.lanRequested = false;
    if (state.request) {
        const auto *requested = std::get_if<PackPane>(&*state.request);
        if (requested && state.boundForms.at(requested->target).parts.empty()) state.request.reset();
    }
    state.now = now;
    state.select(selected.value_or(0));
    replacement.commit(interaction);
    return !selected;
}
bool HudToolbar::takeLanViewRequest() {
    return std::exchange(_state->lanRequested, false) && !_state->stopped();
}
bool HudToolbar::animating() const {
    return !_state->stopped() && (_state->bar->animating(_state->now) ||
        std::ranges::any_of(_state->parts, [&](const auto &part) { return part.view->animating(_state->now); }));
}
std::optional<HudToolbar::Request> HudToolbar::takeRequest() {
    auto request = std::exchange(_state->request, {});
    return _state->stopped() ? std::nullopt : request;
}
std::optional<std::string> HudToolbar::takeError() { return std::exchange(_state->error, {}); }
void HudToolbar::draw() {
    if (_state->stopped()) return;
    _state->bar->draw();
    for (const auto &part : _state->parts) {
        if (part.name != lanPart) part.view->draw();
    }
}
void HudToolbar::drawLanView(bool highlighted) {
    if (_state->stopped()) return;
    if (auto *view = _state->partView(lanPart)) view->draw(false, {}, highlighted);
}
} // namespace HackerElite
