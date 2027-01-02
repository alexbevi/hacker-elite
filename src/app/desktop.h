// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_world_updates.h"
#include "app/catalog_login_options.h"
#include "app/quicksave_bar.h"
#include "audio/sound_command.h"
#include "debug/error_report.h"
#include "game/game_session.h"
#include "app/bank_account.h"
#include "app/bank_payment.h"
#include "app/timed_remote_form.h"
#include "app/voice_analysis_page.h"
#include "app/view_canvas.h"
#include "app/compact_map.h"
#include "ui/desktop_dialler.h"
#include "app/expanded_map.h"
#include "app/hud_cpu.h"
#include "ui/file_tool_window.h"
#include "app/hud_header.h"
#include "app/hud_notifications.h"
#include "app/game_entry.h"
#include "app/hud_toolbar.h"
#include "app/link_source.h"
#include "app/view_form.h"
#include "app/local_form_pane.h"
#include "app/software_launcher.h"
#include "ui/pane_presentation.h"
#include "app/public_server_form.h"
#include "app/view_reload.h"
#include "ui/tooltip.h"
#include "ui/task_windows.h"
#include "ui/tutorial_daemon.h"
#include "app/voice_analyser_window.h"
#include "app/remote_computer.h"
#include "app/high_security_page.h"
#include "app/public_service_page.h"
#include "app/stock_market_page.h"
#include "app/password_screen_page.h"
#include "resources/gateway_definitions.h"
#include "app/remote_view.h"
#include <functional>
#include <map>
#include <span>
#include <variant>

namespace HackerElite {
class Desktop {
public:
    // Borrowed only until the next remote-page replacement; C++ tools resolve it anew.
    HighSecurityPage *currentCypher();
    struct Entry {
        bool restored = false;
        bool gatewayExchanged = false;
        bool gatewayRecovered = false;

        static const Entry Booted;
        static const Entry Restored;
        static const Entry GatewayExchanged;
    };
    static Entry restoredEntry(const SessionOpening &opening);
    // Shared services, renderer and stable session outlive this owner. Preparation
    // can draw the candidate's first frame without changing the active boot.
    Desktop(SDL_Renderer &renderer, const CatalogLoginData &shared, GameSession &session, const SessionState &initial,
            std::uint32_t now, Entry entry = Entry::Booted, TaskClock taskClock = {},
            WorldUpdateExecution worldExecution = WorldUpdateExecution::Inline);
    ~Desktop();
    Desktop(const Desktop &) = delete;
    Desktop &operator=(const Desktop &) = delete;
    void prepareRestoredHud(unsigned speed);
    // After checked session publication. Scalar-only; no Lua or allocation.
    void start(std::uint32_t now) noexcept;
    void event(const SDL_Event &event, std::uint32_t now);
    // The frontend advances the session clock once, before this UI pass.
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    struct FrameActivity {
        bool live = false;
        bool connected = false;
        bool remoteOnDemand = false;
        bool inspection = false;
        bool taskWindows = false;
    };
    FrameActivity frameActivity() const;
    std::optional<int> nextWakeDelay() const { return nextWakeDelay(_now); }
    std::optional<int> nextWakeDelay(std::uint32_t now) const;
    bool takeRedrawRequest();
    bool simulationRunning() const;
    bool worldWorkerPending() const;
    bool worldClockHeld() const { return _worldUpdates.holdingClock(); }
    bool canAdvanceSessionClock() const { return _framePolicies.frame && !worldClockHeld(); }
    void setButtonAnimations(bool enabled) { _buttonAnimations = enabled; }
    bool takeLogoffRequest();
    void storeState();
    QuicksaveBar &quicksaves() { return _quicksaves; }
    SessionState quicksaveSnapshot() const;
    enum class LiveEnding { Fatal, GatewayLoss };
    using TerminalAcceptance = std::function<SessionPublication()>;
    using TerminalPublication = std::function<void(LiveEnding, const SessionState &, std::uint32_t,
                                                    const TerminalAcceptance &)>;
    // The frontend preflights the destination, accepts the proposal through the
    // checked save path, and retires Desktop after update returns.
    void setTerminalPublication(TerminalPublication callback) {
        _terminalPublication = std::move(callback);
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
    using PublicNavigation = PublicServerForm::Route;
    struct HostedForm;
    struct Disconnection;
    struct Connection;
    class RemotePageReplacement;
    enum class DialMode { Map, Link, Account };
    static std::string_view dialModeName(DialMode mode);
    enum class MessageOwner { Desktop, Bank, PublicService };
    enum class FailureRoute { Navigation, Desktop, Bank, Password, PublicService };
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
    enum class BankAction { Account, Statement, Transfer, Unavailable, Leave, ReturnToMenu, Borrow, Repay };
    struct BankMenuAccess {
        bool readAccount = true, manageAccount = true, readStatement = true, customer = false;
    };
    struct BankNavigation {
        BankAction action;
        std::string operation{};
    };
    struct BankRoute {
        std::string_view actionName, operation;
        BankAction action;
    };
    static std::span<const BankRoute> bankRoutes();
    static bool bankMenuAllows(const BankMenuAccess &access, BankAction action);
    static BankNavigation bankMenuAction(const BankMenuAccess &access, const ContentSet &views,
                                         const ViewCommand &command);
    bool accountAvailable() const;
    bool bankAvailable() const;
    void installBankPage(BankAction action, std::uint32_t now, std::string_view operation = {});
    bool matchesAccount(const AccountIdentity &identity) const;
    Connection prepareDialDisconnect();
    void startAccountDial(FailureRoute &failure);
    Connection prepareAccountConnection();
    void installBank(Connection &connection, std::uint32_t now);
    void installCustomerBank(std::uint32_t now, SessionAuthentication *authentication = nullptr);
    BankMenuAccess customerMenuAccess(SessionAuthentication *pending = nullptr);
    std::unique_ptr<HostedForm> prepareBankMenu(const SessionHost &bank, std::uint32_t now, BankMenuAccess access);
    bool live() const;
    bool remoteUpdatesFirst();
    void reportRemotePriorityFailure();
    void updateLocalForm(std::string_view expectedKind = {});
    bool deliverTaskInput(TaskInputSlot slot, std::string_view policySlot, const SDL_Event &event, std::uint32_t now);
    enum class LocalInputSlot { Notification, Memory, ComposerEdit, ComposerEnter, Skip };
    using LocalInputFacts = std::array<ScriptValue, 6>;
    static LocalInputSlot evaluateLocalInput(ScriptProgram &view, const LocalInputFacts &facts);
    LocalInputSlot selectLocalInput(const LocalFormPane &pane, const SDL_Event &event, bool enter);
    bool deliverLocalInput(LocalInputSlot slot, const SDL_Event &event, std::uint32_t now, bool enter);
    void reportLocalInputFailure();
    enum class OverlayStackPhase { Navigation, LauncherRequests, Gateway, Tasks, MapExpanded, MapCompact, Count };
    enum class OverlayStackEvent { Navigation, Requests, LauncherRequests, Gateway, Tasks, Count };
    static constexpr std::size_t overlayEventFactCount = 16;
    static constexpr std::string_view overlayStackPhaseName(OverlayStackPhase phase);
    using OverlayRaise = void (*)(Desktop &);
    using OverlayStacking = std::array<std::vector<OverlayRaise>, static_cast<std::size_t>(OverlayStackPhase::Count)>;
    using OverlayPhaseOrder = std::vector<OverlayStackPhase>;
    using OverlayEventOrders = std::array<std::array<OverlayPhaseOrder, overlayEventFactCount>,
                                          static_cast<std::size_t>(OverlayStackEvent::Count)>;
    struct OverlayPolicy {
        OverlayStacking phases;
        OverlayEventOrders events;
    };
    static OverlayPhaseOrder selectOverlayPhases(std::string names);
    static OverlayStacking selectOverlayStacking(ScriptProgram &overlay, ScriptProgram &map);
    static OverlayEventOrders selectOverlayEventOrders(ScriptProgram &view, std::string_view entry);
    static OverlayPolicy selectOverlayPolicy(const ContentSet &content);
    void prepareOverlayStacking(const ContentSet &content);
    void raiseOverlays(std::span<const OverlayRaise> order);
    void raiseOverlays(OverlayStackPhase phase);
    void raiseEventOverlays(OverlayStackEvent event, bool mapChanged = false);
    void consumePublicService(PublicServicePage &page, std::uint32_t now);
    enum class FormInput { Links, Computer, Quotes, BankAccount, Registration, PublicEditor };
    enum class FormDelivery { Controls, Form, Ignore };
    struct FormInputContext {
        FormInput owner;
        std::string operation;
        bool enter, running, modal;
        bool operator==(const FormInputContext &) const = default;
    };
    static FormDelivery evaluateFormDelivery(ScriptProgram &view, const FormInputContext &context);
    FormDelivery selectFormDelivery(FormInput owner, std::string_view operation, bool enter);
    void reportFormInputFailure();
    enum class EarlyRemoteForm { PublicForm, Computer, PublicService };
    struct EarlyFormContext {
        std::string_view kind;
        std::string operation;
        bool enter, running;
        bool operator==(const EarlyFormContext &) const = default;
    };
    static FormDelivery checkedFormDelivery(std::string_view action, bool formAvailable, bool canIgnore);
    static FormDelivery evaluateEarlyFormDelivery(ScriptProgram &view, const EarlyFormContext &context);
    FormDelivery selectEarlyFormDelivery(std::string_view kind, std::string_view operation, bool enter);
    bool deliverEarlyRemoteForm(EarlyRemoteForm slot, const SDL_Event &event, std::uint32_t now, bool enter);
    void reportEarlyFormFailure();
    ScriptHostFunction frameOperation(const char *name, std::uint32_t &used, std::uint32_t bit,
                                      std::function<void()> action);
    void invokeFrameUpdate(std::unique_ptr<ScriptProgram> &program, std::string_view target,
                           const char *failure, std::span<const ScriptValue> arguments = {});
    void updatePresentation();
    void tickTasks();
    struct DialCompletion {};
    enum class LocalAction { Close, Layout, CloseLayout, Expand, Collapse };
    using LocalNavigation = std::variant<HudToolbar::ClosePane, HudToolbar::PackPane, LocalAction, NotificationRequest, MailReplyRequest>;
    struct PasswordSubmission { std::string attempt; };
    struct VoiceAccess {};
    struct OpenUserId { std::string operation; };
    enum class RemoteMenuReturn {
        LinkList, StockQuotes, View
    };
    using NavigationRequest = std::variant<Entry, ViewForm::Event, PublicNavigation,
                                           CompactMapAction, ExpandedMapAction, LinkRequest, DialCompletion,
                                           PublicServicePage::Request,
                                           LocalNavigation, PasswordSubmission, VoiceAccess, HighSecurityPage::Request,
                                           OpenUserId, AgentRegistration,
                                           RemoteOperation, RemoteMenuReturn, BankAction, BankNavigation, FinanceAccountAction>;
    void dispatch(const NavigationRequest &navigation, std::uint32_t now);
    void handleAction(Entry entry, FailureRoute &failure);
    void handleAction(const ViewForm::Event &event, FailureRoute &failure);
    void openGatewayDestination(std::string_view source, const ViewCommand &request, FailureRoute &failure);
    void installGatewayDialog(const std::string &operation, std::shared_ptr<const ContentSet> views);
    void handleAction(const PublicNavigation &action, FailureRoute &failure);
    void handleAction(CompactMapAction action, FailureRoute &failure);
    void handleAction(ExpandedMapAction action, FailureRoute &failure);
    void handleAction(const LinkRequest &action, FailureRoute &failure);
    void handleAction(DialCompletion action, FailureRoute &failure);
    void handleAction(const PublicServicePage::Request &request, FailureRoute &failure);
    void handleAction(const LocalNavigation &action, FailureRoute &failure);
    void handleAction(const PasswordSubmission &action, FailureRoute &failure);
    void handleAction(VoiceAccess action, FailureRoute &failure);
    void handleAction(HighSecurityPage::Request action, FailureRoute &failure);
    void handleAction(OpenUserId, FailureRoute &failure);
    void handleAction(const AgentRegistration &credentials, FailureRoute &failure);
    void handleAction(RemoteOperation operation, FailureRoute &failure);
    void handleAction(RemoteMenuReturn action, FailureRoute &failure);
    void handleAction(BankAction action, FailureRoute &failure);
    void handleAction(const BankNavigation &navigation, FailureRoute &failure);
    void handleAction(const FinanceAccountAction &action, FailureRoute &failure);
    void requireRemoteComputer(FailureRoute &failure);
    void stageAuthenticationCue(const ContentSet &views, std::string_view method, std::string_view site);
    void prepareRemoteLogin(const AgentRegistration &credentials);
    void prepareRemoteOperation(RemoteOperation operation, RemoteMenu menu, const RemoteView &view);
    void preparePasswordSubmission(std::string_view attempt);
    void prepareVoiceAccess();
    void publishAuthenticationReturn(std::shared_ptr<HighSecurityPresentation> source,
                                     SessionAuthentication authentication, std::string_view method);
    void prepareHighSecurity(HighSecurityPage::Request action);
    void openHighSecurityChild(const HighSecurityPage &parent, HighSecurityPage::Request action);
    void prepareAccountRegistration(HostedForm &registration, const ViewCommand &command);
    void installLinks(std::string_view source, bool launchTutorial, std::shared_ptr<const ContentSet> views);
    struct DialogText {
        CatalogSelection title;
        CatalogSelection body;
    };
    enum class NavigationNotice { DestinationUnavailable, BankPageUnavailable, RemoteDenied, RemoteUnavailable };
    DialogText defaultActionFailureText() const;
    void showNavigationNotice(NavigationNotice outcome, std::string_view context,
                              MessageOwner owner = MessageOwner::Desktop, std::string_view operation = {});
    void publishNavigationMessage(const DialogText &message, MessageOwner owner, std::uint32_t now);
    void showActionFailure(FailureRoute failure, std::uint32_t now);
    Disconnection prepareDisconnect(const SessionState *preview = nullptr, std::span<const std::string> lostLogins = {},
                           std::optional<SessionConnectionChange> prepared = {});
    void disconnect(std::optional<SessionConnectionChange> prepared = {});
    enum class Destination {
        Unavailable, Gateway, PublicServer, VoicePhone, BankPublic, InternalServices, CompanyInternal,
        TestMachine, FileServer, PlotPersonal, Academic, SocialSecurity, Criminal, Mainframe, StockMarket,
        InterNic, PublicService, Protovision, LanMainServer
    };
    struct DialSite {
        Destination kind;
        std::string_view key;
    };
    DialSite dialSite(std::string_view address) const;
    Destination destination() const;
    Destination destination(std::string_view address) const { return dialSite(address).kind; }
    void requireReleasedLink(const LinkRequest &request) const;
    Connection prepareConnection(Destination destination);
    void installConnection(Connection &connection, std::uint32_t now);
    std::unique_ptr<HostedForm> prepareHostedForm(ViewForm::Model model,
                                                std::shared_ptr<const ContentSet> fallback = {});
    void installPackDesktopForm(ViewForm::Model model, std::optional<ViewForm::Model> returnTo);
    void installConnectionFailure(Connection &connection);
    std::unique_ptr<PublicServerForm> preparePublic(const PublicNavigation &page, std::uint32_t now);
    void clearRemote();
    struct GatewayLinks { std::string_view operation; };
    void installPublic(std::variant<PublicNavigation, GatewayLinks> page, std::uint32_t now,
                       Connection *connection = nullptr);
    enum class ExpandedMapHandoff { Select, Collapse, Keep };
    struct PublicServiceLanding {
        PublicServicePage::Entry entry = PublicServicePage::Entry::Menu;
        std::string_view operation = {};
        std::optional<PublicServicePage::AdministrationAccess> administration = {};
        std::optional<PublicServicePage::TopicAccess> topic = {};
        std::optional<PublicServicePage::ContactVisit> contact = {};
        std::variant<std::monostate, Connection *, SessionAuthentication *, SessionHighSecurityChange *,
                     SessionPersonalMailCancel *, SessionLinkDiscovery *> transition = {};
        ExpandedMapHandoff map = ExpandedMapHandoff::Select;
    };
    void installPublicService(std::uint32_t now);
    void installPublicService(std::uint32_t now, PublicServiceLanding landing);
    std::unique_ptr<FilteredList> prepareLinks(const SessionState &state, std::string_view operation = LinkSource::saved,
                                               const ContentSet *views = nullptr, const FilteredList *previous = nullptr,
                                               std::shared_ptr<const ContentSet> fallback = {});
    void installRemoteLinks(std::string_view operation = {});
    void reloadLinks(FilteredList &previous, const ContentSet &candidate);
    void installTimedRemoteForm(Connection &connection, std::string_view operation);
    struct CurrentRemotePage {};
    struct PreparedConnection {
        Connection &connection;
    };
    struct PreparedLanPassword {
        PublicServicePage &service;
        const SessionState &snapshot;
        const LanNode &modem;
        const std::function<void()> &publish;
    };
    void publishLanArrival(PublicServicePage &service, const PublicServicePage::LanPresentation &presentation,
                           const SessionState &snapshot, const std::function<void()> &commit);
    void publishLanReset(PublicServicePage &service, SessionHighSecurityChange *change = nullptr,
                         const DialogText *confirmation = nullptr);
    void publishLanLocks(PublicServicePage &service, SessionHighSecurityChange &change, const DialogText &confirmation);
    using PasswordSource = std::variant<CurrentRemotePage, PreparedConnection, PreparedLanPassword>;
    void installPasswordScreen(std::uint32_t now, PasswordSource source = CurrentRemotePage{},
                               std::string_view operation = {});
    PublicServicePage::AdministrationAccess serviceAdministrationAccess(const SessionAuthentication *pending = nullptr);
    struct PendingHighSecurityChange {
        SessionHighSecurityChange &change;
    };
    struct RemoteLogin {
        std::variant<SessionAuthentication *, PendingHighSecurityChange> source;
        const SessionAuthentication *grant() const;
        void commit(GameSession &session) const;
    };
    void publishHighSecurityLanding(SessionHighSecurityChange &change, const SessionAuthentication &authentication);
    void installComputerMenu(RemoteMenu menu = RemoteMenu::Main, RemoteLogin login = {},
                             ExpandedMapHandoff map = ExpandedMapHandoff::Select);
    void installComputer(std::uint32_t now, std::string_view operation = {});
    void installComputer(std::uint32_t now, RemoteComputerPage::Screen screen, Connection *connection);
    using HighSecuritySource = std::variant<CurrentRemotePage, PreparedConnection, PendingHighSecurityChange>;
    void installHighSecurity(std::uint32_t now, HighSecurityPage::Kind kind,
                             HighSecuritySource source = CurrentRemotePage{}, HighSecurityPage::FormRoute formRoute = {},
                             ExpandedMapHandoff map = ExpandedMapHandoff::Select);
    void resumeLanAfterAuthentication();
    void installVoiceAnalysis(std::uint32_t now, std::string_view operation);
    void publishSoftwarePurchase(SessionSoftwarePurchase &purchase);
    void prepareNavigationPublication();
    void installFiles(RemoteLogin login = {}, const RetainedLanMenuChoice *choice = nullptr,
                      ExpandedMapHandoff map = ExpandedMapHandoff::Select);
    void installLogs(SessionAuthentication *authentication = nullptr,
                     const RetainedLanMenuChoice *choice = nullptr, std::string_view operation = {},
                     ExpandedMapHandoff map = ExpandedMapHandoff::Select);
    void installRecords(RemoteComputerKind site, std::string_view operation = {},
                        ExpandedMapHandoff map = ExpandedMapHandoff::Select);
    void installStockQuotes(ExpandedMapHandoff map = ExpandedMapHandoff::Select);
    void installAccountRegistration(PublicServiceKind kind, std::string_view operation,
                                    SessionAccountRegistration *change = nullptr);
    const ContentSet *selectedView(std::string_view target) const;
    std::shared_ptr<const ContentSet> reloadViews() const;
    RemoteActions remoteActions();
    struct RemoteReload {
        RemoteView &page;
        const ContentSet &content;
    };
    struct RemoteEntry {
        RemoteRoute destination = RemoteMenu::Main;
        std::optional<RemoteReload> reload{};
        RemoteLogin login{};
        RemoteTransition *transition = nullptr;
        RemoteBranch branch{};
        const RetainedLanMenuChoice *retainedChoice = nullptr;
        ExpandedMapHandoff map = ExpandedMapHandoff::Select;
        const ContentSet *routeSource = nullptr;
    };
    bool installRemoteView(RemoteEntry entry);
    bool reloadView(SDL_Keymod modifiers);
    static bool deliverDevelopmentShortcut(Desktop &desktop, const SDL_Event &event, std::uint32_t now, bool enter);
    bool routeCapturedPointer(const SDL_Event &event, SDL_WindowID window);
    static bool deliverSimulationInput(Desktop &desktop, const SDL_Event &event, std::uint32_t now, bool enter);
    static bool deliverSecondaryRelease(Desktop &desktop, const SDL_Event &event, std::uint32_t now, bool enter);
    static bool deliverCapturedPointer(Desktop &desktop, const SDL_Event &event, std::uint32_t now, bool enter);
    void installDial(const LinkRequest *link, std::optional<AccountIdentity> account, FailureRoute &failure);
    void updateDialler(std::uint32_t now);
    void retireDialler() noexcept;
    void installDisconnection(Disconnection &disconnect, const std::function<void()> &publishRemote = {});
    void publishConsoleDisconnection(SessionConsoleChange &change);
    void consumeRemoteViewExit(RemoteView &view, std::uint32_t now);
    void acceptWorldUpdate(WorldUpdateId id);
    void publishTerminalWorld(WorldUpdateId id, const SessionState &after);
    void publishWorldViews(WorldUpdateId id, const SessionSecurityChange &change, const SessionState &after,
                           LocalFormPane *memory);
    void publishRemoteWorld(const SessionSecurityChange &change, const SessionState &after,
                            std::span<const PlotMailDelivery> mailDeliveries, const std::function<void()> &accept);
    void serviceSecurity();
    void serviceRevelationRelease();
    void serviceDeferredCampaignTasks();
    CampaignTaskServices campaignTaskServices();
    void presentCampaignTask(const CampaignTaskResult &result);
    std::optional<HudNotifications::Change> prepareWorldPresentation(const SessionState &after);
    void sendMail(SessionDraft draft);
    void abandonMission(NotificationIdentity entry);
    void deleteMail(LocalPane::DeleteMessage request, std::uint32_t now);
    std::optional<NotificationIdentity> selectMailNotification(std::string_view policy, const SessionState &candidate);
    void publishMailHandoff(PreparedSessionCommand &change, std::string_view policy, std::string_view currentPane,
                            std::optional<PlaySound> cue = {});
    void publishMail(PreparedSessionCommand &change);
    void updateGatewayForm(std::uint32_t now);
    void navigationFailure(const std::exception &why, std::uint32_t now);
    enum class PaneHandoff { Keep, Retire };
    void installMap(bool expanded, PaneHandoff handoff = PaneHandoff::Keep);
    LocalFormPane::Hardware gatewaySource(const SessionGateway &gateway, LocalFormPane::Display display);
    std::unique_ptr<LocalFormPane> prepareLocalForm(const ContentSet &content, LocalFormPane::Source source,
                                                  std::string_view operation,
                                                  std::shared_ptr<const ContentSet> retainedContent = {});
    void installLocal(HudToolbar::Request pane, const MailPrefill *reply = nullptr);
    std::shared_ptr<const ContentSet> paneFormSource(std::string_view operation) const;
    void showSoftware(std::string_view requested, std::string_view overlay);
    std::pair<std::unique_ptr<LocalFormPane>, LocalPane::Phase> prepareNotification(
        NotificationIdentity entry, std::string_view currentPane, const SessionState *candidate = nullptr);
    void installNotification(NotificationIdentity entry, std::string_view currentPane);
    void openLayout(PaneHandoff handoff, std::string_view requested, std::string_view overlay);
    void closeLayout();
    void consume(std::uint32_t now);
    void consumeLocalPane(LocalPane::Phase phase, std::uint32_t now);
    void runViewPackAction(std::string_view provider, std::string name);
    template <typename Page, typename Request>
    void consumeMenuRequest(Request action, std::string_view component, bool &failure, std::uint32_t now);
    void request(const NavigationRequest &navigation, std::uint32_t now);
    struct ErrorNoticePolicy;
    ErrorNoticePolicy selectErrorNoticePolicy(const ContentSet &content, bool recover = false);
    void serviceErrors(std::uint32_t now);
    enum class ErrorNotice { Save, Clock, TaskDiagnostic, File, Console, View, Mail, Task, Dialler };
    bool showErrorNotice(std::uint32_t now, ErrorNotice kind, Debug::ErrorReference reference = 0,
                         std::optional<std::string_view> taskCode = {});
    struct ErrorDelivery;
    static constexpr std::string_view errorNoticeName(ErrorNotice kind);
    template<auto Pending, ErrorNotice Kind>
    static constexpr ErrorDelivery errorDelivery();
    void record(std::string_view target, const std::string &why);
    TutorialObservation tutorialObservation();
    TutorialPane selectTutorialPane();
    TutorialRemotePage selectTutorialRemotePage();
    void reportTutorialRemotePageFailure();
    void reportTutorialPaneFailure();
    void startTutorial(std::uint32_t now);
    bool launchSoftware(const SoftwareLauncher::Selection &selection, std::uint32_t now);
    void installTask(TaskHandle handle, std::uint32_t now, TaskHandle previous);
    void presentPasswordBreaker(TaskHandle task, std::uint32_t now, std::string target);
    void presentVoiceAnalyser(TaskHandle task, std::uint32_t now, std::string target);
    void presentSecurityBypass(TaskHandle task, std::uint32_t now, std::string target);
    void serviceAnalysisTarget(const LocalFormPane::TargetRequest &target, std::uint32_t now);
    void serviceAnalysisTargetRequest(std::uint32_t now);
    void publishGatewayDestruction(SessionSecurityChange &change);
    void publishIpLookupWorld(const SessionState &preview, const std::function<void()> &commit);
    void presentDecypher(TaskHandle task, std::uint32_t now, std::string target);
    auto traceTrackerStatus(TaskHandle task);
    auto gatewayDevicePanel(TaskHandle task);
    void presentProgressTool(TaskHandle task, std::uint32_t now, std::string target);
    void presentFileTool(FileToolState state, std::uint32_t now, std::string target);
    void presentTutorial(TaskHandle handle, std::uint32_t now, std::string target, std::optional<TutorialObservation> recreate);
    TaskWindowActionHandler taskWindowActions(TaskHandle task);
    std::function<bool(std::string_view)> taskFrameServiceCheck() const;
    bool applyTaskWindowAction(const ContentSet &content, TaskHandle task, TaskWindowAction action);
    bool applyTaskWindowCommand(TaskHandle task, TaskWindowCommand command, bool fromFocus = false);
    enum class TaskWindowEntry { Launch, Reopen, Attach };
    void presentTaskWindow(TaskHandle handle, std::uint32_t now, TaskWindowEntry entry,
                           std::string_view attachedRole = {});
    void serviceTaskWindows(std::string_view phase, std::uint32_t now);
    void serviceTasks(std::uint32_t now);
    void prepareTutorialViews(const ContentSet &content);
    struct TaskAttachmentPolicies {
        std::unique_ptr<ScriptProgram> handoff, lifecycle;
    };
    TaskAttachmentPolicies selectTaskViewAttachment(const ContentSet &content, bool recover);
    void reportTaskAttachmentFailure();
    bool admitTaskViewAttachment(std::string_view phase, std::size_t taskCount = 0);
    void commitRemotePage(ButtonManager::Replacement &controls, std::string_view handoff = "navigation");
    void remotePagePublished(std::string_view handoff = "navigation");
    void retireFailedTutorial(TaskHandle task, std::string_view error);
    void prepareCpuPanelService(const ContentSet &content);
    void serviceCpuPanel(std::uint32_t now);
    void serviceTaskStacking(TaskHandle selected);
    SDL_Renderer *_renderer;
    const CatalogLoginData *_shared;
    GameSession *_session;
    SessionWorldUpdates _worldUpdates;
    bool _buttonAnimations = true;
    TerminalPublication _terminalPublication;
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
            else
                return page.get();
        }, slot);
    }

    struct PageReload {
        const PanePresentation &owner;
        std::string_view operation;
        std::function<void(const ContentSet &)> apply;
    };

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
        HostedForm *registration() const;
        HostedForm *bankMenu() const;
        void reset();
        explicit operator bool() const { return !std::holds_alternative<std::monostate>(_page); }
        std::vector<std::shared_ptr<Button>> registrations() const;
        std::string_view kind() const;
        std::array<std::string_view, 2> tutorialFacts() const;
        std::optional<PageReload> reloadTarget(Desktop &desktop) const;
        bool animating() const;
        bool redrawsOnDemand(std::uint32_t now) const;
        std::optional<int> nextWakeDelay(std::uint32_t now) const;
        bool takeRedrawRequest();
        std::vector<SoundCommand> takeSoundCommands();
        void update(std::uint32_t now);
        void dispatchPresentationTimers(std::uint32_t now);
        enum class EventResult { Unhandled, Handled, HandledWithTaskRefresh };
        EventResult earlyEvent(Desktop &desktop, const SDL_Event &event, std::uint32_t now);
        bool formEvent(Desktop &desktop, const SDL_Event &event, std::uint32_t now, bool enter);
        void draw();

    private:
        template <typename Page>
        static Page *pageTarget(const std::unique_ptr<Page> &page) { return page.get(); }
        template <typename Page>
        static const Page *pageTarget(const Page &page) { return &page; }

        template <typename Page>
        static std::string_view operation(const Page &page) {
            if constexpr (std::is_same_v<Page, FilteredList>) return page.form().operation;
            else if constexpr (requires { page.routeName(); }) return page.routeName();
            else if constexpr (requires { page.operation(); }) return page.operation();
            else return page.operation;
        }

        std::variant<std::monostate, std::unique_ptr<RemoteView>,
                     std::unique_ptr<StockMarketPage>,
                     std::unique_ptr<DialogForm>,
                     std::unique_ptr<HighSecurityPage>, std::unique_ptr<PasswordScreenPage>,
                     std::unique_ptr<VoiceAnalysisPage>, std::unique_ptr<TimedRemoteForm>,
                     std::unique_ptr<RemoteComputerPage>,
                     std::unique_ptr<PublicServicePage>, std::unique_ptr<FilteredList>,
                     std::unique_ptr<SnapshotForm>,
                     std::unique_ptr<HostedForm>, std::unique_ptr<PublicServerForm>> _page;
    };
    std::string_view _challengeChildAdapter;
    std::map<std::string, std::string, std::less<>> _bankRouteAdapters;
    std::map<std::string, std::shared_ptr<const ContentSet>, std::less<>> _viewSources;
    ViewReload _reload;
    ViewCanvas::Images _menuImages;
    ActiveRemotePage _remotePage;
    PublicServerForm *publicPage() const { return _remotePage.get<PublicServerForm>(); }
    RemoteComputerPage *computer() const { return _remotePage.get<RemoteComputerPage>(); }
    PublicServicePage *publicService() const { return _remotePage.get<PublicServicePage>(); }
    FilteredList *linksPage() const { return _remotePage.get<FilteredList>(); }
    HostedForm *bankMenu() const { return _remotePage.bankMenu(); }
    SnapshotForm *bankAccount() const { return _remotePage.get<SnapshotForm>(); }
    std::uint32_t _academicScanTick = 0, _socialScanTick = 0;
    std::optional<AccountIdentity> _dialAccount, _bankAccess;
    std::shared_ptr<BankCustomerAccess> _bankCustomer;
    DialMode _dialMode = DialMode::Map;
    std::unique_ptr<DesktopDialler> _dialler;
    struct DialHandoff {
        std::string completion, arrival;
    };
    DialHandoff _dialHandoff;
    std::string _dialTarget;
    bool _finishingDial = false;
    bool _expandedActive = false;
    SoundCommandQueue _sounds;
    std::optional<std::string> _recoveryConnection;
    bool _started = false, _logoff = false, _dispatching = false, _navigationFailed = false;
    struct DiagnosticNotice {
        Debug::ErrorReference reference;
        std::string code;
    };
    struct ErrorDelivery {
        ErrorNotice kind;
        bool (*pending)(const Desktop &);
        void (*publish)(Desktop &, std::uint32_t);
        bool operator==(const ErrorDelivery &) const = default;
    };
    struct ErrorNoticePolicy {
        std::vector<ErrorDelivery> order;
        std::unique_ptr<ScriptProgram> selector;
        std::shared_ptr<const ContentSet> source;
    };
    ErrorNoticePolicy _errorNoticePolicy;
    std::optional<Debug::ErrorReference> _saveFailure;
    std::optional<DiagnosticNotice> _taskDiagnostic;
    bool _diagnosticFailure = false;
    bool _clockFailure = false, _clockReported = false, _taskFailure = false,
         _fileFailure = false, _consoleFailure = false, _viewFailure = false, _mailFailure = false;
    bool _consoleRedrawRequested = false;
    bool _securityFailureReported = false;
    QuicksaveBar _quicksaves;
    std::unique_ptr<CompactMap> _map;
    std::unique_ptr<ExpandedMap> _expanded;
    struct PaneNavigation;
    std::unique_ptr<PaneNavigation> _paneRoute;
    std::unique_ptr<HudToolbar> _toolbar;
    std::unique_ptr<HudHeader> _header;
    std::unique_ptr<HudCpu> _cpu;
    std::unique_ptr<HudNotifications> _notifications;
    GatewayDefinitions _gatewayDefinitions;
    std::unique_ptr<LocalFormPane> _layout;
    std::unique_ptr<SoftwareLauncher> _software;
    std::vector<SoundCommand> _taskSounds;
    TaskWindows _taskWindows;
    struct TaskStacking {
        TaskHandle selected;
        TaskHandle front;
        bool following = false;
        bool running = false;
        bool operator==(const TaskStacking &) const = default;
    };
    TaskStacking _taskStacking;
    TaskStacking observeTaskStacking(TaskHandle selected) const;
    std::optional<TaskWindows::StackPlacement> selectTaskStacking(const ContentSet &content, const TaskStacking &facts) const;
    bool _attachTaskViews = false;
    struct TutorialHalo {
        struct Point {
            std::uint32_t time;
            float intensity;
        };
        ViewCanvas::Halo style;
        std::uint32_t period;
        std::vector<Point> pulse;
    };
    TutorialHalo _tutorialHalo{};
    std::optional<std::uint32_t> _tutorialHaloStart;
    static TutorialHalo selectTutorialHalo(const ContentSet &content);
    void drawTutorialHints();
    class ActiveLocalPane {
    public:
        using Retain = std::function<void(LocalFormPane &)>;

        explicit operator bool() const { return bool(_pane); }
        LocalFormPane *get() const { return _pane.get(); }
        LocalPane *get(LocalPane::Phase phase) const {
            return _phase == phase ? _pane.get() : nullptr;
        }
        void install(std::unique_ptr<LocalFormPane> pane, LocalPane::Phase phase, Retain retain = {}) {
            _pane = std::move(pane);
            _phase = phase;
            _retain = std::move(retain);
        }
        bool retainsState() const { return bool(_retain); }
        void retire();
        const std::optional<PlaySound> &closeSound(const std::optional<PlaySound> &fallback) const;
        void reset() {
            _retain = {};
            _pane.reset();
        }
        std::vector<std::shared_ptr<Button>> registrations() const;
        void draw();
        bool animating() const;

    private:
        std::unique_ptr<LocalFormPane> _pane;
        LocalPane::Phase _phase = LocalPane::Phase::AfterLayout;
        Retain _retain;
    };
    ActiveLocalPane::Retain selectPaneRetention(const ContentSet &content, std::string_view operation,
                                               std::string_view snapshot);
    LocalFormPane *financePane() const {
        auto *pane = localFormPane();
        return pane && pane->isFinance() ? pane : nullptr;
    }
    LocalFormPane *localFormPane() const { return _localPane.get(); }
    LocalFormPane *analysisPane() const {
        auto *pane = localFormPane();
        return pane && pane->isConnectionAnalysis() ? pane : nullptr;
    }
    LocalFormPane *memoryPane() const {
        auto *pane = localFormPane();
        return pane && pane->isMemory() ? pane : nullptr;
    }
    LocalFormPane *composer() const {
        auto *pane = localFormPane();
        return pane && pane->isComposer() ? pane : nullptr;
    }
    LocalFormPane *notificationPane() const {
        auto *pane = localFormPane();
        return pane && pane->isNotification() ? pane : nullptr;
    }
    ActiveLocalPane _localPane;
    MemoryViewState _memoryState;
    TooltipView _tooltips;
    MessageBoxView _messageView;
    using DrawLayer = void (*)(Desktop &);
    struct DrawLayerFacts {
        bool gatewayLayout;
        bool expandedMap;
        std::string_view remoteKind;
        bool lanNavigation;
        bool localPane;
        bool launcher;
        bool dialler;
        bool taskWindows;
        bool operator==(const DrawLayerFacts &) const = default;
    };
    static std::vector<DrawLayer> selectDrawLayers(std::optional<std::string> names, bool complete = false);
    static std::vector<DrawLayer> evaluateDrawLayers(ScriptProgram &policy, const DrawLayerFacts &facts);
    DrawLayerFacts drawLayerFacts() const;
    void prepareDrawLayers(const ContentSet &content, std::optional<DrawLayerFacts> facts = {});
    void reloadDesktopLayers(const ContentSet &content);
    void refreshDrawLayers();
    void recoverDrawLayers();
    std::unique_ptr<ScriptProgram> _drawLayerPolicy;
    std::optional<DrawLayerFacts> _drawLayerFacts;
    std::vector<DrawLayer> _drawLayers;
    using InputHandler = bool (*)(Desktop &, const SDL_Event &, std::uint32_t, bool);
    using InputPreparation = void (*)(Desktop &, std::uint32_t);
    using InputFollowup = void (*)(Desktop &, const SDL_Event &, std::uint32_t);
    enum class EarlyInputRoute {
        Notification, Memory, ComposerEdit, ComposerEnter, PublicForm, ComputerMenu, PublicService,
        FileTool, IpLookup, RemotePage, RemotePageRefresh, Password, Count
    };
    using EarlyInputService = void (Desktop::*)(std::uint32_t);
    using EarlyInputServices = std::array<std::vector<EarlyInputService>, static_cast<std::size_t>(EarlyInputRoute::Count)>;
    struct InputRouting {
        SDL_Keycode reloadKey = SDLK_UNKNOWN;
        std::vector<InputHandler> early, fallback;
        std::vector<InputPreparation> preparation;
        std::vector<InputFollowup> followups;
        EarlyInputServices earlyServices;
        std::unique_ptr<ScriptProgram> task, local, form, earlyForm, capture, remotePage;
        std::unique_ptr<ScriptProgram> localRecovery, formRecovery;
    };
    std::vector<InputPreparation> selectInputPreparation(const ContentSet &content, bool recover);
    std::vector<InputHandler> selectEarlyInput(const ContentSet &content, bool recover);
    EarlyInputServices selectEarlyInputServices(const ContentSet &content, bool recover);
    bool finishEarlyInput(EarlyInputRoute route, std::uint32_t now);
    std::vector<InputHandler> selectFallbackInput(const ContentSet &content, bool recover);
    std::vector<InputFollowup> selectInputFollowup(const ContentSet &content, bool recover);
    InputRouting selectInputRouting(const ContentSet &content, bool recover = false);
    InputRouting _inputRouting;
    std::optional<InputRouting> _pendingInputRouting;
    std::optional<LocalInputSlot> _localInputSlot;
    std::optional<LocalInputFacts> _localInputFacts;
    using RequestDelivery = void (*)(Desktop &, std::uint32_t);
    enum class MapRequestOverlay { Compact, Expanded, Layout };
    using MapRequestEligibility = std::array<bool, 3>;
    struct MapRequests {
        MapRequestEligibility compact, expanded;
    };
    struct RemoteExitRoutes {
        RequestDelivery menu = nullptr;
        RequestDelivery disconnect = nullptr;
    };
    struct RequestOrders {
        std::vector<RequestDelivery> remote, shell, desktop;
        MapRequests maps;
        RemoteExitRoutes remoteExit;
        std::unique_ptr<ScriptProgram> lanView;
    };
    void consumeLanViewRequest();
    static MapRequests selectMapRequests(const ContentSet &content);
    static RemoteExitRoutes selectRemoteExitRoutes(const ContentSet &content);
    bool admitsMapRequest(const MapRequestEligibility &eligibility) const;
    std::vector<RequestDelivery> selectRemoteRequests(const ContentSet &content, bool recover);
    std::vector<RequestDelivery> selectShellRequests(const ContentSet &content, bool recover);
    std::vector<RequestDelivery> selectDesktopRequests(const ContentSet &content, bool recover);
    RequestOrders selectRequestOrders(const ContentSet &content, bool recover = false);
    RequestOrders _requests;
    OverlayPolicy _overlayPolicy;
    using TaskViewService = std::variant<RequestDelivery, std::string_view>;
    std::vector<TaskViewService> selectTaskViewServices(const ContentSet &content, bool recover);
    std::vector<TaskViewService> _taskViewServices;
    enum class CpuPanelStep { Reopen, Increase, Decrease, Synchronize, Attach, SynchronizeAfterPresentation };
    struct CpuRequestKind {
        std::optional<HudCpu::TaskRequest::Action> action;
        std::string_view name;
        CpuPanelStep legacy;
    };
    static const std::array<CpuRequestKind, 4> cpuRequestKinds;
    using CpuPanelPlans = std::array<std::array<std::vector<CpuPanelStep>, 2>, 4>;
    static CpuPanelPlans selectCpuPanelService(const ContentSet &content);
    CpuPanelPlans _cpuPanelPlans;
    TaskAttachmentPolicies _taskAttachment;
    std::optional<std::pair<EarlyFormContext, FormDelivery>> _earlyFormRoute;
    std::optional<std::pair<FormInputContext, FormDelivery>> _formInputRoute;
    std::optional<std::string> _error;
    std::optional<std::pair<std::string_view, bool>> _remotePriorityResult;
    std::unique_ptr<ScriptProgram> _tutorialRemotePageView;
    std::optional<std::pair<std::array<std::string, 2>, TutorialRemotePage>> _tutorialRemotePageResult;
    std::unique_ptr<ScriptProgram> _tutorialPaneView;
    std::optional<std::pair<std::array<std::string, 3>, TutorialPane>> _tutorialPaneResult;
    using AnimationSource = bool (*)(const Desktop &);
    using SoundSource = void (*)(Desktop &, std::vector<SoundCommand> &);
    using SoundOrders = std::array<std::vector<SoundSource>, 2>;
    SoundOrders selectSoundOrders(const ContentSet &content, bool recover);
    using HudUpdate = void (*)(Desktop &, std::uint32_t);
    using HudUpdates = std::array<std::vector<HudUpdate>, 2>;
    static HudUpdates selectHudUpdates(const ContentSet &content);
    void updateHudNotifications(std::uint32_t now, bool refresh);
    struct FramePolicies {
        std::unique_ptr<ScriptProgram> frame, presentation, services, remotePriority;
        std::vector<AnimationSource> redrawSources;
        SoundOrders soundOrders;
        HudUpdates hudUpdates;
    };
    std::vector<ScriptHostFunction> presentationUpdateHosts(bool probe = false);
    std::vector<ScriptHostFunction> serviceUpdateHosts();
    std::vector<ScriptHostFunction> frameUpdateHosts();
    static std::vector<AnimationSource> selectFrameActivity(const ContentSet &content);
    FramePolicies selectFramePolicies(const ContentSet &content, bool validate = false);
    FramePolicies _framePolicies;
    std::uint32_t _frameOperationsUsed = 0;
    std::uint32_t _frameServicesUsed = 0;
    bool _localFormScheduledByView = false;
    bool _updatingFrame = false;
};
} // namespace HackerElite
