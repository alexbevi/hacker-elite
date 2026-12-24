// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/game_session.h"
#include "ui/message_box.h"
#include "ui/notification_identity.h"
#include "ui/scroll_text.h"
#include "ui/mail_prefill.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class MailReader final : public PanePresentation {
public:
    // All shared services outlive this local pane. Mail is captured by value.
    MailReader(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
               const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
               GameSession &session, const Resources &resources, NotificationIdentity entry, std::uint32_t now,
               bool forceLocalized = false, ScriptCancellation cancellation = {});
    ~MailReader() override;
    MailReader(const MailReader &) = delete;
    MailReader &operator=(const MailReader &) = delete;
    void setEventTime(std::uint32_t now) noexcept;
    void event(const SDL_Event &event);
    void update(std::uint32_t now);
    void draw() override;
    bool takeCloseRequest();
    std::optional<MailReplyRequest> takeReplyRequest();
    bool animating() const override;
    std::optional<std::string> takeError();
    NotificationIdentity entry() const;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
