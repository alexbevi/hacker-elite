// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/form_screen.h"
#include "app/view_tooltip.h"

namespace HackerElite {
namespace {
ButtonManager &prepareButtons(PublicServerControls &controls, const CatalogLoginData &shared, const ContentSet &content) {
    if (!controls.embedded())
        controls.buttons().enableTooltips(shared.data, shared.assets->fonts, shared.locale,
                                         selectTooltipLayout(content, "form", 1024, 768),
                                         !shared.localized && shared.locale == "en");
    return controls.buttons();
}
}

FormScreen::FormScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                       ViewForm::Model model, Rgb background, PublicServerPageHost host,
                       std::shared_ptr<const ContentSet> retained)
    : _renderer(renderer), _background(background), _retained(std::move(retained)), _shared(shared),
      _controls(shared.data, content, shared.assets->fonts, shared.locale,
                shared.localized, host),
      buttons(prepareButtons(_controls, shared, content)), messages(_controls.messages()),
      form(renderer, shared, content, buttons, messages, std::move(model),
           [this](ViewForm::Event event) { _event = std::move(event); }) {
    if (!_controls.embedded()) {
        _tooltips.emplace(renderer, shared.assets->fonts, shared.assets->theme);
        _dialogs.emplace(renderer, shared.assets->fonts, shared.assets->theme);
    }
}

void FormScreen::reload(const ContentSet &content, std::uint32_t now) {
    form.reload(content, now);
    _event.reset();
}

void FormScreen::fail(const std::exception &error, std::uint32_t now) {
    _error = error.what();
    const auto &catalogs = _shared.content->catalogs();
    _controls.showError(catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.title"),
                        catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.body"), now);
}

std::optional<ViewCommand> FormScreen::takeCommand() {
    auto input = std::exchange(_event, {});
    if (!input) return {};
    return form.handle(*input).command;
}

std::string FormScreen::navigate(const SDL_Event &input, std::uint32_t now) {
    try {
        event(input);
        auto action = std::exchange(_event, {});
        if (!action) return {};
        const auto command = form.navigate(*action, now);
        if (!command) return {};
        if (command->name == "open" && !command->argument.empty() && command->argument.size() <= 128)
            return command->argument;
        throw std::runtime_error("Invalid form destination");
    } catch (const std::exception &error) {
        fail(error, now);
        return {};
    }
}

void FormScreen::update(std::uint32_t now, bool animateButtons) {
    try {
        form.update(now, animateButtons);
    } catch (const std::exception &error) {
        fail(error, now);
    }
    if (!_controls.embedded()) {
        messages.update(now);
        buttons.updateTooltip(now);
    }
}

bool FormScreen::animating() const {
    return form.animating() || messages.animating() || buttons.tooltipAnimating();
}

void FormScreen::draw() {
    if (_controls.embedded()) return form.draw();
    if (!SDL_SetRenderClipRect(&_renderer, nullptr) ||
        !SDL_SetRenderDrawColor(&_renderer, _background.r, _background.g, _background.b, 255) ||
        !SDL_RenderClear(&_renderer))
        throw std::runtime_error(SDL_GetError());
    form.draw();
    drawOverlay();
    _tooltips->draw(buttons);
    _dialogs->draw(messages);
}
} // namespace HackerElite
