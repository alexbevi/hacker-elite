// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/tutorial_daemon.h"
#include "app/view_arguments.h"
#include "ui/restore_clip.h"
#include "ui/view_image.h"
#include "ui/caption_reveal.h"
#include "ui/task_window_movement.h"
#include <algorithm>
#include <map>
#include <utility>

namespace HackerElite {
namespace {
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
enum class Intent { None, Title, Next, Skip, Close, Desktop, Hack, Future };
enum Role : std::size_t { Title, Skip, Close, Body, Next, MenuStart, RoleCount = MenuStart + 6 };
constexpr std::array<std::string_view, RoleCount> roles{"title", "skip", "close", "body", "next",
    "desktop", "desktop-description", "hack", "hack-description", "future", "future-description"};
constexpr std::array<std::string_view, 8> intents{"", "focus", "next", "skip", "close", "desktop", "hack", "future"};

std::size_t indexOf(const auto &names, std::string_view value) {
    const auto found = std::ranges::find(names, value);
    if (found == names.end()) throw std::runtime_error("Unknown tutorial control role or action");
    return std::size_t(found - names.begin());
}

bool descriptionRole(std::size_t role) {
    return role >= MenuStart && role % 2 == 0;
}

struct ControlSpec {
    std::string id, tooltip;
    Intent intent = Intent::None;
    SDL_Point follow{};
    std::optional<int> bodyBottomOffset;
};

enum class HintSource { Control, Body, Route };
struct HintTarget {
    HintSource source;
    std::string control;
};

ThemeColor channels(Rgb color) {
    return {color.r / 255.f, color.g / 255.f, color.b / 255.f};
}
} // namespace
struct TutorialDaemon::State : std::enable_shared_from_this<State> {
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string language, const FontSet &f,
          const Theme &t, const Resources &assets, ButtonManager &b, GameSession &s, TaskHandle h, bool local,
          std::string view, TaskWindowActionHandler route, std::shared_ptr<const ContentSet> selection)
        : renderer(r), data(d), base(c), accepted(std::move(selection)), locale(std::move(language)),
          target(std::move(view)), fonts(f), theme(t), resources(assets), buttons(b), session(s), handle(h),
          routeAction(std::move(route)), sessionRevision(s.revision()), localized(local),
          reference(!local && locale == "en"), painter(r, f, t), backgrounds(r, t) {}
    SDL_Renderer &renderer;
    const IcuData &data;
    const ContentSet &base;
    std::shared_ptr<const ContentSet> accepted;
    std::string locale, target, viewState;
    const FontSet &fonts;
    const Theme &theme;
    const Resources &resources;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    TaskWindowActionHandler routeAction;
    std::uint64_t sessionRevision, outcomeRevision = 0;
    bool localized, reference, positioned = false;
    bool cancelled = false, menu = false, canContinue = false;
    TaskWindowMovement movement;
    Intent pending = Intent::None;
    std::array<std::shared_ptr<Button>, RoleCount> controls;
    std::array<RemoteText, RoleCount> labels;
    std::array<ControlSpec, RoleCount> specs;
    std::map<TutorialHint, HintTarget> hints;
    int initialHeight = 0, maxHeight = 0;
    Rgb outline{};
    std::array<std::weak_ptr<Button>, maxTutorialHints> hintButtons;
    std::array<std::unique_ptr<ImageTexture>, 3> close;
    std::unique_ptr<CaptionReveal> reveal;
    CatalogSelection narrative;
    RemoteText body;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::unique_ptr<ImageTexture> panel;
    const ContentSet &content() const { return accepted ? *accepted : base; }
    void compose();
    bool live() const {
        return !cancelled && session.revision() == sessionRevision && session.state() &&
               session.state()->bootComplete && session.tasks() && session.tasks()->active() &&
               session.tutorial(handle);
    }
    RemoteText label(CatalogSelection value, SDL_Rect bounds, bool description = false) const {
        if (value.message.text.find_first_of("\r\n\v\f") != std::string::npos)
            throw std::runtime_error("Tutorial control captions must be single lines");
        const bool legacy = reference && value.provider == "hacker-elite" && value.message.locale == "en" &&
                            std::ranges::all_of(value.message.text, [](unsigned char c) { return c < 128; });
        RemoteText text{value.message.text,
                        description ? RemoteTextStyle::LocalText : RemoteTextStyle::Button,
                        FontRole::Small,
                        bounds,
                        legacy,
                        {value.message.text},
                        {}};
        if (legacy)
            fonts.get(FontRole::Small).layoutLegacy(text.text);
        else {
            const auto region = description ? SDL_Rect{bounds.x + 10, bounds.y, bounds.w - 10, bounds.h} : bounds;
            text.shaped = prepareTextLine(data, text.text, value.message.locale, "tutorial.control", fonts, region,
                                          FontRole::Small);
            text.shaped->alignment = description ? TextAlignment::Start : TextAlignment::Center;
            if (description)
                text.shaped->baseline = bounds.y + std::max(10, text.shaped->above);
        }
        return text;
    }
    void retire() {
        if (cancelled)
            return;
        cancelled = true;
        pending = Intent::None;
        movement = {};
        hintButtons = {};
        if (reveal)
            reveal->cancel();
        for (const auto &control : controls)
            buttons.remove(control);
    }
    void bind(std::size_t i, Intent intent) {
        const auto weak = weak_from_this();
        controls[i]->on(PointerAction::Up, [weak, intent](Button &) {
            if (auto s = weak.lock(); s && s->live() && (intent != Intent::Next || s->canContinue) &&
                                      (intent != Intent::Title || !s->movement.dragging()))
                s->pending = intent;
        });
        if (i == Title && intent == Intent::Title) {
            controls[i]->on(PointerAction::Down, [weak](Button &b) {
                if (auto s = weak.lock(); s && s->live()) {
                    s->buttons.press(s->buttons.get(b.id()));
                    if (const auto pointer = s->buttons.pointerPosition(); pointer && s->session.state()->speed)
                        s->movement.press(*pointer, {s->labels[Title].bounds.x - 1, s->labels[Title].bounds.y - 1});
                }
            });
        }
        if (intent == Intent::Next) {
            controls[i]->on(PointerAction::Down, [weak](Button &b) {
                if (auto s = weak.lock(); s && s->live() && s->canContinue)
                    s->buttons.press(s->buttons.get(b.id()));
            });
            controls[i]->on(PointerAction::Move, [weak](Button &b) {
                if (auto s = weak.lock(); s && s->live() && s->canContinue)
                    s->buttons.hover(s->buttons.get(b.id()), static_cast<std::uint32_t>(SDL_GetTicks()));
            });
        }
    }
    void create(std::size_t i) {
        const auto &spec = specs[i];
        if (buttons.get(spec.id))
            throw std::runtime_error("Tutorial controls already registered");
        controls[i] = buttons.add(spec.id, labels[i].bounds);
        controls[i]->caption = labels[i].text;
        controls[i]->tooltip = spec.tooltip;
        if (spec.intent != Intent::None) {
            bind(i, spec.intent);
        } else {
            for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                controls[i]->on(action, {});
        }
    }
    void menuControls(bool visible) {
        if (visible == menu)
            return;
        if (visible) {
            try {
                for (std::size_t i = MenuStart; i < controls.size(); ++i)
                    create(i);
            } catch (...) {
                for (std::size_t i = MenuStart; i < controls.size(); ++i)
                    buttons.remove(controls[i]);
                throw;
            }
        } else
            for (std::size_t i = MenuStart; i < controls.size(); ++i) {
                buttons.remove(controls[i]);
                controls[i].reset();
            }
        menu = visible;
    }
    void translateControl(std::size_t i, SDL_Point delta) {
        auto &text = labels[i];
        text.bounds.x += delta.x;
        text.bounds.y += delta.y;
        if (text.shaped) {
            text.shaped->bounds.x += delta.x;
            text.shaped->bounds.y += delta.y;
            if (text.shaped->baseline) *text.shaped->baseline += delta.y;
        }
        if (controls[i]) controls[i]->bounds = text.bounds;
    }
    void moveTo(SDL_Point origin) {
        positioned = true;
        const int x = origin.x, y = origin.y;
        const SDL_Point translation{x + 1 - labels[Title].bounds.x, y + 1 - labels[Title].bounds.y};
        for (std::size_t i = 0; i < labels.size(); ++i) {
            const auto bounds = labels[i].bounds;
            const auto offset = specs[i].follow;
            const int growth = specs[i].bodyBottomOffset ? labels[Body].bounds.h - initialHeight : 0;
            translateControl(i, movement.dragging() ? translation :
                SDL_Point{x + offset.x - bounds.x, y + offset.y + growth - bounds.y});
            if (controls[i]) buttons.bringToFront(controls[i]->id());
        }
        body.bounds = labels[Body].bounds;
    }
    RemoteText bodyText(std::string text) const {
        auto selected = narrative;
        selected.message.text = std::move(text);
        return prepareRemoteText(data, fonts, selected, RemoteTextStyle::LocalText, labels[Body].bounds, reference);
    }
    void resizeBody(int height) {
        labels[Body].bounds.h = height;
        if (controls[Body])
            controls[Body]->bounds = labels[Body].bounds;
        const int bottom = labels[Body].bounds.y + height;
        for (std::size_t i = 0; i < specs.size(); ++i) {
            if (const auto offset = specs[i].bodyBottomOffset)
                translateControl(i, {0, bottom + *offset - labels[i].bounds.y});
        }
    }
    void setHints(const TutorialLesson &lesson) {
        hintButtons = {};
        for (std::size_t i = 0; i < lesson.hints.size(); ++i) {
            const auto binding = hints.find(lesson.hints[i]);
            if (binding == hints.end()) continue;
            const auto &target = binding->second;
            switch (target.source) {
            case HintSource::Body:
                hintButtons[i] = controls[Body];
                break;
            case HintSource::Control:
                hintButtons[i] = buttons.get(target.control);
                break;
            case HintSource::Route: {
                const auto &route = session.state()->route;
                if (session.state()->connected && !route.empty())
                    hintButtons[i] = buttons.get(target.control + " " + route.back());
                break;
            }
            }
        }
    }
    std::uint32_t revealDuration(std::string_view id) const {
        std::optional<int> millis;
        using enum ScriptKind;
        const std::array<ScriptValue, 2> args{viewState, std::string(id)};
        const auto result = content().invokeView(target, "handle", args, {
            {"reveal", {Integer}, Nil, [&](auto a) -> ScriptValue {
                if (millis) throw std::runtime_error("Duplicate tutorial reveal duration");
                millis = ViewArguments::number(a[0], 0, 60000);
                return {};
            }},
        });
        if (result != "lesson" || !millis) throw std::runtime_error("Missing tutorial reveal duration");
        return std::uint32_t(*millis);
    }
    bool visibleHint(const std::shared_ptr<Button> &button) const {
        return button && button->bounds.w > 0 && button->bounds.h > 0 && buttons.contains(button);
    }
    void synchronize(std::uint32_t now) {
        const auto &snapshot = *session.tutorial(handle);
        if (snapshot.revision != outcomeRevision) {
            if (snapshot.lesson) {
                const auto &lesson = *snapshot.lesson;
                auto bounds = labels[Body].bounds;
                bounds.h = maxHeight;
                const auto prepared =
                    prepareRemoteText(data, fonts, lesson.narrative, RemoteTextStyle::LocalText, bounds, reference);
                // Translations may need a taller panel; keep reference English at
                // native geometry.
                int height = initialHeight;
                if (prepared.shaped) {
                    const auto &box = *prepared.shaped;
                    height = std::max(height, std::max(10, box.above) + box.below +
                                                  static_cast<int>(box.lines.size() - 1) * box.lineHeight);
                    if (height > maxHeight)
                        throw std::runtime_error("Tutorial narrative exceeds its panel");
                }
                auto next =
                    std::make_unique<CaptionReveal>(data, reveal ? reveal->text() : labels[Body].text);
                next->start(lesson.narrative.message.text, now, revealDuration(lesson.id));
                menuControls(false);
                resizeBody(height);
                narrative = lesson.narrative;
                reveal = std::move(next);
                canContinue = lesson.canContinue;
                setHints(lesson);
            } else {
                menuControls(true);
                hintButtons = {};
                resizeBody(initialHeight);
                if (reveal)
                    reveal->cancel();
                canContinue = false;
            }
            outcomeRevision = snapshot.revision;
        }
        if (!menu && reveal) {
            reveal->update(now);
            body = bodyText(reveal->text());
            controls[Body]->caption = reveal->text();
        }
    }
};
void TutorialDaemon::State::compose() {
    auto &s = *this;
    const auto &content = s.content();
    s.viewState = content.invokeView(s.target, "open", {}, {});
    if (s.viewState.empty() || s.viewState.size() > 256) throw std::runtime_error("Invalid tutorial view state");

    using namespace ViewArguments;
    using enum ScriptKind;
    std::size_t imageBytes = 0;
    const std::array<ScriptValue, 2> args{s.viewState, std::to_string(handle.instance)};
    const auto result = content.invokeView(s.target, "compose", args, {
        {"control", {String, String, Integer, Integer, Integer, Integer, String, String, String}, Nil,
         [&](auto a) -> ScriptValue {
            const auto role = indexOf(roles, string(a[0]));
            auto &spec = s.specs[role];
            const auto &id = string(a[1]);
            if (!spec.id.empty() || id.empty() || id.size() > 256 || id.find('\0') != id.npos ||
                buttons.get(id) || std::ranges::any_of(s.specs, [&](const auto &other) { return other.id == id; }))
                throw std::runtime_error("Invalid or duplicate tutorial control");
            const auto bounds = region(a.subspan(2, 4));
            if (descriptionRole(role) && bounds.w <= 10) throw std::runtime_error("Tutorial description is too narrow");
            spec.id = id;
            spec.intent = static_cast<Intent>(indexOf(intents, string(a[7])));
            s.labels[role] = s.label(content.viewText(s.target, s.locale, string(a[6])), bounds, descriptionRole(role));
            const auto &key = string(a[8]);
            if (!key.empty()) {
                spec.tooltip = content.viewText(s.target, s.locale, key).message.text;
                buttons.validateTooltip(spec.tooltip);
            }
            return {};
        }},
        {"follow_adjustment", {String, Integer, Integer}, Nil, [&](auto a) -> ScriptValue {
            const auto role = indexOf(roles, string(a[0]));
            if (role == Title) throw std::runtime_error("Cannot adjust the tutorial drag anchor");
            s.specs[role].follow = {number(a[1], -1024, 1024), number(a[2], -768, 768)};
            return {};
        }},
        {"panel", {Integer, Integer, Integer, Integer}, Nil, [&](auto a) -> ScriptValue {
            if (s.panel || s.specs[Body].id.empty()) throw std::runtime_error("Invalid tutorial panel declaration");
            const auto bounds = s.labels[Body].bounds;
            s.initialHeight = bounds.h;
            s.maxHeight = number(a[0], bounds.h, 768);
            s.outline = packedColor(a[3]);
            s.panel = std::make_unique<ImageTexture>(renderer, makeButtonBackground(bounds.w, bounds.h,
                channels(packedColor(a[1])), channels(packedColor(a[2]))));
            return {};
        }},
        {"close_images", {String, String, String, Integer}, Nil, [&](auto a) -> ScriptValue {
            if (s.close.front()) throw std::runtime_error("Duplicate tutorial close artwork");
            const auto opacity = number(a[3], -1, 100);
            for (std::size_t i = 0; i < s.close.size(); ++i)
                s.close[i] = std::make_unique<ImageTexture>(renderer, loadViewImage(resources, string(a[i]), opacity, i, imageBytes));
            return {};
        }},
        {"hint", {String, String, String}, Nil, [&](auto a) -> ScriptValue {
            const auto hint = tutorialHint(string(a[0]));
            const auto &source = string(a[1]);
            const auto &control = string(a[2]);
            if (!hint || (source != "body" && source != "control" && source != "route") ||
                (source == "body" ? !control.empty() : control.empty()) || control.size() > 256 ||
                control.find('\0') != control.npos)
                throw std::runtime_error("Invalid tutorial hint declaration");
            const auto kind = source == "body" ? HintSource::Body : source == "control" ? HintSource::Control : HintSource::Route;
            if (!s.hints.emplace(*hint, HintTarget{kind, control}).second)
                throw std::runtime_error("Duplicate tutorial hint");
            return {};
        }},
    });
    if (result != "window" || !s.panel || !s.close.front() ||
        !std::ranges::all_of(s.specs, [](const auto &spec) { return !spec.id.empty(); }))
        throw std::runtime_error("Incomplete tutorial layout");

    const auto anchor = s.labels[Title].bounds;
    for (std::size_t i = 0; i < s.specs.size(); ++i) {
        const auto bounds = s.labels[i].bounds;
        s.specs[i].follow.x += bounds.x - anchor.x + 1;
        s.specs[i].follow.y += bounds.y - anchor.y + 1;
    }
    bool selectingAnchors = false;
    auto anchors = content.activateView("hacker-elite:tutorial-body-anchors", {
        {"follow_body_bottom", {String}, Nil, [&](auto args) -> ScriptValue {
            const auto role = indexOf(roles, string(args[0]));
            auto &offset = s.specs[role].bodyBottomOffset;
            if (!selectingAnchors || role == Title || role == Body || offset)
                throw std::runtime_error("Invalid tutorial body anchor");
            offset = s.labels[role].bounds.y - (s.labels[Body].bounds.y + s.initialHeight);
            return {};
        }},
    });
    selectingAnchors = true;
    if (!std::holds_alternative<std::monostate>(anchors->invoke("select")))
        throw std::runtime_error("Invalid tutorial body anchor selection");
    for (std::size_t i = 0; i < MenuStart; ++i) s.create(i);
}

TutorialDaemon::TutorialDaemon(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
                               std::string locale, const FontSet &fonts, const Theme &theme, const Resources &resources,
                               ButtonManager &buttons, GameSession &session, TaskHandle handle, std::uint32_t now,
                               bool localized, std::string target, std::optional<TutorialObservation> recreate,
                               TaskWindowActionHandler routeAction, FrameServices services,
                               std::shared_ptr<const ContentSet> accepted)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), fonts, theme, resources, buttons,
                                     session, handle, localized, std::move(target), std::move(routeAction), std::move(accepted))),
      _services(std::move(services)) {
    auto &s = *_state;
    if (!s.live() || !s.routeAction || !_services.observe || !_services.reportFailure)
        throw std::invalid_argument("Tutorial view requires a current task and window services");
    try {
        s.compose();
        if (recreate)
            session.tutorialEvent(handle, TutorialEvent::Recreate, *recreate);
        s.synchronize(now);
    } catch (...) {
        s.retire();
        throw;
    }
}
TutorialDaemon::~TutorialDaemon() { cancel(); }
TaskHandle TutorialDaemon::task() const { return _state->handle; }
bool TutorialDaemon::active() const { return _state->live(); }
bool TutorialDaemon::animating() const {
    return active() && !_state->menu &&
           ((_state->reveal && _state->reveal->active()) || std::ranges::any_of(_state->hintButtons,
               [this](const auto &hint) { return _state->visibleHint(hint.lock()); }));
}
std::string_view TutorialDaemon::layoutView() const { return _state->target; }
bool TutorialDaemon::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    return button && active() && std::ranges::find(_state->controls, button) != _state->controls.end();
}
void TutorialDaemon::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.live() || s.pending != Intent::None)
        throw std::runtime_error("Tutorial reload is inactive");

    std::vector<std::shared_ptr<Button>> previous;
    for (const auto &control : s.controls)
        if (s.buttons.contains(control)) previous.push_back(control);
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, previous);
    auto next = std::make_shared<State>(s.renderer, s.data, s.base, s.locale, s.fonts, s.theme, s.resources,
                                        s.buttons, s.session, s.handle, s.localized, s.target, s.routeAction,
                                        std::move(content));
    next->compose();
    next->synchronize(now);
    if (s.positioned) {
        const auto &anchor = s.labels[Title].bounds;
        next->moveTo({anchor.x - 1, anchor.y - 1});
    }
    if (!next->menu && next->outcomeRevision == s.outcomeRevision && s.reveal) {
        next->body = next->bodyText(s.reveal->text());
        next->controls[Body]->caption = s.reveal->text();
        next->reveal = std::move(s.reveal);
    }
    next->movement = s.movement;
    next->movement.release();
    s.retire();
    _state = std::move(next);
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}

void TutorialDaemon::cancel() {
    if (_state)
        _state->retire();
}
void TutorialDaemon::raise() {
    if (!active())
        return;
    for (const auto &control : _state->controls)
        if (_state->buttons.contains(control))
            _state->buttons.bringToFront(control->id());
}
bool TutorialDaemon::capturingPointer() const { return _state->movement.capturing(); }
void TutorialDaemon::pointerEvent(const SDL_Event &event, bool inputBlocked) {
    auto &s = *_state;
    if (!s.live())
        return;
    const auto window = SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer));
    const bool motion = event.type == SDL_EVENT_MOUSE_MOTION && event.motion.windowID == window;
    const bool release = event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.windowID == window &&
                         event.button.button == SDL_BUTTON_LEFT;
    const bool lostFocus = event.type == SDL_EVENT_WINDOW_FOCUS_LOST && event.window.windowID == window;
    const auto drop = [&] {
        if (s.movement.release() && s.session.tasks()->selected() == s.handle)
            s.session.tasks()->deselect();
    };
    if (inputBlocked || lostFocus || !s.session.state()->speed) {
        drop();
        return;
    }
    if (release) {
        if (const auto pointer = s.buttons.pointerPosition();
            pointer && s.movement.clickPending() && s.buttons.findAt(*pointer) == s.controls[Title])
            s.pending = Intent::Title;
        if (const auto origin =
                s.movement.destination(s.buttons.pointerPosition(), s.session.tasks()->selected() == s.handle);
            s.movement.dragging() && origin)
            s.moveTo(*origin);
        drop();
    } else if (motion) {
        if (!(event.motion.state & SDL_BUTTON_LMASK)) {
            drop();
            return;
        }
        if (const auto pointer = s.buttons.pointerPosition())
            s.movement.motion(*pointer, [&] { return s.routeAction(s.content(), TaskWindowAction::Select); });
    }
}
void TutorialDaemon::serviceUpdate(std::uint32_t now, bool) {
    auto &s = *_state;
    if (!s.live()) {
        s.retire();
        return;
    }
    try {
        const auto observation = _services.observe();
        switch (std::exchange(s.pending, Intent::None)) {
        case Intent::Title:
            if (s.routeAction(s.content(), TaskWindowAction::Select)) s.movement.pickUp();
            break;
        case Intent::Next:
            s.session.tutorialEvent(s.handle, TutorialEvent::Continue, observation);
            break;
        case Intent::Skip:
            s.session.tutorialEvent(s.handle, TutorialEvent::Skip, observation);
            break;
        case Intent::Desktop:
            s.session.tutorialEvent(s.handle, TutorialEvent::SelectDesktop, observation);
            break;
        case Intent::Hack:
            s.session.tutorialEvent(s.handle, TutorialEvent::SelectHack, observation);
            break;
        case Intent::Future:
            s.session.tutorialEvent(s.handle, TutorialEvent::SelectFuture, observation);
            break;
        case Intent::Close:
            if (s.routeAction(s.content(), TaskWindowAction::Close)) {
                s.retire();
                return;
            }
            break;
        case Intent::None:
            break;
        }
        if (const auto origin = s.movement.destination(
                s.buttons.pointerPosition(), s.session.tasks()->selected() == s.handle && s.session.state()->speed > 0))
            s.moveTo(*origin);
        s.synchronize(now);
    } catch (const std::exception &error) {
        s.retire();
        _services.reportFailure(error.what());
    }
}
void TutorialDaemon::appendHintBounds(std::vector<SDL_Rect> &bounds) const {
    if (!active()) return;
    for (const auto &hint : _state->hintButtons) {
        const auto button = hint.lock();
        if (_state->visibleHint(button) && !std::ranges::any_of(bounds,
                [&](const auto &rect) { return SDL_RectsEqual(&rect, &button->bounds); }))
            bounds.push_back(button->bounds);
    }
}
void TutorialDaemon::draw() {
    auto &s = *_state;
    if (!s.live())
        return;
    const RestoreClip clip(&s.renderer);
    check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    const auto body = s.labels[Body].bounds;
    s.panel->draw(body.x, body.y, body.w, body.h, ImageDrawMode::Opaque);
    check(SDL_SetRenderDrawColor(&s.renderer, s.outline.r, s.outline.g, s.outline.b, 255));
    const SDL_FRect border{float(body.x), float(body.y), float(body.w), float(body.h)};
    check(SDL_RenderRect(&s.renderer, &border));
    for (std::size_t i = 0; i < s.controls.size(); ++i) {
        if (!s.buttons.contains(s.controls[i]) || (i == Next && !s.canContinue) || (i >= MenuStart && !s.menu))
            continue;
        const auto state = s.buttons.state(s.controls[i]);
        const auto rect = s.controls[i]->bounds;
        if (i == Close) {
            check(SDL_SetRenderClipRect(&s.renderer, nullptr));
            s.close[static_cast<unsigned>(state)]->draw(rect.x, rect.y, ImageDrawMode::Blend);
        } else if (i == Body) {
            if (!s.menu)
                s.painter.draw(s.body);
        } else {
            check(SDL_SetRenderClipRect(&s.renderer, nullptr));
            if (!descriptionRole(i))
                s.backgrounds.button(rect, state);
            s.painter.draw(s.labels[i]);
        }
    }
}
} // namespace HackerElite
