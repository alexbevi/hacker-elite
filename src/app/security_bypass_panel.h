// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/canvas_task_window.h"

namespace HackerElite {
class GameSession;
inline constexpr std::string_view securityBypassService = "security-bypass";
CanvasTaskWindow::AnchoredPanel securityBypassPanel(GameSession &session, TaskHandle task, const ButtonManager &buttons,
                                                    std::function<bool()> analysisVisible, TaskWindowActionHandler route);
} // namespace HackerElite
