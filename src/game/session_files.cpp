// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_files.h"
#include "content/content_set.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:session.initialize";
std::int32_t integer(const ScriptValue &value, std::int32_t minimum = 0) {
    const auto number = std::get<std::int64_t>(value);
    if (number < minimum || number > INT32_MAX)
        throw std::runtime_error("File initialization argument is out of range");
    return static_cast<std::int32_t>(number);
}
} // namespace
void validateSessionInitializer(const ContentSet &content) {
    const auto selected = content.behavior(behavior);
    if (!selected.requirements.contains("session-initialize-v3") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 3)
        throw std::runtime_error("Session initialization provider requires session-initialize-v3 and "
                                 "initialize/deliver/initialize_files exports");
    for (const auto name : {"initialize", "deliver", "initialize_files"}) {
        const auto found = selected.declaration.exports.find(name);
        if (found == selected.declaration.exports.end() || !found->second.arguments.empty() ||
            found->second.result != ScriptKind::Nil)
            throw std::runtime_error(
                "Session initialization exports must be initialize/deliver/initialize_files() -> nil");
    }
}
SessionState prepareRemoteFiles(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) throw std::runtime_error("File initialization cancelled");
    };
    stopped();
    state.validate(content);
    if (state.remoteFilesInitialized) return state;
    validateSessionInitializer(content);
    auto candidate = state;
    std::set<std::string> created;
    bool invoking = false;
    const auto active = [&] {
        stopped();
        if (!invoking) throw std::runtime_error("File hosts require initialize_files");
    };
    const auto bank = [&](const ScriptValue &address) -> std::optional<FileBank> & {
        active();
        const auto &name = std::get<std::string>(address);
        const auto found = std::ranges::find(candidate.hosts, name, &SessionHost::address);
        if (found == candidate.hosts.end() || name == "127.0.0.1")
            throw std::runtime_error("Remote file bank requires a known non-gateway host");
        return found->files;
    };
    std::vector<ScriptHostFunction> hosts{
        {"has_host",
         {ScriptKind::String},
         ScriptKind::Boolean,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             active();
             return candidate.findHost(std::get<std::string>(a[0])) != nullptr;
         }},
        {"remote_bank",
         {ScriptKind::String, ScriptKind::Integer},
         ScriptKind::Boolean,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             auto &files = bank(a[0]);
             const auto capacity = integer(a[1]);
             if (capacity > static_cast<std::int32_t>(FileBank::maxCapacity))
                 throw std::runtime_error("Remote bank exceeds capacity limit");
             if (files) return false;
             files.emplace(capacity);
             created.insert(std::get<std::string>(a[0]));
             return true;
         }},
        {"remote_file",
         {ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
          ScriptKind::Integer, ScriptKind::Number, ScriptKind::Integer, ScriptKind::Integer},
         ScriptKind::Nil,
         [&](std::span<const ScriptValue> a) -> ScriptValue {
             auto &files = bank(a[0]);
             if (!files || !created.contains(std::get<std::string>(a[0])))
                 throw std::runtime_error("File initialization cannot change an existing or undeclared bank");
             const auto version = std::get<double>(a[6]);
             if (!std::isfinite(version) || version <= 0 || version > 1000)
                 throw std::runtime_error("Invalid remote file version");
             FileData data{std::get<std::string>(a[1]), integer(a[2]), integer(a[3]), integer(a[4]), integer(a[5]),
                           static_cast<float>(version), integer(a[7])};
             const auto slot = integer(a[8], -1);
             if (!files->insert(std::move(data), slot < 0 ? std::nullopt : std::optional(slot)))
                 throw std::runtime_error("Initial remote file cannot be placed in bank memory");
             return {};
         }}};
    auto instance = content.activate(behavior, std::move(hosts), cancellation);
    invoking = true;
    instance->invoke("initialize_files", {}, cancellation);
    invoking = false;
    stopped();
    candidate.remoteFilesInitialized = true;
    candidate.validate(content);
    stopped();
    return candidate;
}
} // namespace HackerElite
