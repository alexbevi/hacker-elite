// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"
#include "ui/scroll_text.h"
#include "ui/message_box.h"

namespace HackerElite {
class MailComposer {
public:
    // Shared services/window outlive the local pane. Draft storage is explicit.
    MailComposer(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                 const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                 GameSession &session, const Resources &resources, const SessionDraft &initial, std::uint32_t now,
                 bool forceLocalized = false, ScriptCancellation cancellation = {});
    ~MailComposer();
    MailComposer(const MailComposer &) = delete;
    MailComposer &operator=(const MailComposer &) = delete;
    void setEventTime(std::uint32_t now) noexcept;
    // Keyboard/text input only, plus non-dispatching scrollbar observation.
    bool event(const SDL_Event &event);
    void synchronizeInput();
    void draw();
    bool animating() const;
    void storeState();
    SessionDraft draft() const;
    bool takeCloseRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const;
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
