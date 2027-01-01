// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/decypher_panel.h"
#include "game/game_session.h"
#include "ui/panel_group_motion.h"
#include "ui/task_progress_view.h"
#include <algorithm>

namespace HackerElite {
namespace {
using enum TaskProgressView::Role;
using Movement = PanelGroupMotion<ControlCount>;
struct Commit final : DecypherPresentationCommit {
    std::function<bool()> valid;
    std::function<void()> operation;
    Commit(std::function<bool()> v, std::function<void()> o) : valid(std::move(v)), operation(std::move(o)) {}
    bool current() const noexcept override { return valid(); }
    void publish() noexcept override { operation(); }
};

struct SelectionReaction {
    bool cancelMotion;
    bool raise;
};

SelectionReaction composeSelectionReaction(const ContentSet &content) {
    const auto reaction = content.invokeView("hacker-elite:decypher-selection", "handle", {}, {});
    if (reaction == "cancel-and-raise") return {true, true};
    if (reaction == "cancel") return {true, false};
    if (reaction == "raise") return {false, true};
    if (reaction == "none") return {false, false};
    throw std::runtime_error("Unknown Decypher selection reaction");
}

class DecypherSurface final : public TaskPanel::Surface, public DecypherPresentation {
    std::uint64_t serial = 0;
    bool positioned = false;
    std::function<std::shared_ptr<DecypherGrid>()> resolveGrid;
    TaskWindowActionHandler routeAction;
    std::array<SDL_Point, ControlCount> offsets{};
    std::optional<Movement> movement;
    PointerFollow follow;
    SelectionReaction onSelection{};

public:
    DecypherSurface(SDL_Renderer &r, const CatalogLoginData &data, ButtonManager &b, GameSession &s,
                    TaskHandle task, std::uint32_t tick, std::string view,
                    std::function<std::shared_ptr<DecypherGrid>()> resolve, TaskWindowActionHandler route,
                    TaskPanel::FrameServiceCheck supportsFrameService, std::shared_ptr<const ContentSet> selection)
        : Surface(r, b, s, task, data, std::move(selection), tick, std::move(view), std::move(supportsFrameService)),
          resolveGrid(std::move(resolve)), routeAction(std::move(route)) {
        if (!session.decypher(handle) || !resolveGrid || !routeAction)
            throw std::runtime_error("Decypher task or context is unavailable");
    }

private:
    static std::array<SDL_Point, ControlCount> placementOffsets(const TaskProgressView &view) {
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
    bool moving() const override { return movement.has_value(); }
    bool reloadReady() const override { return serial != UINT64_MAX; }

    void compose(const ContentSet &source, std::uint32_t tick, bool opening) override {
        auto next = preparePanel(source, tick, "decypher",
            {.capabilities = {.extended = true, .motion = true}});
        const auto nextOffsets = placementOffsets(*next.view);
        const auto nextFollow = composePointerFollow(source, "hacker-elite:decypher-pointer-follow");
        const auto nextSelection = composeSelectionReaction(source);
        auto nextMovement = movement;
        if (positioned) {
            const SDL_Point anchorDelta{nextOffsets[Title].x - offsets[Title].x, nextOffsets[Title].y - offsets[Title].y};
            for (unsigned i = 0; i < ControlCount; ++i) {
                const SDL_Point delta{nextOffsets[i].x - offsets[i].x - anchorDelta.x,
                                      nextOffsets[i].y - offsets[i].y - anchorDelta.y};
                const auto previous = presentation.view->controls()[i]->bounds;
                const auto position = offsetPanelPoint({previous.x, previous.y}, delta.x, delta.y);
                auto &bounds = next.view->controls()[i]->bounds;
                bounds.x = position.x;
                bounds.y = position.y;
                if (nextMovement) nextMovement->translate(i, delta);
            }
        }

        presentation = std::move(next);
        follow = nextFollow;
        onSelection = nextSelection;
        offsets = nextOffsets;
        movement = nextMovement;
        if (opening) session.attachDecypher(handle, std::static_pointer_cast<DecypherSurface>(shared_from_this()));
        else ++serial;
    }

    std::shared_ptr<DecypherGrid> grid() const override { return active() ? resolveGrid() : nullptr; }
    std::unique_ptr<DecypherPresentationCommit> prepare(const DecypherChange &change) override {
        if (!active() || serial == UINT64_MAX)
            throw std::runtime_error("Decypher window is stale or exhausted");
        PreparedProgress update;
        if (change.work || change.position) {
            const std::array<ScriptValue, 4> args{change.work, bool(change.position),
                std::int64_t(change.after.required), std::int64_t(change.after.completed)};
            update = prepareProgress(args);
        }
        auto motion = movement;
        std::array<SDL_Rect, ControlCount> before;
        for (unsigned i = 0; i < ControlCount; ++i)
            before[i] = presentation.view->controls()[i]->bounds;
        const bool landing = update.effects.motion.has_value();
        if (landing) {
            if (!change.position) throw std::runtime_error("Progress movement requires a destination");
            const auto &p = *change.position;
            motion.emplace(presentation.view->controls(), offsets, SDL_Point{p.x, p.y},
                           now, update.effects.motion->duration, update.effects.motion->sampling);
        }
        const auto expected = serial;
        const auto sampled = now;
        const auto text = presentation.view->controls()[Progress]->caption;
        const std::weak_ptr<DecypherSurface> weak = std::static_pointer_cast<DecypherSurface>(shared_from_this());
        auto valid = [weak, expected, sampled, before, text] {
            const auto self = weak.lock();
            if (!self || !self->active() || self->serial != expected || self->now != sampled ||
                self->presentation.view->controls()[Progress]->caption != text)
                return false;
            for (unsigned i = 0; i < ControlCount; ++i) {
                const auto &a = self->presentation.view->controls()[i]->bounds, &b = before[i];
                if (a.x != b.x || a.y != b.y || a.w != b.w || a.h != b.h)
                    return false;
            }
            return true;
        };
        return std::make_unique<Commit>(std::move(valid),
                                        [weak, update = std::move(update), motion, landing,
                                         retired = change.retired]() mutable {
                                            const auto self = weak.lock();
                                            self->publishProgress(update);
                                            self->movement = motion;
                                            self->positioned |= landing;
                                            ++self->serial;
                                            if (retired)
                                                self->retire();
                                        });
    }
    void update(bool blocked) override {
        bool selected = false;
        for (const auto action : presentation.view->takeInput(blocked || serial == UINT64_MAX)) {
            if (action == TaskProgressView::Action::Select) {
                selected = routeAction(content(), TaskWindowAction::Select);
            } else if (routeAction(content(), TaskWindowAction::Close)) {
                retire();
                return;
            }
        }
        try {
            if (serial == UINT64_MAX)
                throw std::runtime_error("Decypher window revision exhausted");
            ++serial;
            if (selected && onSelection.cancelMotion) movement.reset();
            if (selected && onSelection.raise) raiseControls();
            if (movement && movement->advance(presentation.view->controls(), now)) movement.reset();
            const auto &placement = follow.placement(session.state()->speed != 0, session.tasks()->selected() == handle);
            if (!blocked && placement) {
                if (const auto p = buttons.pointerPosition()) {
                    const auto origin = offsetPanelPoint(*p, placement->offset.x, placement->offset.y);
                    Movement::place(presentation.view->controls(), offsets, origin);
                    movement.reset();
                    positioned = true;
                    if (placement->raise) raiseControls();
                }
            }
            presentation.view->advanceCaption(now);
        } catch (...) {
            retireFailedTask();
            throw;
        }
    }
};
} // namespace

std::unique_ptr<TaskPanel> makeDecypherPanel(SDL_Renderer &renderer, const CatalogLoginData &shared,
    ButtonManager &buttons, GameSession &session, TaskHandle task, std::uint32_t now, std::string target,
    std::function<std::shared_ptr<DecypherGrid>()> resolveGrid, TaskWindowActionHandler routeAction,
    TaskPanel::FrameServiceCheck supportsFrameService, std::shared_ptr<const ContentSet> accepted) {
    auto surface = std::make_shared<DecypherSurface>(renderer, shared, buttons, session, task, now,
        std::move(target), std::move(resolveGrid), std::move(routeAction), std::move(supportsFrameService),
        std::move(accepted));
    return std::make_unique<TaskPanel>(std::move(surface));
}

} // namespace HackerElite
