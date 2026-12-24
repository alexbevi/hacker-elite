// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_set.h"
#include "profiles/onboarding_profile.h"
#include "ui/message_box.h"

#include <memory>

namespace HackerElite {

class LoginLoading {
public:
    // Owner thread. Borrowed services outlive this consumer. A null storage
    // selection is unavailable; no directory is inferred or created.
    LoginLoading(const ContentSet &content, std::string locale,
                 ButtonManager &buttons, MessageBox &messages, const OnboardingProfiles *profiles);
    ~LoginLoading();
    LoginLoading(const LoginLoading &) = delete;
    LoginLoading &operator=(const LoginLoading &) = delete;
    // Reads a fresh standalone checkpoint and produces an owned restore intent.
    // Credentials stay in C++.
    void load(std::string_view name, std::uint32_t now);
    void cancel();
    std::optional<OnboardingProfile> takeRestoreRequest();
    // Tracks engine destination errors as this consumer's dialog, so Proceed can retry.
    void reportRestoreFailure(std::string_view reason, std::uint32_t now, std::string_view reference = {});
    std::optional<OnboardingReadResult> takeResult();
    // Diagnostics stay out of automatic logs and visible feedback.
    std::optional<std::string> takeError();

private:
    void closeOwned();
    void reject(const std::exception &failure, std::uint32_t now, std::string_view reference = {});

    const ContentSet &_content;
    std::string _locale;
    ButtonManager &_buttons;
    MessageBox &_messages;
    const OnboardingProfiles *_profiles;
    CatalogSelection _failureTitle, _failureBody;
    std::weak_ptr<Button> _ownedDialog;
    std::optional<OnboardingProfile> _pending;
    std::optional<OnboardingReadResult> _result;
    std::optional<std::string> _error;
    bool _cancelled = false;
};

} // namespace HackerElite
