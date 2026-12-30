// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "profiles/profile_retirement.h"
#include "ui/login_controls.h"
#include "ui/login_roster.h"

namespace HackerElite {

enum class LoginDestination { Load, NewUser, Options, Exit, OpenForm };
struct LoginRequest {
    LoginDestination destination;
    std::string username;
    std::string operation{};
};

struct LoginProfiles {
    LoginRoster &roster;
    const ProfileDirectory *directory;
    const ProfileRetirement *storage;
};

class LoginActions {
public:
    // The scene, controls and any profile services outlive this adapter.
    LoginActions(const IcuData &data, const ContentSet &content, std::string_view locale,
                 const CatalogLogin &scene, LoginControls &controls,
                 std::optional<LoginProfiles> profiles = {});
    ~LoginActions();
    LoginActions(const LoginActions &) = delete;
    LoginActions &operator=(const LoginActions &) = delete;
    // Owns its Name snapshot. Taking clears the single pending slot.
    std::optional<LoginRequest> takeRequest();
    std::optional<RetirementResult> takeRetirement();
    // Validation diagnostics stay out of automatic logs/UI.
    std::optional<std::string> takeError();
    void activate(const std::string &action);
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};

} // namespace HackerElite
