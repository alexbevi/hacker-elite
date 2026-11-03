// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace HackerElite {

// Request cancellation with store(true); do not reset the shared flag.
using ScriptCancellation = std::shared_ptr<const std::atomic_bool>;
using ScriptValue = std::variant<std::monostate, bool, std::int64_t, double, std::string>;
enum class ScriptKind { Nil, Boolean, Integer, Number, String };

struct ScriptHostFunction {
    std::string name;
    std::vector<ScriptKind> arguments;
    ScriptKind result;
    std::function<ScriptValue(std::span<const ScriptValue>)> call;
};

struct ScriptLimits {
    std::size_t heapBytes = 8 * 1024 * 1024;
    std::uint64_t instructions = 100000;
    unsigned hostCalls = 256;
};

class ScriptProgram {
public:
    // Thread confined. One independent VM per owner; bindings receive primitive values, no Lua state.
    ScriptProgram(std::string_view source, std::string name,
                  std::vector<ScriptHostFunction> host = {}, ScriptLimits limits = {},
                  ScriptCancellation cancellation = {});
    ~ScriptProgram();
    ScriptProgram(const ScriptProgram &) = delete;
    ScriptProgram &operator=(const ScriptProgram &) = delete;
    ScriptValue invoke(std::string_view entry, std::span<const ScriptValue> arguments = {}, ScriptCancellation cancellation = {});
    // Safe during a host callback; destruction must wait until invoke returns.
    void cancel();

private:
    struct Impl;
    std::unique_ptr<Impl> _impl;
};

} // namespace HackerElite
