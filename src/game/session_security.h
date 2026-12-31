// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "game/world_security.h"
#include "game/session_mail.h"
#include "game/bank_loan_interest.h"
#include "game/mission_generation.h"
#include "game/mission_expiry.h"
#include "game/security_reset.h"
#include "game/access_log_rule.h"
#include "game/console_operation.h"
#include "game/npc_mission_attempt.h"
#include "game/npc_mission_dispatch.h"
#include "resources/resources.h"
#include <map>
#include <span>

namespace HackerElite {
class GameSession;
class DetachedWorldUpdate;
SessionState prepareWorldSchedule(const ContentSet &content, const SessionState &state, bool newWorld,
                                 ScriptCancellation cancellation = {});
enum class SecurityCaughtOutcome { None, Disconnect };
struct SessionSecuritySnapshot {
    SecurityState progress;
    std::int32_t remaining;
};
// Indices refer to the current target's captured system order. The span is
// borrowed only during preparation; flags and trace state publish together.
struct SecurityDisableRequest {
    std::span<const std::size_t> systems;
    bool trace = false;
};
class SessionSecurity {
  public:
    SessionSecurity(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation,
                    Resources::Reader resources = {});
    ~SessionSecurity();
    void cancel() noexcept;
    // Internal opening dispatch. The caller owns an unpublished, disconnected candidate.
    void warmUp(SessionState &state, const CompanyWorldSource &source);
    void advanceOpening(SessionState &state);
    void advanceOpening(SessionState &state, const CompanyWorldSource &source);

  private:
    friend class GameSession;
    friend class SessionSecurityChange;
    friend class DetachedWorldUpdate;
    SessionSecurity(const ContentSet &content, ScriptCancellation cancellation, Resources::Reader resources,
                    std::string bank, std::optional<SessionInitializedWorld> initialized);
    void logTraceRetirement(std::string_view reason, std::uint32_t date) const noexcept;
    void connectionChanged() noexcept;
    MailDispatch prepareRecipients(const SessionState &state, const MissionGenerationSource &source,
                                   std::optional<std::span<const MailRecipient>> recipients = {});
    enum class ConnectedPreparation { Skip, Prepare, DeclinedRequired };
    ConnectedPreparation admitConnectedPreparation(const SessionState &state, bool activity, bool monitor);
    void sweepOpening(SessionState &state, std::uint32_t next, const CompanyWorldSource &source,
                      LoanInterestAccounts interestAccounts);
    struct EventEffects {
        bool reset = false, legal = false;
        bool generated = false, npcCaught = false, npcBorn = false, companyGrowth = false;
        bool agedComputerLogs = false;
        PlotEffects plot{};
        std::vector<NpcAttemptObservation> npcAttempts;
        std::vector<NpcDispatchObservation> npcDispatches;
        std::vector<std::uint32_t> expiredFines, expiredContributions;
        std::size_t fineRequests = 0;
        std::string fineExpiryProvider;
        void recordFineExpiryProvider(const std::string &provider) {
            if (fineExpiryProvider.empty()) fineExpiryProvider = provider;
            else if (fineExpiryProvider != provider) fineExpiryProvider = "multiple";
        }
    };
    class ScheduledDispatch;
    std::span<const SecuritySystemState> connectedEventSystems(const SessionState &candidate) const;
    EventEffects prepareEvents(SessionState &after, std::vector<SecurityBreachObservation> &breaches,
                               const CaughtPlayerDisconnect &disconnectPlayer, const CompanyWorldSource *openingSource = nullptr,
                               LoanInterestAccounts interestAccounts = LoanInterestAccounts::Registered);
    std::optional<SecurityComputer> prepareDescription(const SessionComputer &before, const SessionComputer &after);
    struct PreparedReset {
        struct LogWrite {
            std::size_t computer;
            std::string address;
            std::optional<AccessLogBank> before;
            AccessLogBank bank;
        };
        std::vector<LogWrite> logs;
        std::vector<SecurityBreachObservation> observations;
        std::vector<std::string> lostLogins;
        SessionRandomState seedBefore, seedAfter;
        bool attemptedHack = false;
    };
    PreparedReset prepareResetEffects(SessionState &after, std::optional<std::int32_t> cursor,
                                      std::span<const std::int32_t> accounts, WorldSchedule *schedule,
                                      const SecurityResetSource *eventSource,
                                      std::string_view target);
    void completeReset(SessionState &after, PreparedReset &prepared, std::vector<SecurityBreachObservation> *breaches);
    std::vector<std::string> prepareReset(SessionState &after, std::optional<std::int32_t> cursor,
                                        std::span<const std::int32_t> accounts = {},
                                        std::vector<SecurityBreachObservation> *breaches = nullptr,
                                        WorldSchedule *schedule = nullptr, const SecurityResetSource *eventSource = nullptr,
                                        std::string_view target = securityResetTarget);
    struct Connection;
    ScriptCancellation _cancellation;
    WorldSecurity _rule;
    const ContentSet *_content;
    SessionMail _mail;
    // The same terms instance serves interest and the bank account view. Retained
    // world commands keep both rules alive; destruction retires interest first.
    BankLoanTerms _loanTerms;
    BankLoanInterest _interest;
    MissionGeneration _generation;
    MissionExpiry _expiry;
    SecurityResetRule _reset;
    AccessLogRule _logs;
    ConsoleRule _console;
    Resources::Reader _resources;
    std::string _bank;
    std::optional<SessionInitializedWorld> _initializedWorld;
    InitializedSecurityFacts initializedFacts(std::string_view address) const;
    std::map<std::string, std::optional<SecurityComputer>, std::less<>> _computers;
    struct ConnectedAdmission;
    std::unique_ptr<ConnectedAdmission> _connectedAdmission;
    std::unique_ptr<Connection> _connection;
    std::uint64_t _epoch = 0;
};
// Owns the before/after snapshots used by presentation preflight. The GameSession
// outlives this command. A move consumes it; commit rechecks its captured inputs.
class SessionSecurityChange {
  public:
    SessionSecurityChange(SessionSecurityChange &&) noexcept;
    SessionSecurityChange &operator=(SessionSecurityChange &&) noexcept;
    ~SessionSecurityChange();
    SessionSecurityChange(const SessionSecurityChange &) = delete;
    SessionSecurityChange &operator=(const SessionSecurityChange &) = delete;
    const SessionState *preview() const noexcept;
    const SessionState &state() const;
    // Reports scheduled dispatch. System changes also retain complete-world guards.
    bool dispatchesWorld() const;
    bool caught() const;
    bool lanAlarm() const;
    bool revokesAuthentication() const;
    std::uint32_t completedMissions() const;
    std::span<const PlotMailDelivery> personalMailDeliveries() const;
    SecurityCaughtOutcome outcome() const;
    const std::vector<std::int32_t> &accounts() const;
    const std::vector<std::string> &lostLogins() const;

  private:
    friend class GameSession;
    friend class DetachedWorldUpdate;
    struct Data;
    explicit SessionSecurityChange(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};
// A disconnected, bundled-rule world tick can be evaluated with private Lua
// instances. Capture and reattach run on the live owner's thread.
class DetachedWorldUpdate {
public:
    static std::optional<DetachedWorldUpdate> capture(GameSession &session);
    DetachedWorldUpdate(DetachedWorldUpdate &&) noexcept;
    ~DetachedWorldUpdate();
    DetachedWorldUpdate(const DetachedWorldUpdate &) = delete;
    DetachedWorldUpdate &operator=(const DetachedWorldUpdate &) = delete;
    SessionSecurityChange evaluate(std::uint32_t now, ScriptCancellation cancellation) &&;
    static bool reattach(GameSession &session, SessionSecurityChange &change);

private:
    struct Data;
    explicit DetachedWorldUpdate(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};
} // namespace HackerElite
