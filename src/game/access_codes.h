// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {
struct SessionCode;
struct AccessCodeFields {
    // Views borrow the original protocol value. With two quotes, the key and
    // code are identical; UserID prefill separately chooses the name admin.
    std::string_view key, code;
    bool hasName;
};
std::optional<AccessCodeFields> parseAccessCode(std::string_view value);
// Native protocol bytes, without escaping. Oversized/invalid UTF-8 fails rather
// than reproducing native assertion/truncation or a partial UTF-8 string.
std::string userIdAccessCode(std::string_view name, std::string_view code);
std::string passwordAccessCode(std::string_view code);
// Storage shared by Player and NPC code owners. The caller validates host scope.
bool rememberAccessCode(std::vector<SessionCode> &codes, SessionCode incoming);
} // namespace HackerElite
