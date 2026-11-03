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

inline const char *onboardingError(OnboardingError error) {
    switch (error) {
    case OnboardingError::None: return "none";
    case OnboardingError::InvalidName: return "invalid_name";
    case OnboardingError::Io: return "io_error";
    case OnboardingError::NotRegular: return "not_regular";
    case OnboardingError::UnsupportedFormat: return "unsupported_format";
    case OnboardingError::EncodedSizeLimit: return "encoded_size_limit";
    case OnboardingError::InvalidCompression: return "invalid_compression";
    case OnboardingError::InvalidSize: return "invalid_size";
    case OnboardingError::Checksum: return "checksum_mismatch";
    case OnboardingError::Version: return "unsupported_version";
    case OnboardingError::InvalidFields: return "invalid_fields";
    case OnboardingError::NameMismatch: return "name_mismatch";
    case OnboardingError::CompletionMismatch: return "completion_mismatch";
    }
    throw std::logic_error("Unknown onboarding error");
}
inline nlohmann::json onboardingOutput(const OnboardingReadResult &result, const OnboardingProfile &profile) {
    nlohmann::json output{{"profile", nullptr}, {"error", nullptr}};
    if (result.succeeded()) {
        output["profile"] = {{"format", "scummvm-uplink.onboarding.v1"},
            {"name", profileText(profile.registration.name)}, {"name_hex", profileHex(profile.registration.name)},
            {"stage", static_cast<unsigned>(profile.stage)},
            {"gateway", {{"index", profile.gateway.index}, {"defcon", profile.gateway.defcon}}}, {"gameplay_identity", nullptr}};
    } else {
        output["error"] = {{"code", onboardingError(result.error)},
            {"record", result.part == OnboardingPart::Profile ? "profile" : "completion"}, {"system", nullptr}};
        if (result.system) output["error"]["system"] = {{"category", result.system.category().name()}, {"value", result.system.value()}};
    }
    return output;
}

} // namespace HackerElite::Probe
