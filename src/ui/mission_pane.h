// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/game_session.h"
#include "ui/message_box.h"
#include "ui/notification_identity.h"
#include "ui/scroll_text.h"
#include "ui/mail_prefill.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class MissionPane final : public PanePresentation {
public:
    // All shared services outlive this local pane. Mission is captured by value.
    MissionPane(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
               const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
               const GameSession &session, const Resources &resources, NotificationIdentity entry, std::uint32_t now,
               bool forceLocalized = false, ScriptCancellation cancellation = {});
    ~MissionPane() override;
    MissionPane(const MissionPane &) = delete;
    MissionPane &operator=(const MissionPane &) = delete;
    void setEventTime(std::uint32_t now) noexcept;
    void event(const SDL_Event &event);
    void update(std::uint32_t now);
    void draw() override;
    bool takeCloseRequest();
    std::optional<MailReplyRequest> takeReplyRequest();
    std::optional<NotificationIdentity> takeAbandonRequest();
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
