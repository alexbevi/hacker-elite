// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/button_manager.h"

namespace HackerElite {

class LoginExit {
public:
    // Owner thread. The manager is used only to bind the existing controls.
    // Retained control callbacks become inert when the adapter is cancelled/destroyed.
    explicit LoginExit(ButtonManager &buttons);
    ~LoginExit();
    LoginExit(const LoginExit &) = delete;
    LoginExit &operator=(const LoginExit &) = delete;
    bool closeRequested() const;
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};

} // namespace HackerElite
