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
class ProgressSurface final : public TaskPanel::Surface, public SecurityDisablePresentation, public LanDiscoveryPresentation {
    std::string kind;
    const std::optional<LanDiscoveryKind> lan;
    std::vector<SoundCommand> *sounds;
    std::optional<PanelMotion> movement;
    bool positioned = false;
    ProgressWorldPublisher world;
    TaskWindowActionHandler routeAction;

public:
    ProgressSurface(SDL_Renderer &r, const CatalogLoginData &data, ButtonManager &b, GameSession &s,
                    TaskHandle h, std::uint32_t time, std::string view, ProgressWorldPublisher publish,
                    TaskWindowActionHandler route, TaskPanel::FrameServiceCheck supportsFrameService,
                    std::vector<SoundCommand> *audio,
                    std::shared_ptr<const ContentSet> selection)
        : Surface(r, b, s, h, data, std::move(selection), time, std::move(view), std::move(supportsFrameService)),
          lan(s.lanDiscoveryKind(h)), sounds(audio), world(std::move(publish)), routeAction(std::move(route)) {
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
    bool isLanTool() const { return lan.has_value(); }
    bool active() const noexcept override { return current(); }
    bool moving() const override { return movement.has_value(); }

    void compose(const ContentSet &source, std::uint32_t tick, bool opening) override {
        const bool useLanPolicy = isLanTool();
        presentation = preparePanel(source, tick, kind, {
            .capabilities = {
                .extended = !useLanPolicy,
                .legacyMotion = useLanPolicy ? std::optional(PanelMotion::Sampling::Absolute) : std::nullopt,
                .sound = useLanPolicy,
            },
            .canStart = !lan || lan == LanDiscoveryKind::Scan,
            .keepPosition = positioned,
            .diagnostic = "security-disable",
        });

        if (opening) {
            const auto self = std::static_pointer_cast<ProgressSurface>(shared_from_this());
            if (isLanTool()) session.attachLanDiscovery(handle, self);
            else session.attachSecurityDisable(handle, self);
        }
    }
    std::unique_ptr<SecurityDisableCommit> prepare(const SecurityDisableChange &change) override {
        if (!active()) throw std::runtime_error("Security Disable view is inactive");
        PreparedProgress update;
        if (change.work) {
            const auto &work = *change.work;
            const std::array<ScriptValue, 5> args{phaseId(change.before.phase), phaseId(change.after.phase),
                std::string(work.stage == SecurityDisableStage::Analyze ? "analyze" : "disable"),
                std::int64_t(work.required), std::int64_t(work.completed)};
            update = prepareProgress(args);
            if (!update.effects.width) throw std::runtime_error("Progress width was not supplied");
        }
        return std::make_unique<Commit<SecurityDisableCommit>>(
            [self = std::static_pointer_cast<ProgressSurface>(shared_from_this()), update = std::move(update),
             retired = change.retired]() mutable {
                self->publishProgress(update);
                if (retired) self->retire();
            });
    }
    std::unique_ptr<LanDiscoveryCommit> prepare(const LanDiscoveryState &after, LanDiscoveryCue sound,
                                               std::optional<LanProbePlacement> placement,
                                               std::optional<LanDiscoveryState> finalSystemWork) override {
        if (!active()) throw std::runtime_error("LAN discovery view is inactive");
        const auto &displayed = finalSystemWork ? *finalSystemWork : after;
        const std::array<ScriptValue, 8> args{presentation.program, lanDiscoveryPhaseId(session.lanDiscovery(handle)->phase), lanDiscoveryPhaseId(after.phase),
            lanDiscoveryPhaseId(displayed.phase), std::int64_t(displayed.required), std::int64_t(displayed.completed),
            bool(placement), sound == LanDiscoveryCue::Discovery};
        auto update = prepareProgress(args);
        if (update.effects.cue && sounds) sounds->reserve(sounds->size() + 1);
        std::optional<PanelMotion> motion;
        if (update.effects.motion) {
            if (!placement) throw std::runtime_error("Progress movement requires a destination");
            const auto origin = presentation.view->controls()[Title]->bounds;
            motion.emplace(SDL_Point{origin.x, origin.y}, SDL_Point{placement->x, placement->y},
                           now, update.effects.motion->duration, update.effects.motion->sampling);
        }
        return std::make_unique<Commit<LanDiscoveryCommit>>(
            [self = std::static_pointer_cast<ProgressSurface>(shared_from_this()), update = std::move(update), motion]() mutable {
                self->publishProgress(update);
                if (update.effects.cue && self->sounds) self->sounds->emplace_back(std::move(*update.effects.cue));
                if (motion) {
                    self->positioned = true;
                    self->movement = motion;
                }
            });
    }
    void advanceMovement() {
        if (!movement) return;
        const auto point = movement->position(now);
        const int dx = point.x - presentation.view->controls()[Title]->bounds.x;
        const int dy = point.y - presentation.view->controls()[Title]->bounds.y;
        for (const auto &control : presentation.view->controls()) { control->bounds.x += dx; control->bounds.y += dy; }
        if (movement->finished(now)) movement.reset();
    }
    void publishWorld(const SessionState &preview, const std::function<void()> &publish) override {
        if (!active() || !world) throw std::runtime_error("Security Disable world presentation is inactive");
        world(preview, publish);
    }

    void update(bool blocked) override {
        advanceMovement();
        for (const auto action : presentation.view->takeInput(blocked)) {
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
            presentation.view->advanceCaption(now);
        } catch (...) {
            retireFailedTask();
            throw;
        }
    }
};
} // namespace

std::unique_ptr<TaskPanel> makeProgressToolPanel(SDL_Renderer &renderer, const CatalogLoginData &shared,
    ButtonManager &buttons, GameSession &session, TaskHandle task, std::uint32_t now, std::string target,
    ProgressWorldPublisher publishWorld, TaskWindowActionHandler routeAction, TaskPanel::FrameServiceCheck supportsFrameService,
    std::vector<SoundCommand> *sounds,
    std::shared_ptr<const ContentSet> accepted) {
    auto surface = std::make_shared<ProgressSurface>(renderer, shared, buttons, session, task, now,
        std::move(target), std::move(publishWorld), std::move(routeAction), std::move(supportsFrameService), sounds,
        std::move(accepted));
    return std::make_unique<TaskPanel>(std::move(surface));
}

} // namespace HackerElite
