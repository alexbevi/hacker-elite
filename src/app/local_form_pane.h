// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "audio/sound_command.h"
#include "game/session_hud_state.h"
#include "app/local_pane.h"
#include "app/view_form.h"
#include <functional>
#include <optional>
#include <string_view>
#include <variant>

struct SDL_Renderer;

namespace HackerElite {
class ButtonManager;
class ContentSet;
class GameSession;
struct SessionState;
struct CatalogLoginData;
class MessageBox;
struct SessionGateway;
struct GatewayDefinition;

class LocalFormPane final : public LocalPane {
public:
    enum class Display { Pane, Layout };
    // Capture display facts without retaining the file bank or borrowing from the live session.
    struct Hardware {
        const SessionGateway &gateway;
        const GatewayDefinition &definition;
        Display display = Display::Pane;
    };
    struct RegisteredForm {
        std::optional<PlaySound> closeSound;
        std::optional<HudStatusState> status;
    };
    struct Accounts {
        const GameSession &session;
    };
    using Source = std::variant<Hardware, RegisteredForm, Accounts>;
    using IsCurrent = std::function<bool()>;
    static constexpr std::string_view accountsSnapshot = "player-accounts";
    static constexpr std::string_view statusSnapshot = "agent-status";
    static constexpr std::string_view hardwareSnapshot = "gateway-hardware";
    static constexpr std::string_view layoutSnapshot = "gateway-layout";
    std::string_view operation() const { return _operation; }
    LocalFormPane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                   ButtonManager &buttons, MessageBox &messages, Source source, IsCurrent current, std::uint32_t now,
                   std::string_view operation, std::shared_ptr<const ContentSet> retainedContent = {});
    ~LocalFormPane() override;
    void setEventTime(std::uint32_t now) noexcept { _now = now; }
    void update(std::uint32_t now, bool animateButtons = true);
    void preflight(HudStatusRatings ratings);
    void preflight(const SessionState &candidate);
    void reload(const ContentSet &content, std::uint32_t now);
    void draw() override;
    void raise();
    bool animating() const override;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    const std::optional<PlaySound> &closeSound() const override;
    bool isFinance() const { return _accounts != nullptr; }
    Phase commandPhase() const override { return isFinance() ? Phase::BeforeLayout : Phase::AfterLayout; }
    bool isStatus() const { return _registeredForm && _registeredForm->status.has_value(); }
    bool isInspection() const { return isStatus() || _hardware != nullptr; }
    std::optional<Command> takeCommand() override;
    std::optional<std::string> takeError() override;
    std::string_view diagnosticSource() const override;
    void cancel();

private:
    struct HardwareSnapshot;
    struct AccountTable;
    std::unique_ptr<ViewForm> compose(const ContentSet &content, std::optional<HudStatusRatings> ratings,
                                      std::optional<PlaySound> &cue, std::uint32_t now, AccountTable *accounts = nullptr);
    std::optional<HudStatusRatings> ratings() const;
    bool registered() const;
    void activate(const ViewForm::Event &event);
    void failure(const std::exception &why, bool freeze = true);

    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    std::string _operation;
    std::optional<RegisteredForm> _registeredForm;
    std::unique_ptr<const HardwareSnapshot> _hardware;
    std::unique_ptr<AccountTable> _accounts;
    std::shared_ptr<const ContentSet> _retainedContent;
    IsCurrent _current;
    std::uint32_t _now;
    std::unique_ptr<ViewForm> _view;
    std::optional<PlaySound> _closeSound;
    std::optional<std::string> _error;
    std::weak_ptr<Button> _dialog;
    std::optional<Command> _request;
    bool _failed = false;
};
} // namespace HackerElite
