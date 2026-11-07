// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "profiles/profile_retirement.h"
#include "ui/login_roster.h"

namespace HackerElite {

class LoginRetirement {
public:
    // Owner thread. Catalogs and other borrowed services outlive this owner.
    // Missing directory/storage selections are unavailable; no path is inferred.
    LoginRetirement(const IcuData &data, const CatalogSet &catalogs, std::string locale,
                    ButtonManager &buttons, MessageBox &messages, LoginRoster &roster,
                    const ProfileDirectory *profiles, const ProfileRetirement *storage);
    ~LoginRetirement();
    LoginRetirement(const LoginRetirement &) = delete;
    LoginRetirement &operator=(const LoginRetirement &) = delete;
    void cancel();
    // Diagnostics stay out of automatic logs and visible feedback.
    std::optional<std::string> takeError();
    std::optional<RetirementResult> takeResult();

private:
    struct State;
    std::shared_ptr<State> _state;
};

} // namespace HackerElite
