// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/decypher_window.h"
#include "ui/task_progress_view.h"
#include "math/extended_float.h"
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
struct Movement {
    SDL_Point from, to;
    std::uint32_t started;
    float xRate, yRate;
};
SDL_Point translated(SDL_Point point, SDL_Point offset) {
    const auto x = std::int64_t(point.x) + offset.x;
    const auto y = std::int64_t(point.y) + offset.y;
    if (x < INT32_MIN || x > INT32_MAX || y < INT32_MIN || y > INT32_MAX)
        throw std::runtime_error("Decypher movement exceeds control coordinates");
    return {int(x), int(y)};
}
} // namespace
std::int32_t decypherProgressWidth(const DecypherState &state) {
    if (!state.required)
        return INT32_MIN;
    try {
        return ((ExtendedFloat::fromInteger(state.completed) / ExtendedFloat::fromInteger(state.required)) *
                ExtendedFloat::fromInteger(120))
            .truncate();
    } catch (const std::range_error &) {
        return INT32_MIN;
    }
}
struct DecypherWindow::State final : DecypherPresentation, std::enable_shared_from_this<State> {
    const ContentSet &base;
    std::shared_ptr<const ContentSet> accepted;
    std::unique_ptr<TaskProgressView> panel;
    const Resources &resources;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    std::uint64_t revision, serial = 0;
    std::uint32_t now;
    bool alive = true, selectRequested = false, closeRequested = false, positioned = false;
    std::function<std::shared_ptr<DecypherGrid>()> resolveGrid;
    TaskWindowActionHandler routeAction;
    std::array<SDL_Point, ControlCount> offsets;
    std::optional<std::array<Movement, ControlCount>> movement;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string l, const FontSet &f,
          const Resources &assets, ButtonManager &b, GameSession &s, TaskHandle h, std::uint32_t time,
          bool local, std::string view, std::function<std::shared_ptr<DecypherGrid>()> resolve,
          TaskWindowActionHandler route, std::shared_ptr<const ContentSet> selection)
        : base(c), accepted(std::move(selection)),
          panel(std::make_unique<TaskProgressView>(r, d, content(), std::move(l), f, b, local, std::move(view))),
          resources(assets), buttons(b), session(s), handle(h), revision(s.revision()), now(time),
          resolveGrid(std::move(resolve)), routeAction(std::move(route)) {}
    const ContentSet &content() const { return accepted ? *accepted : base; }
    std::array<SDL_Point, ControlCount> compose(TaskProgressView &view) {
        const auto weak = weak_from_this();
        constexpr std::array<std::string_view, 1> phases{"working"};
        view.compose(resources, std::to_string(handle.instance), "Decypher", phases, {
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
    bool active() const noexcept override {
        return alive && session.revision() == revision && session.tasks() && session.tasks()->active() &&
               session.decypher(handle) && panel->active();
    }
    void retire() noexcept {
        if (std::exchange(alive, false)) panel->remove();
    }
    std::shared_ptr<DecypherGrid> grid() const override { return active() ? resolveGrid() : nullptr; }
    std::unique_ptr<DecypherPresentationCommit> prepare(const DecypherChange &change) override {
        if (!active() || serial == UINT64_MAX)
            throw std::runtime_error("Decypher window is stale or exhausted");
        auto next = std::make_shared<std::unique_ptr<TaskProgressView::Caption>>();
        if (change.position)
            *next = panel->prepareCaption("working", now);
        const auto width = change.work ? decypherProgressWidth(change.after) : panel->controls()[Progress]->bounds.w;
        auto motion = movement;
        std::array<SDL_Rect, ControlCount> before;
        for (unsigned i = 0; i < ControlCount; ++i)
            before[i] = panel->controls()[i]->bounds;
        if (change.position) {
            const auto &p = *change.position;
            motion = std::array<Movement, ControlCount>{};
            for (unsigned i = 0; i < ControlCount; ++i) {
                const auto to = translated({p.x, p.y}, offsets[i]);
                const auto dx = std::int64_t(to.x) - before[i].x, dy = std::int64_t(to.y) - before[i].y;
                if (dx < INT32_MIN || dx > INT32_MAX || dy < INT32_MIN || dy > INT32_MAX)
                    throw std::runtime_error("Decypher movement displacement exhausted");
                (*motion)[i] = {{before[i].x, before[i].y}, to, now, float(dx) / 1000.f, float(dy) / 1000.f};
            }
        }
        const auto expected = serial;
        const auto sampled = now;
        const auto text = panel->controls()[Progress]->caption;
        const std::weak_ptr<State> weak = shared_from_this();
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
                                        [weak, next, width, motion, positioned = change.position.has_value(),
                                         retired = change.retired]() mutable {
                                            const auto self = weak.lock();
                                            self->panel->controls()[Progress]->bounds.w = width;
                                            self->movement = motion;
                                            self->positioned |= positioned;
                                            if (*next)
                                                self->panel->acceptCaption(std::move(*next));
                                            ++self->serial;
                                            if (retired)
                                                self->retire();
                                        });
    }
    void moveTo(SDL_Point point) noexcept {
        positioned = true;
        for (unsigned i = 0; i < ControlCount; ++i) {
            auto &bounds = panel->controls()[i]->bounds;
            bounds.x = point.x + offsets[i].x;
            bounds.y = point.y + offsets[i].y;
        }
    }
};
DecypherWindow::DecypherWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
                               std::string locale, const FontSet &fonts, const Resources &resources,
                               ButtonManager &buttons, GameSession &session, TaskHandle task,
                               std::uint32_t now, bool localized, std::string target,
                               std::function<std::shared_ptr<DecypherGrid>()> resolveGrid,
                               TaskWindowActionHandler routeAction, std::shared_ptr<const ContentSet> accepted)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), fonts, resources, buttons, session,
                                     task, now, localized, std::move(target), std::move(resolveGrid),
                                     std::move(routeAction), std::move(accepted))) {
    auto &s = *_state;
    if (!session.decypher(task) || !s.resolveGrid || !s.routeAction)
        throw std::runtime_error("Decypher task or context is unavailable");
    ButtonManager::Replacement replacement(buttons, {});
    s.offsets = s.compose(*s.panel);
    session.attachDecypher(task, _state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
DecypherWindow::~DecypherWindow() { _state->retire(); }
TaskHandle DecypherWindow::task() const { return _state->handle; }
bool DecypherWindow::active() const { return _state->active(); }
bool DecypherWindow::animating() const {
    return active() && (_state->movement || _state->panel->revealing());
}
std::string_view DecypherWindow::layoutView() const { return _state->panel->target(); }
bool DecypherWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    if (!button || !active()) return false;
    const auto &controls = _state->panel->controls();
    return std::ranges::find(controls, button) != controls.end();
}
void DecypherWindow::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    auto &s = *_state;
    if (!active() || s.selectRequested || s.closeRequested || s.serial == UINT64_MAX)
        throw std::runtime_error("Decypher reload is busy or inactive");

    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, s.panel->controls());
    auto next = s.panel->replacement(*content);
    const auto offsets = s.compose(*next);
    next->restorePresentation(*s.panel, now, false);
    auto movement = s.movement;
    if (s.positioned) {
        const SDL_Point anchorDelta{offsets[Title].x - s.offsets[Title].x, offsets[Title].y - s.offsets[Title].y};
        for (unsigned i = 0; i < ControlCount; ++i) {
            const SDL_Point delta{offsets[i].x - s.offsets[i].x - anchorDelta.x,
                                  offsets[i].y - s.offsets[i].y - anchorDelta.y};
            const auto previous = s.panel->controls()[i]->bounds;
            const auto position = translated({previous.x, previous.y}, delta);
            auto &bounds = next->controls()[i]->bounds;
            bounds.x = position.x;
            bounds.y = position.y;
            if (movement) {
                auto &motion = (*movement)[i];
                motion.from = translated(motion.from, delta);
                motion.to = translated(motion.to, delta);
            }
        }
    }

    s.panel = std::move(next);
    s.accepted = std::move(content);
    s.offsets = offsets;
    s.movement = movement;
    s.now = now;
    ++s.serial;
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}
void DecypherWindow::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void DecypherWindow::raise() {
    if (active()) _state->panel->raise();
}
void DecypherWindow::update(std::uint32_t now, bool blocked) {
    auto &s = *_state;
    s.now = now;
    if (!active()) {
        s.retire();
        return;
    }
    const bool close = std::exchange(s.closeRequested, false);
    const bool select = std::exchange(s.selectRequested, false);
    const bool canRoute = !blocked && s.serial != UINT64_MAX;
    if (canRoute && close && s.routeAction(s.content(), TaskWindowAction::Close)) {
        s.retire();
        return;
    }
    const bool selected = canRoute && select && s.routeAction(s.content(), TaskWindowAction::Select);
    try {
        if (s.serial == UINT64_MAX)
            throw std::runtime_error("Decypher window revision exhausted");
        ++s.serial;
        if (selected) {
            s.movement.reset();
            raise();
        }
        if (s.movement) {
            bool done = true;
            for (unsigned i = 0; i < ControlCount; ++i) {
                const auto &m = (*s.movement)[i];
                const auto elapsed = std::min(now - m.started, 1000u);
                const auto p = elapsed == 1000 ? m.to
                                               : SDL_Point{m.from.x + int(double(m.xRate) * elapsed),
                                                           m.from.y + int(double(m.yRate) * elapsed)};
                s.panel->controls()[i]->bounds.x = p.x;
                s.panel->controls()[i]->bounds.y = p.y;
                done = done && elapsed == 1000;
            }
            if (done)
                s.movement.reset();
        }
        if (!blocked && s.session.state()->speed && s.session.tasks()->selected() == s.handle) {
            if (const auto p = s.buttons.pointerPosition()) {
                s.movement.reset();
                s.moveTo({p->x + 3, p->y});
                raise();
            }
        }
        s.panel->advanceCaption(now);
    } catch (...) {
        s.retire();
        if (auto *tasks = s.session.tasks(); tasks && tasks->record(s.handle)) {
            try {
                if (tasks->active())
                    tasks->remove(s.handle, TaskRetirement::Failed);
                else
                    tasks->cancel();
            } catch (...) {
                tasks->cancel();
            }
        }
        throw;
    }
}
void DecypherWindow::draw() {
    if (active()) _state->panel->draw();
}
} // namespace HackerElite
