// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/console_operation.h"
#include <algorithm>
#include <array>
#include <set>

namespace HackerElite {
namespace {
constexpr std::string_view target = "hacker-elite:world.console";
void require(bool value) { if (!value) throw std::runtime_error("Invalid console operation"); }
std::int32_t integer(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value); require(n >= INT32_MIN && n <= INT32_MAX); return std::int32_t(n);
}
}
std::string_view consoleDirectoryName(ConsoleDirectory directory) {
    constexpr std::array names{"/","pub","usr","log","rec","sys"};
    require(static_cast<unsigned>(directory) < names.size()); return names[static_cast<unsigned>(directory)];
}
bool consoleFileNameMatches(std::string_view title, std::string_view lowerName) {
    return std::ranges::equal(title, lowerName, [](char stored, char name) {
        if (stored >= 'A' && stored <= 'Z') stored += 'a' - 'A';
        return stored == name;
    });
}
const FileInstance *findConsoleFile(const FileBank &files, std::string_view lowerName) {
    for (const auto &entry : files.entries()) {
        if (entry && consoleFileNameMatches(entry->data.title, lowerName)) return &*entry;
    }
    return nullptr;
}
std::string consoleProgramFeedback(const ContentSet &content, std::string_view program,
                                   bool tracerInstalled, std::optional<float> infectionVersion,
                                   const ScriptCancellation &cancellation) {
    constexpr std::string_view feedbackTarget = "hacker-elite:world.console-program-feedback";
    if (!content.providers().contains(feedbackTarget)) return {};

    const auto selected = content.behavior(feedbackTarget);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    const auto describe = exports.find("describe");
    require(selected.requirements.contains("console-program-feedback-v1") &&
            !selected.declaration.stateSchema && exports.size() == 1 && describe != exports.end() &&
            describe->second.arguments == std::vector{String, Boolean, Number} && describe->second.result == String);
    auto instance = content.activate(feedbackTarget, {}, cancellation);
    const std::array<ScriptValue, 3> args{std::string(program), tracerInstalled,
        double(infectionVersion.value_or(-1.0f))};
    auto feedback = std::get<std::string>(instance->invoke("describe", args, cancellation));
    require(!feedback.empty() && feedback.size() <= 64 &&
            feedback.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == std::string::npos);
    return feedback;
}
ConsoleRule::ConsoleRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(target); _provider = selected.provider;
    const auto matches = [&](std::string_view name, ScriptKind argument, ScriptKind result) {
        const auto found = selected.declaration.exports.find(std::string(name));
        return found != selected.declaration.exports.end() && found->second.arguments == std::vector{argument} && found->second.result == result;
    };
    require(selected.requirements.contains("console-operations-v1") && !selected.declaration.stateSchema && selected.declaration.exports.size() == 3 &&
        matches("delete",ScriptKind::String,ScriptKind::String) && matches("erase",ScriptKind::String,ScriptKind::Boolean) &&
        matches("shutdown",ScriptKind::Boolean,ScriptKind::String));
}
bool ConsoleRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
ConsoleResult ConsoleRule::prepare(const ConsoleInput &input, ConsoleRequest request) {
    require(input.date && (request.action == ConsoleAction::Delete || request.action == ConsoleAction::Erase || request.action == ConsoleAction::Shutdown));
    require(input.systems.size() <= WorldSecurity::maxSystems);
    for (const auto &system : input.systems) require(system.type >= 0 && system.level >= 0);
    const auto directory = std::string(consoleDirectoryName(request.directory));
    if (input.files) input.files->validate();
    if (input.logs) input.logs->validate();
    if (!checkActive()) throw std::runtime_error("Console rule is inactive");
    try {
        ConsoleResult candidate{ConsoleOutcome::Declined};
        bool active = false;
        std::set<std::size_t> replaced;
        std::optional<std::vector<AccessLogPair>> logs;
        const auto running = [&] { require(active && checkActive()); };
        auto instance = _content->activate(target, {
            {"system_running",{ScriptKind::Integer},ScriptKind::Boolean,[&](std::span<const ScriptValue> a)->ScriptValue {
                running(); const auto kind = integer(a[0]); return std::ranges::any_of(input.systems,
                    [&](const auto &s){return s.type == kind && s.enabled && !s.bypassed;});
            }},
            {"file_count",{},ScriptKind::Integer,[&](auto)->ScriptValue {
                running(); require(input.files); return std::int64_t(std::ranges::count_if(input.files->entries(),[](const auto &f){return f.has_value();}));
            }},
            {"format_files",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                running(); require(request.action == ConsoleAction::Erase && request.directory == ConsoleDirectory::User && input.files && !candidate.files);
                candidate.files = *input.files; candidate.files->format(); return {};
            }},
            {"log_count",{},ScriptKind::Integer,[&](auto)->ScriptValue {
                running(); require(input.logs); return std::int64_t(input.logs->entries().size());
            }},
            {"log_present",{ScriptKind::Integer},ScriptKind::Boolean,[&](std::span<const ScriptValue> a)->ScriptValue {
                running(); const auto i=std::get<std::int64_t>(a[0]); require(input.logs && i >= 0 && std::uint64_t(i) < input.logs->entries().size());
                return input.logs->entries()[i].visible.has_value();
            }},
            {"replace_log",{ScriptKind::Integer,ScriptKind::String,ScriptKind::String,ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Nil,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    running(); const auto slot=std::get<std::int64_t>(a[0]);
                    require(request.action == ConsoleAction::Erase && request.directory == ConsoleDirectory::Logs && input.logs &&
                        slot >= 0 && std::uint64_t(slot) < input.logs->entries().size() && input.logs->entries()[slot].visible && replaced.insert(slot).second);
                    if (!logs) logs = input.logs->entries();
                    (*logs)[slot].visible = AccessLog{input.date,std::get<std::string>(a[1]),std::get<std::string>(a[2]),integer(a[3]),integer(a[4]),{}};
                    return {};
                }},
            {"stoppable",{},ScriptKind::Boolean,[&](auto)->ScriptValue {
                running(); require(request.action == ConsoleAction::Shutdown); return input.stoppable;
            }},
            {"stop",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                running(); require(request.action == ConsoleAction::Shutdown && input.stoppable && !candidate.stopped); candidate.stopped = true; return {};
            }}
        },_cancellation);
        active = true;
        if (request.action == ConsoleAction::Erase) {
            const std::array<ScriptValue,1> args{directory};
            const auto applied = std::get<bool>(instance->invoke("erase",args,_cancellation));
            require(applied || (!candidate.files && !logs));
            candidate.outcome = applied ? ConsoleOutcome::Applied : ConsoleOutcome::Declined;
        } else {
            const std::array<ScriptValue,1> args{request.action == ConsoleAction::Shutdown ? ScriptValue(request.systemFilesDeleted) : ScriptValue(directory)};
            const auto result = std::get<std::string>(instance->invoke(request.action == ConsoleAction::Shutdown ? "shutdown" : "delete",args,_cancellation));
            if (request.action == ConsoleAction::Delete) {
                if (result == "ready") candidate.outcome = ConsoleOutcome::Ready;
                else if (result == "ready-format") { require(request.directory == ConsoleDirectory::System && input.files); candidate.outcome = ConsoleOutcome::ReadyFormat; }
                else if (result == "proxy") candidate.outcome = ConsoleOutcome::Proxy;
                else if (result == "firewall") candidate.outcome = ConsoleOutcome::Firewall;
                else { require(result == "inaccessible"); candidate.outcome = ConsoleOutcome::Inaccessible; }
            } else {
                if (result == "proxy") { require(!candidate.stopped); candidate.outcome = ConsoleOutcome::Proxy; }
                else if (result == "reboot") { require(!candidate.stopped); candidate.outcome = ConsoleOutcome::Reboot; }
                else { require(result == "kernel-missing" && candidate.stopped == input.stoppable); candidate.outcome = ConsoleOutcome::KernelMissing; }
            }
        }
        active = false; require(checkActive());
        if (candidate.files) candidate.files->validate();
        if (logs) candidate.logs = AccessLogBank::restore(std::move(*logs));
        return candidate;
    } catch (const ScriptError &error) {
        _failed = true; throw ScriptError(error.reason,"Console operation failed: " + _provider);
    } catch (...) {
        _failed = true; throw std::runtime_error("Console operation failed: " + _provider);
    }
}
} // namespace HackerElite
