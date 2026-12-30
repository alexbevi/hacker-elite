// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/progress_tool_panel.h"
#include "game/game_session.h"
#include "ui/panel_motion.h"
#include "ui/task_progress_view.h"
#include <algorithm>

namespace HackerElite {
namespace {
template<class Base> struct Commit final : Base {
    std::function<void()> operation;
    explicit Commit(std::function<void()> value) : operation(std::move(value)) {}
    void publish() noexcept override { operation(); }
};
using enum TaskProgressView::Role;
using PanelAction = TaskProgressView::Action;

std::string phaseId(SecurityDisablePhase phase) {
    switch (phase) {
    case SecurityDisablePhase::Idle: return "idle";
    case SecurityDisablePhase::Analyze: return "analyze";
    case SecurityDisablePhase::Disable: return "disable";
    case SecurityDisablePhase::Failed: return "failed";
    case SecurityDisablePhase::Success: return "success";
    }
    throw std::logic_error("Unknown Security Disable phase");
}

}
namespace {
class ProgressSurface final : public TaskPanel::Surface, public SecurityDisablePresentation,
                              public LanDiscoveryPresentation, public std::enable_shared_from_this<ProgressSurface> {
    const CatalogLoginData &shared;
    std::unique_ptr<TaskProgressView> panel;
    std::string kind, program;
    bool closeRequested = false;
    std::optional<PanelAction> workRequested;
    const std::optional<LanDiscoveryKind> lan;
    std::vector<SoundCommand> *sounds;
    std::optional<PanelMotion> movement;
    bool positioned = false;
    ProgressWorldPublisher world;
    TaskWindowActionHandler routeAction;
    struct ProgressUpdate {
        std::optional<int> width, duration;
        std::optional<PlaySound> cue;
        std::shared_ptr<std::unique_ptr<TaskProgressView::Caption>> caption;
    };
    std::unique_ptr<TaskProgressPolicy> progressPolicy;

public:
    ProgressSurface(SDL_Renderer &r, const CatalogLoginData &data, ButtonManager &b, GameSession &s,
                    TaskHandle h, std::uint32_t time, std::string view, ProgressWorldPublisher publish,
                    TaskWindowActionHandler route, std::vector<SoundCommand> *audio,
                    std::shared_ptr<const ContentSet> selection)
        : Surface(r, b, s, h, *data.content, std::move(selection), time, std::move(view), TaskPanel::Service::Progress),
          shared(data), lan(s.lanDiscoveryKind(h)), sounds(audio), world(std::move(publish)), routeAction(std::move(route)) {
        if (!routeAction) throw std::runtime_error("Progress tool is not current");
        if (lan) {
            kind = "lan-" + lanDiscoveryKindId(*lan);
        } else {
            const auto disabler = session.securityDisableKind(handle);
            if (!disabler || !world) throw std::runtime_error("Progress tool cannot publish work");
            kind = *disabler == SecurityDisableKind::Firewall ? "firewall-disable" : "proxy-disable";
        }
    }

private:
    void compose(TaskProgressView &view, const std::string &selectedProgram) {
        const auto weak = weak_from_this();
        view.compose(*shared.resources, std::to_string(handle.instance), selectedProgram, {
                .workAction = lan && lan != LanDiscoveryKind::Scan ? PanelAction::Select : PanelAction::Start,
                .activeTime = [weak]() -> std::optional<std::uint32_t> {
                    if (const auto self = weak.lock(); self && self->active()) return self->now;
                    return {};
                },
                .submit = [weak](PanelAction action) {
                    if (const auto self = weak.lock(); self && self->active()) {
                        if (action == PanelAction::Close) self->closeRequested = true;
                        else self->workRequested = action;
                    }
                },
            });
    }
    ProgressUpdate prepareProgress(std::span<const ScriptValue> args) {
        auto selected = progressPolicy->prepare(args);
        ProgressUpdate update{selected.width, selected.duration, std::move(selected.cue), {}};
        if (!selected.caption.empty())
            update.caption = std::make_shared<std::unique_ptr<TaskProgressView::Caption>>(
                panel->prepareCaption(selected.caption, now));
        if (update.cue && sounds) sounds->reserve(sounds->size() + 1);
        return update;
    }
    void publishProgress(ProgressUpdate &update) noexcept {
        if (update.width) panel->controls()[Progress]->bounds.w = *update.width;
        if (update.caption) panel->acceptCaption(std::move(*update.caption));
        if (update.cue && sounds) sounds->emplace_back(std::move(*update.cue));
    }
    bool isLanTool() const { return lan.has_value(); }
    bool active() const noexcept override { return current(); }
    std::span<const std::shared_ptr<Button>> controls() const override {
        if (panel) return panel->controls();
        return {};
    }
    bool animating() const override { return movement.has_value() || panel->revealing(); }
    bool pending() const override { return workRequested.has_value() || closeRequested; }

    void compose(const ContentSet &source, std::uint32_t tick, bool opening) override {
        auto next = opening
            ? std::make_unique<TaskProgressView>(renderer, shared.data, source, shared.locale, shared.assets->fonts,
                                                 buttons, shared.localized, target)
            : panel->replacement(source);
        auto selectedProgram = selectProgressPanelProgram(source, kind);
        compose(*next, selectedProgram);
        if (!opening) next->restorePresentation(*panel, tick, positioned);
        const bool useLanPolicy = isLanTool();
        auto policy = std::make_unique<TaskProgressPolicy>(source, selectedProgram,
            TaskProgressPolicy::Capabilities{.extended = !useLanPolicy, .motion = useLanPolicy, .sound = useLanPolicy});

        panel = std::move(next);
        progressPolicy = std::move(policy);
        program = std::move(selectedProgram);
        if (opening) {
            if (isLanTool()) session.attachLanDiscovery(handle, shared_from_this());
            else session.attachSecurityDisable(handle, shared_from_this());
        }
    }
    std::unique_ptr<SecurityDisableCommit> prepare(const SecurityDisableChange &change) override {
        if (!active()) throw std::runtime_error("Security Disable view is inactive");
        ProgressUpdate update;
        if (change.work) {
            const auto &work = *change.work;
            const std::array<ScriptValue, 5> args{phaseId(change.before.phase), phaseId(change.after.phase),
                std::string(work.stage == SecurityDisableStage::Analyze ? "analyze" : "disable"),
                std::int64_t(work.required), std::int64_t(work.completed)};
            update = prepareProgress(args);
            if (!update.width) throw std::runtime_error("Progress width was not supplied");
        }
        return std::make_unique<Commit<SecurityDisableCommit>>(
            [self = shared_from_this(), update = std::move(update), retired = change.retired]() mutable {
                self->publishProgress(update);
                if (retired) self->retire();
            });
    }
    std::unique_ptr<LanDiscoveryCommit> prepare(const LanDiscoveryState &after, LanDiscoveryCue sound,
                                               std::optional<LanProbePlacement> placement,
                                               std::optional<LanDiscoveryState> finalSystemWork) override {
        if (!active()) throw std::runtime_error("LAN discovery view is inactive");
        const auto &displayed = finalSystemWork ? *finalSystemWork : after;
        const std::array<ScriptValue, 8> args{program, lanDiscoveryPhaseId(session.lanDiscovery(handle)->phase), lanDiscoveryPhaseId(after.phase),
            lanDiscoveryPhaseId(displayed.phase), std::int64_t(displayed.required), std::int64_t(displayed.completed),
            bool(placement), sound == LanDiscoveryCue::Discovery};
        auto update = prepareProgress(args);
        std::optional<PanelMotion> motion;
        if (update.duration) {
            if (!placement) throw std::runtime_error("Progress movement requires a destination");
            const auto origin = panel->controls()[Title]->bounds;
            motion.emplace(SDL_Point{origin.x, origin.y}, SDL_Point{placement->x, placement->y},
                           now, static_cast<std::uint32_t>(*update.duration), PanelMotion::Sampling::Absolute);
        }
        return std::make_unique<Commit<LanDiscoveryCommit>>(
            [self = shared_from_this(), update = std::move(update), motion]() mutable {
                self->publishProgress(update);
                if (motion) {
                    self->positioned = true;
                    self->movement = motion;
                }
            });
    }
    void advanceMovement() {
        if (!movement) return;
        const auto point = movement->position(now);
        const int dx = point.x - panel->controls()[Title]->bounds.x;
        const int dy = point.y - panel->controls()[Title]->bounds.y;
        for (const auto &control : panel->controls()) { control->bounds.x += dx; control->bounds.y += dy; }
        if (movement->finished(now)) movement.reset();
    }
    void publishWorld(const SessionState &preview, const std::function<void()> &publish) override {
        if (!active() || !world) throw std::runtime_error("Security Disable world presentation is inactive");
        world(preview, publish);
    }

    void update(bool blocked) override {
        advanceMovement();
        const auto work = std::exchange(workRequested, std::nullopt);
        const auto close = std::exchange(closeRequested, false);
        for (const auto action : panel->inputOrder(blocked, close, work.has_value())) {
            switch (action) {
            case PanelAction::Close:
                if (routeAction(content(), TaskWindowAction::Close)) {
                    retire();
                    return;
                }
                break;
            case PanelAction::Select:
                routeAction(content(), TaskWindowAction::Select);
                break;
            case PanelAction::Start:
                try {
                    if (isLanTool()) session.goLanScan(handle);
                    else session.goSecurityDisable(handle);
                } catch (...) {
                    retireFailedTask();
                    throw;
                }
                break;
            }
        }
        if (blocked) return;
        try {
            panel->advanceCaption(now);
        } catch (...) {
            retireFailedTask();
            throw;
        }
    }

    void draw() override { panel->draw(); }
};
} // namespace

std::unique_ptr<TaskPanel> makeProgressToolPanel(SDL_Renderer &renderer, const CatalogLoginData &shared,
    ButtonManager &buttons, GameSession &session, TaskHandle task, std::uint32_t now, std::string target,
    ProgressWorldPublisher publishWorld, TaskWindowActionHandler routeAction, std::vector<SoundCommand> *sounds,
    std::shared_ptr<const ContentSet> accepted) {
    auto surface = std::make_shared<ProgressSurface>(renderer, shared, buttons, session, task, now,
        std::move(target), std::move(publishWorld), std::move(routeAction), sounds, std::move(accepted));
    return std::make_unique<TaskPanel>(std::move(surface));
}

} // namespace HackerElite
