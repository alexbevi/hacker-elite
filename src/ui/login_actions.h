// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/message_box.h"

namespace HackerElite {

enum class LoginDestination { Load, NewUser, Options };
struct LoginRequest {
    LoginDestination destination;
    std::string username;
};
struct LoginActionError {
    LoginDestination destination;
    std::string detail;
};

class LoginActions {
public:
    // Owner thread. Controls/messages outlive this adapter; selected text is copied.
    LoginActions(const IcuData &data, const CatalogSet &catalogs, std::string_view locale,
                 ButtonManager &buttons, MessageBox &messages);
    ~LoginActions();
    LoginActions(const LoginActions &) = delete;
    LoginActions &operator=(const LoginActions &) = delete;
    // Owns its Name snapshot. Taking clears the single pending slot.
    std::optional<LoginRequest> takeRequest();
    // Validation diagnostics stay out of automatic logs/UI.
    std::optional<LoginActionError> takeError();
    // Temporary Options feedback. Load/New User use their frontend consumers.
    void reportUnavailable(const LoginRequest &request, std::uint32_t now);
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};

} // namespace HackerElite
