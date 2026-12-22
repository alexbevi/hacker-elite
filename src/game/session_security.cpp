// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_security.h"
#include "game/session_start_date.h"
#include "game/player_financial.h"
#include "game/plot.h"
#include "scripts/program.h"
#include "debug/log.h"
#include "game/game_session.h"
#include "resources/gateway_definitions.h"
#include <bit>
#include "game/access_codes.h"
#include "game/high_security.h"
#include "game/gateway_seizure.h"
#include "game/obituary.h"
#include "game/bank_robbery_outcome.h"
#include "game/person_legal.h"
#include "game/fine_expiry.h"
#include "game/membership_fee.h"
#include "game/caught_immediate.h"
#include "game/caught_legal.h"
#include "game/company_world.h"
#include "game/company_stock.h"
#include "game/computer_activity.h"
#include "game/game_date.h"
#include "game/game_date_text.h"
#include "game/session_creation.h"
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <limits>
#include <type_traits>

namespace HackerElite {
namespace {
class WorldDispatchTiming {
    using Clock = std::chrono::steady_clock;

public:
    explicit WorldDispatchTiming(std::string_view stage) : _stage(stage) {
        if (Debug::enabled(Debug::Component::World, 2)) _started = Clock::now();
    }
    ~WorldDispatchTiming() {
        if (!_started) return;
        const auto elapsed = Clock::now() - *_started;
        if (elapsed < std::chrono::milliseconds(25)) return;
        HE_DEBUG(2, Debug::Component::World, "Slow world dispatch stage=%.*s elapsed-us=%lld",
            static_cast<int>(_stage.size()), _stage.data(),
            static_cast<long long>(std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count()));
    }

private:
    std::string_view _stage;
    std::optional<Clock::time_point> _started;
};
template<class T>
void checkAppend(const std::vector<T> &live, const std::vector<T> &after) {
    if (after.size() < live.size() || after.size() > live.capacity())
        throw std::runtime_error("World publication exceeds stable owner storage");
}
template<class T>
void appendOwners(std::vector<T> &live, std::vector<T> &after) noexcept {
    static_assert(std::is_nothrow_move_constructible_v<T>);
    // Capacity is checked during preparation and again before publication.
    for (auto i = live.size(); i < after.size(); ++i) live.push_back(std::move(after[i]));
}
void checkWorldOwners(const SessionState &live, const SessionState &after) {
    checkAppend(live.hosts, after.hosts);
    const auto presence = [](const auto &a, const auto &b) {
        if (bool(a) != bool(b)) throw std::runtime_error("World publication replaced a world domain");
    };
    presence(live.companyWorld, after.companyWorld);
    presence(live.population, after.population);
    presence(live.npcWorld, after.npcWorld);
    presence(live.actorWorld, after.actorWorld);
    if (live.companyWorld) {
        checkAppend(live.companyWorld->companies, after.companyWorld->companies);
        checkAppend(live.companyWorld->computers, after.companyWorld->computers);
    }
    if (live.population) checkAppend(live.population->people, after.population->people);
    if (live.npcWorld) checkAppend(live.npcWorld->people, after.npcWorld->people);
    if (live.actorWorld) {
        checkAppend(live.actorWorld->order, after.actorWorld->order);
        checkAppend(live.actorWorld->mailboxes, after.actorWorld->mailboxes);
    }
}
bool hasRecipientMail(const SessionState &state) {
    const auto incoming = [](const auto &owner) { return owner.incomingMail && !owner.incomingMail->messages.empty(); };
    return (state.mail && !state.mail->pending.empty()) ||
        (state.population && std::ranges::any_of(state.population->people, incoming)) ||
        (state.actorWorld && std::ranges::any_of(state.actorWorld->mailboxes, incoming));
}
const char *securityEventName(SecurityEvent event) noexcept {
    switch (event) {
    case SecurityEvent::Connect: return "connect";
    case SecurityEvent::PasswordTarget: return "password-target";
    case SecurityEvent::LogTarget: return "log-target";
    case SecurityEvent::Login: return "login";
    case SecurityEvent::Update: return "update";
    case SecurityEvent::EndTrace: return "end-trace";
    case SecurityEvent::Disconnect: return "disconnect";
    case SecurityEvent::TraceRequest: return "trace-request";
    case SecurityEvent::SystemsChanged: return "systems-changed";
    case SecurityEvent::MonitorUpdate: return "monitor-update";
    case SecurityEvent::TraceUpdate: return "trace-update";
    }
    return "unknown";
}
void logStoppedTrace(const SessionSecuritySnapshot &snapshot, std::span<const std::string> route,
                     std::uint32_t date, std::string_view reason) noexcept {
    HE_DEBUG(1, Debug::Component::Tracing,
             "Active trace stopped target=%s progress=%d/%zu game-date=%u reason=%.*s",
             route.empty() ? "none" : route.back().c_str(), snapshot.progress.cursor,
             route.empty() ? 0 : route.size() - 1, date, static_cast<int>(reason.size()), reason.data());
}
constexpr std::string_view recentHackTarget = "org.hackerelite.base:world.recent-hacks";

std::unique_ptr<BehaviorInstance> activateRecentHacks(const ContentSet &content,
        std::vector<ScriptHostFunction> hosts, ScriptCancellation cancellation) {
    const auto selected = content.behavior(recentHackTarget);
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *name, std::vector<ScriptKind> arguments, ScriptKind result) {
        const auto at = exports.find(name);
        return at != exports.end() && at->second.arguments == arguments && at->second.result == result;
    };
    using enum ScriptKind;
    if (!selected.requirements.contains("recent-hacks-v1") || selected.declaration.stateSchema || exports.size() != 2 ||
        !matches("next_deadline", {Integer, Integer, Integer, Integer, Boolean}, Integer) ||
        !matches("update", {Integer, Integer, Integer, Integer}, Nil))
        throw std::runtime_error("Invalid recent-hack rule contract");
    return content.activate(recentHackTarget, std::move(hosts), std::move(cancellation));
}

std::int32_t recentHackInteger(const ScriptValue &input) {
    const auto value = std::get<std::int64_t>(input);
    if (value < INT32_MIN || value > INT32_MAX) throw std::runtime_error("Invalid recent-hack rule integer");
    return static_cast<std::int32_t>(value);
}

std::uint32_t recentHackDeadline(const ContentSet &content, std::uint32_t date, bool initial,
                                ScriptCancellation cancellation) {
    bool invoking = false;
    auto rule = activateRecentHacks(content, {{"date", std::vector(6, ScriptKind::Integer), ScriptKind::Integer,
        [&](std::span<const ScriptValue> args) -> ScriptValue {
            if (!invoking) throw std::runtime_error("Recent-hack date requires a deadline invocation");
            const auto chosen = GameDate::fromFields({recentHackInteger(args[0]), recentHackInteger(args[1]),
                recentHackInteger(args[2]), recentHackInteger(args[3]), recentHackInteger(args[4]), recentHackInteger(args[5])});
            if (!chosen) throw std::runtime_error("Invalid recent-hack deadline date");
            return std::int64_t(chosen->seconds());
        }}}, cancellation);
    const auto fields = GameDate(date).fields();
    const std::array<ScriptValue, 5> args{std::int64_t(date), std::int64_t(fields.year), std::int64_t(fields.month),
        std::int64_t(fields.day), initial};
    invoking = true;
    const auto next = std::get<std::int64_t>(rule->invoke("next_deadline", args, cancellation));
    if (next <= date || next > UINT32_MAX) throw std::runtime_error("Recent-hack deadline did not advance");
    return static_cast<std::uint32_t>(next);
}

void updateRecentHacks(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) {
    if (!candidate.companyWorld) throw std::runtime_error("Recent-hack update requires canonical computers");
    bool invoking = false;
    std::optional<RecentHacks> after;
    auto rule = activateRecentHacks(content, {{"counters", std::vector(3, ScriptKind::Integer), ScriptKind::Nil,
        [&](std::span<const ScriptValue> args) -> ScriptValue {
            if (!invoking || after) throw std::runtime_error("Recent-hack update requires one set of counters");
            after = RecentHacks{recentHackInteger(args[0]), recentHackInteger(args[1]), recentHackInteger(args[2])};
            return {};
        }}}, cancellation);
    const std::int64_t day = GameDate(candidate.date).fields().day;
    invoking = true;
    for (const auto &computer : candidate.companyWorld->computers) {
        auto host = std::ranges::find(candidate.hosts, computer.address, &SessionHost::address);
        if (host == candidate.hosts.end()) throw std::runtime_error("Recent-hack computer has no canonical host");
        const auto &before = host->recentHacks;
        const std::array<ScriptValue, 4> args{day, std::int64_t(before.recent), std::int64_t(before.currentPeriod),
            std::int64_t(before.previousPeriod)};
        after.reset();
        rule->invoke("update", args, cancellation);
        if (!after) throw std::runtime_error("Recent-hack rule omitted counters");
        host->recentHacks = *after;
    }
}
}
SessionState prepareWorldSchedule(const ContentSet &content, const SessionState &state, bool newWorld,
                                 ScriptCancellation cancellation) {
    if (cancellation && cancellation->load()) throw std::runtime_error("World schedule preparation cancelled");
    state.validate(content);
    if (!state.loanInterestNext || !state.missionBoard)
        throw std::runtime_error("World schedule requires prepared interest and board facts");
    auto result = state;
    if (!result.worldSchedule) result.worldSchedule.emplace();
    const auto has = [&](WorldEventKind kind) {
        return result.worldSchedule->firstDeadline(kind).has_value();
    };
    if (!has(WorldEventKind::CompanyGrowth) && companyGrowthFactsKnown(state))
        result.worldSchedule->insert(WorldEventKind::CompanyGrowth, companyGrowthDeadline(content, state.date, newWorld, cancellation));
    if (state.companyWorld && !has(WorldEventKind::MissionGeneration)) {
        MissionGeneration generation(content, cancellation);
        result.worldSchedule->insert(WorldEventKind::MissionGeneration, generation.nextDeadline(state.date, newWorld));
    }
    if (!has(WorldEventKind::SecurityReset)) {
        SecurityResetRule reset(content,cancellation);
        result.worldSchedule->insert(WorldEventKind::SecurityReset,reset.nextDeadline(state.date,newWorld));
    }
    if (!result.worldSchedule->missionDueEnabled.has_value()) {
        const auto deadline = fineExpiryInitialDeadline(content, state.date, newWorld, cancellation);
        result.worldSchedule->missionDueEnabled = deadline.has_value();
        if (deadline) result.worldSchedule->insert(WorldEventKind::MissionDueCheck, *deadline);
    }
    if (state.companyWorld && !has(WorldEventKind::RecentHackCheck))
        result.worldSchedule->insert(WorldEventKind::RecentHackCheck, recentHackDeadline(content, state.date, true, cancellation));
    if (state.npcWorld && !has(WorldEventKind::NpcMissionDispatch)) {
        NpcMissionDispatchRule dispatch(content,cancellation);
        result.worldSchedule->insert(WorldEventKind::NpcMissionDispatch,dispatch.nextDeadline(state.date,newWorld));
    }
    if (!has(WorldEventKind::MembershipFee) && membershipFeeFactsKnown(state))
        result.worldSchedule->insert(WorldEventKind::MembershipFee, membershipFeeDeadline(content, state.date, true, cancellation));
    if (!has(WorldEventKind::OfferExpiry)) {
        MissionExpiry expiry(content, cancellation);
        result.worldSchedule->insert(WorldEventKind::OfferExpiry, expiry.nextDeadline(state.date, newWorld));
    }
    if (!has(WorldEventKind::LoanInterest))
        result.worldSchedule->insert(WorldEventKind::LoanInterest, *state.loanInterestNext);
    result.loanInterestNext = result.worldSchedule->firstDeadline(WorldEventKind::LoanInterest);
    result.validate(content);
    return result;
}
struct SessionSecurity::Connection {
    std::vector<std::string> route;
    AgentRegistration registration;
    SessionSecuritySnapshot snapshot;
};
struct SessionSecurityChange::Data {
    struct LogOperation {
        AccessLogEvent event;
        std::string target;
        bool handled;
        std::size_t appended = 0, marked = 0;
    };
    struct Inputs {
        AgentRegistration registration;
        std::vector<std::string> route;
        std::vector<SessionCode> codes;
        std::string bank;
        std::uint32_t date = 0, nextUpdate = 0;
        SessionRandomState random;
        bool connected = false;
        Inputs() = default;
        explicit Inputs(const SessionState &s)
            : registration(s.profile.registration), route(s.route), codes(s.codes), bank(s.account.bank),
              date(s.date), nextUpdate(s.worldNextUpdate), random(s.randomSeed), connected(s.connected) {}
        bool matches(const SessionState &s) const {
            return connected == s.connected && route == s.route && registration == s.profile.registration &&
                   codes == s.codes && date == s.date && nextUpdate == s.worldNextUpdate &&
                   random == s.randomSeed && bank == s.account.bank;
        }
    };
    struct Progress {
        SessionRandomState random;
        std::uint32_t nextUpdate;
    };
    struct Computer {
        std::size_t computer;
        bool records;
        std::optional<SecurityComputer> description;
        bool highSecurity = false;
        bool topology = false;
        bool entry = false;
        bool siteClosed = false;
    };
    struct Computers {
        std::vector<Computer> changes;
        std::optional<SessionCompanyWorld> authority;
        ScriptCancellation cancellation;
        bool reset = false, cancelled = false, revokeAccess = false;
        std::vector<std::string> lostLogins;
        bool score = false;
        std::map<std::string, std::optional<SecurityComputer>, std::less<>> additions{};
    };
    GameSession *session;
    SecurityEvent event;
    std::shared_ptr<SessionSecurity> owner;
    std::uint64_t revision, epoch, access;
    Inputs inputs;
    std::optional<unsigned> worldSpeed;
    std::optional<Progress> progress;
    std::optional<ComputerActivity> activityReads;
    std::optional<std::pair<std::string, RecentHacks>> targetInput;
    std::unique_ptr<SessionState> before, after;
    std::unique_ptr<SessionSecurity::Connection> connection;
    std::vector<std::int32_t> accounts;
    bool gatewayReplacement = false;
    bool world = false, dispatchAllowed = false, caught = false, actorChanges = false;
    bool beforeValidated = false;
    bool companyGrowth = false;
    bool changedComputerLogs = false;
    PlotEffects plot{};
    bool generated = false, passiveDisconnect = false, npcBorn = false;
    bool console = false, administratorToggle = false;
    std::uint32_t completed = 0;
    struct CaughtRules {
        std::int32_t action;
        std::string immediate, response, legal;
        std::size_t fines = 0, notices = 0, requests = 0;
    };
    std::optional<CaughtRules> caughtRules;
    std::optional<std::vector<std::uint32_t>> lanLockPath;
    SecurityCaughtOutcome outcome = SecurityCaughtOutcome::None;
    std::optional<std::size_t> target;
    std::optional<Computers> computers;
    struct BankBinding {
        std::string bank;
        std::map<std::string, std::optional<SecurityComputer>, std::less<>> computers;
    };
    std::optional<BankBinding> bankBinding;

    // Retain progress reached before an active or passive caught teardown.
    std::optional<SessionSecuritySnapshot> terminalTrace;
    std::optional<SecurityEvent> traceTrigger;
    struct LanChange {
        std::vector<std::uint32_t> path;
        LanPursuit before;
        LanPursuitStep step;
        bool alarm = false;
        PersonId investigator = 0;
        std::uint32_t mission = 0, date = 0;
    };
    std::optional<LanChange> lan;
    std::vector<LogOperation> logs;
    std::vector<SecurityBreachObservation> breaches;
    std::vector<NpcAttemptObservation> npcAttempts;
    std::vector<NpcDispatchObservation> npcDispatches;
    std::vector<std::uint32_t> expiredFines, expiredContributions;
    std::size_t fineRequests = 0;
    std::string fineExpiryProvider, fineFailureProvider;
    std::vector<MailDispatch::Investigation> fileInvestigations;
    std::uint32_t traceConsequences = 0;
    void prepareLogs(AccessLogEvent event, const AccessLogContext &context = {});
    void prepareLogs(SessionState &candidate, AccessLogEvent event, const AccessLogContext &context);
    void publishBankBinding(SessionState &state) noexcept;
    void publishComputerLogs(SessionState &state) noexcept;
    void publishComputers(SessionState &state) noexcept;
    void publishWorld(SessionState &state) noexcept;
    void publishWorldActors(SessionState &state) noexcept;
    void publishSharedWorld(SessionState &state) noexcept;
    void logWorldTick(const SessionState &state) const noexcept;
    void publishConnectionProgress(SessionState &state, LanPursuit &lanPursuit) noexcept;
    void logInvestigations(const SessionState &state) const noexcept;
    void logNpcEvents(const SessionState &state) const noexcept;
    void logWorldOutcomes(const SessionState &state) const noexcept;
    void logTrace(std::optional<SessionSecuritySnapshot> previous,
                  const SessionSecurity::Connection *accepted) const noexcept;
};
void SessionSecurityChange::Data::prepareLogs(AccessLogEvent event, const AccessLogContext &context) {
    prepareLogs(*after,event,context);
}
void SessionSecurityChange::Data::prepareLogs(SessionState &candidate, AccessLogEvent event, const AccessLogContext &context) {
    auto *after = &candidate;
    const auto previous = after->companyWorld;
    LogOperation operation{event, after->route.back(), owner->_logs.evaluate(*after, event, context)};
    if (after->companyWorld) {
        for (std::size_t c = 0; c < after->companyWorld->computers.size(); ++c) {
            const auto &bank = after->companyWorld->computers[c].logs;
            if (!bank) continue;
            const auto &old = previous->computers[c].logs;
            const auto extent = old ? old->entries().size() : 0;
            operation.appended += bank->entries().size() - extent;
            for (std::size_t i = 0; i < extent; ++i) {
                const auto &a = old->entries()[i], &b = bank->entries()[i];
                if ((a.visible && b.visible && a.visible->suspicious != b.visible->suspicious) ||
                    (a.original && b.original && a.original->suspicious != b.original->suspicious)) ++operation.marked;
            }
        }
    }
    logs.push_back(std::move(operation));
}
void SessionSecurityChange::Data::logTrace(std::optional<SessionSecuritySnapshot> previous,
                                         const SessionSecurity::Connection *accepted) const noexcept {
    // A rejected destination publishes disconnection, not its prepared trace.
    if (event == SecurityEvent::Connect && after && !after->connected) accepted = nullptr;
    const bool replaced = event == SecurityEvent::Connect;
    const bool passiveTrace = passiveDisconnect && terminalTrace && terminalTrace->progress.tracing;
    if (previous && previous->progress.tracing &&
        (replaced || (!caught && !passiveTrace && (!accepted || !accepted->snapshot.progress.tracing))))
        logStoppedTrace(*previous, inputs.route, inputs.date,
                        replaced ? "connection-replaced" : securityEventName(event));
    const auto *result = terminalTrace ? &*terminalTrace : accepted ? &accepted->snapshot : nullptr;
    if (!result) return;
    const auto &route = terminalTrace ? inputs.route : accepted->route;
    const auto &progress = result->progress;
    const auto *target = route.empty() ? "none" : route.back().c_str();
    const auto steps = route.empty() ? 0 : route.size() - 1;
    const bool wasTracing = previous && previous->progress.tracing && !replaced;
    const auto trigger = securityEventName(traceTrigger.value_or(event));
    if (progress.tracing && !wasTracing)
        HE_DEBUG(1, Debug::Component::Tracing,
                 "Active trace started target=%s trigger=%s progress=%d/%zu game-date=%u deadline=%u nominal-remaining=%d",
                 target, trigger, progress.cursor, steps, inputs.date, progress.deadline, result->remaining);
    if (progress.tracing && wasTracing && progress.cursor != previous->progress.cursor) {
        const auto reached = static_cast<std::size_t>(progress.cursor) < route.size()
                                 ? route[route.size() - static_cast<std::size_t>(progress.cursor) - 1].c_str() : "none";
        HE_DEBUG(2, Debug::Component::Tracing,
                 "Active trace advanced target=%s reached=%s previous=%d progress=%d/%zu game-date=%u deadline=%u nominal-remaining=%d",
                 target, reached, previous->progress.cursor, progress.cursor, steps, inputs.date,
                 progress.deadline, result->remaining);
    } else if (progress.tracing && wasTracing && progress.deadline != previous->progress.deadline)
        HE_DEBUG(2, Debug::Component::Tracing,
                 "Active trace rescheduled target=%s progress=%d/%zu game-date=%u deadline=%u nominal-remaining=%d",
                 target, progress.cursor, steps, inputs.date, progress.deadline, result->remaining);
    if (caught) {
        const auto &rules = *caughtRules;
        HE_DEBUG(1, Debug::Component::Tracing,
                 "Active trace caught target=%s progress=%d/%zu game-date=%u outcome=%s action=%d fines-added=%zu notices-added=%zu legal-requests=%zu immediate=%s response=%s legal=%s",
                 target, progress.cursor, steps, inputs.date,
                 outcome == SecurityCaughtOutcome::Disconnect ? "disconnect" : "none",rules.action,rules.fines,rules.notices,rules.requests,
                 rules.immediate.c_str(),rules.response.c_str(),rules.legal.c_str());
    }
    const auto before = previous && !replaced ? previous->progress : SecurityState{};
    if (progress.monitor != before.monitor || progress.index != before.index || progress.flagged != before.flagged ||
        progress.monitorDeadline != before.monitorDeadline)
        HE_DEBUG(3, Debug::Component::Tracing,
                 "Security monitor changed target=%s trigger=%s phase=%d->%d index=%d flagged=%d game-date=%u deadline=%u",
                 target, trigger, before.monitor, progress.monitor, progress.index, progress.flagged,
                 inputs.date, progress.monitorDeadline);
    if (passiveDisconnect) {
        if (progress.tracing) logStoppedTrace(*result,inputs.route,inputs.date,"passive-caught");
        HE_DEBUG(1,Debug::Component::Tracing,
            "Player passive disconnect committed target=%s progress=%d/%zu lost-logins=%zu game-date=%u",
            target,progress.cursor,steps,computers ? computers->lostLogins.size() : 0,inputs.date);
    }
}
SessionSecurity::SessionSecurity(const ContentSet &content, ScriptCancellation cancellation,
                                 Resources::Reader resources, std::string bank,
                                 std::optional<SessionInitializedWorld> initialized)
    : _cancellation(std::move(cancellation)), _rule(content, _cancellation), _content(&content),
      _mail(content, _cancellation), _loanTerms(content, _cancellation), _interest(content, _loanTerms, _cancellation),
      _generation(content, _cancellation), _expiry(content, _cancellation), _reset(content, _cancellation), _logs(content, _cancellation), _console(content, _cancellation),
      _resources(std::move(resources)), _bank(std::move(bank)), _initializedWorld(std::move(initialized)) {}
SessionSecurity::SessionSecurity(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation,
                                 Resources::Reader resources)
    : SessionSecurity(content, std::move(cancellation), std::move(resources), state.account.bank,
                      state.initializedWorld) {
    for (const auto &host : state.hosts) {
        if (host.lanDialUp) continue;
        const auto *facts = state.findComputer(host.address);
        _computers.emplace(host.address, _rule.describe(host.address, _bank, facts ? &facts->security : nullptr, initializedFacts(host.address)));
    }
}
SessionSecurity::~SessionSecurity() = default;
void SessionSecurity::logTraceRetirement(std::string_view reason, std::uint32_t date) const noexcept {
    if (_connection && _connection->snapshot.progress.tracing)
        logStoppedTrace(_connection->snapshot, _connection->route, date, reason);
}
InitializedSecurityFacts SessionSecurity::initializedFacts(std::string_view address) const {
    std::string_view role;
    if (_initializedWorld) if (const auto value = _initializedWorld->role(address)) role = initializedComputerRoleName(*value);
    return {_initializedWorld.has_value(), role};
}
std::vector<std::string> SessionSecurity::prepareReset(SessionState &after, std::optional<std::int32_t> cursor,
    std::span<const std::int32_t> accounts, std::vector<SecurityBreachObservation> *breaches, WorldSchedule *schedule,
    const SecurityResetSource *eventSource) {
    bool attemptedHack = false;
    try {
        std::vector<SecurityResetComputer> facts;
        if (after.companyWorld) {
            for (const auto &c : after.companyWorld->computers) {
                std::string role;
                if (after.population && after.population->academicHost == c.address) role = "academic";
                if (after.socialSecurity && after.socialSecurity->host == c.address) role = "social-security";
                if (after.criminal && after.criminal->host == c.address) role = "criminal";
                if (after.initializedWorld) if (const auto value = after.initializedWorld->role(c.address))
                    role = initializedComputerRoleName(*value);
                SecurityResetComputer value{c.address,c.name,std::move(role),c.security.type,c.running,true,c.security.systems,{}};
                value.logs = c.logs;
                value.revelationVersion = c.revelationVersion;
                if (const auto *host=after.findHost(c.address); host && host->files)
                    value.deletion=SecurityDeletionFacts{host->files->formatted(),c.company,host->recentHacks.recent,after.date};
                for (const auto &record : c.records.entries())
                    if (record.field("Password")) value.accounts.push_back({record.id,*record.field("Name")});
                facts.push_back(std::move(value));
            }
        }
        const auto canonicalCount = facts.size();
        std::vector<SecurityResetHop> route;
        if (cursor) {
            if (accounts.size() != after.route.size()) throw std::logic_error("Reset route accounts are incomplete");
            for (std::size_t i = 0; i < after.route.size(); ++i) {
                const auto address = after.computerAddressAt(after.route[i]);
                auto found = std::ranges::find(facts,address,&SecurityResetComputer::address);
                if (found == facts.end()) {
                    const auto adapter = _computers.find(address);
                    if (adapter != _computers.end() && adapter->second) {
                        const auto &description = *adapter->second;
                        facts.push_back({std::string(address),queryComputerName(*_content,after.findHost(address)->name,_cancellation),{},
                                         description.type,true,false,description.systems,{}});
                        found = facts.end()-1;
                    }
                }
                route.push_back({found == facts.end() ? std::nullopt : std::optional(std::size_t(found-facts.begin())),accounts[i]});
            }
        }
        const SecurityResetSource mountedSource = [this](std::string_view key) { return _resources.read(key); };
        const auto &source = eventSource ? *eventSource : mountedSource;
        std::size_t passwords = 0, enabled = 0, observations = 0;
        const auto apply = [&](const SecurityResetCandidate &changes) {
            for (; passwords < changes.passwords.size(); ++passwords) {
                const auto &p = changes.passwords[passwords];
                if (p.computer >= canonicalCount || !after.companyWorld->computers[p.computer].records.setField(p.record,"Password",p.password))
                    throw std::runtime_error("Reset password record is unavailable");
            }
            for (; enabled < changes.enabled.size(); ++enabled) {
                const auto &s = changes.enabled[enabled];
                if (s.computer >= canonicalCount) throw std::runtime_error("Reset system is not writable");
                after.companyWorld->computers[s.computer].security.systems[s.system].enabled = true;
            }
            for (; observations < changes.observations.size(); ++observations) {
                if (const auto *recovery = std::get_if<SecurityComputerRecovery>(&changes.observations[observations])) {
                    if (recovery->computer >= canonicalCount) throw std::runtime_error("Recovery target is unavailable");
                    auto &computer = after.companyWorld->computers[recovery->computer];
                    auto host = std::ranges::find(after.hosts,computer.address,&SessionHost::address);
                    if (computer.running || !computer.revelationVersion || host == after.hosts.end() || !host->files ||
                        (*computer.revelationVersion > 0.0f) != recovery->infected)
                        throw std::runtime_error("Recovery observations are unavailable");
                    if (recovery->news) {
                        if (!after.news || after.news->size() >= 4096) throw std::runtime_error("Recovery news history is unavailable");
                        after.news->insert(after.news->begin(),*recovery->news);
                    }
                    using namespace SecurityRecoveryEffects;
                    const auto effects = recovery->effects;
                    computer.running = true;
                    if (effects & untrack) {
                        if (!after.plotInfections) throw std::runtime_error("Recovery requires a saved infection list");
                        removeTrackedInfectionRows(*after.plotInfections, computer.address);
                    }
                    if (effects & notify) {
                        auto *queue = schedule;
                        if (!queue && after.worldSchedule) queue = &*after.worldSchedule;
                        if (!queue) throw std::runtime_error("Recovery notification requires a saved plot schedule");
                        runPlotRecovery(*_content, after, *queue, computer.address, *computer.revelationVersion,
                                        PlotRecoveryPhase::OfflineSweep, _cancellation);
                    }
                    if (effects & clearInfection) {
                        const bool removedNoticeRows = computer.siteNotice && (effects & untrack);
                        if (recovery->infected && (!after.plotInfections || (!removedNoticeRows &&
                            std::ranges::find(*after.plotInfections, computer.address) != after.plotInfections->end())))
                            throw std::runtime_error("Clearing an infection requires removing it from the tracked list");
                        computer.revelationVersion = 0.0f;
                    }
                    if (effects & acknowledgeDeletion) host->files->acknowledgeDeletion();
                    continue;
                }
                const auto *deletion=std::get_if<SecurityDeletionNews>(&changes.observations[observations]);
                if (!deletion) continue;
                if (deletion->computer >= canonicalCount || !after.news || after.news->size() >= 4096)
                    throw std::runtime_error("Deletion news history is unavailable");
                const auto &address=facts[deletion->computer].address;
                auto host=std::ranges::find(after.hosts,address,&SessionHost::address);
                if (host==after.hosts.end() || !host->files || !host->files->formatted())
                    throw std::runtime_error("Deletion news flag is unavailable");
                after.news->insert(after.news->begin(),deletion->news);
                host->files->acknowledgeDeletion();
            }
        };
        std::vector<SecurityResetMission> missions;
        for (const auto &m : after.missions) missions.push_back({m.type,m.target});
        const SecurityBreachCallback admit = [&](const SecurityBreachRequest &request) {
            if (request.computer >= canonicalCount) throw std::runtime_error("Breach target is not canonical");
            attemptedHack = true;
            apply(request.prefix);
            after.randomSeed = request.randomSeed;
            return _generation.prepareComputerHack(after, facts[request.computer].address, request.incident, source);
        };
        const SecurityDeletionCallback deletion = [&](const SecurityDeletionRequest &request) {
            if(request.computer>=canonicalCount)throw std::runtime_error("Deletion news target is not canonical");
            apply(request.prefix);
            const auto &address=facts[request.computer].address;
            const auto *host=after.findHost(address);const auto *computer=after.findComputer(address);
            if(!host||!computer)throw std::runtime_error("Deletion news target is unavailable");
            return prepareAllDeletionNews(*_content,{after.date,address,computer->company,std::string(request.category),
                host->recentHacks.recent},_cancellation);
        };
        const SecurityRecoveryCallback recover = [&](const SecurityRecoveryRequest &request) {
            // Later checks must see the plot callback's updated RNG.
            after.randomSeed = request.randomSeed;
            apply(request.prefix);
            return after.randomSeed;
        };
        auto result = cursor ? _reset.disconnect(facts,route,*cursor,after.randomSeed,source)
                             : _reset.sweep(facts,after.randomSeed,source,missions,admit,deletion,recover);
        apply(result);
        for (auto &change : result.logs) {
            if (change.computer >= canonicalCount) throw std::runtime_error("Breach log bank is not canonical");
            after.companyWorld->computers[change.computer].logs = std::move(change.bank);
        }
        if (breaches) breaches->insert(breaches->end(), std::make_move_iterator(result.observations.begin()),
                                      std::make_move_iterator(result.observations.end()));
        std::vector<std::string> lost;
        for (const auto i : result.lostLogins) lost.push_back(facts[i].address);
        after.randomSeed = result.randomSeed;
        after.validate(*_content);
        return lost;
    } catch (const ComputerDestructionNewsError &error) {
        _reset.cancel();
        if (attemptedHack) _generation.cancel();
        constexpr std::array causes{"runtime","instructions","heap","host-calls","cancelled"};
        const auto reason=static_cast<std::size_t>(error.reason);
        HE_DEBUG(1,Debug::Component::Tracing,"Destruction news rejected phase=%s provider=%s reason=%s",
            error.phase.c_str(),error.provider.c_str(),reason<causes.size()?causes[reason]:"unknown");
        throw;
    } catch (const AllDeletionNewsError &error) {
        _reset.cancel();
        if (attemptedHack) _generation.cancel();
        constexpr std::array causes{"runtime","instructions","heap","host-calls","cancelled"};
        const auto reason=static_cast<std::size_t>(error.reason);
        HE_DEBUG(1,Debug::Component::Tracing,"Deletion news rejected phase=%s provider=%s reason=%s",
            error.phase.c_str(),error.provider.c_str(),reason<causes.size()?causes[reason]:"unknown");
        throw;
    } catch (...) {
        _reset.cancel();
        if (attemptedHack) _generation.cancel();
        throw;
    }
}
void SessionSecurity::cancel() noexcept {
    _rule.cancel();
    _console.cancel();
    _mail.cancel();
    _interest.cancel();
    _generation.cancel();
    _expiry.cancel();
    _loanTerms.cancel();
    _connection.reset();
}
MailDispatch SessionSecurity::prepareRecipients(const SessionState &state, const MissionGenerationSource &source,
                                                  std::optional<std::span<const MailRecipient>> recipients) {
    if (!_generation.checkActive() || !_interest.checkActive() || !_expiry.checkActive())
        throw std::runtime_error("World event rules are inactive");
    return _mail.prepare(state, [&](const SessionState &after, const SessionMission &mission) {
        if (mission.type == 7) {
            if (!mission.accountChange) throw std::runtime_error("Account-change completion requires a typed objective");
            const auto &objective = *mission.accountChange;
            return _generation.playerMoneyTransferred(after,
                {objective.source, objective.destination, objective.amount});
        }
        return _generation.fileCompleted(after, mission, {}, source);
    }, [&](const SessionState &after, const SessionMission &mission) {
        const auto *computer = mission.links.empty() ? nullptr : after.computerAt(mission.links.front());
        if (mission.type != 6 || !mission.traceHacker || !computer)
            throw std::runtime_error("Trace-user completion objective is unavailable");
        const auto actor = after.findActor(*mission.traceHacker);
        if (!actor || std::holds_alternative<PlayerActor>(*actor))
            throw std::runtime_error("Trace-user completion requires a non-Player culprit");
        const auto facts = after.actorFacts(*actor);
        if (!facts || !facts->status) throw std::runtime_error("Trace-user culprit status is unknown");
        if (!traceCaughtAllowed(*_content,*facts->status,_cancellation)) return after;
        const auto &target = computer->address;
        auto caught = prepareCaughtImmediate(*_content,after,*actor,target,_cancellation);
        caught = prepareCaughtConnection(*_content,caught,*actor,target,{},_cancellation);
        caught = prepareCaughtResponse(*_content,caught,*actor,target,source,_cancellation);
        return prepareCaughtLegal(*_content,caught,*actor,target,_cancellation);
    }, recipients);
}
class SessionSecurity::ScheduledDispatch {
public:
    ScheduledDispatch(SessionSecurity &security, SessionState &after, std::vector<SecurityBreachObservation> &breaches,
                      const CaughtPlayerDisconnect &disconnectPlayer, const CompanyWorldSource &source,
                      LoanInterestAccounts interestAccounts)
        : _security(security), _after(after), _breaches(breaches), _disconnectPlayer(disconnectPlayer),
          _interestAccounts(interestAccounts), _schedule(detachSchedule(after)), _source(source) {}

    EventEffects run();

private:
    static WorldSchedule detachSchedule(SessionState &candidate);
    void evaluate(const WorldEvent &event);
    void dispatchNpcMission(const WorldEvent &event);
    void attemptNpcMission(const WorldEvent &event);
    void warnGatewaySeizure(const WorldEvent &event);
    void resolveGatewaySeizure(const WorldEvent &event);
    void generateMissions(const WorldEvent &event);
    void expireFines(const WorldEvent &event);

    SessionSecurity &_security;
    SessionState &_after;
    std::vector<SecurityBreachObservation> &_breaches;
    const CaughtPlayerDisconnect &_disconnectPlayer;
    LoanInterestAccounts _interestAccounts;
    WorldSchedule _schedule;
    EventEffects _effects;
    const CompanyWorldSource &_source;
};

WorldSchedule SessionSecurity::ScheduledDispatch::detachSchedule(SessionState &candidate) {
    // Pending callbacks see a valid candidate without a half-detached queue.
    // The complete queue is validated and published with all of their effects.
    auto schedule = std::move(*candidate.worldSchedule);
    candidate.worldSchedule.reset();
    return schedule;
}

SessionSecurity::EventEffects SessionSecurity::ScheduledDispatch::run() {
    for (unsigned pass = 0; pass < 2; ++pass) {
        const auto oldCount = _schedule.events.size();
        const auto due = _schedule.detachDue(_after.date);
        for (const auto &event : due) {
            const WorldDispatchTiming timing(worldEventKindName(event.kind));
            try {
                evaluate(event);
            } catch (const ComputerDestructionNewsError &) {
                throw;
            } catch (const AllDeletionNewsError &) {
                throw;
            } catch (const ScriptError &error) {
                if (event.kind == WorldEventKind::NpcMissionAttempt || event.kind == WorldEventKind::NpcMissionDispatch) throw;
                throw ScriptError(error.reason, "Scheduled world event evaluation failed");
            } catch (...) {
                if (event.kind == WorldEventKind::NpcMissionAttempt || event.kind == WorldEventKind::NpcMissionDispatch) throw;
                throw std::runtime_error("Scheduled world event evaluation failed");
            }
        }
        if (oldCount - due.size() == _schedule.events.size()) break;
    }
    _after.loanInterestNext = _schedule.firstDeadline(WorldEventKind::LoanInterest);
    _after.worldSchedule = std::move(_schedule);
    if (_after.obituary) _after.speed = 0;
    _after.validate(*_security._content);
    return std::move(_effects);
}

void SessionSecurity::ScheduledDispatch::evaluate(const WorldEvent &event) {
    if (event.kind == WorldEventKind::PlotScene) {
        const auto hosts = _after.hosts.size();
        _effects.plot.merge(runPlotScene(*_security._content, _after, _schedule, *event.plot, _source, _security._cancellation));
        _effects.generated = _effects.generated || _after.hosts.size() > hosts;
    } else if (event.kind == WorldEventKind::NpcMissionDispatch) {
        dispatchNpcMission(event);
    } else if (event.kind == WorldEventKind::NpcMissionAttempt) {
        attemptNpcMission(event);
    } else if (event.kind == WorldEventKind::BankRobbery) {
        auto resolved = prepareBankRobberyOutcome(*_security._content, _after, *event.robbery, _security._cancellation);
        if (resolved.outcome == BankRobberyOutcome::Unsupported)
            throw std::runtime_error("Bank robbery outcome is unavailable");
        _after = std::move(resolved.state);
    } else if (event.hardware) {
        deliverHardware(*_security._content, _after, event, _security._resources, _security._cancellation);
    } else if (event.exchange) {
        deliverGatewayExchange(*_security._content, _after, *event.exchange, _security._cancellation);
    } else if (event.legal) {
        _after = preparePersonLegal(*_security._content, _after, _source, event.kind, *event.legal, _security._cancellation);
        _effects.legal = true;
    } else if (event.kind == WorldEventKind::GatewaySeizureWarning) {
        warnGatewaySeizure(event);
    } else if (event.kind == WorldEventKind::GatewaySeizure) {
        resolveGatewaySeizure(event);
    } else if (event.kind == WorldEventKind::LoanInterest) {
        _after.loanInterestNext = event.date;
        _after = _security._interest.prepareEvent(_after, _interestAccounts);
        _schedule.insert(event.kind, *_after.loanInterestNext);
    } else if (event.kind == WorldEventKind::MissionGeneration) {
        generateMissions(event);
    } else if (event.kind == WorldEventKind::MissionDeadline) {
        const auto mission = std::ranges::find(_after.missions, *event.mission, &SessionMission::id);
        if (mission != _after.missions.end()) {
            _effects.expiredContributions.push_back(mission->id);
            _after.missions.erase(mission);
        }
    } else if (event.kind == WorldEventKind::MissionDueCheck) {
        expireFines(event);
    } else if (event.kind == WorldEventKind::SecurityReset) {
        (void)_security.prepareReset(_after, std::nullopt, {}, &_breaches, &_schedule, &_source.read);
        _schedule.insert(event.kind, _security._reset.nextDeadline(event.date));
        _effects.reset = true;
    } else if (event.kind == WorldEventKind::RecentHackCheck) {
        updateRecentHacks(*_security._content, _after, _security._cancellation);
        _schedule.insert(event.kind, recentHackDeadline(*_security._content, event.date, false, _security._cancellation));
    } else if (event.kind == WorldEventKind::CompanyGrowth) {
        applyMonthlyCompanyGrowth(*_security._content, _after, _security._cancellation);
        _schedule.insert(event.kind, companyGrowthDeadline(*_security._content, event.date, false, _security._cancellation));
        _effects.companyGrowth = true;
    } else if (event.kind == WorldEventKind::MembershipFee) {
        _after = prepareMembershipFee(*_security._content, _after, _security._cancellation);
        _schedule.insert(event.kind, membershipFeeDeadline(*_security._content, event.date, false, _security._cancellation));
    } else if (event.kind == WorldEventKind::OfferExpiry) {
        auto expiry = _security._expiry.expire(_after);
        _effects.agedComputerLogs = _effects.agedComputerLogs || expiry.logsChanged;
        _after = std::move(expiry.state);
        _schedule.insert(event.kind, _security._expiry.nextDeadline(event.date));
    } else {
        throw std::runtime_error("Unknown scheduled world event");
    }
}

void SessionSecurity::ScheduledDispatch::dispatchNpcMission(const WorldEvent &event) {
    auto dispatched = prepareNpcMissionDispatch(*_security._content, _after, _schedule, event.date, _source,
                                                _security._cancellation);
    _after = std::move(dispatched.state);
    _schedule = std::move(dispatched.schedule);
    dispatched.observation.eventSequence = event.sequence;
    dispatched.observation.scheduledDate = event.date;
    _effects.npcBorn = _effects.npcBorn || dispatched.observation.created;
    _effects.generated = _effects.generated || dispatched.observation.created;
    _effects.npcDispatches.push_back(std::move(dispatched.observation));
}

void SessionSecurity::ScheduledDispatch::attemptNpcMission(const WorldEvent &event) {
    auto attempt = prepareNpcMissionAttempt(*_security._content, _after, _schedule, *event.agent, _source.read,
                                            _disconnectPlayer, _security._cancellation, _source);
    _after = std::move(attempt.state);
    _effects.generated = _effects.generated ||
        (attempt.observation.connection && attempt.observation.connection->computersAdded);
    _schedule = std::move(attempt.schedule);
    attempt.observation.eventSequence = event.sequence;
    attempt.observation.scheduledDate = event.date;
    _effects.npcCaught = _effects.npcCaught || attempt.observation.caught;
    _effects.npcAttempts.push_back(std::move(attempt.observation));
}

void SessionSecurity::ScheduledDispatch::warnGatewaySeizure(const WorldEvent &event) {
    if (!_after.gateway.proximity) throw std::runtime_error("Gateway proximity history is unknown");
    GatewaySeizureRule rule(*_security._content, _security._cancellation);
    const auto &payload = *event.seizure;
    const auto delta = rule.warning({payload.name == "PLAYER", payload.gatewayId, _after.gateway.instanceId},
                                    *_after.gateway.proximity);
    _after.gateway.proximity = std::bit_cast<std::int32_t>(
        std::uint32_t(*_after.gateway.proximity) + std::uint32_t(delta));
}

void SessionSecurity::ScheduledDispatch::resolveGatewaySeizure(const WorldEvent &event) {
    const auto &payload = *event.seizure;
    bool resolved = payload.name == "PLAYER";
    if (!resolved && _after.actorWorld)
        for (const auto &actor : _after.actorWorld->order) {
            const auto person = _after.actorFacts(actor);
            if (person && person->name == payload.name) {
                resolved = true;
                break;
            }
        }
    if (!resolved) throw std::runtime_error("Seizure person is unavailable");
    GatewaySeizureRule rule(*_security._content, _security._cancellation);
    const auto outcome = rule.resolve({payload.name == "PLAYER", payload.gatewayId, _after.gateway.instanceId});
    if (outcome.kind != GatewaySeizureKind::Escaped && (outcome.uplinkDelta || outcome.neuromancerDelta))
        throw std::runtime_error("Non-escape seizure rating effects are unavailable");
    if (outcome.kind == GatewaySeizureKind::Escaped)
        _after = _security._mail.prepareGatewayEscape(_after, {outcome.uplinkDelta, outcome.neuromancerDelta});
    if (outcome.kind == GatewaySeizureKind::Disavowed) {
        SessionText reason{"org.hackerelite.base:world.gateway-seizure",
            "org.hackerelite.base:seizure.disavowed.reason",
            {{"date", formatGameDate(_security._content->catalogs(), "en", GameDate(_after.date)).longText.message.text},
             {"reason", formatSessionText(*_security._content, "en", payload.reason)}}};
        _after.obituary = captureObituary(*_security._content, _after, std::move(reason), _security._cancellation);
    }
}

void SessionSecurity::ScheduledDispatch::generateMissions(const WorldEvent &event) {
    const auto people = _after.population ? _after.population->people.size() : 0;
    _after = _security._generation.generate(_after, false, &_source, _security.connectedEventSystems(_after));
    _effects.generated = true;
    _effects.npcBorn = _effects.npcBorn || (_after.population && _after.population->people.size() > people);
    _schedule.insert(event.kind, _security._generation.nextDeadline(event.date));
}

void SessionSecurity::ScheduledDispatch::expireFines(const WorldEvent &event) {
    std::vector<std::uint32_t> missionIds;
    missionIds.reserve(_after.missions.size());
    for (const auto &mission : _after.missions)
        missionIds.push_back(mission.id);
    const auto pendingCount = _schedule.events.size();
    stageFineExpiry(*_security._content, _after, _schedule, _security._cancellation);
    for (const auto id : missionIds)
        if (std::ranges::find(_after.missions, id, &SessionMission::id) == _after.missions.end())
            _effects.expiredFines.push_back(id);
    _effects.fineRequests += _schedule.events.size() - pendingCount;
    const auto next = fineExpiryDeadline(*_security._content, event.date, false, _security._cancellation);
    if (next <= event.date) throw std::runtime_error("Mission due-check deadline did not advance");
    _schedule.insert(event.kind, next);
}

std::span<const SecuritySystemState> SessionSecurity::connectedEventSystems(const SessionState &candidate) const {
    if (!candidate.connected)
        return {};
    const auto entry = _computers.find(candidate.computerAddressAt(candidate.route.back()));
    if (entry == _computers.end() || !entry->second)
        return {};
    return entry->second->systems;
}

SessionSecurity::EventEffects SessionSecurity::prepareEvents(SessionState &after, std::vector<SecurityBreachObservation> &breaches,
        const CaughtPlayerDisconnect &disconnectPlayer, const CompanyWorldSource *openingSource,
        LoanInterestAccounts interestAccounts) {
    if (!after.worldSchedule) throw std::runtime_error("World dispatch requires a prepared schedule");
    std::optional<Image> mask;
    const CompanyWorldSource mountedSource{[&] {
        if (!mask) mask = loadSessionMask(_resources, after.profile.gateway.defcon);
        return *mask;
    }, [read = _resources](std::string_view key) { return read.read(key); }};
    const auto &source = openingSource ? *openingSource : mountedSource;
    return ScheduledDispatch(*this, after, breaches, disconnectPlayer, source, interestAccounts).run();
}
void SessionSecurity::sweepOpening(SessionState &state, std::uint32_t next, const CompanyWorldSource &source,
                                   LoanInterestAccounts interestAccounts) {
    state.worldNextUpdate = next;
    applyComputerActivity(*_content, state, _cancellation, &source);
    if (hasRecipientMail(state)) state = prepareRecipients(state, source.read).state;
    std::vector<SecurityBreachObservation> breaches;
    (void)prepareEvents(state, breaches, {}, &source, interestAccounts);
}
void SessionSecurity::advanceOpening(SessionState &state, const CompanyWorldSource &source) {
    if (state.generation || state.bootComplete || state.connected || !state.worldSchedule || !state.companyWorld)
        throw std::logic_error("Opening update requires a private new-world candidate");
    const auto next = _rule.idle(state.date, state.worldNextUpdate);
    if (next == state.worldNextUpdate) return;
    auto candidate = state;
    const auto interestAccounts = state.pendingPlayerBank ? LoanInterestAccounts::BeforeRegistration
                                                         : LoanInterestAccounts::Registered;
    sweepOpening(candidate, next, source, interestAccounts);
    if (candidate.obituary) throw std::runtime_error("Opening world reached a terminal state");
    state = std::move(candidate);
}
void SessionSecurity::warmUp(SessionState &state, const CompanyWorldSource &source) {
    if (state.generation != 0 || state.bootComplete || state.connected || !state.worldSchedule || !state.companyWorld)
        throw std::logic_error("World warm-up requires a private new-world candidate");
    const auto sweep = [&] {
        const auto next = _rule.idle(state.date, state.worldNextUpdate);
        if (next != state.worldNextUpdate)
            sweepOpening(state, next, source, LoanInterestAccounts::BeforeRegistration);
    };
    runWorldWarmup(*_content, state, sweep, [&](bool deletion) {
        state = _generation.starter(state, deletion, source);
    }, _cancellation);
    if (state.obituary) throw std::runtime_error("Opening world reached a terminal state");
}
SessionSecurityChange::SessionSecurityChange(std::unique_ptr<Data> data) : _data(std::move(data)) {}
struct DetachedWorldUpdate::Data {
    std::unique_ptr<SessionState> state;
    const ContentSet &content;
    Resources::Reader resources;
    std::map<std::string, std::optional<SecurityComputer>, std::less<>> descriptions;
    std::uint64_t revision, epoch, access;
};

DetachedWorldUpdate::DetachedWorldUpdate(std::unique_ptr<Data> data) : _data(std::move(data)) {}
DetachedWorldUpdate::DetachedWorldUpdate(DetachedWorldUpdate &&) noexcept = default;
DetachedWorldUpdate::~DetachedWorldUpdate() = default;

std::optional<DetachedWorldUpdate> DetachedWorldUpdate::capture(GameSession &session) {
    const auto *state = session.state();
    const auto &security = session._security;
    if (!state || !state->bootComplete || state->obituary || state->connected || state->speed != 3 ||
        state->date <= state->worldNextUpdate || !security || security->_connection ||
        security->_bank != state->account.bank || !session._authentication ||
        !session._authentication->checkActive() || !security->_rule.checkActive())
        return {};
    const bool due = state->worldSchedule && !state->worldSchedule->events.empty() &&
                     state->date > state->worldSchedule->events.front().date;
    if (!due && !hasRecipientMail(*state))
        return {};
    const auto &content = *security->_content;
    // Replacement providers can observe retained VM locals and failure state.
    if (!std::ranges::all_of(content.providers(), [](const auto &entry) {
            return entry.first == entry.second && entry.first.starts_with("org.hackerelite.base:");
        }) || !security->_generation.checkActive() || !security->_interest.checkActive() ||
        !security->_expiry.checkActive() || !security->_mail.active())
        return {};
    return DetachedWorldUpdate(std::make_unique<Data>(Data{
        std::make_unique<SessionState>(*state), content, security->_resources, security->_computers,
        session._revision, security->_epoch, session._accessEpoch}));
}

SessionSecurityChange DetachedWorldUpdate::evaluate(std::uint32_t now, ScriptCancellation cancellation) && {
    auto input = std::move(_data);
    if (!input)
        throw std::logic_error("World evaluation capture is consumed");
    GameSession detached;
    detached._state = std::move(input->state);
    const auto &state = *detached._state;
    detached._security = std::shared_ptr<SessionSecurity>(new SessionSecurity(
        input->content, cancellation, std::move(input->resources), state.account.bank, state.initializedWorld));
    detached._security->_computers = std::move(input->descriptions);
    detached._authentication = std::make_unique<WorldAuthentication>(input->content, std::move(cancellation),
        state.companyWorld ? &*state.companyWorld : nullptr, state.initializedWorld ? &*state.initializedWorld : nullptr,
        state.criminal ? &*state.criminal : nullptr);
    auto result = detached.prepareLiveWorldUpdate(now);
    auto &data = *result._data;
    data.session = nullptr;
    data.owner.reset();
    data.revision = input->revision;
    data.epoch = input->epoch;
    data.access = input->access;
    return result;
}

bool DetachedWorldUpdate::reattach(GameSession &session, SessionSecurityChange &change) {
    const auto *state = session.state();
    auto &data = *change._data;
    if (!state || state->speed != 3 || state->connected || !session._security || data.session || data.owner ||
        data.revision != session._revision || data.epoch != session._security->_epoch ||
        data.access != session._accessEpoch)
        return false;
    data.session = &session;
    data.owner = session._security;
    return session.currentSecurity(change);
}

void SessionSecurity::connectionChanged() noexcept {
    _connection.reset();
    if (_epoch != UINT64_MAX) ++_epoch;
}
SessionSecurityChange::SessionSecurityChange(SessionSecurityChange &&) noexcept = default;
SessionSecurityChange &SessionSecurityChange::operator=(SessionSecurityChange &&) noexcept = default;
SessionSecurityChange::~SessionSecurityChange() = default;
const SessionState *SessionSecurityChange::preview() const noexcept {
    return _data ? _data->after.get() : nullptr;
}
const SessionState &SessionSecurityChange::state() const {
    if (const auto *candidate = preview()) return *candidate;
    throw std::logic_error("Security preparation has no world preview");
}
bool SessionSecurityChange::caught() const { return _data && _data->caught; }
bool SessionSecurityChange::lanAlarm() const {
    return _data && _data->lan && _data->lan->alarm;
}
bool SessionSecurityChange::revokesAuthentication() const {
    return _data && _data->computers && _data->computers->revokeAccess;
}
bool SessionSecurityChange::dispatchesWorld() const {
    if (!_data) throw std::logic_error("Consumed world preparation");
    return _data->world;
}
std::uint32_t SessionSecurityChange::completedMissions() const {
    if (!_data) throw std::logic_error("Consumed world preparation");
    return _data->completed;
}
std::span<const PlotMailDelivery> SessionSecurityChange::personalMailDeliveries() const {
    if (!_data) throw std::logic_error("Consumed world preparation");
    return _data->plot.personalMailDeliveries;
}
SecurityCaughtOutcome SessionSecurityChange::outcome() const {
    if (!_data) throw std::logic_error("Consumed security preparation");
    return _data->outcome;
}
const std::vector<std::int32_t> &SessionSecurityChange::accounts() const {
    if (!_data) throw std::logic_error("Consumed security preparation");
    return _data->accounts;
}
const std::vector<std::string> &SessionSecurityChange::lostLogins() const {
    if (!_data) throw std::logic_error("Consumed security preparation");
    static const std::vector<std::string> empty;
    return _data->computers ? _data->computers->lostLogins : empty;
}
const std::vector<std::string> &SessionConnectionChange::lostLogins() const {
    static const std::vector<std::string> empty;
    return _security ? _security->lostLogins() : empty;
}
bool GameSession::currentSecurity(const SessionSecurityChange &change) const {
    if (!change._data) return false;
    auto &computers = change._data->computers;
    if (computers && computers->cancellation && computers->cancellation->load()) computers->cancelled = true;
    if (computers && computers->cancelled) return false;
    const auto &d = *change._data;
    if (!_state || !_authentication || !_authentication->matchesWorld(_state->companyWorld, _state->initializedWorld, _state->criminal) ||
        !_state->bootComplete || d.session != this || d.owner != _security || d.revision != _revision ||
        d.epoch != _security->_epoch || d.access != _accessEpoch || !d.inputs.matches(*_state))
        return false;
    if (d.worldSpeed && *d.worldSpeed != _state->speed) return false;
    if (d.lan && (d.lan->before != _lanPursuit || !std::ranges::equal(d.lan->path, lanPath()))) return false;
    if (d.lanLockPath && !std::ranges::equal(*d.lanLockPath, lanPath())) return false;
    if ((d.world || d.computers || d.bankBinding || !d.logs.empty()) && !_state->sameWorld(*d.before))
        return false;
    if (d.activityReads && !d.activityReads->current(*_state)) return false;
    if (!d.bankBinding && !d.dispatchAllowed && d.event == SecurityEvent::Update &&
        ((!d.activityReads && supportsLiveComputerActivity(*_state)) ||
         hasRecipientMail(*_state) || (_state->worldSchedule && !_state->worldSchedule->events.empty() &&
                                       _state->date > _state->worldSchedule->events.front().date)))
        return false;
    for (const auto &address : d.inputs.route)
        if (!_state->findHost(address)) return false;
    if (!d.target) return true;
    if (*d.target >= _state->hosts.size()) return false;
    const auto &live = _state->hosts[*d.target];
    if (d.before)
        return live.address == d.before->hosts[*d.target].address &&
               live.recentHacks == d.before->hosts[*d.target].recentHacks;
    return d.targetInput && live.address == d.targetInput->first && live.recentHacks == d.targetInput->second;
}
const SessionSecuritySnapshot *GameSession::boundSecurity() const {
    if (!_state || _state->obituary || !_security || !_state->connected ||
        !_security->_connection || !_security->_rule.checkActive())
        return nullptr;
    const auto &binding = *_security->_connection;
    if (binding.route != _state->route || binding.registration != _state->profile.registration ||
        _security->_bank != _state->account.bank)
        return nullptr;
    return &binding.snapshot;
}
const SessionSecuritySnapshot *GameSession::security() {
    const auto *snapshot = boundSecurity();
    return snapshot && _authentication &&
                   _authentication->matchesWorld(_state->companyWorld, _state->initializedWorld, _state->criminal)
               ? snapshot : nullptr;
}
std::optional<std::int32_t> GameSession::displayedTraceCursor() const {
    const auto *snapshot = boundSecurity();
    if (!snapshot || !snapshot->progress.tracing)
        return {};
    return snapshot->progress.cursor;
}
const SecurityComputer *GameSession::securityComputer() {
    if (!_state || !_security) return nullptr;
    if (_state->connected) {
        if (!security()) return nullptr;
    } else if (!_state->bootComplete || _state->route.size() != 1 || _state->route.front() != "127.0.0.1" ||
               !_state->initializedWorld || _state->initializedWorld->role("127.0.0.1") != InitializedComputerRole::Gateway ||
               !_state->findComputer("127.0.0.1") || !_authentication || !_authentication->checkActive() ||
               !_authentication->matchesWorld(_state->companyWorld, _state->initializedWorld, _state->criminal) || !_security->_rule.checkActive())
        return nullptr;
    const auto found = _security->_computers.find(_state->computerAddressAt(_state->route.back()));
    return found != _security->_computers.end() && found->second ? &*found->second : nullptr;
}
SessionSecurityChange GameSession::prepareSecurity(SecurityEvent event) {
    if (!_state) throw std::logic_error("Security preparation requires a live session");
    if (event == SecurityEvent::Connect && security())
        throw std::logic_error("Security connection is already initialized");
    std::string login;
    if (event == SecurityEvent::Login) {
        const auto *principal = remotePrincipal();
        if (!principal) throw std::logic_error("Security login event requires accepted authentication");
        login = principal->name;
    }
    return prepareSecurity(event, *_state, std::move(login));
}
SessionSecurityChange GameSession::prepareWorldUpdate(std::optional<std::uint32_t> now) {
    if (!_state) throw std::logic_error("World update requires a live session");
    return prepareSecurity(SecurityEvent::Update, *_state, {}, SecurityPreparation::WorldSnapshot, {}, now);
}
SessionSecurityChange GameSession::prepareLiveWorldUpdate(std::optional<std::uint32_t> now) {
    if (!_state) throw std::logic_error("World update requires a live session");
    return prepareSecurity(SecurityEvent::Update, *_state, {}, SecurityPreparation::WorldUpdate, {}, now);
}
std::optional<SessionSecurityChange> GameSession::updateWorld(std::optional<std::uint32_t> now) {
    auto change = prepareLiveWorldUpdate(now);
    if (change.preview()) return change;
    commitSecurity(change);
    return std::nullopt;
}
std::vector<std::int32_t> GameSession::securityAccounts(const SessionState &state) {
    return securityAccounts(state,*_authentication);
}
std::vector<std::int32_t> GameSession::securityAccounts(const SessionState &state, WorldAuthentication &authentication) {
    std::vector<std::int32_t> result;
    for (const auto &address : state.route) {
        std::int32_t best = -1;
        for (const auto &stored : state.codes) {
            if (stored.address != address) continue;
            const auto parsed = parseAccessCode(stored.value);
            if (!parsed) continue;
            std::optional<RemotePrincipal> account;
            try {
                account = authentication.authenticate(address, parsed->key, parsed->code,
                    state.profile.registration.name, state.profile.registration.password);
            } catch (...) {
                if (&authentication == _authentication.get() && !authentication.checkActive()) revokeAuthentication();
                throw;
            }
            if (account && (best == -1 || account->security < best)) best = account->security;
        }
        result.push_back(best);
    }
    return result;
}
std::optional<SecurityComputer> SessionSecurity::prepareDescription(const SessionComputer &before, const SessionComputer &after) {
    if (before.address != after.address) throw std::logic_error("Security description target changed");
    const auto existing = _computers.find(before.address);
    if (existing == _computers.end()) throw std::runtime_error("Computer publication description is missing");
    auto description = existing->second;
    if (before.security != after.security) {
        description = _rule.describe(before.address,_bank,&after.security, initializedFacts(before.address));
        if (!description || !existing->second || description->type != existing->second->type ||
            description->speed != existing->second->speed || description->action != existing->second->action ||
            description->systems.size() != after.security.systems.size() ||
            existing->second->systems.size() != before.security.systems.size())
            throw std::runtime_error("Reset changed selected security identity or metadata");
        for (std::size_t s = 0; s < after.security.systems.size(); ++s) {
            const auto &value = description->systems[s], &fact = after.security.systems[s];
            const auto &old = existing->second->systems[s], &oldFact = before.security.systems[s];
            if (value.type != fact.type || value.level != fact.level || value.enabled != fact.enabled ||
                old.type != oldFact.type || old.level != oldFact.level || old.enabled != oldFact.enabled)
                throw std::runtime_error("Reset cannot map canonical and selected systems");
            description->systems[s].bypassed = old.bypassed;
        }
    }
    return description;
}
void GameSession::prepareComputerPublication(SessionSecurityChange &change, ScriptCancellation cancellation, bool reset) {
    auto &d = *change._data;
    SessionSecurityChange::Data::Computers publication;
    publication.cancellation = std::move(cancellation);
    publication.reset = reset;
    if (d.after->companyWorld)
        publication.authority = WorldAuthentication::captureWorld(*d.after->companyWorld);
    if (d.actorChanges || d.generated) {
        checkWorldOwners(*_state, *d.after);
        for (auto i = d.before->hosts.size(); i < d.after->hosts.size(); ++i) {
            const auto &host = d.after->hosts[i];
            if (_security->_computers.contains(host.address))
                throw std::runtime_error("New host already has a security description");
            const auto *computer = d.after->findComputer(host.address);
            publication.additions.emplace(host.address, _security->_rule.describe(host.address, _security->_bank,
                computer ? &computer->security : nullptr, _security->initializedFacts(host.address)));
        }
    }
    if (d.before->companyWorld) {
        for (std::size_t i = 0; i < d.before->companyWorld->computers.size(); ++i) {
            const auto &before = d.before->companyWorld->computers[i];
            const auto &after = d.after->companyWorld->computers[i];
            const bool records = before.records != after.records;
            const bool highSecurity = before.highSecurity != after.highSecurity;
            const bool topology = before.lanTopology != after.lanTopology;
            const bool siteClosed = !before.siteNotice && after.siteNotice.has_value();
            const bool entry = siteClosed || before.layout != after.layout || before.passwordChallenge != after.passwordChallenge;
            if (!records && !highSecurity && !topology && !entry && before.security == after.security && before.running == after.running &&
                before.revelationVersion == after.revelationVersion && before.revelationDate == after.revelationDate) continue;
            auto description = siteClosed ? _security->_rule.describe(after.address, _security->_bank, &after.security,
                _security->initializedFacts(after.address)) : _security->prepareDescription(before, after);
            if (siteClosed && !description) throw std::runtime_error("Closed site requires a security description");
            publication.changes.push_back({i, records, std::move(description), highSecurity, topology, entry, siteClosed});
            const auto &oldRecords = before.records.entries(), &newRecords = after.records.entries();
            const bool appendOnly = newRecords.size() >= oldRecords.size() &&
                std::equal(oldRecords.begin(),oldRecords.end(),newRecords.begin());
            if ((entry || (records && !appendOnly)) && d.before->connected &&
                before.address == d.before->computerAddressAt(d.before->route.back())) publication.revokeAccess = true;
        }
    }
    if (!d.beforeValidated) d.before->validate(*_security->_content);
    d.computers = std::move(publication);
}
std::optional<SessionAuthentication> GameSession::preparePasswordAuthentication(std::string_view code,
        std::shared_ptr<HighSecurityPresentation> child) {
    if (!security() || !_state->bootComplete || !_authentication->checkActive() ||
        !_security->_logs.checkActive() || _security->_epoch == UINT64_MAX || _accessEpoch == UINT64_MAX)
        throw std::logic_error("Password authentication requires a live remote connection");
    const auto *computer = _state->computerAt(_state->route.back());
    const bool protectedChild = computer && (hasBankAdministration(*_state, computer->address) ||
                                              lanMainServerPage() || lanAuthenticationPage());
    const auto *requirements = highSecurityRequirements(*_state);
    const auto *lanPassword = lanPasswordNode();
    const auto *challenge = passwordScreenChallenge();
    if (!computer || !challenge)
        throw std::logic_error("Password authentication requires known challenge facts");
    const auto role = _state->initializedWorld ? _state->initializedWorld->role(computer->address) : std::nullopt;
    const bool scopedStandalone = isScopedPasswordRole(role) || computer->layout == ComputerLayout::PlotPersonal;
    if (scopedStandalone && highSecurityRequired())
        throw std::logic_error("Fixed-site password requires a standalone challenge");
    if (protectedChild || lanPassword || scopedStandalone) {
        if (!child || !child->active() || !child->belongsTo(*this) ||
            child->challenge() != SecurityChallengeKind::Password ||
            (!scopedStandalone && !lanPassword && (!requirements ||
             std::ranges::none_of(*requirements,[](const auto &v){return v.kind==SecurityChallengeKind::Password;}))))
            throw std::logic_error("Password authentication requires its current protected child");
    } else if (child || role != InitializedComputerRole::InterNic || highSecurityRequired())
        throw std::logic_error("Password authentication requires a supported standalone screen");
    const auto revision = _revision, epoch = _accessEpoch;
    auto principal = _authentication->password(computer->address, code, challenge);
    if (!principal) return {};
    // PasswordScreen acceptance preserves the connection without a security event.
    auto data = std::make_unique<SessionSecurityChange::Data>();
    data->session = this; data->owner = _security; data->revision = revision;
    data->epoch = _security->_epoch; data->access = epoch;
    data->event = SecurityEvent::SystemsChanged;
    data->inputs = SessionSecurityChange::Data::Inputs(*_state);
    data->before = std::make_unique<SessionState>(*_state);
    data->after = std::make_unique<SessionState>(*_state);
    data->connection = std::make_unique<SessionSecurity::Connection>(*_security->_connection);
    data->prepareLogs(AccessLogEvent::Password);
    auto logs = std::unique_ptr<SessionSecurityChange>(new SessionSecurityChange(std::move(data)));
    SessionAuthentication result(this, revision, epoch, _state->profile.registration, _state->route, std::move(*principal));
    if (protectedChild || lanPassword) {
        result._access = lanPassword && lanPassword->kind == LanNodeKind::LogServer ? SessionAuthentication::Access::LanLogs :
            lanPassword ? SessionAuthentication::Access::LanNode : SessionAuthentication::Access::PasswordChild;
    }
    if (protectedChild || lanPassword || scopedStandalone) result._passwordSource = std::move(child);
    if (!currentAuthentication(result) || !currentSecurity(*logs))
        throw std::runtime_error("Password authentication became stale");
    result._security = std::move(logs);
    return result;
}
std::optional<SessionAuthentication> GameSession::prepareVoiceAuthentication(std::string_view sampleName,
        std::shared_ptr<HighSecurityPresentation> source) {
    if (!security() || !_state->bootComplete || !_authentication->checkActive() || _accessEpoch == UINT64_MAX ||
        !highSecurityRequired() || !source || !source->active() || !source->belongsTo(*this) ||
        source->challenge() != SecurityChallengeKind::Voice)
        throw std::logic_error("Voice authentication requires its current child page");
    const auto address = _state->computerAddressAt(_state->route.back());
    const auto *requirements = highSecurityRequirements(*_state);
    if (!requirements || std::ranges::none_of(*requirements,
            [](const auto &value) { return value.kind == SecurityChallengeKind::Voice; }))
        throw std::logic_error("Voice authentication requires a configured voice challenge");
    const auto before = *_state;
    const auto revision = _revision, epoch = _accessEpoch;
    auto principal = identifyVoice(*_security->_content, before, address, sampleName);
    if (!_state->sameWorld(before) || _revision != revision || _accessEpoch != epoch || !source->active())
        throw std::runtime_error("Voice authentication changed during preparation");
    if (!principal) return {};
    SessionAuthentication result(this, revision, epoch, before.profile.registration, before.route, std::move(*principal));
    result._access = SessionAuthentication::Access::VoiceChild;
    result._voiceSource = std::move(source);
    if (const auto *node = lanMainServerPage()) result._lanVoiceNode = node->id;
    if (!currentAuthentication(result)) throw std::runtime_error("Voice authentication became stale");
    return result;
}
SessionAuthentication GameSession::prepareVoiceReturn(const SessionAuthentication &identity) {
    if (identity._access != SessionAuthentication::Access::VoiceChild || identity._owner != this ||
        (identity._epoch != _accessEpoch && (!identity._lanVoiceNode || !retainsLanPage(*identity._lanVoiceNode))))
        throw std::logic_error("Voice return requires its retained current result");
    SessionAuthentication result(this, identity._revision, _accessEpoch, identity._registration, identity._route, identity._principal);
    result._access = SessionAuthentication::Access::VoiceChild;
    result._voiceSource = identity._voiceSource;
    if (!currentAuthentication(result)) throw std::logic_error("Voice return requires its retained current result");
    return result;
}
SessionHighSecurityChange GameSession::prepareSecurityPageChange(std::shared_ptr<HighSecurityPresentation> view,
        ScriptCancellation cancellation, std::unique_ptr<SessionSecurityChange> seed) {
    if (!view || !view->active() || (cancellation && cancellation->load()) || !security() || !_state->bootComplete ||
        !_authentication->checkActive() || !_security->_rule.checkActive() ||
        _security->_epoch == UINT64_MAX || _accessEpoch == UINT64_MAX)
        throw std::logic_error("Security preparation requires a current configured page");
    if (seed) {
        if (!currentSecurity(*seed) || !seed->_data->before || !_state->sameWorld(*seed->_data->before))
            throw std::logic_error("Child security preparation is stale or consumed");
        return SessionHighSecurityChange(std::move(seed), std::move(view));
    }
    auto data = std::make_unique<SessionSecurityChange::Data>();
    data->session = this; data->owner = _security; data->revision = _revision;
    data->epoch = _security->_epoch; data->access = _accessEpoch;
    data->event = SecurityEvent::SystemsChanged;
    data->inputs = SessionSecurityChange::Data::Inputs(*_state);
    data->before = std::make_unique<SessionState>(*_state);
    data->after = std::make_unique<SessionState>(*_state);
    data->connection = std::make_unique<SessionSecurity::Connection>(*_security->_connection);
    auto change = std::unique_ptr<SessionSecurityChange>(new SessionSecurityChange(std::move(data)));
    return SessionHighSecurityChange(std::move(change), std::move(view));
}
SessionHighSecurityChange GameSession::prepareHighSecurityChange(std::shared_ptr<HighSecurityPresentation> view,
        ScriptCancellation cancellation, std::unique_ptr<SessionSecurityChange> seed) {
    if (!_state || !highSecurityRequired() || !highSecurityRequirements(*_state))
        throw std::logic_error("High-security requirements are unknown");
    return prepareSecurityPageChange(std::move(view), std::move(cancellation), std::move(seed));
}
SessionHighSecurityChange GameSession::prepareHighSecurityReview(std::shared_ptr<HighSecurityPresentation> view,
        std::optional<SecurityChallengeKind> returnedChild, ScriptCancellation cancellation) {
    auto result = prepareHighSecurityChange(std::move(view), cancellation);
    const auto *identity = remoteIdentity();
    prepareHighSecurityCapture(result, returnedChild, identity ? identity->security : 10, std::move(cancellation));
    return result;
}
SessionHighSecurityChange GameSession::prepareHighSecurityReturn(std::shared_ptr<HighSecurityPresentation> source,
        SessionAuthentication authentication, ScriptCancellation cancellation) {
    if (!currentAuthentication(authentication) || authentication._access == SessionAuthentication::Access::Full ||
        authentication._access == SessionAuthentication::Access::BankAdministration ||
        authentication._access == SessionAuthentication::Access::LanNode)
        throw std::logic_error("High-security return requires a current child authentication");
    const auto child = authentication._access == SessionAuthentication::Access::PasswordChild
        ? SecurityChallengeKind::Password : authentication._access == SessionAuthentication::Access::VoiceChild
        ? SecurityChallengeKind::Voice : SecurityChallengeKind::Cypher;
    if (authentication._voiceSource && authentication._voiceSource->lock() != source)
        throw std::logic_error("Voice return requires its original result page");
    auto result = prepareHighSecurityChange(std::move(source), cancellation, std::move(authentication._security));
    prepareHighSecurityCapture(result, child, authentication._principal.security, std::move(cancellation));
    if (!currentAuthentication(authentication)) throw std::runtime_error("Child return proof became stale");
    result._authentication.emplace(std::move(authentication));
    return result;
}
void GameSession::prepareHighSecurityCapture(SessionHighSecurityChange &result,
        std::optional<SecurityChallengeKind> returnedChild, std::int32_t security, ScriptCancellation cancellation) {
    auto &d = *result._change->_data;
    const auto *description = securityComputer();
    if (!description) throw std::logic_error("High-security target has no security authority");
    const bool monitor = std::ranges::any_of(description->systems, [](const auto &s) {
        return s.type == 4 && s.enabled && !s.bypassed;
    });
    auto review = reviewHighSecurity(*_security->_content, *highSecurityRequirements(*d.after),
                                     returnedChild, security, monitor, cancellation);
    setHighSecurityRequirements(*d.after, std::move(review.challenges));
    if (review.traceRequests) {
        d.accounts = securityAccounts(*d.before);
        const SecurityContext context{*description, d.accounts, d.before->date, {}};
        for (unsigned i = 0; i < review.traceRequests; ++i) {
            const auto trace = _security->_rule.evaluate(SecurityEvent::TraceRequest, context,
                d.connection->snapshot.progress, SessionRandom(d.after->randomSeed));
            if (trace.caught) throw std::runtime_error("High-security trace cannot publish caught consequences");
            if (!d.connection->snapshot.progress.tracing && trace.state.tracing)
                d.traceTrigger = SecurityEvent::TraceRequest;
            d.connection->snapshot = {trace.state, trace.remaining};
            d.after->randomSeed = trace.random.state();
            d.after->worldNextUpdate = trace.state.nextUpdate;
        }
    }
    d.after->validate(*_security->_content);
    prepareComputerPublication(*result._change, std::move(cancellation), false);
    if (!currentSecurity(*result._change)) throw std::runtime_error("High-security review became stale or cancelled");
}
SessionHighSecurityChange GameSession::prepareHighSecurityFinish(std::shared_ptr<HighSecurityPresentation> view,
                                                               ScriptCancellation cancellation) {
    auto result = prepareHighSecurityChange(std::move(view), cancellation);
    auto &d = *result._change->_data;
    const auto address = d.before->computerAddressAt(d.before->route.back());
    auto finish = finishHighSecurity(*_security->_content, *highSecurityRequirements(*d.before), cancellation);
    setHighSecurityRequirements(*d.after, std::move(finish.challenges));
    if (finish.principal) {
        if (d.after->highSecurityHacks)
            d.after->highSecurityHacks = std::bit_cast<std::int32_t>(std::bit_cast<std::uint32_t>(*d.after->highSecurityHacks) + 1u);
        result._authentication.emplace(SessionAuthentication(this, _revision, _accessEpoch,
            d.before->profile.registration, d.before->route, *finish.principal));
        if (lanAuthenticationPage()) result._authentication->_access = SessionAuthentication::Access::LanNode;
        else if (hasBankAdministration(*d.before, address))
            result._authentication->_access = SessionAuthentication::Access::BankAdministration;
    }
    d.after->validate(*_security->_content);
    prepareComputerPublication(*result._change, std::move(cancellation), false);
    d.computers->score = true;
    if (!currentSecurity(*result._change)) throw std::runtime_error("High-security finish became stale or cancelled");
    return result;
}
bool GameSession::canOperateLanLocks() {
    return atLanAuthentication() && remoteIdentity() && _remoteAccess->_access == SessionAuthentication::Access::LanNode;
}
SessionHighSecurityChange GameSession::prepareLanLocks(std::shared_ptr<HighSecurityPresentation> view, bool enable) {
    const auto *node = currentLanNode();
    const bool bridge = node && node->isolationBridge.has_value();
    if (!bridge && !canOperateLanLocks())
        throw std::logic_error("LAN lock control requires its bridge or an authenticated server");
    auto result = bridge ? prepareSecurityPageChange(std::move(view), _security->_cancellation)
                         : prepareHighSecurityChange(std::move(view), _security->_cancellation);
    auto &change = *result._change->_data;
    const auto path = lanPath();
    change.lanLockPath.emplace(path.begin(), path.end());
    const auto address = change.after->computerAddressAt(change.after->route.back());
    auto &topology = *std::ranges::find(change.after->companyWorld->computers, address, &SessionComputer::address)->lanTopology;
    using LockSlots = std::span<const std::optional<std::uint32_t>>;
    const auto slots = bridge ? LockSlots(node->isolationBridge->locks) : LockSlots(node->authentication->locks);

    const auto target = bridge ? "org.hackerelite.base:world.lan-isolation" : "org.hackerelite.base:world.lan-locks";
    const auto feature = bridge ? "lan-isolation-v1" : "lan-locks-v1";
    const auto &content = *_security->_content;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto operation = exports.find("apply");
    if (!selected.requirements.contains(feature) || selected.declaration.stateSchema ||
        exports.size() != 1 || operation == exports.end() ||
        operation->second.arguments != std::vector{ScriptKind::Boolean} || operation->second.result != ScriptKind::Boolean)
        throw std::logic_error("LAN locks require stateless apply(boolean) -> boolean");
    bool invoking = false;
    const auto slot = [&](const ScriptValue &argument) -> const std::optional<std::uint32_t> & {
        const auto index = std::get<std::int64_t>(argument);
        if (!invoking || index < 0 || index >= static_cast<std::int64_t>(slots.size()))
            throw std::logic_error("LAN lock slot is unavailable");
        return slots[index];
    };
    auto rule = content.activate(target, {
        {"present", {ScriptKind::Integer}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
            return slot(a[0]).has_value();
        }},
        {"on_path", {ScriptKind::Integer}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
            const auto id = slot(a[0]);
            return id && std::ranges::find(*change.lanLockPath, *id) != change.lanLockPath->end();
        }},
        {"set", {ScriptKind::Integer, ScriptKind::String, ScriptKind::Boolean}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto id = slot(a[0]);
                const auto &field = std::get<std::string>(a[1]);
                if (!id || (field != "enabled" && (bridge || field != "auxiliary")))
                    throw std::logic_error("LAN lock write is outside the current node's controls");
                auto &lock = *topology.find(*id)->lock;
                (field == "enabled" ? lock.enabled : lock.auxiliary) = std::get<bool>(a[2]);
                return {};
            }},
    }, _security->_cancellation);
    const std::array<ScriptValue, 1> arguments{enable};
    invoking = true;
    const auto affected = std::get<bool>(rule->invoke("apply", arguments, _security->_cancellation));
    invoking = false;
    if (affected) result._lanNavigation = bridge ? SessionHighSecurityChange::LanNavigation::ResetToEntry
                                                 : SessionHighSecurityChange::LanNavigation::OpenView;
    change.after->validate(content);
    prepareComputerPublication(*result._change, _security->_cancellation, false);
    if (!currentSecurity(*result._change)) throw std::runtime_error("LAN lock controls became stale");
    return result;
}
void GameSession::commitHighSecurity(SessionHighSecurityChange &change) {
    const auto view = change._view.lock();
    if (!view || !view->active()) change._retired = true;
    if (!change._change || change._retired ||
        (change._authentication && !currentAuthentication(*change._authentication)))
        throw std::logic_error("High-security preparation is stale, consumed or retired");
    commitSecurity(*change._change);
    if (change._authentication) publishAuthentication(*change._authentication);
    if (change._lanNavigation == SessionHighSecurityChange::LanNavigation::ResetToEntry) resetLanPath();
    change._change.reset();
}
std::vector<std::string> GameSession::preparePlayerDisconnect(SessionSecurityChange::Data &data,
                                                              SessionState &candidate, SecurityState current) {
    const auto &owner = data.owner;
    if (candidate.route.size() < 2) throw std::logic_error("Player disconnect requires a captured route");
    const auto address = candidate.computerAddressAt(candidate.route.back());
    const auto *beforeComputer = data.before->findComputer(address);
    const auto *computer = candidate.findComputer(address);
    const auto accepted = owner->_computers.find(address);
    if (bool(beforeComputer) != bool(computer) || accepted == owner->_computers.end())
        throw std::runtime_error("Player disconnect target is unavailable");
    const auto description = beforeComputer ? owner->prepareDescription(*beforeComputer,*computer) : accepted->second;
    if (!description) throw std::runtime_error("Player disconnect security is unavailable");
    current.nextUpdate = candidate.worldNextUpdate;
    data.accounts = securityAccounts(candidate);
    const SecurityContext context{*description,data.accounts,candidate.date,{}};
    data.prepareLogs(candidate,AccessLogEvent::Disconnect,{.tracing=current.tracing,
        .traced=current.tracing && std::size_t(current.cursor)==candidate.route.size()-1});
    const auto stopped = owner->_rule.evaluate(SecurityEvent::Disconnect,context,current,SessionRandom(candidate.randomSeed));
    candidate.randomSeed = stopped.random.state();
    candidate.worldNextUpdate = stopped.state.nextUpdate;
    // Exposed-route selection uses the cursor from before EndAttack.
    auto lost = owner->prepareReset(candidate,current.cursor,data.accounts,&data.breaches);
    candidate.route = {"127.0.0.1"}; candidate.connected = false;
    candidate.validate(*owner->_content);
    data.outcome = SecurityCaughtOutcome::Disconnect;
    data.connection.reset();
    return lost;
}
std::optional<SessionSecurityChange> GameSession::prepareGatewayDestruction(TaskHandle handle, const ContentSet &content) {
    const auto *device = gatewayDevice(handle);
    if (!device || device->kind != GatewaySecurityDevice::SelfDestruct)
        throw std::logic_error("Gateway self destruct requires a live driver");
    return prepareGatewayReplacement(content, {});
}
std::optional<SessionSecurityChange> GameSession::prepareGatewayReplacement(const ContentSet &content,
                                                                          std::optional<std::int64_t> revelationElapsed) {
    if (!_state || !_state->bootComplete ||
        _state->obituary || !usesGameplay(content) || !_security || !_authentication ||
        (_state->connected && !security()) || _security->_epoch == UINT64_MAX || _accessEpoch == UINT64_MAX)
        throw std::logic_error("Gateway replacement requires a live session");

    using Kind = ScriptKind;
    const auto selected = content.behavior(gatewayDeviceTarget);
    if (revelationElapsed && !selected.requirements.contains("gateway-revelation-v1")) return {};
    if (!selected.requirements.contains("gateway-devices-v1") || selected.declaration.stateSchema)
        throw std::runtime_error("Gateway self destruct requires a stateless gateway-devices-v1 provider");

    const auto cancellation = _security->_cancellation;
    auto gateway = _state->gateway;
    bool running = false, replaced = false;
    auto instance = content.activate(gatewayDeviceTarget, {
        {"replace_gateway", {Kind::String, Kind::Integer, Kind::Integer, Kind::Integer}, Kind::Nil,
         [&](auto args) -> ScriptValue {
            const auto cpu = std::get<std::int64_t>(args[1]), modem = std::get<std::int64_t>(args[2]),
                       memory = std::get<std::int64_t>(args[3]);
            if (!running || replaced || cpu < 1 || cpu > 100000 || modem < 1 || modem > 100000 ||
                memory < 1 || memory > static_cast<std::int64_t>(FileBank::maxCapacity))
                throw std::runtime_error("Invalid replacement gateway");
            GatewayDefinitions definitions;
            definitions.load(_security->_resources);
            const auto *definition = definitions.find(std::get<std::string>(args[0]));
            if (!definition) definition = &definitions.entries().front();
            gateway.definition = definition->name;
            gateway.definitionValue = definition->cost;
            gateway.snapshot.reset();
            gateway.cpus = {static_cast<std::uint32_t>(cpu)};
            gateway.modem = static_cast<std::uint32_t>(modem);
            gateway.memory = static_cast<std::uint32_t>(memory);
            gateway.files = FileBank::restore({}, std::vector<std::int32_t>(gateway.memory, -1), true, gateway.files.nextId());
            gateway.security.clear();
            gateway.upgrades.clear();
            gateway.proximity = 0;
            if (gateway.instanceId)
                gateway.instanceId = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(*gateway.instanceId) + 1u);
            gateway.selfDestructed = true;
            replaced = true;
            return {};
        }},
        {"gateway_file", {Kind::String, Kind::Integer, Kind::Integer, Kind::Integer}, Kind::Nil,
         [&](auto args) -> ScriptValue {
            const auto size = std::get<std::int64_t>(args[1]), category = std::get<std::int64_t>(args[2]),
                       slot = std::get<std::int64_t>(args[3]);
            if (!running || !replaced || size < 1 || size > gateway.memory || category < 1 || category > 10 ||
                slot < 0 || slot >= gateway.memory || !gateway.files.insert({std::get<std::string>(args[0]),
                    2, static_cast<std::int32_t>(size), 0, 0, 1.f, static_cast<std::int32_t>(category)},
                    static_cast<std::int32_t>(slot)))
                throw std::runtime_error("Replacement gateway file cannot be placed");
            return {};
        }}
    }, cancellation);
    running = true;
    bool changed;
    if (revelationElapsed) {
        const std::array<ScriptValue, 2> args{*revelationElapsed, revelationReleased(content, *_state)};
        changed = std::get<bool>(instance->invoke("revelation", args, cancellation));
    } else {
        const auto installed = gatewayDeviceInstalled(_state->gateway, GatewaySecurityDevice::SelfDestruct);
        const std::array<ScriptValue, 1> args{installed};
        changed = std::get<bool>(instance->invoke("destruct", args, cancellation));
        if (changed && !installed)
            throw std::runtime_error("Gateway self destruct requires an installed device");
    }
    running = false;
    if (changed != replaced)
        throw std::runtime_error("Gateway replacement returned an invalid outcome");
    if (!changed) return {};

    auto data = std::make_unique<SessionSecurityChange::Data>();
    data->session = this;
    data->owner = _security;
    data->event = SecurityEvent::SystemsChanged;
    data->revision = _revision;
    data->epoch = _security->_epoch;
    data->access = _accessEpoch;
    data->inputs = SessionSecurityChange::Data::Inputs(*_state);
    data->before = std::make_unique<SessionState>(*_state);
    data->after = std::make_unique<SessionState>(*_state);
    data->after->gateway = std::move(gateway);
    data->gatewayReplacement = true;
    data->world = true;
    data->outcome = SecurityCaughtOutcome::Disconnect;
    std::vector<std::string> lost;
    if (_state->connected) {
        data->terminalTrace = _security->_connection->snapshot;
        lost = preparePlayerDisconnect(*data, *data->after, data->terminalTrace->progress);
    }
    data->after->validate(content);
    SessionSecurityChange change(std::move(data));
    prepareComputerPublication(change, cancellation, false);
    change._data->computers->lostLogins = std::move(lost);
    if (!currentSecurity(change)) throw std::runtime_error("Gateway replacement became stale");
    return change;
}
SessionConsoleChange GameSession::prepareConsole(ConsoleRequest request, ScriptCancellation cancellation,
                                                  std::optional<std::uint32_t> retainedLanOwner) {
    return prepareConsole(std::move(request), std::move(cancellation), retainedLanOwner, nullptr);
}
SessionConsoleChange GameSession::prepareConsoleEntry(const RetainedLanMenuChoice *choice) {
    return prepareConsole({ConsoleAction::Enter}, {}, {}, choice);
}
SessionConsoleChange GameSession::prepareConsole(ConsoleRequest request, ScriptCancellation cancellation,
                                                 std::optional<std::uint32_t> retainedLanOwner,
                                                 const RetainedLanMenuChoice *choice) {
    if ((cancellation && cancellation->load()) || !security() ||
        !(choice ? request.action == ConsoleAction::Enter && permitsRetainedLanEntry(*choice, RemoteOperation::OpenConsole) :
            retainedLanOwner ? request.action != ConsoleAction::Enter && retainsLanPage(*retainedLanOwner) &&
            lanMainServerPage() && !remotePrincipal() : permitsRemote(RemoteOperation::OpenConsole)) ||
        !_authentication->checkActive() || !_security->_console.checkActive() ||
        !_authentication->matchesWorld(_state->companyWorld, _state->initializedWorld, _state->criminal) ||
        _security->_epoch == UINT64_MAX || _accessEpoch == UINT64_MAX)
        throw std::logic_error("Console requires a live authorized connection");
    const auto address = _state->computerAddressAt(_state->route.back());
    const auto *computer = _state->findComputer(address);
    const auto *host = _state->findHost(address);
    const auto *description = securityComputer();
    const bool test = _state->initializedWorld &&
        _state->initializedWorld->role(address) == InitializedComputerRole::UplinkTest;
    if (!computer || !host || !host->files || !computer->logs || !description ||
        (computer->security.type != 2 && !(computer->security.type == 4 && computer->highSecurity) && !test && !lanMainServerPage()))
        throw std::logic_error("Console target is unsupported or incomplete");
    auto data = std::make_unique<SessionSecurityChange::Data>();
    data->session = this; data->owner = _security; data->revision = _revision;
    data->epoch = _security->_epoch; data->access = _accessEpoch;
    data->event = SecurityEvent::SystemsChanged;
    data->inputs = SessionSecurityChange::Data::Inputs(*_state);
    data->before = std::make_unique<SessionState>(*_state); data->after = std::make_unique<SessionState>(*_state);
    data->connection = std::make_unique<SessionSecurity::Connection>(*_security->_connection);
    data->world = true; data->console = true;
    auto outcome = ConsoleOutcome::Opened;
    std::optional<std::vector<std::string>> lost;
    if (request.action == ConsoleAction::Enter) data->prepareLogs(AccessLogEvent::Console);
    else if (request.action == ConsoleAction::Run) {
        outcome = ConsoleOutcome::Declined;
        const auto *file = request.directory == ConsoleDirectory::User ? findConsoleFile(*host->files, request.program) : nullptr;
        if (file && file->data.type == 2) {
            const auto &progress = data->connection->snapshot.progress;
            auto trace = PlotTrace::Idle;
            if (progress.tracing)
                trace = std::size_t(progress.cursor) == _state->route.size() - 1 ? PlotTrace::Traced : PlotTrace::Tracing;
            const auto program = runPlotProgram(*_security->_content, *data->after, address, file->data,
                                                {trace, description}, cancellation);
            data->plot.revelationReleases += program.revelationReleases;
            if (program.launchAttempted && _state->route.back() == address) {
                data->terminalTrace = data->connection->snapshot;
                lost = preparePlayerDisconnect(*data, *data->after, data->terminalTrace->progress);
                outcome = ConsoleOutcome::Disconnected;
            } else if (program.tracerInstalled) {
                outcome = ConsoleOutcome::TracerInstalled;
            } else if (program.ran) {
                outcome = ConsoleOutcome::Applied;
                if (request.program == "faith") {
                    const auto version = data->after->findComputer(address)->revelationVersion;
                    if (version) outcome = *version <= 0.0f ? ConsoleOutcome::FaithSucceeded : ConsoleOutcome::FaithFailed;
                }
            }
        }
    } else {
        auto result = _security->_console.prepare(
            {description->systems, &*host->files, &*computer->logs, _state->date, !lanMainServerPage()}, request);
        outcome = result.outcome;
        auto &after = *data->after;
        auto &target = *std::ranges::find(after.companyWorld->computers, address, &SessionComputer::address);
        if (result.files) std::ranges::find(after.hosts, address, &SessionHost::address)->files = std::move(result.files);
        if (result.logs) target.logs = std::move(result.logs);
        if (result.stopped) target.running = false;
    }
    data->after->validate(*_security->_content);
    auto change = std::make_unique<SessionSecurityChange>(SessionSecurityChange(std::move(data)));
    prepareComputerPublication(*change, std::move(cancellation), lost.has_value());
    if (lost) change->_data->computers->lostLogins = std::move(*lost);
    if (!currentSecurity(*change)) throw std::runtime_error("Console preparation became stale or cancelled");
    return SessionConsoleChange(std::move(change), outcome);
}
void GameSession::commitConsole(SessionConsoleChange &change) {
    if (!change._change) throw std::logic_error("Consumed console preparation");
    commitSecurity(*change._change);
    change._change.reset();
}
SessionSecurityChange GameSession::prepareSecurityReset(ScriptCancellation cancellation) {
    return prepareSecurityReset(std::nullopt,std::move(cancellation));
}
SessionSecurityChange GameSession::prepareSecurityReset(std::optional<std::int32_t> cursor, ScriptCancellation cancellation) {
    if ((cancellation && cancellation->load()) || !_state || !_state->bootComplete || !_security || !_authentication ||
        !_authentication->checkActive() || !_authentication->matchesWorld(_state->companyWorld, _state->initializedWorld, _state->criminal) ||
        !_security->_rule.checkActive() || !_security->_reset.checkActive() || _security->_epoch == UINT64_MAX ||
        _accessEpoch == UINT64_MAX || (_state->connected && !security()) || (cursor && !_state->connected))
        throw std::logic_error("Security reset requires a live consistent session");
    auto data = std::make_unique<SessionSecurityChange::Data>();
    data->session = this; data->owner = _security; data->revision = _revision;
    data->epoch = _security->_epoch; data->access = _accessEpoch;
    data->event = cursor ? SecurityEvent::Disconnect : SecurityEvent::SystemsChanged;
    data->inputs = SessionSecurityChange::Data::Inputs(*_state);
    data->before = std::make_unique<SessionState>(*_state); data->after = std::make_unique<SessionState>(*_state);
    if (_state->connected) data->connection = std::make_unique<SessionSecurity::Connection>(*_security->_connection);
    if (cursor) data->accounts = securityAccounts(*data->before);
    if (cursor) {
        const auto &progress = _security->_connection->snapshot.progress;
        data->prepareLogs(AccessLogEvent::Disconnect, {.tracing = progress.tracing,
            .traced = progress.tracing && std::size_t(progress.cursor) == data->before->route.size() - 1});
    }
    const auto lost = _security->prepareReset(*data->after,cursor,data->accounts,&data->breaches);
    data->world = !cursor;
    SessionSecurityChange change(std::move(data));
    prepareComputerPublication(change,std::move(cancellation),true);
    change._data->computers->lostLogins = lost;
    if (!currentSecurity(change)) throw std::runtime_error("Security reset preparation is stale or cancelled");
    return change;
}
SessionConnectionChange GameSession::prepareConnection(std::vector<std::string> route, bool connected,
                                                       const ContentSet &content) {
    if (!_state || !_state->bootComplete || !usesGameplay(content) || _accessEpoch == UINT64_MAX ||
        (_security && _security->_epoch == UINT64_MAX))
        throw std::logic_error("Connection preparation requires a live booted session");
    auto candidate = *_state;
    candidate.route = route; candidate.connected = connected;
    candidate.validate(content);
    std::unique_ptr<SessionSecurityChange> securityChange;
    ConnectionOutcome outcome = ConnectionOutcome::Allowed;
    const auto admit = [&](WorldAuthentication &authentication) {
        const auto &last = candidate.route.back(), &previous = candidate.route[candidate.route.size() - 2];
        return authentication.connection({last, candidate.computerAddressAt(last)},
                                         {previous, candidate.computerAddressAt(previous)});
    };
    if (_state->connected) {
        if (!security()) throw std::logic_error("Disconnect requires current security authority");
        securityChange = std::make_unique<SessionSecurityChange>(
            prepareSecurityReset(_security->_connection->snapshot.progress.cursor,{}));
        candidate = securityChange->state();
        candidate.route = std::move(route); candidate.connected = connected;
        auto &d = *securityChange->_data;
        if (connected) {
            const auto destination = candidate.computerAddressAt(candidate.route.back());
            const auto existing = _security->_computers.find(destination);
            if (existing == _security->_computers.end() || !existing->second)
                throw std::runtime_error("Selected security rule does not describe the destination");
            auto description = existing->second;
            for (const auto &value : d.computers->changes)
                if (candidate.companyWorld->computers[value.computer].address == destination)
                    description = value.description;
            WorldAuthentication authority(content,_security->_cancellation,
                candidate.companyWorld ? &*candidate.companyWorld : nullptr,
                candidate.initializedWorld ? &*candidate.initializedWorld : nullptr,
                candidate.criminal ? &*candidate.criminal : nullptr);
            d.accounts = securityAccounts(candidate,authority);
            SecurityState progress; progress.nextUpdate = candidate.worldNextUpdate;
            const SecurityContext context{*description,d.accounts,candidate.date,{}};
            const auto evaluation = _security->_rule.evaluate(SecurityEvent::Connect,context,progress,SessionRandom(candidate.randomSeed));
            if (evaluation.caught) throw std::runtime_error("Connect cannot publish caught-hack consequences");
            candidate.randomSeed = evaluation.random.state(); candidate.worldNextUpdate = evaluation.state.nextUpdate;
            d.connection = std::make_unique<SessionSecurity::Connection>(SessionSecurity::Connection{
                candidate.route,candidate.profile.registration,{evaluation.state,evaluation.remaining}});
            d.target = static_cast<std::size_t>(std::ranges::find(candidate.hosts,destination,&SessionHost::address)-candidate.hosts.begin());
            d.event = SecurityEvent::Connect;
            outcome = admit(authority);
        } else d.connection.reset();
        // Route publication retires access once after all game fields commit.
        d.computers->revokeAccess = false;
    } else if (connected) {
        securityChange = std::make_unique<SessionSecurityChange>(prepareSecurity(SecurityEvent::Connect,candidate));
        candidate = securityChange->state();
        outcome = admit(*_authentication);
    }
    if (outcome != ConnectionOutcome::Allowed) { candidate.route = {"127.0.0.1"}; candidate.connected = false; }
    if (candidate.connected)
        recordPlotSiteVisit(content, candidate, candidate.computerAddressAt(candidate.route.back()), _security->_cancellation);
    candidate.validate(content);
    if (securityChange) {
        *securityChange->_data->after = candidate;
        if (connected && outcome == ConnectionOutcome::Allowed) securityChange->_data->prepareLogs(AccessLogEvent::Connect);
        if (!currentSecurity(*securityChange)) throw std::runtime_error("Connection reset preparation is stale");
    }
    auto result = SessionConnectionChange(this,_revision,_accessEpoch,_state->route,std::move(candidate.route),_state->connected,candidate.connected);
    result._outcome = outcome; result._security = std::move(securityChange);
    return result;
}
SessionConnectionChange GameSession::prepareProtovisionClose(const ContentSet &content) {
    constexpr auto target = "org.hackerelite.base:world.protovision-completion";
    constexpr std::uint32_t legacyObjective = 11;
    if (!security() || !_state->initializedWorld ||
        _state->initializedWorld->role(_state->route.back()) != InitializedComputerRole::Protovision ||
        !permitsRemote(RemoteOperation::BrowseGames))
        throw std::logic_error("Simulation close requires its authenticated game server");
    auto result = prepareConnection({_state->route.front()}, false, content);
    auto &change = *result._security;
    auto &after = *change._data->after;
    if (!after.progress) throw std::runtime_error("Special-mission progress is unavailable");

    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const bool selectsObjective = selected.requirements.contains("protovision-completion-v2");
    const auto finish = selected.declaration.exports.find("finish");
    if (selected.declaration.stateSchema || finish == selected.declaration.exports.end() ||
        finish->second.arguments != std::vector{Boolean} || finish->second.result != Nil)
        throw std::runtime_error("Protovision completion requires a stateless finish rule");

    struct Completion {
        std::uint32_t objective;
        SessionNews article;
    };
    std::optional<Completion> completion;
    bool invoking = false;
    const auto objective = [&](const ScriptValue &input) {
        const auto number = std::get<std::int64_t>(input);
        if (!invoking || number < 0 || number > UINT32_MAX)
            throw std::logic_error("Invalid simulation objective");
        return static_cast<std::uint32_t>(number);
    };
    const auto stageCompletion = [&](std::uint32_t number, std::span<const ScriptValue> keys) -> ScriptValue {
        if (!invoking || after.progress->completedObjectives.contains(number) || completion ||
            !after.news || after.news->size() >= 4096)
            throw std::logic_error("Special mission or news archive cannot accept this completion");
        completion = Completion{number, {after.date, 0, " ", " ",
            SessionText{target, std::get<std::string>(keys[0]), {}},
            SessionText{target, std::get<std::string>(keys[1]), {}}}};
        return {};
    };
    try {
        std::vector<ScriptHostFunction> hosts;
        if (selectsObjective) {
            hosts.push_back({"objective_completed", {Integer}, Boolean, [&](auto args) -> ScriptValue {
                return after.progress->completedObjectives.contains(objective(args[0]));
            }});
            hosts.push_back({"complete", {Integer, String, String}, Nil, [&](auto args) -> ScriptValue {
                return stageCompletion(objective(args[0]), args.subspan(1));
            }});
        } else {
            hosts.push_back({"complete", {String, String}, Nil, [&](auto args) -> ScriptValue {
                return stageCompletion(legacyObjective, args);
            }});
        }
        auto rule = content.activate(target, std::move(hosts), _security->_cancellation);
        invoking = true;
        const std::array<ScriptValue, 1> args{
            !selectsObjective && after.progress->completedObjectives.contains(legacyObjective)};
        rule->invoke("finish", args, _security->_cancellation);
        if (completion) {
            after.news->insert(after.news->begin(), std::move(completion->article));
            after.progress->completedObjectives.insert(completion->objective);
            (void)encodeSessionRecord(after, content);
            change._data->world = true;
        }
        if (!currentSecurity(change)) throw std::runtime_error("Simulation close became stale");
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Protovision completion failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Protovision completion failed: " + selected.provider); }
    return result;
}
SessionConnectionChange GameSession::prepareMainframeConnection(std::vector<std::string> route, const ContentSet &content) {
    const auto *computer = !_state || route.empty() ? nullptr : _state->findComputer(route.back());
    if (!computer || computer->security.type != 4 || !computer->highSecurity)
        throw std::logic_error("Mainframe entry requires captured type-4 requirements");
    auto result = prepareConnection(std::move(route), true, content);
    if (result.outcome() != ConnectionOutcome::Allowed) return result;
    auto &change = *result._security;
    auto &d = *change._data;
    auto &target = *std::ranges::find(d.after->companyWorld->computers, d.after->route.back(), &SessionComputer::address);
    const auto description = _security->prepareDescription(*d.before->findComputer(target.address), target);
    if (!description) throw std::logic_error("Mainframe entry has no security authority");
    const bool monitor = std::ranges::any_of(description->systems, [](const auto &system) {
        return system.type == 4 && system.enabled && !system.bypassed;
    });
    const auto review = reviewHighSecurity(content, *target.highSecurity, {}, 10, monitor, _security->_cancellation);
    target.highSecurity = review.challenges;
    const SecurityContext context{*description, d.accounts, d.after->date, {}};
    for (unsigned i = 0; i < review.traceRequests; ++i) {
        const auto trace = _security->_rule.evaluate(SecurityEvent::TraceRequest, context,
            d.connection->snapshot.progress, SessionRandom(d.after->randomSeed));
        if (trace.caught) throw std::runtime_error("Mainframe entry cannot publish caught consequences");
        if (!d.connection->snapshot.progress.tracing && trace.state.tracing) d.traceTrigger = SecurityEvent::TraceRequest;
        d.connection->snapshot = {trace.state, trace.remaining};
        d.after->randomSeed = trace.random.state(); d.after->worldNextUpdate = trace.state.nextUpdate;
    }
    d.after->validate(content);
    const bool reset = d.computers && d.computers->reset;
    auto lostLogins = d.computers ? d.computers->lostLogins : std::vector<std::string>{};
    prepareComputerPublication(change, _security->_cancellation, reset);
    d.computers->lostLogins = std::move(lostLogins);
    d.computers->revokeAccess = false;
    if (!currentSecurity(change)) throw std::runtime_error("Mainframe entry became stale or cancelled");
    return result;
}
SessionSecurityChange GameSession::prepareSystemDisable(SecurityDisableRequest request, ScriptCancellation cancellation) {
    return std::move(*prepareSystemFlags(request, nullptr, std::move(cancellation)));
}
std::optional<SessionSecurityChange> GameSession::prepareSystemToggle(std::size_t index,
                                                                    const SecuritySystemState &expected) {
    if (!permitsRemote(RemoteOperation::AdministerHost))
        throw std::logic_error("Device toggle requires current administrator access");
    return prepareSystemFlags({std::span(&index, 1)}, &expected, {});
}
std::optional<SessionSecurityChange> GameSession::prepareSystemFlags(SecurityDisableRequest request,
    const SecuritySystemState *toggle, ScriptCancellation cancellation) {
    if ((cancellation && cancellation->load()) || !_state || !_state->bootComplete || !_authentication ||
        !_authentication->checkActive() || !securityComputer() ||
        _security->_epoch == UINT64_MAX)
        throw std::logic_error("System disable requires a live supported endpoint");
    const bool local = !_state->connected;
    const auto address = _state->computerAddressAt(_state->route.back());
    const auto *computer = _state->findComputer(address);
    const auto existing = _security->_computers.find(address);
    if (!computer || existing == _security->_computers.end() || !existing->second)
        throw std::logic_error("System disable requires a canonical target");
    const auto mapped = [&](const SecurityComputer &value, const SecurityComputer &facts) {
        if (value.systems.size() != facts.systems.size()) return false;
        for (std::size_t i = 0; i < facts.systems.size(); ++i)
            if (value.systems[i].type != facts.systems[i].type || value.systems[i].level != facts.systems[i].level ||
                value.systems[i].enabled != facts.systems[i].enabled) return false;
        return true;
    };
    if (!mapped(*existing->second, computer->security))
        throw std::runtime_error("System disable cannot map the selected description to canonical systems");
    std::array<bool, WorldSecurity::maxSystems> selected{};
    for (const auto index : request.systems) {
        if (index >= computer->security.systems.size() || selected[index])
            throw std::invalid_argument("System disable index is outside its captured scope or repeated");
        selected[index] = true;
    }
    if (toggle) {
        const auto index = request.systems.front();
        const auto &systems = existing->second->systems;
        if (local || systems[index] != *toggle)
            throw std::logic_error("Device toggle no longer matches its captured slot");
        const auto running = [](const SecuritySystemState &system) {
            return system.enabled && !system.bypassed;
        };
        const auto proxy = std::ranges::any_of(systems, [&](const auto &system) {
            return system.type == 1 && running(system);
        });
        const auto otherMonitor = std::ranges::any_of(systems, [&](const auto &system) {
            return &system != &systems[index] && system.type == 4 && running(system);
        });
        constexpr auto target = "org.hackerelite.base:security.device-toggle";
        const auto &content = *_security->_content;
        const auto selectedRule = content.behavior(target);
        const auto decision = selectedRule.declaration.exports.find("decide");
        const std::vector signature{ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean,
                                    ScriptKind::Boolean, ScriptKind::Boolean};
        if (!selectedRule.requirements.contains("security-device-toggle-v1") || selectedRule.declaration.stateSchema ||
            selectedRule.declaration.exports.size() != 1 || decision == selectedRule.declaration.exports.end() ||
            decision->second.arguments != signature || decision->second.result != ScriptKind::String)
            throw std::logic_error("Invalid security device toggle contract");
        auto rule = content.activate(target, {}, cancellation);
        const std::array<ScriptValue, 5> args{std::int64_t(toggle->type), toggle->enabled, toggle->bypassed,
                                             proxy, otherMonitor};
        const auto outcome = std::get<std::string>(rule->invoke("decide", args, cancellation));
        if (outcome == "denied") return {};
        if (outcome != "toggle" && outcome != "trace")
            throw std::logic_error("Invalid security device toggle outcome");
        request.trace = outcome == "trace";
    }
    auto data = std::make_unique<SessionSecurityChange::Data>();
    data->session = this;
    data->event = request.trace ? SecurityEvent::TraceRequest : SecurityEvent::SystemsChanged;
    data->administratorToggle = toggle != nullptr;
    data->inputs = SessionSecurityChange::Data::Inputs(*_state);
    data->owner = _security;
    data->revision = _revision;
    data->epoch = _security->_epoch;
    data->access = _accessEpoch;
    data->before = std::make_unique<SessionState>(*_state);
    data->after = std::make_unique<SessionState>(*_state);
    data->before->validate(*_security->_content);
    data->accounts = securityAccounts(*data->before);
    data->target = static_cast<std::size_t>(std::ranges::find(_state->hosts, address, &SessionHost::address) - _state->hosts.begin());
    const auto position = static_cast<std::size_t>(computer - _state->companyWorld->computers.data());
    auto &after = data->after->companyWorld->computers[position];
    for (const auto index : request.systems) after.security.systems[index].enabled = toggle && !toggle->enabled;
    auto description = existing->second;
    if (after.security != computer->security) {
        description = _security->_rule.describe(address, _security->_bank, &after.security, _security->initializedFacts(address));
        if (!description || !mapped(*description, after.security) || description->type != existing->second->type ||
            description->speed != existing->second->speed || description->action != existing->second->action)
            throw std::runtime_error("System disable changed selected system identity or description metadata");
        for (std::size_t i = 0; i < description->systems.size(); ++i)
            description->systems[i].bypassed = existing->second->systems[i].bypassed;
    }
    SecurityContext context{*description, data->accounts, data->before->date, {}};
    auto progress = local ? SecurityState{} : _security->_connection->snapshot.progress;
    progress.nextUpdate = data->before->worldNextUpdate;
    auto result = _security->_rule.evaluate(data->event, context, progress, SessionRandom(data->before->randomSeed));
    if (result.caught) throw std::runtime_error("System disable cannot publish caught-hack consequences");
    if (local) {
        auto quiet = result.state; quiet.nextUpdate = progress.nextUpdate;
        if (quiet != progress || result.remaining != 0)
            throw std::runtime_error("Local system changes cannot publish remote tracing or monitor state");
    } else data->connection = std::make_unique<SessionSecurity::Connection>(SessionSecurity::Connection{
        data->before->route, data->before->profile.registration, {result.state, result.remaining}});
    data->after->randomSeed = result.random.state();
    data->after->worldNextUpdate = result.state.nextUpdate;
    data->after->validate(*_security->_content);
    data->computers.emplace(SessionSecurityChange::Data::Computers{
        {{position,false,std::move(description)}},data->after->companyWorld,std::move(cancellation),false,false,false,{}});
    SessionSecurityChange change(std::move(data));
    if (!currentSecurity(change)) throw std::runtime_error("System disable preparation is stale or cancelled");
    return change;
}
SessionSecurityChange GameSession::prepareSecurity(SecurityEvent event, const SessionState &source, std::string login,
                                                  SecurityPreparation preparation, std::optional<std::int32_t> loginSecurity,
                                                  std::optional<std::uint32_t> now) {
    const bool world = preparation != SecurityPreparation::SecurityOnly;
    if (!_state || _state->obituary || !_state->bootComplete || !_security || !_authentication || !_authentication->checkActive() ||
        !_security->_rule.checkActive() || _security->_epoch == UINT64_MAX || _accessEpoch == UINT64_MAX ||
        source.account.bank != _security->_bank || !_authentication->matchesWorld(source.companyWorld, source.initializedWorld, source.criminal))
        throw std::logic_error("Security preparation requires a live supported session");
    if (event == SecurityEvent::Disconnect)
        throw std::invalid_argument("Disconnect security teardown follows connection publication");
    if (!world && event == SecurityEvent::Update &&
        (supportsLiveComputerActivity(source) || hasRecipientMail(source) ||
         (source.worldSchedule && !source.worldSchedule->events.empty() &&
          source.date > source.worldSchedule->events.front().date)))
        throw std::logic_error("Computer activity, queued mail or due events require a prepared world update");
    const auto owner = _security;
    if (event != SecurityEvent::Connect && source.connected && !security())
        throw std::logic_error("Security event does not match the connection lifetime");
    auto data = std::make_unique<SessionSecurityChange::Data>();
    data->session = this;
    data->event = event;
    data->owner = owner;
    data->revision = _revision;
    data->epoch = owner->_epoch;
    data->access = _accessEpoch;
    data->inputs = SessionSecurityChange::Data::Inputs(*_state);
    if (world) data->worldSpeed = source.speed;
    data->progress = SessionSecurityChange::Data::Progress{source.randomSeed, source.worldNextUpdate};
    const auto snapshot = [&] {
        if (data->after) return;
        data->before = std::make_unique<SessionState>(*_state);
        data->after = std::make_unique<SessionState>(source);
        data->after->randomSeed = data->progress->random;
        data->after->worldNextUpdate = data->progress->nextUpdate;
        data->progress.reset();
    };
    const auto progress = [&](SessionRandomState random, std::uint32_t nextUpdate) {
        if (data->after) {
            data->after->randomSeed = random;
            data->after->worldNextUpdate = nextUpdate;
        } else data->progress = SessionSecurityChange::Data::Progress{random, nextUpdate};
    };
    if (preparation != SecurityPreparation::WorldUpdate) snapshot();
    if (loginSecurity) {
        if (event != SecurityEvent::Login) throw std::logic_error("Login evidence requires an authentication candidate");
        data->prepareLogs(AccessLogEvent::Login, {.name = login, .security = *loginSecurity});
        if (const auto *computer = source.findComputer(source.route.back());
            computer && computer->layout == ComputerLayout::FileServer)
            data->prepareLogs(AccessLogEvent::FileServer);
    }
    data->dispatchAllowed = world;
    SessionSecurity::EventEffects scheduled;
    bool activityStopped = false;
    bool activityPrepared = false;
    std::optional<std::vector<std::string>> lost;
    const CaughtPlayerDisconnect disconnectPlayer = [&](SessionState &candidate) {
        if (candidate.worldSchedule ||
            (candidate.connected && (!data->connection || data->connection->route != candidate.route)))
            throw std::logic_error("Passive disconnect requires captured Player security");
        data->terminalTrace = data->connection ? data->connection->snapshot : SessionSecuritySnapshot{};
        lost = preparePlayerDisconnect(*data, candidate, data->terminalTrace->progress);
        data->passiveDisconnect = true;
    };
    const auto stageActivity = [&](const SessionState &input, SessionRandomState seed, std::uint32_t nextUpdate) {
        const auto disconnectInfected = [&](SessionState &candidate) {
            const auto *connection = data->connection ? data->connection.get() : owner->_connection.get();
            if (!connection) throw std::logic_error("Infected shutdown requires the current connection");
            snapshot();
            candidate.worldNextUpdate = nextUpdate;
            data->terminalTrace = connection->snapshot;
            lost = preparePlayerDisconnect(*data, candidate, data->terminalTrace->progress);
        };
        const auto security = [&] {
            const auto *connection = data->connection ? data->connection.get() : owner->_connection.get();
            if (!connection) return PlotSecurityContext{};
            auto trace = PlotTrace::Idle;
            if (connection->snapshot.progress.tracing)
                trace = std::size_t(connection->snapshot.progress.cursor) == connection->route.size() - 1
                    ? PlotTrace::Traced : PlotTrace::Tracing;
            const auto address = input.computerAddressAt(connection->route.back());
            const auto description = owner->_computers.find(address);
            return PlotSecurityContext{trace, description != owner->_computers.end() && description->second
                ? &*description->second : nullptr};
        };
        std::optional<Image> mask;
        const CompanyWorldSource activitySource{[&] {
            if (!mask) mask = loadSessionMask(owner->_resources, input.profile.gateway.defcon);
            return *mask;
        }, [read = owner->_resources](std::string_view key) { return read.read(key); }};
        auto activity = prepareComputerActivity(*owner->_content, input, seed,
            owner->_cancellation, {.disconnect = disconnectInfected, .security = security, .world = &activitySource});
        activityPrepared = true;
        if (!activity.requested()) {
            const auto stagedDeadline = data->after ? data->after->worldNextUpdate : data->progress->nextUpdate;
            progress(activity.randomSeed(), stagedDeadline);
            if (!data->after) data->activityReads = std::move(activity);
            return;
        }
        snapshot();
        data->changedComputerLogs = activity.changedLogs();
        activityStopped = activity.stoppedComputers();
        data->plot.revelationReleases += activity.revelationReleases();
        data->generated = data->generated || activity.addedComputers();
        std::move(activity).apply(*data->after);
    };
    std::optional<MailRecipientOrder> recipientOrder;
    const auto stageRecipients = [&](std::optional<std::span<const MailRecipient>> batch) {
        const WorldDispatchTiming timing("recipient-mail");
        snapshot();
        auto delivered = owner->prepareRecipients(*data->after,
            [read = owner->_resources](std::string_view key) { return read.read(key); }, batch);
        data->completed += delivered.completed;
        data->fileInvestigations.insert(data->fileInvestigations.end(),
            std::make_move_iterator(delivered.investigations.begin()), std::make_move_iterator(delivered.investigations.end()));
        data->traceConsequences += delivered.traceConsequences;
        data->plot.merge(delivered.plot);
        *data->after = std::move(delivered.state);
    };
    const auto recipients = [&] {
        const auto nextUpdate = data->after ? data->after->worldNextUpdate : data->progress->nextUpdate;
        if (!world || nextUpdate == source.worldNextUpdate) return;
        const auto &activityInput = data->after ? *data->after : source;
        if (!activityPrepared && event == SecurityEvent::Update && supportsLiveComputerActivity(activityInput)) {
            const auto seed = data->after ? data->after->randomSeed : data->progress->random;
            stageActivity(activityInput, seed, nextUpdate);
        }
        const auto &recipientSource = data->after ? *data->after : source;
        const bool emptyRecipients = recipientSource.mail && !hasRecipientMail(recipientSource) &&
            owner->_generation.checkActive() && owner->_interest.checkActive() && owner->_expiry.checkActive() &&
            owner->_mail.active();
        // RNG-only activity can share the progress path when no callbacks are due.
        if (preparation == SecurityPreparation::WorldUpdate && !data->after && emptyRecipients &&
            source.worldSchedule &&
            (source.worldSchedule->events.empty() || source.date <= source.worldSchedule->events.front().date)) {
            data->dispatchAllowed = false;
            return;
        }
        const WorldDispatchTiming timing("world-preparation");
        snapshot();
        // The selected rule admits world dispatch before recipient/event preparation.
        data->world = true;
        data->before->validate(*owner->_content);
        data->beforeValidated = true;
        if (!emptyRecipients)
            stageRecipients(recipientOrder ? std::optional{std::span<const MailRecipient>(recipientOrder->recipients)
                .subspan(recipientOrder->beforePlayer)} : std::nullopt);
        scheduled = owner->prepareEvents(*data->after,data->breaches,disconnectPlayer);
        data->generated = data->generated || scheduled.generated;
        data->companyGrowth = scheduled.companyGrowth;
        data->changedComputerLogs = data->changedComputerLogs || scheduled.agedComputerLogs;
        data->npcBorn = data->npcBorn || scheduled.npcBorn;
        data->plot.merge(scheduled.plot);
        data->actorChanges = scheduled.legal || data->plot.agentStatusChanged;
        data->changedComputerLogs = data->changedComputerLogs || data->plot.computerLogsChanged;
        data->npcAttempts = std::move(scheduled.npcAttempts);
        data->npcDispatches = std::move(scheduled.npcDispatches);
        data->expiredFines = std::move(scheduled.expiredFines);
        data->expiredContributions = std::move(scheduled.expiredContributions);
        data->fineRequests = scheduled.fineRequests;
        if (!data->expiredFines.empty()) {
            data->fineExpiryProvider = owner->_content->behavior(fineExpiryTarget).provider;
            data->fineFailureProvider = owner->_content->behavior("org.hackerelite.base:missions.fine-failure").provider;
        }
    };
    const auto finish = [&] {
        SessionSecurityChange change(std::move(data));
        const bool npcCompletion=std::ranges::any_of(change._data->npcAttempts,[](const auto &attempt){return attempt.completed;});
        const bool npcShutdown=std::ranges::any_of(change._data->npcAttempts,[](const auto &attempt){return attempt.runningBefore.has_value();});
        if (scheduled.reset || change._data->actorChanges || scheduled.companyGrowth || activityStopped ||
            change._data->plot.computersChanged || change._data->generated ||
            scheduled.npcCaught || npcCompletion || npcShutdown || change._data->caught || lost ||
            !change._data->fileInvestigations.empty() || change._data->traceConsequences) {
            const WorldDispatchTiming timing("computer-publication");
            prepareComputerPublication(change,{},scheduled.reset || lost.has_value());
            if (lost) change._data->computers->lostLogins = std::move(*lost);
        }
        if (!currentSecurity(change)) throw std::runtime_error("Security context changed during preparation");
        return change;
    };
    const auto &before = source;
    if (!source.connected) {
        if (event != SecurityEvent::Update) throw std::logic_error("Security event requires a connected target");
        progress(source.randomSeed, owner->_rule.idle(source.date, source.worldNextUpdate));
        recipients();
        return finish();
    }
    if (source.route.size() < 2) throw std::logic_error("Security route requires a remote target");
    const bool updateLanMonitor = now && world && event == SecurityEvent::Update &&
        (currentLanNode() || _lanPursuit.phase != LanPursuitPhase::Dormant);
    std::optional<std::uint32_t> worldDeadline;
    if (world && event == SecurityEvent::Update && owner->_rule.orderedWorldUpdate()) {
        const bool sweep = supportsLiveComputerActivity(source);
        if (sweep || updateLanMonitor || (source.actorWorld && hasRecipientMail(source)))
            worldDeadline = owner->_rule.idle(source.date, source.worldNextUpdate);
        if (sweep && *worldDeadline != source.worldNextUpdate) {
            stageActivity(source, source.randomSeed, *worldDeadline);
            if (data->after && !data->after->connected) {
                data->after->worldNextUpdate = *worldDeadline;
                recipients();
                return finish();
            }
        }
        const auto &recipientSource = data->after ? *data->after : source;
        if (worldDeadline && *worldDeadline != source.worldNextUpdate && recipientSource.actorWorld &&
            hasRecipientMail(recipientSource)) {
            recipientOrder = captureMailRecipientOrder(recipientSource);
            if (recipientOrder->beforePlayer)
                stageRecipients(std::span<const MailRecipient>(recipientOrder->recipients).first(recipientOrder->beforePlayer));
        }
    }
    const auto address = before.computerAddressAt(before.route.back());
    const auto computer = owner->_computers.find(address);
    if (computer == owner->_computers.end() || !computer->second)
        throw std::runtime_error("Selected security rule does not describe this target");
    const auto target =
        std::ranges::find_if(before.hosts, [&](const auto &host) { return host.address == address; });
    if (target == before.hosts.end()) throw std::logic_error("Security target is missing");
    data->target = static_cast<std::size_t>(target - before.hosts.begin());
    data->targetInput.emplace(target->address, target->recentHacks);
    const auto &traceWorld = data->after ? *data->after : before;
    if (recipientOrder && !_authentication->matchesWorld(traceWorld.companyWorld, traceWorld.initializedWorld, traceWorld.criminal)) {
        WorldAuthentication authority(*owner->_content, owner->_cancellation,
            traceWorld.companyWorld ? &*traceWorld.companyWorld : nullptr,
            traceWorld.initializedWorld ? &*traceWorld.initializedWorld : nullptr,
            traceWorld.criminal ? &*traceWorld.criminal : nullptr);
        data->accounts = securityAccounts(traceWorld, authority);
    } else {
        data->accounts = securityAccounts(traceWorld);
    }
    std::optional<SecurityComputer> stagedDescription;
    if (recipientOrder && data->after) {
        const auto *original = before.findComputer(address);
        const auto *staged = data->after->findComputer(address);
        if (original && staged && original->security != staged->security) {
            stagedDescription = owner->prepareDescription(*original, *staged);
            if (!stagedDescription) throw std::runtime_error("Recipient dispatch lost the connected security description");
        }
    }
    SecurityContext context{stagedDescription ? *stagedDescription : *computer->second,
                            data->accounts, before.date, std::move(login)};
    SecurityState previous;
    if (event != SecurityEvent::Connect && owner->_connection) previous = owner->_connection->snapshot.progress;
    previous.nextUpdate = source.worldNextUpdate;
    auto random = data->after ? data->after->randomSeed : data->progress->random;
    std::optional<SessionSecuritySnapshot> afterMonitor;
    if (updateLanMonitor && (!worldDeadline || *worldDeadline != previous.nextUpdate)) {
        const auto *lanNode = currentLanNode();
        if (worldDeadline) {
            const auto monitor = owner->_rule.evaluate(SecurityEvent::MonitorUpdate, context, previous, SessionRandom(random));
            previous = monitor.state;
            random = monitor.random.state();
            afterMonitor = SessionSecuritySnapshot{monitor.state, monitor.remaining};
        }
        const auto path = lanPath();
        auto step = lanNode ? advanceLanPursuit(*owner->_content, _lanPursuit, *now, lanNode->id,
            lanNode->kind == LanNodeKind::MainServer || lanNode->kind == LanNodeKind::LogServer ||
                lanNode->kind == LanNodeKind::FileServer, path, random, owner->_cancellation)
            : LanPursuitStep{_lanPursuit, random};
        // The monitor announces the phase that was active at the start of this update.
        const bool awake = _lanPursuit.phase != LanPursuitPhase::Dormant;
        const auto &upgrades = source.gateway.upgrades;
        const bool alarm = awake && !_lanPursuit.hudHighlighted;
        step.state.hudHighlighted = awake && std::ranges::find(upgrades, "HUD_LANView") != upgrades.end();
        if (step.state != _lanPursuit || alarm || step.caught || step.random != random)
            data->lan.emplace(SessionSecurityChange::Data::LanChange{{path.begin(), path.end()}, _lanPursuit, step, alarm});
        random = step.random;
        if (step.beginTrace) {
            const auto started = owner->_rule.evaluate(SecurityEvent::TraceRequest, context, previous,
                                                       SessionRandom(random));
            if (started.caught) throw std::runtime_error("LAN pursuit cannot catch during trace start");
            if (!previous.tracing && started.state.tracing) data->traceTrigger = SecurityEvent::TraceRequest;
            previous = started.state;
            random = started.random.state();
        }
        if (alarm) snapshot();
    }
    if (data->lan && data->lan->step.caught) {
        auto &lan = *data->lan;
        snapshot();
        auto &after = *data->after;
        after.randomSeed = random;
        if (!after.worldSchedule || !after.missionBoard)
            throw std::logic_error("LAN catch requires a prepared mission world");
        const auto &content = *owner->_content;
        const CompanyWorldSource source{
            [&] { return loadSessionMask(owner->_resources, after.profile.gateway.defcon); },
            [read = owner->_resources](std::string_view key) { return read.read(key); }};
        NpcDispatchObservation investigator;
        prepareNpcInvestigator(content, after, source, investigator, owner->_cancellation);
        data->npcBorn = data->npcBorn || investigator.created;
        data->generated = data->generated || investigator.created;
        auto investigation = owner->_generation.lanCaught(after, target->address);
        lan.investigator = investigator.investigator;
        lan.mission = investigation.result.mission;
        after = std::move(investigation.state);
        auto &offers = after.missionBoard->offers;
        const auto offer = std::ranges::find(offers, lan.mission,
            [](const auto &value) { return value.mission.id; });
        const auto queue = std::ranges::find(after.npcWorld->people, lan.investigator, &SessionNpcPerson::person);
        if (offer == offers.end() || queue == after.npcWorld->people.end() || queue->missions.size() >= 256)
            throw std::runtime_error("LAN investigator queue is unavailable");
        queue->missions.insert(queue->missions.begin(), std::move(offer->mission));
        offers.erase(offer);
        const auto attempt = lanInvestigationDate(content, after.date, after.randomSeed, owner->_cancellation);
        lan.date = attempt.date;
        after.randomSeed = attempt.random;
        after.worldSchedule->insert(WorldEventKind::NpcMissionAttempt, lan.date,
                                    after.findPerson(lan.investigator)->name);
        data->world = true;
        data->terminalTrace = afterMonitor ? *afterMonitor : owner->_connection->snapshot;
        lost = preparePlayerDisconnect(*data, after, previous);
        after.worldNextUpdate = worldDeadline ? *worldDeadline : owner->_rule.idle(after.date, after.worldNextUpdate);
        recipients();
        return finish();
    }
    const auto finalEvent = afterMonitor ? SecurityEvent::TraceUpdate : event;
    auto result = owner->_rule.evaluate(finalEvent, context, previous, SessionRandom(random));
    if (recipientOrder && recipientOrder->beforePlayer && result.state.nextUpdate == source.worldNextUpdate)
        throw std::runtime_error("Selected security update declined a staged recipient sweep");
    data->caught = result.caught;
    if (result.caught && event != SecurityEvent::Update)
        throw std::runtime_error("Caught security consequences require a world update");
    data->connection = std::make_unique<SessionSecurity::Connection>(
        SessionSecurity::Connection{before.route,before.profile.registration,{result.state,result.remaining}});
    if (result.caught) {
        data->terminalTrace = SessionSecuritySnapshot{result.state,result.remaining};
        snapshot();
        data->world = true;
        data->after->randomSeed = result.random.state();
        data->after->worldNextUpdate = result.state.nextUpdate;
        const CaughtPlayerDisconnect activeDisconnect = [&](SessionState &candidate) {
            lost = preparePlayerDisconnect(*data, candidate, result.state);
        };
        const SecurityResetSource resetSource = [read = owner->_resources](std::string_view key) { return read.read(key); };
        const auto &content = *owner->_content;
        const auto *facts = data->after->findComputer(target->address);
        if (!facts) throw std::runtime_error("Active caught target history is unavailable");
        data->caughtRules.emplace(SessionSecurityChange::Data::CaughtRules{facts->security.action,
            content.behavior(caughtImmediateTarget).provider,content.behavior(caughtResponseTarget).provider,
            content.behavior(caughtLegalTarget).provider});
        const auto initialFines = std::ranges::count(data->after->missions,20,&SessionMission::type);
        const auto initialNotices = data->after->messages.size();
        const auto initialRequests = data->after->worldSchedule ? data->after->worldSchedule->events.size() : 0;
        *data->after = prepareCaughtImmediate(content,*data->after,PlayerActor{},target->address,owner->_cancellation);
        *data->after = prepareCaughtConnection(content,*data->after,PlayerActor{},target->address,activeDisconnect,owner->_cancellation);
        *data->after = prepareCaughtResponse(content,*data->after,PlayerActor{},target->address,resetSource,owner->_cancellation);
        *data->after = prepareCaughtLegal(content,*data->after,PlayerActor{},target->address,owner->_cancellation);
        data->caughtRules->fines = std::ranges::count(data->after->missions,20,&SessionMission::type)-initialFines;
        data->caughtRules->notices = data->after->messages.size()-initialNotices;
        data->caughtRules->requests = data->after->worldSchedule->events.size()-initialRequests;
        result.random = SessionRandom(data->after->randomSeed);
        result.state.nextUpdate = data->after->worldNextUpdate;
    }
    progress(result.random.state(), result.state.nextUpdate);
    recipients();
    return finish();
}
SessionSecurityChange GameSession::prepareCurrentAccount(const FinancialAccountReference &account) {
    if (!_state || _state->obituary || !_state->bootComplete || !_security || !_authentication ||
        !_authentication->checkActive() || !_security->_rule.checkActive() ||
        _security->_epoch == UINT64_MAX || _security->_bank != _state->account.bank ||
        !_authentication->matchesWorld(_state->companyWorld, _state->initializedWorld, _state->criminal))
        throw std::logic_error("Account selection requires a live supported session");
    if (account.bank == _state->account.bank && account.number == _state->account.number)
        throw std::invalid_argument("Account selection requires a different reference");
    auto data = std::make_unique<SessionSecurityChange::Data>();
    data->session = this;
    data->event = SecurityEvent::Update;
    data->owner = _security;
    data->revision = _revision;
    data->epoch = _security->_epoch;
    data->access = _accessEpoch;
    data->inputs = SessionSecurityChange::Data::Inputs(*_state);
    data->before = std::make_unique<SessionState>(*_state);
    data->after =
        std::make_unique<SessionState>(preparePlayerAccountSelection(*_security->_content, *_state, account));
    data->bankBinding.emplace();
    data->bankBinding->bank = account.bank;
    for (const auto &host : data->after->hosts) {
        if (host.lanDialUp) continue;
        const auto *computer = data->after->findComputer(host.address);
        auto description = _security->_rule.describe(host.address, account.bank, computer ? &computer->security : nullptr,
                                                      _security->initializedFacts(host.address));
        const auto old = _security->_computers.find(host.address);
        if (description && old != _security->_computers.end() && old->second &&
            description->systems.size() == old->second->systems.size()) {
            for (std::size_t i = 0; i < description->systems.size(); ++i) {
                auto &device = description->systems[i];
                const auto &previous = old->second->systems[i];
                if (device.type == previous.type && device.level == previous.level) device.bypassed = previous.bypassed;
            }
        }
        data->bankBinding->computers.emplace(host.address, std::move(description));
    }
    SessionSecurityChange change(std::move(data));
    if (!currentSecurity(change))
        throw std::logic_error("Account selection became stale");
    return change;
}
void GameSession::validateSecurityPublication(const SessionSecurityChange &change) {
    if (!currentSecurity(change) || !_authentication || !_authentication->checkActive() ||
        (change._data->administratorToggle && !permitsRemote(RemoteOperation::AdministerHost)) ||
        !_security->_rule.checkActive() || (!change._data->logs.empty() && !_security->_logs.checkActive()) ||
        (change._data->console && !_security->_console.checkActive()) ||
        (change._data->computers && change._data->computers->reset && !_security->_reset.checkActive()) ||
        (std::ranges::any_of(change._data->breaches, [](const auto &event) { return std::holds_alternative<SecurityHackAdmission>(event); }) &&
            !_security->_generation.checkActive()) ||
        (change._data->dispatchAllowed && (!_security->_mail.active() || !_security->_interest.checkActive() ||
                                !_security->_generation.checkActive() || !_security->_expiry.checkActive()))) {
        HE_DEBUG(1, Debug::Component::Tracing, "Security publication rejected reason=stale-consumed-or-inactive");
        throw std::logic_error("Security preparation is stale, consumed or inactive");
    }
    if (change._data->actorChanges || change._data->generated) checkWorldOwners(*_state, *change._data->after);
}
void GameSession::commitSecurity(SessionSecurityChange &change) {
    validateSecurityPublication(change);
    if (change._data->after && change._data->after->obituary)
        throw std::logic_error("Terminal world requires checked save and presentation");
    publishSecurity(change);
}
SessionPublication GameSession::completeTerminal(SessionSecurityChange &change, const SessionStorage &storage,
                                                 const ContentSet &content) {
    if (!change.state().obituary)
        throw std::logic_error("Terminal publication requires an obituary");
    return saveRetiringSecurity(change, storage, content);
}
SessionPublication GameSession::completeGatewayLoss(SessionSecurityChange &change, const SessionStorage &storage,
                                                     const ContentSet &content) {
    const auto &after = change.state();
    if (!change._data->gatewayReplacement || after.obituary || !after.gateway.selfDestructed)
        throw std::logic_error("Gateway loss publication requires a playable replacement");
    const auto result = saveRetiringSecurity(change, storage, content);
    if (_tasks) _tasks->cancel();
    return result;
}
SessionPublication GameSession::saveRetiringSecurity(SessionSecurityChange &change, const SessionStorage &storage,
                                                       const ContentSet &content) {
    validateSecurityPublication(change);
    auto &d = *change._data;
    if (!d.world || !d.after || content.sha256() != _gameplayFingerprint || _revision == UINT64_MAX)
        throw std::logic_error("Checked publication requires a current complete candidate");
    d.after->generation = _state->generation;
    const auto result = storage.save(*d.after,content);
    const auto generation = d.after->generation;
    publishSecurity(change);
    _state->generation = generation;
    ++_revision;
    return result;
}
void SessionSecurityChange::Data::publishBankBinding(SessionState &state) noexcept {
    using std::swap;
    static_assert(std::is_nothrow_swappable_v<SessionAccount> &&
                  std::is_nothrow_swappable_v<std::optional<SessionFinancialWorld>>);
    swap(state.account, after->account);
    state.financial.swap(after->financial);
    owner->_bank.swap(bankBinding->bank);
    owner->_computers.swap(bankBinding->computers);
    ++owner->_epoch;
}

void SessionSecurityChange::Data::publishComputerLogs(SessionState &state) noexcept {
    if ((console || !logs.empty() || !breaches.empty() || !npcAttempts.empty() || traceConsequences ||
         changedComputerLogs) && after->companyWorld) {
        static_assert(std::is_nothrow_swappable_v<std::optional<AccessLogBank>>);
        for (std::size_t c = 0; c < state.companyWorld->computers.size(); ++c)
            state.companyWorld->computers[c].logs.swap(after->companyWorld->computers[c].logs);
    }
}

void SessionSecurityChange::Data::publishComputers(SessionState &state) noexcept {
    auto &candidate = *after;
    static_assert(std::is_nothrow_swappable_v<std::optional<SecurityComputer>> &&
                  std::is_nothrow_swappable_v<std::optional<SessionCompanyWorld>>);
    static_assert(std::is_nothrow_swappable_v<RecordBank>);
    static_assert(std::is_nothrow_swappable_v<std::optional<std::vector<SessionSecurityChallenge>>>);
    for (auto &value : computers->changes) {
        auto &computer = state.companyWorld->computers[value.computer];
        auto &updatedComputer = candidate.companyWorld->computers[value.computer];
        if (value.records) std::swap(computer.records, updatedComputer.records);
        if (value.highSecurity) computer.highSecurity.swap(updatedComputer.highSecurity);
        if (value.topology) computer.lanTopology.swap(updatedComputer.lanTopology);
        if (value.entry) {
            computer.layout = updatedComputer.layout;
            computer.passwordChallenge.swap(updatedComputer.passwordChallenge);
            auto &host = *std::ranges::find(state.hosts, computer.address, &SessionHost::address);
            if (!host.files || value.siteClosed) {
                auto &updated = *std::ranges::find(candidate.hosts, computer.address, &SessionHost::address);
                if (!host.files) host.files.swap(updated.files);
                if (value.siteClosed) host.targetable = updated.targetable;
            }
        }
        computer.running = updatedComputer.running;
        computer.revelationVersion = updatedComputer.revelationVersion;
        computer.revelationDate = updatedComputer.revelationDate;
        if (value.siteClosed) {
            computer.siteNotice.swap(updatedComputer.siteNotice);
            computer.loginDifficulty = updatedComputer.loginDifficulty;
            computer.cypherDifficulty = updatedComputer.cypherDifficulty;
            computer.externallyOpen = updatedComputer.externallyOpen;
            std::swap(computer.security, updatedComputer.security);
        } else {
            for (std::size_t i = 0; i < computer.security.systems.size(); ++i)
                computer.security.systems[i].enabled = updatedComputer.security.systems[i].enabled;
        }
        owner->_computers.find(computer.address)->second.swap(value.description);
    }
    owner->_computers.merge(computers->additions);
}

void SessionSecurityChange::Data::publishWorld(SessionState &state) noexcept {
    auto &candidate = *after;
    using std::swap;
    static_assert(std::is_nothrow_swappable_v<SessionAccount> && std::is_nothrow_swappable_v<SessionMailState>);
    static_assert(std::is_nothrow_swappable_v<SessionMissionBoard> &&
                  std::is_nothrow_swappable_v<WorldSchedule> && std::is_nothrow_swappable_v<FileBank>);
    static_assert(std::is_nothrow_swappable_v<std::optional<SessionFinancialWorld>>);
    swap(state.account, candidate.account);
    state.financial.swap(candidate.financial);
    static_assert(std::is_nothrow_swappable_v<std::optional<SessionObituary>>);
    state.obituary.swap(candidate.obituary);
    static_assert(std::is_nothrow_swappable_v<std::optional<std::vector<SessionNews>>>);
    state.news.swap(candidate.news);
    state.campaignPrograms = std::move(candidate.campaignPrograms);
    state.plotPhase = candidate.plotPhase;
    state.campaignVersionReport = std::move(candidate.campaignVersionReport);
    state.additionalCampaignVersionReportEntries = candidate.additionalCampaignVersionReportEntries;
    state.plotVictory.swap(candidate.plotVictory);
    state.plotRecoveryGate = candidate.plotRecoveryGate;
    state.plotAgents.swap(candidate.plotAgents);
    state.plotPersonNames.swap(candidate.plotPersonNames);
    state.plotInfections.swap(candidate.plotInfections);
    state.plotInfectionAttempts = candidate.plotInfectionAttempts;
    state.plotTracerAddress.swap(candidate.plotTracerAddress);
    state.personalMail.swap(candidate.personalMail);
    if (state.gateway.definition != candidate.gateway.definition)
        state.gateway.definition.swap(candidate.gateway.definition);
    state.gateway.definitionValue = candidate.gateway.definitionValue;
    if (state.gateway.snapshot != candidate.gateway.snapshot)
        state.gateway.snapshot.swap(candidate.gateway.snapshot);
    state.gateway.instanceId = candidate.gateway.instanceId;
    state.gateway.selfDestructed = candidate.gateway.selfDestructed;
    if (state.gateway.upgrades != candidate.gateway.upgrades)
        state.gateway.upgrades.swap(candidate.gateway.upgrades);
    state.gateway.proximity = candidate.gateway.proximity;
    state.gateway.readyExchange.swap(candidate.gateway.readyExchange);
    if (state.gateway.cpus != candidate.gateway.cpus)
        state.gateway.cpus.swap(candidate.gateway.cpus);
    state.gateway.modem = candidate.gateway.modem;
    state.gateway.memory = candidate.gateway.memory;
    if (state.gateway.security != candidate.gateway.security)
        state.gateway.security.swap(candidate.gateway.security);
    if (state.gateway.files != candidate.gateway.files)
        swap(state.gateway.files, candidate.gateway.files);
    state.speed = candidate.speed;
    state.messages.swap(candidate.messages);
    state.missions.swap(candidate.missions);
    state.mail.swap(candidate.mail);
    if (plot.playerGrants) {
        state.links.swap(candidate.links);
        state.codes.swap(candidate.codes);
    }
    static_assert(std::is_nothrow_swappable_v<std::optional<SessionProgress>>);
    state.progress.swap(candidate.progress);
    publishWorldActors(state);
    state.missionBoard.swap(candidate.missionBoard);
    state.worldSchedule.swap(candidate.worldSchedule);
    state.loanInterestNext = candidate.loanInterestNext;
    state.uplinkRating = candidate.uplinkRating;
    state.neuromancerRating = candidate.neuromancerRating;
    state.creditRating = candidate.creditRating;
    for (std::size_t i = 0; i < state.hosts.size(); ++i) {
        state.hosts[i].display = candidate.hosts[i].display;
        state.hosts[i].recentHacks = candidate.hosts[i].recentHacks;
        // Preserve the host and optional FileBank addresses borrowed by UI
        // pages and running copiers. FileIds survive generation/repacking.
        if (state.hosts[i].files && candidate.hosts[i].files &&
            *state.hosts[i].files != *candidate.hosts[i].files)
            std::swap(*state.hosts[i].files, *candidate.hosts[i].files);
    }
}

void SessionSecurityChange::Data::publishWorldActors(SessionState &state) noexcept {
    auto &candidate = *after;
    using std::swap;
    static_assert(std::is_nothrow_swappable_v<std::optional<SessionIncomingMail>>);
    if (state.population) for (std::size_t i = 0; i < state.population->people.size(); ++i)
        state.population->people[i].incomingMail.swap(candidate.population->people[i].incomingMail);
    if (state.actorWorld) for (std::size_t i = 0; i < state.actorWorld->mailboxes.size(); ++i)
        state.actorWorld->mailboxes[i].incomingMail.swap(candidate.actorWorld->mailboxes[i].incomingMail);
    if (!npcAttempts.empty() || traceConsequences || plot.agentConnectionsChanged) {
        static_assert(std::is_nothrow_swappable_v<SessionRatings> &&
            std::is_nothrow_swappable_v<std::optional<SessionActorConnection>> &&
            std::is_nothrow_swappable_v<std::optional<std::string>>);
        if (state.population) for (std::size_t i = 0; i < state.population->people.size(); ++i) {
            auto &person = state.population->people[i];
            auto &updated = candidate.population->people[i];
            swap(person.ratings, updated.ratings);
            person.remoteHost.swap(updated.remoteHost);
            person.connection.swap(updated.connection);
        }
        if (state.actorWorld) for (std::size_t i = 0; i < state.actorWorld->mailboxes.size(); ++i) {
            auto &person = state.actorWorld->mailboxes[i];
            auto &updated = candidate.actorWorld->mailboxes[i];
            swap(person.ratings, updated.ratings);
            person.remoteHost.swap(updated.remoteHost);
            person.connection.swap(updated.connection);
        }
    }
    const bool npcMissions = !npcAttempts.empty() || !npcDispatches.empty() || (lan && lan->mission);
    if (npcMissions || plot.agentGrants)
        for (std::size_t i = 0; i < state.npcWorld->people.size(); ++i) {
            auto &person = state.npcWorld->people[i];
            auto &updated = candidate.npcWorld->people[i];
            if (npcMissions) person.missions.swap(updated.missions);
            if (!npcDispatches.empty() || plot.agentGrants) {
                if (person.links != updated.links) person.links.swap(updated.links);
                if (person.codes != updated.codes) person.codes.swap(updated.codes);
            }
        }
    if ((actorChanges || generated || companyGrowth) && state.companyWorld) {
        auto &world = *state.companyWorld;
        auto &updatedWorld = *candidate.companyWorld;
        if (companyGrowth) {
            for (std::size_t i = 0; i < world.companies.size(); ++i) {
                auto &company = world.companies[i];
                const auto &updated = updatedWorld.companies[i];
                company.size = updated.size;
                company.growth = updated.growth;
                company.stock = updated.stock;
            }
        }
        if (actorChanges) for (std::size_t i = 0; i < world.companies.size(); ++i)
            world.companies[i].administrator.swap(updatedWorld.companies[i].administrator);
        if (actorChanges || generated) {
            appendOwners(world.companies, updatedWorld.companies);
            appendOwners(world.computers, updatedWorld.computers);
        }
    }
    if (actorChanges || npcBorn) {
        if (state.population) {
            state.population->nextPersonId = candidate.population->nextPersonId;
            appendOwners(state.population->people, candidate.population->people);
        }
        if (state.npcWorld) {
            state.npcWorld->playerStatus = candidate.npcWorld->playerStatus;
            for (std::size_t i = 0; i < state.npcWorld->people.size(); ++i)
                state.npcWorld->people[i].status = candidate.npcWorld->people[i].status;
            appendOwners(state.npcWorld->people, candidate.npcWorld->people);
        }
        if (state.actorWorld) {
            for (std::size_t i = 0; i < state.actorWorld->mailboxes.size(); ++i)
                state.actorWorld->mailboxes[i].status = candidate.actorWorld->mailboxes[i].status;
            appendOwners(state.actorWorld->order, candidate.actorWorld->order);
            appendOwners(state.actorWorld->mailboxes, candidate.actorWorld->mailboxes);
        }
        state.personNames.swap(candidate.personNames);
    }
}

void SessionSecurityChange::Data::publishSharedWorld(SessionState &state) noexcept {
    static_assert(std::is_nothrow_swappable_v<CampaignState>);
    if (after && (world || event == SecurityEvent::Connect))
        std::swap(state.campaignState, after->campaignState);
    if (actorChanges || generated) appendOwners(state.hosts, after->hosts);
}

void SessionSecurityChange::Data::logWorldTick(const SessionState &state) const noexcept {
    if (world && state.loanInterestNext != before->loanInterestNext)
        HE_DEBUG(2, Debug::Component::World, "Loan interest published previous-loan=%d loan=%d next-deadline=%u",
                 before->account.loan, state.account.loan, state.loanInterestNext.value_or(0));
    if (world && state.mail && before->mail && (state.messages.size() != before->messages.size() ||
                    state.mail->pending.size() != before->mail->pending.size()))
        HE_DEBUG(2, Debug::Component::World, "Mail dispatch published inbox=%zu pending=%zu balance=%d",
                 state.messages.size(), state.mail->pending.size(), state.account.balance);
}

void SessionSecurityChange::Data::publishConnectionProgress(SessionState &state, LanPursuit &lanPursuit) noexcept {
    state.randomSeed = after ? after->randomSeed : progress->random;
    if (target && after) state.hosts[*target].recentHacks = after->hosts[*target].recentHacks;
    owner->_connection = std::move(connection);
    state.worldNextUpdate = after ? after->worldNextUpdate : progress->nextUpdate;
    ++owner->_epoch;
    if (lan) {
        const auto previousPhase = lanPursuit.phase;
        lanPursuit = lan->step.state;
        if (lan->mission)
            HE_DEBUG(1, Debug::Component::Tracing,
                     "LAN administrator catch committed target=%s investigator=%u mission=%u attempt-date=%u",
                     inputs.route.back().c_str(), lan->investigator, lan->mission, lan->date);
        else if (previousPhase != lanPursuit.phase)
            HE_DEBUG(2, Debug::Component::Tracing, "LAN pursuit changed target=%s phase=%u node=%u",
                     inputs.route.back().c_str(), static_cast<unsigned>(lanPursuit.phase),
                     lanPursuit.administrator.value_or(0));
    }
}

void SessionSecurityChange::Data::logInvestigations(const SessionState &state) const noexcept {
    for (const auto &investigation : fileInvestigations) {
        if (investigation.result.newsPublished)
            HE_DEBUG(2, Debug::Component::Tracing,
                "File-completion news committed source-mission=%u date=%u provider=%s",
                investigation.sourceMission, state.date, owner->_generation.provider().c_str());
        constexpr std::array outcomes{"created", "trace-action", "chance", "duplicate", "declined"};
        const auto outcomeIndex = static_cast<std::size_t>(investigation.result.outcome);
        HE_DEBUG(1, Debug::Component::Tracing,
            "%s investigation committed source-mission=%u target=%s outcome=%s mission=%u date=%u provider=%s",
            investigation.sourceType == 7 ? "Account-change" : "File-completion",
            investigation.sourceMission, investigation.target.c_str(), outcomeIndex < outcomes.size() ? outcomes[outcomeIndex] : "unknown",
            investigation.result.mission, state.date, owner->_generation.provider().c_str());
    }
    for (const auto &observation : breaches) {
        std::visit([&](const auto &observed) {
            const auto &computer = before->companyWorld->computers[observed.computer];
            using Event = std::decay_t<decltype(observed)>;
            if constexpr (std::is_same_v<Event,SecurityLogFlag>) {
                HE_DEBUG(2, Debug::Component::Tracing,
                    "Breach evidence committed target=%s slot=%d visible=%d->%d original=%d->%d copies=%s provider=%s",
                    computer.address.c_str(),observed.slot,observed.previousVisible,observed.value,observed.previousOriginal,
                    observed.copies == SecurityLogCopies::Paired ? observed.value : observed.previousOriginal,
                    observed.copies == SecurityLogCopies::Paired ? "paired" : "visible",owner->_reset.provider().c_str());
            } else if constexpr (std::is_same_v<Event,SecurityLogUnavailable>) {
                HE_DEBUG(3, Debug::Component::Tracing, "Breach logs unavailable target=%s scope=uncaptured provider=%s",
                    computer.address.c_str(),owner->_reset.provider().c_str());
            } else if constexpr (std::is_same_v<Event,SecurityDeletionNews>) {
                HE_DEBUG(2, Debug::Component::Tracing, "Deletion news committed target=%s date=%u provider=%s",
                    computer.address.c_str(),observed.news.date,observed.provider.c_str());
            } else if constexpr (std::is_same_v<Event,SecurityComputerRecovery>) {
                HE_DEBUG(2, Debug::Component::Tracing,
                    "Offline recovery committed target=%s infection=%s report=%s date=%u provider=%s news-provider=%s",
                    computer.address.c_str(), observed.infected ?
                        ((observed.effects & SecurityRecoveryEffects::clearInfection) ? "cleared" : "retained") : "clean",
                    observed.news ? "published" : "skipped", state.date,
                    owner->_reset.provider().c_str(),observed.news ? observed.provider.c_str() : "none");
            } else {
                constexpr std::array outcomes{"created","trace-action","chance","duplicate","declined"};
                const auto outcomeIndex = static_cast<std::size_t>(observed.result.outcome);
                HE_DEBUG(1, Debug::Component::Tracing,
                    "Investigation admission committed target=%s slot=%d outcome=%s mission=%u date=%u provider=%s",
                    computer.address.c_str(),observed.slot,outcomeIndex < outcomes.size() ? outcomes[outcomeIndex] : "unknown",
                    observed.result.mission,state.date,owner->_generation.provider().c_str());
                if (observed.result.newsPublished)
                    HE_DEBUG(2, Debug::Component::Tracing,
                        "Breach news committed target=%s slot=%d date=%u provider=%s",
                        computer.address.c_str(),observed.slot,state.date,owner->_generation.provider().c_str());
                HE_DEBUG(3, Debug::Component::Tracing,
                    "Investigation admission context target=%s trace-action=%d incident=%s news=%s",
                    computer.address.c_str(),computer.security.action,observed.result.reported ? "recorded" : "skipped",
                    observed.result.newsPublished ? "published" : "skipped");
            }
        },observation);
    }
}

void SessionSecurityChange::Data::logNpcEvents(const SessionState &state) const noexcept {
    for (const auto &dispatch : npcDispatches) {
        HE_DEBUG(dispatch.mission ? 1 : 2,Debug::Component::Tracing,
            "NPC uptake committed investigator=%u mission=%u created=%d attempt-date=%u next-date=%u links-added=%zu codes-changed=%zu advance-known=%d advance=%d cohort=%zu offers=%zu provider=%s assignment=%s factory=%s event=%llu due=%u now=%u",
            dispatch.investigator,dispatch.mission,int(dispatch.created),dispatch.attemptDate,dispatch.nextDate,
            dispatch.linksAdded,dispatch.codesChanged,int(dispatch.advance.has_value()),dispatch.advance.value_or(0),
            dispatch.cohort,dispatch.offers,dispatch.provider.c_str(),
            dispatch.assignment.empty()?"none":dispatch.assignment.c_str(),dispatch.factory.empty()?"none":dispatch.factory.c_str(),
            static_cast<unsigned long long>(dispatch.eventSequence),dispatch.scheduledDate,state.date);
    }
    for (const auto &attempt : npcAttempts) {
        if(attempt.connection) {
            const auto &observedConnection=*attempt.connection;
            HE_DEBUG(2,Debug::Component::Tracing,"NPC connection committed investigator=%u hops=%zu cleanup-hop=%d edits=%zu appended=%zu computers-added=%zu provider=%s logs=%s factory=%s event=%llu",
                attempt.investigator,observedConnection.route.size(),observedConnection.cleanupHop,observedConnection.edits,observedConnection.appended,observedConnection.computersAdded,
                observedConnection.provider.c_str(),observedConnection.logs.c_str(),observedConnection.factory.empty()?"none":observedConnection.factory.c_str(),
                static_cast<unsigned long long>(attempt.eventSequence));
            for(std::size_t hop=0;hop<observedConnection.route.size();++hop)
                HE_DEBUG(2,Debug::Component::Tracing,"NPC connection hop progress=%zu/%zu host=%s",hop+1,observedConnection.route.size(),observedConnection.route[hop].c_str());
        }
        for (const auto &observation : attempt.trace) {
            if (const auto *recovery = std::get_if<LogTraceRecovery>(&observation)) {
                HE_DEBUG(2,Debug::Component::Tracing,"NPC trace evidence op=recover slot=%d kind=%s changed=%d",
                    recovery->slot,recovery->kind == LogRecoveryKind::Marker ? "marker" : "modified",int(recovery->changed));
            } else if (const auto *clear = std::get_if<LogTraceClear>(&observation)) {
                HE_DEBUG(2,Debug::Component::Tracing,"NPC trace evidence op=clear slot=%d visible-change=%d original-change=%d",
                    clear->slot,int(clear->visibleChanged),int(clear->originalChanged));
            } else if (const auto *lookup = std::get_if<LogTraceLookup>(&observation)) {
                HE_DEBUG(2,Debug::Component::Tracing,"NPC trace lookup slot=%d stop=%s steps=%zu",
                    lookup->slot,logTraceStopName(lookup->stop).data(),lookup->steps.size());
                std::size_t hop = 0;
                const auto address = [&](const std::string &value) { return state.findHost(value) ? value.c_str() : "<unavailable>"; };
                for (const auto &step : lookup->steps) {
                    const auto hopOutcome = step.outcome == LogTraceOutcome::Origin ? "origin" : step.outcome == LogTraceOutcome::Follow ? "follow" :
                        step.outcome == LogTraceOutcome::Gateway ? "gateway" : "missing";
                    HE_DEBUG(2,Debug::Component::Tracing,"NPC trace hop progress=%zu/%zu bank=%s destination=%s next=%s slot=%d outcome=%s",
                        ++hop,lookup->steps.size(),address(step.bank),address(step.destination),step.outcome == LogTraceOutcome::Follow ? address(step.next) : "-",step.slot,hopOutcome);
                    for (const auto &recovery : step.recoveries)
                        HE_DEBUG(2,Debug::Component::Tracing,"NPC trace hop recovery slot=%d kind=%s changed=%d",recovery.slot,
                            recovery.kind == LogRecoveryKind::Marker ? "marker" : "modified",int(recovery.changed));
                    for (const auto &rejection : step.rejected) {
                        const auto reason = rejection.reason == LogTraceRejectionReason::SourceUnavailable ? "source-unavailable" :
                            rejection.reason == LogTraceRejectionReason::ComputerSkill ? "computer-skill" : "company-skill";
                        HE_DEBUG(3,Debug::Component::Tracing,"NPC trace hop rejected slot=%d reason=%s",rejection.slot,reason);
                    }
                }
            } else if (const auto *unattributed = std::get_if<LogTraceUnattributed>(&observation)) {
                HE_DEBUG(2,Debug::Component::Tracing,"NPC trace unattributed slot=%d",unattributed->slot);
            }
        }
        constexpr std::array completionOutcomes{"created","trace-action","chance","duplicate","declined"};
        if(attempt.runningBefore.has_value())
            HE_DEBUG(2,Debug::Component::Tracing,"NPC shutdown committed target=%s was-running=%d changed=%d provider=%s event=%llu",
                attempt.target.c_str(),int(*attempt.runningBefore),int(*attempt.runningBefore),attempt.policy.c_str(),
                static_cast<unsigned long long>(attempt.eventSequence));
        const auto completionIndex=static_cast<std::size_t>(attempt.completion.outcome);
        const auto settlement=!attempt.settlement?"none":*attempt.settlement==BankTransferOutcome::Transferred?"transferred":
            *attempt.settlement==BankTransferOutcome::Refused?"refused":"unsupported";
        HE_DEBUG(1,Debug::Component::Tracing,"NPC attempt committed investigator=%u mission=%u target=%s outcome=%s culprit-index=%d slot=%d provider=%s admission=%s event=%llu due=%u now=%u policy=%s consumed=%d files-removed=%zu completion=%s investigation=%u news=%d completion-provider=%s caught=%d settlement=%s settlement-provider=%s",
            attempt.investigator,attempt.mission,attempt.target.c_str(),npcAttemptOutcomeName(attempt.outcome).data(),attempt.culprit,attempt.slot,
            attempt.provider.empty()?"none":attempt.provider.c_str(),attempt.admission.empty()?"none":attempt.admission.c_str(),
            static_cast<unsigned long long>(attempt.eventSequence),attempt.scheduledDate,state.date,attempt.policy.empty()?"none":attempt.policy.c_str(),
            int(attempt.consumed),attempt.filesRemoved,attempt.completed&&completionIndex<completionOutcomes.size()?completionOutcomes[completionIndex]:"none",
            attempt.completion.mission,int(attempt.completion.newsPublished),attempt.completionProvider.empty()?"none":attempt.completionProvider.c_str(),int(attempt.caught),settlement,
            attempt.settlementProvider.empty()?"none":attempt.settlementProvider.c_str());
    }
}

void SessionSecurityChange::Data::logWorldOutcomes(const SessionState &state) const noexcept {
    if (!expiredFines.empty()) {
        HE_DEBUG(1, Debug::Component::Tracing,
            "Fine expiry published removed=%zu legal-requests=%zu game-date=%u provider=%s failure-provider=%s",
            expiredFines.size(), fineRequests, state.date,
            fineExpiryProvider.c_str(), fineFailureProvider.c_str());
        for (const auto id : expiredFines)
            HE_DEBUG(2, Debug::Component::Tracing, "Fine expiry committed id=%u game-date=%u", id, state.date);
    }
    for (const auto &operation : logs) {
        const auto eventName = operation.event == AccessLogEvent::Connect ? "connect" :
                           operation.event == AccessLogEvent::Login ? "login" :
                           operation.event == AccessLogEvent::Password ? "password" :
                           operation.event == AccessLogEvent::Console ? "console" : operation.event == AccessLogEvent::FileServer ? "file-server" : "disconnect";
        HE_DEBUG(2, Debug::Component::Tracing,
            "Access logs committed event=%s target=%s appended=%zu marked=%zu scope=%s provider=%s",
            eventName, operation.target.c_str(), operation.appended, operation.marked,
            operation.handled ? "handled" : "unavailable", owner->_logs.provider().c_str());
    }
    for (const auto id : plot.expiredSpecialAssignments)
        HE_DEBUG(1, Debug::Component::Mission, "Campaign assignment expired id=%u", id);
    for (const auto id : expiredContributions)
        HE_DEBUG(1, Debug::Component::Mission, "Authored assignment expired id=%u", id);
    if (completed) {
        for (const auto &mission : before->missions)
            if (std::ranges::find(state.missions, mission.id, &SessionMission::id) == state.missions.end() &&
                std::ranges::find(expiredFines, mission.id) == expiredFines.end() &&
                std::ranges::find(expiredContributions, mission.id) == expiredContributions.end() &&
                std::ranges::find(plot.expiredSpecialAssignments, mission.id) == plot.expiredSpecialAssignments.end())
                HE_DEBUG(1, Debug::Component::Mission, "Mission completed id=%u", mission.id);
        HE_DEBUG(1, Debug::Component::Mission, "Mission outcomes committed completed=%u remaining=%zu uplink-score=%d neuromancer-score=%d rank=%u credit=%u",
                 completed, state.missions.size(), state.mail ? state.mail->uplinkScore : 0,
                 state.mail ? state.mail->neuromancerScore : 0, state.uplinkRating, state.creditRating);
    }
}

void GameSession::publishSecurity(SessionSecurityChange &change) noexcept {
    auto &data = *change._data;
    if (data.bankBinding) {
        data.publishBankBinding(*_state);
        change._data.reset();
        return;
    }

    const auto previous = _security->_connection ? std::optional(_security->_connection->snapshot) : std::nullopt;
    data.publishComputerLogs(*_state);
    if (data.computers) {
        data.publishComputers(*_state);
        _authentication->commitWorld(data.computers->authority);
        if (data.computers->score)
            _state->highSecurityHacks = data.after->highSecurityHacks;
        if (data.computers->revokeAccess && data.outcome != SecurityCaughtOutcome::Disconnect)
            revokeAuthentication();
    }
    if (data.world)
        data.publishWorld(*_state);
    data.publishSharedWorld(*_state);
    data.logWorldTick(*_state);
    data.publishConnectionProgress(*_state, _lanPursuit);
    if (data.outcome == SecurityCaughtOutcome::Disconnect) {
        endSecurityBypasses();
        resetLanTraversal();
        if (data.lan && data.lan->step.caught) _lanPursuit = {};
        _state->route.swap(data.after->route);
        _state->connected = false;
        revokeAuthentication();
    }

    data.logTrace(previous, _security->_connection.get());
    data.logInvestigations(*_state);
    data.logNpcEvents(*_state);
    data.logWorldOutcomes(*_state);
    if (!_state->obituary) _revelationReleases += data.plot.revelationReleases;
    change._data.reset();
}
} // namespace HackerElite
