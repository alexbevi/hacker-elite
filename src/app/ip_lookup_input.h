// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/canvas_task_window.h"

namespace HackerElite {
class GameSession;
struct SessionState;
using IpLookupWorldPublication = std::function<void(const SessionState &, const std::function<void()> &)>;
std::shared_ptr<CanvasTaskWindow::Editor> ipLookupInput(const CatalogLoginData &source, GameSession &session,
                                                       TaskHandle task, IpLookupWorldPublication publish);
} // namespace HackerElite
