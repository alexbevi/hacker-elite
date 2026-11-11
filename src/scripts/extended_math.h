// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "math/extended_float.h"
#include "scripts/program.h"

namespace HackerElite {
// Scratch numeric values for one exported invocation. Bindings borrow this owner.
class ScriptExtendedMath {
public:
    static constexpr std::size_t maxValues = 16384;
    ScriptExtendedMath() = default;
    ScriptExtendedMath(const ScriptExtendedMath &) = delete;
    ScriptExtendedMath &operator=(const ScriptExtendedMath &) = delete;
    std::vector<ScriptHostFunction> bindings();
    // Supplied only to contexts whose contract includes binary32 stores.
    ScriptHostFunction binary32StoreBinding();
    void begin();
    void end() noexcept;

private:
    std::int64_t keep(ExtendedFloat value);
    ExtendedFloat get(std::int64_t handle) const;
    std::vector<ExtendedFloat> _values;
    std::int64_t _first = 1, _next = 1;
    bool _active = false;
};
} // namespace HackerElite
