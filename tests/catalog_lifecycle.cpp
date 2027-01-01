// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_set.h"

#include <nlohmann/json.hpp>

#include <array>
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

void checkGameplayIdentity(const std::filesystem::path &owner, const std::filesystem::path &addon,
                           const HackerElite::PackLoadContract &contract) {
    const auto pack = HackerElite::ContentPack::load(owner, contract);
    require(pack.identity().id == "org.hackerelite.base" && pack.gameplay().has_value(),
            "The independent reader imposed the game's reserved ID");
    const auto record = nlohmann::json::parse(pack.gameplay()->canonical);
    require(record.at("kind").get<std::string>() == contract.packRecordKind &&
                record.at("runtime_contract").get<std::string>() == contract.runtimeContract &&
                record.at("workflows").at("example") == "sample.flow",
            "The pack record lost the caller's identity or registration");

    const auto selection = HackerElite::ContentSet::load({addon, owner}, contract);
    const auto resolved = nlohmann::json::parse(selection.canonical());
    require(resolved.at("kind").get<std::string>() == contract.selectionRecordKind &&
                resolved.at("runtime_contract").get<std::string>() == contract.runtimeContract &&
                resolved.at("packs").at("org.example.flow").at("dependencies") ==
                    nlohmann::json::array({"org.hackerelite.base"}),
            "The selection did not publish the caller's identity and dependency");
    using RegistrationMap = std::map<std::string, std::string, std::less<>>;
    const RegistrationMap expected{{"org.example.flow:example", "org.example.flow:sample.flow"},
                                   {"org.hackerelite.base:example", "org.hackerelite.base:sample.flow"}};
    const auto &registered = selection.registeredBehaviors();
    require(registered == expected, "The caller's registrations did not resolve by owner");
    auto rule = selection.activate(registered.at("org.hackerelite.base:example"));
    const std::array<HackerElite::ScriptValue, 1> args{std::int64_t{37}};
    require(std::get<std::int64_t>(rule->invoke("start", args)) == 42,
            "The independently selected replacement did not run");
}

void run(const std::filesystem::path &root, const std::filesystem::path &owner, const std::filesystem::path &addon) {
    constexpr HackerElite::PackLoadContract contract{
        supportsFeature,
        "fixture.lua.1", "fixture.pack-gameplay.v1", "fixture.gameplay-selection.v1", std::nullopt,
        HackerElite::PackLoadContract::FeaturePrerequisites{
            "org.hackerelite.base", R"({"fixture-catalog-v1":["fixture-base-v1"]})",
        },
        HackerElite::PackLoadContract::BehaviorRegistrationSchema{"workflows", "fixture-workflows-v1", "workflow"},
    };
    const auto original = HackerElite::ContentPack::load(root, contract);
    const auto catalogs = HackerElite::CatalogSet::load({root}, contract);
    require(original.identity().id == "org.example.fixture", "Expected the synthetic fixture before mutation");
    const auto translated = original.lookup("fr", "org.example.fixture:sample.greeting");
    require(catalogs.lookup("fr", "org.example.fixture:sample.greeting").message.text == translated.text,
            "Catalog selection did not use the supplied feature contract");
    checkGameplayIdentity(owner, addon, contract);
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
        if (argc != 4)
            return 2;
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]), std::filesystem::path(argv[3]));
        std::cout << "Catalog lifecycle checks passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Catalog lifecycle: " << error.what() << '\n';
        return 1;
    }
}
