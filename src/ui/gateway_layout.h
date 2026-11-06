// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"
#include "resources/gateway_definitions.h"
#include "resources/resources.h"
#include "ui/message_box.h"
#include "ui/remote_text.h"

namespace HackerElite {
SDL_Rect gatewayLayoutBounds(int width, int height);
class GatewayLayout {
public:
    // Shared renderer, content, fonts, controls/dialogs, session and definition outlive this owner.
    GatewayLayout(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                  const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                  const GameSession &session, const GatewayDefinition &definition, const Resources &resources,
                  std::uint32_t now, bool forceLocalized = false, ScriptCancellation cancellation = {});
    ~GatewayLayout();
    GatewayLayout(const GatewayLayout &) = delete;
    GatewayLayout &operator=(const GatewayLayout &) = delete;
    void setEventTime(std::uint32_t now) noexcept;
    void draw();
    bool takeCloseRequest();
    std::optional<std::string> takeError();
    void cancel();

private:
    friend class Desktop;
    std::vector<std::shared_ptr<Button>> registrations() const;
    void raise();
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
