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

#include "ui/mail_reader.h"
#include "ui/caption_reveal.h"
#include "i18n/text_buffer.h"
#include "game/game_date.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect panel{725, 187, 296, 534}, title{728, 190, 289, 15}, body{728, 300, 289, 398};
constexpr std::array headerBounds{SDL_Rect{728, 210, 289, 30}, SDL_Rect{728, 245, 289, 15},
                                  SDL_Rect{728, 265, 289, 30}};
constexpr std::array footerBounds{SDL_Rect{728, 703, 95, 15}, SDL_Rect{825, 703, 95, 15}, SDL_Rect{922, 703, 95, 15}};
constexpr std::array<std::string_view, 3> slots{"sender", "date", "subject"};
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
struct MailReader::State {
    SDL_Renderer *renderer;
    const IcuData *data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    NotificationIdentity identity;
    SessionMessage snapshot;
    std::vector<SessionHost> hosts;
    std::string locale, agent;
    std::uint64_t revision;
    bool reference, failed = false, cancelled = false, requested = false;
    ScriptCancellation cancellation;
    std::vector<std::shared_ptr<Button>> controls;
    std::array<std::optional<RemoteText>, 4> labels;
    std::array<std::string, 4> tips;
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
          snapshot(s.state()->messages.at(entry.index)), hosts(s.state()->hosts), locale(std::move(language)),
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
        return live() && identity.index < session->state()->messages.size() &&
               session->state()->messages[identity.index].id == identity.id;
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
        stop();
        scroll.reset();
        for (const auto &control : controls)
            buttons->remove(control);
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = "org.hackerelite.base:desktop.mail." + std::string(key);
        return arguments.empty() ? content->catalogs().lookup(locale, id)
                                 : content->catalogs().format(locale, id, arguments);
    }
    std::string format(std::string_view key, const std::string &value) const {
        return catalog(key, {{"value", value}}).message.text;
    }
    std::string hostName(const std::string &address) const {
        for (const auto &host : hosts)
            if (host.address == address)
                return formatSessionText(*content, locale, host.name);
        return format("invalid", address);
    }
    RemoteText header(CatalogSelection value, SDL_Rect bounds) const {
        const bool legacy = reference && value.provider == "org.hackerelite.base" && value.message.locale == "en" &&
                            std::ranges::all_of(value.message.text, [](unsigned char c) { return c < 128; });
        if (legacy)
            return prepareRemoteText(*data, *fonts, value, RemoteTextStyle::LocalText, bounds, true);
        RemoteText result{value.message.text,
                          RemoteTextStyle::LocalText,
                          FontRole::Small,
                          bounds,
                          false,
                          {},
                          prepareTextBox(*data, value.message.text, value.message.locale, "mail.header", *fonts,
                                         {bounds.x + 10, bounds.y, bounds.w - 10, bounds.h}, FontRole::Small,
                                         TextAlignment::Start)};
        result.shaped->baseline = bounds.y + std::max(10, result.shaped->above);
        return result;
    }
    void fail(const std::exception &why) {
        if (failed)
            return;
        failed = true;
        requested = false;
        pendingReply.reset();
        stop();
        error = why.what();
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    void prepare() {
        constexpr std::array<std::string_view, 4> names{"title", "close", "reply", "delete"};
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
        const auto fields = GameDate(snapshot.date).fields();
        const auto date = content->catalogs().format(
            locale, "org.hackerelite.base:calendar.short",
            {{"hour", std::int64_t(fields.hour)}, {"minute", std::int64_t(fields.minute)},
             {"day", std::int64_t(fields.day)}, {"month", std::int64_t(fields.month)},
             {"year", std::int64_t(fields.year)}}).message.text;
        const std::array values{formatSessionText(*content, locale, snapshot.from), date,
                                formatSessionText(*content, locale, snapshot.subject)};
        for (unsigned i = 0; i < slots.size(); ++i) {
            auto target = catalog(slots[i], {{"value", values[i]}});
            if (target.message.text.size() > 65536)
                throw std::runtime_error("Mail caption exceeds 65536 bytes");
            header(target, headerBounds[i]);
            auto reveal = std::make_unique<CaptionReveal>(*data);
            reveal->start(target.message.text, now, 100);
            auto blank = target;
            blank.message.text.clear();
            captions[i] = Caption{std::move(target), std::move(reveal), header(blank, headerBounds[i])};
        }
        auto text = formatSessionText(*content, locale, snapshot.body);
        if (!snapshot.links.empty()) {
            text += catalog("links.heading").message.text;
            for (const auto &address : snapshot.links)
                text += format("link", hostName(address));
        }
        if (!snapshot.codes.empty()) {
            text += catalog("codes.heading").message.text;
            std::vector<const SessionCode *> ordered;
            for (const auto &code : snapshot.codes)
                ordered.push_back(&code);
            // Keep the source adapter's byte ordering independent of host locale.
            std::ranges::sort(ordered, [](const SessionCode *left, const SessionCode *right) {
                return std::lexicographical_compare(
                    left->address.begin(), left->address.end(), right->address.begin(), right->address.end(),
                    [](unsigned char a, unsigned char b) { return a < b; });
            });
            for (const auto *code : ordered)
                text += format("code.host", hostName(code->address)) + format("code.value", code->value);
        }
        bodyText = catalog("body", {{"value", text}});
    }
    void activate(std::string_view name) {
        if (!live() || failed || requested || pendingReply || messages->visible())
            return;
        try {
            if (!registered())
                throw std::runtime_error("Mail registrations changed");
            if (name == "close" || !current())
                requested = true;
            else if (name == "delete") {
                session->state()->messages.erase(session->state()->messages.begin() + identity.index);
                requested = true;
            } else if (name == "reply") {
                if (snapshot.sender.empty()) {
                    if (messages->show(
                            content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                            content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
                        dialog = buttons->get("msgbox_title");
                    error = "This message has no stored sender identity";
                    return;
                }
                MailPrefill fields{snapshot.sender, catalog("reply.subject").message.text,
                                   format("reply.body", formatSessionText(*content, locale, snapshot.subject))};
                for (const auto *value : {&fields.to, &fields.subject, &fields.body}) {
                    if (value->size() > 65536)
                        throw std::runtime_error("Mail reply exceeds its text limit");
                    TextBuffer checked(*data, *value);
                }
                if (!current())
                    throw std::runtime_error("Mail reply no longer matches its captured entry");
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
MailReader::MailReader(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                       const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                       GameSession &session, const Resources &resources, NotificationIdentity entry, std::uint32_t now,
                       bool localized, ScriptCancellation cancellation) {
    if (!session.state() || !session.state()->bootComplete || entry.kind != NotificationKind::Message ||
        entry.index >= session.state()->messages.size() || session.state()->messages[entry.index].id != entry.id)
        throw std::runtime_error("Mail requires a current message in a booted session");
    session.state()->validate(content);
    _state = std::make_shared<State>(renderer, data, content, fonts, theme, buttons, messages, session, entry,
                                     std::move(locale), now, localized, std::move(cancellation));
    _state->prepare();
    auto &s = *_state;
    ButtonManager::Replacement transaction(buttons, {});
    const auto add = [&](std::string id, SDL_Rect bounds) {
        if (buttons.get(id))
            throw std::runtime_error("Mail control is already owned");
        auto control = buttons.add(std::move(id), bounds);
        s.controls.push_back(control);
        return control;
    };
    auto background = add("localint_background", panel);
    for (auto a : {PointerAction::Down, PointerAction::Up, PointerAction::Move})
        background->on(a, {});
    auto heading = add("email_title", title);
    heading->caption = s.labels[0]->text;
    heading->tooltip = s.tips[0];
    const auto weak = std::weak_ptr<State>(_state);
    heading->on(PointerAction::Up, [weak](Button &) {
        if (auto s = weak.lock())
            s->activate("close");
    });
    for (unsigned i = 0; i < 3; ++i) {
        auto control =
            add(std::string("email_") + std::string(slots[i] == "sender" ? "from" : slots[i]), headerBounds[i]);
        for (auto a : {PointerAction::Down, PointerAction::Up, PointerAction::Move})
            control->on(a, {});
    }
    s.scroll = std::make_unique<ScrollText>(renderer, data, fonts, theme, buttons, resources, "email_body", body,
                                            wrappedTextInput(*s.bodyText, s.reference), s.scrollTips);
    constexpr std::array actions{"close", "reply", "delete"};
    for (unsigned i = 0; i < 3; ++i) {
        auto control = add(std::string("email_") + actions[i], footerBounds[i]);
        control->caption = s.labels[i + 1]->text;
        control->tooltip = s.tips[i + 1];
        control->on(PointerAction::Up, [weak, action = actions[i]](Button &) {
            if (auto s = weak.lock())
                s->activate(action);
        });
    }
    transaction.commit(ButtonManager::Replacement::Interaction::Retain);
}
MailReader::~MailReader() = default;
void MailReader::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void MailReader::event(const SDL_Event &event) {
    auto &s = *_state;
    if (s.live() && ((!s.failed && !s.messages->visible()) || event.type == SDL_EVENT_MOUSE_BUTTON_UP ||
                     event.type == SDL_EVENT_WINDOW_FOCUS_LOST))
        s.scroll->event(event);
}
void MailReader::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.live()) {
        s.cancel();
        return;
    }
    if (s.failed || s.requested || s.pendingReply)
        return;
    try {
        if (!s.registered())
            throw std::runtime_error("Mail registrations changed");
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
void MailReader::draw() {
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
    for (unsigned i = 0; i < 3; ++i) {
        s.backgrounds.button(headerBounds[i], s.buttons->state(s.controls[i + 2]));
        s.backgrounds.button(footerBounds[i], s.buttons->state(s.controls[i + 5]));
    }
    s.painter.draw(*s.labels[0]);
    for (unsigned i = 0; i < 3; ++i) {
        s.painter.draw(s.captions[i]->shown);
        s.painter.draw(*s.labels[i + 1]);
    }
    check(SDL_SetRenderClipRect(s.renderer, nullptr));
    s.scroll->draw();
}
std::optional<MailReplyRequest> MailReader::takeReplyRequest() {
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
bool MailReader::takeCloseRequest() { return _state->live() && std::exchange(_state->requested, false); }
bool MailReader::animating() const {
    const auto &s = *_state;
    return s.live() && !s.failed &&
           std::ranges::any_of(s.captions, [](const auto &c) { return c && c->reveal->active(); });
}
std::optional<std::string> MailReader::takeError() { return std::exchange(_state->error, {}); }
NotificationIdentity MailReader::entry() const { return _state->identity; }
std::vector<std::shared_ptr<Button>> MailReader::registrations() const {
    auto result = _state->controls;
    if (_state->scroll) {
        auto body = _state->scroll->registrations();
        result.insert(result.end(), body.begin(), body.end());
    }
    return result;
}
void MailReader::cancel() { _state->cancel(); }
} // namespace HackerElite
