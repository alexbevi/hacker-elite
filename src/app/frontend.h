// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "app/login_screen.h"
#include "ui/first_loading.h"

namespace HackerElite {
class Frontend {
public:
    // Main thread, with the app's 1024x768 logical canvas. Window/renderer and
    // shared startup services outlive both concrete screens.
    Frontend(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared, std::uint32_t now);
    void event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw(std::int64_t unixSeconds);
    bool animating() const;
    bool closeRequested() const { return _close; }
    bool failed() const { return _failed; }
    LoginScreen *login() const { return _login.get(); }
    FirstLoading *loading() const { return _loading.get(); }
private:
    void enterLoading(std::uint32_t now);
    void enterLogin(std::uint32_t now);
    SDL_Window *_window;
    SDL_Renderer *_renderer;
    const CatalogLoginData *_shared;
    std::unique_ptr<LoginScreen> _login;
    std::unique_ptr<FirstLoading> _loading;
    std::unique_ptr<FirstLoadingView> _loadingView;
    bool _close = false, _failed = false, _exitErrorLogged = false;
};
} // namespace HackerElite
