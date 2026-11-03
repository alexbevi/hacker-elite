// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/catalog_login.h"
#include "ui/login_help.h"
#include "ui/login_controls.h"
#include "profiles/profile_directory.h"
#include "profiles/profile_retirement.h"
#include "profiles/onboarding_profile.h"

namespace HackerElite {

struct CatalogLoginData {
    IcuData data;
    std::unique_ptr<const ContentSet> content;
    std::unique_ptr<LoginAssets> assets;
    std::string locale;
    bool localized;
    std::unique_ptr<CatalogLogin> scene;
    std::unique_ptr<LoginHelp> help;
    std::unique_ptr<LoginControls> controls;
    std::optional<ProfileDirectory> profiles;
    std::optional<ProfileRetirement> retirement;
    std::optional<OnboardingProfiles> onboarding;
};

std::unique_ptr<CatalogLoginData> loadCatalogLogin(int argc, char *const argv[], int first, bool live);

} // namespace HackerElite
