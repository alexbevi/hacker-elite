// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/login_screen.h"
#include "debug/log.h"
#include "ui/image_texture.h"
#include "ui/remote_text.h"
#include <random>
#include <sstream>

namespace HackerElite {
namespace {
std::optional<Image> loadingImage(const Resources &resources) {
    constexpr std::string_view filenameList = "graphics/loading/filenames.txt";
    try {
        const auto bytes = resources.read(filenameList);
        std::istringstream list(std::string(bytes.begin(), bytes.end()));
        std::vector<std::string> entries;
        for (std::string entry; list >> entry;) {
            if (entry != "loading/kris.tif") entries.push_back(std::move(entry));
        }
        if (entries.empty()) return {};

        std::random_device random;
        const auto &entry = entries[std::uniform_int_distribution<std::size_t>(0, entries.size() - 1)(random)];
        const auto key = "graphics/" + entry;
        return decodeTiff(resources.read(key), key);
    } catch (const std::exception &why) {
        HE_DEBUG(2, Debug::Component::Ui, "Profile loading artwork unavailable: %s", why.what());
        return {};
    }
}

void check(bool success) {
    if (!success) throw std::runtime_error(SDL_GetError());
}
} // namespace

LoginScreen::LoginScreen(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared, std::uint32_t now)
    : LoginScreen(window, renderer, shared, *shared.assets, now) {}

LoginScreen::LoginScreen(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared,
                         const LoginAssets &assets, std::uint32_t now)
    : help(shared.data, shared.content->catalogs(), shared.locale, assets.fonts, now, shared.localized),
      controls(shared.data, assets.fonts, shared.content->catalogs(), shared.locale, help.scene()),
      input(window, renderer, shared.data, assets.fonts, controls.buttons, controls.messages,
            shared.content->catalogs(), assets.theme, shared.locale, help.scene().referenceEnglish()),
      exit(controls.buttons),
      actions(shared.data, shared.content->catalogs(), shared.locale, controls.buttons, controls.messages),
      loading(shared.content->catalogs(), shared.locale, controls.buttons, controls.messages, shared.onboarding ? &*shared.onboarding : nullptr),
      roster(shared.data, assets.fonts, shared.content->catalogs(), shared.locale, controls.buttons, controls.messages,
             input, shared.profiles ? shared.profiles->list() : ProfileListing{}, help.scene().referenceEnglish()),
      retirement(shared.data, shared.content->catalogs(), shared.locale, controls.buttons, controls.messages, roster,
                 shared.profiles ? &*shared.profiles : nullptr, shared.retirement ? &*shared.retirement : nullptr),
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
    constexpr SDL_Rect captionBounds{0, 712, 1024, 56};
    constexpr SDL_FRect strip{0, 712, 1024, 56};
    check(SDL_SetRenderClipRect(&_renderer, nullptr));
    check(SDL_SetRenderDrawColor(&_renderer, 12, 18, 28, 255));
    check(SDL_RenderClear(&_renderer));
    if (_shared.resources) {
        if (auto image = loadingImage(*_shared.resources)) {
            ImageTexture texture(_renderer, *image, ImageSampling::Linear);
            texture.draw(0, 0, 1024, 768, ImageDrawMode::Opaque);
        }
    }
    check(SDL_RenderFillRect(&_renderer, &strip));
    const auto caption = _shared.content->catalogs().lookup(_shared.locale, "org.hackerelite.base:ui.load.progress");
    const auto text = prepareRemoteText(_shared.data, _assets.fonts, caption, RemoteTextStyle::Button,
                                        captionBounds, help.scene().referenceEnglish());
    RemoteTextPainter painter(_renderer, _assets.fonts, _assets.theme);
    painter.draw(text);
    check(SDL_SetRenderClipRect(&_renderer, nullptr));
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
