// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/catalog_login_options.h"
#include "resources/detail.h"

namespace HackerElite {
namespace {

std::filesystem::path path(std::string_view value) { return std::filesystem::path(std::u8string(value.begin(), value.end())); }

} // namespace

std::unique_ptr<CatalogLoginData> loadCatalogLogin(int argc, char *const argv[], int first, bool useDefaultPreferences) {
    std::string locale = "en";
    bool development = false;
    bool localized = false, localeSet = false, defconMap = true, mapSet = false;
    std::optional<ProfileDirectory> profiles;
    std::optional<Preferences> preferences;
    std::optional<std::filesystem::path> active, retired;
    std::vector<std::filesystem::path> packs{path(argv[first + 4])}, fontFiles;
    for (int i = first + 5; i < argc;) {
        const std::string_view option(argv[i++]);
        if (option == "--localized") { localized = true; continue; }
        if (i == argc) throw std::invalid_argument("Login option needs a value");
        if (option == "--locale") {
            if (localeSet) throw std::invalid_argument("Login accepts one --locale");
            locale = argv[i++]; localeSet = true;
        } else if (option == "--world-map") {
            if (mapSet) throw std::invalid_argument("Live login accepts one --world-map");
            const std::string_view variant(argv[i++]);
            if (variant!="defcon" && variant!="original") throw std::invalid_argument("World map must be defcon or original");
            defconMap=variant=="defcon"; mapSet=true;
        } else if (option == "--preferences") {
            if (preferences) throw std::invalid_argument("Live login accepts one --preferences directory");
            preferences.emplace(path(argv[i++]));
        } else if (option == "--profiles") {
            if (profiles) throw std::invalid_argument("Live login accepts one --profiles directory");
            active = std::filesystem::absolute(path(argv[i++]));
            profiles.emplace(*active);
        } else if (option == "--retired-profiles") {
            if (retired) throw std::invalid_argument("Live login accepts one --retired-profiles directory");
            retired = std::filesystem::absolute(path(argv[i++]));
        } else if (option == "--dev-pack") {
            if (development) throw std::invalid_argument("Login accepts one --dev-pack");
            development = true;
            packs.front() = path(argv[i++]);
        } else if (option == "--pack") {
            if (packs.size() == 128) throw std::invalid_argument("Login exceeds 128 packs");
            packs.push_back(path(argv[i++]));
        } else if (option == "--fallback") {
            if (fontFiles.size() == 15) throw std::invalid_argument("Login exceeds 15 fallback fonts");
            fontFiles.push_back(path(argv[i++]));
        } else throw std::invalid_argument("Unknown login option");
    }
    if (preferences && !active) throw std::invalid_argument("--preferences requires --profiles");
    if (retired && !active) throw std::invalid_argument("--retired-profiles requires --profiles");
    if (useDefaultPreferences && active && !preferences) {
        std::unique_ptr<char, decltype(&SDL_free)> directory(SDL_GetPrefPath("HackerElite", "HackerElite"), SDL_free);
        if (!directory) throw std::runtime_error("Select preferences directory: " + std::string(SDL_GetError()));
        preferences.emplace(path(directory.get()));
    }
    OptionsPreferences options;
    try {
        if (preferences) options = preferences->values().options;
    } catch (const PreferenceError &) {
        // Frontend needs the default fonts to show the startup error and offer Retry.
    }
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
    auto assets = std::make_unique<LoginAssets>(*resources, fallbacks, fontPointAdjustments[options.fontSize]);
    assets->loadPointerImages(*resources);
    auto login = std::make_unique<CatalogLoginData>(CatalogLoginData{data, std::move(content), std::move(assets), std::move(locale), localized, std::move(profiles), std::move(retirement), std::move(onboarding), std::move(resources), variant, defconMap, std::move(sessions), std::move(preferences)});
    if (development) login->developmentPacks = std::move(packs);
    return login;
}

} // namespace HackerElite
