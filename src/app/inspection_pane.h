// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "audio/sound_command.h"
#include "game/session_hud_state.h"
#include "ui/pane_presentation.h"
#include <functional>
#include <optional>
#include <string_view>
#include <variant>

struct SDL_Renderer;

namespace HackerElite {
class ButtonManager;
class ContentSet;
struct CatalogLoginData;
class MessageBox;
class ViewForm;
struct SessionGateway;
struct GatewayDefinition;

class InspectionPane final : public PanePresentation {
public:
    enum class Display { Pane, Layout };
    // Capture display facts without retaining the file bank or borrowing from the live session.
    struct Hardware {
        const SessionGateway &gateway;
        const GatewayDefinition &definition;
        Display display = Display::Pane;
    };
    enum class Action { Close, Layout };
    using Source = std::variant<HudStatusState, Hardware>;
    using IsCurrent = std::function<bool()>;
    static std::string_view operation(const Source &source);
    std::string_view operation() const { return _operation; }
    InspectionPane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                   ButtonManager &buttons, MessageBox &messages, Source source, IsCurrent current, std::uint32_t now,
                   std::string_view route = {});
    ~InspectionPane() override;
    void setEventTime(std::uint32_t now) noexcept { _now = now; }
    void update(std::uint32_t now);
    void preflight(HudStatusRatings ratings);
    void reload(const ContentSet &content, std::uint32_t now);
    void draw() override;
    void raise();
    bool animating() const override;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    const std::optional<PlaySound> &closeSound() const { return _closeSound; }
    bool isStatus() const { return _status.has_value(); }
    std::optional<Action> takeRequest();
    std::optional<std::string> takeError();
    void cancel();

private:
    static constexpr std::string_view statusOperation = "pane.status";
    static constexpr std::string_view hardwareOperation = "pane.hardware";
    static constexpr std::string_view layoutOperation = "overlay.gateway";
    struct HardwareSnapshot;
    std::unique_ptr<ViewForm> compose(const ContentSet &content, std::optional<HudStatusRatings> ratings,
                                      std::optional<PlaySound> &cue, std::uint32_t now);
    std::optional<HudStatusRatings> ratings() const;
    bool registered() const;
    void failure(const std::exception &why);

    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    std::string _operation;
    std::optional<HudStatusState> _status;
    std::unique_ptr<const HardwareSnapshot> _hardware;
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
