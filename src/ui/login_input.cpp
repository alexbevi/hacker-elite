// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_input.h"
#include "ui/legacy_text.h"

#include <algorithm>
#include <cmath>

namespace HackerElite {
namespace {
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}

LoginInput::LoginInput(SDL_Window &window, SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts,
                       ButtonManager &buttons, const Theme &theme, std::string locale, bool referenceEnglish)
    : _window(&window), _renderer(&renderer), _data(data), _fonts(&fonts), _buttons(&buttons),
      _locale(std::move(locale)), _reference(referenceEnglish), _background(theme.color("PasswordBoxBackground").rgb()),
      _foreground(theme.color("DefaultText").rgb()), _text(renderer, fonts.cascade(FontRole::Small)) {
    const auto name = buttons.get("userid_name"), code = buttons.get("userid_code");
    if (!name || !code) throw std::invalid_argument("Login input requires registered Name and Code fields");
    _fields[0] = prepare(name, name->caption);
    _fields[1] = prepare(code, code->caption);
}
LoginInput::~LoginInput() { *_alive = false; if (_active) SDL_StopTextInput(_window); }

std::unique_ptr<LoginInput::Field> LoginInput::prepare(const std::shared_ptr<Button> &button, std::string text) const {
    // Both legacy metrics and one shaped run already have this rendering byte ceiling.
    if (text.size() > 65536) throw std::runtime_error("Input exceeds the 65536-byte rendering limit");
    TextBuffer value(_data, std::move(text));
    if (std::any_of(value.text().begin(), value.text().end(), [](unsigned char c) { return c < 32 || c == 127 || c == '`'; })
        || splitTextLines(value.text()).size() != 1)
        throw std::runtime_error("Input contains a reserved or control character");
    const bool masked = button->id() == "userid_code";
    const std::string display = masked ? std::string(value.graphemes(), '*') : value.text();
    const bool legacy = _reference && std::all_of(display.begin(), display.end(), [](unsigned char c) { return c < 128; });
    auto result = std::make_unique<Field>(Field{button, std::move(value), legacy, {}, {}});
    if (legacy) {
        const auto &font = _fonts->get(FontRole::Small);
        if (masked) result->lines.push_back(display);
        else result->lines = wrapLegacyText(display, button->bounds.w, font);
        for (const auto &line : result->lines) {
            font.shapeRun(line, {TextDirection::LeftToRight, "Latn", "en"});
            font.layoutLegacy(line);
        }
    } else {
        auto bounds = button->bounds; bounds.x += 10; bounds.w -= 20;
        auto shaped = prepareTextLine(_data, display, _locale, button->id(), *_fonts, bounds, FontRole::Small);
        if (shaped.above + shaped.below > bounds.h) throw std::runtime_error("Input glyphs exceed the field height");
        result->shaped = std::move(shaped);
    }
    return result;
}

LoginInput::Field *LoginInput::focused() const {
    const auto button = _buttons->highlighted();
    if (!button || !_buttons->editable(button->id())) return nullptr;
    for (const auto &field : _fields) if (field->button == button && _buttons->contains(button)) return field.get();
    return nullptr;
}
bool LoginInput::edit(std::string_view id, TextBuffer value) { return replace(id, value.text()); }
bool LoginInput::replace(std::string_view id, std::string text) {
    for (auto &field : _fields) {
        if (field->button->id() != id || !_buttons->contains(field->button)) continue;
        try {
            auto staged = prepare(field->button, std::move(text));
            std::string caption = staged->value.text();
            field->button->caption.swap(caption);
            field = std::move(staged);
            _error.clear();
            return true;
        } catch (const std::exception &error) { _error = error.what(); return false; }
    }
    _error = "Input field is not registered";
    return false;
}

void LoginInput::synchronize() {
    const auto field = _windowFocused ? focused() : nullptr;
    const std::optional<std::string> desired = field ? std::optional<std::string>(field->button->id()) : std::nullopt;
    if (_active != desired) {
        if (_active) { check(SDL_StopTextInput(_window)); _active.reset(); }
        if (desired) {
            struct Properties {
                Properties() = default;
                Properties(const Properties &) = delete;
                Properties &operator=(const Properties &) = delete;
                SDL_PropertiesID id = SDL_CreateProperties();
                ~Properties() { SDL_DestroyProperties(id); }
            } properties;
            check(properties.id != 0);
            check(SDL_SetNumberProperty(properties.id, SDL_PROP_TEXTINPUT_TYPE_NUMBER,
                *desired == "userid_code" ? SDL_TEXTINPUT_TYPE_TEXT_PASSWORD_HIDDEN : SDL_TEXTINPUT_TYPE_TEXT_USERNAME));
            check(SDL_SetNumberProperty(properties.id, SDL_PROP_TEXTINPUT_CAPITALIZATION_NUMBER, SDL_CAPITALIZE_NONE));
            check(SDL_SetBooleanProperty(properties.id, SDL_PROP_TEXTINPUT_AUTOCORRECT_BOOLEAN, false));
            check(SDL_SetBooleanProperty(properties.id, SDL_PROP_TEXTINPUT_MULTILINE_BOOLEAN, false));
            check(SDL_StartTextInputWithProperties(_window, properties.id));
            _active = desired;
        }
    }
    if (field) {
        const auto &b = field->button->bounds;
        float left, top, right, bottom;
        check(SDL_RenderCoordinatesToWindow(_renderer, static_cast<float>(b.x), static_cast<float>(b.y), &left, &top));
        check(SDL_RenderCoordinatesToWindow(_renderer, static_cast<float>(b.x + b.w), static_cast<float>(b.y + b.h), &right, &bottom));
        const SDL_Rect area{static_cast<int>(std::floor(left)), static_cast<int>(std::floor(top)),
            static_cast<int>(std::ceil(right) - std::floor(left)), static_cast<int>(std::ceil(bottom) - std::floor(top))};
        check(SDL_SetTextInputArea(_window, &area, 0));
    }
}

bool LoginInput::event(const SDL_Event &event) {
    const auto window = SDL_GetWindowID(_window);
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == window && _windowFocused) {
        if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) {
            _buttons->activate("userid_proceed");
            return true; // Activation may destroy this session; do not synchronize after calling out.
        }
        if (event.key.key == SDLK_TAB) { _buttons->highlightNextEditable(); synchronize(); return true; }
        if (event.key.key == SDLK_BACKSPACE || event.key.key == SDLK_ESCAPE) {
            if (const auto field = focused()) {
                auto value = field->value;
                value.setCaret(value.graphemes());
                if (event.key.key == SDLK_BACKSPACE) value.erasePrevious();
                else value.replace(0, value.graphemes(), {});
                edit(field->button->id(), std::move(value)); synchronize(); return true;
            }
        }
        return false;
    }
    if (event.type == SDL_EVENT_TEXT_INPUT && event.text.windowID == window && _windowFocused) {
        if (const auto field = focused()) {
            if (event.text.text) {
                try {
                    auto value = field->value;
                    value.setCaret(value.graphemes()); value.insert(event.text.text);
                    edit(field->button->id(), std::move(value));
                } catch (const std::exception &error) { _error = error.what(); }
            }
            synchronize(); return true;
        }
        return false;
    }
    if (event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST && event.window.windowID == window) {
        if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) _windowFocused = false;
        else if (event.type == SDL_EVENT_WINDOW_FOCUS_GAINED) _windowFocused = true;
    }
    const auto alive = _alive;
    const bool handled = _buttons->event(*_renderer, event);
    if (*alive) synchronize();
    return handled;
}

void LoginInput::draw() {
    synchronize();
    const bool enabled = SDL_RenderClipEnabled(_renderer); SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Clip {
        SDL_Renderer *renderer; SDL_Rect previous; bool enabled;
        ~Clip() { SDL_SetRenderClipRect(renderer, enabled ? &previous : nullptr); }
    } restore{_renderer, previous, enabled};
    for (const auto &field : _fields) {
        if (!_buttons->contains(field->button)) continue;
        const auto &b = field->button->bounds;
        auto clip = b;
        if (enabled && !SDL_GetRectIntersection(&clip, &previous, &clip)) clip = {0, 0, 0, 0};
        check(SDL_SetRenderClipRect(_renderer, &clip));
        check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
        check(SDL_SetRenderDrawColor(_renderer, _background.r, _background.g, _background.b, 255));
        const SDL_FRect fill{static_cast<float>(b.x), static_cast<float>(b.y), static_cast<float>(b.w - (_reference ? 1 : 0)), static_cast<float>(b.h)};
        check(SDL_RenderFillRect(_renderer, &fill));
        if (_buttons->state(field->button) != ButtonState::Normal) {
            check(SDL_SetRenderDrawColor(_renderer, _foreground.r, _foreground.g, _foreground.b, 255));
            const SDL_FRect border{fill.x, fill.y, static_cast<float>(b.w), fill.h}; check(SDL_RenderRect(_renderer, &border));
        }
        if (field->legacy) {
            int baseline = b.y + 10;
            for (const auto &line : field->lines) { _text.drawLegacy(line, b.x + 10, baseline, _foreground); baseline += 15; }
        } else {
            const auto &box = *field->shaped; const auto &line = box.lines.front();
            const int x = line.rightToLeft ? box.bounds.x + box.bounds.w - line.right : box.bounds.x - line.left;
            const int baseline = b.y + (b.h - box.above - box.below) / 2 + box.above;
            _text.drawShaped(line.shaped.runs, x, baseline, _foreground);
        }
    }
}

} // namespace HackerElite
