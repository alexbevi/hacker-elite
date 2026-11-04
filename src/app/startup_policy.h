// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"

namespace HackerElite {
enum class StartupTransition { NewUser, ReturnToLogin, Resume, GatewayConnected, GatewayBooted, Logoff };
// Each call uses a fresh transient selected context with no host grants.
bool chooseFirstTime(const ContentSet &content, std::optional<bool> saved, std::optional<std::size_t> rosterCount,
                     ScriptCancellation cancellation = {});
bool firstTimeAfter(const ContentSet &content, StartupTransition transition, ScriptCancellation cancellation = {});
} // namespace HackerElite
