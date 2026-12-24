// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "audio/sound_command.h"
#include "game/session_hud_state.h"
#include "ui/pane_presentation.h"
#include <functional>
#include <optional>
#include <variant>

struct SDL_Renderer;

namespace HackerElite {
class ButtonManager;
struct CatalogLoginData;
class MessageBox;
class ViewForm;
struct SessionGateway;
struct GatewayDefinition;

class InspectionPane final : public PanePresentation {
public:
    enum class Display { Pane, Layout };
    // Hardware is borrowed only during composition. No file banks or live session references are retained.
    struct Hardware {
        const SessionGateway &gateway;
        const GatewayDefinition &definition;
        Display display = Display::Pane;
    };
    enum class Action { Close, Layout };
    using Source = std::variant<HudStatusState, Hardware>;
    using IsCurrent = std::function<bool()>;
    InspectionPane(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
                   Source source, IsCurrent current, std::uint32_t now);
    ~InspectionPane() override;
    void setEventTime(std::uint32_t now) noexcept { _now = now; }
    void update(std::uint32_t now);
    void preflight(HudStatusRatings ratings);
    void draw() override;
    void raise();
    bool animating() const override;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    const std::optional<PlaySound> &closeSound() const { return _closeSound; }
    bool isStatus() const { return _objectives.has_value(); }
    std::optional<Action> takeRequest();
    std::optional<std::string> takeError();
    void cancel();

private:
    std::unique_ptr<ViewForm> compose(std::variant<HudStatusRatings, Hardware> source,
                                      std::optional<PlaySound> &cue);
    bool registered() const;
    void failure(const std::exception &why);

    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    std::optional<std::vector<std::uint32_t>> _objectives;
    IsCurrent _current;
    std::uint32_t _now;
    std::unique_ptr<ViewForm> _view;
    std::optional<PlaySound> _closeSound;
    std::optional<std::string> _error;
    std::weak_ptr<Button> _dialog;
    std::optional<Action> _request;
    bool _failed = false;
};
} // namespace HackerElite
