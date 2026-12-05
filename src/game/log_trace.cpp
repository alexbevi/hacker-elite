// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_limits.h"
#include "game/log_trace.h"
#include "game/session_state.h"
#include <algorithm>
#include <array>
#include <map>
#include <set>

namespace HackerElite {
namespace {
constexpr std::string_view behavior = "org.hackerelite.base:world.log-trace";
constexpr std::array outcomes{"origin", "follow", "gateway", "missing"};
constexpr std::array stops{"origin", "gateway", "missing", "computer-unavailable", "company-unavailable",
                            "bank-unavailable", "cycle", "depth-limit"};
constexpr std::array rejections{"source-unavailable", "computer-skill", "company-skill"};
void require(bool value) { if (!value) throw std::runtime_error("Invalid log-trace operation"); }
void address(std::string_view value) {
    require(!value.empty());
    AccessLog{1, std::string(value), "", 0, 0, {}}.validate();
}
std::optional<std::string_view> text(const AccessLog &log, std::string_view field) {
    if (field == "source") return log.source;
    if (field == "owner") return log.owner;
    constexpr std::array names{"data1", "data2", "data3"};
    const auto found = std::ranges::find(names, field);
    require(found != names.end());
    const auto &value = log.data[found - names.begin()];
    return value ? std::optional<std::string_view>(*value) : std::nullopt;
}
bool equalField(const AccessLog &visible, const AccessLog &original, std::string_view field) {
    if (field == "type") return visible.type == original.type;
    if (field == "date") return visible.date == original.date;
    if (field == "suspicious") return visible.suspicious == original.suspicious;
    return text(visible, field) == text(original, field);
}
std::vector<std::string> validateWorld(const SessionCompanyWorld &world) {
    require(world.computers.size() <= maxWorldHosts && world.companies.size() <= 256);
    std::vector<std::string> computers;
    std::set<std::string> addresses, companies;
    for (const auto &computer : world.computers) {
        address(computer.address); require(addresses.emplace(computer.address).second && computer.security.type >= 0);
        if (computer.logs) computer.logs->validate();
        computers.push_back(computer.address);
    }
    for (const auto &company : world.companies) require(company.type >= 0 && companies.emplace(company.name).second);
    return computers;
}
struct BankAccess {
    std::vector<AccessLogPair> entries;
    std::vector<LogTraceRecovery> recoveries;
    const bool &failed;
    ScriptCancellation cancellation;
    std::vector<LogTraceAttemptObservation> *observations = nullptr;
    bool running = false, published = false;
    std::set<std::size_t> restored;
    BankAccess(const AccessLogBank &bank, const bool &failed, ScriptCancellation cancellation,
               std::vector<LogTraceAttemptObservation> *observations = nullptr)
        : entries(bank.entries()), failed(failed), cancellation(std::move(cancellation)), observations(observations) {}
    void active() const {
        require(running && !published && !failed && (!cancellation || !cancellation->load()));
    }
    std::size_t slot(const ScriptValue &value) const {
        active(); const auto index = std::get<std::int64_t>(value);
        require(index >= 0 && std::uint64_t(index) < entries.size() && entries[index].visible);
        return std::size_t(index);
    }
    std::vector<ScriptHostFunction> hosts() {
        return {
            {"next_visible", {ScriptKind::Integer}, ScriptKind::Integer, [this](std::span<const ScriptValue> a) -> ScriptValue {
                active(); auto index = std::get<std::int64_t>(a[0]);
                require(index >= -1 && index <= std::int64_t(entries.size()));
                for (++index; index < std::int64_t(entries.size()); ++index)
                    if (entries[index].visible) return index;
                return std::int64_t(-1);
            }},
            {"integer", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
                [this](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto &log = *entries[slot(a[0])].visible;
                    const auto &field = std::get<std::string>(a[1]);
                    if (field == "type") return std::int64_t(log.type);
                    if (field == "date") return std::int64_t(log.date);
                    require(field == "suspicious"); return std::int64_t(log.suspicious);
                }},
            {"equal_original", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Boolean,
                [this](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto &pair = entries[slot(a[0])]; require(pair.original.has_value());
                    return equalField(*pair.visible, *pair.original, std::get<std::string>(a[1]));
                }},
            {"matches", {ScriptKind::Integer, ScriptKind::String, ScriptKind::String}, ScriptKind::Boolean,
                [this](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto value = text(*entries[slot(a[0])].visible, std::get<std::string>(a[1]));
                    return value && *value == std::get<std::string>(a[2]);
                }},
            {"restore", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
                [this](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto index = slot(a[0]); auto &pair = entries[index];
                    require(pair.original && restored.emplace(index).second);
                    const auto &kind = std::get<std::string>(a[1]); require(kind == "marker" || kind == "modified");
                    const LogTraceRecovery recovery{std::int32_t(index),
                        kind == "marker" ? LogRecoveryKind::Marker : LogRecoveryKind::Modified, pair.visible != pair.original};
                    recoveries.push_back(recovery);
                    if (observations) observations->emplace_back(recovery);
                    pair.visible = pair.original;
                    return {};
                }}
        };
    }
};
} // namespace
std::string_view logTraceStopName(LogTraceStop stop) noexcept {
    const auto index = static_cast<std::size_t>(stop);
    return index < stops.size() ? stops[index] : "unknown";
}
LogTraceRule::LogTraceRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(behavior);
    _provider = selected.provider;
    const auto entry = selected.declaration.exports.find("step");
    require(selected.requirements.contains("log-trace-v2") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 3 && entry != selected.declaration.exports.end() &&
        entry->second.arguments == std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
                                              ScriptKind::Integer, ScriptKind::Integer} &&
        entry->second.result == ScriptKind::Nil);
    const auto attempt = selected.declaration.exports.find("attempt");
    require(attempt != selected.declaration.exports.end() && attempt->second.arguments ==
        std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer} && attempt->second.result == ScriptKind::Nil);
    const auto attribute = selected.declaration.exports.find("attribute");
    require(attribute != selected.declaration.exports.end() && attribute->second.arguments ==
        std::vector{ScriptKind::String, ScriptKind::Integer} && attribute->second.result == ScriptKind::Integer);
}
bool LogTraceRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
LogTraceStep LogTraceRule::step(const AccessLogBank &bank, const LogTraceContext &context,
                               std::span<const std::string> computers) {
    bank.validate(); address(context.destination);
    require(context.date && context.computerType >= 0 && context.companyType >= 0 && computers.size() <= maxWorldHosts);
    std::set<std::string, std::less<>> known;
    for (const auto &value : computers) { address(value); require(known.emplace(value).second); }
    if (!checkActive()) throw std::runtime_error("Log trace rule is inactive");
    try {
        BankAccess access(bank, _failed, _cancellation);
        LogTraceStep result{bank, LogTraceOutcome::Missing, -1, {}, {}, {}};
        std::set<std::size_t> rejected;
        auto hosts = access.hosts();
        hosts.push_back({"has_source", {ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return known.contains(access.entries[access.slot(a[0])].visible->source); }});
        hosts.push_back({"reject", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto index = access.slot(a[0]); require(rejected.emplace(index).second);
                const auto found = std::ranges::find(rejections, std::get<std::string>(a[1])); require(found != rejections.end());
                result.rejected.push_back({std::int32_t(index), LogTraceRejectionReason(found - rejections.begin())});
                return {};
            }});
        hosts.push_back({"publish", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                access.active(); const auto found = std::ranges::find(outcomes, std::get<std::string>(a[0])); require(found != outcomes.end());
                result.outcome = LogTraceOutcome(found - outcomes.begin());
                if (result.outcome == LogTraceOutcome::Origin || result.outcome == LogTraceOutcome::Follow) {
                    const auto index = access.slot(a[1]); result.slot = std::int32_t(index);
                    if (result.outcome == LogTraceOutcome::Follow) {
                        const auto &source = access.entries[index].visible->source; require(known.contains(source)); result.next = source;
                    }
                } else require(std::get<std::int64_t>(a[1]) == -1);
                access.published = true; return {};
            }});
        auto instance = _content->activate(behavior, std::move(hosts), _cancellation);
        access.running = true;
        const std::array<ScriptValue, 5> args{context.destination, std::int64_t(context.date), std::int64_t(context.skill),
                                            std::int64_t(context.computerType), std::int64_t(context.companyType)};
        (void)instance->invoke("step", args, _cancellation);
        access.running = false; require(access.published && checkActive());
        result.bank = AccessLogBank::restore(std::move(access.entries));
        result.recoveries = std::move(access.recoveries);
        return result;
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Log trace policy evaluation failed: " + _provider);
    }
}
LogTraceCandidate LogTraceRule::trace(const SessionCompanyWorld &world, std::string bank, std::string destination,
                                     std::uint32_t date, std::int32_t skill) {
    address(bank); address(destination); require(date);
    const auto computers = validateWorld(world);
    return tracePrepared(world, computers, std::move(bank), std::move(destination), date, skill);
}
LogTraceCandidate LogTraceRule::trace(const SessionState &state, std::string source, std::string destination,
                                     std::uint32_t date, std::int32_t skill) {
    require(state.companyWorld && date);
    address(destination);
    const auto computer = state.computerAddressAt(source);
    if (computer.empty() || !state.findComputer(computer))
        return {LogTraceStop::ComputerUnavailable, {}, std::move(source), {}, {}};
    auto computers = validateWorld(*state.companyWorld);
    for (const auto &host : state.hosts)
        if (host.lanDialUp) computers.push_back(host.address);
    return tracePrepared(*state.companyWorld, computers, std::string(computer), std::move(destination), date, skill, &state);
}
LogTraceCandidate LogTraceRule::tracePrepared(const SessionCompanyWorld &world, std::span<const std::string> computers,
                                             std::string bank, std::string destination, std::uint32_t date, std::int32_t skill,
                                             const SessionState *locations) {
    LogTraceCandidate result{LogTraceStop::Missing, {}, {}, {}, {}};
    std::map<std::string, AccessLogBank> edits;
    std::set<std::pair<std::string, std::string>> visited;
    for (;;) {
        if (!checkActive()) throw std::runtime_error("Log trace rule is inactive");
        result.stoppedAt = bank;
        if (!visited.emplace(bank, destination).second) { result.stop = LogTraceStop::Cycle; break; }
        if (result.steps.size() == maxDepth) { result.stop = LogTraceStop::DepthLimit; break; }
        const auto computer = std::ranges::find(world.computers, bank, &SessionComputer::address);
        if (computer == world.computers.end()) { result.stop = LogTraceStop::ComputerUnavailable; break; }
        const auto company = std::ranges::find(world.companies, computer->company, &SessionCompany::name);
        if (company == world.companies.end()) { result.stop = LogTraceStop::CompanyUnavailable; break; }
        if (!computer->logs) { result.stop = LogTraceStop::BankUnavailable; break; }
        const auto found = edits.find(bank);
        auto next = step(found == edits.end() ? *computer->logs : found->second,
                         {destination, date, skill, computer->security.type, company->type}, computers);
        result.steps.push_back({bank, destination, next.outcome, next.slot, next.next,
                                std::move(next.recoveries), std::move(next.rejected)});
        if (next.bank != *computer->logs) edits.insert_or_assign(bank, std::move(next.bank));
        else edits.erase(bank);
        if (next.outcome == LogTraceOutcome::Follow) {
            destination = bank;
            bank = locations ? std::string(locations->computerAddressAt(next.next)) : std::move(next.next);
            continue;
        }
        if (next.outcome == LogTraceOutcome::Origin || next.outcome == LogTraceOutcome::Gateway) {
            result.endpoint = bank;
            result.stop = next.outcome == LogTraceOutcome::Origin ? LogTraceStop::Origin : LogTraceStop::Gateway;
        } else result.stop = LogTraceStop::Missing;
        break;
    }
    for (const auto &computer : world.computers)
        if (auto found = edits.find(computer.address); found != edits.end()) result.banks.push_back({computer.address, std::move(found->second)});
    return result;
}
LogTraceAttempt LogTraceRule::attempt(const SessionCompanyWorld &world, std::span<const LogTracePerson> people,
                                    std::size_t suspect, std::string target, std::int32_t skill) {
    return attemptPrepared(world, people, suspect, std::move(target), skill, nullptr);
}
LogTraceAttempt LogTraceRule::attemptPrepared(const SessionCompanyWorld &world, std::span<const LogTracePerson> people,
                                             std::size_t suspect, std::string target, std::int32_t skill,
                                             const SessionState *locations) {
    auto computers = validateWorld(world);
    address(target);
    if (locations) {
        target = std::string(locations->computerAddressAt(target));
        for (const auto &host : locations->hosts)
            if (host.lanDialUp) computers.push_back(host.address);
    }
    require(!people.empty() && people.size() <= SessionActorWorld::maxActors && suspect < people.size() && people[suspect].name.size() <= 63);
    std::set<std::string> names;
    for (const auto &person : people) {
        require(!person.name.empty() && !person.localHost.empty() && (locations || names.emplace(person.name).second));
        AccessLog{1, person.localHost, person.name, 0, 0, {}}.validate();
    }
    if (!checkActive()) throw std::runtime_error("Log trace rule is inactive");
    LogTraceAttempt result{LogTraceAttemptStop::Exhausted, -1, -1, {}, {}};
    const auto computer = std::ranges::find(world.computers, target, &SessionComputer::address);
    if (computer == world.computers.end()) { result.stop = LogTraceAttemptStop::ComputerUnavailable; return result; }
    if (!computer->logs) { result.stop = LogTraceAttemptStop::BankUnavailable; return result; }
    try {
        auto candidate = world;
        const auto targetIndex = std::size_t(computer - world.computers.begin());
        BankAccess access(*computer->logs, _failed, _cancellation, &result.observations);
        std::set<std::size_t> cleared, unattributed;
        std::map<std::size_t, std::string> lookedUp;
        const auto person = [&](const ScriptValue &value) {
            access.active(); const auto index = std::get<std::int64_t>(value);
            require(index >= 0 && std::uint64_t(index) < people.size()); return std::size_t(index);
        };
        auto hosts = access.hosts();
        hosts.push_back({"clear_suspicion", {ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto index = access.slot(a[0]); require(cleared.emplace(index).second);
                auto &pair = access.entries[index];
                result.observations.emplace_back(LogTraceClear{std::int32_t(index), pair.visible->suspicious != 0,
                                                              pair.original && pair.original->suspicious != 0});
                pair.visible->suspicious = 0;
                if (pair.original) pair.original->suspicious = 0;
                return {};
            }});
        hosts.push_back({"lookup", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto index = access.slot(a[0]); require(lookedUp.emplace(index, "").second);
                const auto log = *access.entries[index].visible;
                LogTraceCandidate lookup{LogTraceStop::ComputerUnavailable, {}, log.source, {}, {}};
                const auto source = locations ? locations->computerAddressAt(log.source) : std::string_view(log.source);
                if (std::ranges::find(candidate.computers, source, &SessionComputer::address) != candidate.computers.end()) {
                    candidate.computers[targetIndex].logs = AccessLogBank::restore(access.entries);
                    lookup = tracePrepared(candidate, computers, std::string(source), target, log.date, skill, locations);
                    for (auto &edit : lookup.banks) {
                        const auto found = std::ranges::find(candidate.computers, edit.address, &SessionComputer::address);
                        require(found != candidate.computers.end()); found->logs = std::move(edit.bank);
                    }
                    // A chain may revisit the target. Continue its outer scan over
                    // those candidate edits, including later physical slots.
                    access.entries = candidate.computers[targetIndex].logs->entries();
                }
                const auto endpoint = lookup.endpoint;
                lookedUp.at(index) = endpoint;
                result.observations.emplace_back(LogTraceLookup{std::int32_t(index), lookup.stop,
                    std::move(lookup.endpoint), std::move(lookup.stoppedAt), std::move(lookup.steps)});
                return endpoint;
            }});
        hosts.push_back({"unattributed", {ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto index = access.slot(a[0]); const auto found = lookedUp.find(index);
                require(found != lookedUp.end() && !found->second.empty() && unattributed.emplace(index).second);
                result.observations.emplace_back(LogTraceUnattributed{std::int32_t(index)}); return {};
            }});
        hosts.push_back({"attribute", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto index = access.slot(a[0]); const auto found = lookedUp.find(index);
                require(found != lookedUp.end() && !found->second.empty());
                bool running = false;
                const auto actor = [&](const ScriptValue &value) {
                    access.active(); require(running); return person(value);
                };
                std::vector<ScriptHostFunction> attributionHosts{
                    {"person_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
                        access.active(); require(running); return std::int64_t(people.size());
                    }},
                    {"person_host", {ScriptKind::Integer}, ScriptKind::String,
                        [&](std::span<const ScriptValue> p) -> ScriptValue { return people[actor(p[0])].localHost; }},
                    {"person_name_compare", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
                        [&](std::span<const ScriptValue> p) -> ScriptValue {
                            const auto order = people[actor(p[0])].name.compare(people[actor(p[1])].name);
                            return std::int64_t((order > 0) - (order < 0));
                        }}
                };
                auto attribution = _content->activate(behavior, std::move(attributionHosts), _cancellation);
                running = true;
                const std::array<ScriptValue, 2> args{found->second, std::int64_t(suspect)};
                const auto selected = std::get<std::int64_t>(attribution->invoke("attribute", args, _cancellation));
                running = false; require(checkActive() && selected >= -1 && (selected == -1 || std::uint64_t(selected) < people.size()));
                return selected;
            }});
        hosts.push_back({"publish", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                access.active(); const auto &outcome = std::get<std::string>(a[0]);
                if (outcome == "attributed") {
                    result.slot = std::int32_t(access.slot(a[1])); result.person = std::int32_t(person(a[2]));
                    require(people[result.person].name.size() <= 63); result.stop = LogTraceAttemptStop::Attributed;
                } else {
                    require(outcome == "exhausted" && std::get<std::int64_t>(a[1]) == -1 && std::get<std::int64_t>(a[2]) == -1);
                }
                access.published = true; return {};
            }});
        auto instance = _content->activate(behavior, std::move(hosts), _cancellation);
        access.running = true;
        const std::array<ScriptValue, 3> args{people[suspect].name, std::int64_t(skill), std::int64_t(suspect)};
        (void)instance->invoke("attempt", args, _cancellation);
        access.running = false; require(access.published && checkActive());
        candidate.computers[targetIndex].logs = AccessLogBank::restore(std::move(access.entries));
        for (std::size_t i = 0; i < candidate.computers.size(); ++i)
            if (candidate.computers[i].logs != world.computers[i].logs)
                result.banks.push_back({candidate.computers[i].address, std::move(*candidate.computers[i].logs)});
        return result;
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Log trace attempt policy evaluation failed: " + _provider);
    }
}
LogTraceAttempt LogTraceRule::attempt(const SessionState &state, std::string_view suspect,
                                    std::string target, std::int32_t skill) {
    state.validate(*_content);
    require(state.companyWorld && state.actorWorld);
    const auto actor = state.findActor(suspect);
    require(actor.has_value());
    std::vector<LogTracePerson> people;
    people.reserve(state.actorWorld->order.size());
    auto suspectIndex = SessionActorWorld::maxActors;
    for (const auto &reference : state.actorWorld->order) {
        const auto facts = state.actorFacts(reference);
        require(facts && facts->localHost);
        if (reference == *actor) suspectIndex = people.size();
        people.push_back({std::string(facts->name), std::string(*facts->localHost)});
    }
    require(suspectIndex < people.size());
    return attemptPrepared(*state.companyWorld, people, suspectIndex, std::move(target), skill, &state);
}
} // namespace HackerElite
