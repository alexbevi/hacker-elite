// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_world_updates.h"
#include "app/catalog_login_options.h"
#include "app/quicksave_bar.h"
#include "app/connection_analysis_pane.h"
#include "audio/sound_command.h"
#include "debug/error_report.h"
#include "game/game_session.h"
#include "app/bank_account.h"
#include "app/bank_transfer_page.h"
#include "app/bank_menu.h"
#include "app/voice_phone_page.h"
#include "app/voice_analysis_page.h"
#include "app/company_contact_page.h"
#include "ui/button_flash.h"
#include "ui/compact_map.h"
#include "ui/desktop_dialler.h"
#include "ui/expanded_map.h"
#include "ui/finance_pane.h"
#include "ui/gateway_layout.h"
#include "ui/hardware_pane.h"
#include "ui/hud_cpu.h"
#include "ui/file_tool_window.h"
#include "ui/hud_header.h"
#include "ui/hud_notifications.h"
#include "ui/hud_toolbar.h"
#include "ui/links.h"
#include "ui/memory_pane.h"
#include "ui/status_pane.h"
#include "ui/software_launcher.h"
#include "ui/mail_reader.h"
#include "ui/mission_pane.h"
#include "ui/pane_presentation.h"
#include "ui/mail_composer.h"
#include "ui/public_server_about.h"
#include "ui/public_server_membership.h"
#include "ui/public_server_menu.h"
#include "ui/tooltip.h"
#include "ui/task_windows.h"
#include "ui/tutorial_daemon.h"
#include "ui/password_breaker_window.h"
#include "ui/trace_tracker_window.h"
#include "ui/gateway_device_window.h"
#include "ui/security_bypass_window.h"
#include "ui/ip_lookup_window.h"
#include "ui/agent_directory_window.h"
#include "ui/revelation_tracker_window.h"
#include "ui/voice_analyser_window.h"
#include "ui/progress_tool_window.h"
#include "ui/decypher_window.h"
#include "app/remote_computer.h"
#include "app/high_security_page.h"
#include "app/public_service_page.h"
#include "app/host_record_page.h"
#include "app/stock_market_page.h"
#include "app/account_registration_page.h"
#include "app/password_screen_page.h"
#include "app/software_market_page.h"
#include "app/file_server_page.h"
#include "app/log_screen_page.h"
#include "app/console_page.h"
#include "app/mission_board_page.h"
#include "app/mission_contact_page.h"
#include "app/gateway_catalogue_page.h"
#include "app/hardware_market_page.h"
#include "app/remote_view.h"
#include "app/news_page.h"
#include "app/person_record_page.h"
#include "app/criminal_record_page.h"
#include <functional>
#include <map>
#include <span>
#include <variant>

namespace HackerElite {
class Desktop {
public:
    // Borrowed only until the next remote-page replacement; C++ tools resolve it anew.
    HighSecurityPage *currentCypher();
    enum class Entry { Booted, Restored, GatewayExchanged, GatewayRecovered };
    // Shared services, renderer and stable session outlive this owner. Preparation
    // can draw the candidate's first frame without changing the active boot.
    Desktop(SDL_Renderer &renderer, const CatalogLoginData &shared, GameSession &session, const SessionState &initial,
            std::uint32_t now, Entry entry = Entry::Booted, TaskClock taskClock = {},
            WorldUpdateExecution worldExecution = WorldUpdateExecution::Inline);
    ~Desktop();
    Desktop(const Desktop &) = delete;
    Desktop &operator=(const Desktop &) = delete;
    void prepareRestoredPause();
    // After checked session publication. Scalar-only; no Lua or allocation.
    void start(std::uint32_t now) noexcept;
    void event(const SDL_Event &event, std::uint32_t now);
    // The frontend advances the session clock once, before this UI pass.
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    bool needsRedrawOnTimeout() const;
    bool worldClockHeld() const { return _worldUpdates.holdingClock(); }
    void setButtonAnimations(bool enabled) { _buttonAnimations = enabled; }
    bool takeLogoffRequest();
    void storeState();
    void setQuicksaves(const QuicksaveSlots &slots);
    std::optional<unsigned> takeQuicksaveRequest();
    SessionState quicksaveSnapshot() const;
    using TerminalAcceptance = std::function<SessionPublication()>;
    using TerminalPublication = std::function<void(const SessionState &, std::uint32_t, const TerminalAcceptance &)>;
    // The frontend preflights the destination, accepts the proposal through the
    // checked save path, and retires Desktop after update returns.
    void setTerminalPublication(TerminalPublication callback) {
        _terminalPublication = std::move(callback);
    }
    void setGatewayLossPublication(TerminalPublication callback) {
        _gatewayLossPublication = std::move(callback);
    }
    std::optional<std::string> takeError();
    bool takeDiagnosticFailure();
    std::vector<SoundCommand> takeSoundCommands();
    void reportSaveFailure(std::uint32_t now, Debug::ErrorReference reference = 0);
    void reportClockFailure(std::uint32_t now);
    void runTutorial(std::uint32_t now);
    ButtonManager &buttons() { return _buttons; }
    const ButtonManager &buttons() const { return _buttons; }
    MessageBox &messages() { return _messages; }

private:
    enum class GatewayKind { Started, Setup, Login, Upgrade, Disconnected, Offline, Private };
    enum class GatewayAction { Continue, SkipTutorial, RunTutorial };
    enum class PublicNavigation { About, Menu, Membership, Registration, SubmitRegistration, Links };
    struct Gateway;
    struct Disconnection;
    struct PublicPage;
    struct Connection;
    class RemotePageReplacement;
    enum class DialMode { Map, Link, Account };
    enum class MessageOwner { Desktop, Public, Bank, PublicService };
    enum class FailureRoute { Navigation, Desktop, Bank, Password, CompanyContact, PublicService };
    struct AccountIdentity {
        std::string agent, bank;
        std::int32_t number;
        bool operator==(const AccountIdentity &) const = default;
    };
    struct BankCustomerAccess {
        std::string bank;
        RemotePrincipal principal;
        std::uint64_t revision, epoch = 0;
        bool current(GameSession &session) const;
    };
    bool accountAvailable() const;
    bool bankAvailable() const;
    void installBankPage(BankAction action, std::uint32_t now);
    bool matchesAccount(const AccountIdentity &identity) const;
    Connection prepareDialDisconnect();
    void startAccountDial();
    Connection prepareAccountConnection();
    void installBank(Connection &connection, std::uint32_t now);
    void installCustomerBank(std::uint32_t now, SessionAuthentication *authentication = nullptr);
    RemoteMenuAccess remoteMenuAccess(RemoteComputerPage::Entry entry, const SessionState *snapshot = nullptr);
    BankMenuAccess customerMenuAccess(const std::shared_ptr<BankCustomerAccess> &scope,
                                      SessionAuthentication *pending = nullptr);
    std::unique_ptr<BankMenu> prepareBankMenu(const SessionHost &bank, std::uint32_t now, BankMenuAccess access);
    bool live() const;
    struct DialCompletion {};
    struct LanNodePassword {};
    struct PublicServiceNavigation {
        PublicServiceRequest action;
        std::string_view topic;
    };
    enum class LayoutAction { Open, Close };
    using LocalNavigation = std::variant<HudAction, LayoutAction, NotificationRequest, MailReplyRequest>;
    struct PasswordSubmission { std::string attempt; };
    struct VoiceAccess {};
    enum class RemotePageRequest { UserId, MainMenu };
    enum class RemoteMenuReturn {
        LinkList, StockQuotes, HostRecords, Files, Logs, Console, Criminal, Academic, SocialSecurity,
        GatewayCatalogue, View, News, MissionBoard, SoftwareMarket, HardwareMarket
    };
    using NavigationRequest = std::variant<Entry, GatewayAction, PublicNavigation,
                                           CompactMapAction, ExpandedMapAction, LanNodePassword, LinkRequest, DialCompletion,
                                           CompanyContactPage::Request, PublicServiceNavigation,
                                           LocalNavigation, PasswordSubmission, VoiceAccess, HighSecurityPage::Request,
                                           AccountRegistrationPage::Request, RemotePageRequest, AgentRegistration,
                                           RemoteOperation, RemoteMenuReturn, BankAction, FinancialAccountReference>;
    void dispatch(const NavigationRequest &navigation, std::uint32_t now);
    void handleAction(Entry entry, FailureRoute &failure);
    void handleAction(GatewayAction action, FailureRoute &failure);
    void handleAction(PublicNavigation action, FailureRoute &failure);
    void handleAction(CompactMapAction action, FailureRoute &failure);
    void handleAction(ExpandedMapAction action, FailureRoute &failure);
    void handleAction(LanNodePassword action, FailureRoute &failure);
    void handleAction(const LinkRequest &action, FailureRoute &failure);
    void handleAction(DialCompletion action, FailureRoute &failure);
    void changeMapVisibility(bool expanded);
    void handleAction(CompanyContactPage::Request action, FailureRoute &failure);
    void handleAction(PublicServiceNavigation action, FailureRoute &failure);
    void handleAction(const LocalNavigation &action, FailureRoute &failure);
    void handleAction(const PasswordSubmission &action, FailureRoute &failure);
    void handleAction(VoiceAccess action, FailureRoute &failure);
    void handleAction(HighSecurityPage::Request action, FailureRoute &failure);
    void handleAction(AccountRegistrationPage::Request action, FailureRoute &failure);
    void handleAction(RemotePageRequest action, FailureRoute &failure);
    void handleAction(const AgentRegistration &credentials, FailureRoute &failure);
    void handleAction(RemoteOperation operation, FailureRoute &failure);
    void handleAction(RemoteMenuReturn action, FailureRoute &failure);
    void handleAction(BankAction action, FailureRoute &failure);
    void handleAction(const FinancialAccountReference &account, FailureRoute &failure);
    void requireRemoteComputer(FailureRoute &failure);
    void prepareRemoteLogin(const AgentRegistration &credentials);
    void prepareRemoteOperation(RemoteOperation operation);
    void preparePublicService(PublicServiceNavigation request);
    void preparePublicServiceTopic(std::string_view topicId);
    void preparePasswordSubmission(std::string_view attempt);
    void prepareVoiceAccess();
    void prepareHighSecurity(HighSecurityPage::Request action);
    void prepareAccountRegistration(AccountRegistrationPage::Request action);
    std::unique_ptr<Gateway> prepareGateway(GatewayKind kind, const Disconnection *disconnect = nullptr,
                                           std::span<const std::string> lostLogins = {});
    void installLinks(bool runTutorial);
    void installGateway(std::unique_ptr<Gateway> gateway);
    struct DialogText {
        CatalogSelection title;
        CatalogSelection body;
    };
    DialogText prepareDialogText(std::string_view key) const;
    void showNavigationMessage(std::string_view key, MessageOwner owner = MessageOwner::Desktop);
    Disconnection prepareDisconnect(const SessionState *preview = nullptr, std::span<const std::string> lostLogins = {},
                           std::optional<SessionConnectionChange> prepared = {});
    void disconnect(std::optional<SessionConnectionChange> prepared = {});
    void registerGateway(Gateway &page);
    enum class Destination {
        Unavailable, Gateway, PublicServer, VoicePhone, BankPublic, InternalServices, CompanyInternal,
        TestMachine, FileServer, PlotPersonal, Academic, SocialSecurity, Criminal, Mainframe, StockMarket,
        InterNic, CompanyPublic, LanRouter, AccessTerminal, FixedNotice, Introversion, Protovision, Andromeda,
        LanMainServer
    };
    Destination destination() const;
    Destination destination(std::string_view address) const;
    void requireReleasedLink(const LinkRequest &request) const;
    Connection prepareConnection(Destination destination);
    void installConnection(Connection &connection, std::uint32_t now);
    static std::optional<RemoteComputerPage::Entry> computerLanding(Destination destination);
    void installConnectionFailure(Connection &connection);
    std::unique_ptr<PublicPage> preparePublic(PublicNavigation page, std::uint32_t now);
    void clearRemote();
    void installPublic(PublicNavigation page, std::uint32_t now, Connection *connection = nullptr);
    struct PublicServiceLanding {
        PublicServicePage::Entry entry = PublicServicePage::Entry::Menu;
        std::optional<PublicServicePage::AdministrationAccess> administration = {};
        std::optional<PublicServicePage::TopicAccess> topic = {};
        std::variant<std::monostate, Connection *, SessionAuthentication *, SessionHighSecurityChange *,
                     SessionPersonalMailCancel *> transition = {};
    };
    void installPublicService(std::uint32_t now);
    void installPublicService(std::uint32_t now, PublicServiceLanding landing);
    void installRemoteLinks();
    void installVoicePhone(Connection &connection);
    void installCompanyContacts(std::uint32_t now, std::optional<CompanyContactRole> role = {});
    struct CurrentRemotePage {};
    struct PreparedConnection {
        Connection &connection;
    };
    struct LanReset {
        SessionHighSecurityChange &change;
        const DialogText &confirmation;
    };
    void publishLanLocks(PublicServicePage &service, SessionHighSecurityChange &change, const DialogText &confirmation);
    using PasswordSource = std::variant<CurrentRemotePage, PreparedConnection, LanReset>;
    void installPasswordScreen(std::uint32_t now, PasswordSource source = CurrentRemotePage{});
    PublicServicePage::AdministrationAccess serviceAdministrationAccess(const SessionAuthentication *pending = nullptr);
    void installComputerMenu(RemoteComputerPage::Entry entry);
    using ComputerTransition = std::variant<std::monostate, Connection *, SessionAuthentication *,
                                            SessionHighSecurityChange *>;
    void installComputer(std::uint32_t now, RemoteComputerPage::Entry entry = RemoteComputerPage::Entry::UserId,
                         std::optional<RemoteMenuAccess> access = {}, ComputerTransition transition = {});
    struct PendingHighSecurityChange {
        SessionHighSecurityChange &change;
    };
    using HighSecuritySource = std::variant<CurrentRemotePage, PreparedConnection, PendingHighSecurityChange>;
    void installHighSecurity(std::uint32_t now, HighSecurityPage::Kind kind, HighSecuritySource source = CurrentRemotePage{});
    void resumeLanAfterAuthentication();
    void installVoiceAnalysis(std::uint32_t now);
    void installMarket(bool reload = false);
    RemoteText prepareLanViewToggle();
    void installHardwareMarket(bool reload = false);
    void prepareNavigationPublication();
    void installFiles(std::uint32_t now, SessionAuthentication *authentication = nullptr,
                      const RetainedLanMenuChoice *choice = nullptr);
    void installLogs(std::uint32_t now, SessionAuthentication *authentication = nullptr,
                     const RetainedLanMenuChoice *choice = nullptr);
    void installConsole(std::uint32_t now, const RetainedLanMenuChoice *choice);
    void installRecords(std::uint32_t now);
    void installStockQuotes();
    void installAccountRegistration(AccountRegistrationPage::Service kind,
                                    SessionAccountRegistration *change = nullptr);
    void installBoard(bool reload = false);
    void installContact(std::uint32_t id, std::uint32_t now);
    void answerContact(MissionContactQuestion question, std::uint32_t now);
    std::unique_ptr<const ContentSet> reloadViews() const;
    template <typename Page, typename... Args>
    void publishView(const ContentSet &content, Args &&...args);
    bool installRemoteView(RemoteOperation operation, bool reload = false);
    template <typename Page, typename... Args>
    void installView(bool reload = false, Args &&...args);
    bool developmentInput(const SDL_Event &event, SDL_WindowID window);
    void installGateways(bool reload = false);
    void installDial(const LinkRequest *link, std::optional<AccountIdentity> account, Connection *connection);
    void updateDialler(std::uint32_t now);
    void installDisconnection(Disconnection &disconnect, const std::function<void()> &publishRemote = {});
    void publishConsoleDisconnection(SessionConsoleChange &change);
    void acceptWorldUpdate(WorldUpdateId id);
    void publishTerminalWorld(WorldUpdateId id, const SessionState &after);
    void publishWorldViews(WorldUpdateId id, const SessionSecurityChange &change, const SessionState &after);
    void publishRemoteWorld(const SessionSecurityChange &change, const SessionState &after,
                            std::span<const PlotMailDelivery> mailDeliveries, const std::function<void()> &accept);
    void serviceSecurity();
    void serviceRevelationRelease();
    void serviceDeferredCampaignTasks();
    void serviceCampaignTask(const TaskRecord &task);
    std::optional<HudNotifications::Change> prepareWorldPresentation(const SessionState &after);
    void sendMail(SessionDraft draft);
    void abandonMission(NotificationIdentity entry);
    void publishMail(PreparedSessionCommand &change);
    void updateGateway(std::uint32_t now);
    void navigationFailure(const std::exception &why, std::uint32_t now);
    void installMap(bool expanded);
    void installLocal(HudAction pane);
    void toggleSoftware(std::uint32_t now);
    void retireLocal();
    void installMail(NotificationIdentity entry);
    void installMission(NotificationIdentity entry);
    void installComposer(const MailReplyRequest *reply = nullptr);
    void installLayout(bool open);
    void consume(std::uint32_t now);
    void consumeRemoteRequests(std::uint32_t now);
    template <typename Page>
    void consumeMenuRequest(RemoteMenuReturn action, std::string_view component, bool &failure, std::uint32_t now);
    void request(const NavigationRequest &navigation, std::uint32_t now);
    void serviceErrors(std::uint32_t now);
    void record(std::string_view target, const std::string &why);
    TutorialObservation tutorialObservation() const;
    void startTutorial(std::uint32_t now);
    bool launchSoftware(const SoftwareLauncher::Selection &selection, std::uint32_t now);
    void installTask(TaskHandle handle, std::uint32_t now);
    void presentPasswordBreaker(TaskHandle task);
    void presentVoiceAnalyser(TaskHandle task, std::uint32_t now);
    void presentTraceTracker(TaskHandle task, std::uint32_t now);
    void presentGatewayDevice(TaskHandle task);
    void presentSecurityBypass(TaskHandle task);
    void serviceSecurityBypasses(std::uint32_t now);
    void serviceGatewayDevices();
    void publishGatewayDestruction(SessionSecurityChange &change);
    void presentIpLookup(TaskHandle task, std::uint32_t now);
    void presentAgentDirectory(TaskHandle task);
    void presentRevelationTracker(TaskHandle task, std::uint32_t now);
    void presentDecypher(TaskHandle task, std::uint32_t now);
    void presentProgressTool(TaskHandle task, std::uint32_t now);
    void presentFileTool(FileToolState state, std::uint32_t now);
    void presentTutorial(TaskHandle handle, std::uint32_t now, std::optional<TutorialObservation> recreate);
    void showTask(TaskHandle handle, std::uint32_t now);
    enum class TaskWindowEntry { Launch, Reopen };
    void presentTaskWindow(TaskHandle handle, std::uint32_t now, TaskWindowEntry entry);
    template <typename Window, typename Update>
    void serviceTaskWindows(std::string_view component, Update update);
    void serviceTasks(std::uint32_t now);
    SDL_Renderer *_renderer;
    const CatalogLoginData *_shared;
    GameSession *_session;
    SessionWorldUpdates _worldUpdates;
    bool _buttonAnimations = true;
    TerminalPublication _terminalPublication, _gatewayLossPublication;
    std::uint64_t _revision = 0;
    std::uint32_t _now = 0;
    TaskClock _taskClock;
    const SessionState *_candidate = nullptr;
    ButtonManager _buttons;
    MessageBox _messages;
    std::unique_ptr<PublicServicePage> _lanNavigation;

    template <typename Presentation>
    static Presentation *presentation(auto &slot) {
        return std::visit([](auto &page) -> Presentation * {
            if constexpr (std::is_same_v<std::decay_t<decltype(page)>, std::monostate>)
                return nullptr;
            else if constexpr (requires { page.get(); })
                return page.get();
            else
                return &page;
        }, slot);
    }

    template <typename Controller, typename View>
    struct PairedPage final : PanePresentation {
        PairedPage(std::unique_ptr<Controller> controller, std::unique_ptr<View> view)
            : controller(std::move(controller)), view(std::move(view)) {}

        std::unique_ptr<Controller> controller;
        std::unique_ptr<View> view;

        std::vector<std::shared_ptr<Button>> registrations() const override { return controller->registrations(); }
        void draw() override { view->draw(*controller); }
        bool animating() const override {
            if constexpr (requires { controller->animating(); })
                return controller->animating();
            else
                return false;
        }
    };
    using LinksPage = PairedPage<Links, LinksView>;
    class ActiveRemotePage {
    public:
        ActiveRemotePage();
        ~ActiveRemotePage();
        template <typename Page>
        Page *get() const {
            const auto *page = std::get_if<std::unique_ptr<Page>>(&_page);
            return page ? page->get() : nullptr;
        }
        template <typename Page>
        Page &install(std::unique_ptr<Page> page) {
            return *_page.emplace<std::unique_ptr<Page>>(std::move(page));
        }
        template <typename Pair>
        auto *controller() const {
            const auto *page = std::get_if<Pair>(&_page);
            return page ? page->controller.get() : nullptr;
        }
        template <typename Controller, typename View>
        Controller &install(PairedPage<Controller, View> page) {
            return *_page.emplace<PairedPage<Controller, View>>(std::move(page)).controller;
        }
        template <typename Page>
        std::unique_ptr<Page> take() {
            auto *page = std::get_if<std::unique_ptr<Page>>(&_page);
            if (!page)
                return {};
            auto result = std::move(*page);
            reset();
            return result;
        }
        template <typename Page, typename Request>
        Request take(Request (Page::*read)()) {
            if (auto *page = get<Page>())
                return (page->*read)();
            return {};
        }
        std::optional<PublicServiceNavigation> takeServiceRequest();
        struct MenuRequest {
            std::optional<std::string> error;
            bool back = false;
        };
        template <typename Page>
        MenuRequest takeMenuRequest() {
            if (auto *page = get<Page>())
                return {page->takeError(), page->takeMenuRequest()};
            return {};
        }
        void reset();
        explicit operator bool() const { return !std::holds_alternative<std::monostate>(_page); }
        std::vector<std::shared_ptr<Button>> registrations() const;
        bool isInternalServicesChild() const;
        bool updatesBeforeRetainedLan() const;
        bool animating() const;
        void update(std::uint32_t now);
        enum class EventResult { Unhandled, Handled, HandledWithTaskRefresh };
        EventResult earlyEvent(const SDL_Event &event, std::uint32_t now);
        bool formEvent(const SDL_Event &event, std::uint32_t now, bool enter, bool running, bool modal);
        void draw();

    private:
        template <typename Page>
        static Page *pageTarget(const std::unique_ptr<Page> &page) { return page.get(); }
        template <typename Page>
        static const Page *pageTarget(const Page &page) { return &page; }

        std::variant<std::monostate, std::unique_ptr<RemoteView>, std::unique_ptr<NewsPage>,
                     std::unique_ptr<SoftwareMarketPage>, std::unique_ptr<HardwareMarketPage>,
                     std::unique_ptr<GatewayCataloguePage>, std::unique_ptr<MissionBoardPage>,
                     std::unique_ptr<MissionContactPage>, std::unique_ptr<FileServerPage>,
                     std::unique_ptr<LogScreenPage>, std::unique_ptr<ConsolePage>,
                     std::unique_ptr<PersonRecordPage>, std::unique_ptr<CriminalRecordPage>,
                     std::unique_ptr<HostRecordPage>, std::unique_ptr<StockMarketPage>,
                     std::unique_ptr<AccountRegistrationPage>, std::unique_ptr<BankTransferPage>,
                     std::unique_ptr<HighSecurityPage>, std::unique_ptr<PasswordScreenPage>,
                     std::unique_ptr<VoiceAnalysisPage>, std::unique_ptr<VoicePhonePage>,
                     std::unique_ptr<CompanyContactPage>, std::unique_ptr<RemoteComputerPage>,
                     std::unique_ptr<PublicServicePage>, LinksPage, std::unique_ptr<BankMenu>,
                     std::unique_ptr<BankAccountPage>,
                     std::unique_ptr<Gateway>, std::unique_ptr<PublicPage>> _page;
    };
    std::map<std::string_view, std::unique_ptr<const ContentSet>> _viewSources;
    bool _pointerDown = false, _discardRelease = false;
    ActiveRemotePage _remotePage;
    Gateway *gatewayPage() const { return _remotePage.get<Gateway>(); }
    PublicPage *publicPage() const { return _remotePage.get<PublicPage>(); }
    RemoteComputerPage *computer() const { return _remotePage.get<RemoteComputerPage>(); }
    PublicServicePage *publicService() const { return _remotePage.get<PublicServicePage>(); }
    Links *linksPage() const { return _remotePage.controller<LinksPage>(); }
    BankMenu *bankMenu() const { return _remotePage.get<BankMenu>(); }
    BankAccountPage *bankAccount() const { return _remotePage.get<BankAccountPage>(); }
    std::uint32_t _academicScanTick = 0, _socialScanTick = 0;
    std::optional<AccountIdentity> _dialAccount, _bankAccess;
    std::shared_ptr<BankCustomerAccess> _bankCustomer;
    DialMode _dialMode = DialMode::Map;
    std::shared_ptr<const PublicServerMenuImages> _menuImages;
    std::unique_ptr<DesktopDialler> _dialler;
    std::string _dialTarget;
    bool _finishingDial = false;
    bool _expandedActive = false;
    SoundCommandQueue _sounds;
    bool _reconnectRecoveredGateway = false;
    bool _started = false, _logoff = false, _dispatching = false, _navigationFailed = false;
    struct DiagnosticNotice {
        Debug::ErrorReference reference;
        const char *title, *body;
    };
    std::optional<Debug::ErrorReference> _saveFailure;
    std::optional<DiagnosticNotice> _taskDiagnostic;
    bool _diagnosticFailure = false;
    bool _clockFailure = false, _clockReported = false, _taskFailure = false,
         _marketFailure = false, _fileFailure = false, _logsFailure = false, _consoleFailure = false, _boardFailure = false, _viewFailure = false, _newsFailure = false, _mailFailure = false,
         _gatewayCatalogueFailure = false;
    bool _securityFailureReported = false;
    QuicksaveBar _quicksaves;
    std::unique_ptr<CompactMap> _map;
    std::unique_ptr<ExpandedMap> _expanded;
    std::unique_ptr<HudToolbar> _toolbar;
    std::unique_ptr<HudHeader> _header;
    std::unique_ptr<HudCpu> _cpu;
    std::unique_ptr<HudNotifications> _notifications;
    GatewayDefinitions _gatewayDefinitions;
    std::unique_ptr<GatewayLayout> _layout;
    std::unique_ptr<SoftwareLauncher> _software;
    std::vector<SoundCommand> _taskSounds;
    TaskWindows _taskWindows;
    bool _attachTaskViews = true;
    ButtonFlash _buttonFlash;
    using FinanceLocalPane = PairedPage<FinancePane, FinancePaneView>;
    using HardwareLocalPane = PairedPage<HardwarePane, HardwarePaneView>;
    using StatusLocalPane = PairedPage<StatusPane, StatusPaneView>;
    class ActiveLocalPane {
    public:
        template <typename Pane>
        Pane *get() const {
            const auto *pane = std::get_if<std::unique_ptr<Pane>>(&_pane);
            return pane ? pane->get() : nullptr;
        }
        template <typename Pair>
        const Pair *pair() const {
            return std::get_if<Pair>(&_pane);
        }
        template <typename Pane>
        void install(Pane pane) {
            _pane.emplace<Pane>(std::move(pane));
        }
        void reset();
        std::vector<std::shared_ptr<Button>> registrations() const;
        void draw();
        bool animating() const;

    private:
        std::variant<std::monostate, std::unique_ptr<ConnectionAnalysisPane>, FinanceLocalPane, HardwareLocalPane,
                     std::unique_ptr<MemoryPane>, StatusLocalPane, std::unique_ptr<MailComposer>,
                     std::unique_ptr<MailReader>, std::unique_ptr<MissionPane>> _pane;
    };
    FinancePane *financePane() const {
        const auto *pair = _localPane.pair<FinanceLocalPane>();
        return pair ? pair->controller.get() : nullptr;
    }
    HardwarePane *hardwarePane() const {
        const auto *pair = _localPane.pair<HardwareLocalPane>();
        return pair ? pair->controller.get() : nullptr;
    }
    StatusPane *statusPane() const {
        const auto *pair = _localPane.pair<StatusLocalPane>();
        return pair ? pair->controller.get() : nullptr;
    }
    ConnectionAnalysisPane *analysisPane() const { return _localPane.get<ConnectionAnalysisPane>(); }
    MemoryPane *memoryPane() const { return _localPane.get<MemoryPane>(); }
    MailComposer *composer() const { return _localPane.get<MailComposer>(); }
    MailReader *mailPane() const { return _localPane.get<MailReader>(); }
    MissionPane *missionPane() const { return _localPane.get<MissionPane>(); }
    ActiveLocalPane _localPane;
    MemoryViewState _memoryState;
    std::unique_ptr<CompactMapView> _mapView;
    std::unique_ptr<HudToolbarView> _toolbarView;
    std::unique_ptr<HudHeaderView> _headerView;
    std::unique_ptr<HudCpuView> _cpuView;
    std::unique_ptr<HudNotificationsView> _notificationView;
    RemoteTextPainter _gatewayPainter;
    std::optional<RemoteText> _lanViewToggle;
    TextRenderer _gatewayLegacy;
    ButtonBackgrounds _gatewayBackgrounds;
    TooltipView _tooltips;
    MessageBoxView _messageView;
    std::optional<std::string> _error;
};
} // namespace HackerElite
