// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "app/catalog_login_options.h"
#include "ui/login_controls.h"
#include "ui/login_help.h"
#include "ui/login_actions.h"
#include "ui/login_exit.h"
#include "ui/login_loading.h"
#include "ui/login_retirement.h"
#include "ui/tooltip.h"

namespace HackerElite {

class LoginScreen {
public:
    // Main thread. Shared startup services and the SDL window/renderer outlive
    // the screen. Destruction cancels callbacks/input before controls and help.
    LoginScreen(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared, std::uint32_t now);
    LoginScreen(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared,
                const LoginAssets &assets, std::uint32_t now);
    LoginScreen(const LoginScreen &) = delete;
    LoginScreen &operator=(const LoginScreen &) = delete;
    void draw(std::int64_t unixSeconds);
    void drawLoading();
    void update(std::uint32_t now);
    bool animating() const;

    LoginHelp help;
    LoginControls controls;
    LoginInput input;
    LoginExit exit;
    LoginActions actions;
    LoginLoading loading;
    LoginRoster roster;
    LoginRetirement retirement;

private:
    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    const LoginAssets &_assets;
    CatalogLoginPreview _preview;
    MessageBoxView _messages;
    TooltipView _tooltips;
    LoginRosterView _rows;
};

} // namespace HackerElite
