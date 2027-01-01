// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/task_panel.h"

namespace HackerElite {
struct SessionState;
using ProgressWorldPublisher = std::function<void(const SessionState &, const std::function<void()> &)>;

std::unique_ptr<TaskPanel> makeProgressToolPanel(SDL_Renderer &renderer, const CatalogLoginData &shared,
    ButtonManager &buttons, GameSession &session, TaskHandle task, std::uint32_t now, std::string target,
    ProgressWorldPublisher publishWorld, TaskWindowActionHandler routeAction, TaskPanel::FrameServiceCheck supportsFrameService,
    std::vector<SoundCommand> *sounds = nullptr,
    std::shared_ptr<const ContentSet> accepted = {});
} // namespace HackerElite
