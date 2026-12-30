// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/high_security.h"
#include "game/security_system_facts.h"
#include <algorithm>
#include <array>
#include <set>
#include <nlohmann/json.hpp>

namespace HackerElite {
bool hasBankAdministration(const SessionState &state, std::string_view address) {
    const auto *computer = state.findComputer(address);
    return computer && computer->highSecurity && (state.findFinancialBank(address) ||
        (state.initializedWorld && state.initializedWorld->role(address) == InitializedComputerRole::PlayerBank));
}
std::string_view securityChallengeName(SecurityChallengeKind kind) {
    switch (kind) {
    case SecurityChallengeKind::Password: return "password";
    case SecurityChallengeKind::Cypher: return "cypher";
    case SecurityChallengeKind::Voice: return "voice";
    }
    throw std::invalid_argument("Unknown high-security challenge kind");
}
namespace {
constexpr std::string_view target = "hacker-elite:world.high-security";
constexpr std::string_view monitorBehavior = "hacker-elite:world.high-security-monitor";
void require(bool value) { if (!value) throw std::runtime_error("Invalid high-security policy operation"); }
void validate(std::span<const SessionSecurityChallenge> challenges) {
    if (challenges.size() > 3) throw std::invalid_argument("Too many high-security requirements");
    std::set<SecurityChallengeKind> kinds;
    for (const auto &challenge : challenges) {
        (void)securityChallengeName(challenge.kind);
        if (challenge.security < 0 || !kinds.emplace(challenge.kind).second)
            throw std::invalid_argument("Invalid high-security requirements");
    }
}
enum class Phase { Initialize, Review, Finish, Satisfaction };
struct Query {
    Phase phase;
    std::vector<SessionSecurityChallenge> challenges;
    std::optional<SecurityChallengeKind> returnedChild;
    std::optional<std::int32_t> cypherDifficulty{};
    bool active = false, emitted = false;
    std::array<bool, 3> written{}, traced{};
    unsigned traceRequests = 0;
    std::optional<RemotePrincipal> principal{};
    std::span<const SecuritySystemState> systems{};

    std::size_t index(const ScriptValue &value) const {
        require(active && (phase == Phase::Review || phase == Phase::Finish));
        const auto i = std::get<std::int64_t>(value);
        require(i >= 0 && std::uint64_t(i) < challenges.size());
        return static_cast<std::size_t>(i);
    }
    static std::int32_t level(const ScriptValue &value) {
        const auto level = std::get<std::int64_t>(value);
        require(level >= 0 && level <= INT32_MAX);
        return static_cast<std::int32_t>(level);
    }
    ScriptValue run(const ContentSet &content, std::string_view operation, std::span<const ScriptValue> arguments,
             const ScriptCancellation &cancellation) {
        const auto selected = content.behavior(target);
        const auto &exports = selected.declaration.exports;
        const auto signature = [&](std::string_view name, std::vector<ScriptKind> args, ScriptKind result = ScriptKind::Nil) {
            const auto found = exports.find(name);
            return found != exports.end() && found->second.arguments == args && found->second.result == result;
        };
        if (!selected.requirements.contains("high-security-v3") || selected.declaration.stateSchema || exports.size() != 4 ||
            !signature("initialize", {ScriptKind::String, ScriptKind::Boolean}) ||
            !signature("review", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Boolean}) ||
            !signature("finish", {}) || !signature("satisfied", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Boolean))
            throw std::runtime_error("High-security policy requires high-security-v3 and stateless initialize, review, finish and satisfied");
        std::vector<ScriptHostFunction> hosts;
        if (phase == Phase::Review && selected.requirements.contains("high-security-review-systems-v1"))
            hosts = securitySystemFacts(systems, [this] { require(active); });
        hosts.push_back({"cypher", {ScriptKind::Integer}, ScriptKind::Nil,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                require(active && phase == Phase::Initialize && !cypherDifficulty);
                cypherDifficulty = level(a[0]);
                return {};
            }});
        hosts.push_back({"require", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                require(active && phase == Phase::Initialize && challenges.size() < 3);
                const auto &name = std::get<std::string>(a[0]);
                require(name == "password" || name == "cypher" || name == "voice");
                const auto kind = name == "password" ? SecurityChallengeKind::Password :
                    name == "voice" ? SecurityChallengeKind::Voice : SecurityChallengeKind::Cypher;
                require(kind != SecurityChallengeKind::Cypher || cypherDifficulty.has_value());
                for (const auto &challenge : challenges) require(challenge.kind != kind);
                challenges.push_back({kind, level(a[1])});
                return {};
            }});
        hosts.push_back({"count", {}, ScriptKind::Integer, [this](auto) -> ScriptValue {
            require(active && (phase == Phase::Review || phase == Phase::Finish));
            return std::int64_t(challenges.size());
        }});
        hosts.push_back({"kind", {ScriptKind::Integer}, ScriptKind::String, [this](std::span<const ScriptValue> a) -> ScriptValue {
            return std::string(securityChallengeName(challenges[index(a[0])].kind));
        }});
        hosts.push_back({"security", {ScriptKind::Integer}, ScriptKind::Integer, [this](std::span<const ScriptValue> a) -> ScriptValue {
            return std::int64_t(challenges[index(a[0])].security);
        }});
        hosts.push_back({"level", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                const auto i = index(a[0]);
                require(!written[i] && (phase == Phase::Finish || returnedChild == challenges[i].kind));
                challenges[i].security = level(a[1]);
                written[i] = true;
                return {};
            }});
        hosts.push_back({"trace", {ScriptKind::Integer}, ScriptKind::Nil, [this](std::span<const ScriptValue> a) -> ScriptValue {
            const auto i = index(a[0]);
            require(phase == Phase::Review && !traced[i]);
            traced[i] = true;
            ++traceRequests;
            return {};
        }});
        hosts.push_back({"grant", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                require(active && phase == Phase::Finish && !emitted);
                const auto &name = std::get<std::string>(a[0]);
                require(!name.empty() && name.size() <= 127 && name.find('\0') == name.npos);
                (void)nlohmann::json(name).dump();
                principal = RemotePrincipal{name, level(a[1])};
                emitted = true;
                return {};
            }});
        hosts.push_back({"deny", {}, ScriptKind::Nil, [this](auto) -> ScriptValue {
            require(active && phase == Phase::Finish && !emitted);
            emitted = true;
            return {};
        }});
        try {
            if (cancellation && cancellation->load()) throw std::runtime_error("High-security query cancelled");
            auto instance = content.activate(target, std::move(hosts), cancellation);
            active = true;
            auto result = instance->invoke(operation, arguments, cancellation);
            active = false;
            require(phase != Phase::Finish || emitted);
            if (cancellation && cancellation->load()) throw std::runtime_error("High-security query cancelled");
            return result;
        } catch (const ScriptError &error) {
            active = false;
            throw ScriptError(error.reason, "High-security policy evaluation failed: " + selected.provider);
        } catch (...) {
            active = false;
            throw std::runtime_error("High-security policy evaluation failed: " + selected.provider);
        }
    }
};
} // namespace
HighSecuritySetup initializeHighSecurity(const ContentSet &content, HighSecurityFamily family,
                                         std::optional<std::int32_t> cypherDifficulty,
                                         ScriptCancellation cancellation) {
    const auto name = family == HighSecurityFamily::Criminal ? "criminal" :
        family == HighSecurityFamily::Bank ? "bank" : nullptr;
    if (!name || (cypherDifficulty && *cypherDifficulty < 0))
        throw std::invalid_argument("Invalid high-security setup inputs");
    Query query{Phase::Initialize, {}, {}, cypherDifficulty};
    const std::array<ScriptValue, 2> arguments{std::string(name), cypherDifficulty.has_value()};
    query.run(content, "initialize", arguments, cancellation);
    return {std::move(query.challenges), query.cypherDifficulty};
}
HighSecurityReview reviewHighSecurity(const ContentSet &content, std::span<const SessionSecurityChallenge> challenges,
                                     std::optional<SecurityChallengeKind> returnedChild, std::int32_t security,
                                     std::span<const SecuritySystemState> systems, ScriptCancellation cancellation) {
    validate(challenges);
    if (security < 0 || systems.size() > WorldSecurity::maxSystems)
        throw std::invalid_argument("Invalid high-security review inputs");
    const auto kind = returnedChild ? std::string(securityChallengeName(*returnedChild)) : std::string{};
    Query query{Phase::Review, {challenges.begin(), challenges.end()}, returnedChild};
    query.systems = systems;
    const auto monitor = selectActiveMonitor(content, monitorBehavior, systems, cancellation);
    const std::array<ScriptValue, 3> arguments{kind, std::int64_t(security), monitor};
    query.run(content, "review", arguments, cancellation);
    return {std::move(query.challenges), query.traceRequests};
}
SessionState prepareHighSecurityFacts(const ContentSet &content, const SessionState &state,
                                     ScriptCancellation cancellation) {
    if (cancellation && cancellation->load()) throw std::runtime_error("High-security preparation cancelled");
    state.validate(content);
    auto result = state;
    if (!result.companyWorld) return result;
    for (auto &target : result.companyWorld->computers) {
        if (target.highSecurity) continue;
        const bool criminal = state.criminal && state.criminal->host == target.address;
        const auto role = state.initializedWorld ? state.initializedWorld->role(target.address) : std::nullopt;
        const bool bank = state.findFinancialBank(target.address) || role == InitializedComputerRole::PlayerBank;
        if (!criminal && !bank) continue;
        auto setup = initializeHighSecurity(content, criminal ? HighSecurityFamily::Criminal : HighSecurityFamily::Bank,
                                           target.cypherDifficulty, cancellation);
        target.highSecurity = std::move(setup.challenges);
        target.cypherDifficulty = setup.cypherDifficulty;
    }
    result.validate(content);
    return result;
}
HighSecurityFinish finishHighSecurity(const ContentSet &content, std::span<const SessionSecurityChallenge> challenges,
                                     ScriptCancellation cancellation) {
    validate(challenges);
    Query query{Phase::Finish, {challenges.begin(), challenges.end()}, {}};
    query.run(content, "finish", {}, cancellation);
    return {std::move(query.challenges), std::move(query.principal)};
}
bool highSecuritySatisfied(const ContentSet &content, SecurityChallengeKind kind, std::int32_t security,
                           ScriptCancellation cancellation) {
    const auto name = std::string(securityChallengeName(kind));
    if (security < 0) throw std::invalid_argument("Invalid high-security level");
    Query query{Phase::Satisfaction, {}, {}};
    const std::array<ScriptValue, 2> arguments{name, std::int64_t(security)};
    return std::get<bool>(query.run(content, "satisfied", arguments, cancellation));
}
} // namespace HackerElite
