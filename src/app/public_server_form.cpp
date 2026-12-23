// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/public_server_form.h"

namespace HackerElite {
namespace {
ButtonManager &prepareButtons(PublicServerControls &controls, const CatalogLoginData &shared) {
    if (!controls.embedded())
        controls.buttons().enableTooltips(shared.data, shared.assets->fonts, shared.locale, 768,
                                         !shared.localized && shared.locale == "en");
    return controls.buttons();
}
} // namespace

PublicServerForm::PublicServerForm(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                                   std::uint32_t now, PublicServerPageHost host, std::string operation,
                                   ViewCanvas::Images *images)
    : _renderer(renderer), _shared(shared),
      _controls(shared.data, shared.content->catalogs(), shared.assets->fonts, shared.locale,
                shared.localized, host),
      buttons(prepareButtons(_controls, shared)), messages(_controls.messages()),
      form(renderer, shared, content, buttons, messages, {std::move(operation), "", {!_controls.embedded()}, {}, now, {}, images},
           [this](ViewForm::Event event) { _event = std::move(event); }) {
    if (!_controls.embedded()) {
        _tooltips.emplace(renderer, shared.assets->fonts, shared.assets->theme);
        _dialogs.emplace(renderer, shared.assets->fonts, shared.assets->theme);
    }
}

bool PublicServerForm::developmentInput(const SDL_Event &event, SDL_WindowID window, std::uint32_t now,
                                        std::unique_ptr<const ContentSet> &accepted) {
    const auto action = _reload.input(event, window);
    if (action == ViewReload::Action::Discard) return true;
    if (action != ViewReload::Action::Reload || messages.visible()) return false;
    try {
        auto candidate = std::make_unique<const ContentSet>(ContentSet::load(_shared.developmentPacks, &_shared.data));
        if (candidate->sha256() != _shared.content->sha256())
            throw std::runtime_error("Gameplay changed. Relaunch and restore a checkpoint.");
        form.reload(*candidate, now);
        accepted = std::move(candidate);
        _reload.published();
    } catch (const std::exception &) {
        const auto &catalogs = _shared.content->catalogs();
        messages.showError(catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.title"),
                           catalogs.lookup(_shared.locale, "hacker-elite:desktop.reload.failed"), now);
    }
    return true;
}

void PublicServerForm::fail(const std::exception &error, std::uint32_t now) {
    _error = error.what();
    const auto &catalogs = _shared.content->catalogs();
    _controls.showError(catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.title"),
                        catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.body"), now);
}

std::optional<PublicServerForm::Destination> PublicServerForm::takeRequest(bool running, std::uint32_t now) {
    auto event = std::exchange(_event, {});
    if (!event) return {};
    try {
        const auto command = form.handle(*event, {running, !_controls.embedded()}).command;
        if (!command) return {};
        if (command->name == "open") {
            if (form.operation() == about && command->argument == menu) return Destination::Menu;
            if (form.operation() == menu) {
                if (command->argument == about) return Destination::About;
                if (command->argument == "public-server.membership") return Destination::Membership;
            }
            if (command->argument == "login" && !_controls.embedded()) return Destination::Login;
        }
        throw std::runtime_error("Invalid public server destination");
    } catch (const std::exception &error) {
        fail(error, now);
        return {};
    }
}

void PublicServerForm::update(std::uint32_t now, bool animateButtons) {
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

bool PublicServerForm::animating() const {
    return form.animating() || messages.animating() || buttons.tooltipAnimating();
}

void PublicServerForm::draw() {
    if (_controls.embedded()) return form.draw();
    const auto background = _shared.assets->theme.color("Background").rgb();
    if (!SDL_SetRenderClipRect(&_renderer, nullptr) ||
        !SDL_SetRenderDrawColor(&_renderer, background.r, background.g, background.b, 255) ||
        !SDL_RenderClear(&_renderer))
        throw std::runtime_error(SDL_GetError());
    form.draw();
    _tooltips->draw(buttons);
    _dialogs->draw(messages);
}
} // namespace HackerElite
