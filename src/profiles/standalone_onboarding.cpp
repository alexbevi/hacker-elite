// SPDX-License-Identifier: GPL-3.0-or-later

#include "profiles/onboarding_detail.h"
#include "profiles/onboarding_identity.h"
#include "profiles/profile_directory.h"
#include "profiles/profile_name.h"
#include "content/json_detail.h"
#include "content/sha256.h"

#include <miniz.h>
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <fstream>
#include <random>
#include <vector>

namespace HackerElite {
namespace {
namespace fs = std::filesystem;
using Json = nlohmann::json;
bool fields(const Json &value, std::initializer_list<const char *> names) {
    return value.is_object() && value.size() == names.size()
        && std::all_of(names.begin(), names.end(), [&](auto key) { return value.contains(key); });
}
bool validRegistration(const AgentRegistration &value) {
    return ProfileDetail::flatName(value.name) && value.name.size() <= 63 && value.name.back() != ' '
        && value.name.find_first_of(".,") == value.name.npos && !value.password.empty()
        && value.password.size() <= 32 && value.password.find('\0') == value.password.npos;
}
Json parse(std::string_view text) {
    return ContentDetail::parseJson({reinterpret_cast<const std::uint8_t *>(text.data()), text.size()}, "Onboarding record");
}
bool validIdentity(const OnboardingIdentity &identity) {
    if (identity.canonical.size() > 192 * 1024 || ContentDetail::sha256(identity.canonical) != identity.sha256) return false;
    const auto selection = parse(identity.canonical);
    if (!fields(selection, {"kind", "runtime_contract", "packs", "providers"})
        || selection.at("kind") != "hacker-elite.gameplay-selection.v1"
        || !selection.at("runtime_contract").is_string() || selection.at("runtime_contract").get_ref<const std::string &>().empty()
        || !selection.at("packs").is_object() || !selection.at("providers").is_object()
        || selection.dump() != identity.canonical) return false;
    // The saved record is compared with a resolved ContentSet, never used to
    // discover packs or execute code. Per-pack digests also cover state schemas.
    for (const auto &[id, release] : identity.releases) if (id.empty() || release.empty()) return false;
    for (const auto &[id, schema] : identity.stateSchemas) if (id.empty() || !schema) return false;
    Json(identity.releases).dump();
    Json(identity.stateSchemas).dump();
    return true;
}
std::uint32_t little32(const std::uint8_t *p) {
    return std::uint32_t{p[0]} | (std::uint32_t{p[1]} << 8) | (std::uint32_t{p[2]} << 16) | (std::uint32_t{p[3]} << 24);
}
std::vector<std::uint8_t> encode(const OnboardingProfile &profile) {
    const auto &identity = *profile.identity;
    const Json body{{"version", 1}, {"encoding", "UTF-8"},
        {"registration", {{"name", profile.registration.name}, {"password", profile.registration.password}}},
        {"gateway", {{"index", profile.gateway.index}, {"defcon", profile.gateway.defcon}}},
        {"stage", static_cast<unsigned>(profile.stage)}, {"gameplay", parse(identity.canonical)},
        {"gameplay_sha256", identity.sha256}, {"state_schemas", identity.stateSchemas}, {"releases", identity.releases}};
    const auto text = body.dump();
    std::vector<std::uint8_t> bytes(ProfileDetail::standaloneMagic.begin(), ProfileDetail::standaloneMagic.end());
    bytes.insert(bytes.end(), text.begin(), text.end());
    const auto crc = static_cast<std::uint32_t>(mz_crc32(MZ_CRC32_INIT, bytes.data(), bytes.size()));
    for (unsigned shift = 0; shift < 32; shift += 8) bytes.push_back(static_cast<std::uint8_t>(crc >> shift));
    return bytes;
}
bool sameName(std::string_view a, std::string_view b) {
    const auto fold = [](unsigned char c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c; };
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [&](auto x, auto y) { return fold(x) == fold(y); });
}
std::error_code ioError() {
    return errno ? std::error_code(errno, std::generic_category()) : std::make_error_code(std::errc::io_error);
}
// Only this newly created staging directory is removed. A published profile
// remains valid even if temporary-directory cleanup later fails.
struct Staging {
    fs::path directory;
    Staging() = default;
    Staging(const Staging &) = delete;
    Staging &operator=(const Staging &) = delete;
    std::error_code clear() {
        std::error_code error;
        if (!directory.empty()) fs::remove_all(directory, error);
        if (!error) directory.clear();
        return error;
    }
    ~Staging() { clear(); }
};
OnboardingWriteResult publish(const fs::path &root, std::string_view filename, std::span<const std::uint8_t> bytes) {
    Staging staging;
    const auto fail = [&](OnboardingWriteError error, std::error_code system = {}) {
        return OnboardingWriteResult{error, system, staging.clear()};
    };
    try {
        std::error_code error;
        std::random_device entropy;
        static std::atomic_uint sequence{0};
        for (unsigned attempt = 0; attempt < 32 && staging.directory.empty(); ++attempt) {
            const auto candidate = root / (".he-onboarding-" + std::to_string(entropy()) + "-" + std::to_string(sequence.fetch_add(1)));
            if (fs::create_directory(candidate, error)) staging.directory = candidate;
            else if (error) return fail(OnboardingWriteError::Io, error);
        }
        if (staging.directory.empty()) return fail(OnboardingWriteError::Io, std::make_error_code(std::errc::file_exists));
        fs::permissions(staging.directory, fs::perms::owner_all, fs::perm_options::replace, error);
        if (error) return fail(OnboardingWriteError::Io, error);
        const auto temporary = staging.directory / "profile";
        errno = 0; std::ofstream output(temporary, std::ios::binary);
        if (!output) return fail(OnboardingWriteError::Io, ioError());
        errno = 0; output.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size())); output.flush();
        const auto written = !output.fail(); const auto writeError = written ? std::error_code{} : ioError();
        errno = 0; output.close();
        if (!written || output.fail()) return fail(OnboardingWriteError::Io, written ? ioError() : writeError);
        fs::permissions(temporary, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::replace, error);
        if (error) return fail(OnboardingWriteError::Io, error);
        // Linking a closed file publishes all bytes at once and fails if the
        // destination exists. rename() would replace it on POSIX.
        fs::create_hard_link(temporary, root / fs::path(std::u8string(filename.begin(), filename.end())), error);
        if (error) return fail(error == std::errc::file_exists ? OnboardingWriteError::Duplicate : OnboardingWriteError::Io, error);
        return {OnboardingWriteError::None, {}, staging.clear()};
    } catch (const fs::filesystem_error &error) { return fail(OnboardingWriteError::Io, error.code()); }
    catch (const std::runtime_error &) { return fail(OnboardingWriteError::Io); }
}

}

namespace ProfileDetail {
std::vector<std::uint8_t> encodeStandalone(const OnboardingProfile &profile) {
    if (!validStandaloneOnboarding(profile)) throw std::runtime_error("Invalid standalone profile");
    auto bytes = encode(profile);
    if (bytes.size() > maxStandaloneSize) throw std::runtime_error("Standalone profile exceeds size limit");
    return bytes;
}
bool standaloneRecord(std::span<const std::uint8_t> bytes) {
    return bytes.size() >= standaloneMagic.size() && std::equal(standaloneMagic.begin(), standaloneMagic.end(), bytes.begin());
}
OnboardingReadResult decodeStandalone(std::span<const std::uint8_t> bytes, std::string_view name, OnboardingProfile &output) {
    const auto fail = [](OnboardingError error) { return OnboardingReadResult{error, OnboardingPart::Profile, {}}; };
    if (bytes.size() > maxStandaloneSize) return fail(OnboardingError::EncodedSizeLimit);
    if (bytes.size() < 14) return fail(OnboardingError::InvalidSize);
    if (little32(bytes.data() + bytes.size() - 4) != static_cast<std::uint32_t>(mz_crc32(MZ_CRC32_INIT, bytes.data(), bytes.size() - 4)))
        return fail(OnboardingError::Checksum);
    try {
        const auto body = ContentDetail::parseJson(bytes.subspan(8, bytes.size() - 12), "Onboarding record");
        if (!fields(body, {"version", "encoding", "registration", "gateway", "stage", "gameplay", "gameplay_sha256", "state_schemas", "releases"}))
            return fail(OnboardingError::InvalidFields);
        if (!body.at("version").is_number_unsigned() || body.at("version") != 1) return fail(OnboardingError::Version);
        if (body.at("encoding") != "UTF-8" || !fields(body.at("registration"), {"name", "password"})
            || !fields(body.at("gateway"), {"index", "defcon"}) || !body.at("gateway").at("index").is_number_unsigned()
            || body.at("gateway").at("index") >= 8 || !body.at("gateway").at("defcon").is_boolean()
            || !body.at("stage").is_number_unsigned() || (body.at("stage") != 1 && body.at("stage") != 2)
            || !body.at("state_schemas").is_object()) return fail(OnboardingError::InvalidFields);
        for (const auto &[id, schema] : body.at("state_schemas").items())
            if (!schema.is_number_unsigned() || schema == 0 || schema > UINT32_MAX) return fail(OnboardingError::InvalidFields);
        OnboardingProfile loaded{{body.at("registration").at("name").get<std::string>(), body.at("registration").at("password").get<std::string>()},
            {body.at("gateway").at("index").get<unsigned>(), body.at("gateway").at("defcon").get<bool>()},
            static_cast<OnboardingProfile::Stage>(body.at("stage").get<unsigned>()),
            OnboardingIdentity{body.at("gameplay").dump(), body.at("gameplay_sha256").get<std::string>(),
                body.at("state_schemas").get<std::map<std::string, std::uint32_t, std::less<>>>(),
                body.at("releases").get<std::map<std::string, std::string, std::less<>>>()}};
        if (!validRegistration(loaded.registration) || !validIdentity(*loaded.identity)) return fail(OnboardingError::InvalidFields);
        if (!sameName(loaded.registration.name, name)) return fail(OnboardingError::NameMismatch);
        output = std::move(loaded); return {};
    } catch (const std::runtime_error &) { return fail(OnboardingError::InvalidFields); }
    catch (const Json::exception &) { return fail(OnboardingError::InvalidFields); }
}
}

bool validStandaloneOnboarding(const OnboardingProfile &profile) {
    try {
        if (!validRegistration(profile.registration) || profile.gateway.index >= 8 || !profile.identity
            || !validIdentity(*profile.identity) || (profile.stage != OnboardingProfile::Stage::GatewaySelected
                && profile.stage != OnboardingProfile::Stage::GatewayConnected)) return false;
        Json::array({profile.registration.name, profile.registration.password}).dump();
        return true;
    } catch (const std::exception &) { return false; }
}

OnboardingCompatibility onboardingCompatibility(const OnboardingProfile &profile, const OnboardingIdentity &active) {
    if (!profile.identity) return OnboardingCompatibility::LegacyImportRequired;
    return profile.identity->canonical == active.canonical && profile.identity->sha256 == active.sha256
        && profile.identity->stateSchemas == active.stateSchemas ? OnboardingCompatibility::Compatible : OnboardingCompatibility::GameplayMismatch;
}

OnboardingWriteResult OnboardingProfiles::create(const OnboardingProfile &profile) const {
    if (!validRegistration(profile.registration) || profile.gateway.index >= 8 || profile.stage != OnboardingProfile::Stage::GatewaySelected)
        return {OnboardingWriteError::InvalidFields, {}, {}};
    std::vector<std::uint8_t> bytes;
    try {
        if (!profile.identity || !validIdentity(*profile.identity)) return {OnboardingWriteError::InvalidIdentity, {}, {}};
        bytes = encode(profile);
    } catch (const Json::exception &) { return {OnboardingWriteError::InvalidFields, {}, {}}; }
    catch (const std::runtime_error &) { return {OnboardingWriteError::InvalidIdentity, {}, {}}; }
    if (bytes.size() > ProfileDetail::maxStandaloneSize) return {OnboardingWriteError::InvalidIdentity, {}, {}};
    try {
        std::error_code error; const auto root = fs::canonical(_activeDirectory, error);
        if (error) return {OnboardingWriteError::Io, error, {}};
        const auto status = ProfileDirectory(root).checkNewAgent(profile.registration.name);
        if (status != NewAgentStatus::Available) return {status == NewAgentStatus::Duplicate ? OnboardingWriteError::Duplicate : OnboardingWriteError::Io, {}, {}};
        return publish(root, profile.registration.name + ".usr", bytes);
    } catch (const fs::filesystem_error &error) { return {OnboardingWriteError::Io, error.code(), {}}; }
}

OnboardingWriteResult OnboardingProfiles::complete(const OnboardingProfile &expected) const {
    if (!validRegistration(expected.registration) || expected.gateway.index >= 8
        || (expected.stage != OnboardingProfile::Stage::GatewaySelected && expected.stage != OnboardingProfile::Stage::GatewayConnected))
        return {OnboardingWriteError::InvalidFields, {}, {}};
    try {
        if (!expected.identity || !validIdentity(*expected.identity)) return {OnboardingWriteError::InvalidIdentity, {}, {}};
        Json({expected.registration.name, expected.registration.password}).dump();
        std::error_code error; const auto root = fs::canonical(_activeDirectory, error);
        if (error) return {OnboardingWriteError::Io, error, {}};
        const OnboardingProfiles saved(root);
        const auto matches = [&](const OnboardingProfile &current) {
            return current.registration == expected.registration && current.gateway == expected.gateway
                && onboardingCompatibility(current, *expected.identity) == OnboardingCompatibility::Compatible;
        };
        OnboardingProfile current; const auto read = saved.load(expected.registration.name, current);
        if (!read.succeeded()) return {OnboardingWriteError::ReadFailed, read.system, {}};
        if (!matches(current)) return {OnboardingWriteError::Mismatch, {}, {}};
        if (current.stage == OnboardingProfile::Stage::GatewayConnected) return {};
        current.stage = OnboardingProfile::Stage::GatewayConnected;
        const auto bytes = encode(current);
        if (bytes.size() > ProfileDetail::maxStandaloneSize) return {OnboardingWriteError::InvalidIdentity, {}, {}};
        auto result = publish(root, expected.registration.name + ".tmp", bytes);
        // A concurrent matching publisher is also an idempotent completion.
        if (result.error == OnboardingWriteError::Duplicate) {
            OnboardingProfile winner;
            if (saved.load(expected.registration.name, winner).succeeded() && matches(winner)
                && winner.stage == OnboardingProfile::Stage::GatewayConnected) { result.error = OnboardingWriteError::None; result.system.clear(); }
        }
        return result;
    } catch (const fs::filesystem_error &error) { return {OnboardingWriteError::Io, error.code(), {}}; }
    catch (const Json::exception &) { return {OnboardingWriteError::InvalidFields, {}, {}}; }
    catch (const std::runtime_error &) { return {OnboardingWriteError::InvalidIdentity, {}, {}}; }
}
} // namespace HackerElite
