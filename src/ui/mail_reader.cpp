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
#include <limits>
#include <map>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.mail";
constexpr SDL_Rect panel{725, 187, 296, 534}, title{728, 190, 289, 15}, body{728, 300, 289, 398};
constexpr std::array headerBounds{SDL_Rect{728, 210, 289, 30}, SDL_Rect{728, 245, 289, 15},
                                  SDL_Rect{728, 265, 289, 30}};
constexpr std::array footerBounds{SDL_Rect{728, 703, 95, 15}, SDL_Rect{825, 703, 95, 15}, SDL_Rect{922, 703, 95, 15}};
constexpr std::array<std::string_view, 3> slots{"sender", "date", "subject"};
using Kind = ScriptKind;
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
    std::string locale, agent, call;
    std::uint64_t revision;
    bool reference, failed = false, cancelled = false, requested = false;
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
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
    std::optional<std::string> error, action;
    std::optional<MailPrefill> reply, pendingReply;
    std::optional<std::pair<CatalogSelection, CatalogSelection>> notice;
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
        if (instance)
            instance->cancel();
        scroll.reset();
        for (const auto &control : controls)
            buttons->remove(control);
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
    }
    void guard(std::string_view required = {}) const {
        if (!live() || failed || call.empty() || (!required.empty() && call != required))
            throw std::runtime_error("Mail host requires its active exported call");
    }
    CatalogSelection lookup(std::string_view id) const { return content->lookup(behavior, locale, id); }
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
        failed = true;
        requested = false;
        pendingReply.reset();
        stop();
        instance->cancel();
        error = why.what();
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    void invoke(std::string operation, std::span<const ScriptValue> args = {}) {
        if (!live() || failed || requested || pendingReply)
            return;
        if (!call.empty())
            throw std::logic_error("Mail invocation is already active");
        call = std::move(operation);
        action.reset();
        reply.reset();
        notice.reset();
        struct Invocation {
            State &s;
            explicit Invocation(State &v) : s(v) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() {
                s.call.clear();
                s.action.reset();
                s.reply.reset();
                s.notice.reset();
            }
        } invocation(*this);
        try {
            if (call != "start" && !registered())
                throw std::runtime_error("Mail registrations changed");
            instance->invoke(call, args, cancellation);
            if (!live()) {
                cancel();
                return;
            }
            if (call == "start") {
                if (!bodyText || std::ranges::any_of(labels, [](const auto &v) { return !v; }) ||
                    std::ranges::any_of(captions, [](const auto &v) { return !v; }))
                    throw std::runtime_error("Mail start requires its labels, three headers and body");
            } else if (reply) {
                if (!current())
                    throw std::runtime_error("Mail reply no longer matches its captured entry");
                pendingReply = std::move(reply);
            } else if (action) {
                if (*action == "delete") {
                    if (!current())
                        throw std::runtime_error("Mail deletion no longer matches its captured entry");
                    session->state()->messages.erase(session->state()->messages.begin() + identity.index);
                }
                requested = true;
            } else if (notice) {
                if (!messages->show(notice->first, notice->second, now))
                    throw std::runtime_error("Mail notice could not publish");
                dialog = buttons->get("msgbox_title");
            }
        } catch (const std::exception &why) {
            if (call == "start")
                throw;
            fail(why);
        }
    }
    void activate(std::string_view name) {
        if (!live() || failed || messages->visible())
            return;
        const std::array<ScriptValue, 2> args{std::string(name), current()};
        invoke("activate", args);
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
    const auto selected = content.behavior(behavior);
    const std::map<std::string, std::vector<Kind>> exports{
        {"start", {}}, {"activate", {Kind::String, Kind::Boolean}}, {"poll", {Kind::Integer, Kind::Boolean}}};
    if (!selected.requirements.contains("desktop-mail-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != exports.size())
        throw std::runtime_error("Mail requires desktop-mail-v1 and transient exports");
    for (const auto &[name, arguments] : exports) {
        const auto found = selected.declaration.exports.find(name);
        if (found == selected.declaration.exports.end() || found->second.arguments != arguments ||
            found->second.result != Kind::Nil)
            throw std::runtime_error("Invalid mail export signature");
    }
    _state = std::make_shared<State>(renderer, data, content, fonts, theme, buttons, messages, session, entry,
                                     std::move(locale), now, localized, std::move(cancellation));
    const auto owner = [weak = std::weak_ptr<State>(_state)] {
        auto s = weak.lock();
        if (!s)
            throw std::runtime_error("Mail owner is inactive");
        s->guard();
        return s;
    };
    std::vector<ScriptHostFunction> api{
        {"value",
         {Kind::String},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             if (s->call != "start" && s->call != "activate")
                 throw std::runtime_error("Mail value requires start or activate");
             const auto &field = std::get<std::string>(a[0]);
             const SessionText *value = field == "sender"    ? &s->snapshot.from
                                        : field == "subject" ? &s->snapshot.subject
                                        : field == "body"    ? &s->snapshot.body
                                                             : nullptr;
             if (!value)
                 throw std::runtime_error("Unknown mail field");
             return formatSessionText(*s->content, s->locale, *value);
         }},
        {"text",
         {Kind::String},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             return owner()->lookup(std::get<std::string>(a[0])).message.text;
         }},
        {"format",
         {Kind::String, Kind::String},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             return s->content
                 ->format(behavior, s->locale, std::get<std::string>(a[0]), {{"value", std::get<std::string>(a[1])}})
                 .message.text;
         }},
        {"date",
         {Kind::String},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             const auto f = GameDate(s->snapshot.date).fields();
             return s->content
                 ->format(behavior, s->locale, std::get<std::string>(a[0]),
                          {{"hour", std::int64_t(f.hour)},
                           {"minute", std::int64_t(f.minute)},
                           {"day", std::int64_t(f.day)},
                           {"month", std::int64_t(f.month)},
                           {"year", std::int64_t(f.year)}})
                 .message.text;
         }},
        {"count",
         {Kind::String},
         Kind::Integer,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             const auto &kind = std::get<std::string>(a[0]);
             if (kind == "links")
                 return std::int64_t(s->snapshot.links.size());
             if (kind == "codes")
                 return std::int64_t(s->snapshot.codes.size());
             throw std::runtime_error("Unknown mail list");
         }},
        {"address",
         {Kind::String, Kind::Integer},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             const auto &kind = std::get<std::string>(a[0]);
             const auto index = std::get<std::int64_t>(a[1]);
             if (index >= 0 && kind == "links" && std::uint64_t(index) < s->snapshot.links.size())
                 return s->snapshot.links[std::size_t(index)];
             if (index >= 0 && kind == "codes" && std::uint64_t(index) < s->snapshot.codes.size())
                 return s->snapshot.codes[std::size_t(index)].address;
             throw std::runtime_error("Mail address index is out of range");
         }},
        {"code",
         {Kind::Integer},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             const auto i = std::get<std::int64_t>(a[0]);
             if (i < 0 || std::uint64_t(i) >= s->snapshot.codes.size())
                 throw std::runtime_error("Mail code index is out of range");
             return s->snapshot.codes[std::size_t(i)].value;
         }},
        {"has_host",
         {Kind::String},
         Kind::Boolean,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             const auto &address = std::get<std::string>(a[0]);
             return std::ranges::any_of(s->hosts, [&](const auto &host) { return host.address == address; });
         }},
        {"host_name",
         {Kind::String},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             const auto &address = std::get<std::string>(a[0]);
             for (const auto &host : s->hosts)
                 if (host.address == address)
                     return formatSessionText(*s->content, s->locale, host.name);
             return std::string{};
         }},
        {"present", std::vector<Kind>(11, Kind::String), Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             if (s->labels[0])
                 throw std::runtime_error("Mail presentation is already supplied");
             for (unsigned i = 0; i < 4; ++i) {
                 s->labels[i] =
                     prepareRemoteText(*s->data, *s->fonts, s->lookup(std::get<std::string>(a[i * 2])),
                                       RemoteTextStyle::Button, i ? footerBounds[i - 1] : title, s->reference);
                 s->tips[i] = s->lookup(std::get<std::string>(a[i * 2 + 1])).message.text;
                 s->buttons->validateTooltip(s->tips[i]);
             }
             std::array<std::string, 3> tips;
             for (unsigned i = 0; i < 3; ++i) {
                 tips[i] = s->lookup(std::get<std::string>(a[i + 8])).message.text;
                 s->buttons->validateTooltip(tips[i]);
             }
             s->scrollTips = {std::move(tips[0]), std::move(tips[1]), std::move(tips[2])};
             return {};
         }},
        {"caption",
         {Kind::String, Kind::String, Kind::String, Kind::Integer},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             const auto found = std::ranges::find(slots, std::get<std::string>(a[0]));
             const auto duration = std::get<std::int64_t>(a[3]);
             if (found == slots.end() || duration < 1 || duration > std::numeric_limits<std::int32_t>::max())
                 throw std::runtime_error("Invalid mail caption slot or duration");
             const auto slot = std::size_t(found - slots.begin());
             if (s->captions[slot])
                 throw std::runtime_error("Mail caption is already supplied");
             auto target = s->content->format(behavior, s->locale, std::get<std::string>(a[1]),
                                              {{"value", std::get<std::string>(a[2])}});
             if (target.message.text.size() > 65536)
                 throw std::runtime_error("Mail caption exceeds 65536 bytes");
             s->header(target, headerBounds[slot]);
             auto reveal = std::make_unique<CaptionReveal>(*s->data);
             reveal->start(target.message.text, s->now, std::uint32_t(duration));
             auto blank = target;
             blank.message.text.clear();
             s->captions[slot] = Caption{std::move(target), std::move(reveal), s->header(blank, headerBounds[slot])};
             return {};
         }},
        {"body",
         {Kind::String, Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             if (s->bodyText)
                 throw std::runtime_error("Mail body is already supplied");
             s->bodyText = s->content->format(behavior, s->locale, std::get<std::string>(a[0]),
                                              {{"value", std::get<std::string>(a[1])}});
             return {};
         }},
        {"close",
         {},
         Kind::Nil,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             if ((s->call != "activate" && s->call != "poll") || s->action || s->reply || s->notice)
                 throw std::runtime_error("Invalid mail close");
             s->action = "close";
             return {};
         }},
        {"erase",
         {},
         Kind::Nil,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             s->guard("activate");
             if (!s->current() || s->action || s->reply || s->notice)
                 throw std::runtime_error("Invalid mail deletion");
             s->action = "delete";
             return {};
         }},
        {"reply",
         {Kind::String, Kind::String, Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("activate");
             if (!s->current() || s->action || s->reply || s->notice)
                 throw std::runtime_error("Invalid mail reply");
             for (const auto &value : a) {
                 const auto &text = std::get<std::string>(value);
                 if (text.size() > 65536)
                     throw std::runtime_error("Mail reply exceeds its text limit");
                 TextBuffer checked(*s->data, text);
             }
             s->reply =
                 MailPrefill{std::get<std::string>(a[0]), std::get<std::string>(a[1]), std::get<std::string>(a[2])};
             return {};
         }},
        {"unavailable",
         {Kind::String, Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("activate");
             if (s->action || s->reply || s->notice)
                 throw std::runtime_error("Invalid mail notice");
             s->notice = std::pair{s->lookup(std::get<std::string>(a[0])), s->lookup(std::get<std::string>(a[1]))};
             return {};
         }}};
    _state->instance = content.activate(behavior, std::move(api), _state->cancellation);
    _state->invoke("start");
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
        if (s.session->state()->speed) {
            const std::array<ScriptValue, 2> args{std::int64_t(now / 1000), s.current()};
            s.invoke("poll", args);
        }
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
    s.painter.draw(*s.labels[0]);
    for (unsigned i = 0; i < 3; ++i) {
        s.backgrounds.button(headerBounds[i], s.buttons->state(s.controls[i + 2]));
        s.painter.draw(s.captions[i]->shown);
        s.backgrounds.button(footerBounds[i], s.buttons->state(s.controls[i + 5]));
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
