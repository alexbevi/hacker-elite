// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/remote_page_input.h"
#include "game/game_session.h"
#include "game/tutorial_progression.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"

namespace HackerElite {
class FileServerPage final : public RemotePageInput {
  public:
    static std::string_view operation() { return remoteOperationName(RemoteOperation::ListFiles); }
    // Shared services, renderer and session outlive this embedded page.
    // Pending authentication and retained menu choices are borrowed during construction.
    FileServerPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
                   GameSession &session, std::uint32_t now, const SessionAuthentication *pending = nullptr,
                   const RetainedLanMenuChoice *choice = nullptr, const ContentSet *views = nullptr);
    ~FileServerPage() override;
    FileServerPage(const FileServerPage &) = delete;
    FileServerPage &operator=(const FileServerPage &) = delete;
    void start() noexcept;
    void reload(const ContentSet &content, std::uint32_t now);
    bool event(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now);
    void draw() override;
    void publishWorld(const SessionState &preview, const std::function<void()> &publish);
    void publishFileBank(std::string_view address, const FileBank &preview, const std::function<void()> &publish);
    bool takeMenuRequest();
    TutorialRemotePage observation() const;
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;

  private:
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
