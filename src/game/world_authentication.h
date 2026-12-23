// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
enum class ConnectionOutcome { Allowed, Offline, Private };
enum class RemoteOperation {
    ReadNews,
    ListMissions,
    PurchaseSoftware,
    PurchaseHardware,
    ExchangeGateway,
    ReadRankings,
    ReadHelp,
    AdministerHost,
    ListFiles,
    ReadLogs,
    OpenConsole,
    ReadRecords,
    ListLinks,
    ReadBankAccount,
    ManageBankAccount,
    ReadBankStatement,
    BrowseStocks,
    TradeStocks,
    BrowseProjectNotes,
    BrowseGames,
    BrowsePersonalComputer,
    ReadCampaignVersions
};
std::string_view remoteOperationName(RemoteOperation operation);
std::optional<RemoteOperation> remoteOperation(std::string_view name);
struct RemotePrincipal {
    std::string name;
    std::int32_t security;
    bool operator==(const RemotePrincipal &) const = default;
};
struct RemoteCredential {
    std::string name, code;
    std::int32_t security, difficulty;
    bool operator==(const RemoteCredential &) const = default;
};
struct VoicePhoneFacts {
    std::string address, name;
    std::int32_t voice;
    bool answered;
};
// Captures the named ordinary person's voice/status without changing the session.
VoicePhoneFacts prepareVoicePhone(const ContentSet &content, const SessionState &state,
                                  std::string_view address, ScriptCancellation cancellation = {});
// An owned child identity candidate, not a live grant or parent completion.
std::optional<RemotePrincipal> identifyVoice(const ContentSet &content, const SessionState &state,
                                            std::string_view address, std::string_view sampleName,
                                            ScriptCancellation cancellation = {});
// Selected connection/account/challenge/permission policy. Canonical facts and initialized
// roles are copied. Legacy profile adapters apply only to an unknown phase.
// Neither display text nor known-code convenience strings supply account records.
class WorldAuthentication {
  public:
    explicit WorldAuthentication(const ContentSet &content, ScriptCancellation cancellation = {},
                                 const SessionCompanyWorld *world = nullptr,
                                 const SessionInitializedWorld *initialized = nullptr,
                                 const SessionCriminalDatabase *criminal = nullptr);
    WorldAuthentication(const WorldAuthentication &) = delete;
    WorldAuthentication &operator=(const WorldAuthentication &) = delete;
    std::optional<RemotePrincipal> authenticate(std::string_view address, std::string_view name, std::string_view code,
                                                std::string_view registeredName, std::string_view registeredCode);
    // Read-only account data for a tool, not an authentication grant.
    std::optional<RemoteCredential> credential(std::string_view address, std::string_view name,
                                               std::string_view registeredName, std::string_view registeredCode);
    // A selected child identity. The session binds the count to a live C++ grid.
    std::optional<RemotePrincipal> cypher(std::string_view address, unsigned unlocked,
                                           std::optional<std::int32_t> difficulty = {});
    std::optional<RemotePrincipal> password(std::string_view address, std::string_view code,
                                            const SessionPasswordChallenge *challenge = nullptr);
    bool permits(std::string_view address, const RemotePrincipal &principal, RemoteOperation operation,
                 std::optional<LanNodeKind> lanSite = {});
    struct Endpoint { std::string_view location, computer; };
    ConnectionOutcome connection(Endpoint destination, Endpoint source);
    ConnectionOutcome connection(std::string_view address, std::string_view sourceAddress) {
        return connection({address, address}, {sourceAddress, sourceAddress});
    }
    bool checkActive();
    // Capture account/security authority, including the full TYPE-8 record bank.
    // Other computer families exclude mutable data-record content.
    // External account/metadata/security/role changes invalidate this authority.
    bool matchesWorld(const std::optional<SessionCompanyWorld> &world,
                      const std::optional<SessionInitializedWorld> &initialized = {},
                      const std::optional<SessionCriminalDatabase> &criminal = {}) const;

  private:
    friend class GameSession;
    static SessionCompanyWorld captureWorld(const SessionCompanyWorld &world);
    // Only a checked session transaction may adopt prepared facts. Its caller
    // preserves or revokes grants according to the fields being changed.
    void commitWorld(std::optional<SessionCompanyWorld> &world) noexcept;
    void fail();
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    std::optional<RemotePrincipal> _pending;
    std::optional<RemoteCredential> _credential;
    std::optional<SessionCompanyWorld> _world;
    std::optional<SessionInitializedWorld> _initialized;
    std::optional<SessionCriminalDatabase> _criminal;
    std::string_view _role;
    const SessionComputer *_computer = nullptr;
    const SessionPasswordChallenge *_password = nullptr;
    std::optional<std::int32_t> _cypherDifficulty;
    std::vector<SessionComputerAccount> _accounts;
    void selectComputer(std::string_view address);
    enum class Phase { Idle, Authenticate, Credential, Permits, Connection, Cypher, Password };
    Phase _phase = Phase::Idle;
    bool _failed = false, _emitted = false;
};
} // namespace HackerElite
