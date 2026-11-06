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
constexpr auto behavior = "org.hackerelite.base:desktop.status";
constexpr SDL_Rect panel{725, 187, 296, 480}, title{728, 190, 289, 15}, ratings{778, 227, 80, 20},
    uplink{728, 257, 291, 30}, neuromancer{728, 307, 291, 30}, criminal{778, 377, 80, 20}, legal{733, 407, 281, 60};
constexpr std::array ids{"localint_background",      "status_title",      "status_ratingstitle", "status_uplinkrating",
                         "status_neuromancerrating", "status_legaltitle", "status_legal"};
constexpr std::array bounds{panel, title, ratings, uplink, neuromancer, criminal, legal};
constexpr std::array<unsigned, 3> captionControls{3, 4, 6};
constexpr std::array<std::string_view, 3> slots{"uplink", "neuromancer", "legal"};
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
    std::unique_ptr<BehaviorInstance> instance;
    std::unique_ptr<Page> page;
    bool request = false, stagedRequest = false;
    std::optional<std::string> error;
    std::uint32_t now;
    enum class Call { None, Start, Activate } call = Call::None;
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
        stagedRequest = false;
        stopCaptions();
        if (instance)
            instance->cancel();
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
        for (const auto &control : controls)
            buttons->remove(control);
    }
    void guard(Call required) const {
        if (!live() || failed || call != required)
            throw std::runtime_error("Status host requires its active exported call");
    }
    CatalogSelection lookup(std::string_view id) const { return content->lookup(behavior, locale, id); }
    RemoteText prepare(const CatalogSelection &value, Style style, SDL_Rect region) const {
        return prepareRemoteText(*data, *fonts, value, style, region, reference);
    }
    std::size_t slot(std::string_view name) const {
        const auto found = std::find(slots.begin(), slots.end(), name);
        if (found == slots.end())
            throw std::runtime_error("Unknown status caption slot");
        return static_cast<std::size_t>(found - slots.begin());
    }
    void caption(std::size_t index, CatalogSelection target, std::int64_t rate) {
        guard(Call::Start);
        if (!page || page->captions[index])
            throw std::runtime_error("Status requires presentation and one caption per slot");
        constexpr auto maximum = std::numeric_limits<std::int32_t>::max();
        if (rate <= 0 || rate > maximum)
            throw std::runtime_error("Status caption requires a positive rate below 2^31 ms");
        const auto duration = static_cast<std::int64_t>(TextBuffer(*data, target.message.text).graphemes()) * rate;
        if (duration > maximum)
            throw std::runtime_error("Status caption duration exceeds 2^31 ms");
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
        instance->cancel();
        request = false;
        stagedRequest = false;
        stopCaptions();
        error = why.what();
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    void activate(std::string_view action) {
        if (!live() || failed || request || messages->visible())
            return;
        if (call != Call::None)
            throw std::logic_error("Status invocation is already active");
        call = Call::Activate;
        stagedRequest = false;
        struct Invocation {
            State &s;
            explicit Invocation(State &value) : s(value) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() {
                s.call = Call::None;
                s.stagedRequest = false;
            }
        } invocation(*this);
        try {
            if (!registered())
                throw std::runtime_error("Status registrations changed");
            const std::array<ScriptValue, 1> args{std::string(action)};
            instance->invoke("activate", args, cancellation);
            if (live())
                request = stagedRequest;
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
    const auto selected = content.behavior(behavior);
    if (!selected.requirements.contains("desktop-status-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 2)
        throw std::runtime_error("Status requires desktop-status-v1 and transient start/activate exports");
    for (const auto name : {"start", "activate"}) {
        const auto found = selected.declaration.exports.find(name);
        const auto arguments =
            name == std::string_view("start") ? std::vector<ScriptKind>{} : std::vector{ScriptKind::String};
        if (found == selected.declaration.exports.end() || found->second.arguments != arguments ||
            found->second.result != ScriptKind::Nil)
            throw std::runtime_error("Status requires start()/activate(string) -> nil");
    }
    _state = std::make_shared<State>(data, content, fonts, buttons, messages, session, std::move(locale), now,
                                     localized, std::move(cancellation));
    auto &s = *_state;
    s.self = _state;
    const auto owner = [weak = s.self] {
        auto s = weak.lock();
        if (!s || !s->live())
            throw std::runtime_error("Status owner is inactive");
        return s;
    };
    std::vector<ScriptHostFunction> hosts{
        {"present", std::vector<ScriptKind>(4, ScriptKind::String), ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             if (s->page)
                 throw std::runtime_error("Status presentation already supplied");
             auto page = std::make_unique<Page>();
             const auto value = [&](unsigned i) { return s->lookup(std::get<std::string>(args[i])); };
             page->title = s->prepare(value(0), Style::Button, title);
             page->closeTooltip = value(1).message.text;
             page->ratings =
                 s->prepare(value(2), Style::MiniTitle, {ratings.x, ratings.y, 1024 - ratings.x, ratings.h});
             page->criminal =
                 s->prepare(value(3), Style::MiniTitle, {criminal.x, criminal.y, 1024 - criminal.x, criminal.h});
             s->buttons->validateTooltip(page->closeTooltip);
             s->page = std::move(page);
             return {};
         }},
        {"value",
         {ScriptKind::String},
         ScriptKind::Integer,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             const auto &field = std::get<std::string>(args[0]);
             if (field == "uplink-rating")
                 return std::int64_t(s->uplinkRating);
             if (field == "neuromancer-rating")
                 return std::int64_t(s->neuromancerRating);
             throw std::runtime_error("Unknown status field");
         }},
        {"text",
         {ScriptKind::String},
         ScriptKind::String,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             return s->lookup(std::get<std::string>(args[0])).message.text;
         }},
        {"caption",
         {ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::String, ScriptKind::Integer},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             const auto index = s->slot(std::get<std::string>(args[0]));
             const auto &id = std::get<std::string>(args[1]);
             const auto grade = std::get<std::int64_t>(args[2]);
             const auto &rating = std::get<std::string>(args[3]);
             if ((index != 0 && grade != 0) || (index == 2 && !rating.empty()))
                 throw std::runtime_error("Status caption has unused arguments");
             auto target = index == 0
                               ? s->content->format(behavior, s->locale, id, {{"grade", grade}, {"rating", rating}})
                           : index == 1 ? s->content->format(behavior, s->locale, id, {{"rating", rating}})
                                        : s->lookup(id);
             s->caption(index, std::move(target), std::get<std::int64_t>(args[4]));
             return {};
         }},
        {"request_close", {}, ScriptKind::Nil, [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Activate);
             if (s->stagedRequest)
                 throw std::runtime_error("Status accepts one close request");
             s->stagedRequest = true;
             return {};
         }}};
    s.instance = content.activate(behavior, std::move(hosts), s.cancellation);
    s.call = State::Call::Start;
    try {
        s.instance->invoke("start", {}, s.cancellation);
    } catch (...) {
        s.instance->cancel();
        s.call = State::Call::None;
        throw;
    }
    s.call = State::Call::None;
    if (!s.live() || !s.page || std::ranges::any_of(s.page->captions, [](const auto &caption) { return !caption; }))
        throw std::runtime_error("Status start requires a complete pane");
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
            s->activate("close");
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
