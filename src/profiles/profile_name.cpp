// SPDX-License-Identifier: GPL-3.0-or-later

#include "profiles/profile_name.h"

#include <string>

namespace HackerElite::ProfileDetail {

bool flatName(std::string_view name) {
    if (name.empty()) return false;
    for (const unsigned char c : name)
        if (c < 32 || std::string_view("<>:\"/\\|?*").find(static_cast<char>(c)) != std::string_view::npos) return false;
    auto stem = std::string(name.substr(0, name.find('.')));
    while (!stem.empty() && stem.back() == ' ') stem.pop_back();
    for (auto &c : stem) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL") return false;
    if (stem.starts_with("COM") || stem.starts_with("LPT")) {
        const auto digit = std::string_view(stem).substr(3);
        if ((digit.size() == 1 && digit[0] >= '1' && digit[0] <= '9')
            || digit == "\xc2\xb9" || digit == "\xc2\xb2" || digit == "\xc2\xb3") return false;
    }
    return true;
}

} // namespace HackerElite::ProfileDetail
