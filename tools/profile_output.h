// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "profiles/profile_directory.h"
#include <nlohmann/json.hpp>
#include <string_view>
#include <utility>

namespace HackerElite::Probe {

inline std::string profileHex(std::string_view bytes) {
    constexpr char digits[] = "0123456789abcdef";
    std::string result; result.reserve(bytes.size() * 2);
    for (const unsigned char value : bytes) {
        result.push_back(digits[value >> 4]); result.push_back(digits[value & 15]);
    }
    return result;
}
inline nlohmann::json profileText(std::string_view bytes) {
    const nlohmann::json value = std::string(bytes);
    try {
        // JSON's strict encoder validates UTF-8 without guessing a legacy encoding.
        value.dump(-1, ' ', false, nlohmann::json::error_handler_t::strict);
        return value;
    } catch (const nlohmann::json::type_error &) { return nullptr; }
}
inline nlohmann::json profileOutput(const ProfileListing &listing) {
    auto entries = nlohmann::json::array();
    for (const auto &entry : listing.entries) {
        const auto encoded = entry.filename.u8string();
        const std::string filename(encoded.begin(), encoded.end());
        entries.push_back({{"name", profileText(entry.name)}, {"name_hex", profileHex(entry.name)},
                           {"filename", profileText(filename)}, {"filename_hex", profileHex(filename)}});
    }
    nlohmann::json output{{"entries", std::move(entries)}, {"error", nullptr}};
    if (listing.error) output["error"] = {{"category", listing.error.category().name()},
        {"value", listing.error.value()}, {"message", profileText(listing.error.message())}};
    return output;
}

} // namespace HackerElite::Probe
