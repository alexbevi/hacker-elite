// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_set.h"

#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

void run(const std::filesystem::path &root) {
    const std::vector<std::filesystem::path> selection{root / "owner", root / "french"};
    const auto active = HackerElite::CatalogSet::load(selection);
    const auto before = active.lookup("fr", "org.example.fixture:sample.greeting");
    require(before.provider == "org.example.french", "Expected synthetic translated fixture before mutation");
    bool failed = false;
    try {
        const auto candidate = HackerElite::ContentPack::load(root / "french");
        candidate.lookup("fr", "org.example.french:sample.greeting");
    } catch (const std::exception &) { failed = true; }
    require(failed, "Candidate lookup bypassed unresolved namespace dependencies");
    {
        std::ofstream broken(root / "french" / "locales" / "fr.json", std::ios::binary);
        broken << "broken";
        require(static_cast<bool>(broken), "Could not mutate synthetic contribution");
    }
    failed = false;
    try {
        const auto replacement = HackerElite::CatalogSet::load(selection);
        (void)replacement;
    } catch (const std::exception &) { failed = true; }
    require(failed, "Broken selection was accepted");
    for (const auto &pack : selection) std::filesystem::remove(pack / "manifest.json");
    require(active.lookup("fr", "org.example.fixture:sample.greeting").message.text == before.message.text,
            "Failed replacement or missing files changed active text");
    const auto retained = [&] {
        const auto copy = active;
        return copy.lookup("fr", "org.example.fixture:sample.greeting");
    }();
    require(retained.message.text == before.message.text && retained.provider == before.provider,
            "Result depended on a destroyed selection copy");
    require(active.lookup("de", "org.example.fixture:sample.greeting").provider == "org.example.fixture",
            "Translation provider changed owner-default fallback");
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 2) return 2;
        run(std::filesystem::path(argv[1]));
        std::cout << "Catalog selection lifecycle passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Catalog selection lifecycle: " << error.what() << '\n';
        return 1;
    }
}
