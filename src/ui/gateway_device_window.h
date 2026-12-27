// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/task_window.h"
#include "game/gateway_device.h"
#include "game/task_registry.h"
#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"

namespace HackerElite {
class GameSession;

class GatewayDeviceWindow : public TaskWindow {
public:
    enum class Request { Confirm, Close };
    GatewayDeviceWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
                        std::string locale, const FontSet &fonts, const Theme &theme,
                        ButtonManager &buttons, MessageBox &messages, GameSession &session,
                        TaskHandle task, bool localized, std::string target);
    ~GatewayDeviceWindow() override;

    TaskHandle task() const override { return _task; }
    bool active() const override;
    bool armed() const { return _phase == Phase::Armed; }
    void arm(std::uint32_t now);
    void showMissingDevice(std::uint32_t now);
    void update(std::uint32_t now);
    void draw() override;
    void raise() override;
    std::optional<Request> takeRequest(bool canDestruct);

private:
    enum class Phase { Ready, Armed, Missing };
    struct TitleReveal {
        CatalogSelection label;
        std::uint32_t duration = 0;
    };
    std::string openView() const;
    void bind(Button &button, Request action);
    void composeConfirmation();
    void revealTitle(Phase phase, std::uint32_t now);
    const TitleReveal &titleFor(Phase phase) const;
    void composeSensor();
    void updateSensorAppearance(std::string_view phase, std::int32_t proximity);

    SDL_Renderer &_renderer;
    const IcuData &_data;
    const ContentSet &_content;
    std::string _locale;
    const FontSet &_fonts;
    GameSession &_session;
    TaskHandle _task;
    std::string _target;
    bool _reference, _sensor;
    Phase _phase = Phase::Ready;
    std::int32_t _proximity = 0;
    std::string _sensorState;
    Rgb _sensorColor{}, _sensorOutline{};
    PublicServerControls _controls;
    ButtonBackgrounds _backgrounds;
    RemoteTextPainter _text;
    std::array<RemoteText, 3> _labels;
    CaptionReveal _titleReveal;
    std::array<TitleReveal, 2> _confirmationTitles;
    std::shared_ptr<std::optional<Request>> _intent = std::make_shared<std::optional<Request>>();
};
} // namespace HackerElite
