// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/obituary_screen.h"
#include "ui/image_texture.h"
#include "ui/rating_labels.h"
#include "ui/remote_text.h"
#include "ui/tooltip.h"
#include <algorithm>
#include <array>
#include <bit>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view prefix = "org.hackerelite.base:obituary.";
constexpr SDL_Rect returnBounds{984, 728, 32, 32}, makersBounds{5, 5, 16, 16};
constexpr std::array<std::string_view, 16> awardKeys{"backfire",
                                                     "tracer",
                                                     "take_me_to_your_leader",
                                                     "arc_infiltration",
                                                     "counter_attack",
                                                     "maiden_flight",
                                                     "darwin",
                                                     "save_it_for_the_jury",
                                                     "shiny_hammer",
                                                     "grand_tour",
                                                     "mole",
                                                     "wargames",
                                                     "reserved12",
                                                     "reserved13",
                                                     "reserved14",
                                                     "reserved15"};
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
struct Caption {
    SDL_Rect bounds;
    FontRole role;
    std::string legacy;
    std::optional<TextBox> shaped;
    std::shared_ptr<Button> control;
};
struct Body {
    RemoteText text;
    std::shared_ptr<Button> control;
};
struct Icon {
    SDL_Rect bounds;
    std::shared_ptr<Button> control;
    std::array<std::unique_ptr<ImageTexture>, 3> images;
};
} // namespace
struct ObituaryScreen::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    ButtonManager *buttons;
    MessageBox *messages;
    SessionObituary obituary;
    std::weak_ptr<State> self;
    ImageTexture logo;
    RemoteTextPainter bodyPainter;
    RemoteText reason;
    std::shared_ptr<Button> reasonControl;
    std::array<std::unique_ptr<TextRenderer>, 3> text;
    std::vector<Caption> captions;
    std::vector<Icon> icons;
    TooltipView tooltips;
    MessageBoxView dialogs;
    QuicksaveBar quicksaves;
    std::uint32_t now;
    bool cancelled = false, returning = false;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, const SessionObituary &o,
          std::uint32_t time)
        : renderer(&r), shared(&s), buttons(&b), messages(&m), obituary(o), logo(r, s.assets->images[0]),
          bodyPainter(r, s.assets->fonts, s.assets->theme),
          reason(prepareRemoteText(s.data, s.assets->fonts, formatSessionTextSelection(*s.content, s.locale, o.reason),
                                   RemoteTextStyle::ClippedBody, {20, 240, 400, 50}, reference())),
          tooltips(r, s.assets->fonts, s.assets->theme), dialogs(r, s.assets->fonts, s.assets->theme),
          quicksaves(r, s, b, m, QuicksaveBar::Placement::Recovery), now(time) {
        if (!s.resources || o.uplink < 0 || std::size_t(o.uplink) >= RatingLabels::uplinkLabels.size() ||
            o.neuromancer < 0 || std::size_t(o.neuromancer) >= RatingLabels::neuromancerLabels.size())
            throw std::runtime_error("Unsupported obituary resources or ratings");
        for (unsigned i = 0; i < text.size(); ++i)
            text[i] = std::make_unique<TextRenderer>(r, s.assets->fonts.cascade(FontRole(i)));
        reasonControl = b.add("obituary_text", reason.bounds);
        reasonControl->caption = reason.text;
        caption("obituary_name", catalog("agent", {{"agent", o.handle}}), FontRole::Large, {20, 200, 200, 40});
        caption("obituary_financestext", catalog("finances"), FontRole::Medium, {20, 300, 140, 15});
        caption("obituary_uratingtext", catalog("uplink"), FontRole::Medium, {20, 320, 140, 15});
        caption("obituary_nratingtext", catalog("neuromancer"), FontRole::Medium, {20, 340, 140, 15});
        small("obituary_finances", catalog("credits", {{"credits", std::int64_t(o.money)}}), {190, 300, 100, 15});
        small("obituary_urating",
              s.content->catalogs().lookup(s.locale, "org.hackerelite.base:desktop.status." +
                                                         std::string(RatingLabels::uplinkLabels[o.uplink])),
              {190, 320, 100, 15});
        small("obituary_nrating",
              s.content->catalogs().lookup(s.locale, "org.hackerelite.base:desktop.status." +
                                                         std::string(RatingLabels::neuromancerLabels[o.neuromancer])),
              {190, 340, 100, 15});
        caption("obituary_specialmissions", catalog("awards"), FontRole::Medium, {20, 400, 120, 15});
        const auto mask = std::bit_cast<std::uint32_t>(o.specialMissions) & 0xffffu;
        small("obituary_numberoutof",
              catalog("awards.count", {{"completed", std::int64_t(std::popcount(mask))}, {"total", std::int64_t(12)}}),
              {190, 400, 120, 15});
        small("obituary_highsecurityhacks", catalog("high_security", {{"count", std::int64_t(o.highSecurityHacks)}}),
              {350, 300, 300, 15});
        small("obituary_systemsdestroyed", catalog("systems", {{"count", std::int64_t(o.systemsDestroyed)}}),
              {350, 320, 300, 15});
        small("obituary_livesruined", catalog("lives", {{"count", std::int64_t(o.livesRuined)}}), {350, 340, 300, 15});
        caption("obituary_score", catalog("score", {{"score", std::int64_t(o.score)}}), FontRole::Large,
                {360, 410, 200, 25});
    }
    bool reference() const { return !shared->localized && shared->locale == "en"; }
    CatalogSelection catalog(std::string_view key, const MessageArguments &args = {}) const {
        return shared->content->catalogs().format(shared->locale, std::string(prefix) + std::string(key), args);
    }
    void caption(std::string id, CatalogSelection selected, FontRole role, SDL_Rect bounds) {
        Caption value{bounds, role, {}, {}, buttons->add(std::move(id), bounds)};
        value.control->caption = selected.message.text;
        if (reference() && selected.provider == "org.hackerelite.base" && selected.message.locale == "en" &&
            std::all_of(selected.message.text.begin(), selected.message.text.end(),
                        [](unsigned char c) { return c < 128; })) {
            shared->assets->fonts.get(role).shapeRun(selected.message.text, {TextDirection::LeftToRight, "Latn", "en"});
            value.legacy = std::move(selected.message.text);
        } else {
            value.shaped =
                prepareTextLine(shared->data, selected.message.text, selected.message.locale, "obituary.caption",
                                shared->assets->fonts, {bounds.x + 10, bounds.y, bounds.w - 10, bounds.h}, role);
        }
        captions.push_back(std::move(value));
    }
    // Small fields use the native textbutton baseline and wrapping.
    void small(std::string id, const CatalogSelection &selected, SDL_Rect bounds) {
        auto text = prepareRemoteText(shared->data, shared->assets->fonts, selected, RemoteTextStyle::ClippedBody,
                                      bounds, reference());
        auto control = buttons->add(std::move(id), bounds);
        control->caption = selected.message.text;
        bodies.push_back({std::move(text), std::move(control)});
    }
    std::vector<Body> bodies;
    std::unique_ptr<ImageTexture> image(std::string_view path) {
        auto pixels = decodeTiff(shared->resources->read(path), path);
        pixels.setAlpha(.85f);
        return std::make_unique<ImageTexture>(*renderer, pixels);
    }
    void icon(std::string id, SDL_Rect bounds, std::string tooltip, std::string path, bool states) {
        Icon value{bounds, {}, {}};
        value.images[0] = image(path + ".tif");
        if (states) {
            value.images[1] = image(path + "_h.tif");
            value.images[2] = image(path + "_c.tif");
        }
        buttons->validateTooltip(tooltip);
        value.control = buttons->add(std::move(id), bounds);
        value.control->tooltip = std::move(tooltip);
        icons.push_back(std::move(value));
    }
    void start() {
        buttons->enableTooltips(shared->data, shared->assets->fonts, shared->locale, 768, reference());
        icon("obituary_mainmenu", returnBounds, catalog("return.tooltip").message.text, "graphics/mainmenu/exitgame",
             true);
        icons.back().control->on(PointerAction::Up, [weak = self](Button &) {
            if (auto s = weak.lock(); s && !s->cancelled)
                s->returning = true;
        });
        icon("pi", makersBounds, catalog("makers.tooltip").message.text, "graphics/mainmenu/pi", true);
        icons.back().control->on(PointerAction::Up, [weak = self](Button &) {
            if (auto s = weak.lock(); s && !s->cancelled)
                s->messages->show(s->shared->content->catalogs().lookup(
                                      s->shared->locale, "org.hackerelite.base:ui.action.unavailable.title"),
                                  s->catalog("makers.unavailable"), s->now);
        });
        const auto mask = std::bit_cast<std::uint32_t>(obituary.specialMissions);
        unsigned column = 0;
        for (unsigned i = 0; i < 16; ++i)
            if (mask & (1u << i)) {
                const auto title = catalog("award." + std::string(awardKeys[i])).message.text;
                icon("obituary_award " + std::to_string(i), {30 + int(column++) * 18, 420, 16, 16},
                     catalog("award.tooltip", {{"mission", title}}).message.text,
                     "graphics/awards/award" + std::to_string(i), false);
            }
    }
    void border(const std::shared_ptr<Button> &control, Rgb color, std::uint8_t opacity) {
        if (buttons->state(control) == ButtonState::Normal)
            return;
        check(SDL_SetRenderClipRect(renderer, &control->bounds));
        check(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND));
        check(SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, opacity));
        const auto &b = control->bounds;
        const SDL_FRect rectangle{float(b.x), float(b.y), float(b.w), float(b.h)};
        check(SDL_RenderRect(renderer, &rectangle));
    }
    void draw() {
        const auto background = shared->assets->theme.color("Background").rgb();
        check(SDL_SetRenderClipRect(renderer, nullptr));
        check(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE));
        check(SDL_SetRenderDrawColor(renderer, background.r, background.g, background.b, 255));
        check(SDL_RenderClear(renderer));
        logo.draw(342, 75, 425, 60, ImageDrawMode::Blend);
        bodyPainter.draw(reason);
        const auto textBorder = shared->assets->theme.color("TextBorder").rgb();
        border(reasonControl, textBorder, 255);
        for (const auto &body : bodies) {
            bodyPainter.draw(body.text);
            border(body.control, textBorder, 255);
        }
        for (const auto &part : captions) {
            check(SDL_SetRenderClipRect(renderer, &part.bounds));
            auto &painter = *text[std::size_t(part.role)];
            const auto baseline = part.bounds.y + 3 + part.bounds.h / 2;
            if (!part.shaped)
                painter.drawLegacy(part.legacy, part.bounds.x + 10, baseline, {255, 255, 255}, 217);
            else
                for (const auto &line : part.shaped->lines) {
                    const auto x =
                        line.rightToLeft ? part.bounds.x + part.bounds.w - line.right : part.bounds.x + 10 - line.left;
                    painter.drawShaped(line.shaped.runs, x, baseline, {255, 255, 255}, 217);
                }
            border(part.control, {255, 255, 255}, 217);
        }
        check(SDL_SetRenderClipRect(renderer, nullptr));
        for (const auto &part : icons) {
            const auto state = buttons->state(part.control);
            const auto index = state == ButtonState::Pressed ? 2 : state == ButtonState::Highlighted ? 1 : 0;
            const auto *picture = part.images[index] ? part.images[index].get() : part.images[0].get();
            picture->draw(part.bounds.x, part.bounds.y, part.bounds.w, part.bounds.h, ImageDrawMode::Blend);
        }
        quicksaves.draw();
        tooltips.draw(*buttons);
        dialogs.draw(*messages);
    }
};
ObituaryScreen::ObituaryScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, const SessionObituary &obituary,
                               std::uint32_t now)
    : messages(shared.data, buttons, shared.assets->fonts, shared.content->catalogs(), shared.locale, 1024, 768,
               shared.localized),
      _state(std::make_shared<State>(renderer, shared, buttons, messages, obituary, now)) {
    _state->self = _state;
    _state->start();
}
ObituaryScreen::~ObituaryScreen() {
    cancel();
}
void ObituaryScreen::cancel() {
    _state->cancelled = true;
    _state->returning = false;
    messages.close();
    buttons.clear();
}
void ObituaryScreen::event(const SDL_Event &event, std::uint32_t now) {
    if (_state->cancelled)
        return;
    _state->now = now;
    buttons.event(*_state->renderer, event);
}
void ObituaryScreen::update(std::uint32_t now) {
    if (_state->cancelled)
        return;
    _state->now = now;
    messages.update(now);
    buttons.updateTooltip(now);
}
void ObituaryScreen::draw() {
    if (!_state->cancelled)
        _state->draw();
}
bool ObituaryScreen::animating() const {
    return !_state->cancelled && (messages.animating() || buttons.tooltipAnimating());
}
bool ObituaryScreen::takeReturnRequest() {
    return std::exchange(_state->returning, false) && !_state->cancelled;
}
void ObituaryScreen::setQuicksaves(const QuicksaveSlots &slots) { _state->quicksaves.setSlots(slots); }
std::optional<QuicksaveBar::RecoverySlot> ObituaryScreen::takeQuicksaveRequest() {
    return _state->cancelled ? std::nullopt : _state->quicksaves.takeRecoveryRequest();
}
} // namespace HackerElite
