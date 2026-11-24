// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/access_log.h"
#include <span>
#include <variant>

namespace HackerElite {
struct SessionCompanyWorld;
struct SessionState;
struct LogTraceContext {
    std::string destination;
    std::uint32_t date;
    std::int32_t skill, computerType, companyType;
};
enum class LogTraceOutcome { Origin, Follow, Gateway, Missing };
enum class LogRecoveryKind { Marker, Modified };
struct LogTraceRecovery {
    std::int32_t slot;
    LogRecoveryKind kind;
    bool changed;
    bool operator==(const LogTraceRecovery &) const = default;
};
enum class LogTraceRejectionReason { SourceUnavailable, ComputerSkill, CompanySkill };
struct LogTraceRejection {
    std::int32_t slot;
    LogTraceRejectionReason reason;
    bool operator==(const LogTraceRejection &) const = default;
};
struct LogTraceStep {
    AccessLogBank bank;
    LogTraceOutcome outcome;
    std::int32_t slot = -1;
    std::string next;
    std::vector<LogTraceRecovery> recoveries;
    std::vector<LogTraceRejection> rejected;
};
enum class LogTraceStop { Origin, Gateway, Missing, ComputerUnavailable, CompanyUnavailable, BankUnavailable, Cycle, DepthLimit };
struct LogTraceObservation {
    std::string bank, destination;
    LogTraceOutcome outcome;
    std::int32_t slot;
    std::string next;
    std::vector<LogTraceRecovery> recoveries;
    std::vector<LogTraceRejection> rejected;
};
struct LogTraceBank {
    std::string address;
    AccessLogBank bank;
};
struct LogTraceCandidate {
    LogTraceStop stop;
    std::string endpoint, stoppedAt;
    // Changed banks only, including recoveries preceding an unsuccessful lookup.
    std::vector<LogTraceBank> banks;
    std::vector<LogTraceObservation> steps;
};
struct LogTracePerson {
    std::string name, localHost;
};
struct LogTraceClear {
    std::int32_t slot;
    bool visibleChanged, originalChanged;
};
struct LogTraceLookup {
    std::int32_t slot;
    LogTraceStop stop;
    std::string endpoint, stoppedAt;
    std::vector<LogTraceObservation> steps;
};
struct LogTraceUnattributed { std::int32_t slot; };
using LogTraceAttemptObservation = std::variant<LogTraceRecovery, LogTraceClear, LogTraceLookup, LogTraceUnattributed>;
enum class LogTraceAttemptStop { Attributed, Exhausted, ComputerUnavailable, BankUnavailable };
struct LogTraceAttempt {
    LogTraceAttemptStop stop;
    // Index into the captured people; -1 without attribution.
    std::int32_t person = -1, slot = -1;
    std::vector<LogTraceBank> banks;
    std::vector<LogTraceAttemptObservation> observations;
};
// ContentSet outlives this owner. Other inputs are borrowed for a synchronous
// call. The caller supplies a stable snapshot and owns checked publication.
// Results are private candidates, never live edits.
class LogTraceRule {
  public:
    static constexpr std::size_t maxDepth = 256;
    explicit LogTraceRule(const ContentSet &content, ScriptCancellation cancellation = {});
    LogTraceStep step(const AccessLogBank &bank, const LogTraceContext &context,
                      std::span<const std::string> computers);
    LogTraceCandidate trace(const SessionCompanyWorld &world, std::string bank, std::string destination,
                            std::uint32_t date, std::int32_t skill);
    LogTraceCandidate trace(const SessionState &state, std::string source, std::string destination,
                            std::uint32_t date, std::int32_t skill);
    // People retain native creation order, including Player and mailbox people.
    LogTraceAttempt attempt(const SessionCompanyWorld &world, std::span<const LogTracePerson> people,
                            std::size_t suspect, std::string target, std::int32_t skill);
    // Captures every canonical actor. The result's person index refers to the
    // borrowed state's actorWorld order; no live authority or edits are granted.
    LogTraceAttempt attempt(const SessionState &state, std::string_view suspect,
                            std::string target, std::int32_t skill);
    bool checkActive();
    const std::string &provider() const { return _provider; }
  private:
    LogTraceCandidate tracePrepared(const SessionCompanyWorld &world, std::span<const std::string> computers,
                                    std::string bank, std::string destination, std::uint32_t date, std::int32_t skill,
                                    const SessionState *locations = nullptr);
    LogTraceAttempt attemptPrepared(const SessionCompanyWorld &world, std::span<const LogTracePerson> people,
                                    std::size_t suspect, std::string target, std::int32_t skill, const SessionState *locations);
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    std::string _provider;
    bool _failed = false;
};
std::string_view logTraceStopName(LogTraceStop stop) noexcept;
} // namespace HackerElite
