// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include "game/company_contacts.h"
#include "game/link_discovery.h"
#include "game/session_storage.h"
#include "game/session_creation.h"
#include "game/academic_access.h"
#include "game/bank_transfer_access.h"
#include "game/host_records.h"
#include "game/criminal_edit.h"
#include "game/social_security_access.h"
#include "game/world_link_policy.h"
#include "game/world_authentication.h"
#include "game/cypher_target.h"
#include "game/software_market.h"
#include "game/hardware_market.h"
#include "game/gateway_device.h"
#include "game/gateway_exchange.h"
#include "game/mission_board.h"
#include "game/mission_contact.h"
#include "game/session_clock.h"
#include "game/session_autosave.h"
#include "game/task_registry.h"
#include "game/tutorial_progression.h"
#include "game/password_task.h"
#include "game/session_security.h"
#include "game/session_file_target.h"
#include "game/trace_tracker.h"
#include "game/ip_lookup.h"
#include "game/agent_directory.h"
#include "game/lan_discovery.h"
#include "game/lan_pursuit.h"
#include "game/voice_analyser.h"
#include "game/file_copier_task.h"
#include "game/file_deleter_task.h"
#include "game/log_tool_task.h"
#include "game/decrypter_task.h"
#include "game/decypher_task.h"
#include "game/security_disable_task.h"
#include "game/security_bypass_task.h"
#include "scripts/program.h"
#include <functional>
#include <stdexcept>
#include <utility>
#include <variant>

namespace HackerElite {
class GatewayDefinitions;
class GameSession;
class RemoteView;
struct CompanyWorldSource;
class RetainedLanMenuChoice {
    friend class GameSession;
    friend class RemoteView;

    RetainedLanMenuChoice(const GameSession &session, RemoteOperation operation, std::uint32_t owner,
                          std::uint64_t connection);

    const GameSession *_session;
    RemoteOperation _operation;
    std::uint32_t _owner;
    std::uint64_t _connection, _revision, _access;
};
// Current-account entries retain catalog recipes; raw accounts retain sparse
// visible/original pairs. Neither snapshot authorizes a later read or edit.
struct RemoteBankStatement {
    FinancialAccountReference reference;
    std::string company;
    std::variant<AccessLogBank, SessionAccountLogBank> logs;
    bool operator==(const RemoteBankStatement &) const = default;
};
// A copied observation of the current authenticated computer. It grants no edit
// authority and does not keep the connection or its principal alive.
struct RemoteComputerLogs {
    std::string address, title;
    AccessLogBank logs;
    bool operator==(const RemoteComputerLogs &) const = default;
};
enum class SessionOrigin { Created, Restored };
struct SessionOpenResult {
    SessionOrigin origin;
    bool recovered;
    std::error_code cleanup;
};
using InitialOfferObserver = std::function<void(const SessionState &)>;
using NewSessionFactory = std::function<NewSessionCandidate(ScriptCancellation)>;
class SessionOpening {
public:
    SessionOpening(const SessionOpening &) = delete;
    SessionOpening &operator=(const SessionOpening &) = delete;
    SessionOpening(SessionOpening &&) noexcept = default;
    SessionOpening &operator=(SessionOpening &&) noexcept = default;
    // Borrowed until this preparation is published, moved or destroyed. Null
    // after consumption; destination preparation can inspect it without writes.
    const SessionState *state() const { return _state.get(); }
    bool gatewayExchanged() const { return _gatewayExchanged; }
    bool gatewayRecovered() const { return _gatewayRecovered; }
    bool runningInMenus() const { return _menus.has_value(); }
    void updateOpeningMenus(std::uint32_t now);
    void registerOpeningPlayer(const AgentRegistration &registration, const ContentSet &content);
    void selectOpeningGateway(const GatewaySelection &gateway, WorldPoint location) noexcept;
    void finishOpeningMenus(const OnboardingProfile &profile, const ContentSet &content);
private:
    friend class GameSession;

    friend SessionOpening prepareLoadedSession(const SessionStorage &, const ContentSet &,
        const OnboardingProfile &, std::optional<StoredSession>, const NewSessionFactory &, ScriptCancellation, const CompanyWorldSource *, Resources::Reader, const InitialOfferObserver &);
    friend SessionOpening prepareUnregisteredOpening(const SessionStorage &, const ContentSet &,
        bool, SessionRandom, const Resources::Reader &, std::uint32_t, const InitialOfferObserver &);
    SessionOpening(SessionStorage storage, std::unique_ptr<SessionState> state,
                   SessionOrigin origin, std::optional<StoredSession> stored, std::string gameplayFingerprint,
                   std::unique_ptr<SessionClock> clock, std::unique_ptr<SessionAutosave> autosave,
                   std::unique_ptr<WorldLinkPolicy> linkPolicy,
                   std::shared_ptr<TaskRegistry> tasks, std::unique_ptr<WorldAuthentication> authentication,
                   std::unique_ptr<SoftwareMarket> market, std::shared_ptr<SessionSecurity> security,
                   std::unique_ptr<MissionBoardRule> board);
    SessionStorage _storage;
    std::unique_ptr<SessionState> _state;
    SessionOrigin _origin;
    bool _gatewayExchanged = false, _gatewayRecovered = false;
    std::optional<StoredSession> _stored;
    std::string _gameplayFingerprint;
    std::unique_ptr<SessionClock> _clock;
    std::unique_ptr<SessionAutosave> _autosave;
    std::unique_ptr<WorldLinkPolicy> _linkPolicy;
    std::shared_ptr<TaskRegistry> _tasks;
    std::unique_ptr<WorldAuthentication> _authentication;
    std::unique_ptr<SoftwareMarket> _market;
    std::unique_ptr<MissionBoardRule> _board;
    std::shared_ptr<SessionSecurity> _security;
    struct OpeningMenus {
        enum class Step { Clock, Sweep };
        static std::array<Step, 2> selectOrder(const ContentSet &content);
        Resources::Reader resources;
        std::array<Step, 2> order;
    };
    std::optional<OpeningMenus> _menus;
    std::optional<std::int32_t> _pendingRegisteredRank;
    bool _openingGatewaySelected = false;
    bool _openingPublicRoute = false;
};
// Build a private opening before the player registers or chooses a gateway.
// The preparation cannot be published until it has the connected checkpoint.
SessionOpening prepareUnregisteredOpening(const SessionStorage &storage, const ContentSet &content,
    bool defcon, SessionRandom random,
    const Resources::Reader &resources, std::uint32_t now, const InitialOfferObserver &beforeInitialOffers = {});
class TerminalSessionOpening;
// Read before considering creation. The synchronous factory is called only for
// absent slots and is not retained. A supplied world source also prepares missing
// company, person/academic/social and initialized-computer facts. Tools without a
// dataset may leave them unknown.
// New worlds with known company facts stage selected initial offers and files.
// Restore never replays the initial mission generator.
// Preparation never saves or changes live state; callbacks are not retained.
// The optional runtime reader is retained by value for later selected resets.
SessionOpening prepareSession(const SessionStorage &storage, const ContentSet &content,
    const OnboardingProfile &profile, const NewSessionFactory &makeNew, ScriptCancellation cancellation = {},
    const CompanyWorldSource *worldSource = nullptr, Resources::Reader runtimeResources = {});
// Consume the snapshot already inspected for terminal presentation. The snapshot
// must come from this storage/profile/content selection; no second load is made.
SessionOpening prepareLoadedSession(const SessionStorage &storage, const ContentSet &content,
    const OnboardingProfile &profile, std::optional<StoredSession> stored, const NewSessionFactory &makeNew,
    ScriptCancellation cancellation = {}, const CompanyWorldSource *worldSource = nullptr,
    Resources::Reader runtimeResources = {}, const InitialOfferObserver &beforeInitialOffers = {});
class SessionCompletion {
public:
    SessionCompletion(const SessionCompletion &) = delete;
    SessionCompletion &operator=(const SessionCompletion &) = delete;
    SessionCompletion(SessionCompletion &&) noexcept = default;
    SessionCompletion &operator=(SessionCompletion &&) noexcept = default;
    // Borrowed until completion, move or destruction; null after successful transfer.
    const SessionState *state() const { return _state.get(); }
private:
    friend class GameSession;
    SessionCompletion(std::unique_ptr<SessionState> state, std::vector<std::uint8_t> original, std::uint64_t revision)
        : _originalGeneration(state->generation), _state(std::move(state)), _original(std::move(original)),
          _revision(revision) {}
    std::uint32_t _originalGeneration;
    std::unique_ptr<SessionState> _state;
    std::vector<std::uint8_t> _original;
    std::uint64_t _revision;
};
class GameSession;
class SessionPersonalMailCancel {
public:
    SessionPersonalMailCancel(SessionPersonalMailCancel &&) noexcept;
    ~SessionPersonalMailCancel();
    const SessionState &state() const;
private:
    friend class GameSession;
    struct Data;
    explicit SessionPersonalMailCancel(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};
// C++ preflight owns a complete record snapshot; only the three academic fields
// are published. The session outlives this move-only value.
class SessionAcademicEdit {
  public:
    SessionAcademicEdit(const SessionAcademicEdit &) = delete;
    SessionAcademicEdit &operator=(const SessionAcademicEdit &) = delete;
    SessionAcademicEdit(SessionAcademicEdit &&) noexcept = default;
    SessionAcademicEdit &operator=(SessionAcademicEdit &&) noexcept = default;
    AcademicAccess outcome() const { return _outcome; }
    const SessionState *state() const { return _owner ? _after.get() : nullptr; }
  private:
    friend class GameSession;
    SessionAcademicEdit(GameSession *owner, std::uint64_t revision, std::uint64_t accessEpoch, std::uint64_t securityEpoch,
                        AcademicAccess outcome, std::unique_ptr<SessionState> after,
                        std::vector<std::uint8_t> before, ScriptCancellation cancellation)
        : _owner(owner), _revision(revision), _accessEpoch(accessEpoch), _securityEpoch(securityEpoch), _outcome(outcome),
          _after(std::move(after)), _before(std::move(before)), _cancellation(std::move(cancellation)) {}
    GameSession *_owner;
    std::uint64_t _revision, _accessEpoch, _securityEpoch;
    AcademicAccess _outcome;
    std::unique_ptr<SessionState> _after;
    std::vector<std::uint8_t> _before;
    ScriptCancellation _cancellation;
};
// C++ preflight owns a complete record snapshot; only the four social fields
// are published. The session outlives this move-only value.
class SessionSocialSecurityEdit {
  public:
    SessionSocialSecurityEdit(const SessionSocialSecurityEdit &) = delete;
    SessionSocialSecurityEdit &operator=(const SessionSocialSecurityEdit &) = delete;
    SessionSocialSecurityEdit(SessionSocialSecurityEdit &&) noexcept = default;
    SessionSocialSecurityEdit &operator=(SessionSocialSecurityEdit &&) noexcept = default;
    SocialSecurityAccess outcome() const { return _outcome; }
    const SessionState *state() const { return _owner ? _after.get() : nullptr; }
  private:
    friend class GameSession;
    SessionSocialSecurityEdit(GameSession *owner, std::uint64_t revision, std::uint64_t accessEpoch, std::uint64_t securityEpoch,
                        SocialSecurityAccess outcome, std::unique_ptr<SessionState> after,
                        std::vector<std::uint8_t> before, ScriptCancellation cancellation)
        : _owner(owner), _revision(revision), _accessEpoch(accessEpoch), _securityEpoch(securityEpoch), _outcome(outcome),
          _after(std::move(after)), _before(std::move(before)), _cancellation(std::move(cancellation)) {}
    GameSession *_owner;
    std::uint64_t _revision, _accessEpoch, _securityEpoch;
    SocialSecurityAccess _outcome;
    std::unique_ptr<SessionState> _after;
    std::vector<std::uint8_t> _before;
    ScriptCancellation _cancellation;
};
struct BankConnectionIdentity {
    RemotePrincipal principal;
    bool readAccount = false, manageAccount = false, readStatement = false;
};
// Prepared connection publication. Moving consumes the old handle. The session
// outlives this value; commit checks its original connection and access epoch.
class SessionConnectionChange {
public:
    SessionConnectionChange(const SessionConnectionChange &) = delete;
    SessionConnectionChange &operator=(const SessionConnectionChange &) = delete;
    SessionConnectionChange(SessionConnectionChange &&other) noexcept
        : _owner(std::exchange(other._owner, nullptr)), _revision(other._revision), _epoch(other._epoch),
          _before(std::move(other._before)), _after(std::move(other._after)), _connectedBefore(other._connectedBefore),
          _connectedAfter(other._connectedAfter), _outcome(other._outcome), _security(std::move(other._security)),
          _bank(std::move(other._bank)) {}
    // Prepared destination, borrowed until this handle is moved or consumed.
    const std::vector<std::string> &route() const { return _after; }
    bool connected() const { return _connectedAfter; }
    ConnectionOutcome outcome() const { return _outcome; }
    // Reset/connection preview, borrowed until move or consumption.
    const SessionState *state() const { return _security ? &_security->state() : nullptr; }
    const std::vector<std::string> &lostLogins() const;
    const BankConnectionIdentity *bankIdentity() const { return _owner && _bank ? &_bank->identity : nullptr; }

  private:
    friend class GameSession;
    SessionConnectionChange(const GameSession *owner, std::uint64_t revision, std::uint64_t epoch,
        std::vector<std::string> before, std::vector<std::string> after, bool connectedBefore, bool connectedAfter)
        : _owner(owner), _revision(revision), _epoch(epoch), _before(std::move(before)), _after(std::move(after)),
          _connectedBefore(connectedBefore), _connectedAfter(connectedAfter) {}
    const GameSession *_owner;
    std::uint64_t _revision, _epoch;
    std::vector<std::string> _before, _after;
    bool _connectedBefore, _connectedAfter;
    ConnectionOutcome _outcome = ConnectionOutcome::Allowed;
    std::unique_ptr<SessionSecurityChange> _security;
    struct BankLogin {
        BankConnectionIdentity identity;
        AgentRegistration registration;
        std::vector<std::string> route;
    };
    std::optional<BankLogin> _bank;
};
class HighSecurityPresentation;
// An accepted rule outcome, not live access. The borrowed session outlives this
// move-only value; publication checks the account snapshot and access epoch.
class SessionAuthentication {
public:
    SessionAuthentication(const SessionAuthentication &) = delete;
    SessionAuthentication &operator=(const SessionAuthentication &) = delete;
    SessionAuthentication(SessionAuthentication &&other) noexcept
        : _owner(std::exchange(other._owner, nullptr)), _revision(other._revision), _epoch(other._epoch),
          _registration(std::move(other._registration)), _route(std::move(other._route)),
          _principal(std::move(other._principal)), _security(std::move(other._security)),
          _access(other._access),
          _passwordSource(std::move(other._passwordSource)),
          _voiceSource(std::move(other._voiceSource)),
          _lanVoiceNode(other._lanVoiceNode),
          _cypherTarget(std::move(other._cypherTarget)), _unlocked(other._unlocked) {}
    const RemotePrincipal &principal() const { return _principal; }
private:
    friend class GameSession;
    SessionAuthentication(const GameSession *owner, std::uint64_t revision, std::uint64_t epoch,
        AgentRegistration registration, std::vector<std::string> route, RemotePrincipal principal) noexcept
        : _owner(owner), _revision(revision), _epoch(epoch), _registration(std::move(registration)),
          _route(std::move(route)), _principal(std::move(principal)) {}
    const GameSession *_owner;
    std::uint64_t _revision, _epoch;
    AgentRegistration _registration;
    std::vector<std::string> _route;
    RemotePrincipal _principal;
    std::unique_ptr<SessionSecurityChange> _security;
    enum class Access { Full, BankAdministration, PasswordChild, CypherChild, VoiceChild, LanNode, LanLogs };
    Access _access = Access::Full;
    std::optional<std::weak_ptr<HighSecurityPresentation>> _passwordSource{};
    std::optional<std::weak_ptr<HighSecurityPresentation>> _voiceSource{};
    std::optional<std::uint32_t> _lanVoiceNode;
    std::shared_ptr<CypherTargetState> _cypherTarget{};
    unsigned _unlocked = 0;
};
class SessionAccountRegistration {
public:
    SessionAccountRegistration(SessionAccountRegistration &&) noexcept = default;
    SessionAccountRegistration(const SessionAccountRegistration &) = delete;

private:
    friend class GameSession;
    enum class Service { Market, Bank };
    SessionAccountRegistration(SessionAuthentication grant, std::unique_ptr<SessionState> before,
                               std::unique_ptr<SessionState> after, Service service, ScriptCancellation cancellation)
        : _grant(std::move(grant)), _before(std::move(before)), _after(std::move(after)),
          _authority(_after->companyWorld), _service(service), _cancellation(std::move(cancellation)) {}
    SessionAuthentication _grant;
    std::unique_ptr<SessionState> _before, _after;
    std::optional<SessionCompanyWorld> _authority;
    Service _service;
    ScriptCancellation _cancellation;
};
enum class StockTradeSide { Buy, Sell };
class SessionStockTrade {
public:
    SessionStockTrade(SessionStockTrade &&) noexcept = default;
    SessionStockTrade(const SessionStockTrade &) = delete;
    const SessionState &state() const { return *_after; }

private:
    friend class GameSession;
    SessionStockTrade(const GameSession *owner, std::uint64_t revision, std::uint64_t epoch,
                      std::unique_ptr<SessionState> before, std::unique_ptr<SessionState> after,
                      ScriptCancellation cancellation)
        : _owner(owner), _revision(revision), _epoch(epoch), _before(std::move(before)), _after(std::move(after)),
          _cancellation(std::move(cancellation)) {}
    const GameSession *_owner;
    std::uint64_t _revision, _epoch;
    std::unique_ptr<SessionState> _before, _after;
    ScriptCancellation _cancellation;
};
// Owns a private console candidate until the view has preflighted its output.
class SessionConsoleChange {
public:
    SessionConsoleChange(SessionConsoleChange &&) noexcept = default;
    SessionConsoleChange(const SessionConsoleChange &) = delete;
    ConsoleOutcome outcome() const { return _outcome; }
    const std::string &feedback() const { return _feedback; }
    const std::vector<std::string> &lostLogins() const {
        if (!_change) throw std::logic_error("Consumed console preparation");
        return _change->lostLogins();
    }
    const SessionState &state() const {
        if (!_change) throw std::logic_error("Consumed console preparation");
        return _change->state();
    }
private:
    friend class GameSession;
    SessionConsoleChange(std::unique_ptr<SessionSecurityChange> change, ConsoleOutcome outcome, std::string feedback)
        : _change(std::move(change)), _outcome(outcome), _feedback(std::move(feedback)) {}
    std::unique_ptr<SessionSecurityChange> _change;
    ConsoleOutcome _outcome;
    std::string _feedback;
};
class HighSecurityPresentation {
public:
    virtual ~HighSecurityPresentation() = default;
    // Check this page's registrations, including replacement and retirement.
    virtual bool active() const noexcept = 0;
    virtual std::optional<SecurityChallengeKind> challenge() const noexcept { return {}; }
    virtual bool belongsTo(const GameSession &) const noexcept { return false; }
};
// One parent review, authenticated child return or final outcome. The session
// outlives it; the source page remains active until publication.
// A denied finish may still edit levels.
class SessionHighSecurityChange {
public:
    enum class LanNavigation { Keep, OpenView, ResetToEntry };
    SessionHighSecurityChange(const SessionHighSecurityChange &) = delete;
    SessionHighSecurityChange &operator=(const SessionHighSecurityChange &) = delete;
    SessionHighSecurityChange(SessionHighSecurityChange &&) noexcept = default;
    const SessionState &state() const {
        if (!_change) throw std::logic_error("Consumed high-security preparation");
        return _change->state();
    }
    const SessionAuthentication *authentication() const { return _change && _authentication ? &*_authentication : nullptr; }
    LanNavigation lanNavigation() const { return _lanNavigation; }
private:
    friend class GameSession;
    SessionHighSecurityChange(std::unique_ptr<SessionSecurityChange> change, std::weak_ptr<HighSecurityPresentation> view)
        : _change(std::move(change)), _view(std::move(view)) {}
    std::unique_ptr<SessionSecurityChange> _change;
    std::weak_ptr<HighSecurityPresentation> _view;
    std::optional<SessionAuthentication> _authentication;
    bool _retired = false;
    LanNavigation _lanNavigation = LanNavigation::Keep;
};
class SessionRankings {
public:
    SessionRankings(SessionRankings &&other) noexcept
        : _owner(std::exchange(other._owner, nullptr)), _revision(other._revision), _epoch(other._epoch),
          _principal(std::move(other._principal)), _route(std::move(other._route)), _seed(other._seed),
          _standings(std::move(other._standings)) {}
    const AgentRankings &standings() const { return _standings; }

private:
    friend class GameSession;
    SessionRankings(const GameSession *owner, std::uint64_t revision, std::uint64_t epoch,
                    RemotePrincipal principal, std::vector<std::string> route, SessionRandomState seed)
        : _owner(owner), _revision(revision), _epoch(epoch), _principal(std::move(principal)),
          _route(std::move(route)), _seed(seed) {}

    const GameSession *_owner;
    std::uint64_t _revision, _epoch;
    RemotePrincipal _principal;
    std::vector<std::string> _route;
    SessionRandomState _seed;
    AgentRankings _standings;
};
// One prepared removal. The borrowed session outlives it; moves consume the old
// handle. No live state changes until commit, and commit never reevaluates Lua.
class SessionLinkRemoval {
public:
    SessionLinkRemoval(const SessionLinkRemoval &) = delete;
    SessionLinkRemoval &operator=(const SessionLinkRemoval &) = delete;
    SessionLinkRemoval(SessionLinkRemoval &&other) noexcept
        : _owner(std::exchange(other._owner, nullptr)), _revision(other._revision),
          _original(std::move(other._original)), _remaining(std::move(other._remaining)) {}
    const std::vector<std::string> &links() const { return _remaining; }

private:
    friend class GameSession;
    SessionLinkRemoval(const GameSession *owner, std::uint64_t revision,
                       std::vector<std::string> original, std::vector<std::string> remaining)
        : _owner(owner), _revision(revision), _original(std::move(original)), _remaining(std::move(remaining)) {}
    const GameSession *_owner;
    std::uint64_t _revision;
    std::vector<std::string> _original, _remaining;
};
// The session outlives this preparation. Preview may allocate/render; commit
// swaps only its purchased account/gateway fields after rechecking live state.
class SessionSoftwarePurchase {
public:
    SessionSoftwarePurchase(const SessionSoftwarePurchase &) = delete;
    SessionSoftwarePurchase &operator=(const SessionSoftwarePurchase &) = delete;
    SessionSoftwarePurchase(SessionSoftwarePurchase &&other) noexcept
        : _owner(std::exchange(other._owner, nullptr)), _revision(other._revision), _epoch(other._epoch),
          _before(std::move(other._before)), _after(std::move(other._after)), _outcome(other._outcome), _file(other._file) {}
    const SessionState *state() const { return _after.get(); }
    SoftwarePurchaseOutcome outcome() const { return _outcome; }
    std::optional<FileId> file() const { return _file; }
private:
    friend class GameSession;
    SessionSoftwarePurchase(const GameSession *owner, std::uint64_t revision, std::uint64_t epoch,
        std::unique_ptr<SessionState> before, std::unique_ptr<SessionState> after,
        SoftwarePurchaseOutcome outcome, std::optional<FileId> file)
        : _owner(owner), _revision(revision), _epoch(epoch), _before(std::move(before)), _after(std::move(after)),
          _outcome(outcome), _file(file) {}
    const GameSession *_owner;
    std::uint64_t _revision, _epoch;
    std::unique_ptr<SessionState> _before, _after;
    SoftwarePurchaseOutcome _outcome;
    std::optional<FileId> _file;
};
// The preview is owned until checked publication against the same access and world.
class SessionHardwarePurchase {
public:
    SessionHardwarePurchase(const SessionHardwarePurchase &) = delete;
    SessionHardwarePurchase &operator=(const SessionHardwarePurchase &) = delete;
    SessionHardwarePurchase(SessionHardwarePurchase &&other) noexcept
        : _owner(std::exchange(other._owner, nullptr)), _revision(other._revision), _epoch(other._epoch),
          _before(std::move(other._before)), _after(std::move(other._after)), _outcome(other._outcome) {}
    const SessionState &state() const { return *_after; }
    HardwarePurchaseOutcome outcome() const { return _outcome; }
private:
    friend class GameSession;
    SessionHardwarePurchase(const GameSession *owner, std::uint64_t revision, std::uint64_t epoch,
        std::unique_ptr<SessionState> before, std::unique_ptr<SessionState> after, HardwarePurchaseOutcome outcome)
        : _owner(owner), _revision(revision), _epoch(epoch), _before(std::move(before)),
          _after(std::move(after)), _outcome(outcome) {}
    const GameSession *_owner;
    std::uint64_t _revision, _epoch;
    std::unique_ptr<SessionState> _before, _after;
    HardwarePurchaseOutcome _outcome;
};
class SessionGatewayPurchase {
public:
    SessionGatewayPurchase(SessionGatewayPurchase &&other) noexcept
        : _owner(std::exchange(other._owner, nullptr)), _revision(other._revision), _epoch(other._epoch),
          _before(std::move(other._before)), _after(std::move(other._after)), _outcome(other._outcome) {}
    const SessionState &state() const { return *_after; }
    GatewayPurchaseOutcome outcome() const { return _outcome; }
private:
    friend class GameSession;
    SessionGatewayPurchase(const GameSession *owner, std::uint64_t revision, std::uint64_t epoch,
                           std::unique_ptr<SessionState> before, std::unique_ptr<SessionState> after,
                           GatewayPurchaseOutcome outcome)
        : _owner(owner), _revision(revision), _epoch(epoch), _before(std::move(before)), _after(std::move(after)),
          _outcome(outcome) {}
    const GameSession *_owner;
    std::uint64_t _revision, _epoch;
    std::unique_ptr<SessionState> _before, _after;
    GatewayPurchaseOutcome _outcome;
};
enum class FaithOutcome { Waiting, NoRevelation, Purged };
enum class CampaignTaskStage { DeferredOrder, Routing, Faith, GatewayLoss };
struct CampaignTaskFailure {
    CampaignTaskStage stage;
    std::string error;
    std::optional<std::string> cleanupError;
};
using CampaignTaskResult = std::variant<std::monostate, FaithOutcome, CampaignTaskFailure>;
struct InstalledSoftwareSelection {
    FileId id;
    std::string_view title;
    float version;
};
struct RevelationReleaseBatch {
    std::size_t launched = 0;
    std::optional<std::string> launchError;
    bool dispatchFailed = false;
};
struct CampaignTaskServices {
    const ContentSet &content;
    std::function<bool()> worldPending;
    std::function<void(SessionSecurityChange &)> publishGatewayLoss;
    std::function<void(const CampaignTaskResult &)> present;
};

class GameSession {
public:
    GameSession() = default;
    ~GameSession();
    GameSession(const GameSession &) = delete;
    GameSession &operator=(const GameSession &) = delete;
    GameSession(GameSession &&) = delete;
    GameSession &operator=(GameSession &&) = delete;
    // Borrowed until reset/publication. Views should borrow this owner rather
    // than retain a state pointer across a handoff.
    SessionState *state() { return _state.get(); }
    const SessionState *state() const { return _state.get(); }
    // Transient ownership revision; RNG/save generations may change within a session.
    std::uint64_t revision() const noexcept { return _revision; }
    bool usesGameplay(const ContentSet &content) const { return _state && _gameplayFingerprint == content.sha256(); }
    void reset();
    void startAutosave(std::uint32_t now) noexcept { if (_autosave) _autosave->start(now); }
    bool autosaveRunning() const { return _state && _autosave && _autosave->running(); }
    bool autosaveDue(std::uint32_t now) { return _state && _autosave && _autosave->due(now); }
    void autosaveAttempted(std::uint32_t now) noexcept { if (_autosave) _autosave->attempted(now); }
    // Collect an already published autosave before another save or session replacement.
    void acknowledgeAutosave(std::uint32_t generation);
    // In-session save advances generation only; live views retain their revision.
    SessionPublication save(const SessionStorage &storage, const ContentSet &content);
    // Before interface updates; boot-incomplete state never invokes the rule.
    // Provider failure throws once and freezes this clock until reset/publication.
    void updateClock(std::uint32_t now);
    // World updates prepare without changing live state; Desktop preflights
    // disconnect presentation before commit. Other operations stage their own triggers.
    SessionSecurityChange prepareSecurity(SecurityEvent event);
    // Computer update, one recipient head each, then due events under the same gate.
    // Caller preflights the proposed UI before publishing with commitSecurity.
    SessionSecurityChange prepareWorldUpdate(std::optional<std::uint32_t> now = {});
    // Prepare the live tick using its lightweight progress-only result when possible.
    SessionSecurityChange prepareLiveWorldUpdate(std::optional<std::uint32_t> now = {});
    // Commit an ordinary security tick; return world effects for presentation preflight.
    std::optional<SessionSecurityChange> updateWorld(std::optional<std::uint32_t> now = {});
    // A selected tool supplies indices and a semantic trace request. The command
    // preflights canonical flags, derived security and copied account authority.
    std::optional<SessionSecurityChange> prepareSystemToggle(std::size_t index, const SecuritySystemState &expected);
    SessionSecurityChange prepareSystemDisable(SecurityDisableRequest request, ScriptCancellation cancellation = {});
    SessionSecurityChange prepareSecurityReset(ScriptCancellation cancellation = {});
    // Select a different known Player account while preserving connection/grants.
    // Preflight its Finance view before committing this private candidate.
    SessionSecurityChange prepareCurrentAccount(const FinancialAccountReference &account);
    void commitSecurity(SessionSecurityChange &change);
    SessionConsoleChange prepareConsole(ConsoleRequest request, ScriptCancellation cancellation = {},
                                        std::optional<std::uint32_t> retainedLanOwner = {});
    SessionConsoleChange prepareConsoleEntry(const RetainedLanMenuChoice *choice);
    void commitConsole(SessionConsoleChange &change);
    // Preflight the terminal screen first. Success publishes the saved candidate
    // and retires the revision; destroy borrowed UI before resetting this session.
    SessionPublication completeTerminal(SessionSecurityChange &change, const SessionStorage &storage,
                                       const ContentSet &content);
    SessionPublication completeGatewayLoss(SessionSecurityChange &change, const SessionStorage &storage,
                                           const ContentSet &content);
    // Bind selected failure effects to one assigned ID and the captured world.
    SessionMailSend prepareMissionAbandonment(std::uint32_t id);
    // Capture an owned visible draft, then preflight the proposed UI. Publication
    // clears the retained draft only after accepting the complete mail candidate.
    SessionMailSend prepareMailSend(SessionDraft draft, std::string_view locale);
    // Current Help access and selected raw sender/mailbox data authorize a
    // complete catalog document. The retained composer draft is preserved.
    bool canMailDocument(std::string_view id) const;
    SessionMailSend prepareDocumentMail(std::string_view id);
    void commitMailSend(SessionMailSend &change);
    // Borrowed until security/connection publication or session replacement.
    const SessionSecuritySnapshot *security();
    std::optional<std::int32_t> displayedTraceCursor() const;
    // Canonical local observation does not create a remote security connection.
    const SecurityComputer *securityComputer();
    // Borrowed until reset/publication; callbacks should resolve current handles
    // through this session instead of retaining a registry pointer.
    TaskRegistry *tasks() { return _tasks.get(); }
    const TaskRegistry *tasks() const { return _tasks.get(); }
    // Script43's direct path has no installed-file check. The software launcher
    // uses the separate live title/version admission below.
    // Selected content outlives all task contexts launched here.
    TaskHandle startTutorial(const ContentSet &content, std::string locale);
    std::size_t pendingRevelationReleases() const { return _revelationReleases; }
    RevelationReleaseBatch dispatchRevelationReleases(const ContentSet &content, const TaskClock &clock);
    // Tasks that need gateway definitions retain their own copy.
    bool hasInstalledSoftware(InstalledSoftwareSelection selection) const;
    std::optional<TaskHandle> runInstalledSoftware(InstalledSoftwareSelection selection, const ContentSet &content,
                                                   std::string locale, const GatewayDefinitions *gateways = nullptr,
                                                   const TaskClock &launchClock = {},
                                                   Resources::Reader resources = {});
    std::optional<TaskHandle> runInstalledSoftware(std::string_view title, float version, const ContentSet &content,
                                                   std::string locale, const GatewayDefinitions *gateways = nullptr,
                                                   const TaskClock &launchClock = {},
                                                   Resources::Reader resources = {});
    const VoiceAnalyserState *voiceAnalyser(TaskHandle handle) const;
    void attachVoiceAnalyser(TaskHandle handle, std::shared_ptr<VoiceAnalyserPresentation> view);
    void playVoiceAnalyser(TaskHandle handle);
    void enableVoiceAnalyserFollow(TaskHandle handle);
    const GatewayDeviceState *gatewayDevice(TaskHandle handle) const;
    void setGatewayDeviceVisible(TaskHandle handle, bool visible);
    std::optional<SessionSecurityChange> prepareGatewayDestruction(TaskHandle handle, const ContentSet &content);
    void dispatchDeferredCampaignTasks(const CampaignTaskServices &services);
    const TraceTrackerState *traceTracker(TaskHandle handle) const;
    void attachTraceTracker(TaskHandle handle, std::shared_ptr<TaskPanelPresentation> view);
    void setTraceTrackerAudio(TaskHandle handle, bool enabled);
    bool hasDefragTask(TaskHandle task) const;
    void attachDefrag(TaskHandle task, std::shared_ptr<class FileToolPresentation> view);
    void startDefrag(TaskHandle task);
    void closeDefrag(TaskHandle task);
    const FileCopierState *fileCopier(TaskHandle handle) const;
    void attachFileCopier(TaskHandle handle, std::shared_ptr<FileCopierPresentation> view);
    const DecrypterState *decrypter(TaskHandle handle) const;
    void attachDecrypter(TaskHandle handle, std::shared_ptr<DecrypterPresentation> view);
    const DecypherState *decypher(TaskHandle handle) const;
    void attachDecypher(TaskHandle handle, std::shared_ptr<DecypherPresentation> view);
    void targetDecypher(TaskHandle handle);
    const SecurityBypassState *securityBypass(TaskHandle handle) const;
    bool targetSecurityBypass(TaskHandle handle, std::string_view endpoint, std::size_t ordinal);
    void toggleSecurityBypass(TaskHandle handle);
    const SecurityDisableState *securityDisable(TaskHandle handle) const;
    std::optional<SecurityDisableKind> securityDisableKind(TaskHandle handle) const;
    void attachSecurityDisable(TaskHandle handle, std::shared_ptr<SecurityDisablePresentation> view);
    void goSecurityDisable(TaskHandle handle);
    const FileDeleterState *fileDeleter(TaskHandle handle) const;
    void attachFileDeleter(TaskHandle handle, std::shared_ptr<FileDeleterPresentation> view);
    const IpLookupState *ipLookup(TaskHandle handle) const;
    bool ipProbe(TaskHandle handle) const;
    const std::vector<AgentDirectoryRow> *agentDirectory(TaskHandle handle) const;
    void openAgentDirectory(TaskHandle handle, const ContentSet &content);
    void completeTaskStartup(TaskHandle handle, TaskHandle previous, const ContentSet &content);
    bool rollbackTaskStartup(TaskHandle handle, TaskHandle previous);
    bool revelationTracker(TaskHandle handle) const;
    void attachIpLookup(TaskHandle handle, std::shared_ptr<IpLookupPresentation> view);
    void goIpLookup(TaskHandle handle, std::optional<std::uint32_t> now = {});
    const LanDiscoveryState *lanDiscovery(TaskHandle handle) const;
    std::optional<LanDiscoveryKind> lanDiscoveryKind(TaskHandle handle) const;
    void attachLanDiscovery(TaskHandle handle, std::shared_ptr<LanDiscoveryPresentation> view);
    void goLanScan(TaskHandle handle);
    bool targetLanTool(TaskHandle handle, std::uint32_t node, LanProbePlacement placement);
    const LogRecoveryWork *logUndeleter(TaskHandle handle) const;
    void attachLogUndeleter(TaskHandle handle, std::shared_ptr<LogUndeleterPresentation> view);
    const LogDeletionWork *logDeleter(TaskHandle handle) const;
    void attachLogDeleter(TaskHandle handle, std::shared_ptr<LogDeleterPresentation> view);
    const LogModifierState *logModifier(TaskHandle handle) const;
    void attachLogModifier(TaskHandle handle, std::shared_ptr<LogModifierPresentation> view);
    bool commitLogModification(TaskHandle handle, LogModificationDraft draft);
    SessionLogTarget prepareRemoteLogTarget(const LogBankReference &reference, LogSelection selection,
                                            std::optional<std::uint32_t> retainedLanOwner = {});
    void commitLogTarget(SessionLogTarget &target);
    // Borrowed until the next task operation/update or session replacement.
    const TutorialSnapshot *tutorial(TaskHandle handle) const;
    // UI intents only. Tick is reserved for shared CPU dispatch.
    void tutorialEvent(TaskHandle handle, TutorialEvent event, TutorialObservation observation = {});
    void updateTasks(const TaskClock &clock, TutorialObservation observation = {},
                     const CampaignTaskServices *campaign = nullptr);
    // Borrowed until the next task operation/update or session replacement.
    const PasswordTaskSnapshot *passwordBreaker(TaskHandle handle) const;
    // Views are weakly retained. No live view means native hidden-task behavior.
    void attachPasswordBreaker(TaskHandle handle, std::shared_ptr<PasswordTaskPresentation> view);
    PasswordTarget openUserIdPasswordTarget(std::shared_ptr<PasswordTargetPresentation> view);
    PasswordTarget openPasswordScreenTarget(std::shared_ptr<PasswordTargetPresentation> view,
        std::shared_ptr<HighSecurityPresentation> child = {});
    // Requires the selected installed task. False means a missing account removed
    // it; errors never publish progress/RNG/code or fall back to a default rule.
    bool targetPasswordBreaker(TaskHandle handle, const PasswordTarget &target, std::string_view name);
    bool targetPasswordBreaker(TaskHandle handle, const PasswordTarget &target);
    // For a preflighted page opened from an authenticated menu.
    void recordFileServerEntry(const RetainedLanMenuChoice *choice = nullptr);
    SessionFileTarget prepareRemoteFileTarget(std::optional<FileSelection> selection,
                                              std::optional<std::uint32_t> retainedLanOwner = {});
    SessionFileTarget prepareGatewayFileTarget(FileSelection selection);
    void commitFileTarget(SessionFileTarget &target);
    // Shared game-rule evaluation, independent of any account page.
    std::int32_t bankLoanRate(std::int32_t loan);
    SessionConnectionChange prepareConnection(std::vector<std::string> route, bool connected,
                                              const ContentSet &content);
    SessionConnectionChange prepareProtovisionClose(const ContentSet &content);
    SessionPersonalMailCancel preparePersonalMailCancel(std::uint32_t id);
    void commitPersonalMailCancel(SessionPersonalMailCancel &change);
    // Trusted Finance callback after route reset. Resolve the retained Player
    // account's Name/Security without a password or an extra Login event.
    SessionConnectionChange prepareBankConnection(const FinancialAccountReference &account, const ContentSet &content);
    // Compose entry to a captured mainframe parent with its connection candidate.
    SessionConnectionChange prepareMainframeConnection(std::vector<std::string> route, const ContentSet &content);
    void commitConnection(SessionConnectionChange &change);
    // No match leaves an existing grant intact. Preparation never grants access.
    // A protected account child needs its live page; bank customer UserID is independent of the parent.
    std::optional<SessionAuthentication> prepareAuthentication(std::string_view name, std::string_view code,
        std::shared_ptr<HighSecurityPresentation> passwordChild = {});
    std::optional<SessionAuthentication> preparePasswordAuthentication(std::string_view code,
        std::shared_ptr<HighSecurityPresentation> child = {});
    std::optional<SessionAuthentication> prepareVoiceAuthentication(std::string_view sampleName,
        std::shared_ptr<HighSecurityPresentation> source);
    // Retain a checked voice result for retryable destination preflight without rerunning its rule.
    SessionAuthentication prepareVoiceReturn(const SessionAuthentication &identity,
                                             std::shared_ptr<HighSecurityPresentation> replacement = {});
    CypherTarget openCypherTarget(std::shared_ptr<CypherTargetPresentation> view);
    std::optional<SessionAuthentication> prepareCypherAuthentication(const CypherTarget &target);
    void commitAuthentication(SessionAuthentication &authentication);
    std::optional<SessionAccountRegistration> prepareStockRegistration(std::string_view name,
        std::string_view password, std::string_view confirmation, const ContentSet &content,
        ScriptCancellation cancellation = {});
    void commitStockRegistration(SessionAccountRegistration &change, const ContentSet &content);
    bool canOpenBankAccount() const;
    std::optional<SessionAccountRegistration> prepareBankAccountOpening(std::string_view holder,
        std::string_view password, std::string_view confirmation, const ContentSet &content,
        ScriptCancellation cancellation = {});
    void commitBankAccountOpening(SessionAccountRegistration &change, const ContentSet &content);
    bool canTradeStocks();
    std::optional<SessionStockTrade> prepareStockTrade(std::string_view company, StockTradeSide side,
        const ContentSet &content, ScriptCancellation cancellation = {});
    void commitStockTrade(SessionStockTrade &change, const ContentSet &content);
    // Navigation supplies the actual previous child, independently of the
    // retained identity's origin. No child means initial entry/reconnection.
    SessionHighSecurityChange prepareHighSecurityReview(std::shared_ptr<HighSecurityPresentation> view,
        std::optional<SecurityChallengeKind> returnedChild = {}, ScriptCancellation cancellation = {});
    // Consumes a fresh child result, including Login effects and cypher proof.
    // The source child remains registered while its parent is preflighted.
    SessionHighSecurityChange prepareHighSecurityReturn(std::shared_ptr<HighSecurityPresentation> source,
        SessionAuthentication authentication, ScriptCancellation cancellation = {});
    SessionHighSecurityChange prepareHighSecurityFinish(std::shared_ptr<HighSecurityPresentation> view,
        ScriptCancellation cancellation = {});
    void commitHighSecurity(SessionHighSecurityChange &change);
    bool canOperateLanLocks();
    SessionHighSecurityChange prepareLanLocks(std::shared_ptr<HighSecurityPresentation> view, bool enable);
    // Borrowed until the next access/connection/session operation. Includes a
    // partial child identity; this observation cannot authorize an operation.
    const RemotePrincipal *remoteIdentity();
    // Full operation authority only. Null for Guest, partial identity, stale
    // scope, or a retired/cancelled authentication rule.
    const RemotePrincipal *remotePrincipal();
    bool permitsRemote(RemoteOperation operation);
    SessionRankings prepareRankings();
    void commitRankings(SessionRankings &rankings);
    // Resolve the authenticated login record's account at the connected bank.
    // Finance's selected current account is never changed by this read.
    std::optional<RemoteBankAccount> remoteBankAccount();
    // Initial form source under management permission; later edits retain that grant.
    std::optional<RemoteBankAccount> remoteBankTransferSource();
    SessionBankTransfer prepareBankTransfer(const BankTransferRequest &request, const ContentSet &content,
                                            ScriptCancellation cancellation = {});
    SessionBankTransfer prepareBankTransfer(const BankTransferSubmission &request, const ContentSet &content,
                                                  ScriptCancellation cancellation = {});
    std::optional<RemoteBankAccount> remoteLoanRepaymentAccount(const ContentSet &content);
    SessionBankTransfer prepareLoanRepayment(const RemoteBankAccount &expected, std::int32_t amount,
                                             const ContentSet &content, ScriptCancellation cancellation = {});
    std::optional<RemoteBankAccount> remoteLoanAccount(const ContentSet &content, LoanOperation operation);
    std::int32_t availableLoanCredit(const RemoteBankAccount &account, const ContentSet &content,
                                    ScriptCancellation cancellation = {});
    SessionBankTransfer prepareLoanBorrowing(const RemoteBankAccount &expected, std::int32_t amount,
                                             const ContentSet &content, ScriptCancellation cancellation = {});
    void commitBankTransfer(SessionBankTransfer &transfer, const ContentSet &content);
    std::optional<RemoteBankStatement> remoteBankStatement();
    std::optional<HostRecordView> remoteHostRecord(std::size_t ordinal);
    SessionHostRecords prepareHostRecords(const ContentSet &content, ScriptCancellation cancellation = {});
    SessionHostRecords prepareHostRecordCommit(const HostRecordView &view, const ContentSet &content,
                                               ScriptCancellation cancellation = {});
    void commitHostRecords(SessionHostRecords &change, const ContentSet &content);
    std::optional<RemoteComputerLogs> remoteComputerLogs(const SessionAuthentication *pending = nullptr,
                                                        const RetainedLanMenuChoice *choice = nullptr);
    bool permitsRetainedLanEntry(const RetainedLanMenuChoice &choice, RemoteOperation operation);
    std::uint64_t remoteAccessEpoch() const noexcept { return _accessEpoch; }
    std::optional<std::uint64_t> lanConnectionEpoch() const noexcept;
    const LanNode *lanEntryNode() const noexcept;
    const LanNode *currentLanNode() const noexcept;
    const LanNode *lanMainServerPage() const noexcept;
    const LanNode *lanAuthenticationPage() const noexcept;
    bool retainsLanPage(std::uint32_t node) const noexcept;
    const LanNode *lanLogServerPage() const noexcept;
    bool beginLanLogServerPassword() noexcept;
    const LanNode *lanPasswordNode() const noexcept;
    bool usesScopedChallengePassword() const;
    const SessionPasswordChallenge *passwordScreenChallenge() const;
    std::string_view passwordScreenKey() const;
    static std::string_view lanModemPasswordKey(const SessionState &snapshot, std::uint32_t node);
    std::optional<std::uint32_t> passwordScreenNodeScope() const noexcept;
    bool atLanMainServer() const noexcept;
    bool atLanLogServer() const noexcept;
    bool atLanAuthentication() const noexcept;
    bool highSecurityRequired() const;
    const std::vector<SessionSecurityChallenge> *highSecurityRequirements(const SessionState &snapshot) const;
    std::optional<std::int32_t> cypherDifficulty() const;
    const LanPursuit &lanPursuit() const noexcept { return _lanPursuit; }
    std::span<const std::uint32_t> lanPath() const;
    bool stageLanPath(std::span<const std::uint32_t> path);
    // Validate against the proposed world before publishing it and staging the path.
    bool stageLanPath(std::span<const std::uint32_t> path, const SessionState &snapshot,
                      const std::function<void()> &publish);
    enum class LanArrival { Status, Pending, Password, Retain };
    // The callback may publish once before returning. Failure before publication preserves the current LAN.
    using LanArrivalPreparation = std::function<void(LanArrival, const LanNode &, const std::function<void()> &)>;
    std::optional<LanArrival> enterLanNode(std::span<const std::uint32_t> path,
                                          const LanArrivalPreparation &prepare = {});
    bool resetLanPath();
    int lanRadioFrequency() const noexcept { return _lanRadioFrequency; }
    void adjustLanRadioFrequency(int step);
    bool connectLanRadio(const ContentSet &content, const LanArrivalPreparation &prepare = {});
    // Presentation preflight for an unpublished grant; never authorizes an operation.
    bool permitsRemote(const SessionAuthentication &authentication, RemoteOperation operation);
    AcademicAccess academicEditAccess(const ContentSet &content, AcademicAction action,
                                      ScriptCancellation cancellation = {});
    SessionAcademicEdit prepareAcademicEdit(RecordId id, const AcademicQualifications &fields,
                                            const ContentSet &content, ScriptCancellation cancellation = {});
    void commitAcademicEdit(SessionAcademicEdit &edit, const ContentSet &content);
    bool canAuthoriseArrest(const ContentSet &content);
    SessionCriminalEdit prepareCriminalArrest(RecordId id, const ContentSet &content,
                                               ScriptCancellation cancellation = {});
    bool canEditCriminalRecords(const ContentSet &content, ScriptCancellation cancellation = {});
    SessionCriminalEdit prepareCriminalEdit(RecordId id, CriminalEditAction action, const std::string &conviction,
                                           const ContentSet &content, ScriptCancellation cancellation = {});
    void commitCriminalEdit(SessionCriminalEdit &edit, const ContentSet &content);
    SocialSecurityAccess socialSecurityEditAccess(const ContentSet &content, SocialSecurityAction action,
                                                 ScriptCancellation cancellation = {});
    SessionSocialSecurityEdit prepareSocialSecurityEdit(RecordId id, const SocialSecurityFields &fields,
                                                       const ContentSet &content, ScriptCancellation cancellation = {});
    void commitSocialSecurityEdit(SessionSocialSecurityEdit &edit, const ContentSet &content);
    const std::vector<SoftwareProduct> &softwareCatalogue() const;
    bool missionOfferVisible(std::uint32_t id, const SessionState *preview = nullptr);
    SessionMissionAdmission prepareMissionAdmission(std::uint32_t id, const ContentSet &content);
    void commitMissionAdmission(SessionMissionAdmission &admission);
    SessionContactChange prepareMissionContact(std::uint32_t id, const ContentSet &content,
                                              ScriptCancellation cancellation = {});
    SessionContactChange prepareMissionContactQuestion(MissionContactQuestion question);
    void commitMissionContact(SessionContactChange &change);
    // Interruption preserves terms; explicit refusal runs the selected rule.
    void interruptMissionContact() noexcept;
    std::optional<std::uint32_t> missionContactId() const noexcept;
    std::uint64_t missionContactEpoch() const noexcept { return _contactEpoch; }
    bool missionContactActive() { return _missionContact && _missionContact->rule->checkActive(); }
    // A page can share the balance calculated for its preview across the visible quotes.
    std::int32_t softwarePrice(const SoftwareProduct &product, const SoftwareVersion &version,
                               const SessionState &preview, const ContentSet &content,
                               std::optional<std::int32_t> previewBalance = {}) const;
    bool hasHardwareMarketAccess(const ContentSet &content);
    bool hasGatewayExchangeAccess(const ContentSet &content);
    SessionGatewayPurchase prepareGatewayPurchase(std::string_view definition, std::int32_t acceptedQuote,
        const ContentSet &content, ScriptCancellation cancellation = {});
    void commitGatewayPurchase(SessionGatewayPurchase &purchase, const ContentSet &content);
    SessionHardwarePurchase prepareHardwarePurchase(HardwareKind category, std::uint32_t amount,
        const ContentSet &content, ScriptCancellation cancellation = {});
    void commitHardwarePurchase(SessionHardwarePurchase &purchase, const ContentSet &content,
        ScriptCancellation cancellation = {});
    SessionSoftwarePurchase prepareSoftwarePurchase(std::string_view offer, std::int32_t version,
        const ContentSet &content, ScriptCancellation cancellation = {});
    void commitSoftwarePurchase(SessionSoftwarePurchase &purchase, const ContentSet &content,
                                ScriptCancellation cancellation = {});
    void setHostDisplay(std::string_view address, std::uint64_t revision, unsigned expectedDisplay, unsigned display);
    // Null means denied. Unknown/stale saved identity rejects before rule execution.
    std::optional<SessionLinkRemoval> prepareLinkRemoval(std::size_t index, std::string_view address);
    // Recheck owner/revision/full saved list before one no-throw swap. Stale,
    // consumed or cancelled preparations cannot change live links.
    void commitLinkRemoval(SessionLinkRemoval &removal);
    SessionLinkDiscovery prepareCompanyPhoneLink(const CompanyContacts &source, CompanyContactRole role,
                                                 const ContentSet &content);
    SessionLinkDiscovery prepareDirectoryLink(std::string_view address, const ContentSet &content);
    std::vector<std::string> remoteCompanyLinks(const ContentSet &content);
    SessionLinkDiscovery prepareCompanyLink(std::string_view address, const ContentSet &content);
    void commitLinkDiscovery(SessionLinkDiscovery &change, const ContentSet &content);
    // Recheck restored state or save the prepared new state before replacing
    // live ownership. Failure retains both old live state and the preparation.
    // Cancellation is checked before commit; successful storage is not cancelled.
    SessionOpenResult publish(SessionOpening &opening, const ContentSet &content, ScriptCancellation cancellation = {});
    SessionOpenResult publishLogin(SessionOpening &opening, const ContentSet &content);
    SessionOpenResult recoverQuicksave(SessionOpening &opening, const TerminalSessionOpening &terminal,
                                     const ContentSet &content);
    // Destination preparation sees a completed copy; the active boot stays unchanged.
    SessionCompletion prepareCompletion(const ContentSet &content) const;
    // Save before transferring ownership. Failure retains both values for explicit retry.
    SessionPublication complete(SessionCompletion &completion, const SessionStorage &storage,
                                const ContentSet &content, ScriptCancellation cancellation = {});
    // Caller preflights login first. Save a disconnected copy, then retire the session.
    SessionPublication logoff(const SessionStorage &storage, const ContentSet &content,
                              ScriptCancellation cancellation = {});
private:
    SessionOpenResult publishOpening(SessionOpening &opening, const ContentSet &content,
                                    ScriptCancellation cancellation, const TerminalSessionOpening *terminal);
    friend class SessionMailSend;
    friend class SessionPersonalMailCancel;
    friend class SessionBankTransfer;
    enum class PublicationAccess { Session, Connection };
    struct PublicationScope {
        const GameSession *owner;
        std::uint64_t revision;
        std::optional<std::uint64_t> access;
        ScriptCancellation cancellation;
        bool matches(const GameSession &session) const noexcept;
    };
    PublicationScope publicationScope(PublicationAccess access, ScriptCancellation cancellation = {}) const;
    SessionBankTransfer prepareLoanChange(LoanOperation operation, const RemoteBankAccount &expected,
                                          std::int32_t amount, const ContentSet &content,
                                          ScriptCancellation cancellation);
    std::unique_ptr<SessionBankTransfer::Data> captureBankTransaction(ScriptCancellation cancellation);
    std::optional<RemoteBankAccount> readRemoteBankAccount(RemoteOperation operation);
    SessionLinkDiscovery prepareLinkDiscovery(std::optional<std::string> address, const ContentSet &content,
                                              std::string_view source);
    HostRecordView captureHostRecord(const SessionState &state, const SessionComputer &computer, std::size_t ordinal) const;
    SessionHostRecords prepareHostRecordsChange(const HostRecordView *view, const ContentSet &content,
                                                ScriptCancellation cancellation);
    class PasswordTask;
    TaskHandle addPasswordTask(const ContentSet &content, const FileData &program, bool dictionary,
                               Resources::Reader resources);
    class VoiceAnalyserTask;
    TaskHandle addVoiceAnalyserTask(const ContentSet &content, const FileData &program, const GatewayDefinitions &gateways);
    std::unique_ptr<FileTaskTargetCommit> prepareVoiceAnalyserTarget(TaskHandle handle,
        std::optional<std::string_view> address, std::int32_t memory, std::optional<FileTargetPosition> position);
    void requireSoftwareLaunch();
    const FileInstance *installedSoftwareFile(InstalledSoftwareSelection selection) const;
    std::optional<TaskHandle> startInstalledSoftware(const FileData &program, const ContentSet &content,
                                                     std::string locale, const GatewayDefinitions *gateways,
                                                     const TaskClock &launchClock, Resources::Reader resources);
    void startRevelationRelease(const ContentSet &content, std::uint32_t now);
    enum class CampaignTaskKind { None, Revelation, Faith };
    enum class CampaignTaskTrigger { Deferred, AfterTick };
    void serviceCampaignTask(TaskHandle handle, const CampaignTaskServices &services, CampaignTaskTrigger trigger);
    CampaignTaskResult dispatchCampaignTask(TaskHandle handle, const CampaignTaskServices &services,
                                            CampaignTaskTrigger trigger);
    static CampaignTaskKind pendingCampaignTaskKind(const Task &task);
    std::optional<SessionSecurityChange> prepareRevelationDestruction(TaskHandle handle, const ContentSet &content);
    std::optional<FaithOutcome> applyFaithTick(TaskHandle handle);
    class GatewayDeviceTask;
    TaskHandle addGatewayDeviceTask(GatewaySecurityDevice kind, const ContentSet &content, const FileData &program);
    class TraceTrackerTask;
    TaskHandle addTraceTrackerTask(const ContentSet &content, const FileData &program);
    class DefragTask;
    TaskHandle addDefragTask(const ContentSet &content, const FileData &program);
    class FileCopierTask;
    class DecrypterTask;
    class DecypherTask;
    TaskHandle addDecypherTask(const ContentSet &content, const FileData &program);
    class SecurityBypassTask;
    std::optional<TaskHandle> addSecurityBypassTask(const ContentSet &content, const FileData &program, SecurityBypassKind kind);
    void endSecurityBypasses(BypassConnectionEvent event) noexcept;
    class SecurityDisableTask;
    TaskHandle addSecurityDisableTask(const ContentSet &content, SecurityDisableKind kind, const FileData &program);
    TaskHandle addDecrypterTask(const ContentSet &content, const FileData &program);
    std::unique_ptr<FileTaskTargetCommit> prepareDecrypterTarget(TaskHandle handle,
        std::optional<std::string_view> address, std::int32_t memory, std::optional<FileTargetPosition> position);
    class AgentDirectoryTask;
    TaskHandle addAgentDirectoryTask(const ContentSet &content, const FileData &program);
    class IpLookupTask;
    class LanDiscoveryTask;
    TaskHandle addLanDiscoveryTask(const ContentSet &content, const FileData &program, LanDiscoveryKind kind);
    TaskHandle addIpLookupTask(const ContentSet &content, const std::string &title, float version, bool probe);
    class FileDeleterTask;
    template<class Tool> class LogToolTask;
    class LogModifierTask;
    TaskHandle addLogModifierTask(const ContentSet &content, const FileData &program);
    TaskHandle addLogUndeleterTask(const ContentSet &content, const FileData &program);
    TaskHandle addLogDeleterTask(const ContentSet &content, const FileData &program);
    template<class Tool>
    std::unique_ptr<LogToolTargetCommit> prepareLogToolTarget(TaskHandle handle,
        const LogBankReference &reference, LogSelection selection);
    std::unique_ptr<LogToolTargetCommit> prepareLogModifierTarget(TaskHandle handle,
        const LogBankReference &reference, LogSelection selection);
    TaskHandle addFileDeleterTask(const ContentSet &content, const FileData &program);
    std::unique_ptr<FileTaskTargetCommit> prepareFileDeleterTarget(TaskHandle handle,
        std::optional<std::string_view> address, std::int32_t memory, std::optional<FileTargetPosition> position);
    TaskHandle addFileCopierTask(const ContentSet &content, const FileData &program, const GatewayDefinitions &gateways);
    bool canTargetRetainedLanFileRow(std::uint32_t owner);
    bool canTargetRetainedLanLogRow(std::uint32_t owner);
    SessionConsoleChange prepareConsole(ConsoleRequest request, ScriptCancellation cancellation,
        std::optional<std::uint32_t> retainedLanOwner, const RetainedLanMenuChoice *choice);
    void prepareFileTaskTarget(SessionFileTarget &target, FileSelection selection,
                               std::optional<std::string_view> address);
    std::unique_ptr<FileTaskTargetCommit> prepareFileCopierTarget(TaskHandle handle,
                                                                    std::optional<std::string_view> address,
                                                                    std::int32_t memory,
                                                                    std::optional<FileTargetPosition> position);
    bool currentPasswordTarget(const std::shared_ptr<PasswordTargetState> &target) const;
    PasswordTarget openPasswordTarget(std::shared_ptr<PasswordTargetPresentation> view, PasswordTargetKind kind,
        std::shared_ptr<HighSecurityPresentation> child = {});
    bool targetPasswordTask(TaskHandle handle, const std::shared_ptr<PasswordTargetState> &target,
                            std::optional<std::string_view> name);
    void commitAccountRegistration(SessionAccountRegistration &change, SessionAccountRegistration::Service service,
                                   const ContentSet &content);
    bool currentAuthentication(const SessionAuthentication &authentication) const;
    void publishAuthentication(SessionAuthentication &authentication) noexcept;
    std::unique_ptr<SessionCriminalEdit::Data> captureCriminalEdit(ScriptCancellation cancellation);
    std::optional<SessionSecurityChange> prepareSystemFlags(SecurityDisableRequest request,
        const SecuritySystemState *toggle, ScriptCancellation cancellation);
    SessionHighSecurityChange prepareSecurityPageChange(std::shared_ptr<HighSecurityPresentation> view,
        ScriptCancellation cancellation, std::unique_ptr<SessionSecurityChange> seed = {});
    SessionHighSecurityChange prepareHighSecurityChange(std::shared_ptr<HighSecurityPresentation> view,
        ScriptCancellation cancellation, std::unique_ptr<SessionSecurityChange> seed = {});
    void prepareHighSecurityCapture(SessionHighSecurityChange &change, std::optional<SecurityChallengeKind> returnedChild,
        std::int32_t security, ScriptCancellation cancellation);
    const LanTopology *connectedLan() const noexcept;
    const LanNode *lanPageNode() const noexcept;
    const LanNode *lanPasswordPage() const noexcept;
    bool matchesLanSubnet(const LanNode &node) const;
    bool lanSubnetAllowed(const LanNode &node) const;
    void setHighSecurityRequirements(SessionState &snapshot, std::vector<SessionSecurityChallenge> requirements) const;
    void resetLanTraversal() noexcept;
    bool validLanPath(const LanTopology &lan, std::span<const std::uint32_t> path) const;
    bool publishLanArrival(std::vector<std::uint32_t> next, const LanNode &destination, LanArrival arrival,
                           const LanArrivalPreparation &prepare, LanNode *receiver = nullptr);
    bool currentCypherTarget(const std::shared_ptr<CypherTargetState> &target) const;
    bool currentCypherAuthentication(const SessionAuthentication &authentication) const;
    friend class DetachedWorldUpdate;
    bool currentSecurity(const SessionSecurityChange &change) const;
    std::size_t _revelationReleases = 0;
    class RevelationReleaseTask;
    std::optional<SessionSecurityChange> prepareGatewayReplacement(const ContentSet &content,
                                                                   std::optional<std::int64_t> revelationElapsed);
    const SessionSecuritySnapshot *boundSecurity() const;
    void validateSecurityPublication(const SessionSecurityChange &change);
    SessionPublication saveRetiringSecurity(SessionSecurityChange &change, const SessionStorage &storage,
                                            const ContentSet &content);
    void publishSecurity(SessionSecurityChange &change) noexcept;
    std::vector<std::int32_t> securityAccounts(const SessionState &state);
    std::vector<std::int32_t> securityAccounts(const SessionState &state, WorldAuthentication &authentication);
    SessionSecurityChange prepareSecurityReset(std::optional<std::int32_t> cursor, ScriptCancellation cancellation);
    void prepareComputerPublication(SessionSecurityChange &change, ScriptCancellation cancellation, bool reset);
    std::vector<std::string> preparePlayerDisconnect(SessionSecurityChange::Data &data,
                                                     SessionState &candidate, SecurityState current);
    enum class SecurityPreparation { SecurityOnly, WorldSnapshot, WorldUpdate };
    SessionSecurityChange prepareSecurity(SecurityEvent event, const SessionState &source, std::string login = {},
                                         SecurityPreparation preparation = SecurityPreparation::SecurityOnly,
                                         std::optional<std::int32_t> loginSecurity = {}, std::optional<std::uint32_t> now = {});
    void revokeAuthentication() noexcept;
    bool contactAccess(const ContentSet &content);
    std::unique_ptr<SessionState> _state;
    std::string _gameplayFingerprint;
    std::unique_ptr<SessionClock> _clock;
    std::unique_ptr<SessionAutosave> _autosave;
    std::unique_ptr<WorldLinkPolicy> _linkPolicy;
    std::unique_ptr<WorldAuthentication> _authentication;
    std::unique_ptr<SoftwareMarket> _market;
    std::unique_ptr<MissionBoardRule> _board;
    std::unique_ptr<MissionContactState> _missionContact;
    std::uint64_t _contactEpoch = 0;
    std::shared_ptr<SessionSecurity> _security;
    std::optional<SessionAuthentication> _remoteAccess;
    std::uint64_t _accessEpoch = 0;
    std::uint64_t _lanConnectionEpoch = 0;
    std::optional<std::uint32_t> _lanNode;
    std::optional<std::uint32_t> _lanRetainedPage;
    std::optional<std::uint32_t> _lanSpoof;
    bool _lanPasswordPending = false;
    bool _lanRadioRetained = false;
    int _lanRadioFrequency = 1600;
    std::vector<std::uint32_t> _lanPath;
    LanPursuit _lanPursuit;
    TutorialObservation _taskObservation;
    // Borrowed only during synchronous dispatch; observer tasks share its clock.
    const TaskClock *_taskDispatchClock = nullptr;
    std::optional<std::uint64_t> _failedDeferredCampaignRevision;
    // An active update retains this owner if a task callback resets the session.
    // Payloads borrow this GameSession, which must outlive the update call.
    std::shared_ptr<TaskRegistry> _tasks;
    std::uint64_t _revision = 0;
};
}
