// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/log_trace.h"
#include "game/session_state.h"
#include <algorithm>
#include <array>
#include <map>
#include <set>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:world.log-trace";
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
} // namespace
std::string_view logTraceStopName(LogTraceStop stop) noexcept {
    const auto index = static_cast<std::size_t>(stop);
    return index < stops.size() ? stops[index] : "unknown";
}
LogTraceRule::LogTraceRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(target);
    _provider = selected.provider;
    const auto entry = selected.declaration.exports.find("step");
    require(selected.requirements.contains("log-trace-v1") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 1 && entry != selected.declaration.exports.end() &&
        entry->second.arguments == std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
                                              ScriptKind::Integer, ScriptKind::Integer} &&
        entry->second.result == ScriptKind::Nil);
}
bool LogTraceRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
LogTraceStep LogTraceRule::step(const AccessLogBank &bank, const LogTraceContext &context,
                               std::span<const std::string> computers) {
    bank.validate(); address(context.destination);
    require(context.date && context.computerType >= 0 && context.companyType >= 0 && computers.size() <= 256);
    std::set<std::string, std::less<>> known;
    for (const auto &value : computers) { address(value); require(known.emplace(value).second); }
    if (!checkActive()) throw std::runtime_error("Log trace rule is inactive");
    try {
        auto entries = bank.entries();
        LogTraceStep result{bank, LogTraceOutcome::Missing, -1, {}, {}, {}};
        bool running = false, published = false;
        std::set<std::size_t> restored, rejected;
        const auto active = [&] { require(running && !published && checkActive()); };
        const auto slot = [&](const ScriptValue &value) {
            active(); const auto index = std::get<std::int64_t>(value);
            require(index >= 0 && std::uint64_t(index) < entries.size() && entries[index].visible);
            return std::size_t(index);
        };
        std::vector<ScriptHostFunction> hosts{
            {"next_visible", {ScriptKind::Integer}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); auto index = std::get<std::int64_t>(a[0]);
                require(index >= -1 && index <= std::int64_t(entries.size()));
                for (++index; index < std::int64_t(entries.size()); ++index)
                    if (entries[index].visible) return index;
                return std::int64_t(-1);
            }},
            {"integer", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto &log = *entries[slot(a[0])].visible;
                    const auto &field = std::get<std::string>(a[1]);
                    if (field == "type") return std::int64_t(log.type);
                    if (field == "date") return std::int64_t(log.date);
                    require(field == "suspicious"); return std::int64_t(log.suspicious);
                }},
            {"equal_original", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto &pair = entries[slot(a[0])]; require(pair.original.has_value());
                    return equalField(*pair.visible, *pair.original, std::get<std::string>(a[1]));
                }},
            {"matches", {ScriptKind::Integer, ScriptKind::String, ScriptKind::String}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto value = text(*entries[slot(a[0])].visible, std::get<std::string>(a[1]));
                    return value && *value == std::get<std::string>(a[2]);
                }},
            {"has_source", {ScriptKind::Integer}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
                return known.contains(entries[slot(a[0])].visible->source);
            }},
            {"restore", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto index = slot(a[0]); auto &pair = entries[index];
                    require(pair.original && restored.emplace(index).second);
                    const auto &kind = std::get<std::string>(a[1]); require(kind == "marker" || kind == "modified");
                    result.recoveries.push_back({std::int32_t(index), kind == "marker" ? LogRecoveryKind::Marker : LogRecoveryKind::Modified,
                                                pair.visible != pair.original});
                    pair.visible = pair.original;
                    return {};
                }},
            {"reject", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto index = slot(a[0]); require(rejected.emplace(index).second);
                    const auto found = std::ranges::find(rejections, std::get<std::string>(a[1])); require(found != rejections.end());
                    result.rejected.push_back({std::int32_t(index), LogTraceRejectionReason(found - rejections.begin())});
                    return {};
                }},
            {"publish", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    active(); const auto found = std::ranges::find(outcomes, std::get<std::string>(a[0])); require(found != outcomes.end());
                    result.outcome = LogTraceOutcome(found - outcomes.begin());
                    if (result.outcome == LogTraceOutcome::Origin || result.outcome == LogTraceOutcome::Follow) {
                        const auto index = slot(a[1]); result.slot = std::int32_t(index);
                        if (result.outcome == LogTraceOutcome::Follow) {
                            const auto &source = entries[index].visible->source; require(known.contains(source)); result.next = source;
                        }
                    } else require(std::get<std::int64_t>(a[1]) == -1);
                    published = true; return {};
                }}
        };
        auto instance = _content->activate(target, std::move(hosts), _cancellation);
        running = true;
        const std::array<ScriptValue, 5> args{context.destination, std::int64_t(context.date), std::int64_t(context.skill),
                                            std::int64_t(context.computerType), std::int64_t(context.companyType)};
        (void)instance->invoke("step", args, _cancellation);
        running = false; require(published && checkActive());
        result.bank = AccessLogBank::restore(std::move(entries));
        return result;
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Log trace policy evaluation failed: " + _provider);
    }
}
LogTraceCandidate LogTraceRule::trace(const SessionCompanyWorld &world, std::string bank, std::string destination,
                                     std::uint32_t date, std::int32_t skill) {
    address(bank); address(destination); require(date && world.computers.size() <= 256 && world.companies.size() <= 256);
    std::vector<std::string> computers;
    std::set<std::string> addresses, companies;
    for (const auto &computer : world.computers) {
        address(computer.address); require(addresses.emplace(computer.address).second && computer.security.type >= 0);
        if (computer.logs) computer.logs->validate();
        computers.push_back(computer.address);
    }
    for (const auto &company : world.companies) require(company.type >= 0 && companies.emplace(company.name).second);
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
        if (next.outcome == LogTraceOutcome::Follow) { destination = bank; bank = std::move(next.next); continue; }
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
} // namespace HackerElite
