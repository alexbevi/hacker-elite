// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string_view>

namespace HackerElite {
// Strict Unicode scalar encoding. NUL and field-size policy belong to callers.
bool validUtf8(std::string_view text) noexcept;
} // namespace HackerElite
