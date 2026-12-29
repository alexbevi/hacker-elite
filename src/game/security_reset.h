// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/record_bank.h"
#include "game/all_deletion_news.h"
#include "game/computer_destruction_news.h"
#include "game/world_security.h"
#include "game/access_log.h"
#include "game/trace_admission.h"
#include <functional>
#include <optional>
#include <span>
#include <variant>

namespace HackerElite {
inline constexpr std::string_view securityResetTarget = "hacker-elite:world.security-reset";
struct SecurityResetAccount {
    RecordId id;
    std::string name;
};
struct SecurityDeletionFacts {
    bool pending;
    std::string company;
    std::int32_t recentHacks;
    std::uint32_t date;
};
struct SecurityResetComputer {
    // Read-only disconnect adapters can leave the unmodeled raw name empty.
    // Name queries/comparisons reject that unknown observation.
    std::string address, name, role;
    std::int32_t type;
    bool running, writable;
    std::vector<SecuritySystemState> systems;
    std::vector<SecurityResetAccount> accounts;
    std::optional<AccessLogBank> logs{};
    std::optional<SecurityDeletionFacts> deletion{};
    std::optional<float> revelationVersion{};
    ComputerDestructionNewsInput destructionReport(SessionRandomState seed) const {
        const auto &files = deletion.value();
        return {files.date, seed, address, files.company, name, files.pending};
    }
};
struct SecurityResetMission {
    std::uint32_t type;
    std::string target;
};
struct SecurityResetHop {
    std::optional<std::size_t> computer;
    std::int32_t account = -1;
};
struct SecurityPasswordChange {
    std::size_t computer;
    RecordId record;
    std::string password;
    bool operator==(const SecurityPasswordChange &) const = default;
};
struct SecurityEnableChange {
    std::size_t computer, system;
    bool operator==(const SecurityEnableChange &) const = default;
};
struct SecurityLogChange {
    std::size_t computer;
    AccessLogBank bank;
    bool operator==(const SecurityLogChange &) const = default;
};
enum class SecurityLogCopies { Visible, Paired };
struct SecurityLogFlag {
    std::size_t computer;
    std::int32_t slot, previousVisible, previousOriginal, value;
    SecurityLogCopies copies;
    bool operator==(const SecurityLogFlag &) const = default;
};
struct SecurityLogUnavailable {
    std::size_t computer;
    bool operator==(const SecurityLogUnavailable &) const = default;
};
struct SecurityHackAdmission {
    std::size_t computer;
    std::int32_t slot;
    TraceAdmissionResult result;
    bool operator==(const SecurityHackAdmission &) const = default;
};
struct SecurityDeletionNews {
    std::size_t computer;
    SessionNews news;
    std::string provider;
    bool operator==(const SecurityDeletionNews &) const = default;
};
enum class SecurityRecoveryStep { Report, Restart, Untrack, Notify, ClearInfection, AcknowledgeDeletion };
struct SecurityComputerRecovery {
    std::size_t computer;
    std::optional<SessionNews> news;
    std::string provider;
    std::vector<SecurityRecoveryStep> steps;
    bool infected;
    bool operator==(const SecurityComputerRecovery &) const = default;
};
using SecurityBreachObservation = std::variant<SecurityLogFlag, SecurityLogUnavailable, SecurityHackAdmission,
    SecurityDeletionNews, SecurityComputerRecovery>;
struct SecurityResetCandidate {
    std::vector<SecurityPasswordChange> passwords;
    std::vector<SecurityEnableChange> enabled;
    std::vector<std::size_t> lostLogins;
    SessionRandomState randomSeed;
    std::vector<SecurityLogChange> logs{};
    std::vector<SecurityBreachObservation> observations{};
    bool operator==(const SecurityResetCandidate &) const = default;
};
struct SecurityBreachRequest {
    std::size_t computer;
    std::int32_t slot;
    const AccessLog &incident;
    SessionRandomState randomSeed;
    // Password/system writes preceding this request. Log-bank edits are returned
    // once with the final candidate; admission does not query those banks.
    const SecurityResetCandidate &prefix;
};
struct SecurityDeletionRequest {
    std::size_t computer;
    std::string_view category;
    const SecurityResetCandidate &prefix;
};
struct SecurityRecoveryRequest {
    SessionRandomState randomSeed;
    const SecurityResetCandidate &prefix;
};
using SecurityDeletionCallback = std::function<SessionNews(const SecurityDeletionRequest &)>;
using SecurityBreachCallback = std::function<TraceAdmissionResult(const SecurityBreachRequest &)>;
using SecurityRecoveryCallback = std::function<SessionRandomState(const SecurityRecoveryRequest &)>;
// Callbacks and captured facts are borrowed only for one synchronous query.
// Runtime callers must supply a source whose backing resources are still owned.
using SecurityResetSource = std::function<std::vector<std::uint8_t>(std::string_view)>;
class SecurityResetRule {
  public:
    explicit SecurityResetRule(const ContentSet &content, ScriptCancellation cancellation = {},
                               std::string_view target = securityResetTarget);
    SecurityResetRule(const SecurityResetRule &) = delete;
    SecurityResetRule &operator=(const SecurityResetRule &) = delete;
    SecurityResetCandidate sweep(std::span<const SecurityResetComputer> computers, SessionRandomState seed,
        const SecurityResetSource &source = {}, std::span<const SecurityResetMission> missions = {},
        const SecurityBreachCallback &breach = {}, const SecurityDeletionCallback &deletion = {},
        const SecurityRecoveryCallback &recover = {});
    SecurityResetCandidate disconnect(std::span<const SecurityResetComputer> computers,
        std::span<const SecurityResetHop> route, std::int32_t cursor, SessionRandomState seed,
        const SecurityResetSource &source = {});
    SecurityResetCandidate changeCodes(std::span<const SecurityResetComputer> computers,
        std::size_t computer, SessionRandomState seed, const SecurityResetSource &source = {});
    std::uint32_t nextDeadline(std::uint32_t date, bool initial = false);
    bool checkActive();
    void cancel() noexcept { _failed = true; }
    const std::string &provider() const { return _provider; }

  private:
    enum class Operation { Sweep, Disconnect, ChangeCodes };
    SecurityResetCandidate prepare(Operation operation, std::span<const SecurityResetComputer> computers,
        std::span<const SecurityResetHop> route, std::int32_t cursor, SessionRandomState seed,
        const SecurityResetSource &source, std::span<const SecurityResetMission> missions = {},
        const SecurityBreachCallback &breach = {}, const SecurityDeletionCallback &deletion = {},
        const SecurityRecoveryCallback &recover = {});
    const ContentSet *_content;
    std::string _target;
    std::string _provider;
    ScriptCancellation _cancellation;
    bool _failed = false;
    bool _offlineRecovery = false;
    bool _infectedRecovery = false;
    bool _scriptedRecovery = false;
    bool _orderedRecovery = false;
};
} // namespace HackerElite
