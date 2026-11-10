// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/catalog_login_options.h"
#include "resources/detail.h"

namespace HackerElite {
namespace {

std::filesystem::path path(std::string_view value) { return std::filesystem::path(std::u8string(value.begin(), value.end())); }

} // namespace

std::unique_ptr<CatalogLoginData> loadCatalogLogin(int argc, char *const argv[], int first, bool live) {
    std::string locale = "en";
    bool localized = false, localeSet = false, defconMap = true, mapSet = false;
    std::optional<ProfileDirectory> profiles;
    std::optional<Preferences> preferences;
    bool startupLogin = false, runTutorial = false;
    std::optional<std::filesystem::path> active, retired;
    std::vector<std::filesystem::path> packs{path(argv[first + 4])}, fontFiles;
    for (int i = first + 5; i < argc;) {
        const std::string_view option(argv[i++]);
        if (option == "--localized") { localized = true; continue; }
        if (option == "--run-tutorial") {
            if (!live || runTutorial) throw std::invalid_argument("Live login accepts one --run-tutorial");
            runTutorial = true; continue;
        }
        if (i == argc) throw std::invalid_argument("Login preview option needs a value");
        if (option == "--locale") {
            if (localeSet) throw std::invalid_argument("Login preview accepts one --locale");
            locale = argv[i++]; localeSet = true;
        } else if (option == "--world-map") {
            if (!live || mapSet) throw std::invalid_argument("Live login accepts one --world-map");
            const std::string_view variant(argv[i++]);
            if (variant!="defcon" && variant!="original") throw std::invalid_argument("World map must be defcon or original");
            defconMap=variant=="defcon"; mapSet=true;
        } else if (option == "--preferences") {
            if (!live || preferences) throw std::invalid_argument("Live login accepts one --preferences directory");
            preferences.emplace(path(argv[i++]));
        } else if (option == "--startup") {
            if (!live || startupLogin || std::string_view(argv[i++]) != "login")
                throw std::invalid_argument("Live login accepts one --startup login override");
            startupLogin = true;
        } else if (option == "--profiles") {
            if (!live || profiles) throw std::invalid_argument("Live login accepts one --profiles directory");
            active = std::filesystem::absolute(path(argv[i++]));
            profiles.emplace(*active);
        } else if (option == "--retired-profiles") {
            if (!live || retired) throw std::invalid_argument("Live login accepts one --retired-profiles directory");
            retired = std::filesystem::absolute(path(argv[i++]));
        } else if (option == "--pack") {
            if (packs.size() == 128) throw std::invalid_argument("Login preview exceeds 128 packs");
            packs.push_back(path(argv[i++]));
        } else if (option == "--fallback") {
            if (fontFiles.size() == 15) throw std::invalid_argument("Login preview exceeds 15 fallback fonts");
            fontFiles.push_back(path(argv[i++]));
        } else throw std::invalid_argument("Unknown login preview option");
    }
    if (preferences && !active) throw std::invalid_argument("--preferences requires --profiles");
    if (runTutorial && !active) throw std::invalid_argument("--run-tutorial requires --profiles");
    if (retired && !active) throw std::invalid_argument("--retired-profiles requires --profiles");
    std::optional<ProfileRetirement> retirement;
    if (retired) retirement.emplace(*active, *retired);
    std::optional<OnboardingProfiles> onboarding;
    if (active) onboarding.emplace(*active);
    std::optional<SessionStorage> sessions;
    if (active) sessions.emplace(*active);
    const IcuData data(path(argv[first + 3]));
    auto content = std::make_unique<const ContentSet>(ContentSet::load(packs, &data));
    std::vector<std::vector<std::uint8_t>> fallbacks;
    std::size_t total = 0;
    for (const auto &file : fontFiles) {
        auto bytes = Detail::readFile(file, Detail::maxResourceBytes - total);
        total += bytes.size();
        fallbacks.push_back(std::move(bytes));
    }
    auto resources = std::make_unique<Resources>();
    const auto variant = std::string_view(argv[first + 1]) == "macos" ? ResourceVariant::MacOS : ResourceVariant::WindowsLinux;
    resources->load(path(argv[first + 2]), variant);
    auto assets = std::make_unique<LoginAssets>(*resources, fallbacks);
    if (live) assets->loadPointerImages(*resources);
    std::unique_ptr<CatalogLogin> scene;
    if (!live) scene = std::make_unique<CatalogLogin>(data, content->catalogs(), locale, assets->fonts, localized);
    return std::make_unique<CatalogLoginData>(CatalogLoginData{data, std::move(content), std::move(assets), std::move(locale), localized, std::move(scene), std::move(profiles), std::move(retirement), std::move(onboarding), std::move(resources), variant, defconMap, std::move(sessions), std::move(preferences), startupLogin, runTutorial});
}

} // namespace HackerElite
