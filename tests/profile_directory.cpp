// SPDX-License-Identifier: GPL-3.0-or-later

#include "profiles/profile_directory.h"
#include "profile_output.h"

#include <fstream>
#include <iostream>

namespace {
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void run(const std::filesystem::path &root) {
    using namespace HackerElite;
    const ProfileDirectory profiles(root);
    auto listing = profiles.list();
    require(!listing.error && listing.entries.empty(), "New active directory is not empty");
    const auto file = root / "first.usr.backup";
    { std::ofstream output(file, std::ios::binary); output.write("opaque\0profile", 14); require(bool(output), "Could not create fixture"); }
    listing = profiles.list();
    require(!listing.error && listing.entries.size() == 1 && listing.entries[0].name == "first"
            && listing.entries[0].filename == "first.usr.backup", "Fresh scan did not retain native first-marker matching");
    std::filesystem::remove(file);
    const auto empty = profiles.list();
    require(!empty.error && empty.entries.empty(), "Directory service cached a removed profile");
    require(listing.entries[0].name == "first" && listing.entries[0].filename == "first.usr.backup", "Result borrowed filesystem entry storage");
    std::filesystem::remove(root);
    const auto missing = profiles.list();
    require(bool(missing.error) && missing.entries.empty(), "Open failure was indistinguishable from an empty active directory");
    std::filesystem::create_directory(root);
    { std::ofstream output(root / ".usr"); require(bool(output), "Could not create empty-name fixture"); }
    const auto recovered = profiles.list();
    require(!recovered.error && recovered.entries.size() == 1 && recovered.entries[0].name.empty(), "Later scan retained an old error or rejected a native empty name");
    const ProfileListing legacy{{{std::filesystem::path("legacy.usr"), std::string("legacy\xff")}}, {}};
    const auto encoded = nlohmann::json::parse(Probe::profileOutput(legacy).dump());
    require(encoded["entries"][0]["name"].is_null() && encoded["entries"][0]["name_hex"] == "6c6567616379ff",
            "Invalid UTF-8 lost bytes or became lossy display text");
    std::cout << "Fresh read-only discovery, owned results and failure recovery passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 2) return 2;
        run(std::filesystem::path(argv[1])); return 0;
    } catch (const std::exception &failure) { std::cerr << "Profile directory: " << failure.what() << '\n'; return 1; }
}
