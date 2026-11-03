// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <system_error>

namespace HackerElite {

struct AgentRegistration {
    // Legacy record bytes. UI conversion/validation is a separate boundary.
    std::string name, password;
    bool operator==(const AgentRegistration &) const = default;
};
struct GatewaySelection {
    unsigned index = 0;
    bool defcon = true;
    bool operator==(const GatewaySelection &) const = default;
};
struct OnboardingProfile {
    enum class Stage { GatewaySelected = 1, GatewayConnected = 2 };
    AgentRegistration registration;
    GatewaySelection gateway;
    Stage stage = Stage::GatewaySelected;
    bool operator==(const OnboardingProfile &) const = default;
};

enum class OnboardingError {
    None, InvalidName, Io, NotRegular, UnsupportedFormat, EncodedSizeLimit,
    InvalidCompression, InvalidSize, Checksum, Version, InvalidFields, NameMismatch, CompletionMismatch
};
enum class OnboardingPart { Profile, Completion };
// Stable machine-readable code shared by probes and selected load feedback.
const char *onboardingErrorCode(OnboardingError error);
struct OnboardingReadResult {
    OnboardingError error = OnboardingError::None;
    OnboardingPart part = OnboardingPart::Profile;
    std::error_code system;
    bool succeeded() const { return error == OnboardingError::None; }
};

// Reads the source engine's UPLKONBD v1 payload, raw or one gzip/zlib stream.
// No native-world-save or gameplay-provider compatibility is implied.
// Failed decoding preserves output. Password bytes must not be logged.
OnboardingReadResult decodeOnboarding(std::span<const std::uint8_t> bytes,
                                     std::string_view expectedName, OnboardingProfile &output);

class OnboardingProfiles {
public:
    // Captures an absolute explicit directory; does not create it or inspect HOME.
    explicit OnboardingProfiles(std::filesystem::path activeDirectory);
    // Fresh read-only .usr plus optional matching stage-2 .tmp, with no filename
    // namespace conversion. Failure preserves output; file entries must be regular.
    OnboardingReadResult load(std::string_view name, OnboardingProfile &output) const;

private:
    std::filesystem::path _activeDirectory;
};

} // namespace HackerElite
