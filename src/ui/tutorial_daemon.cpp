// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/tutorial_daemon.h"
#include "resources/image.h"
#include "ui/caption_reveal.h"
#include "ui/task_window_movement.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
enum class Intent { None, Title, Next, Skip, Close, Desktop, Hack, Future };
constexpr std::array names{"tutorial_title",   "tutorial_skip",          "tutorial_close",   "tutorial_text",
                           "tutorial_next",    "tutorial_part1button 1", "tutorial_part1 1", "tutorial_part2button 2",
                           "tutorial_part2 2", "tutorial_part3button 3", "tutorial_part3 3"};
constexpr std::array rects{SDL_Rect{200, 400, 235, 13}, SDL_Rect{435, 400, 40, 13}, SDL_Rect{475, 400, 13, 13},
                           SDL_Rect{200, 413, 288, 50}, SDL_Rect{447, 447, 40, 15}, SDL_Rect{210, 415, 80, 14},
                           SDL_Rect{290, 415, 190, 14}, SDL_Rect{210, 431, 80, 14}, SDL_Rect{290, 431, 190, 14},
                           SDL_Rect{210, 447, 80, 14},  SDL_Rect{290, 447, 150, 14}};
std::uint32_t revealDuration(std::string_view id) {
    constexpr std::array<std::pair<std::string_view, std::uint32_t>, 28> shorter{{
        {"desktop.memory.open", 1000},     {"desktop.status.open", 1000},       {"desktop.finance.open", 1000},
        {"desktop.finance.balance", 2000}, {"desktop.location", 2000},          {"desktop.map.open", 2000},
        {"desktop.mail.open", 2000},       {"desktop.mail.open-generic", 2000}, {"hack.connection.disconnect", 1000},
        {"hack.connection.opening", 2000}, {"hack.software.open-menu", 1000},   {"hack.route.disconnect", 1000},
        {"hack.route.map", 1000},          {"hack.connection.bypass", 1000},    {"hack.password.start", 1000},
        {"hack.files.copier-start", 1500}, {"hack.files.target", 1500},         {"hack.files.pickup", 1000},
        {"hack.files.store", 1500},        {"hack.connection.leave", 1500},     {"hack.mission.reply", 1000},
        {"hack.mission.send", 1000},       {"hack.mission.complete", 1500},     {"future.internal.login", 1000},
        {"future.missions.close", 1000},   {"future.help.open", 1000},          {"future.help.close", 1000},
        {"future.gateway.open", 1000},
    }};
    constexpr std::string_view prefix = "hacker-elite:tutorial.";
    if (id.starts_with(prefix))
        for (const auto &[name, duration] : shorter)
            if (id.substr(prefix.size()) == name) return duration;
    return 3000;
}
} // namespace
struct TutorialDaemon::State : std::enable_shared_from_this<State> {
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string language, const FontSet &f,
          const Theme &theme, ButtonManager &b, GameSession &s, TaskHandle h, bool localized,
          TaskWindowActionHandler route)
        : renderer(r), data(d), content(c), locale(std::move(language)), fonts(f), buttons(b), session(s), handle(h),
          routeAction(std::move(route)), sessionRevision(s.revision()), reference(!localized && locale == "en"), painter(r, f, theme),
          backgrounds(r, theme),
          panel(r, makeButtonBackground(288, 50, {8.f / 255, 20.f / 255, 0}, {8.f / 255, 20.f / 255, 124.f / 255})) {}
    SDL_Renderer &renderer;
    const IcuData &data;
    const ContentSet &content;
    std::string locale;
    const FontSet &fonts;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    TaskWindowActionHandler routeAction;
    std::uint64_t sessionRevision, outcomeRevision = 0;
    bool reference, cancelled = false, menu = false, canContinue = false;
    TaskWindowMovement movement;
    Intent pending = Intent::None;
    std::optional<std::string> error;
    std::array<std::shared_ptr<Button>, 11> controls;
    std::array<RemoteText, 11> labels;
    std::array<std::string, 3> menuTips;
    std::array<std::weak_ptr<Button>, maxTutorialHints> hintButtons;
    std::array<std::unique_ptr<ImageTexture>, 3> close;
    std::unique_ptr<CaptionReveal> reveal;
    CatalogSelection narrative;
    RemoteText body;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    ImageTexture panel;
    bool live() const {
        return !cancelled && session.revision() == sessionRevision && session.state() &&
               session.state()->bootComplete && session.tasks() && session.tasks()->active() &&
               session.tutorial(handle);
    }
    CatalogSelection catalog(std::string_view key) const {
        return content.catalogs().lookup(locale, "hacker-elite:tutorial.ui." + std::string(key));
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
        if (i == 0) {
            controls[i]->on(PointerAction::Down, [weak](Button &b) {
                if (auto s = weak.lock(); s && s->live()) {
                    s->buttons.press(s->buttons.get(b.id()));
                    if (const auto pointer = s->buttons.pointerPosition(); pointer && s->session.state()->speed)
                        s->movement.press(*pointer, {s->labels[0].bounds.x - 1, s->labels[0].bounds.y - 1});
                }
            });
        }
        if (i == 4) {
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
    void create(std::size_t i, Intent intent) {
        const auto id = std::string(names[i]) + " " + std::to_string(handle.instance);
        if (buttons.get(id))
            throw std::runtime_error("Tutorial controls already registered");
        controls[i] = buttons.add(id, labels[i].bounds);
        controls[i]->caption = labels[i].text;
        if (i >= 5)
            controls[i]->tooltip = menuTips[(i - 5) / 2];
        bind(i, intent);
    }
    void menuControls(bool visible) {
        if (visible == menu)
            return;
        if (visible) {
            try {
                for (std::size_t i = 5; i < controls.size(); ++i)
                    create(i, i < 7 ? Intent::Desktop : i < 9 ? Intent::Hack : Intent::Future);
            } catch (...) {
                for (std::size_t i = 5; i < controls.size(); ++i)
                    buttons.remove(controls[i]);
                throw;
            }
        } else
            for (std::size_t i = 5; i < controls.size(); ++i) {
                buttons.remove(controls[i]);
                controls[i].reset();
            }
        menu = visible;
    }
    void moveTo(SDL_Point origin) {
        const int x = origin.x, y = origin.y;
        const SDL_Point translation{x + 1 - labels[0].bounds.x, y + 1 - labels[0].bounds.y};
        constexpr std::array positions{SDL_Point{1, 1},    SDL_Point{236, 1}, SDL_Point{276, 1}, SDL_Point{1, 13},
                                       SDL_Point{247, 47}, SDL_Point{10, 15}, SDL_Point{90, 15}, SDL_Point{10, 31},
                                       SDL_Point{90, 31},  SDL_Point{10, 47}, SDL_Point{90, 47}};
        for (std::size_t i = 0; i < labels.size(); ++i) {
            auto &text = labels[i];
            const int offsetY = i == 4 ? labels[3].bounds.h - 3 : positions[i].y;
            const int dx = movement.dragging() ? translation.x : x + positions[i].x - text.bounds.x;
            const int dy = movement.dragging() ? translation.y : y + offsetY - text.bounds.y;
            text.bounds.x += dx;
            text.bounds.y += dy;
            if (text.shaped) {
                text.shaped->bounds.x += dx;
                text.shaped->bounds.y += dy;
                if (text.shaped->baseline)
                    *text.shaped->baseline += dy;
            }
            if (controls[i]) {
                controls[i]->bounds = text.bounds;
                buttons.bringToFront(controls[i]->id());
            }
        }
        body.bounds = labels[3].bounds;
    }
    RemoteText bodyText(std::string text) const {
        auto selected = narrative;
        selected.message.text = std::move(text);
        return prepareRemoteText(data, fonts, selected, RemoteTextStyle::LocalText, labels[3].bounds, reference);
    }
    void resizeBody(int height) {
        labels[3].bounds.h = height;
        if (controls[3])
            controls[3]->bounds = labels[3].bounds;
        auto &next = labels[4];
        const int delta = labels[3].bounds.y + height - 16 - next.bounds.y;
        next.bounds.y += delta;
        if (next.shaped) {
            next.shaped->bounds.y += delta;
            if (next.shaped->baseline)
                *next.shaped->baseline += delta;
        }
        if (controls[4])
            controls[4]->bounds = next.bounds;
    }
    void setHints(const TutorialLesson &lesson) {
        constexpr std::array<std::string_view, 25> controlIds{"",
                                                              "hud_hardware",
                                                              "hud_memory",
                                                              "hud_status",
                                                              "hud_finance",
                                                              "hud_sendmail",
                                                              "hud_software",
                                                              "hud_date",
                                                              "hud_location",
                                                              "hud_speed 0",
                                                              "hud_speed 1",
                                                              "hud_speed 2",
                                                              "hud_speed 3",
                                                              "svb_priority_mask 0",
                                                              "worldmap_smallmap",
                                                              "worldmap_close",
                                                              "hud_message 0",
                                                              "hud_mission 0",
                                                              "mission_close",
                                                              "worldmap_connect",
                                                              "",
                                                              "svb_increase 2",
                                                              "mission_reply",
                                                              "sendmail_file",
                                                              "sendmail_send"};
        hintButtons = {};
        for (std::size_t i = 0; i < lesson.hints.size(); ++i) {
            const auto hint = lesson.hints[i];
            if (hint == TutorialHint::WelcomeContinue) {
                const auto &route = session.state()->route;
                if (session.state()->connected && !route.empty())
                    hintButtons[i] = buttons.get("messagescreen_click 1 " + route.back());
            } else
                hintButtons[i] =
                    hint == TutorialHint::Body ? controls[3] : buttons.get(controlIds[static_cast<std::size_t>(hint)]);
        }
    }
    bool visibleHint(const std::shared_ptr<Button> &button) const {
        return button && button->bounds.w > 0 && button->bounds.h > 0 && buttons.contains(button);
    }
    void synchronize(std::uint32_t now) {
        const auto &snapshot = *session.tutorial(handle);
        if (snapshot.revision != outcomeRevision) {
            if (snapshot.lesson) {
                const auto &lesson = *snapshot.lesson;
                auto bounds = labels[3].bounds;
                bounds.h = 200;
                const auto prepared =
                    prepareRemoteText(data, fonts, lesson.narrative, RemoteTextStyle::LocalText, bounds, reference);
                // Translations may need a taller panel; keep reference English at
                // native geometry.
                int height = 50;
                if (prepared.shaped) {
                    const auto &box = *prepared.shaped;
                    height = std::max(height, std::max(10, box.above) + box.below +
                                                  static_cast<int>(box.lines.size() - 1) * box.lineHeight);
                    if (height > 200)
                        throw std::runtime_error("Tutorial narrative exceeds its panel");
                }
                auto next =
                    std::make_unique<CaptionReveal>(data, reveal ? reveal->text() : catalog("starting").message.text);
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
                resizeBody(50);
                if (reveal)
                    reveal->cancel();
                canContinue = false;
            }
            outcomeRevision = snapshot.revision;
        }
        if (!menu && reveal) {
            reveal->update(now);
            body = bodyText(reveal->text());
            controls[3]->caption = reveal->text();
        }
    }
};
TutorialDaemon::TutorialDaemon(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
                               std::string locale, const FontSet &fonts, const Theme &theme, const Resources &resources,
                               ButtonManager &buttons, GameSession &session, TaskHandle handle, std::uint32_t now,
                               bool localized, std::optional<TutorialObservation> recreate,
                               TaskWindowActionHandler routeAction)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), fonts, theme, buttons, session, handle,
                                     localized, std::move(routeAction))) {
    auto &s = *_state;
    if (!s.live() || !s.routeAction)
        throw std::invalid_argument("Tutorial view requires a current task and action handler");
    constexpr std::array keys{"title",
                              "skip",
                              "close",
                              "starting",
                              "next",
                              "menu.one",
                              "menu.one.description",
                              "menu.two",
                              "menu.two.description",
                              "menu.three",
                              "menu.three.description"};
    for (std::size_t i = 0; i < s.labels.size(); ++i)
        s.labels[i] = s.label(s.catalog(keys[i]), rects[i], i >= 6 && i % 2 == 0);
    for (std::size_t i = 0; i < s.menuTips.size(); ++i) {
        s.menuTips[i] =
            s.catalog(std::array{"menu.one.tooltip", "menu.two.tooltip", "menu.three.tooltip"}[i]).message.text;
        buttons.validateTooltip(s.menuTips[i]);
    }
    for (std::size_t i = 0; i < 3; ++i) {
        const auto path = std::string("graphics/close") + (i == 0 ? "" : i == 1 ? "_h" : "_c") + ".tif";
        auto image = decodeTiff(resources.read(path), path);
        image.setAlpha(.85f);
        s.close[i] = std::make_unique<ImageTexture>(renderer, image);
    }
    try {
        constexpr std::array intents{Intent::Title, Intent::Skip, Intent::Close, Intent::None, Intent::Next};
        for (std::size_t i = 0; i < intents.size(); ++i)
            s.create(i, intents[i]);
        for (const auto &[i, key] : std::array<std::pair<std::size_t, std::string_view>, 4>{
                 {{0, "title.tooltip"}, {1, "skip.tooltip"}, {2, "close.tooltip"}, {4, "next.tooltip"}}}) {
            const auto tip = s.catalog(key).message.text;
            buttons.validateTooltip(tip);
            s.controls[i]->tooltip = tip;
        }
        for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            s.controls[3]->on(action, {});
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
std::optional<std::string> TutorialDaemon::takeError() { return std::exchange(_state->error, {}); }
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
bool TutorialDaemon::capturingPointer() const { return active() && _state->movement.capturing(); }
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
            pointer && s.movement.clickPending() && s.buttons.findAt(*pointer) == s.controls[0])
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
            s.movement.motion(*pointer, [&] { return s.routeAction(s.content, TaskWindowAction::Select); });
    }
}
void TutorialDaemon::update(std::uint32_t now, TutorialObservation observation) {
    auto &s = *_state;
    if (!s.live()) {
        s.retire();
        return;
    }
    try {
        switch (std::exchange(s.pending, Intent::None)) {
        case Intent::Title:
            if (s.routeAction(s.content, TaskWindowAction::Select)) s.movement.pickUp();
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
            if (s.routeAction(s.content, TaskWindowAction::Close)) {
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
        s.error = error.what();
        s.retire();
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
    const bool clipped = SDL_RenderClipEnabled(&s.renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(&s.renderer, &previous));
    struct Restore {
        SDL_Renderer &r;
        bool clipped;
        SDL_Rect rect;
        ~Restore() { SDL_SetRenderClipRect(&r, clipped ? &rect : nullptr); }
    } restore{s.renderer, clipped, previous};
    check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    const auto body = s.labels[3].bounds;
    s.panel.draw(body.x, body.y, body.w, body.h, ImageDrawMode::Opaque);
    check(SDL_SetRenderDrawColor(&s.renderer, 81, 138, 215, 255));
    const SDL_FRect border{float(body.x), float(body.y), float(body.w), float(body.h)};
    check(SDL_RenderRect(&s.renderer, &border));
    for (std::size_t i = 0; i < s.controls.size(); ++i) {
        if (!s.buttons.contains(s.controls[i]) || (i == 4 && !s.canContinue) || (i >= 5 && !s.menu))
            continue;
        const auto state = s.buttons.state(s.controls[i]);
        const auto rect = s.controls[i]->bounds;
        if (i == 2) {
            check(SDL_SetRenderClipRect(&s.renderer, nullptr));
            s.close[static_cast<unsigned>(state)]->draw(rect.x, rect.y, ImageDrawMode::Blend);
        } else if (i == 3) {
            if (!s.menu)
                s.painter.draw(s.body);
        } else {
            check(SDL_SetRenderClipRect(&s.renderer, nullptr));
            if (i < 5 || i % 2 == 1)
                s.backgrounds.button(rect, state);
            s.painter.draw(s.labels[i]);
        }
    }
}
} // namespace HackerElite
