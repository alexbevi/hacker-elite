// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/catalog_set.h"
#include "profiles/onboarding_profile.h"
#include "ui/message_box.h"

#include <memory>

namespace HackerElite {

class LoginLoading {
public:
    // Owner thread. Borrowed services outlive this consumer. A null storage
    // selection is unavailable; no directory is inferred or created.
    LoginLoading(const CatalogSet &catalogs, OnboardingIdentity identity, std::string locale,
                 ButtonManager &buttons, MessageBox &messages, const OnboardingProfiles *profiles);
    ~LoginLoading();
    LoginLoading(const LoginLoading &) = delete;
    LoginLoading &operator=(const LoginLoading &) = delete;
    // Reads fresh owned state against the captured gameplay identity.
    // Only compatible standalone records can produce an owned restore intent.
    // Credentials stay in C++.
    void load(std::string_view name, std::uint32_t now);
    void cancel();
    std::optional<OnboardingProfile> takeRestoreRequest();
    // Tracks engine destination errors as this consumer's dialog, so Proceed can retry.
    void reportRestoreFailure(std::string_view messageId, std::uint32_t now);
    std::optional<OnboardingReadResult> takeResult();
    // Diagnostics stay out of automatic logs and visible feedback.
    std::optional<std::string> takeError();

private:
    struct State;
    std::unique_ptr<State> _state;
};

} // namespace HackerElite
