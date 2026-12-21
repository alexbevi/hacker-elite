// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/mail_reader.h"
#include "ui/document_pane.h"
#include "i18n/text_buffer.h"
#include "game/game_date.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr DocumentPane::Layout layout{
    "email_", {"from", "date", "subject"}, "email_body",
    {SDL_Rect{728, 210, 289, 30}, SDL_Rect{728, 245, 289, 15}, SDL_Rect{728, 265, 289, 30}},
    {728, 300, 289, 398}};
constexpr std::array<std::string_view, 3> slots{"sender", "date", "subject"};
RemoteText mailHeader(const IcuData &data, const FontSet &fonts, const CatalogSelection &value,
                      SDL_Rect bounds, bool reference) {
    const bool legacy = reference && value.provider == "org.hackerelite.base" && value.message.locale == "en" &&
                        std::ranges::all_of(value.message.text, [](unsigned char c) { return c < 128; });
    if (legacy)
        return prepareRemoteText(data, fonts, value, RemoteTextStyle::LocalText, bounds, true);
    RemoteText result{value.message.text,
                      RemoteTextStyle::LocalText,
                      FontRole::Small,
                      bounds,
                      false,
                      {},
                      prepareTextBox(data, value.message.text, value.message.locale, "mail.header", fonts,
                                     {bounds.x + 10, bounds.y, bounds.w - 10, bounds.h}, FontRole::Small,
                                     TextAlignment::Start)};
    result.shaped->baseline = bounds.y + std::max(10, result.shaped->above);
    return result;
}
} // namespace
struct MailReader::State {
    const IcuData *data;
    const ContentSet *content;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    NotificationIdentity identity;
    SessionMessage snapshot;
    std::string locale, agent;
    std::uint64_t revision;
    bool failed = false, cancelled = false, requested = false;
    ScriptCancellation cancellation;
    DocumentPane document;
    std::weak_ptr<Button> dialog;
    std::optional<std::string> error;
    std::optional<MailPrefill> pendingReply;
    std::optional<std::uint32_t> lastPoll;
    std::uint32_t now;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, const FontSet &f, const Theme &t, ButtonManager &b,
          MessageBox &m, GameSession &s, NotificationIdentity entry, std::string language, std::uint32_t time,
          bool force, ScriptCancellation token)
        : data(&d), content(&c), buttons(&b), messages(&m), session(&s), identity(entry),
          snapshot(s.state()->messages.at(entry.index)), locale(std::move(language)),
          agent(s.state()->profile.registration.name), revision(s.revision()),
          cancellation(std::move(token)), document(r, d, f, t, b, layout, !force && locale == "en", mailHeader),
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
    void cancel() {
        cancelled = true;
        requested = false;
        pendingReply.reset();
        document.cancel();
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
    std::string hostName(const SessionState &model, const std::string &address) const {
        if (const auto *host = model.findHost(address))
            return formatSessionText(*content, locale, host->name);
        return format("invalid", address);
    }
    void fail(const std::exception &why) {
        if (failed)
            return;
        failed = true;
        requested = false;
        pendingReply.reset();
        document.stop();
        error = why.what();
        if (messages->showError(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    CatalogSelection prepare(const SessionState &model) {
        constexpr std::array<std::string_view, 4> names{"title", "close", "reply", "delete"};
        for (unsigned i = 0; i < names.size(); ++i) {
            document.setLabel(i, catalog(names[i]));
            document.setTooltip(i, catalog(std::string(names[i]) + ".tooltip").message.text);
        }
        document.setScrollTooltips({catalog("scroll.up").message.text, catalog("scroll.track").message.text,
                                    catalog("scroll.down").message.text});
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
            document.prepareCaption(i, std::move(target), now, 100);
        }
        auto text = formatSessionText(*content, locale, snapshot.body);
        if (!snapshot.links.empty()) {
            text += catalog("links.heading").message.text;
            for (const auto &address : snapshot.links)
                text += format("link", hostName(model, address));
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
                text += format("code.host", hostName(model, code->address)) + format("code.value", code->value);
        }
        if (snapshot.attachment)
            text += format("attachment", snapshot.attachment->title);
        return catalog("body", {{"value", text}});
    }
    void activate(DocumentPane::Action action) {
        if (!live() || failed || requested || pendingReply || messages->visible())
            return;
        try {
            if (!document.registered())
                throw std::runtime_error("Mail registrations changed");
            if (action == DocumentPane::Action::Delete) {
                session->deleteInboxMessage(revision, identity.index, identity.id);
                requested = true;
            } else if (action == DocumentPane::Action::Close || !current()) {
                requested = true;
            } else if (action == DocumentPane::Action::Reply) {
                if (snapshot.sender.empty()) {
                    if (messages->showError(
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
    auto body = _state->prepare(*session.state());
    const auto weak = std::weak_ptr<State>(_state);
    using Action = DocumentPane::Action;
    _state->document.attach(resources, body, {Action::Close, Action::Reply, Action::Delete}, [weak](Action action) {
        if (auto state = weak.lock())
            state->activate(action);
    }, "Mail control is already owned");
}
MailReader::~MailReader() = default;
void MailReader::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void MailReader::event(const SDL_Event &event) {
    auto &s = *_state;
    if (s.live() && ((!s.failed && !s.messages->visible()) || event.type == SDL_EVENT_MOUSE_BUTTON_UP ||
                     event.type == SDL_EVENT_WINDOW_FOCUS_LOST))
        s.document.event(event);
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
        if (!s.document.registered())
            throw std::runtime_error("Mail registrations changed");
        s.document.updateCaptions(now);
        if (s.session->state()->speed)
            s.poll();
    } catch (const std::exception &why) {
        if (!s.failed)
            s.fail(why);
    }
}
void MailReader::draw() {
    auto &s = *_state;
    if (!s.live() || !s.document.registered())
        return;
    s.document.draw();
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
    return s.live() && !s.failed && s.document.animating();
}
std::optional<std::string> MailReader::takeError() { return std::exchange(_state->error, {}); }
NotificationIdentity MailReader::entry() const { return _state->identity; }
std::vector<std::shared_ptr<Button>> MailReader::registrations() const {
    return _state->document.registrations();
}
void MailReader::cancel() { _state->cancel(); }
} // namespace HackerElite
