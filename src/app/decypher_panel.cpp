// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/decypher_panel.h"
#include "game/game_session.h"
#include "ui/panel_motion.h"
#include "ui/task_progress_view.h"
#include <algorithm>

namespace HackerElite {
namespace {
using enum TaskProgressView::Role;
struct Commit final : DecypherPresentationCommit {
    std::function<bool()> valid;
    std::function<void()> operation;
    Commit(std::function<bool()> v, std::function<void()> o) : valid(std::move(v)), operation(std::move(o)) {}
    bool current() const noexcept override { return valid(); }
    void publish() noexcept override { operation(); }
};

struct PointerFollow {
    std::optional<SDL_Point> running, paused;
};

PointerFollow composePointerFollow(const ContentSet &content) {
    using namespace ViewArguments;
    using enum ScriptKind;
    PointerFollow follow;
    const auto result = content.invokeView("hacker-elite:decypher-pointer-follow", "compose", {}, {
        {"follow", {String, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto &mode = string(args[0]);
            if (mode != "running" && mode != "paused") throw std::runtime_error("Unknown Decypher follow mode");
            auto &offset = mode == "running" ? follow.running : follow.paused;
            if (offset) throw std::runtime_error("Duplicate Decypher follow mode");
            offset = SDL_Point{number(args[1], -1024, 1024), number(args[2], -768, 768)};
            return {};
        }},
    });
    if (result != "pointer-follow") throw std::runtime_error("Invalid Decypher pointer follow composition");
    return follow;
}
class DecypherSurface final : public TaskPanel::Surface, public DecypherPresentation,
                              public std::enable_shared_from_this<DecypherSurface> {
    const CatalogLoginData &shared;
    std::unique_ptr<TaskProgressView> panel;
    std::unique_ptr<TaskProgressPolicy> policy;
    std::uint64_t serial = 0;
    bool selectRequested = false, closeRequested = false, positioned = false;
    std::function<std::shared_ptr<DecypherGrid>()> resolveGrid;
    TaskWindowActionHandler routeAction;
    std::array<SDL_Point, ControlCount> offsets{};
    std::optional<std::array<PanelMotion, ControlCount>> movement;
    PointerFollow follow;

public:
    DecypherSurface(SDL_Renderer &r, const CatalogLoginData &data, ButtonManager &b, GameSession &s,
                    TaskHandle task, std::uint32_t tick, std::string view,
                    std::function<std::shared_ptr<DecypherGrid>()> resolve, TaskWindowActionHandler route,
                    std::shared_ptr<const ContentSet> selection)
        : Surface(r, b, s, task, *data.content, std::move(selection), tick, std::move(view), TaskPanel::Service::Decypher),
          shared(data), resolveGrid(std::move(resolve)), routeAction(std::move(route)) {
        if (!session.decypher(handle) || !resolveGrid || !routeAction)
            throw std::runtime_error("Decypher task or context is unavailable");
    }

private:
    static std::unique_ptr<TaskProgressPolicy> activatePolicy(const ContentSet &content) {
        return std::make_unique<TaskProgressPolicy>(content, "Decypher",
            TaskProgressPolicy::Capabilities{.extended = true, .motion = true});
    }
    std::array<SDL_Point, ControlCount> compose(TaskProgressView &view) {
        const auto weak = weak_from_this();
        view.compose(*shared.resources, std::to_string(handle.instance), "Decypher", {
            .workAction = TaskProgressView::Action::Select,
            .activeTime = [weak]() -> std::optional<std::uint32_t> {
                if (const auto self = weak.lock(); self && self->active()) return self->now;
                return {};
            },
            .submit = [weak](TaskProgressView::Action action) {
                if (const auto self = weak.lock(); self && self->active()) {
                    if (action == TaskProgressView::Action::Close) self->closeRequested = true;
                    else self->selectRequested = true;
                }
            },
        });
        std::array<SDL_Point, ControlCount> placement{};
        const auto origin = view.controls()[Title]->bounds;
        for (unsigned i = 0; i < ControlCount; ++i) {
            const auto bounds = view.controls()[i]->bounds;
            const auto delta = view.motionAdjustment(static_cast<TaskProgressView::Role>(i));
            placement[i] = {bounds.x - origin.x + delta.x, bounds.y - origin.y + delta.y};
        }
        return placement;
    }
    bool active() const noexcept override { return current(); }
    std::span<const std::shared_ptr<Button>> controls() const override {
        if (panel) return panel->controls();
        return {};
    }
    bool animating() const override { return movement.has_value() || panel->revealing(); }
    bool pending() const override { return selectRequested || closeRequested || serial == UINT64_MAX; }

    void compose(const ContentSet &source, std::uint32_t tick, bool opening) override {
        auto next = opening
            ? std::make_unique<TaskProgressView>(renderer, shared.data, source, shared.locale, shared.assets->fonts,
                                                 buttons, shared.localized, target)
            : panel->replacement(source);
        const auto nextOffsets = compose(*next);
        if (!opening) next->restorePresentation(*panel, tick, false);
        auto nextPolicy = activatePolicy(source);
        const auto nextFollow = composePointerFollow(source);
        auto nextMovement = movement;
        if (positioned) {
            const SDL_Point anchorDelta{nextOffsets[Title].x - offsets[Title].x, nextOffsets[Title].y - offsets[Title].y};
            for (unsigned i = 0; i < ControlCount; ++i) {
                const SDL_Point delta{nextOffsets[i].x - offsets[i].x - anchorDelta.x,
                                      nextOffsets[i].y - offsets[i].y - anchorDelta.y};
                const auto previous = panel->controls()[i]->bounds;
                const auto position = offsetPanelPoint({previous.x, previous.y}, delta.x, delta.y);
                auto &bounds = next->controls()[i]->bounds;
                bounds.x = position.x;
                bounds.y = position.y;
                if (nextMovement) (*nextMovement)[i].translate(delta);
            }
        }

        panel = std::move(next);
        policy = std::move(nextPolicy);
        follow = nextFollow;
        offsets = nextOffsets;
        movement = nextMovement;
        if (opening) session.attachDecypher(handle, shared_from_this());
        else ++serial;
    }

    std::shared_ptr<DecypherGrid> grid() const override { return active() ? resolveGrid() : nullptr; }
    std::unique_ptr<DecypherPresentationCommit> prepare(const DecypherChange &change) override {
        if (!active() || serial == UINT64_MAX)
            throw std::runtime_error("Decypher window is stale or exhausted");
        auto next = std::make_shared<std::unique_ptr<TaskProgressView::Caption>>();
        TaskProgressPolicy::Update update;
        if (change.work || change.position) {
            const std::array<ScriptValue, 4> args{change.work, bool(change.position),
                std::int64_t(change.after.required), std::int64_t(change.after.completed)};
            update = policy->prepare(args);
            if (!update.caption.empty()) *next = panel->prepareCaption(update.caption, now);
        }
        auto motion = movement;
        std::array<SDL_Rect, ControlCount> before;
        for (unsigned i = 0; i < ControlCount; ++i)
            before[i] = panel->controls()[i]->bounds;
        if (update.duration) {
            if (!change.position) throw std::runtime_error("Progress movement requires a destination");
            const auto &p = *change.position;
            motion = std::array<PanelMotion, ControlCount>{};
            for (unsigned i = 0; i < ControlCount; ++i) {
                const auto to = offsetPanelPoint({p.x, p.y}, offsets[i].x, offsets[i].y);
                (*motion)[i] = PanelMotion({before[i].x, before[i].y}, to, now, static_cast<std::uint32_t>(*update.duration),
                                           PanelMotion::Sampling::FloatRate);
            }
        }
        const auto expected = serial;
        const auto sampled = now;
        const auto text = panel->controls()[Progress]->caption;
        const std::weak_ptr<DecypherSurface> weak = shared_from_this();
        auto valid = [weak, expected, sampled, before, text] {
            const auto self = weak.lock();
            if (!self || !self->active() || self->serial != expected || self->now != sampled ||
                self->panel->controls()[Progress]->caption != text)
                return false;
            for (unsigned i = 0; i < ControlCount; ++i) {
                const auto &a = self->panel->controls()[i]->bounds, &b = before[i];
                if (a.x != b.x || a.y != b.y || a.w != b.w || a.h != b.h)
                    return false;
            }
            return true;
        };
        return std::make_unique<Commit>(std::move(valid),
                                        [weak, next, width = update.width, motion, positioned = update.duration.has_value(),
                                         retired = change.retired]() mutable {
                                            const auto self = weak.lock();
                                            if (width) self->panel->controls()[Progress]->bounds.w = *width;
                                            self->movement = motion;
                                            self->positioned |= positioned;
                                            if (*next)
                                                self->panel->acceptCaption(std::move(*next));
                                            ++self->serial;
                                            if (retired)
                                                self->retire();
                                        });
    }
    void moveTo(SDL_Point point) {
        std::array<SDL_Point, ControlCount> positions;
        for (unsigned i = 0; i < ControlCount; ++i)
            positions[i] = offsetPanelPoint(point, offsets[i].x, offsets[i].y);
        positioned = true;
        for (unsigned i = 0; i < ControlCount; ++i) {
            auto &bounds = panel->controls()[i]->bounds;
            bounds.x = positions[i].x;
            bounds.y = positions[i].y;
        }
    }

    void update(bool blocked) override {
        const bool close = std::exchange(closeRequested, false);
        const bool select = std::exchange(selectRequested, false);
        const bool canRoute = !blocked && serial != UINT64_MAX;
        if (canRoute && close && routeAction(content(), TaskWindowAction::Close)) {
            retire();
            return;
        }
        const bool selected = canRoute && select && routeAction(content(), TaskWindowAction::Select);
        try {
            if (serial == UINT64_MAX)
                throw std::runtime_error("Decypher window revision exhausted");
            ++serial;
            if (selected) {
                movement.reset();
                raiseControls();
            }
            if (movement) {
                for (unsigned i = 0; i < ControlCount; ++i) {
                    const auto p = (*movement)[i].position(now);
                    panel->controls()[i]->bounds.x = p.x;
                    panel->controls()[i]->bounds.y = p.y;
                }
                if (movement->front().finished(now)) movement.reset();
            }
            const auto &offset = session.state()->speed ? follow.running : follow.paused;
            if (!blocked && offset && session.tasks()->selected() == handle) {
                if (const auto p = buttons.pointerPosition()) {
                    const auto origin = offsetPanelPoint(*p, offset->x, offset->y);
                    movement.reset();
                    moveTo(origin);
                    raiseControls();
                }
            }
            panel->advanceCaption(now);
        } catch (...) {
            retire();
            if (auto *tasks = session.tasks(); tasks && tasks->record(handle)) {
                try {
                    if (tasks->active())
                        tasks->remove(handle, TaskRetirement::Failed);
                    else
                        tasks->cancel();
                } catch (...) {
                    tasks->cancel();
                }
            }
            throw;
        }
    }

    void draw() override { panel->draw(); }
};
} // namespace

std::unique_ptr<TaskPanel> makeDecypherPanel(SDL_Renderer &renderer, const CatalogLoginData &shared,
    ButtonManager &buttons, GameSession &session, TaskHandle task, std::uint32_t now, std::string target,
    std::function<std::shared_ptr<DecypherGrid>()> resolveGrid, TaskWindowActionHandler routeAction,
    std::shared_ptr<const ContentSet> accepted) {
    auto surface = std::make_shared<DecypherSurface>(renderer, shared, buttons, session, task, now,
        std::move(target), std::move(resolveGrid), std::move(routeAction), std::move(accepted));
    return std::make_unique<TaskPanel>(std::move(surface));
}

} // namespace HackerElite
