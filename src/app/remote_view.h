// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/view_route.h"
#include "game/session_command.h"
#include "game/tutorial_progression.h"
#include "app/view_source.h"
#include "app/remote_page_input.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"
#include <functional>

namespace HackerElite {
struct RemoteCheckout {
    const ContentSet &rules;
    GatewayDefinitions &gateways;
    std::function<void(SessionSoftwarePurchase &)> software;
    std::function<void(SessionHardwarePurchase &)> hardware;
    std::function<void(SessionGatewayPurchase &)> gateway;
};

class RemoteView final : public RemotePageInput {
  public:
    static ViewRoute lookup(const ContentSet &content, RemoteOperation operation);
    // Shared services, renderer and session outlive this embedded page tree.
    RemoteView(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons, MessageBox &messages,
               GameSession &session, std::uint32_t now, RemoteOperation operation, ViewRoute route,
               const RemoteView *previous = nullptr, std::optional<RemoteCheckout> checkout = {});
    ~RemoteView() override;
    RemoteView(const RemoteView &) = delete;
    RemoteView &operator=(const RemoteView &) = delete;
    void commitEntry();
    void start() noexcept;
    bool event(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    RemoteOperation operation() const;
    TutorialRemotePage observation() const;
    bool takeMenuRequest();
    bool stopsOnError() const;
    std::vector<SoundCommand> takeSoundCommands();
    std::optional<PreparedSessionCommand> takeCommand();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
