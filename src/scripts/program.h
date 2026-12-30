// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "scripts/contract.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace HackerElite {
namespace Engine { class EntryScript; }

// Request cancellation with store(true); do not reset the shared flag.
using ScriptCancellation = std::shared_ptr<const std::atomic_bool>;
using ScriptValue = std::variant<std::monostate, bool, std::int64_t, double, std::string>;

struct ScriptHostFunction {
    std::string name;
    std::vector<ScriptKind> arguments;
    ScriptKind result;
    std::function<ScriptValue(std::span<const ScriptValue>)> call;
};

struct ScriptLogIdentity { std::string behavior, provider; };

enum class ScriptFailure { Runtime, Instructions, Heap, HostCalls, Cancelled };
class ScriptError : public std::runtime_error {
public:
    ScriptError(ScriptFailure failure, std::string message)
        : std::runtime_error(std::move(message)), reason(failure) {}
    const ScriptFailure reason;
};

class ScriptProgram {
public:
    // Thread confined. One independent VM per owner; bindings receive primitive values, no Lua state.
    ScriptProgram(std::string_view source, std::string name,
                  std::vector<ScriptHostFunction> host = {}, ScriptLimits limits = {},
                  ScriptCancellation cancellation = {}, ScriptLogIdentity identity = {});
    ~ScriptProgram();
    ScriptProgram(const ScriptProgram &) = delete;
    ScriptProgram &operator=(const ScriptProgram &) = delete;
    ScriptValue invoke(std::string_view entry, std::span<const ScriptValue> arguments = {}, ScriptCancellation cancellation = {});
    // Raw function checks only; no export is invoked. A failed check closes the context.
    void requireExports(std::span<const std::string> names);
    // Safe during a host callback; destruction must wait until invoke returns.
    void cancel();

private:
    friend class BehaviorInstance;
    friend class ContentSet;
    friend class Engine::EntryScript;
    struct SelectedChunk;
    struct Module {
        const std::string &id, &script, &source;
        std::span<const std::string> imports;
        SelectedChunk &chunk;
    };
    static std::shared_ptr<SelectedChunk> newSelectedChunk();
    ScriptProgram(std::string_view source, std::string name, std::vector<ScriptHostFunction> host,
                  ScriptLimits limits, ScriptCancellation cancellation, ScriptLogIdentity identity, SelectedChunk *chunk,
                  std::span<const Module> modules = {}, std::span<const std::string> imports = {});

    struct Impl;
    std::unique_ptr<Impl> _impl;
};

} // namespace HackerElite
