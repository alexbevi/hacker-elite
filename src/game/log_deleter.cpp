// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/log_deleter.h"
#include "game/session_random.h"
#include "game/world_limits.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <set>

namespace HackerElite {
namespace {
constexpr std::string_view targetId = "org.hackerelite.base:tasks.log-deleter";
constexpr std::array outcomes{"unchanged", "admitted", "busy", "empty", "unsupported", "removing", "shifting",
                             "modified", "compacted", "finished", "disconnected", "lost-slot"};
void require(bool value) { if (!value) throw std::runtime_error("Invalid Log Deleter operation or work"); }
std::int32_t integer(const ScriptValue &value, std::int64_t low = INT32_MIN, std::int64_t high = INT32_MAX) {
    const auto n = std::get<std::int64_t>(value); require(n >= low && n <= high); return static_cast<std::int32_t>(n);
}
void validate(const LogDeletionWork &work) {
    require(work.phase >= LogDeletionPhase::Target && work.phase <= LogDeletionPhase::Finished &&
        work.slot >= -1 && work.slot < std::int32_t(AccessLogBank::maxSlots) &&
        work.cursor >= 0 && work.cursor <= std::int32_t(AccessLogBank::maxSlots) &&
        work.required >= 0 && work.completed >= 0 && work.shiftWork >= 0);
}
const char *scriptFailure(ScriptFailure cause) {
    switch (cause) {
    case ScriptFailure::Instructions: return "Lua instruction limit exceeded";
    case ScriptFailure::Heap: return "Lua heap limit exceeded";
    case ScriptFailure::HostCalls: return "Lua host call limit exceeded";
    case ScriptFailure::Cancelled: return "Lua execution cancelled";
    case ScriptFailure::Runtime: return "Lua execution failed (enable --debug scripts for the export and host callback)";
    }
    return "Lua execution failed";
}
} // namespace
std::string_view logDeletionOutcomeName(LogDeletionOutcome outcome) noexcept {
    const auto index=static_cast<std::size_t>(outcome);
    return index<outcomes.size() ? outcomes[index] : "unknown";
}
LogDeleterRule::LogDeleterRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(targetId); _provider = selected.provider;
    const auto matches = [&](std::string_view name, std::vector<ScriptKind> arguments) {
        const auto entry = selected.declaration.exports.find(name);
        return entry != selected.declaration.exports.end() && entry->second.arguments == arguments && entry->second.result == ScriptKind::Nil;
    };
    require(selected.requirements.contains("log-deleter-v1") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 2 && matches("target", {ScriptKind::Number, ScriptKind::Integer}) &&
        matches("advance", {ScriptKind::Number, ScriptKind::Integer, ScriptKind::Boolean}));
}
bool LogDeleterRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
LogDeletionAdmission LogDeleterRule::target(const AccessLogBank &bank, const LogDeletionWork &work, float version, std::int32_t slot) {
    const auto result = evaluate(bank, work, version, slot, Operation::Target, false, 0, {});
    return {result.work,result.outcome};
}
LogDeletionResult LogDeleterRule::advance(const AccessLogBank &bank, const LogDeletionWork &work, float version,
    std::int32_t units, bool connected, SessionRandomState randomSeed, std::span<const std::string> locations) {
    if (units < 0) throw LogDeletionError("log-deleter.invalid-cpu-work", "CPU work units must be nonnegative, got " + std::to_string(units));
    return evaluate(bank, work, version, units, Operation::Advance, connected, randomSeed, locations);
}
LogDeletionResult LogDeleterRule::evaluate(const AccessLogBank &bank, const LogDeletionWork &work, float version,
    std::int32_t value, Operation operation, bool connected, SessionRandomState randomSeed, std::span<const std::string> locations) {
    if (locations.size() > maxWorldHosts)
        throw LogDeletionError("log-deleter.host-limit", "host count " + std::to_string(locations.size()) +
                               " exceeds world limit " + std::to_string(maxWorldHosts));
    if (!std::isfinite(version)) throw LogDeletionError("log-deleter.invalid-version", "software version must be finite");
    try {
        bank.validate();
    } catch (const std::runtime_error &) {
        throw LogDeletionError("log-deleter.invalid-bank", "captured access-log bank failed slot or field validation");
    }
    try {
        validate(work);
    } catch (const std::runtime_error &) {
        throw LogDeletionError("log-deleter.invalid-work", "captured work has an invalid phase, slot, cursor or counter");
    }
    std::set<std::string> addresses;
    for (std::size_t i = 0; i < locations.size(); ++i) {
        const auto &address = locations[i];
        try {
            AccessLog{1, address, "", 0, 0, {}}.validate();
        } catch (const std::runtime_error &) {
            throw LogDeletionError("log-deleter.invalid-host", "invalid log-source host at index " + std::to_string(i));
        }
        if (!addresses.insert(address).second)
            throw LogDeletionError("log-deleter.duplicate-host", "duplicate log-source host at index " + std::to_string(i));
    }
    if (!checkActive()) throw LogDeletionError("log-deleter.inactive", "Log Deleter rule is inactive");
    try {
        const bool advancing = operation == Operation::Advance;
        auto entries = bank.entries();
        LogDeletionResult result{bank,work,randomSeed,LogDeletionOutcome::Unchanged,{}};
        SessionRandom random(randomSeed);
        bool running = false, published = false, drewRandom = false;
        std::set<std::size_t> replaced;
        const auto active = [&] { require(running && !published && checkActive()); };
        const auto at = [&](const ScriptValue &arg) {
            active(); return std::size_t(integer(arg, 0, std::int64_t(entries.size())-1));
        };
        const auto visible = [&](const ScriptValue &arg) -> const AccessLog & {
            const auto slot = at(arg); require(entries[slot].visible.has_value()); return *entries[slot].visible;
        };
        const auto editing = [&] { active(); require(advancing); };
        const auto date = [&](const ScriptValue &arg) {
            const auto n = std::get<std::int64_t>(arg); require(n > 0 && n <= UINT32_MAX); return std::uint32_t(n);
        };
        const auto readWork=[&](std::span<const ScriptValue> a) {
            LogDeletionWork next{LogDeletionPhase(integer(a[0],0,3)),integer(a[1]),integer(a[2]),integer(a[3]),integer(a[4]),integer(a[5])};
            validate(next); return next;
        };
        const auto readOutcome=[&](const ScriptValue &value) {
            const auto found=std::ranges::find(outcomes,std::get<std::string>(value));
            require(found!=outcomes.end()); return LogDeletionOutcome(found-outcomes.begin());
        };
        std::vector<ScriptHostFunction> hosts{
            {"work", {ScriptKind::String}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto &key = std::get<std::string>(a[0]);
                if (key == "phase") return std::int64_t(work.phase);
                if (key == "slot") return std::int64_t(work.slot);
                if (key == "cursor") return std::int64_t(work.cursor);
                if (key == "required") return std::int64_t(work.required);
                if (key == "completed") return std::int64_t(work.completed);
                require(key == "shift_work"); return std::int64_t(work.shiftWork);
            }},
            {"count", {}, ScriptKind::Integer, [&](auto) -> ScriptValue { active(); return std::int64_t(entries.size()); }},
            {"present", {ScriptKind::Integer}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto n = std::get<std::int64_t>(a[0]);
                return n >= 0 && std::uint64_t(n) < entries.size() && entries[n].visible.has_value();
            }},
            {"date", {ScriptKind::Integer}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(visible(a[0]).date); }},
            {"source", {ScriptKind::Integer}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue { return visible(a[0]).source; }},
            {"replace", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer},
                ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                    editing(); const auto slot = at(a[0]); require(entries[slot].original.has_value());
                    AccessLog log{date(a[1]),std::get<std::string>(a[2]),std::get<std::string>(a[3]),integer(a[4]),integer(a[5]),{}};
                    log.validate(); entries[slot].visible = std::move(log); replaced.insert(slot);
                    result.edits.push_back({LogDeletionEdit::Kind::ReplaceVisible,std::int32_t(slot)}); return {};
                }},
            {"copy", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer},
                ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                    editing(); const auto slot = at(a[0]), from = at(a[1]); require(entries[slot].original && entries[from].visible);
                    auto log = *entries[from].visible; log.date = date(a[2]); log.suspicious = integer(a[3]); log.validate();
                    entries[slot].visible = std::move(log); replaced.insert(slot);
                    result.edits.push_back({LogDeletionEdit::Kind::ReplaceVisible,std::int32_t(slot),std::int32_t(from)}); return {};
                }},
            {"set_data", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    editing(); const auto slot = at(a[0]); require(replaced.contains(slot) && entries[slot].visible);
                    auto log = *entries[slot].visible; log.data[integer(a[1],0,2)] = std::get<std::string>(a[2]); log.validate();
                    entries[slot].visible = std::move(log);
                    result.edits.push_back({LogDeletionEdit::Kind::SetData,std::int32_t(slot)}); return {};
                }},
            {"clear", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                editing(); const auto slot = at(a[0]); entries[slot].visible.reset();
                result.edits.push_back({LogDeletionEdit::Kind::ClearVisible,std::int32_t(slot)}); return {};
            }},
            {"shift", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                editing(); const auto slot = at(a[0]); require(slot+1 < entries.size() && entries[slot+1].visible && !entries[slot].visible);
                entries[slot] = std::move(entries[slot+1]); entries[slot+1] = {};
                result.edits.push_back({LogDeletionEdit::Kind::ShiftPair,std::int32_t(slot),std::int32_t(slot+1)}); return {};
            }},
            {"resize", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                editing(); const auto size = integer(a[0],0,std::int64_t(entries.size())); entries.resize(size);
                result.edits.push_back({LogDeletionEdit::Kind::Resize,size}); return {};
            }},
            {"location_count", {}, ScriptKind::Integer, [&](auto) -> ScriptValue { active(); return std::int64_t(locations.size()); }},
            {"location", {ScriptKind::Integer}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); return locations[integer(a[0],0,std::int64_t(locations.size())-1)];
            }},
            {"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
                editing(); const auto value = random.draw(integer(a[0]),integer(a[1])); drewRandom = true; return std::int64_t(value);
            }},
            {"file_access_text", {}, ScriptKind::String, [&](auto) -> ScriptValue {
                active(); return _content->lookup(targetId,"en","org.hackerelite.base:access-log.file-access").message.text;
            }},
            {"sample", {ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::String},
                ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                    editing(); require(result.samples.size()<AccessLogBank::maxSlots*2+8);
                    result.samples.push_back({readWork(a),entries.size(),readOutcome(a[6])}); return {};
                }},
            {"publish", {ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::String},
                ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                    active();
                    result.work=readWork(a); result.outcome=readOutcome(a[6]); published=true; return {};
                }}
        };
        auto instance = _content->activate(targetId,std::move(hosts),_cancellation); running = true;
        if (advancing) {
            const std::array<ScriptValue,3> args{double(version),std::int64_t(value),connected};
            (void)instance->invoke("advance",args,_cancellation);
        } else {
            const std::array<ScriptValue,2> args{double(version),std::int64_t(value)};
            (void)instance->invoke("target",args,_cancellation);
        }
        running = false;
        if (!checkActive()) throw LogDeletionError("log-deleter.cancelled", "Log Deleter rule was cancelled before publication");
        if (!published)
            throw LogDeletionError("log-deleter.missing-result", std::string(advancing ? "advance" : "target") + " returned without publishing a result");
        result.bank = AccessLogBank::restore(std::move(entries));
        if (drewRandom) result.randomSeed = random.state();
        return result;
    } catch (const LogDeletionError &) {
        _failed = true;
        throw;
    } catch (const ScriptError &error) {
        _failed = true;
        throw LogDeletionError("log-deleter.script-failure", scriptFailure(error.reason));
    } catch (...) {
        _failed = true;
        throw LogDeletionError("log-deleter.invalid-candidate", "could not prepare or validate the candidate access-log bank");
    }
}
} // namespace HackerElite
