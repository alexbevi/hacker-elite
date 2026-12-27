// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/progress_tool_window.h"
#include "ui/task_progress_view.h"
#include "math/extended_float.h"
#include <algorithm>
#include <cmath>

namespace HackerElite {
namespace {
template<class Base> struct Commit final : Base {
    std::function<void()> operation;
    explicit Commit(std::function<void()> value) : operation(std::move(value)) {}
    void publish() noexcept override { operation(); }
};
using enum TaskProgressView::Role;
}
std::int32_t securityDisableProgressWidth(const SecurityDisableWork &work) {
    if (work.required < 0 || work.completed < 0) throw std::invalid_argument("Invalid Security Disable progress counters");
    // Native zero division produces x87 integer-indefinite. Bound only drawing.
    if (!work.required) return INT32_MIN;
    try {
        auto width = ExtendedFloat::fromInteger(work.completed) / ExtendedFloat::fromInteger(work.required);
        width = width * ExtendedFloat::fromInteger(work.stage == SecurityDisableStage::Analyze ? 40 : 80);
        if (work.stage == SecurityDisableStage::Disable) width = width + ExtendedFloat::fromInteger(40);
        return width.truncate();
    } catch (const std::range_error &) { return INT32_MIN; }
}
struct ProgressToolWindow::State final : SecurityDisablePresentation, LanDiscoveryPresentation, std::enable_shared_from_this<State> {
    const ContentSet &base;
    std::shared_ptr<const ContentSet> accepted;
    std::unique_ptr<TaskProgressView> panel;
    const Resources &resources;
    ButtonManager &buttons;
    std::string layoutKey;
    GameSession &session;
    TaskHandle handle;
    std::uint64_t revision;
    std::uint32_t now;
    bool alive = true, go = false, closeRequested = false;
    bool lanScan = false, lanProbe = false, lanNode = false;
    std::vector<SoundCommand> *sounds = nullptr;
    struct Movement { SDL_Point from, to; std::uint32_t start; };
    std::optional<Movement> movement;
    bool positioned = false;
    std::function<void(const SessionState &, const std::function<void()> &)> world;
    TaskWindowActionHandler routeAction;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string l, const FontSet &f,
        const Resources &assets, ButtonManager &b, GameSession &s, TaskHandle h, std::uint32_t time,
        bool local, std::string view, std::shared_ptr<const ContentSet> selection)
        : base(c), accepted(std::move(selection)),
          panel(std::make_unique<TaskProgressView>(r, d, content(), std::move(l), f, b, local, std::move(view))),
          resources(assets), buttons(b), session(s), handle(h), revision(s.revision()), now(time) {}
    const ContentSet &content() const { return accepted ? *accepted : base; }
    void compose(TaskProgressView &view) {
        constexpr std::array<std::string_view, 5> lanPhases{"scanning", "links", "finished", "failed", "unavailable"};
        constexpr std::array<std::string_view, 2> disablerPhases{"success", "failed"};
        const auto weak = weak_from_this();
        view.compose(resources, std::to_string(handle.instance), layoutKey,
            isLanTool() ? std::span<const std::string_view>(lanPhases) : std::span<const std::string_view>(disablerPhases), {
                .activeTime = [weak]() -> std::optional<std::uint32_t> {
                    if (const auto self = weak.lock(); self && self->active()) return self->now;
                    return {};
                },
                .submit = [weak](TaskProgressView::Action action) {
                    if (const auto self = weak.lock(); self && self->active()) {
                        if (action == TaskProgressView::Action::Close) self->closeRequested = true;
                        else self->go = true;
                    }
                },
            });
    }
    bool targetsLanNode() const { return lanNode; }
    bool isLanTool() const { return lanScan || lanNode; }
    bool active() const noexcept override {
        return alive && session.revision() == revision && session.tasks() && session.tasks()->active() &&
            (isLanTool() ? bool(session.lanDiscovery(handle)) : bool(session.securityDisable(handle))) &&
            panel->active();
    }
    void retire() noexcept {
        alive = false;
        panel->remove();
    }
    std::unique_ptr<SecurityDisableCommit> prepare(const SecurityDisableChange &change) override {
        if (!active()) throw std::runtime_error("Security Disable view is inactive");
        auto next = std::make_shared<std::unique_ptr<TaskProgressView::Caption>>();
        if (!change.retired && change.work && change.before.phase != change.after.phase) {
            if (change.after.phase == SecurityDisablePhase::Success) *next = panel->prepareCaption("success", now);
            if (change.after.phase == SecurityDisablePhase::Failed) *next = panel->prepareCaption("failed", now);
        }
        const auto width = change.work ? securityDisableProgressWidth(*change.work) : panel->controls()[Progress]->bounds.w;
        return std::make_unique<Commit<SecurityDisableCommit>>([self = shared_from_this(), next, width, retired = change.retired]() mutable {
            self->panel->controls()[Progress]->bounds.w = width;
            if (*next) self->panel->acceptCaption(std::move(*next));
            if (retired) self->retire();
        });
    }
    std::unique_ptr<LanDiscoveryCommit> prepare(const LanDiscoveryState &after, LanDiscoveryCue sound,
                                               std::optional<LanProbePlacement> placement,
                                               std::optional<LanDiscoveryState> finalSystemWork) override {
        if (!active()) throw std::runtime_error("LAN discovery view is inactive");
        const bool links = after.phase == LanDiscoveryPhase::ScanningLinks;
        const bool finished = after.phase == LanDiscoveryPhase::Finished;
        const auto width = [&] {
            if (placement && (finished || after.phase == LanDiscoveryPhase::Failed)) return panel->controls()[Progress]->bounds.w;
            const auto &displayed = finalSystemWork ? *finalSystemWork : after;
            if (!displayed.required) return 0;
            const int work = int(std::int64_t(displayed.completed) * (lanProbe ? 60 : 120) / displayed.required);
            return work + (displayed.phase == LanDiscoveryPhase::ScanningLinks || (lanProbe && finished) ? 60 : 0);
        }();
        auto next = std::make_shared<std::unique_ptr<TaskProgressView::Caption>>();
        if (after.phase != LanDiscoveryPhase::Targeted && after.phase != session.lanDiscovery(handle)->phase) {
            const auto key = after.phase == LanDiscoveryPhase::Scanning ? "scanning" :
                             links ? "links" :
                             after.phase == LanDiscoveryPhase::Finished ? "finished" :
                             after.phase == LanDiscoveryPhase::Failed ? "failed" : "unavailable";
            *next = panel->prepareCaption(key, now);
        }
        std::optional<SoundCommand> cue;
        if (sound == LanDiscoveryCue::Discovery && sounds) {
            cue.emplace(PlaySound{"sounds/done.wav", 1});
            sounds->reserve(sounds->size() + 1);
        }
        return std::make_unique<Commit<LanDiscoveryCommit>>([self = shared_from_this(), next, width, placement, cue = std::move(cue)]() mutable {
            self->panel->controls()[Progress]->bounds.w = width;
            if (*next) self->panel->acceptCaption(std::move(*next));
            if (cue && self->sounds) self->sounds->push_back(std::move(*cue));
            if (placement) {
                self->positioned = true;
                const auto origin = self->panel->controls()[Title]->bounds;
                self->movement = Movement{{origin.x, origin.y}, {placement->x, placement->y}, self->now};
            }
        });
    }
    void advanceMovement() {
        if (!movement) return;
        const auto elapsed = std::min(now - movement->start, 300U);
        const auto x = std::lerp(double(movement->from.x), double(movement->to.x), elapsed / 300.0);
        const auto y = std::lerp(double(movement->from.y), double(movement->to.y), elapsed / 300.0);
        const int dx = int(x) - panel->controls()[Title]->bounds.x, dy = int(y) - panel->controls()[Title]->bounds.y;
        for (const auto &control : panel->controls()) { control->bounds.x += dx; control->bounds.y += dy; }
        if (elapsed == 300) movement.reset();
    }
    void publishWorld(const SessionState &preview, const std::function<void()> &publish) override {
        if (!active() || !world) throw std::runtime_error("Security Disable world presentation is inactive");
        world(preview, publish);
    }
};
ProgressToolWindow::ProgressToolWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
    std::string locale, const FontSet &fonts, const Resources &resources, ButtonManager &buttons, GameSession &session,
    TaskHandle task, std::uint32_t now, bool localized, std::string target,
    std::function<void(const SessionState &, const std::function<void()> &)> publishWorld,
    TaskWindowActionHandler routeAction, std::vector<SoundCommand> *sounds, std::shared_ptr<const ContentSet> accepted)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), fonts, resources, buttons,
                                     session, task, now, localized, std::move(target), std::move(accepted))) {
    auto &s = *_state;
    s.world = std::move(publishWorld);
    s.routeAction = std::move(routeAction);
    s.sounds = sounds;
    if (!s.routeAction) throw std::runtime_error("Progress tool is not current");

    const auto lan = session.lanDiscoveryKind(task);
    s.lanScan = lan == LanDiscoveryKind::Scan;
    s.lanProbe = lan == LanDiscoveryKind::Probe;
    s.lanNode = lan.has_value() && !s.lanScan;
    auto &layoutKey = s.layoutKey;
    if (lan) {
        switch (*lan) {
        case LanDiscoveryKind::Scan: layoutKey = "LAN_Scan"; break;
        case LanDiscoveryKind::Probe: layoutKey = "LAN_Probe"; break;
        case LanDiscoveryKind::Spoof: layoutKey = "LAN_Spoof"; break;
        case LanDiscoveryKind::Force: layoutKey = "LAN_Force"; break;
        }
    } else {
        const auto disabler = session.securityDisableKind(task);
        if (!disabler || !s.world)
            throw std::runtime_error("Progress tool cannot publish work");
        layoutKey = *disabler == SecurityDisableKind::Firewall ? "Firewall_Disable" : "Proxy_Disable";
    }

    ButtonManager::Replacement replacement(buttons, {});
    s.compose(*s.panel);
    if (s.isLanTool()) session.attachLanDiscovery(task, _state);
    else session.attachSecurityDisable(task, _state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
ProgressToolWindow::~ProgressToolWindow() { _state->retire(); }
TaskHandle ProgressToolWindow::task() const { return _state->handle; }
bool ProgressToolWindow::active() const { return _state->active(); }
bool ProgressToolWindow::animating() const { return active() && (_state->movement || _state->panel->revealing()); }
std::string_view ProgressToolWindow::layoutView() const { return _state->panel->target(); }
bool ProgressToolWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    return button && active() && std::ranges::find(_state->panel->controls(), button) != _state->panel->controls().end();
}
void ProgressToolWindow::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    auto &s = *_state;
    if (!active() || s.go || s.closeRequested)
        throw std::runtime_error("Progress tool reload is inactive");

    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, s.panel->controls());
    auto next = s.panel->replacement(*content);
    s.compose(*next);
    next->restorePresentation(*s.panel, now, s.positioned);

    s.panel = std::move(next);
    s.accepted = std::move(content);
    s.now = now;
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}
void ProgressToolWindow::update(std::uint32_t now, bool blocked) {
    auto &s = *_state; s.now = now;
    if (!active()) {s.retire(); return;}
    s.advanceMovement();
    const auto go = std::exchange(s.go, false), close = std::exchange(s.closeRequested, false);
    if (blocked) return;
    if (close && s.routeAction(s.content(), TaskWindowAction::Close)) {
        s.retire();
        return;
    }
    if (go && s.targetsLanNode()) s.routeAction(s.content(), TaskWindowAction::Select);
    try {
        if (go && !s.targetsLanNode()) {
            if (s.lanScan) s.session.goLanScan(s.handle);
            else s.session.goSecurityDisable(s.handle);
        }
        s.panel->advanceCaption(now);
    } catch (...) {
        s.retire();
        if (auto *tasks = s.session.tasks(); tasks && tasks->record(s.handle)) {
            try { if (tasks->active()) tasks->remove(s.handle, TaskRetirement::Failed); else tasks->cancel(); }
            catch (...) { tasks->cancel(); }
        }
        throw;
    }
}
void ProgressToolWindow::raise() {
    if (active()) _state->panel->raise();
}
void ProgressToolWindow::draw() {
    if (active()) _state->panel->draw();
}
} // namespace HackerElite
