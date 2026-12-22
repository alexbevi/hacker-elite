// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/catalog_login_options.h"
#include "game/world_security.h"
#include "ui/button_background.h"
#include "ui/pane_presentation.h"
#include "ui/remote_text.h"
#include "ui/image_texture.h"

namespace HackerElite {
class GameSession;
class MessageBox;

class ConnectionAnalysisPane final : public PanePresentation {
public:
    ConnectionAnalysisPane(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                           const MessageBox &messages, GameSession &session, std::uint32_t now);
    ~ConnectionAnalysisPane() override;
    ConnectionAnalysisPane(const ConnectionAnalysisPane &) = delete;
    ConnectionAnalysisPane &operator=(const ConnectionAnalysisPane &) = delete;

    struct TargetRequest {
        std::string endpoint;
        std::size_t ordinal;
        SDL_Rect bounds;
    };
    std::optional<TargetRequest> takeTargetRequest();
    void update(GameSession &session, std::uint32_t now);
    void draw() override;
    bool takeCloseRequest();
    std::vector<std::shared_ptr<Button>> registrations() const override {
        return {_controls.begin(), _controls.end()};
    }
    bool animating() const override { return !_target.empty(); }

private:
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const;
    RemoteText text(std::string_view key, SDL_Rect bounds, const MessageArguments &arguments = {}) const;
    void publish(std::string_view target, std::string_view name, std::span<const SecuritySystemState> systems,
                 bool available, bool revealed);

    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    ButtonBackgrounds _backgrounds;
    RemoteTextPainter _painter;
    using IconStates = std::array<std::unique_ptr<ImageTexture>, 3>;
    std::array<IconStates, 4> _icons;
    std::unique_ptr<ImageTexture> _unknown;
    Rgb _routeInk;
    std::array<std::shared_ptr<Button>, 7> _controls;
    RemoteText _gateway;
    RemoteText _closeLabel;
    std::array<RemoteText, 4> _details{};
    std::array<SecuritySystemState, 3> _systems{};
    std::string _target;
    std::size_t _count = 0;
    std::uint32_t _refreshAt = 0;
    std::uint32_t _now = 0;
    int _monitored = -1;
    bool _available = false;
    bool _revealed = false;
    bool _initialized = false;
    bool _close = false;
    std::optional<TargetRequest> _targetRequest;
};
}
