// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "scripts/program.h"

namespace HackerElite::ViewArguments {
inline const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }

inline int number(const ScriptValue &value, int minimum, int maximum) {
    const auto n = std::get<std::int64_t>(value);
    if (n < minimum || n > maximum) throw std::runtime_error("View value outside supported range");
    return static_cast<int>(n);
}

} // namespace HackerElite::ViewArguments
