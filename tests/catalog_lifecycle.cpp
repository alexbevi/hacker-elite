// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_set.h"

#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

bool supportsFeature(std::string_view feature) {
    return feature == "fixture-catalog-v1" || feature == "fixture-base-v1";
}

void validatePrerequisites(const std::set<std::string> &features, const std::string &context) {
    if (features.contains("fixture-catalog-v1") && !features.contains("fixture-base-v1"))
        throw std::runtime_error(context + ": fixture-catalog-v1 requires fixture-base-v1");
}

void run(const std::filesystem::path &root) {
    constexpr HackerElite::ManifestFeatureContract contract{supportsFeature, validatePrerequisites};
    const auto original = HackerElite::ContentPack::load(root, contract);
    const auto catalogs = HackerElite::CatalogSet::load({root}, contract);
    require(original.identity().id == "org.example.fixture", "Expected the synthetic fixture before mutation");
    const auto translated = original.lookup("fr", "org.example.fixture:sample.greeting");
    require(catalogs.lookup("fr", "org.example.fixture:sample.greeting").message.text == translated.text,
            "Catalog selection did not use the supplied feature contract");
    {
        std::ofstream broken(root / "locales" / "fr.json", std::ios::binary);
        broken << "broken";
        require(static_cast<bool>(broken), "Could not write fixture mutation");
    }
    bool failed = false;
    try {
        const auto replacement = HackerElite::ContentPack::load(root, contract);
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
    require(ownedResult.text == translated.text && ownedResult.locale == translated.locale,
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
