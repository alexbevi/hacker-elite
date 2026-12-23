// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/remote_page_input.h"
#include "game/game_session.h"
#include "ui/message_box.h"

namespace HackerElite {
enum class LogScreenSource { Computer, BankStatement };
class LogScreenPage final : public RemotePageInput {
  public:
    static constexpr std::string_view target = "hacker-elite:remote-logs";
    // Shared services, renderer and session outlive this embedded page.
    LogScreenPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                  MessageBox &messages, GameSession &session, std::uint32_t now,
                  LogScreenSource source = LogScreenSource::Computer,
                  const SessionAuthentication *pending = nullptr,
                  const RetainedLanMenuChoice *choice = nullptr, const ContentSet *views = nullptr);
    ~LogScreenPage() override;
    LogScreenPage(const LogScreenPage &) = delete;
    LogScreenPage &operator=(const LogScreenPage &) = delete;
    void start() noexcept;
    void reload(const ContentSet &content, std::uint32_t now);
    bool event(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now);
    void draw() override;
    void publishWorld(const SessionState &preview, const std::function<void()> &publish);
    bool takeMenuRequest();
    bool isStatement() const noexcept;
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;
  private:
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
