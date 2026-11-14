// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/hud_header.h"
#include "debug/log.h"
#include "game/game_date_text.h"
#include <algorithm>
#include <tuple>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect dateBounds{20, 3, 147, 15}, locationBounds{170, 3, 90, 15};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
} // namespace
struct HudHeader::State {
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    std::string locale;
    bool reference;
    ScriptCancellation cancellation;
    enum class Action { Select, Resume, Logoff };
    std::vector<std::shared_ptr<Button>> controls;
    std::array<std::array<Image, 3>, 5> images;
    std::weak_ptr<Button> ownedDialog;
    std::optional<RemoteText> date, location;
    std::optional<std::string> error;
    bool dispatching = false;
    std::uint32_t now = 0, lastDate = 0;
    std::string lastLocation;
    unsigned speed = 0;
    bool failed = false, cancelled = false, logoff = false;
    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, ButtonManager &manager,
          MessageBox &dialogs, GameSession &owner, std::string language, bool force, ScriptCancellation token)
        : data(runtime), content(&packs), fonts(&faces), buttons(&manager), messages(&dialogs), session(&owner),
          locale(std::move(language)), reference(!force && locale == "en"), cancellation(std::move(token)) {}
    ~State() {
        closeOwned();
        for (const auto &button : controls)
            buttons->remove(button);
    }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    void closeOwned() {
        if (auto title = ownedDialog.lock(); title && buttons->contains(title))
            messages->close();
        ownedDialog.reset();
    }
    RemoteText label(CatalogSelection selection, SDL_Rect bounds) const {
        const bool legacy = reference && selection.provider == "org.hackerelite.base" &&
                            selection.message.locale == "en" &&
                            std::all_of(selection.message.text.begin(), selection.message.text.end(),
                                        [](unsigned char c) { return c < 128; });
        RemoteText text{selection.message.text, RemoteTextStyle::Button, FontRole::Small, bounds, legacy, {}, {}};
        if (legacy) {
            text.lines = {text.text};
            fonts->get(FontRole::Small).layoutLegacy(text.text);
        } else {
            text.shaped = prepareTextLine(data, text.text, selection.message.locale, "hud.header", *fonts, bounds,
                                          FontRole::Small);
            text.shaped->alignment = TextAlignment::Center;
        }
        return text;
    }
    void refresh(const SessionState &model) {
        if (!model.date || model.speed > 4 || model.route.empty())
            throw std::runtime_error("HUD requires a supported session");
        const auto &address = model.connected ? model.route.back() : model.route.front();
        speed = model.speed;
        if (date && location && lastDate == model.date && lastLocation == address)
            return;
        auto nextDate = date, nextLocation = location;
        if (!date || lastDate != model.date)
            nextDate = label(formatGameDate(content->catalogs(), locale, GameDate(model.date)).longText, dateBounds);
        if (!location || lastLocation != address)
            nextLocation =
                label({{address, "", locale, false}, "org.hackerelite.base", "org.hackerelite.base"}, locationBounds);
        date = std::move(nextDate);
        location = std::move(nextLocation);
        lastDate = model.date;
        lastLocation = address;
        speed = model.speed;
        if (auto button = buttons->get("hud_date"))
            button->caption = date->text;
        if (auto button = buttons->get("hud_location"))
            button->caption = location->text;
    }
    void act(Action action, const std::weak_ptr<State> &weak, unsigned value = 1) {
        if (stopped() || failed || !session->state())
            return;
        if (messages->visible() && action != Action::Resume)
            return;
        if (dispatching)
            throw std::logic_error("HUD callback is already running");
        dispatching = true;
        struct Dispatch {
            State &state;
            explicit Dispatch(State &value) : state(value) {}
            Dispatch(const Dispatch &) = delete;
            Dispatch &operator=(const Dispatch &) = delete;
            ~Dispatch() { state.dispatching = false; }
        } dispatch(*this);
        try {
            if (action == Action::Logoff) {
                logoff = true;
                return;
            }
            if (action == Action::Resume) {
                closeOwned();
                value = 1;
            } else if (value == 0) {
                auto title = content->catalogs().lookup(locale, "org.hackerelite.base:hud.pause.title");
                auto body = content->catalogs().lookup(locale, "org.hackerelite.base:hud.pause.body");
                auto resume = [weak] {
                    if (auto state = weak.lock())
                        state->act(Action::Resume,weak);
                };
                if (stopped() || !messages->show(title,body,now,resume))
                    return;
                ownedDialog = buttons->get("msgbox_title");
                try {
                    buttons->get("msgbox_title")->on(PointerAction::Up,[resume](Button &) { resume(); });
                } catch (...) {
                    closeOwned();
                    throw;
                }
            }
            const auto previousSpeed = session->state()->speed;
            session->state()->speed = value;
            if (previousSpeed != value)
                HE_DEBUG(2, Debug::Component::World, "Game speed changed previous=%u current=%u", previousSpeed, value);
            speed = value;
        } catch (const std::exception &failure) {
            if (stopped())
                return;
            failed = true;
            error = failure.what();
            closeOwned();
            if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                               content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"),now))
                ownedDialog = buttons->get("msgbox_title");
        }
    }

};
HudHeader::HudHeader(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                     ButtonManager &buttons, MessageBox &messages, GameSession &session, const SessionState &initial,
                     const Resources &resources, bool force, ScriptCancellation cancellation) {
    for (const auto id : {"hud_mainmenu", "hud_topleftclick", "hud_date", "hud_location", "hud_speed 0", "hud_speed 1",
                          "hud_speed 2", "hud_speed 3"})
        if (buttons.get(id))
            throw std::runtime_error("HUD controls are already registered");
    _state = std::make_shared<State>(data, content, fonts, buttons, messages, session, locale, force,
                                     std::move(cancellation));
    _state->controls.reserve(8);
    for (unsigned i = 0; i < 5; ++i)
        for (unsigned j = 0; j < 3; ++j) {
            const std::string path = "graphics/" +
                                     (i == 0 ? std::string("close") : "hud/speed" + std::to_string(i - 1)) +
                                     std::array{".tif", "_h.tif", "_c.tif"}[j];
            _state->images[i][j] = decodeTiff(resources.read(path), path);
            _state->images[i][j].setAlpha(0.85f);
        }
    _state->refresh(initial);
    const std::weak_ptr<State> weak = _state;
    const auto add = [&](std::string id, SDL_Rect bounds, std::string key) {
        const auto tip = content.catalogs().lookup(locale, "org.hackerelite.base:hud." + key).message.text;
        buttons.validateTooltip(tip);
        auto control = buttons.add(std::move(id), bounds);
        _state->controls.push_back(control);
        control->tooltip = tip;
        return control;
    };
    for (const auto id : {"hud_mainmenu", "hud_topleftclick"}) {
        auto control = add(id, std::string_view(id) == "hud_mainmenu" ? SDL_Rect{3, 4, 13, 13} : SDL_Rect{0, 0, 3, 3},
                           "logoff.tooltip");
        control->on(PointerAction::Up, [weak](Button &) {
            if (auto state = weak.lock())
                state->act(State::Action::Logoff,weak);
        });
    }
    for (const auto &[id, bounds, key] : std::array{std::tuple{"hud_date", dateBounds, "date.tooltip"},
                                                    std::tuple{"hud_location", locationBounds, "location.tooltip"}}) {
        auto control = add(id, bounds, key);
        for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            control->on(action, {});
    }
    for (unsigned i = 0; i < 4; ++i) {
        auto control = add("hud_speed " + std::to_string(i), {263 + static_cast<int>(i) * 17, 3, 15, 15},
                           std::string("speed.") + std::array{"paused", "normal", "fast", "veryfast"}[i] + ".tooltip");
        control->on(PointerAction::Up, [weak, i](Button &) {
            if (auto state = weak.lock()) {
                state->act(State::Action::Select,weak,i);
            }
        });
    }
    buttons.get("hud_date")->caption = _state->date->text;
    buttons.get("hud_location")->caption = _state->location->text;
}
HudHeader::~HudHeader() { cancel(); }
void HudHeader::cancel() {
    _state->cancelled = true;
    _state->logoff = false;
    _state->closeOwned();
    for (const auto &control : _state->controls)
        _state->buttons->remove(control);
}
void HudHeader::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void HudHeader::event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now) {
    if (!_state->stopped()) {
        _state->now = now;
        _state->buttons->event(renderer, event);
    }
}
void HudHeader::update(std::uint32_t now) {
    if (!_state->stopped()) {
        _state->now = now;
        if (auto model = _state->session->state(); model && model->speed)
            _state->refresh(*model);
    }
}
bool HudHeader::takeLogoffRequest() { return std::exchange(_state->logoff, false) && !_state->stopped(); }
std::optional<std::string> HudHeader::takeError() { return std::exchange(_state->error, {}); }
HudHeader::LocationPresentation HudHeader::prepareLocation(const SessionState &model) const {
    if (_state->stopped() || _state->failed || model.route.empty())
        throw std::runtime_error("HUD location is unavailable");
    auto address = model.connected ? model.route.back() : model.route.front();
    auto label = _state->label({{address, "", _state->locale, false}, "org.hackerelite.base", "org.hackerelite.base"},
                               locationBounds);
    return {std::move(label), address, address};
}
void HudHeader::publishLocation(LocationPresentation value) noexcept {
    _state->location = std::move(value.label);
    _state->lastLocation = std::move(value.address);
    if (auto button = _state->buttons->get("hud_location"))
        button->caption = std::move(value.caption);
}
HudHeaderView::HudHeaderView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const HudHeader &header)
    : _renderer(&renderer), _fonts(&fonts), _text(renderer, fonts, theme), _backgrounds(renderer, theme),
      _legacy(renderer, fonts.get(FontRole::Small)), _foreground(theme.color("DefaultText").rgb()) {
    for (unsigned i = 0; i < 5; ++i)
        for (unsigned j = 0; j < 3; ++j)
            _images[i][j] = std::make_unique<ImageTexture>(renderer, header._state->images[i][j]);
}
void HudHeaderView::draw(const HudHeader &header) {
    const auto &state = *header._state;
    if (state.fonts != _fonts)
        throw std::invalid_argument("HUD view requires its header's fonts");
    if (state.stopped())
        return;
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Clip {
        SDL_Renderer *renderer;
        bool enabled;
        SDL_Rect rect;
        ~Clip() { SDL_SetRenderClipRect(renderer, enabled ? &rect : nullptr); }
    } restore{_renderer, clipped, previous};
    const auto image = [&](std::string id, unsigned index, bool selected) {
        if (auto control = state.buttons->get(id)) {
            auto appearance = selected ? ButtonState::Pressed : state.buttons->state(control);
            check(SDL_SetRenderClipRect(_renderer, &control->bounds));
            _images[index][static_cast<unsigned>(appearance)]->draw(control->bounds.x, control->bounds.y,
                                                                    ImageDrawMode::Opaque);
        }
    };
    image("hud_mainmenu", 0, false);
    for (unsigned i = 0; i < 4; ++i)
        image("hud_speed " + std::to_string(i), i + 1,
              (state.session->state() ? state.session->state()->speed : state.speed) == i);
    for (const auto &label : {state.date, state.location})
        if (label) {
            check(SDL_SetRenderClipRect(_renderer, &label->bounds));
            _backgrounds.button(label->bounds, ButtonState::Normal);
            if (label->legacy) {
                const auto width = _fonts->get(FontRole::Small).layoutLegacy(label->text).width;
                _legacy.drawLegacy(label->text, label->bounds.x + label->bounds.w / 2 - width / 2,
                                   label->bounds.y + label->bounds.h / 2 + 2, _foreground);
            } else
                _text.draw(*label);
        }
}
} // namespace HackerElite
