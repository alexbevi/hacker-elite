// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "app/catalog_login_options.h"
#include "app/view_reload.h"
#include "ui/login_controls.h"
#include "ui/login_help.h"
#include "ui/login_actions.h"
#include "ui/login_loading.h"
#include "ui/tooltip.h"

namespace HackerElite {

class LoginScreen {
public:
    // Main thread. Shared startup services and the SDL window/renderer outlive
    // the screen. Destruction cancels callbacks/input before controls and help.
    LoginScreen(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared, std::uint32_t now);
    LoginScreen(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared,
                const LoginAssets &assets, const ContentSet &content, std::uint32_t now);
    LoginScreen(const LoginScreen &) = delete;
    LoginScreen &operator=(const LoginScreen &) = delete;
    bool event(const SDL_Event &event);
    void draw(std::int64_t unixSeconds);
    void drawLoading();
    void prepareReplacement(LoginScreen &previous);
    void update(std::uint32_t now);
    bool animating() const;

    ViewReload reloadInput;
    LoginHelp help;
    LoginControls controls;
    LoginInput input;
    LoginLoading loading;
    LoginRoster roster;
    LoginActions actions;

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
