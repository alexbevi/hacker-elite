// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_form.h"
#include "app/view_reload.h"
#include "ui/public_server_controls.h"
#include "ui/pane_presentation.h"
#include "ui/tooltip.h"
#include <memory>
#include <utility>

namespace HackerElite {
class FormScreen : public PanePresentation {
    SDL_Renderer &_renderer;
    const Rgb _background;
    std::shared_ptr<const ContentSet> _retained;
    std::optional<std::string> _error;
    std::optional<TooltipView> _tooltips;
    std::optional<MessageBoxView> _dialogs;

protected:
    const CatalogLoginData &_shared;
    PublicServerControls _controls;
    std::optional<ViewForm::Event> _event;

    virtual void drawOverlay() {}
    void fail(const std::exception &error, std::uint32_t now);

public:
    FormScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
               ViewForm::Model model, Rgb background, PublicServerPageHost host = {},
               std::shared_ptr<const ContentSet> retained = {});
    virtual void reload(const ContentSet &content, std::uint32_t now);
    std::optional<ViewCommand> takeCommand();
    std::string navigate(const SDL_Event &input, std::uint32_t now);
    ViewReload reloadInput;
    void event(const SDL_Event &event) {
        if (messages.visible()) buttons.event(_renderer, event);
        else form.event(event);
    }
    void update(std::uint32_t now, bool animateButtons = true);
    void draw() override;
    bool animating() const override;
    std::vector<std::shared_ptr<Button>> registrations() const override { return form.registrations(); }
    LoginInput *input() const { return form.input(); }
    std::optional<std::string> takeError() { return std::exchange(_error, {}); }
    ButtonManager &buttons;
    MessageBox &messages;
    ViewForm form;
};
} // namespace HackerElite
