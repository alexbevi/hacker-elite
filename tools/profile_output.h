// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "profiles/profile_directory.h"
#include "profiles/onboarding_profile.h"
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

inline nlohmann::json onboardingOutput(const OnboardingReadResult &result, const OnboardingProfile &profile) {
    nlohmann::json output{{"profile", nullptr}, {"error", nullptr}};
    if (result.succeeded()) {
        output["profile"] = {{"format", profile.identity ? "hacker-elite.onboarding.v1" : "scummvm-uplink.onboarding.v1"},
            {"name", profileText(profile.registration.name)}, {"name_hex", profileHex(profile.registration.name)},
            {"stage", static_cast<unsigned>(profile.stage)},
            {"gateway", {{"index", profile.gateway.index}, {"defcon", profile.gateway.defcon}}}, {"gameplay_identity", nullptr}};
        if (profile.identity) output["profile"]["gameplay_identity"] = {{"sha256", profile.identity->sha256},
            {"selection", nlohmann::json::parse(profile.identity->canonical)}, {"state_schemas", profile.identity->stateSchemas}, {"releases", profile.identity->releases}};
    } else {
        output["error"] = {{"code", onboardingErrorCode(result.error)},
            {"record", result.part == OnboardingPart::Profile ? "profile" : "completion"}, {"system", nullptr}};
        if (result.system) output["error"]["system"] = {{"category", result.system.category().name()}, {"value", result.system.value()}};
    }
    return output;
}

} // namespace HackerElite::Probe
