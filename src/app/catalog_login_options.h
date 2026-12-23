// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/catalog_login.h"
#include "content/content_set.h"
#include "profiles/profile_directory.h"
#include "profiles/profile_retirement.h"
#include "profiles/onboarding_profile.h"
#include "game/session_storage.h"
#include "config/preferences.h"

namespace HackerElite {

struct CatalogLoginData {
    IcuData data;
    std::unique_ptr<const ContentSet> content;
    std::unique_ptr<LoginAssets> assets;
    std::string locale;
    bool localized;
    std::optional<ProfileDirectory> profiles;
    std::optional<ProfileRetirement> retirement;
    std::optional<OnboardingProfiles> onboarding;
    std::unique_ptr<Resources> resources{};
    ResourceVariant resourceVariant = ResourceVariant::WindowsLinux;
    bool defconMap = true;
    std::optional<SessionStorage> sessions{};
    std::optional<Preferences> preferences{};
    std::vector<std::filesystem::path> developmentPacks{};
};

std::unique_ptr<CatalogLoginData> loadCatalogLogin(int argc, char *const argv[], int first,
                                                  bool useDefaultPreferences = false);

} // namespace HackerElite
