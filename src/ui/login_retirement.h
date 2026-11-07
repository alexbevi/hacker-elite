// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_set.h"
#include "profiles/profile_retirement.h"
#include "ui/login_roster.h"

namespace HackerElite {

class LoginRetirement {
public:
    // Owner thread. All borrowed services outlive this adapter. Missing directory/
    // storage selections are exposed as unavailable; no path is inferred.
    LoginRetirement(const IcuData &data, const ContentSet &content, std::string locale,
                    ButtonManager &buttons, MessageBox &messages, LoginRoster &roster,
                    const ProfileDirectory *profiles, const ProfileRetirement *storage,
                    ScriptCancellation cancellation = {});
    ~LoginRetirement();
    LoginRetirement(const LoginRetirement &) = delete;
    LoginRetirement &operator=(const LoginRetirement &) = delete;
    void cancel();
    // Diagnostic detail may echo Name; automatic logs use provider identity only.
    std::optional<std::string> takeError();
    std::optional<RetirementResult> takeResult();
    const std::string &provider() const;

private:
    struct State;
    std::shared_ptr<State> _state;
};

} // namespace HackerElite
