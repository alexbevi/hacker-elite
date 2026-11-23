// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/access_codes.h"
#include "game/session_state.h"
#include <array>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
void checkValue(std::string_view value, std::size_t limit = 127) {
    if (value.size() > limit || value.find('\0') != value.npos)
        throw std::invalid_argument("Access code exceeds its protocol bounds");
    try {
        (void)nlohmann::json(value).dump();
    } catch (const nlohmann::json::exception &) {
        throw std::invalid_argument("Access code requires UTF-8");
    }
}
} // namespace
std::optional<AccessCodeFields> parseAccessCode(std::string_view value) {
    if (value.size() > 255 || value.find('\0') != value.npos) return {};
    std::array<std::size_t, 4> quotes{};
    std::size_t count = 0;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] != '\'') continue;
        if (count == quotes.size()) return {};
        quotes[count++] = i;
    }
    if (count != 2 && count != 4) return {};
    const auto first = value.substr(quotes[0] + 1, quotes[1] - quotes[0] - 1);
    return AccessCodeFields{first, count == 2 ? first : value.substr(quotes[2] + 1, quotes[3] - quotes[2] - 1),
                            count == 4};
}
std::string userIdAccessCode(std::string_view name, std::string_view code) {
    // Validate each field too, so an embedded NUL cannot hide trailing input.
    checkValue(name);
    checkValue(code);
    auto value = "NAME:'" + std::string(name) + "', CODE:'" + std::string(code) + "'";
    checkValue(value);
    return value;
}
std::string passwordAccessCode(std::string_view code) {
    checkValue(code);
    auto value = "CODE:'" + std::string(code) + "'";
    checkValue(value);
    return value;
}
bool SessionState::rememberCode(SessionCode incoming) {
    if (!findHost(incoming.address)) throw std::invalid_argument("Access code requires a known host");
    return rememberAccessCode(codes,std::move(incoming));
}
bool rememberAccessCode(std::vector<SessionCode> &codes, SessionCode incoming) {
    if (codes.size() > 256) throw std::invalid_argument("Access code requires a bounded code bank");
    checkValue(incoming.value, 128);
    const auto parsed = parseAccessCode(incoming.value);
    auto replaced = codes.size();
    for (std::size_t i = 0; i < codes.size(); ++i) {
        const auto &current = codes[i];
        if (current.address != incoming.address || current.lanNode != incoming.lanNode) continue;
        if (current.value == incoming.value) return false;
        const auto previous = parseAccessCode(current.value);
        if (parsed && previous && parsed->key == previous->key) {
            replaced = i;
            break;
        }
    }
    checkValue(incoming.value);
    if (replaced == codes.size() && codes.size() == 256) throw std::runtime_error("Access code bank is full");
    auto candidate = codes;
    if (replaced != codes.size()) candidate.erase(candidate.begin() + static_cast<std::ptrdiff_t>(replaced));
    candidate.push_back(std::move(incoming));
    codes = std::move(candidate);
    return true;
}
} // namespace HackerElite
