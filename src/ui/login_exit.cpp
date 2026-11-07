// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_exit.h"

#include <stdexcept>

namespace HackerElite {

struct LoginExit::State {
    bool cancelled = false, close = false;
    void activate() {
        if (cancelled) return;
        if (close) throw std::logic_error("Exit has already been requested");
        close = true;
    }
};

LoginExit::LoginExit(ButtonManager &buttons) {
    const auto icon = buttons.get("exitgame"), label = buttons.get("exitgame_text");
    if (!icon || !label) throw std::invalid_argument("Exit requires registered icon and label controls");
    _state = std::make_shared<State>();
    const std::weak_ptr<State> weak = _state;
    const auto callback = [weak](Button &) { if (const auto state = weak.lock()) state->activate(); };
    icon->on(PointerAction::Up, callback);
    label->on(PointerAction::Up, callback);
}
LoginExit::~LoginExit() { cancel(); }
void LoginExit::cancel() { _state->cancelled = true; _state->close = false; }
bool LoginExit::closeRequested() const { return _state->close; }

} // namespace HackerElite
