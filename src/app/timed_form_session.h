// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/timed_remote_form.h"

namespace HackerElite {
class GameSession;

namespace TimedFormSession {
TimedRemoteForm::Binding bind(const CatalogLoginData &shared, std::string_view operation, std::string_view address,
                              TimedRemoteForm::Inputs inputs);
// The session outlives its connection's form. Activation captures the epoch after commit.
std::unique_ptr<TimedRemoteForm::Lifetime> lifetime(const GameSession &session, std::vector<std::string> route);
} // namespace TimedFormSession
} // namespace HackerElite
