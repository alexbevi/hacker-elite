// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/task_window.h"
#include "game/task_registry.h"
#include "ui/button_manager.h"
#include "ui/image_texture.h"

namespace HackerElite {
class CatalogSet;
class Resources;
class GameSession;
class MessageBox;

class SecurityBypassWindow : public TaskWindow {
public:
    enum class Request { Select, Pause, Close };
    SecurityBypassWindow(SDL_Renderer &renderer, const Resources &resources, const CatalogSet &catalogs,
                         std::string_view locale, ButtonManager &buttons, const MessageBox &messages,
                         GameSession &session, TaskHandle task);
    ~SecurityBypassWindow() override;
    TaskHandle task() const override { return _task; }
    bool active() const override;
    std::optional<Request> takeRequest();
    void anchor(SDL_Rect device, std::uint32_t now);
    void update(std::uint32_t now, bool analysisVisible);
    void raise() override;
    void draw() override;

private:
    void position(SDL_Point origin);

    ButtonManager &_buttons;
    GameSession &_session;
    TaskHandle _task;
    std::array<std::shared_ptr<Button>, 5> _controls;
    std::unique_ptr<ImageTexture> _background, _badge, _green, _red;
    std::array<std::unique_ptr<ImageTexture>, 3> _pause, _close;
    std::optional<Request> _request;
    SDL_Point _origin{100, 100}, _from{}, _to{};
    std::uint32_t _started = 0;
    bool _moving = false, _visible = true;
};
}
