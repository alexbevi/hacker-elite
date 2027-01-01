// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/local_pane.h"
#include "app/view_form.h"
#include "app/view_poll_policy.h"

namespace HackerElite {
class GameSession;
struct SessionMessage;
struct SessionMission;
struct SessionText;
struct SessionState;

// Projects one captured entry onto a form. The pane owns composition and commands.
class NotificationDocument {
public:
    NotificationDocument(const CatalogLoginData &shared, GameSession &session, NotificationIdentity entry);
    std::vector<ScriptHostFunction> openBindings();
    void compose(ViewForm &view, std::uint32_t now, std::optional<PlaySound> &closeSound,
                 const SessionState *candidate, const NotificationDocument *previous);
    void selectPollPolicy(const ContentSet &content, std::uint32_t now);
    bool poll(std::uint32_t now);
    std::optional<LocalPane::Command> act(ViewForm &view, const ViewForm::Event &event, std::uint32_t now,
                                         std::optional<std::string> &error);

    GameSession &session() const { return _session; }
    NotificationIdentity entry() const { return _entry; }
    bool current() const;
    bool isMission() const { return _entry.kind == NotificationKind::Mission; }

private:
    struct Reply {
        std::string subject, body, argument, value;
    };

    std::string text(const ViewForm &view, const SessionText &value) const;
    std::array<ScriptValue, 5> pollFacts(std::uint32_t seconds) const;
    bool matches(const SessionState &state) const;
    std::string hostName(const ViewForm &view, const SessionState &state, const std::string &address) const;
    ScriptHostFunction fieldText(const ViewForm &view, const SessionMessage &message) const;
    ScriptHostFunction fieldText(const ViewForm &view, const SessionMission &mission) const;
    ViewList::Model model(ViewForm &view, const SessionState &state, const SessionMessage &message);
    ViewList::Model model(ViewForm &view, const SessionState &state, const SessionMission &mission);
    MailReplyRequest reply(const ViewForm &view) const;
    void composeReply(const ViewForm &view, MailPrefill &fields, std::span<const ScriptValue> args,
                      std::vector<ScriptHostFunction> bindings, std::string_view composer = {}) const;
    void showAlternate(ViewForm &view);

    const CatalogLoginData &_shared;
    GameSession &_session;
    NotificationIdentity _entry;
    std::uint64_t _revision;
    std::string _sender;
    bool _namedFields = false, _composeReply = false, _alternateShown = false;
    std::optional<ViewCanvas::Caption> _alternate;
    std::optional<Reply> _reply;
    std::optional<ViewPollPolicy> _poll;
    std::optional<std::uint32_t> _lastPoll;
    std::uint32_t _interval = 0;
    bool _pollPaused = false;
};
}
