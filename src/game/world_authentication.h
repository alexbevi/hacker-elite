// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"

namespace HackerElite {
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
    OpenConsole
};
std::string_view remoteOperationName(RemoteOperation operation);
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
// Selected game policy. Its registered-agent inputs come from the actual saved
// profile, never from display text or the known-code convenience list.
class WorldAuthentication {
  public:
    explicit WorldAuthentication(const ContentSet &content, ScriptCancellation cancellation = {});
    WorldAuthentication(const WorldAuthentication &) = delete;
    WorldAuthentication &operator=(const WorldAuthentication &) = delete;
    std::optional<RemotePrincipal> authenticate(std::string_view address, std::string_view name, std::string_view code,
                                                std::string_view registeredName, std::string_view registeredCode);
    // Read-only account data for a tool, not an authentication grant.
    std::optional<RemoteCredential> credential(std::string_view address, std::string_view name,
                                               std::string_view registeredName, std::string_view registeredCode);
    bool permits(std::string_view address, const RemotePrincipal &principal, RemoteOperation operation);
    bool checkActive();

  private:
    void fail();
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    std::optional<RemotePrincipal> _pending;
    std::optional<RemoteCredential> _credential;
    enum class Phase { Idle, Authenticate, Credential };
    Phase _phase = Phase::Idle;
    bool _failed = false, _emitted = false;
};
} // namespace HackerElite
