// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/task_panel.h"
#include "game/task_registry.h"

namespace HackerElite {

TaskPanel::Driver traceTrackerPanelDriver(GameSession &session, TaskHandle task, TaskClock clock);

}
