/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "ui/status_pane.h"
#include "ui/caption_reveal.h"
#include <algorithm>
#include <limits>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::array<std::string_view, 17> uplinkLabels{
    "rating.uplink.unregistered",
    "rating.uplink.registered",
    "rating.uplink.beginner",
    "rating.uplink.novice",
    "rating.uplink.confident",
    "rating.uplink.intermediate",
    "rating.uplink.skilled",
    "rating.uplink.experienced",
    "rating.uplink.knowledgeable",
    "rating.uplink.uber_skilled",
    "rating.uplink.professional",
    "rating.uplink.elite",
    "rating.uplink.mage",
    "rating.uplink.expert",
    "rating.uplink.veteran",
    "rating.uplink.techno_mage",
    "rating.uplink.terminal"};
constexpr std::array<std::string_view, 11> neuromancerLabels{
    "rating.neuromancer.morally_bankrupt",
    "rating.neuromancer.sociopathic",
    "rating.neuromancer.indiscriminate",
    "rating.neuromancer.notorious",
    "rating.neuromancer.untrustworthy",
    "rating.neuromancer.neutral",
    "rating.neuromancer.aggressive",
    "rating.neuromancer.single_minded",
    "rating.neuromancer.activist",
    "rating.neuromancer.anarchic",
    "rating.neuromancer.revolutionary"};
constexpr SDL_Rect panel{725, 187, 296, 480}, title{728, 190, 289, 15}, ratings{778, 227, 80, 20},
    uplink{728, 257, 291, 30}, neuromancer{728, 307, 291, 30}, criminal{778, 377, 80, 20}, legal{733, 407, 281, 60};
constexpr std::array ids{"localint_background",      "status_title",      "status_ratingstitle", "status_uplinkrating",
                         "status_neuromancerrating", "status_legaltitle", "status_legal"};
constexpr std::array bounds{panel, title, ratings, uplink, neuromancer, criminal, legal};
constexpr std::array<unsigned, 3> captionControls{3, 4, 6};
using Style = RemoteTextStyle;
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct Caption {
    CatalogSelection target;
    std::unique_ptr<CaptionReveal> reveal;
    RemoteText shown;
};
struct Page {
    RemoteText title, ratings, criminal;
    std::string closeTooltip;
    std::array<std::optional<Caption>, 3> captions;
};
} // namespace
struct StatusPane::State {
    const IcuData *data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    unsigned uplinkRating, neuromancerRating;
    std::string locale, agent;
    std::uint64_t revision;
    bool reference;
    ScriptCancellation cancellation;
    std::weak_ptr<State> self;
    std::array<std::shared_ptr<Button>, 7> controls;
    std::weak_ptr<Button> dialog;
    std::unique_ptr<Page> page;
    bool request = false;
    std::optional<std::string> error;
    std::uint32_t now;
    bool cancelled = false, failed = false;
    State(const IcuData &d, const ContentSet &c, const FontSet &f, ButtonManager &b, MessageBox &m, GameSession &s,
          std::string language, std::uint32_t time, bool localized, ScriptCancellation token)
        : data(&d), content(&c), fonts(&f), buttons(&b), messages(&m), session(&s),
          uplinkRating(s.state()->uplinkRating), neuromancerRating(s.state()->neuromancerRating),
          locale(std::move(language)), agent(s.state()->profile.registration.name), revision(s.revision()),
          reference(!localized && locale == "en"), cancellation(std::move(token)), now(time) {}
    ~State() { cancel(); }
    bool live() const {
        const auto model = session->state();
        return !cancelled && !(cancellation && cancellation->load()) && model && model->bootComplete &&
               session->revision() == revision && model->profile.registration.name == agent;
    }
    bool registered() const {
        return std::ranges::all_of(controls, [&](const auto &button) { return buttons->contains(button); });
    }
    void stopCaptions() {
        if (page)
            for (auto &caption : page->captions)
                if (caption)
                    caption->reveal->cancel();
    }
    void cancel() {
        cancelled = true;
        request = false;
        stopCaptions();
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
        for (const auto &control : controls)
            buttons->remove(control);
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = "org.hackerelite.base:desktop.status." + std::string(key);
        return arguments.empty() ? content->catalogs().lookup(locale, id)
                                 : content->catalogs().format(locale, id, arguments);
    }
    RemoteText prepare(const CatalogSelection &value, Style style, SDL_Rect region) const {
        return prepareRemoteText(*data, *fonts, value, style, region, reference);
    }
    void caption(std::size_t index, CatalogSelection target) {
        const auto count = TextBuffer(*data, target.message.text).graphemes();
        constexpr auto maximum = std::numeric_limits<std::int32_t>::max();
        if (count > maximum / 50)
            throw std::runtime_error("Status caption duration exceeds 2^31 ms");
        const auto duration = static_cast<std::uint32_t>(count * 50);
        const auto region = bounds[captionControls[index]];
        prepare(target, Style::LocalText, region);
        auto reveal = std::make_unique<CaptionReveal>(*data);
        reveal->start(target.message.text, now, static_cast<std::uint32_t>(duration));
        auto blank = target;
        blank.message.text.clear();
        page->captions[index] = Caption{std::move(target), std::move(reveal), prepare(blank, Style::LocalText, region)};
    }
    void failure(const std::exception &why) {
        if (failed)
            return;
        failed = true;
        request = false;
        stopCaptions();
        error = why.what();
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    void close() {
        if (!live() || failed || request || messages->visible())
            return;
        try {
            if (!registered())
                throw std::runtime_error("Status registrations changed");
            request = true;
        } catch (const std::exception &why) {
            failure(why);
        }
    }
};
StatusPane::StatusPane(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                       ButtonManager &buttons, MessageBox &messages, GameSession &session, std::uint32_t now,
                       bool localized, ScriptCancellation cancellation) {
    if (!session.state() || !session.state()->bootComplete)
        throw std::runtime_error("Status requires a live booted session");
    if (session.state()->uplinkRating >= uplinkLabels.size() ||
        session.state()->neuromancerRating >= neuromancerLabels.size())
        throw std::runtime_error("Unsupported agent rating");
    _state = std::make_shared<State>(data, content, fonts, buttons, messages, session, std::move(locale), now,
                                     localized, std::move(cancellation));
    auto &s = *_state;
    s.self = _state;
    s.page = std::make_unique<Page>();
    auto &page = *s.page;
    page.title = s.prepare(s.catalog("title"), Style::Button, title);
    page.closeTooltip = s.catalog("close.tooltip").message.text;
    page.ratings = s.prepare(s.catalog("heading.ratings"), Style::MiniTitle,
                             {ratings.x, ratings.y, 1024 - ratings.x, ratings.h});
    page.criminal = s.prepare(s.catalog("heading.criminal"), Style::MiniTitle,
                              {criminal.x, criminal.y, 1024 - criminal.x, criminal.h});
    buttons.validateTooltip(page.closeTooltip);
    s.caption(0, s.catalog("uplink", {{"grade", std::int64_t(17 - s.uplinkRating)},
                                     {"rating", s.catalog(uplinkLabels[s.uplinkRating]).message.text}}));
    s.caption(1, s.catalog("neuromancer", {{"rating", s.catalog(neuromancerLabels[s.neuromancerRating]).message.text}}));
    s.caption(2, s.catalog("none"));
    if (!s.live())
        throw std::runtime_error("Status was cancelled during preparation");
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    for (const auto id : ids)
        if (buttons.get(id))
            throw std::runtime_error("Status control is already owned");
    for (unsigned i = 0; i < ids.size(); ++i) {
        s.controls[i] = buttons.add(ids[i], bounds[i]);
        if (i != 1)
            for (const auto action : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
                s.controls[i]->on(action, {});
    }
    s.controls[1]->caption = s.page->title.text;
    s.controls[1]->tooltip = s.page->closeTooltip;
    s.controls[2]->caption = s.page->ratings.text;
    s.controls[5]->caption = s.page->criminal.text;
    s.controls[1]->on(PointerAction::Up, [weak = s.self](Button &) {
        if (auto s = weak.lock())
            s->close();
    });
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
StatusPane::~StatusPane() = default;
void StatusPane::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void StatusPane::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.live()) {
        s.cancel();
        return;
    }
    if (s.failed)
        return;
    try {
        if (!s.registered())
            throw std::runtime_error("Status registrations changed");
        std::array<std::optional<RemoteText>, 3> prepared;
        std::array<std::string, 3> captions;
        for (unsigned i = 0; i < 3; ++i) {
            auto &caption = *s.page->captions[i];
            caption.reveal->update(now);
            if (caption.shown.text == caption.reveal->text())
                continue;
            auto prefix = caption.target;
            prefix.message.text = caption.reveal->text();
            prepared[i] = s.prepare(prefix, Style::LocalText, bounds[captionControls[i]]);
            captions[i] = prefix.message.text;
        }
        if (!s.live()) {
            s.cancel();
            return;
        }
        for (unsigned i = 0; i < 3; ++i)
            if (prepared[i]) {
                s.page->captions[i]->shown = std::move(*prepared[i]);
                s.controls[captionControls[i]]->caption.swap(captions[i]);
            }
    } catch (const std::exception &why) {
        s.failure(why);
    }
}
bool StatusPane::takeCloseRequest() { return _state->live() && std::exchange(_state->request, false); }
std::optional<std::string> StatusPane::takeError() { return std::exchange(_state->error, {}); }
void StatusPane::cancel() { _state->cancel(); }
std::vector<std::shared_ptr<Button>> StatusPane::registrations() const {
    return {_state->controls.begin(), _state->controls.end()};
}
StatusPaneView::StatusPaneView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme)
    : _renderer(&renderer), _fonts(&fonts), _backgrounds(renderer, theme), _text(renderer, fonts, theme),
      _border(theme.color("PanelBorder").rgb()) {}
void StatusPaneView::preflight(const StatusPane &pane, const SessionState &model) {
    const auto &state = *pane._state;
    if (!state.live() || state.failed || !state.registered() || model.uplinkRating >= uplinkLabels.size() ||
        model.neuromancerRating >= neuromancerLabels.size())
        throw std::runtime_error("Status preview is inactive or unsupported");
    auto uplinkText = state.prepare(
        state.catalog("uplink", {{"grade", std::int64_t(17 - model.uplinkRating)},
                                 {"rating", state.catalog(uplinkLabels[model.uplinkRating]).message.text}}),
        Style::LocalText, uplink);
    auto neuroText = state.prepare(
        state.catalog("neuromancer",
                      {{"rating", state.catalog(neuromancerLabels[model.neuromancerRating]).message.text}}),
        Style::LocalText, neuromancer);
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Restore {
        SDL_Renderer *renderer;
        bool enabled;
        SDL_Rect rect;
        ~Restore() { SDL_SetRenderClipRect(renderer, enabled ? &rect : nullptr); }
    } restore{_renderer, clipped, previous};
    _text.draw(uplinkText);
    _text.draw(neuroText);
}
void StatusPaneView::draw(const StatusPane &pane) {
    const auto &s = *pane._state;
    if (!s.live() || !s.page || !s.registered())
        return;
    if (s.fonts != _fonts)
        throw std::invalid_argument("Status view requires its pane's fonts");
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Clip {
        SDL_Renderer *r;
        bool enabled;
        SDL_Rect rect;
        ~Clip() { SDL_SetRenderClipRect(r, enabled ? &rect : nullptr); }
    } restore{_renderer, clipped, previous};
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    _backgrounds.panel(panel);
    check(SDL_SetRenderDrawColor(_renderer, _border.r, _border.g, _border.b, 255));
    const SDL_FRect frame{float(panel.x), float(panel.y), float(panel.w), float(panel.h)};
    check(SDL_RenderRect(_renderer, &frame));
    _backgrounds.button(title, s.buttons->state(s.controls[1]));
    _text.draw(s.page->title);
    _text.draw(s.page->ratings);
    _text.draw(s.page->captions[0]->shown);
    _text.draw(s.page->captions[1]->shown);
    _text.draw(s.page->criminal);
    _text.draw(s.page->captions[2]->shown);
}
} // namespace HackerElite
