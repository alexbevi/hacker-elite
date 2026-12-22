// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/game_session.h"
#include "ui/scroll_text.h"
#include "ui/message_box.h"
#include "ui/mail_prefill.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class MailComposer final : public PanePresentation {
public:
    // Shared services/window outlive the local pane. Draft storage is explicit.
    // Optional prefill is borrowed only during construction.
    MailComposer(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                 const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                 GameSession &session, const Resources &resources, const SessionDraft &initial, std::uint32_t now,
                 bool forceLocalized = false, ScriptCancellation cancellation = {},
                 const MailPrefill *prefill = nullptr);
    ~MailComposer() override;
    MailComposer(const MailComposer &) = delete;
    MailComposer &operator=(const MailComposer &) = delete;
    void setEventTime(std::uint32_t now) noexcept;
    // Keyboard/text input only, plus non-dispatching scrollbar observation.
    bool event(const SDL_Event &event);
    void synchronizeInput();
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    void storeState();
    SessionDraft draft() const;
    std::optional<SessionDraft> takeSendRequest();
    bool takeCloseRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
