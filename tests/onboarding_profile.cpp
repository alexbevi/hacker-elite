// SPDX-License-Identifier: GPL-3.0-or-later

#include "profiles/onboarding_profile.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>
#include <barrier>
#include <array>
#include <vector>

namespace {
using namespace HackerElite;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
std::vector<std::uint8_t> read(const std::filesystem::path &path) {
    std::ifstream in(path, std::ios::binary); require(bool(in), "Could not read fixture");
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
void write(const std::filesystem::path &path, const std::vector<std::uint8_t> &bytes) {
    std::ofstream out(path, std::ios::binary); out.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size())); out.close();
    require(!out.fail(), "Could not write fixture");
}
void run(const std::filesystem::path &root) {
    const auto bytes = read(root / "selected.bin"), completed = read(root / "connected.bin");
    const OnboardingProfile sentinel{{"Before", "retained secret"}, {7, true}, OnboardingProfile::Stage::GatewayConnected};
    auto output = sentinel;
    auto result = decodeOnboarding(bytes, "AGENT", output);
    require(result.succeeded() && output.registration.name == "Agent" && output.registration.password == "private-secret"
        && output.gateway.index == 3 && !output.gateway.defcon && output.stage == OnboardingProfile::Stage::GatewaySelected,
        "Decoded registration/gateway/stage did not match the source record");
    result = decodeOnboarding(read(root / "legacy.bin"), "legacy\xff", output);
    require(result.succeeded() && output.registration.name == "legacy\xff" && output.registration.password == "secret\xff",
        "Legacy registration bytes were converted or rejected");
    auto corrupted = bytes; corrupted.back() ^= 1; output = sentinel;
    result = decodeOnboarding(corrupted, "Agent", output);
    require(result.error == OnboardingError::Checksum && output == sentinel, "Bad checksum partially assigned output");
    for (const auto &name : {std::string("Other"), std::string("A\0gent", 6)}) {
        output = sentinel; require(!decodeOnboarding(bytes, name, output).succeeded() && output == sentinel, "Rejected identity altered caller state");
    }
    const auto active = root / "active"; std::filesystem::create_directory(active);
    const OnboardingProfiles profiles(active);
    write(active / "Agent.usr", bytes); write(active / "Agent.tmp", corrupted); output = sentinel;
    result = profiles.load("Agent", output);
    require(result.part == OnboardingPart::Completion && result.error == OnboardingError::Checksum && output == sentinel,
        "Invalid companion published the primary record");
    write(active / "Agent.tmp", completed);
    require(profiles.load("Agent", output).succeeded() && output.stage == OnboardingProfile::Stage::GatewayConnected
        && output.registration.password == "private-secret", "Completion did not replace the matching selected stage");
    std::filesystem::remove(active / "Agent.tmp");
    require(profiles.load("Agent", output).succeeded() && output.stage == OnboardingProfile::Stage::GatewaySelected, "Reader cached a removed companion");
    std::filesystem::remove(active / "Agent.usr"); output = sentinel;
    require(!profiles.load("Agent", output).succeeded() && output == sentinel, "Missing profile returned cached/partial state");
    require(onboardingCompatibility(output, {}) == OnboardingCompatibility::LegacyImportRequired, "Legacy bytes acquired an inferred gameplay identity");
    const auto canonical = read(root / "identity.json"), hash = read(root / "identity.sha256");
    const OnboardingIdentity identity{{canonical.begin(), canonical.end()}, {hash.begin(), hash.end()},
        {{"org.example.flow:mission", 2}}, {{"org.example.flow", "1.0.0"}}};
    OnboardingProfile candidate{{"Agent", "s\xc3\xab" "cret"}, {4, false}, OnboardingProfile::Stage::GatewaySelected, identity};
    require(OnboardingProfiles(root / "absent").create(candidate).error == OnboardingWriteError::Io
        && !std::filesystem::exists(root / "absent"), "Writer inferred or created its directory");
    const auto rejected = [&](OnboardingProfile value, OnboardingWriteError error) {
        require(profiles.create(value).error == error && std::filesystem::is_empty(active), "Rejected checkpoint left files or returned the wrong error");
    };
    auto bad = candidate; bad.identity.reset(); rejected(bad, OnboardingWriteError::InvalidIdentity);
    bad = candidate; bad.identity->sha256[0] ^= 1; rejected(bad, OnboardingWriteError::InvalidIdentity);
    bad = candidate; bad.registration.password = "\xff"; rejected(bad, OnboardingWriteError::InvalidFields);
    bad = candidate; bad.registration.password = std::string("a\0b",3); rejected(bad, OnboardingWriteError::InvalidFields);
    bad = candidate; bad.registration.name = "NUL"; rejected(bad, OnboardingWriteError::InvalidFields);
    bad = candidate; bad.gateway.index = 8; rejected(bad, OnboardingWriteError::InvalidFields);
    bad = candidate; bad.stage = OnboardingProfile::Stage::GatewayConnected; rejected(bad, OnboardingWriteError::InvalidFields);
    for (const auto suffix : {".usr.backup", ".tmp", ".state0", ".state1"}) {
        const auto reserved = active / (std::string("AGENT") + suffix); std::filesystem::create_directory(reserved);
        require(profiles.create(candidate).error == OnboardingWriteError::Duplicate && std::filesystem::is_directory(reserved), "Writer missed a fresh reservation");
        std::filesystem::remove(reserved);
    }
    auto created = profiles.create(candidate);
    require(created.succeeded() && !created.cleanup && profiles.load("Agent", output).succeeded() && output == candidate,
        "Published standalone checkpoint did not round trip");
    const auto published = read(active / "Agent.usr"); candidate.gateway.index = 6;
#ifndef _WIN32
    require((std::filesystem::status(active / "Agent.usr").permissions()
        & (std::filesystem::perms::group_all | std::filesystem::perms::others_all)) == std::filesystem::perms::none,
        "Published credentials were accessible to other users");
#endif
    require(profiles.create(candidate).error == OnboardingWriteError::Duplicate && read(active / "Agent.usr") == published,
        "Repeated creation replaced a checkpoint");
    auto translations = identity; translations.releases["org.example.translation"] = "2.0.0";
    require(onboardingCompatibility(output, translations) == OnboardingCompatibility::Compatible, "Diagnostic releases changed compatibility");
    auto changed = identity; changed.canonical += " ";
    require(onboardingCompatibility(output, changed) == OnboardingCompatibility::GameplayMismatch, "Changed gameplay passed compatibility");
    changed = identity; changed.stateSchemas.begin()->second++;
    require(onboardingCompatibility(output, changed) == OnboardingCompatibility::GameplayMismatch, "Changed state schema passed compatibility");
    auto damaged = published; damaged.back() ^= 1; output = sentinel;
    require(decodeOnboarding(damaged, "Agent", output).error == OnboardingError::Checksum && output == sentinel,
        "Damaged standalone checkpoint partially assigned state");
    // One exact filename has one winner. Portable case-folded reservations
    // still require a quiescent directory.
    std::array<OnboardingWriteResult,2> results; std::barrier gate(2);
    const auto publish = [&](unsigned i) {
        auto racing = candidate; racing.registration.name = "Race"; racing.gateway.index = i;
        gate.arrive_and_wait(); results[i] = profiles.create(racing);
    };
    std::thread one(publish,0), two(publish,1); one.join(); two.join();
    require(results[0].succeeded() != results[1].succeeded(), "Competing writes did not have exactly one winner");
    const auto winner = results[0].succeeded() ? 0u : 1u;
    require(profiles.load("Race", output).succeeded() && output.gateway.index == winner, "Competing writer changed the published winner");
    candidate.registration.name = "\xc3\x89lodie";
    require(profiles.create(candidate).succeeded() && profiles.load(candidate.registration.name, output).succeeded()
        && output == candidate, "UTF-8 credentials or filename did not round trip");
    unsigned count = 0; for (const auto &entry : std::filesystem::directory_iterator(active)) {
        require(entry.is_regular_file() && entry.path().extension() == ".usr", "Writer retained staging data"); ++count;
    }
    require(count == 3, "Unexpected checkpoint files");
    std::cout << "Owned onboarding decoding, companion validation and failure preservation passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try { if (argc != 2) return 2; run(std::filesystem::path(argv[1])); return 0; }
    catch (const std::exception &error) { std::cerr << "Onboarding contract: " << error.what() << '\n'; return 1; }
}
