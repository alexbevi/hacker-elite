// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/mission_pane.h"
#include "ui/document_pane.h"
#include "i18n/text_buffer.h"
#include <utility>

namespace HackerElite {
namespace {
constexpr DocumentPane::Layout layout{
    "mission_", {"employer", "payment", "description"}, "mission_details",
    {SDL_Rect{728, 210, 289, 15}, SDL_Rect{728, 230, 289, 15}, SDL_Rect{728, 250, 289, 30}},
    {728, 285, 289, 413}};
} // namespace
struct MissionPane::State {
    const IcuData *data;
    const ContentSet *content;
    ButtonManager *buttons;
    MessageBox *messages;
    const GameSession *session;
    NotificationIdentity identity;
    SessionMission snapshot;
    std::string locale, agent;
    std::uint64_t revision;
    bool failed = false, cancelled = false, requested = false;
    ScriptCancellation cancellation;
    DocumentPane document;
    bool abandonConfirmed = false, pendingAbandon = false;
    std::optional<RemoteText> confirmLabel;
    std::weak_ptr<Button> dialog;
    std::optional<std::string> error;
    std::optional<MailPrefill> pendingReply;
    std::optional<std::uint32_t> lastPoll;
    std::uint32_t now;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, const FontSet &f, const Theme &t, ButtonManager &b,
          MessageBox &m, const GameSession &s, NotificationIdentity entry, std::string language, std::uint32_t time,
          bool force, ScriptCancellation token)
        : data(&d), content(&c), buttons(&b), messages(&m), session(&s), identity(entry),
          snapshot(s.state()->missions.at(entry.index)), locale(std::move(language)),
          agent(s.state()->profile.registration.name), revision(s.revision()),
          cancellation(std::move(token)), document(r, d, f, t, b, layout, !force && locale == "en"),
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
    void cancel() {
        cancelled = true;
        requested = false;
        pendingReply.reset();
        pendingAbandon = false;
        document.cancel();
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = "org.hackerelite.base:desktop.mission." + std::string(key);
        return arguments.empty() ? content->catalogs().lookup(locale, id)
                                 : content->catalogs().format(locale, id, arguments);
    }
    std::string hostName(const SessionState &model, const std::string &address) const {
        if (const auto *host = model.findHost(address))
            return formatSessionText(*content, locale, host->name);
        return catalog("invalid", {{"address", address}}).message.text;
    }
    void fail(const std::exception &why) {
        if (failed)
            return;
        failed = true;
        requested = false;
        pendingReply.reset();
        pendingAbandon = false;
        document.stop();
        error = why.what();
        if (messages->showError(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    CatalogSelection prepare(const SessionState &model) {
        constexpr std::array<std::string_view, 4> names{"title", "close", "reply", "abandon"};
        for (unsigned i = 0; i < names.size(); ++i) {
            document.setLabel(i, catalog(names[i]));
            document.setTooltip(i, catalog(std::string(names[i]) + ".tooltip").message.text);
        }
        document.setScrollTooltips({catalog("scroll.up").message.text, catalog("scroll.track").message.text,
                                    catalog("scroll.down").message.text});
        confirmLabel = document.prepareLabel(3, catalog("abandon.confirm"));
        const std::array values{
            catalog("employer", {{"employer", formatSessionText(*content, locale, snapshot.employer)}}),
            catalog("payment", {{"payment", std::int64_t(snapshot.payment)}}),
            catalog("description", {{"description", formatSessionText(*content, locale, snapshot.description)}})};
        for (unsigned i = 0; i < values.size(); ++i) {
            auto target = values[i];
            if (target.message.text.size() > 65536)
                throw std::runtime_error("Mission caption exceeds 65536 bytes");
            document.prepareCaption(i, std::move(target), now, i == 2 ? 200 : 100);
        }
        auto text = formatSessionText(*content, locale, snapshot.details);
        if (!snapshot.links.empty()) {
            text += catalog("links.heading").message.text;
            for (const auto &address : snapshot.links)
                text += catalog("link", {{"host", hostName(model, address)}}).message.text;
        }
        return catalog("body", {{"details", text}});
    }
    void activate(DocumentPane::Action action) {
        if (!live() || failed || requested || pendingReply || pendingAbandon || messages->visible())
            return;
        try {
            if (!document.registered())
                throw std::runtime_error("Mission registrations changed");
            if (action == DocumentPane::Action::Close || !current())
                requested = true;
            else if (action == DocumentPane::Action::Abandon) {
                if (!abandonConfirmed) {
                    document.setLastActionLabel(std::move(*confirmLabel));
                    abandonConfirmed = true;
                } else pendingAbandon = true;
            } else if (action == DocumentPane::Action::Reply) {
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
                       const GameSession &session, const Resources &resources, NotificationIdentity entry, std::uint32_t now,
                       bool localized, ScriptCancellation cancellation) {
    if (!session.state() || !session.state()->bootComplete || entry.kind != NotificationKind::Mission ||
        entry.index >= session.state()->missions.size() || session.state()->missions[entry.index].id != entry.id)
        throw std::runtime_error("Mission requires a current mission in a booted session");
    session.state()->validate(content);
    _state = std::make_shared<State>(renderer, data, content, fonts, theme, buttons, messages, session, entry,
                                     std::move(locale), now, localized, std::move(cancellation));
    auto body = _state->prepare(*session.state());
    const auto weak = std::weak_ptr<State>(_state);
    using Action = DocumentPane::Action;
    _state->document.attach(resources, body, {Action::Close, Action::Reply, Action::Abandon}, [weak](Action action) {
        if (auto state = weak.lock())
            state->activate(action);
    }, "Mission control is already owned");
}
MissionPane::~MissionPane() = default;
void MissionPane::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void MissionPane::event(const SDL_Event &event) {
    auto &s = *_state;
    if (s.live() && ((!s.failed && !s.messages->visible()) || event.type == SDL_EVENT_MOUSE_BUTTON_UP ||
                     event.type == SDL_EVENT_WINDOW_FOCUS_LOST))
        s.document.event(event);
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
        if (!s.document.registered())
            throw std::runtime_error("Mission registrations changed");
        s.document.updateCaptions(now);
        if (s.session->state()->speed)
            s.poll();
    } catch (const std::exception &why) {
        if (!s.failed)
            s.fail(why);
    }
}
void MissionPane::draw() {
    auto &s = *_state;
    if (!s.live() || !s.document.registered())
        return;
    s.document.draw();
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
    return s.live() && !s.failed && s.document.animating();
}
std::optional<std::string> MissionPane::takeError() { return std::exchange(_state->error, {}); }
NotificationIdentity MissionPane::entry() const { return _state->identity; }
std::vector<std::shared_ptr<Button>> MissionPane::registrations() const {
    return _state->document.registrations();
}
void MissionPane::cancel() { _state->cancel(); }
} // namespace HackerElite
