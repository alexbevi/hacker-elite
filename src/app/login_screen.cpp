// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/login_screen.h"
#include "profiles/onboarding_identity.h"

namespace HackerElite {

LoginScreen::LoginScreen(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared, std::uint32_t now)
    : help(shared.data, shared.content->catalogs(), shared.locale, shared.assets->fonts, now, shared.localized),
      controls(shared.data, shared.assets->fonts, shared.content->catalogs(), shared.locale, help.scene()),
      input(window, renderer, shared.data, shared.assets->fonts, controls.buttons, controls.messages,
            shared.content->catalogs(), shared.assets->theme, shared.locale, help.scene().referenceEnglish()),
      exit(controls.buttons),
      actions(shared.data, shared.content->catalogs(), shared.locale, controls.buttons, controls.messages),
      loading(shared.content->catalogs(), captureOnboardingIdentity(*shared.content), shared.locale, controls.buttons, controls.messages, shared.onboarding ? &*shared.onboarding : nullptr),
      roster(shared.data, shared.assets->fonts, shared.content->catalogs(), shared.locale, controls.buttons, controls.messages,
             input, shared.profiles ? shared.profiles->list() : ProfileListing{}, help.scene().referenceEnglish()),
      retirement(shared.data, shared.content->catalogs(), shared.locale, controls.buttons, controls.messages, roster,
                 shared.profiles ? &*shared.profiles : nullptr, shared.retirement ? &*shared.retirement : nullptr),
      _preview(renderer, *shared.assets, help.scene()), _messages(renderer, shared.assets->fonts, shared.assets->theme),
      _tooltips(renderer, shared.assets->fonts, shared.assets->theme), _rows(renderer, shared.assets->fonts, shared.assets->theme) {}

void LoginScreen::draw(std::int64_t unixSeconds) {
    _preview.draw(&controls.buttons, &_tooltips);
    _rows.draw(roster);
    input.draw(unixSeconds);
    _messages.draw(controls.messages);
}
void LoginScreen::update(std::uint32_t now) {
    help.update(now);
    input.updateCaptions(now);
    controls.messages.update(now);
    controls.buttons.updateTooltip(now);
}
bool LoginScreen::animating() const {
    return input.animating() || help.active() || controls.messages.animating() || controls.buttons.tooltipAnimating();
}

} // namespace HackerElite
