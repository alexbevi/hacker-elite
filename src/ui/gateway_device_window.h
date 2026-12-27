// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/task_window.h"
#include "game/gateway_device.h"
#include "game/task_registry.h"
#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <map>

namespace HackerElite {
class GameSession;

class GatewayDeviceWindow : public TaskWindow {
public:
    enum class Request { Replace, Close };
    GatewayDeviceWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
                        std::string locale, const FontSet &fonts, const Theme &theme,
                        ButtonManager &buttons, MessageBox &messages, GameSession &session,
                        TaskHandle task, bool localized, std::string target);
    ~GatewayDeviceWindow() override;

    TaskHandle task() const override { return _task; }
    bool active() const override;
    void update(std::uint32_t now);
    void draw() override;
    void raise() override;
    std::optional<Request> takeRequest(std::uint32_t now, bool canReplace);
    std::optional<Request> deviceUnavailable(std::uint32_t now);

private:
    enum class Intent { Confirm, Cancel };
    struct TitleReveal {
        CatalogSelection label;
        std::uint32_t duration = 0;
    };
    void bind(Button &button, Intent action);
    void composeConfirmation();
    std::optional<Request> respond(std::string_view event, std::uint32_t now);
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
    std::int32_t _proximity = 0;
    std::string _viewState;
    Rgb _sensorColor{}, _sensorOutline{};
    PublicServerControls _controls;
    ButtonBackgrounds _backgrounds;
    RemoteTextPainter _text;
    std::array<RemoteText, 3> _labels;
    CaptionReveal _titleReveal;
    std::map<std::string, TitleReveal, std::less<>> _confirmationTitles;
    const TitleReveal *_revealing = nullptr;
    bool _replacementPending = false;
    std::shared_ptr<std::optional<Intent>> _intent = std::make_shared<std::optional<Intent>>();
};
} // namespace HackerElite
