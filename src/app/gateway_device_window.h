// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_canvas.h"
#include "ui/task_window.h"

namespace HackerElite {
class GameSession;

class GatewayDeviceWindow : public TaskWindow {
public:
    enum class Request { Replace, Close };
    GatewayDeviceWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
                        GameSession &session, TaskHandle task, std::uint32_t now, std::string target);
    ~GatewayDeviceWindow() override;

    TaskHandle task() const override { return _task; }
    bool active() const override;
    bool animating() const override;
    void update(std::uint32_t now);
    void draw() override;
    void raise() override;
    std::optional<Request> takeRequest(std::uint32_t now, bool canReplace);
    std::optional<Request> deviceUnavailable(std::uint32_t now);

private:
    enum class Intent { Confirm, Cancel };
    const std::vector<std::shared_ptr<Button>> &registrations() const;
    void bind(Button &button, Intent action);
    void composeConfirmation(MessageBox &messages);
    std::optional<Request> respond(std::string_view event, std::uint32_t now);
    void composeSensor(MessageBox &messages);
    void updateSensorAppearance(std::string_view phase, std::int32_t proximity);

    SDL_Renderer &_renderer;
    ViewSource _source;
    ButtonManager &_buttons;
    GameSession &_session;
    TaskHandle _task;
    std::uint32_t _now;
    std::string _target, _viewState;
    std::int32_t _proximity = 0;
    Rgb _sensorColor{}, _sensorOutline{};
    std::unique_ptr<ViewCanvas> _confirmation;
    std::optional<PublicServerControls> _sensorControls;
    bool _replacementPending = false;
    std::shared_ptr<std::optional<Intent>> _intent = std::make_shared<std::optional<Intent>>();
};
} // namespace HackerElite
