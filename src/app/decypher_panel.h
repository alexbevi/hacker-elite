// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/task_panel.h"

namespace HackerElite {
class DecypherGrid;

std::unique_ptr<TaskPanel> makeDecypherPanel(SDL_Renderer &renderer, const CatalogLoginData &shared,
    ButtonManager &buttons, GameSession &session, TaskHandle task, std::uint32_t now, std::string target,
    std::function<std::shared_ptr<DecypherGrid>()> resolveGrid, TaskWindowActionHandler routeAction,
    TaskPanel::FrameServiceCheck supportsFrameService,
    std::shared_ptr<const ContentSet> accepted = {});
} // namespace HackerElite
