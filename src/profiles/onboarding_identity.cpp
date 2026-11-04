// SPDX-License-Identifier: GPL-3.0-or-later
#include "profiles/onboarding_identity.h"
#include "content/content_set.h"
namespace HackerElite {
OnboardingIdentity captureOnboardingIdentity(const ContentSet &content) {
    OnboardingIdentity result{content.canonical(), content.sha256(), {}, {}};
    for (const auto &[target, provider] : content.providers()) {
        const auto selected = content.behavior(target);
        if (selected.declaration.stateSchema) result.stateSchemas.emplace(provider, *selected.declaration.stateSchema);
    }
    for (const auto &id : content.catalogs().order()) result.releases.emplace(id, content.catalogs().identity(id).version);
    return result;
}
}
