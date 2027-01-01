// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/game_entry.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "game/company_contacts.h"
#include "ui/public_server_controls.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
enum class PublicServiceKind { InterNic, Bank, Company, LanRouter, AccessTerminal, StockMarket, FixedNotice, Introversion,
                               Protovision, Andromeda, PlotPersonal };
std::string_view publicServiceKey(PublicServiceKind kind);
std::optional<PublicServiceKind> publicServiceKind(const ContentSet &content, const SessionState &state, std::string_view address);
enum class PublicServiceRequest { Menu, Browse, About, Manage, Password, Logs, Records, Unavailable, Administration, LanAuthenticate, LanNodePassword, LanConnect, LanReset,
                                  LanEnableLocks, LanDisableLocks, StockLogin, StockRegister, StockInformation, BankOpen,
                                  Topic, OpenSimulation, CloseSimulation, ViewPersonalMail, CancelPersonalMail, BackToPersonalMail,
                                  ContactAdd, ContactBack };
class PublicServicePage final : public PanePresentation {
public:
    enum class Entry { Welcome, BankMenu, Menu, Administration, Contact };
    struct ConnectionLanding {
        Entry entry;
        std::string_view operation;
    };
    static std::optional<ConnectionLanding> connectionLanding(PublicServiceKind kind, std::string_view requested);
    struct AdministrationAccess { RemotePrincipal principal; bool logsPermitted = false, recordsPermitted = false; };
    struct TopicAccess {
        std::optional<RemotePrincipal> principal;
        bool topicsPermitted;
        std::string topic;
        std::optional<std::uint32_t> personalMessage{};
        // An absent list starts a new Mail Settings visit. An empty list can continue one.
        std::optional<std::vector<std::uint32_t>> personalMailRows{};
    };
    struct ContactVisit {
        CompanyContacts facts;
        std::array<bool, 2> available;
    };
    struct TopicSite {
        std::string_view name;
        std::optional<RemoteOperation> permission;
    };
    static std::optional<TopicSite> topicSite(PublicServiceKind kind);
    // Shared services, renderer and stable session outlive this embedded page.
    PublicServicePage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                      MessageBox &messages, GameSession &session, const SessionState &snapshot,
                      std::uint32_t now, Entry entry = Entry::Welcome,
                      std::optional<AdministrationAccess> access = {}, std::optional<TopicAccess> topicAccess = {},
                      const GameEntry::SelectView &select = {}, std::string_view landingOperation = {},
                      std::optional<ContactVisit> contact = {}, bool lanViewAvailable = false);
    ~PublicServicePage() override;
    PublicServicePage(const PublicServicePage &) = delete;
    PublicServicePage &operator=(const PublicServicePage &) = delete;
    void start() noexcept;
    PublicServiceKind kind() const;
    bool currentConnection() const;
    bool currentLan() const;
    bool lanViewOpen() const;
    void setLanViewOpen(bool open);
    void parkLan(bool keepViewOpen = false);
    void resumeLan();
    void resumeLanAfterAuthentication();
    void openLanView(const SessionState &snapshot, const std::function<void()> &publish);
    std::pair<CatalogSelection, CatalogSelection> lockConfirmation(bool enable) const;
    struct LanPresentation {
        const LanNode *modem;
        bool retained;
        std::function<void()> publish;
    };
    // The prepared publication is valid only during apply.
    void prepareLanReset(const std::function<void(const LanPresentation &)> &apply);
    using LanArrivalPublication = std::function<void(const LanPresentation &, const std::function<void()> &)>;
    struct LanDestination {
        std::vector<std::uint32_t> path;
        std::uint64_t accessEpoch;
    };
    void prepareLanConnect(const LanDestination &destination, const LanArrivalPublication &apply);
    bool isWelcome() const;
    std::string_view routeName() const;
    std::string_view reloadRouteName() const;
    TutorialRemotePage observation() const;
    void reload(const ContentSet &content, std::uint32_t now);
    bool isAdministration() const;
    bool isContact() const;
    const CompanyContacts &contactFacts() const;
    ContactVisit afterContactAdd(CompanyContactRole role) const;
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
    bool simulationInput(const SDL_Event &event, std::uint32_t now);
    void dispatchPresentationTimers(std::uint32_t now);
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    std::optional<int> presentationWakeDelay(std::uint32_t now) const override;
    bool takeRedrawRequest() override;
    struct Request {
        PublicServiceRequest action;
        std::string operation;
        std::optional<CompanyContactRole> contactRole{};
        std::optional<LanDestination> lanDestination{};
        Request(PublicServiceRequest action, std::string operation = {})
            : action(action), operation(std::move(operation)) {}
    };
    std::optional<Request> takeRequest();
    std::optional<std::string> takeError();
    std::vector<SoundCommand> takeSoundCommands() override;
    void showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now);
    std::vector<std::shared_ptr<Button>> registrations() const override;
private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
