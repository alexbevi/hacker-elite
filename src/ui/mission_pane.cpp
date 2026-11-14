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

#include "ui/mission_pane.h"
#include "ui/caption_reveal.h"
#include "i18n/text_buffer.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect panel{725, 187, 296, 534}, title{728, 190, 289, 15}, body{728, 285, 289, 413};
constexpr std::array headerBounds{SDL_Rect{728, 210, 289, 15}, SDL_Rect{728, 230, 289, 15},
                                  SDL_Rect{728, 250, 289, 30}};
constexpr std::array footerBounds{SDL_Rect{728, 703, 95, 15}, SDL_Rect{825, 703, 95, 15}, SDL_Rect{922, 703, 95, 15}};
constexpr std::array<std::string_view, 3> slots{"employer", "payment", "description"};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct Caption {
    CatalogSelection target;
    std::unique_ptr<CaptionReveal> reveal;
    RemoteText shown;
};
} // namespace
struct MissionPane::State {
    SDL_Renderer *renderer;
    const IcuData *data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    NotificationIdentity identity;
    SessionMission snapshot;
    std::vector<SessionHost> hosts;
    std::string locale, agent;
    std::uint64_t revision;
    bool reference, failed = false, cancelled = false, requested = false;
    ScriptCancellation cancellation;
    std::vector<std::shared_ptr<Button>> controls;
    std::array<std::optional<RemoteText>, 5> labels;
    std::array<std::string, 4> tips;
    bool abandonConfirmed = false;
    bool pendingAbandon = false;
    std::array<std::optional<Caption>, 3> captions;
    std::optional<CatalogSelection> bodyText;
    ScrollBarText scrollTips;
    std::unique_ptr<ScrollText> scroll;
    ButtonBackgrounds backgrounds;
    RemoteTextPainter painter;
    Rgb border;
    std::weak_ptr<Button> dialog;
    std::optional<std::string> error;
    std::optional<MailPrefill> pendingReply;
    std::optional<std::uint32_t> lastPoll;
    std::uint32_t now;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, const FontSet &f, const Theme &t, ButtonManager &b,
          MessageBox &m, GameSession &s, NotificationIdentity entry, std::string language, std::uint32_t time,
          bool force, ScriptCancellation token)
        : renderer(&r), data(&d), content(&c), fonts(&f), buttons(&b), messages(&m), session(&s), identity(entry),
          snapshot(s.state()->missions.at(entry.index)), hosts(s.state()->hosts), locale(std::move(language)),
          agent(s.state()->profile.registration.name), revision(s.revision()), reference(!force && locale == "en"),
          cancellation(std::move(token)), backgrounds(r, t), painter(r, f, t), border(t.color("PanelBorder").rgb()),
          now(time) {}
    ~State() { cancel(); }
    bool live() const {
        const auto *model = session->state();
        return !cancelled && !(cancellation && cancellation->load()) && model && model->bootComplete &&
               session->revision() == revision && model->profile.registration.name == agent;
    }
    bool current() const {
        return live() && identity.index < session->state()->missions.size() &&
               session->state()->missions[identity.index].id == identity.id;
    }
    bool registered() const {
        return std::ranges::all_of(controls, [&](const auto &b) { return buttons->contains(b); }) &&
               (!scroll ||
                std::ranges::all_of(scroll->registrations(), [&](const auto &b) { return buttons->contains(b); }));
    }
    void stop() {
        for (auto &caption : captions)
            if (caption)
                caption->reveal->cancel();
    }
    void cancel() {
        cancelled = true;
        requested = false;
        pendingReply.reset();
        pendingAbandon = false;
        stop();
        scroll.reset();
        for (const auto &control : controls)
            buttons->remove(control);
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = "org.hackerelite.base:desktop.mission." + std::string(key);
        return arguments.empty() ? content->catalogs().lookup(locale, id)
                                 : content->catalogs().format(locale, id, arguments);
    }
    std::string hostName(const std::string &address) const {
        for (const auto &host : hosts)
            if (host.address == address)
                return formatSessionText(*content, locale, host.name);
        return catalog("invalid", {{"address", address}}).message.text;
    }
    RemoteText header(const CatalogSelection &value, SDL_Rect bounds) const {
        return prepareRemoteText(*data, *fonts, value, RemoteTextStyle::LocalText, bounds, reference);
    }
    void fail(const std::exception &why) {
        if (failed)
            return;
        failed = true;
        requested = false;
        pendingReply.reset();
        pendingAbandon = false;
        stop();
        error = why.what();
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    void prepare() {
        constexpr std::array<std::string_view, 4> names{"title", "close", "reply", "abandon"};
        for (unsigned i = 0; i < names.size(); ++i) {
            labels[i] = prepareRemoteText(*data, *fonts, catalog(names[i]), RemoteTextStyle::Button,
                                          i ? footerBounds[i - 1] : title, reference);
            tips[i] = catalog(std::string(names[i]) + ".tooltip").message.text;
            buttons->validateTooltip(tips[i]);
        }
        scrollTips = {catalog("scroll.up").message.text, catalog("scroll.track").message.text,
                      catalog("scroll.down").message.text};
        for (const auto &tip : {scrollTips.up, scrollTips.track, scrollTips.down})
            buttons->validateTooltip(tip);
        labels[4] = prepareRemoteText(*data, *fonts, catalog("abandon.confirm"), RemoteTextStyle::Button,
                                       footerBounds[2], reference);
        const std::array values{
            catalog("employer", {{"employer", formatSessionText(*content, locale, snapshot.employer)}}),
            catalog("payment", {{"payment", std::int64_t(snapshot.payment)}}),
            catalog("description", {{"description", formatSessionText(*content, locale, snapshot.description)}})};
        for (unsigned i = 0; i < slots.size(); ++i) {
            auto target = values[i];
            if (target.message.text.size() > 65536)
                throw std::runtime_error("Mission caption exceeds 65536 bytes");
            header(target, headerBounds[i]);
            auto reveal = std::make_unique<CaptionReveal>(*data);
            reveal->start(target.message.text, now, i == 2 ? 200 : 100);
            auto blank = target;
            blank.message.text.clear();
            captions[i] = Caption{std::move(target), std::move(reveal), header(blank, headerBounds[i])};
        }
        auto text = formatSessionText(*content, locale, snapshot.details);
        if (!snapshot.links.empty()) {
            text += catalog("links.heading").message.text;
            for (const auto &address : snapshot.links)
                text += catalog("link", {{"host", hostName(address)}}).message.text;
        }
        bodyText = catalog("body", {{"details", text}});
    }
    void activate(std::string_view name) {
        if (!live() || failed || requested || pendingReply || pendingAbandon || messages->visible())
            return;
        try {
            if (!registered())
                throw std::runtime_error("Mission registrations changed");
            if (name == "close" || !current())
                requested = true;
            else if (name == "abandon") {
                if (!abandonConfirmed) {
                    auto caption = labels[4]->text;
                    controls[7]->caption.swap(caption);
                    abandonConfirmed = true;
                } else pendingAbandon = true;
            } else if (name == "reply") {
                const auto &mission = session->state()->missions[identity.index];
                auto description = formatSessionText(*content, locale, mission.description);
                MailPrefill fields{mission.contact, catalog("reply.subject").message.text,
                                   catalog("reply.body", {{"description", description}}).message.text,
                                   {{mission.id, std::move(description)}}};
                for (const auto *value : {&fields.to, &fields.subject, &fields.body}) {
                    if (value->size() > 65536)
                        throw std::runtime_error("Mission reply exceeds its text limit");
                    TextBuffer checked(*data, *value);
                }
                if (!current())
                    throw std::runtime_error("Mission reply no longer matches its captured entry");
                pendingReply = std::move(fields);
            }
        } catch (const std::exception &why) {
            fail(why);
        }
    }
    void poll() {
        const auto seconds = now / 1000;
        if (lastPoll && std::uint32_t(seconds - *lastPoll) <= 1)
            return;
        lastPoll = seconds;
        if (!current())
            requested = true;
    }

};
MissionPane::MissionPane(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                       const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                       GameSession &session, const Resources &resources, NotificationIdentity entry, std::uint32_t now,
                       bool localized, ScriptCancellation cancellation) {
    if (!session.state() || !session.state()->bootComplete || entry.kind != NotificationKind::Mission ||
        entry.index >= session.state()->missions.size() || session.state()->missions[entry.index].id != entry.id)
        throw std::runtime_error("Mission requires a current mission in a booted session");
    session.state()->validate(content);
    _state = std::make_shared<State>(renderer, data, content, fonts, theme, buttons, messages, session, entry,
                                     std::move(locale), now, localized, std::move(cancellation));
    _state->prepare();
    auto &s = *_state;
    ButtonManager::Replacement transaction(buttons, {});
    const auto add = [&](std::string id, SDL_Rect bounds) {
        if (buttons.get(id))
            throw std::runtime_error("Mission control is already owned");
        auto control = buttons.add(std::move(id), bounds);
        s.controls.push_back(control);
        return control;
    };
    auto background = add("localint_background", panel);
    for (auto a : {PointerAction::Down, PointerAction::Up, PointerAction::Move})
        background->on(a, {});
    auto heading = add("mission_title", title);
    heading->caption = s.labels[0]->text;
    heading->tooltip = s.tips[0];
    const auto weak = std::weak_ptr<State>(_state);
    heading->on(PointerAction::Up, [weak](Button &) {
        if (auto s = weak.lock())
            s->activate("close");
    });
    for (unsigned i = 0; i < 3; ++i) {
        auto control =
            add(std::string("mission_") + std::string(slots[i]), headerBounds[i]);
        for (auto a : {PointerAction::Down, PointerAction::Up, PointerAction::Move})
            control->on(a, {});
    }
    s.scroll = std::make_unique<ScrollText>(renderer, data, fonts, theme, buttons, resources, "mission_details", body,
                                            wrappedTextInput(*s.bodyText, s.reference), s.scrollTips);
    constexpr std::array actions{"close", "reply", "abandon"};
    for (unsigned i = 0; i < 3; ++i) {
        auto control = add(std::string("mission_") + actions[i], footerBounds[i]);
        control->caption = s.labels[i + 1]->text;
        control->tooltip = s.tips[i + 1];
        control->on(PointerAction::Up, [weak, action = actions[i]](Button &) {
            if (auto s = weak.lock())
                s->activate(action);
        });
    }
    transaction.commit(ButtonManager::Replacement::Interaction::Retain);
}
MissionPane::~MissionPane() = default;
void MissionPane::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void MissionPane::event(const SDL_Event &event) {
    auto &s = *_state;
    if (s.live() && ((!s.failed && !s.messages->visible()) || event.type == SDL_EVENT_MOUSE_BUTTON_UP ||
                     event.type == SDL_EVENT_WINDOW_FOCUS_LOST))
        s.scroll->event(event);
}
void MissionPane::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.live()) {
        s.cancel();
        return;
    }
    if (s.failed || s.requested || s.pendingReply || s.pendingAbandon)
        return;
    try {
        if (!s.registered())
            throw std::runtime_error("Mission registrations changed");
        for (unsigned i = 0; i < 3; ++i) {
            auto &caption = *s.captions[i];
            caption.reveal->update(now);
            if (caption.shown.text == caption.reveal->text())
                continue;
            auto prefix = caption.target;
            prefix.message.text = caption.reveal->text();
            auto prepared = s.header(prefix, headerBounds[i]);
            auto bytes = prefix.message.text;
            caption.shown = std::move(prepared);
            s.controls[i + 2]->caption.swap(bytes);
        }
        if (s.session->state()->speed)
            s.poll();
    } catch (const std::exception &why) {
        if (!s.failed)
            s.fail(why);
    }
}
void MissionPane::draw() {
    auto &s = *_state;
    if (!s.live() || !s.registered())
        return;
    const bool clipped = SDL_RenderClipEnabled(s.renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(s.renderer, &previous));
    struct Clip {
        SDL_Renderer *r;
        bool enabled;
        SDL_Rect rect;
        ~Clip() { SDL_SetRenderClipRect(r, enabled ? &rect : nullptr); }
    } restore{s.renderer, clipped, previous};
    check(SDL_SetRenderClipRect(s.renderer, nullptr));
    s.backgrounds.panel(panel);
    check(SDL_SetRenderDrawBlendMode(s.renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(s.renderer, s.border.r, s.border.g, s.border.b, 255));
    const SDL_FRect frame{float(panel.x), float(panel.y), float(panel.w), float(panel.h)};
    check(SDL_RenderRect(s.renderer, &frame));
    s.backgrounds.button(title, s.buttons->state(s.controls[1]));
    s.painter.draw(*s.labels[0]);
    for (unsigned i = 0; i < 3; ++i) {
        s.backgrounds.button(headerBounds[i], s.buttons->state(s.controls[i + 2]));
        s.painter.draw(s.captions[i]->shown);
        s.backgrounds.button(footerBounds[i], s.buttons->state(s.controls[i + 5]));
        s.painter.draw(*s.labels[i == 2 && s.abandonConfirmed ? 4 : i + 1]);
    }
    check(SDL_SetRenderClipRect(s.renderer, nullptr));
    s.scroll->draw();
}
std::optional<MailReplyRequest> MissionPane::takeReplyRequest() {
    auto &s = *_state;
    if (!s.pendingReply || s.messages->visible())
        return {};
    if (!s.current()) {
        s.pendingReply.reset();
        s.requested = s.live();
        return {};
    }
    auto fields = std::exchange(s.pendingReply, {});
    return MailReplyRequest{s.identity, std::move(*fields)};
}
std::optional<NotificationIdentity> MissionPane::takeAbandonRequest() {
    auto &s = *_state;
    if (!s.pendingAbandon || s.messages->visible()) return {};
    s.pendingAbandon = false;
    if (!s.current()) { s.requested = s.live(); return {}; }
    return s.identity;
}
bool MissionPane::takeCloseRequest() { return _state->live() && std::exchange(_state->requested, false); }
bool MissionPane::animating() const {
    const auto &s = *_state;
    return s.live() && !s.failed &&
           std::ranges::any_of(s.captions, [](const auto &c) { return c && c->reveal->active(); });
}
std::optional<std::string> MissionPane::takeError() { return std::exchange(_state->error, {}); }
NotificationIdentity MissionPane::entry() const { return _state->identity; }
std::vector<std::shared_ptr<Button>> MissionPane::registrations() const {
    auto result = _state->controls;
    if (_state->scroll) {
        auto body = _state->scroll->registrations();
        result.insert(result.end(), body.begin(), body.end());
    }
    return result;
}
void MissionPane::cancel() { _state->cancel(); }
} // namespace HackerElite
