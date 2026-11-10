// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "resources/resources.h"
#include <SDL3/SDL_messagebox.h>
#include <span>

namespace HackerElite {
struct DefaultLaunch {
    std::filesystem::path data, icu, pack;
    ResourceVariant variant;
};

DefaultLaunch findDefaultLaunch(const std::filesystem::path &workingDirectory,
                                const std::filesystem::path &baseDirectory);
bool hasLaunchOption(std::span<const std::string> options, std::string_view name);
std::vector<std::string> defaultLaunchArguments(const DefaultLaunch &launch,
                                               std::span<const std::string> options,
                                               const std::filesystem::path &userDirectory);
// Bootstrap errors must work before retail fonts, catalogs or video are loaded.
int showStartupError(const char *message,
                     bool (SDLCALL *show)(const SDL_MessageBoxData *, int *) = SDL_ShowMessageBox);
} // namespace HackerElite
