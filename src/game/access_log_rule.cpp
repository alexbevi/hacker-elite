// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/access_log_rule.h"
#include <algorithm>
#include <array>
#include <set>
#include <span>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:world.access-logs";
void require(bool value) { if (!value) throw std::runtime_error("Invalid access-log policy operation"); }
std::int32_t integer(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= INT32_MIN && n <= INT32_MAX); return static_cast<std::int32_t>(n);
}
std::size_t index(const ScriptValue &value, std::size_t size) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= 0 && std::uint64_t(n) < size); return static_cast<std::size_t>(n);
}
} // namespace
AccessLogRule::AccessLogRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(target); _provider = selected.provider;
    const auto signature = [&](std::string_view name, std::vector<ScriptKind> arguments, ScriptKind result) {
        const auto found = selected.declaration.exports.find(name);
        return found != selected.declaration.exports.end() && found->second.arguments == arguments && found->second.result == result;
    };
    _console = selected.requirements.contains("access-logs-console-v1");
    const bool consoleExport = selected.declaration.exports.contains("console");
    _fileRows = selected.requirements.contains("access-logs-file-row-v1");
    const bool rowExport = selected.declaration.exports.contains("file_row");
    require(!_console || consoleExport);
    require(!consoleExport || signature("console", {}, ScriptKind::Boolean));
    require(!_fileRows || rowExport);
    require(!rowExport || signature("file_row", {}, ScriptKind::Boolean));
    require(selected.requirements.contains("access-logs-v5") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 8u + consoleExport + rowExport && signature("prepare", {}, ScriptKind::Nil) &&
        signature("connect", {}, ScriptKind::Boolean) &&
        signature("login", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Boolean) &&
        signature("password", {}, ScriptKind::Boolean) &&
        signature("file_server", {}, ScriptKind::Boolean) &&
        signature("records", {}, ScriptKind::Boolean) &&
        signature("record_commit", {ScriptKind::Integer}, ScriptKind::Boolean) &&
        signature("disconnect", {ScriptKind::Boolean, ScriptKind::Boolean}, ScriptKind::Boolean));
}
bool AccessLogRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
bool AccessLogRule::evaluate(SessionState &state, AccessLogEvent event, const AccessLogContext &context) {
    return evaluate(state, event, context, {});
}
void AccessLogRule::recordOpeningEvent(SessionState &state, AccessLogEvent event) {
    require(event == AccessLogEvent::Connect || event == AccessLogEvent::Disconnect);
    require(!state.generation && !state.bootComplete && !state.connected &&
            state.route.size() == 1 && state.route.front() == "127.0.0.1");
    if (!state.initializedWorld || state.initializedWorld->role(state.route.front()) != InitializedComputerRole::Gateway)
        return;
    const auto server = state.initializedWorld->roles.find(InitializedComputerRole::UplinkPublic);
    if (server == state.initializedWorld->roles.end()) return;
    const std::array route{state.route.front(), server->second};
    require(state.findComputer(route.front()) && state.findComputer(route.back()));
    evaluate(state, event, {}, route);
}
bool AccessLogRule::evaluate(SessionState &state, AccessLogEvent event, const AccessLogContext &context,
                            std::span<const std::string> openingRoute) {
    if (!checkActive()) throw std::runtime_error("Access-log rule is inactive");
    require(event != AccessLogEvent::Console || _console);
    require(event != AccessLogEvent::FileRow || (_fileRows && context.fileRow >= 0));
    const bool preparation = event == AccessLogEvent::Prepare;
    const bool opening = !openingRoute.empty();
    const bool player = std::holds_alternative<PlayerActor>(context.actor);
    require(event != AccessLogEvent::RecordCommit || context.record >= 0);
    std::span<const std::string> route = state.route;
    if (opening) route = openingRoute;
    std::string_view owner = "PLAYER";
    bool tracing = context.tracing, traced = context.traced;
    if (!player) {
        require(event == AccessLogEvent::Connect || event == AccessLogEvent::Disconnect);
        state.validate(*_content);
        const auto facts = state.actorFacts(context.actor);
        require(facts && state.findActor(facts->name) == context.actor);
        const auto *connection = state.findActorConnection(context.actor);
        require(connection && connection->has_value());
        route = (*connection)->route; owner = facts->name;
        tracing = (*connection)->trace != 0;
        traced = tracing && (*connection)->cursor == std::int32_t(route.size()) - 1;
    }
    require(preparation || ((!player || state.connected || opening || event == AccessLogEvent::Disconnect) && route.size() >= 2));
    const char *stage = "snapshot";
    try {
        auto candidate = state;
        const auto count = candidate.companyWorld ? candidate.companyWorld->computers.size() : 0;
        std::vector<std::string_view> owningRoute;
        owningRoute.reserve(route.size());
        for (const auto &hop : route) owningRoute.push_back(candidate.computerAddressAt(hop));
        if (opening) {
            for (auto &computer : candidate.companyWorld->computers)
                if (!computer.logs && std::ranges::find(owningRoute, computer.address) != owningRoute.end())
                    computer.logs.emplace();
        }
        bool active = false;
        std::set<std::pair<std::size_t, std::size_t>> appended;
        const auto running = [&] { require(active && checkActive()); };
        const auto at = [&](const ScriptValue &value) { running(); return index(value, count); };
        const auto writable = [&](std::size_t c) {
            require(!preparation);
            const auto &address = candidate.companyWorld->computers[c].address;
            require(event == AccessLogEvent::Connect ? std::ranges::find(owningRoute, address) != owningRoute.end()
                                                     : address == owningRoute.back());
        };
        const auto bank = [&](std::size_t c) -> AccessLogBank & {
            auto &logs = candidate.companyWorld->computers[c].logs; require(logs.has_value()); return *logs;
        };
        const auto log = [&](std::span<const ScriptValue> a) -> const AccessLog & {
            const auto &entries = bank(at(a[0])).entries();
            const auto &pair = entries[index(a[1], entries.size())];
            require(pair.visible.has_value()); return *pair.visible;
        };
        std::vector<ScriptHostFunction> hosts{
            {"computer_count", {}, ScriptKind::Integer, [&](auto) -> ScriptValue { running(); return std::int64_t(count); }},
            {"computer_address", {ScriptKind::Integer}, ScriptKind::String,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return candidate.companyWorld->computers[at(a[0])].address; }},
            {"known", {ScriptKind::Integer}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return candidate.companyWorld->computers[at(a[0])].logs.has_value(); }},
            {"capture_empty", {ScriptKind::Integer}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto c = at(a[0]); auto &logs = candidate.companyWorld->computers[c].logs;
                    require(preparation && !logs); logs.emplace(); return {};
                }},
            {"route_count", {}, ScriptKind::Integer, [&](auto) -> ScriptValue { running(); return std::int64_t(route.size()); }},
            {"route_address", {ScriptKind::Integer}, ScriptKind::String,
                [&](std::span<const ScriptValue> a) -> ScriptValue { running(); return route[index(a[0], route.size())]; }},
            {"route_computer", {ScriptKind::Integer}, ScriptKind::Integer,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    running();
                    const auto address = owningRoute[index(a[0], owningRoute.size())];
                    if (!candidate.companyWorld) return std::int64_t(-1);
                    const auto &computers = candidate.companyWorld->computers;
                    const auto found = std::ranges::find(computers, address, &SessionComputer::address);
                    return found == computers.end() ? std::int64_t(-1) : std::int64_t(found - computers.begin());
                }},
            {"connection_owner", {}, ScriptKind::String, [&](auto) -> ScriptValue {
                running(); require(!preparation); return std::string(owner);
            }},
            {"now", {}, ScriptKind::Integer, [&](auto) -> ScriptValue { running(); return std::int64_t(state.date); }},
            {"count", {ScriptKind::Integer}, ScriptKind::Integer,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(bank(at(a[0])).entries().size()); }},
            {"present", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto &entries = bank(at(a[0])).entries(); return entries[index(a[1], entries.size())].visible.has_value();
                }},
            {"append", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String, ScriptKind::String,
                        ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto c = at(a[0]); writable(c);
                    const auto date = std::get<std::int64_t>(a[1]); require(date > 0 && date <= UINT32_MAX);
                    auto &logs = bank(c); const auto slot = logs.entries().size();
                    logs.append({std::uint32_t(date), std::get<std::string>(a[2]), std::get<std::string>(a[3]),
                                 integer(a[4]), integer(a[5]), {}});
                    appended.emplace(c, slot); return std::int64_t(slot);
                }},
            {"set_data", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto c = at(a[0]); writable(c); const auto slot = index(a[1], bank(c).entries().size());
                    require(appended.contains({c, slot}));
                    bank(c).setData(slot, index(a[2], 3), std::get<std::string>(a[3])); return {};
                }},
            {"mark_suspicious", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto c = at(a[0]); writable(c); require(event == AccessLogEvent::Disconnect);
                    bank(c).setSuspicious(index(a[1], bank(c).entries().size()), integer(a[2])); return {};
                }},
            {"login_text", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::String,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    running(); require(event == AccessLogEvent::Login);
                    return _content->format(target, "en", "org.hackerelite.base:access-log.login",
                        {{"name", std::get<std::string>(a[0])}, {"level", std::to_string(integer(a[1]))}}).message.text;
                }},
            {"password_text", {}, ScriptKind::String, [&](auto) -> ScriptValue {
                running(); require(event == AccessLogEvent::Password);
                return _content->format(target, "en", "org.hackerelite.base:access-log.password", {}).message.text;
            }},
            {"file_server_text", {}, ScriptKind::String, [&](auto) -> ScriptValue {
                running(); require(event == AccessLogEvent::FileServer);
                return _content->format(target, "en", "org.hackerelite.base:access-log.file-server", {}).message.text;
            }},
            {"console_text", {}, ScriptKind::String, [&](auto) -> ScriptValue {
                running(); require(event == AccessLogEvent::Console);
                return _content->format(target, "en", "org.hackerelite.base:access-log.console", {}).message.text;
            }},
            {"records_text", {}, ScriptKind::String, [&](auto) -> ScriptValue {
                running(); require(event == AccessLogEvent::Records);
                return _content->format(target, "en", "org.hackerelite.base:access-log.records", {}).message.text;
            }},
            {"record_commit_text", {ScriptKind::Integer}, ScriptKind::String,
             [&](std::span<const ScriptValue> a) -> ScriptValue {
                running(); require(event == AccessLogEvent::RecordCommit && integer(a[0]) == context.record);
                return _content->format(target, "en", "org.hackerelite.base:access-log.record-commit",
                    {{"record", std::to_string(context.record)}}).message.text;
            }}
        };
        if (_fileRows) {
            hosts.push_back({"file_row_text", {}, ScriptKind::String, [&](auto) -> ScriptValue {
                running(); require(event == AccessLogEvent::FileRow);
                if (context.fileTitle)
                    return _content->format(target, "en", "org.hackerelite.base:access-log.file-row",
                        {{"title", *context.fileTitle}}).message.text;
                return _content->format(target, "en", "org.hackerelite.base:access-log.free-row",
                    {{"row", std::to_string(context.fileRow)}}).message.text;
            }});
        }
        const auto field = [&](std::string name, ScriptKind kind, auto read) {
            hosts.push_back({std::move(name), {ScriptKind::Integer, ScriptKind::Integer}, kind,
                [&, read](std::span<const ScriptValue> a) -> ScriptValue { return read(log(a)); }});
        };
        field("date", ScriptKind::Integer, [](const auto &entry) -> ScriptValue { return std::int64_t(entry.date); });
        field("type", ScriptKind::Integer, [](const auto &entry) -> ScriptValue { return std::int64_t(entry.type); });
        field("source", ScriptKind::String, [](const auto &entry) -> ScriptValue { return entry.source; });
        field("owner", ScriptKind::String, [](const auto &entry) -> ScriptValue { return entry.owner; });
        stage = "activation";
        auto instance = _content->activate(target, std::move(hosts), _cancellation); active = true;
        stage = preparation ? "prepare" : event == AccessLogEvent::Connect ? "connect" :
                event == AccessLogEvent::Login ? "login" : event == AccessLogEvent::Password ? "password" :
                event == AccessLogEvent::FileServer ? "file_server" : event == AccessLogEvent::FileRow ? "file_row" :
                event == AccessLogEvent::Records ? "records" :
                event == AccessLogEvent::RecordCommit ? "record_commit" : event == AccessLogEvent::Console ? "console" : "disconnect";
        ScriptValue result;
        switch (event) {
        case AccessLogEvent::Prepare: result = instance->invoke("prepare", {}, _cancellation); break;
        case AccessLogEvent::Connect: result = instance->invoke("connect", {}, _cancellation); break;
        case AccessLogEvent::Password: result = instance->invoke("password", {}, _cancellation); break;
        case AccessLogEvent::FileServer: result = instance->invoke("file_server", {}, _cancellation); break;
        case AccessLogEvent::FileRow: result = instance->invoke("file_row", {}, _cancellation); break;
        case AccessLogEvent::Console: result = instance->invoke("console", {}, _cancellation); break;
        case AccessLogEvent::Records: result = instance->invoke("records", {}, _cancellation); break;
        case AccessLogEvent::RecordCommit: {
            const std::array<ScriptValue, 1> args{std::int64_t(context.record)};
            result = instance->invoke("record_commit", args, _cancellation); break;
        }
        case AccessLogEvent::Login: {
            const std::array<ScriptValue, 2> args{context.name, std::int64_t(context.security)};
            result = instance->invoke("login", args, _cancellation); break;
        }
        case AccessLogEvent::Disconnect: {
            const std::array<ScriptValue, 2> args{tracing, traced};
            result = instance->invoke("disconnect", args, _cancellation); break;
        }
        }
        active = false; require(checkActive());
        stage = "validation";
        if (preparation && candidate.companyWorld)
            for (const auto &computer : candidate.companyWorld->computers) require(computer.logs.has_value());
        candidate.validate(*_content);
        const bool handled = preparation || std::get<bool>(result);
        state.companyWorld.swap(candidate.companyWorld);
        return handled;
    } catch (const ScriptError &error) {
        _failed = true; throw ScriptError(error.reason, "Access-log policy " + std::string(stage) + " failed: " + _provider);
    } catch (...) {
        _failed = true; throw std::runtime_error("Access-log policy " + std::string(stage) + " failed: " + _provider);
    }
}
SessionState prepareComputerLogs(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation) {
    auto candidate = state;
    AccessLogRule rule(content, std::move(cancellation));
    rule.evaluate(candidate, AccessLogEvent::Prepare);
    return candidate;
}
} // namespace HackerElite
