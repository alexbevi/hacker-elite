// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "app/catalog_login_options.h"
#include "ui/login_input.h"
#include "ui/remote_text.h"
#include "ui/tooltip.h"

namespace HackerElite {
class RegistrationScreen {
public:
    // Main thread. Window/renderer, content, fonts and optional profile directory
    // outlive this screen. Acceptance stages a draft; it does not write a profile.
    RegistrationScreen(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared,
        bool alreadyRegistered, std::uint32_t now, ScriptCancellation cancellation = {});
    ~RegistrationScreen();
    RegistrationScreen(const RegistrationScreen &) = delete;
    RegistrationScreen &operator=(const RegistrationScreen &) = delete;
    void event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw(std::int64_t unixSeconds);
    void cancel();
    bool animating() const;
    bool takeReturnRequest();
    std::optional<AgentRegistration> takeRegistration();
    std::optional<std::string> takeError();
    const std::string &provider() const;
    LoginInput *input() const { return _input.get(); }
    ButtonManager buttons;
    MessageBox messages;
private:
    struct State;
    std::shared_ptr<State> _state;
    SDL_Renderer *_renderer;
    Rgb _background;
    RemoteTextPainter _text;
    ButtonBackgrounds _buttons;
    TooltipView _tooltips;
    MessageBoxView _messages;
    std::unique_ptr<LoginInput> _input;
};
} // namespace HackerElite
