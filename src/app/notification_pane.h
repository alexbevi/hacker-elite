// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/game_entry.h"
#include "app/view_list.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "ui/mail_prefill.h"
#include "app/local_pane.h"
#include <utility>

namespace HackerElite {
class NotificationPane final : public LocalPane {
public:
    NotificationPane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                     ButtonManager &buttons, MessageBox &messages, GameSession &session, NotificationIdentity entry,
                     std::uint32_t now, std::string_view operation, ScriptCancellation cancellation = {});
    std::string_view routeName() const { return _form->operation; }
    std::unique_ptr<NotificationPane> prepareReload(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                                    const ContentSet &content, std::uint32_t now) const;
    NotificationPane(const NotificationPane &) = delete;
    NotificationPane &operator=(const NotificationPane &) = delete;
    void setEventTime(std::uint32_t now) noexcept { _now = now; }
    void event(const SDL_Event &event);
    void update(std::uint32_t now);
    void draw() override;
    bool takeCloseRequest() { return live() && std::exchange(_close, false); }
    std::optional<MailReplyRequest> takeReplyRequest();
    bool animating() const override { return live() && !_failed && _view->animating(); }
    std::optional<Command> takeCommand() override;
    std::string_view diagnosticSource() const override { return isMission() ? "desktop.mission" : "desktop.mail"; }
    std::optional<std::string> takeError() override { return std::exchange(_error, {}); }
    bool current() const;
    bool isMission() const { return _entry.kind == NotificationKind::Mission; }
    std::optional<NotificationIdentity> takeAbandonRequest();
    NotificationIdentity entry() const { return _entry; }
    const std::optional<PlaySound> &closeSound() const override { return _closeSound; }
    std::vector<std::shared_ptr<Button>> registrations() const override;
    void cancel();

private:
    struct Reply {
        std::string subject, body, argument, value;
    };
    bool live() const;
    bool registered() const;
    std::string text(const SessionText &value) const;
    std::string hostName(const std::string &address) const;
    ScriptHostFunction fieldText(const SessionMessage &message) const;
    ScriptHostFunction fieldText(const SessionMission &mission) const;
    void composeReply(MailPrefill &fields, ScriptHostFunction readField) const;
    void compose(ViewList::Model &model);
    void compose(const SessionMessage &message);
    void compose(const SessionMission &mission);
    void activate(const std::string &action);
    void reply();
    void fail(const std::exception &why);

    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    GameSession &_session;
    NotificationIdentity _entry;
    ScriptCancellation _cancellation;
    std::uint64_t _revision;
    std::uint32_t _now;
    std::string _agent, _sender;
    bool _namedFields = false, _composeReply = false;
    std::shared_ptr<GameEntry::Form> _form;
    std::unique_ptr<ViewList> _view;
    std::optional<PlaySound> _closeSound;
    std::optional<ViewCanvas::Caption> _alternate;
    bool _alternateShown = false, _abandon = false, _delete = false;
    std::optional<Reply> _reply;
    std::optional<MailPrefill> _pending;
    std::optional<std::string> _error;
    std::optional<std::uint32_t> _lastPoll;
    std::uint32_t _interval = 0;
    bool _pollPaused = false, _close = false, _failed = false;
};
}
