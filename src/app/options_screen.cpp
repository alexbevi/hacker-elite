// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/options_screen.h"

#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect panel{258, 260, 508, 248};
constexpr int buttonHeight = 15;
constexpr SDL_Rect title{panel.x + 3, panel.y + 3, panel.w - 6, buttonHeight};
constexpr int firstRow = 299, rowStep = 33;
constexpr int footerY = panel.y + panel.h - buttonHeight - 3;
constexpr int footerWidth = (title.w - 2) / 2;
constexpr SDL_Rect valueBounds(int y) { return {552, y, 144, buttonHeight}; }
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
}

OptionsScreen::OptionsScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, PreferenceValues initial)
    : messages(shared.data, buttons, shared.assets->fonts, shared.content->catalogs(), shared.locale, 1024, 768,
               shared.localized),
      _renderer(renderer), _shared(shared), _values(initial), _backgrounds(renderer, shared.assets->theme),
      _text(renderer, shared.assets->fonts, shared.assets->theme),
      _messageView(renderer, shared.assets->fonts, shared.assets->theme),
      _border(shared.assets->theme.color("PanelBorder").rgb()) {
    _labels.push_back(label("title", title, RemoteTextStyle::Button));
    constexpr std::array rows{"resolution", "font-size", "button-animation", "music-enabled", "sound-enabled"};
    for (std::size_t i = 0; i < rows.size(); ++i)
        _labels.push_back(label(rows[i], {280, firstRow + static_cast<int>(i) * rowStep, 225, buttonHeight}, RemoteTextStyle::Subtitle));

    const auto cycle = [&](const std::string &id, int y, unsigned OptionsPreferences::*value,
                           std::vector<RemoteText> labels) {
        const auto count = static_cast<unsigned>(labels.size());
        add(id + ".previous", {526, y, 24, buttonHeight}, "previous", [this, id, value, count](Button &) {
            const auto next = (_values.options.*value + count - 1) % count;
            select(id, next);
            _values.options.*value = next;
        });
        add(id, valueBounds(y), {}, {}).labels = std::move(labels);
        select(id, _values.options.*value);
        add(id + ".next", {698, y, 24, buttonHeight}, "next", [this, id, value, count](Button &) {
            const auto next = (_values.options.*value + 1) % count;
            select(id, next);
            _values.options.*value = next;
        });
    };
    std::vector<RemoteText> resolutions;
    for (const auto [width, height] : windowResolutions) {
        const auto resolution = shared.content->catalogs().format(shared.locale,
            "org.hackerelite.base:options.resolution-value",
            {{"width", std::to_string(width)}, {"height", std::to_string(height)}});
        resolutions.push_back(prepareRemoteText(shared.data, shared.assets->fonts, resolution, RemoteTextStyle::Button,
            valueBounds(firstRow), !shared.localized && shared.locale == "en"));
    }
    cycle("options.resolution", firstRow, &OptionsPreferences::resolution, std::move(resolutions));
    std::vector<RemoteText> fonts;
    for (auto key : {"small", "standard", "large"})
        fonts.push_back(label(key, valueBounds(firstRow + rowStep), RemoteTextStyle::Button));
    cycle("options.font-size", firstRow + rowStep, &OptionsPreferences::fontSize, std::move(fonts));
    const auto toggle = [&](const std::string &id, int row, bool &value) {
        const auto bounds = valueBounds(firstRow + row * rowStep);
        auto &control = add(id, bounds, {}, [this, id, &value](Button &) {
            select(id, !value);
            value = !value;
        });
        control.labels = {label("off", bounds, RemoteTextStyle::Button), label("on", bounds, RemoteTextStyle::Button)};
        select(id, value);
    };
    toggle("options.button-animation", 2, _values.options.buttonAnimation);
    toggle("options.music-enabled", 3, _values.audio.musicEnabled);
    toggle("options.sound-enabled", 4, _values.options.soundEnabled);
    add("options.cancel", {title.x, footerY, footerWidth, buttonHeight}, "cancel",
        [this](Button &) { _request = Request::Cancel; });
    add("options.apply", {title.x + footerWidth + 2, footerY, footerWidth, buttonHeight}, "apply",
        [this](Button &) { _request = Request::Apply; });
}

RemoteText OptionsScreen::label(std::string_view key, SDL_Rect bounds, RemoteTextStyle style) const {
    const auto selected = _shared.content->catalogs().lookup(_shared.locale,
        "org.hackerelite.base:options." + std::string(key));
    return prepareRemoteText(_shared.data, _shared.assets->fonts, selected, style, bounds,
        !_shared.localized && _shared.locale == "en");
}

OptionsScreen::Control &OptionsScreen::add(std::string id, SDL_Rect bounds, std::string_view key,
                                          Button::Callback action) {
    auto button = buttons.add(std::move(id), bounds);
    if (action)
        button->on(PointerAction::Up, std::move(action));
    else
        for (auto type : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            button->on(type, {});
    auto &control = _controls.emplace_back(Control{std::move(button), {}});
    if (!key.empty()) {
        control.labels.push_back(label(key, bounds, RemoteTextStyle::Button));
        control.button->caption = control.labels.front().text;
    }
    return control;
}

void OptionsScreen::select(std::string_view id, unsigned index) {
    const auto control = std::ranges::find_if(_controls, [id](const auto &entry) { return entry.button->id() == id; });
    control->button->caption = control->labels.at(index).text;
    control->selected = index;
}

void OptionsScreen::event(const SDL_Event &event) {
    if (!messages.visible() && event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&_renderer))) {
        if (event.key.key == SDLK_ESCAPE) _request = Request::Cancel;
        if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) _request = Request::Apply;
    }
    buttons.event(_renderer, event);
}

void OptionsScreen::update(std::uint32_t now) { messages.update(now); }

void OptionsScreen::draw() {
    check(SDL_SetRenderClipRect(&_renderer, nullptr));
    check(SDL_SetRenderDrawColor(&_renderer, 0, 0, 0, 255));
    check(SDL_RenderClear(&_renderer));
    _backgrounds.panel(panel);
    check(SDL_SetRenderDrawBlendMode(&_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(&_renderer, _border.r, _border.g, _border.b, 255));
    const SDL_FRect frame{float(panel.x), float(panel.y), float(panel.w), float(panel.h)};
    check(SDL_RenderRect(&_renderer, &frame));
    _backgrounds.button(title, ButtonState::Normal);
    for (const auto &label : _labels)
        _text.draw(label);
    for (const auto &control : _controls) {
        _backgrounds.button(control.button->bounds, buttons.state(control.button));
        _text.draw(control.labels[control.selected]);
    }
    _messageView.draw(messages);
}

std::optional<OptionsScreen::Request> OptionsScreen::takeRequest() { return std::exchange(_request, {}); }

} // namespace HackerElite
