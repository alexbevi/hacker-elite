// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <optional>

namespace HackerElite {
enum class StartupTransition { NewUser, ReturnToLogin, Resume, GatewayConnected, GatewayBooted, Logoff };
// Supply either a saved flag or a freshly observed roster count.
bool chooseFirstTime(std::optional<bool> saved, std::optional<std::size_t> rosterCount);
bool firstTimeAfter(StartupTransition transition);
} // namespace HackerElite
