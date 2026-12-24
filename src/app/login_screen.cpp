// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/login_screen.h"
#include "app/game_entry.h"
#include "app/view_canvas.h"

namespace HackerElite {

LoginScreen::LoginScreen(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared, std::uint32_t now)
    : LoginScreen(window, renderer, shared, *shared.assets, now) {}

LoginScreen::LoginScreen(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared,
                         const LoginAssets &assets, std::uint32_t now)
    : help(shared.data, *shared.content, shared.locale, assets.fonts, now, shared.localized),
      controls(shared.data, assets.fonts, shared.content->catalogs(), shared.locale, help.scene()),
      input(window, renderer, shared.data, assets.fonts, controls.buttons, controls.messages,
            shared.content->catalogs(), assets.theme, shared.locale, help.scene().referenceEnglish()),
      loading(shared.content->catalogs(), shared.locale, controls.buttons, controls.messages, shared.onboarding ? &*shared.onboarding : nullptr),
      roster(shared.data, assets.fonts, shared.content->catalogs(), shared.locale, controls.buttons, controls.messages,
             input, shared.profiles ? shared.profiles->list() : ProfileListing{}, help.scene()),
      actions(shared.data, *shared.content, shared.locale, help.scene(), controls,
              LoginProfiles{roster, shared.profiles ? &*shared.profiles : nullptr,
                            shared.retirement ? &*shared.retirement : nullptr}),
      _renderer(renderer), _shared(shared), _assets(assets),
      _preview(renderer, assets, help.scene()), _messages(renderer, assets.fonts, assets.theme),
      _tooltips(renderer, assets.fonts, assets.theme), _rows(renderer, assets.fonts, assets.theme) {}

void LoginScreen::draw(std::int64_t unixSeconds) {
    _preview.draw(&controls.buttons, &_tooltips);
    _rows.draw(roster);
    input.draw(unixSeconds);
    _messages.draw(controls.messages);
}
void LoginScreen::drawLoading() {
    const auto &content = *_shared.content;
    const auto target = GameEntry::formTarget(content, "profile.loading", "", "Profile loading");
    const Resources empty;
    ViewSource source(_shared.data, content, {_assets.fonts, _assets.theme},
                      _shared.resources ? *_shared.resources : empty, _shared.locale, !help.scene().referenceEnglish());
    ButtonManager buttons;
    ViewCanvas frame(_renderer, source, buttons, controls.messages, target, 0, {});
    frame.drawFrame();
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
