// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/text_input_owner.h"
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto ownerProperty = "hacker-elite.text-input.owner";
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
} // namespace
TextInputOwner::~TextInputOwner() { stop(); }
bool TextInputOwner::owns() const {
    return SDL_GetPointerProperty(SDL_GetWindowProperties(_window), ownerProperty, nullptr) == this &&
           SDL_TextInputActive(_window);
}
void TextInputOwner::trackCaret(const ButtonManager &buttons, std::function<bool()> eligible) {
    _buttons = &buttons;
    _caretEligible = std::move(eligible);
}
bool TextInputOwner::caretActive(SDL_Window &window, const ButtonManager &buttons) {
    const auto *owner = static_cast<const TextInputOwner *>(
        SDL_GetPointerProperty(SDL_GetWindowProperties(&window), ownerProperty, nullptr));
    return owner && owner->_buttons == &buttons && owner->owns() && owner->_caretEligible && owner->_caretEligible();
}
void TextInputOwner::start(SDL_PropertiesID properties) {
    const auto windowProperties = SDL_GetWindowProperties(_window);
    check(windowProperties != 0);
    check(SDL_ClearProperty(windowProperties, ownerProperty));
    if (SDL_TextInputActive(_window))
        check(SDL_StopTextInput(_window));
    check(SDL_StartTextInputWithProperties(_window, properties));
    if (!SDL_SetPointerProperty(windowProperties, ownerProperty, this)) {
        SDL_StopTextInput(_window);
        throw std::runtime_error(SDL_GetError());
    }
}
void TextInputOwner::stop() noexcept {
    const auto properties = SDL_GetWindowProperties(_window);
    if (properties && SDL_GetPointerProperty(properties, ownerProperty, nullptr) == this) {
        SDL_ClearProperty(properties, ownerProperty);
        SDL_StopTextInput(_window);
    }
}
void TextInputOwner::clearComposition() {
    if (owns())
        check(SDL_ClearComposition(_window));
}
} // namespace HackerElite
