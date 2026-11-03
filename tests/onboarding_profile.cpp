// SPDX-License-Identifier: GPL-3.0-or-later

#include "profiles/onboarding_profile.h"

#include <fstream>
#include <iostream>
#include <iterator>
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
