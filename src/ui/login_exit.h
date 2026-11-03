// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_set.h"
#include "ui/message_box.h"

namespace HackerElite {

class LoginExit {
public:
    // Owner thread. Content, manager and message box outlive this adapter.
    // Retained control callbacks become inert when the adapter is cancelled/destroyed.
    LoginExit(const ContentSet &content, std::string locale, ButtonManager &buttons, MessageBox &messages,
              ScriptCancellation cancellation = {});
    ~LoginExit();
    LoginExit(const LoginExit &) = delete;
    LoginExit &operator=(const LoginExit &) = delete;
    bool closeRequested() const;
    bool failed() const;
    const std::string &lastError() const;
    const std::string &provider() const;
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};

} // namespace HackerElite
