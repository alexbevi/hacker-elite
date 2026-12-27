// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/catalog_login_options.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "ui/scroll_text.h"
#include "ui/message_box.h"
#include "ui/mail_prefill.h"
#include "app/local_pane.h"

namespace HackerElite {
class MailComposer final : public LocalPane {
public:
    static constexpr std::string_view snapshot = "mail-draft";
    static constexpr std::string_view operation = "pane.composer";
    // Shared services/window outlive the local pane. Draft storage is explicit.
    // Optional prefill is borrowed only during construction.
    MailComposer(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                 ButtonManager &buttons, MessageBox &messages, GameSession &session, const SessionDraft &initial,
                 std::uint32_t now, ScriptCancellation cancellation = {}, const MailPrefill *prefill = nullptr,
                 std::string_view route = operation);
    std::string_view routeName() const;
    void reload(const CatalogLoginData &shared, const ContentSet &content, std::uint32_t now);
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
    bool takeCloseRequest();
    std::optional<Command> takeCommand() override;
    const std::optional<PlaySound> &closeSound() const override;
    std::optional<std::string> takeError() override;
    std::string_view diagnosticSource() const override { return "desktop.compose"; }
    std::vector<std::shared_ptr<Button>> registrations() const override;
    void cancel();

private:
    std::optional<SessionDraft> takeSendRequest();
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
