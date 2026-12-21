// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string>
#include <string_view>

namespace HackerElite {
// Strict Unicode scalar encoding. NUL and field-size policy belong to callers.
bool validUtf8(std::string_view text) noexcept;
// Preserve valid UTF-8 and interpret other resource text as Latin-1 bytes.
std::string legacyResourceText(std::string_view bytes);
} // namespace HackerElite
