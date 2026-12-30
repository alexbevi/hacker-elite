// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/login_screen.h"
#include "app/game_entry.h"
#include "app/view_canvas.h"

namespace HackerElite {

LoginScreen::LoginScreen(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared, std::uint32_t now)
    : LoginScreen(window, renderer, shared, *shared.assets, *shared.content, now) {}

LoginScreen::LoginScreen(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared,
                         const LoginAssets &assets, const ContentSet &content, std::uint32_t now)
    : help(shared.data, content, shared.locale, assets.fonts, now, shared.localized),
      controls(shared.data, assets.fonts, content, shared.locale, help.scene()),
      input(window, renderer, shared.data, assets.fonts, controls.buttons, controls.messages,
            content.catalogs(), assets.theme, shared.locale, help.scene().referenceEnglish()),
      loading(content, shared.locale, controls.buttons, controls.messages, shared.onboarding ? &*shared.onboarding : nullptr),
      roster(shared.data, assets.fonts, content.catalogs(), shared.locale, controls.buttons, controls.messages,
             input, shared.profiles ? shared.profiles->list() : ProfileListing{}, help.scene()),
      actions(shared.data, content, shared.locale, help.scene(), controls,
              LoginProfiles{roster, shared.profiles ? &*shared.profiles : nullptr,
                            shared.retirement ? &*shared.retirement : nullptr}),
      _renderer(renderer), _shared(shared), _assets(assets),
      _preview(renderer, assets, help.scene()), _messages(renderer, assets.fonts, assets.theme),
      _tooltips(renderer, assets.fonts, assets.theme), _rows(renderer, assets.fonts, assets.theme, help.scene()) {}

bool LoginScreen::event(const SDL_Event &event) {
    if (event.type == SDL_EVENT_KEY_DOWN && (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)) {
        if (const auto *action = help.scene().returnAction(event.key.key == SDLK_KP_ENTER)) {
            return input.event(event, [&] {
                actions.activate(*action);
                return true;
            });
        }
    }
    return input.event(event);
}

void LoginScreen::draw(std::int64_t unixSeconds) {
    _preview.draw(&controls.buttons, &_tooltips);
    _rows.draw(roster);
    input.draw(unixSeconds);
    _messages.draw(controls.messages);
}
void LoginScreen::prepareReplacement(LoginScreen &previous) {
    if (roster.takeError()) throw std::runtime_error("Login roster preparation failed");
    const auto &oldButtons = previous.controls.buttons;
    const std::array fields{
        InputFieldReplacement{"userid_name", oldButtons.get("userid_name")->caption},
        InputFieldReplacement{"userid_code", oldButtons.get("userid_code")->caption},
    };
    auto draft = input.prepareReplacements(fields);
    if (!draft->current()) throw std::runtime_error("Login fields changed during preparation");
    draft->publish();
    if (const auto focus = oldButtons.highlighted()) {
        const auto target = focus->id().starts_with("username ") ? roster.rowNamed(focus->caption)
                                                                 : controls.buttons.get(focus->id());
        controls.buttons.highlight(target);
    }
    draw(0);
    input.handoffFocus(previous.input);
    reloadInput = previous.reloadInput;
    reloadInput.published();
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
