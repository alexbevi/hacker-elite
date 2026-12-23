// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "profiles/onboarding_profile.h"
#include <string_view>
namespace HackerElite {
class ContentSet;
inline constexpr std::string_view simulationSuffix = ":simulation";
bool supportedStateSchemas(const OnboardingIdentity &identity);
OnboardingIdentity captureOnboardingIdentity(const ContentSet &content);
}
