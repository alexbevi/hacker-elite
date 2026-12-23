// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "ui/public_server_controls.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
enum class PublicServiceKind { InterNic, Bank, Company, LanRouter, AccessTerminal, StockMarket, FixedNotice, Introversion,
                               Protovision, Andromeda, PlotPersonal };
std::optional<PublicServiceKind> publicServiceKind(const SessionState &state, std::string_view address);
enum class PublicServiceRequest { Menu, Browse, About, Manage, Password, Logs, Records, Unavailable, Administration, LanAuthenticate, LanNodePassword, LanResume,
                                  LanEnableLocks, LanDisableLocks, LanEnableBridge, LanDisableBridge, StockLogin, StockRegister, StockInformation, BankOpen,
                                  Topic, OpenSimulation, CloseSimulation, ViewPersonalMail, CancelPersonalMail, BackToPersonalMail };
class PublicServicePage final : public PanePresentation {
public:
    static constexpr std::string_view welcomeTarget = "hacker-elite:public-welcome";
    static constexpr std::string_view menuTarget = "hacker-elite:public-menu";
    struct ViewSources { const ContentSet *welcome, *menu; };
    enum class Entry { Initial, Menu, Administration };
    struct AdministrationAccess { RemotePrincipal principal; bool logsPermitted = false, recordsPermitted = false; };
    struct TopicAccess {
        std::optional<RemotePrincipal> principal;
        bool topicsPermitted;
        std::string topic;
        std::optional<std::uint32_t> personalMessage{};
        // An absent list starts a new Mail Settings visit. An empty list can continue one.
        std::optional<std::vector<std::uint32_t>> personalMailRows{};
    };
    static std::span<const std::string_view> topics(PublicServiceKind kind);
    static RemoteOperation topicOperation(PublicServiceKind kind);
    // Shared services, renderer and stable session outlive this embedded page.
    PublicServicePage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                      MessageBox &messages, GameSession &session, const SessionState &snapshot,
                      std::uint32_t now, Entry entry = Entry::Initial,
                      std::optional<AdministrationAccess> access = {}, std::optional<TopicAccess> topicAccess = {},
                      ViewSources views = {});
    ~PublicServicePage() override;
    PublicServicePage(const PublicServicePage &) = delete;
    PublicServicePage &operator=(const PublicServicePage &) = delete;
    void start() noexcept;
    PublicServiceKind kind() const;
    bool currentLan() const;
    void toggleLanView();
    void parkLan(bool keepViewOpen = false);
    void resumeLan();
    void resumeLanAfterAuthentication();
    void openLanView();
    void resetLanView();
    bool isWelcome() const;
    std::string_view viewTarget() const;
    void reload(const ContentSet &content, std::uint32_t now);
    bool isAdministration() const;
    bool isTopic() const;
    bool isPersonalMail() const;
    bool isSimulation() const;
    bool canLaunchSimulation() const;
    std::string_view requestedTopic() const;
    std::optional<std::uint32_t> requestedPersonalMessage() const;
    std::span<const std::uint32_t> personalMailRows() const;
    void publishPersonalMail(const SessionState &snapshot, std::span<const PlotMailDelivery> deliveries,
                             const std::function<void()> &publish);
    std::shared_ptr<HighSecurityPresentation> presentation() const;
    void setEventTime(std::uint32_t now) noexcept;
    bool event(const SDL_Event &event, std::uint32_t now);
    void dispatchLanRadioTimers(std::uint32_t now);
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    std::optional<PublicServiceRequest> takeRequest();
    std::optional<std::string> takeError();
    std::vector<SoundCommand> takeSoundCommands();
    void showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now);
    std::vector<std::shared_ptr<Button>> registrations() const override;
private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
