// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/login_controls.h"

namespace HackerElite {

enum class LoginDestination { Load, NewUser, Options, Exit };
struct LoginRequest {
    LoginDestination destination;
    std::string username;
};

class LoginActions {
public:
    // The selected content and live controls outlive the callbacks.
    LoginActions(const IcuData &data, const ContentSet &content, std::string_view locale,
                 const CatalogLogin &scene, LoginControls &controls);
    ~LoginActions();
    LoginActions(const LoginActions &) = delete;
    LoginActions &operator=(const LoginActions &) = delete;
    // Owns its Name snapshot. Taking clears the single pending slot.
    std::optional<LoginRequest> takeRequest();
    // Validation diagnostics stay out of automatic logs/UI.
    std::optional<std::string> takeError();
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};

} // namespace HackerElite
