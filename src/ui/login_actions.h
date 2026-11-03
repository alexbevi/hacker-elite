// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_set.h"
#include "ui/message_box.h"

namespace HackerElite {

enum class LoginDestination { Load, NewUser, Options };
struct LoginRequest {
    LoginDestination destination;
    std::string username;
};
struct LoginActionError {
    std::string provider;
    std::string detail;
};

class LoginActions {
public:
    // Owner thread. Content, controls and messages outlive this adapter.
    LoginActions(const IcuData &data, const ContentSet &content, std::string locale,
                 ButtonManager &buttons, MessageBox &messages, ScriptCancellation cancellation = {});
    ~LoginActions();
    LoginActions(const LoginActions &) = delete;
    LoginActions &operator=(const LoginActions &) = delete;
    // Owns its Name snapshot. Taking clears the single pending slot.
    std::optional<LoginRequest> takeRequest();
    // Script diagnostics can contain Name. Keep detail out of automatic logs/UI.
    std::optional<LoginActionError> takeError();
    // Temporary New User/Options feedback. Load uses the profile loading consumer.
    void reportUnavailable(const LoginRequest &request, std::uint32_t now);
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};

} // namespace HackerElite
