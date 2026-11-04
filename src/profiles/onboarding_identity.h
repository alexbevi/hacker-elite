// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "profiles/onboarding_profile.h"
namespace HackerElite {
class ContentSet;
OnboardingIdentity captureOnboardingIdentity(const ContentSet &content);
// In-memory standalone fields/UTF-8/identity validation, without filesystem access.
bool validStandaloneOnboarding(const OnboardingProfile &profile);
}
