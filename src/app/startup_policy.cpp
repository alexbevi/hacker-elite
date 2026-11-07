// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/startup_policy.h"
#include <stdexcept>

namespace HackerElite {
bool chooseFirstTime(std::optional<bool> saved, std::optional<std::size_t> rosterCount) {
    if (saved.has_value() == rosterCount.has_value())
        throw std::invalid_argument("Startup needs a saved flag or an observed roster count");
    return saved ? *saved : *rosterCount == 0;
}
bool firstTimeAfter(StartupTransition transition) {
    switch (transition) {
    case StartupTransition::NewUser: return true;
    case StartupTransition::ReturnToLogin:
    case StartupTransition::Resume:
    case StartupTransition::GatewayConnected:
    case StartupTransition::GatewayBooted:
    case StartupTransition::Logoff: return false;
    }
    throw std::invalid_argument("Unknown startup transition");
}
} // namespace HackerElite
