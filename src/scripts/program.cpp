// SPDX-License-Identifier: GPL-3.0-or-later

#include "scripts/program.h"
#include "scripts/detail/context.h"
#ifndef PACK_VM_NO_DIAGNOSTICS
#include "debug/log.h"
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <set>
#include <stdexcept>

namespace HackerElite {
namespace {

HeLuaValue raw(const ScriptValue &value) {
    if (value.valueless_by_exception()) throw std::invalid_argument("Script value has no active type");
    HeLuaValue result{};
    result.kind = static_cast<HeLuaKind>(value.index());
    if (const auto *boolean = std::get_if<bool>(&value)) result.boolean = *boolean;
    else if (const auto *integer = std::get_if<std::int64_t>(&value)) result.integer = *integer;
    else if (const auto *number = std::get_if<double>(&value)) {
        if (!std::isfinite(*number)) throw std::invalid_argument("Non-finite script number");
        result.number = *number;
    } else if (const auto *text = std::get_if<std::string>(&value)) {
        if (text->size() > 65536) throw std::invalid_argument("Script string exceeds 65536 bytes");
        result.string = text->data(); result.length = text->size();
    }
    return result;
}

ScriptValue value(const HeLuaValue &raw) {
    switch (raw.kind) {
        case HE_NIL: return std::monostate{};
        case HE_BOOLEAN: return raw.boolean != 0;
        case HE_INTEGER: return raw.integer;
        case HE_NUMBER: return raw.number;
        case HE_STRING: return std::string(raw.string, raw.length);
    }
    throw std::runtime_error("Invalid primitive type from Lua bridge");
}

ScriptFailure failureReason(HeLuaFailure reason) {
    switch (reason) {
    case HE_FAILURE_INSTRUCTIONS: return ScriptFailure::Instructions;
    case HE_FAILURE_HEAP: return ScriptFailure::Heap;
    case HE_FAILURE_HOST_CALLS: return ScriptFailure::HostCalls;
    case HE_FAILURE_CANCELLED: return ScriptFailure::Cancelled;
    case HE_FAILURE_RUNTIME: return ScriptFailure::Runtime;
    }
    return ScriptFailure::Runtime;
}

#ifndef PACK_VM_NO_DIAGNOSTICS
void logFailure(const ScriptLogIdentity &identity, const std::string &script, const char *phase,
                const char *operation, ScriptLimits limits, const HeLuaError &error, std::string_view failedHost = {}) noexcept {
    if (!Debug::enabled(Debug::Component::Scripts, 1)) return;
    const char *reason = failedHost.empty() ? "Lua runtime error" : "host callback rejected";
    switch (failureReason(error.reason)) {
    case ScriptFailure::Instructions: reason = "instruction limit exceeded"; break;
    case ScriptFailure::Heap: reason = "Lua heap limit exceeded"; break;
    case ScriptFailure::HostCalls: reason = "host call limit exceeded"; break;
    case ScriptFailure::Cancelled: reason = "execution cancelled"; break;
    case ScriptFailure::Runtime: break;
    }
    // Lua error strings may contain host-returned credentials or player text.
    // Retain the source location and host name without copying that payload.
    std::string_view line = "unknown";
    const std::string_view message(error.message);
    if (message.starts_with(script) && message.size() > script.size() && message[script.size()] == ':') {
        auto rest = message.substr(script.size() + 1);
        const auto end = rest.find_first_not_of("0123456789");
        if (end && end != rest.npos && rest[end] == ':') {
            line = rest.substr(0, end);
        }
    }
    HE_DEBUG(1, Debug::Component::Scripts,
             "VM %s failed provider=%s behavior=%s script=%s export=%s reason=%s line=%.*s host=%.*s heap-limit=%zu instruction-limit=%llu host-call-limit=%u; VM closed",
             phase, identity.provider.c_str(), identity.behavior.c_str(), script.c_str(), operation, reason,
             static_cast<int>(line.size()), line.data(),
             static_cast<int>(failedHost.empty() ? 4 : failedHost.size()), failedHost.empty() ? "none" : failedHost.data(),
             limits.heapBytes, static_cast<unsigned long long>(limits.instructions), limits.hostCalls);
}
#endif

} // namespace

struct ScriptProgram::SelectedChunk {
    std::once_flag once;
    std::unique_ptr<HeLuaChunk, decltype(&he_lua_free_chunk)> compiled{nullptr, he_lua_free_chunk};
};

std::shared_ptr<ScriptProgram::SelectedChunk> ScriptProgram::newSelectedChunk() {
    return std::make_shared<SelectedChunk>();
}

struct ScriptProgram::Impl {
    std::string name;
    ScriptLogIdentity identity;
    ScriptLimits limits;
    std::string currentExport;
    std::string_view failedHost;
    std::vector<ScriptHostFunction> host;
    std::vector<const char *> names;
    ScriptValue scratch;
    ScriptCancellation cancellation;
    bool active = false, cancelled = false;
    std::unique_ptr<HeLuaContext, decltype(&he_lua_destroy)> context{nullptr, he_lua_destroy};

    static int stopped(void *owner) noexcept {
        const auto &self = *static_cast<Impl *>(owner);
        return self.cancelled || (self.cancellation && self.cancellation->load(std::memory_order_relaxed));
    }

    static int dispatch(void *owner, std::size_t slot, const HeLuaValue *arguments, std::size_t count,
                        HeLuaValue *result, char *error, std::size_t capacity) noexcept {
        auto &self = *static_cast<Impl *>(owner);
        try {
            const auto &binding = self.host.at(slot);
            if (count != binding.arguments.size()) throw std::runtime_error("Wrong host argument count");
            std::array<ScriptValue, 16> converted;
            for (std::size_t i = 0; i < count; ++i) {
                if (static_cast<ScriptKind>(arguments[i].kind) != binding.arguments[i])
                    throw std::runtime_error("Wrong host argument type (no implicit coercion)");
                converted[i] = value(arguments[i]);
            }
            self.scratch = binding.call(std::span(converted).first(count));
            if (self.scratch.index() != static_cast<std::size_t>(binding.result)) throw std::runtime_error("Wrong host result type");
            *result = raw(self.scratch);
            return 1;
        } catch (const std::exception &failure) {
            self.failedHost = slot < self.host.size() ? std::string_view(self.host[slot].name) : std::string_view{};
            const auto length = std::min(std::strlen(failure.what()), capacity - 1);
            std::memcpy(error, failure.what(), length); error[length] = '\0';
        } catch (...) {
            self.failedHost = slot < self.host.size() ? std::string_view(self.host[slot].name) : std::string_view{};
            constexpr char text[] = "Host callback raised an unknown exception";
            const auto length = std::min(sizeof(text) - 1, capacity - 1);
            std::memcpy(error, text, length); error[length] = '\0';
        }
        return 0;
    }
};

ScriptProgram::ScriptProgram(std::string_view source, std::string name,
                             std::vector<ScriptHostFunction> host, ScriptLimits limits,
                             ScriptCancellation cancellation, ScriptLogIdentity identity)
    : ScriptProgram(source, std::move(name), std::move(host), limits, std::move(cancellation), std::move(identity), nullptr) {}

ScriptProgram::ScriptProgram(std::string_view source, std::string name,
                             std::vector<ScriptHostFunction> host, ScriptLimits limits,
                             ScriptCancellation cancellation, ScriptLogIdentity identity, SelectedChunk *selectedChunk,
                             std::span<const Module> modules, std::span<const std::string> imports)
    : _impl(std::make_unique<Impl>()) {
    if (source.size() > maxScriptSourceBytes) throw std::invalid_argument("Script source exceeds 1 MiB");
    if (name.empty() || name.size() > 256 || name.find_first_of(std::string_view("\0\r\n", 3)) != name.npos)
        throw std::invalid_argument("Script name must contain 1..256 bytes without NUL or line breaks");
    if (!limits.valid())
        throw std::invalid_argument("Script limits require 256 KiB..64 MiB heap, 1..10000000 instructions and 1..65536 host calls");
    if (host.size() > 160) throw std::invalid_argument("Script context exceeds 160 host functions");
    std::set<std::string> names;
    for (const auto &binding : host) {
        if (!scriptIdentifier(binding.name) || binding.name == "debug" || !names.insert(binding.name).second || !binding.call || binding.arguments.size() > 16)
            throw std::invalid_argument("Invalid/duplicate script host binding, reserved name or too many arguments");
        const auto valid = [](ScriptKind kind) { return kind >= ScriptKind::Nil && kind <= ScriptKind::String; };
        if (!valid(binding.result)) throw std::invalid_argument("Invalid host result kind");
        for (const auto kind : binding.arguments) if (!valid(kind)) throw std::invalid_argument("Invalid host argument kind");
    }
    for (const auto *part : {&identity.behavior, &identity.provider})
        if (part->size() > 257 || part->find_first_of(std::string_view("\0\r\n", 3)) != part->npos)
            throw std::invalid_argument("Invalid script log identity");
    _impl->name = std::move(name);
    _impl->identity = std::move(identity);
    _impl->limits = limits;
#ifndef PACK_VM_NO_DIAGNOSTICS
    host.push_back({"debug", {ScriptKind::String, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
        [owner = _impl.get()](std::span<const ScriptValue> arguments) -> ScriptValue {
            const auto component = Debug::findComponent(std::get<std::string>(arguments[0]));
            const auto level = std::get<std::int64_t>(arguments[1]);
            const auto &message = std::get<std::string>(arguments[2]);
            if (!component) throw std::invalid_argument("Unregistered debug component");
            if (level < 1 || level > Debug::maxLevel) throw std::invalid_argument("Debug level must be an integer from 1 through 5");
            if (message.empty() || message.size() > 1024) throw std::invalid_argument("Debug message must contain 1..1024 bytes");
            if (Debug::enabled(*component, static_cast<unsigned>(level))) {
                std::array<char, Debug::maxMessageBytes + 1> record{};
                const int prefix = std::snprintf(record.data(), record.size(),
                    "provider=%s behavior=%s script=%s export=%s message=", owner->identity.provider.c_str(),
                    owner->identity.behavior.c_str(), owner->name.c_str(), owner->currentExport.c_str());
                if (prefix >= 0 && static_cast<std::size_t>(prefix) + message.size() <= Debug::maxMessageBytes) {
                    std::memcpy(record.data() + prefix, message.data(), message.size());
                    Debug::writeText(*component, static_cast<unsigned>(level),
                                     std::string_view(record.data(), static_cast<std::size_t>(prefix) + message.size()));
                }
            }
            return {};
        }});
#endif
    _impl->host = std::move(host); _impl->cancellation = std::move(cancellation);
    for (const auto &binding : _impl->host) _impl->names.push_back(binding.name.c_str());
    const HeLuaHost bridge{_impl.get(), _impl->names.size(), _impl->names.data(), Impl::dispatch, Impl::stopped};
    const auto chunk = "@" + _impl->name;
    const HeLuaLimits budget{limits.heapBytes, limits.instructions, limits.hostCalls};
    HeLuaError error{};
    if (selectedChunk) {
        std::vector<const char *> names;
        auto count = imports.size();
        for (const auto &module : modules) count += module.imports.size();
        names.reserve(count);
        const auto prepare = [&](SelectedChunk &cache, std::string_view text, const std::string &path,
                                 const char *id, std::span<const std::string> dependencies) {
            std::call_once(cache.once, [&] {
                const auto filename = "@" + path;
                cache.compiled.reset(he_lua_compile(text.data(), text.size(), filename.c_str(),
                    limits.heapBytes, _impl.get(), Impl::stopped, &error));
                if (!cache.compiled) {
#ifndef PACK_VM_NO_DIAGNOSTICS
                    logFailure(_impl->identity, path, "compile", "none", limits, error);
#endif
                    throw ScriptError(failureReason(error.reason), "Script '" + path + "' load: " + error.message);
                }
#ifndef PACK_VM_NO_DIAGNOSTICS
                HE_DEBUG(3, Debug::Component::Scripts, "Compiled script provider=%s script=%s",
                         _impl->identity.provider.c_str(), path.c_str());
#endif
            });
            const auto start = names.size();
            for (const auto &key : dependencies) names.push_back(key.c_str());
            return HeLuaModule{id, path.c_str(), cache.compiled.get(), dependencies.empty() ? nullptr : names.data() + start,
                               dependencies.size()};
        };
        std::vector<HeLuaModule> files;
        files.reserve(modules.size());
        for (const auto &module : modules)
            files.push_back(prepare(module.chunk, module.source, module.script, module.id.c_str(), module.imports));
        const auto root = prepare(*selectedChunk, source, _impl->name, chunk.c_str(), imports);
        _impl->context.reset(he_lua_create_compiled(&root, files.data(), files.size(), budget, bridge, &error));
    } else {
        _impl->context.reset(he_lua_create(source.data(), source.size(), chunk.c_str(), budget,
            bridge, &error));
    }
    _impl->cancellation.reset();
#ifndef PACK_VM_NO_DIAGNOSTICS
    if (!_impl->context)
        logFailure(_impl->identity, _impl->name, "load", "none", limits, error);
    else
        HE_DEBUG(3, Debug::Component::Scripts, "VM ready provider=%s behavior=%s script=%s heap=%zu instructions=%llu host-calls=%u",
                 _impl->identity.provider.c_str(), _impl->identity.behavior.c_str(), _impl->name.c_str(),
                 limits.heapBytes, static_cast<unsigned long long>(limits.instructions), limits.hostCalls);
#endif
    if (!_impl->context) throw ScriptError(failureReason(error.reason), "Script '" + _impl->name + "' load: " + error.message);
}

ScriptProgram::~ScriptProgram() = default;

ScriptValue ScriptProgram::invoke(std::string_view entry, std::span<const ScriptValue> arguments, ScriptCancellation cancellation) {
    if (_impl->active) throw std::logic_error("Script context cannot be reentered");
    if (!_impl->context) throw std::runtime_error("Script '" + _impl->name + "': context closed after failure/cancellation");
    if (!scriptIdentifier(entry) || arguments.size() > 16) throw std::invalid_argument("Invalid script export name or more than 16 arguments");
    const std::string name(entry);
    std::array<HeLuaValue, 16> converted;
    for (std::size_t i = 0; i < arguments.size(); ++i) converted[i] = raw(arguments[i]);
    _impl->currentExport = name;
    _impl->failedHost = {};
    _impl->cancellation = std::move(cancellation); _impl->active = true;
    try {
        HeLuaError error{};
        HeLuaValue result;
        if (!he_lua_invoke(_impl->context.get(), name.c_str(), converted.data(), arguments.size(), &result, &error)) {
#ifndef PACK_VM_NO_DIAGNOSTICS
            logFailure(_impl->identity, _impl->name, "export", name.c_str(), _impl->limits, error, _impl->failedHost);
#endif
            throw ScriptError(failureReason(error.reason), "Script '" + _impl->name + "', export '" + name + "': " + error.message);
        }
        auto output = value(result);
        he_lua_clear(_impl->context.get());
        _impl->scratch = {};
        _impl->active = false; _impl->cancellation.reset(); _impl->currentExport.clear();
        return output;
    } catch (...) {
        _impl->context.reset();
        _impl->scratch = {};
        _impl->active = false; _impl->cancellation.reset(); _impl->currentExport.clear();
        throw;
    }
}

void ScriptProgram::cancel() {
#ifndef PACK_VM_NO_DIAGNOSTICS
    if (!_impl->cancelled)
        HE_DEBUG(2, Debug::Component::Scripts, "VM cancelled provider=%s behavior=%s script=%s",
                 _impl->identity.provider.c_str(), _impl->identity.behavior.c_str(), _impl->name.c_str());
#endif
    _impl->cancelled = true;
    if (!_impl->active) _impl->context.reset();
}

void ScriptProgram::requireExports(std::span<const std::string> names) {
    if (_impl->active) throw std::logic_error("Script context cannot be reentered");
    if (!_impl->context) throw std::runtime_error("Script '" + _impl->name + "': context closed after failure/cancellation");
    if (names.empty() || names.size() > 32) throw std::invalid_argument("Expected 1..32 declared script exports");
    std::array<const char *, 32> pointers;
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (!scriptIdentifier(names[i])) throw std::invalid_argument("Invalid declared script export name");
        pointers[i] = names[i].c_str();
    }
    HeLuaError error{};
    if (!he_lua_require_exports(_impl->context.get(), pointers.data(), names.size(), &error)) {
#ifndef PACK_VM_NO_DIAGNOSTICS
        logFailure(_impl->identity, _impl->name, "contract", "none", _impl->limits, error);
#endif
        _impl->context.reset();
        throw ScriptError(failureReason(error.reason), "Script '" + _impl->name + "' exports: " + error.message);
    }
}

} // namespace HackerElite
