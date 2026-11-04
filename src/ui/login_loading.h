// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_set.h"
#include "profiles/onboarding_profile.h"
#include "ui/message_box.h"

namespace HackerElite {

class LoginLoading {
public:
    // Owner thread. Borrowed services outlive this consumer. A null storage
    // selection is unavailable; no directory is inferred or created.
    LoginLoading(const ContentSet &content, std::string locale, ButtonManager &buttons,
                 MessageBox &messages, const OnboardingProfiles *profiles,
                 ScriptCancellation cancellation = {});
    ~LoginLoading();
    LoginLoading(const LoginLoading &) = delete;
    LoginLoading &operator=(const LoginLoading &) = delete;
    // Reads fresh owned state, then reports status/stage through selected Lua.
    // Only compatible standalone records can produce an opt-in restore intent.
    // Credentials stay in C++.
    void load(std::string_view name, std::uint32_t now);
    void cancel();
    std::optional<OnboardingProfile> takeRestoreRequest();
    // Tracks engine destination errors as this consumer's dialog, so Proceed can retry.
    void reportRestoreFailure(std::string_view messageId, std::uint32_t now);
    std::optional<OnboardingReadResult> takeResult();
    // Arbitrary script detail may contain user data. Do not log it automatically.
    std::optional<std::string> takeError();
    const std::string &provider() const;

private:
    struct State;
    std::shared_ptr<State> _state;
};

} // namespace HackerElite
