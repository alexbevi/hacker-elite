// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <system_error>

namespace HackerElite {

struct AgentRegistration {
    // UTF-8 for standalone records; legacy reads retain their original bytes.
    std::string name, password;
    bool operator==(const AgentRegistration &) const = default;
};
struct GatewaySelection {
    unsigned index = 0;
    bool defcon = true;
    bool operator==(const GatewaySelection &) const = default;
};
struct OnboardingIdentity {
    std::string canonical, sha256;
    std::map<std::string, std::uint32_t, std::less<>> stateSchemas;
    // Diagnostic releases include catalog packs; compatibility uses canonical.
    std::map<std::string, std::string, std::less<>> releases;
    bool operator==(const OnboardingIdentity &) const = default;
};
struct OnboardingProfile {
    enum class Stage { GatewaySelected = 1, GatewayConnected = 2 };
    AgentRegistration registration;
    GatewaySelection gateway;
    Stage stage = Stage::GatewaySelected;
    std::optional<OnboardingIdentity> identity{};
    bool operator==(const OnboardingProfile &) const = default;
};
enum class OnboardingCompatibility { Compatible, LegacyImportRequired, GameplayMismatch };
// Call only after decoding/validating the record. This does not restore VM state.
OnboardingCompatibility onboardingCompatibility(const OnboardingProfile &profile, const OnboardingIdentity &active);

enum class OnboardingWriteError { None, InvalidFields, InvalidIdentity, Duplicate, Io, ReadFailed, Mismatch };
struct OnboardingWriteResult {
    OnboardingWriteError error = OnboardingWriteError::None;
    std::error_code system, cleanup;
    bool succeeded() const { return error == OnboardingWriteError::None; }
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

// Reads standalone HEONBD01 or source-owned UPLKONBD v1 (raw/gzip/zlib).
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
    // Publishes a complete standalone selected checkpoint without replacing an
    // existing .usr. Rechecks name reservations; requires a quiescent namespace.
    // A cleanup error after publication does not undo a successful save.
    OnboardingWriteResult create(const OnboardingProfile &profile) const;
    // Fresh validated matching standalone record only. Publish a stage-2 .tmp
    // without replacing .usr or an existing companion. Matching completion is
    // idempotent; compatibility ignores diagnostic releases. No live mutation.
    OnboardingWriteResult complete(const OnboardingProfile &expected) const;

private:
    std::filesystem::path _activeDirectory;
};

} // namespace HackerElite
