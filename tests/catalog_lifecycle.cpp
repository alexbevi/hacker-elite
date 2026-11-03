// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_pack.h"

#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

void run(const std::filesystem::path &root) {
    const auto original = HackerElite::ContentPack::load(root);
    require(original.identity().id == "org.example.fixture", "Expected the synthetic fixture before mutation");
    const auto translated = original.lookup("fr", "org.example.fixture:sample.greeting");
    {
        std::ofstream broken(root / "locales" / "fr.json", std::ios::binary);
        broken << "broken";
        require(static_cast<bool>(broken), "Could not write fixture mutation");
    }
    bool failed = false;
    try {
        const auto replacement = HackerElite::ContentPack::load(root);
        (void)replacement;
    } catch (const std::exception &) {
        failed = true;
    }
    require(failed, "Partially invalid replacement was published");
    require(original.lookup("fr", "org.example.fixture:sample.greeting").text == translated.text,
            "Failed replacement or local edit changed the active snapshot");
    std::filesystem::remove(root / "manifest.json");
    std::filesystem::remove(root / "locales" / "en.json");
    std::filesystem::remove(root / "locales" / "fr.json");
    require(original.lookup("fr-ca", "org.example.fixture:sample.fallback").text == "Default text",
            "Lookup lazily read a removed file");
    const auto copied = original;
    require(copied.lookup("fr", "org.example.fixture:sample.greeting").text == translated.text,
            "Snapshot copy lost owned catalog data");
    auto ownedResult = [&] {
        const auto temporary = original;
        return temporary.lookup("fr", "org.example.fixture:sample.greeting");
    }();
    require(ownedResult.text == translated.text && ownedResult.context == translated.context,
            "Lookup result borrowed storage from its destroyed pack");
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 2)
            return 2;
        run(std::filesystem::path(argv[1]));
        std::cout << "Catalog lifecycle checks passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Catalog lifecycle: " << error.what() << '\n';
        return 1;
    }
}
