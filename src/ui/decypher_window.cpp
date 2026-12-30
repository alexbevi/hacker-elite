// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/decypher_window.h"
#include "content/content_set.h"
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
} // namespace
struct DecypherWindow::State final : DecypherPresentation, std::enable_shared_from_this<State> {
    const ContentSet &base;
    std::shared_ptr<const ContentSet> accepted;
    std::unique_ptr<TaskProgressView> panel;
    std::unique_ptr<TaskProgressPolicy> policy;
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
    std::optional<std::array<PanelMotion, ControlCount>> movement;
    PointerFollow follow;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string l, const FontSet &f,
          const Resources &assets, ButtonManager &b, GameSession &s, TaskHandle h, std::uint32_t time,
          bool local, std::string view, std::function<std::shared_ptr<DecypherGrid>()> resolve,
          TaskWindowActionHandler route, std::shared_ptr<const ContentSet> selection)
        : base(c), accepted(std::move(selection)),
          panel(std::make_unique<TaskProgressView>(r, d, content(), std::move(l), f, b, local, std::move(view))),
          resources(assets), buttons(b), session(s), handle(h), revision(s.revision()), now(time),
          resolveGrid(std::move(resolve)), routeAction(std::move(route)) {}
    const ContentSet &content() const { return accepted ? *accepted : base; }
    static std::unique_ptr<TaskProgressPolicy> activatePolicy(const ContentSet &content) {
        return std::make_unique<TaskProgressPolicy>(content, "Decypher",
            TaskProgressPolicy::Capabilities{.extended = true, .motion = true});
    }
    std::array<SDL_Point, ControlCount> compose(TaskProgressView &view) {
        const auto weak = weak_from_this();
        view.compose(resources, std::to_string(handle.instance), "Decypher", {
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
    s.policy = s.activatePolicy(s.content());
    s.follow = composePointerFollow(s.content());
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
    auto policy = s.activatePolicy(*content);
    const auto follow = composePointerFollow(*content);
    auto movement = s.movement;
    if (s.positioned) {
        const SDL_Point anchorDelta{offsets[Title].x - s.offsets[Title].x, offsets[Title].y - s.offsets[Title].y};
        for (unsigned i = 0; i < ControlCount; ++i) {
            const SDL_Point delta{offsets[i].x - s.offsets[i].x - anchorDelta.x,
                                  offsets[i].y - s.offsets[i].y - anchorDelta.y};
            const auto previous = s.panel->controls()[i]->bounds;
            const auto position = offsetPanelPoint({previous.x, previous.y}, delta.x, delta.y);
            auto &bounds = next->controls()[i]->bounds;
            bounds.x = position.x;
            bounds.y = position.y;
            if (movement) (*movement)[i].translate(delta);
        }
    }

    s.panel = std::move(next);
    s.policy = std::move(policy);
    s.follow = follow;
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
            for (unsigned i = 0; i < ControlCount; ++i) {
                const auto p = (*s.movement)[i].position(now);
                s.panel->controls()[i]->bounds.x = p.x;
                s.panel->controls()[i]->bounds.y = p.y;
            }
            if (s.movement->front().finished(now)) s.movement.reset();
        }
        const auto &follow = s.session.state()->speed ? s.follow.running : s.follow.paused;
        if (!blocked && follow && s.session.tasks()->selected() == s.handle) {
            if (const auto p = s.buttons.pointerPosition()) {
                const auto origin = offsetPanelPoint(*p, follow->x, follow->y);
                s.movement.reset();
                s.moveTo(origin);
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
