// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/button_manager.h"
#include "i18n/text_buffer.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"
#include "ui/theme.h"

namespace HackerElite {

class LoginInput {
public:
    // Main thread. Window/renderer, fonts and manager outlive this input session.
    // Register Name/Code before construction; use replace() for programmatic field updates.
    LoginInput(SDL_Window &window, SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts,
               ButtonManager &buttons, const Theme &theme, std::string locale, bool referenceEnglish);
    ~LoginInput();
    LoginInput(const LoginInput &) = delete;
    LoginInput &operator=(const LoginInput &) = delete;
    bool event(const SDL_Event &event);
    void draw();
    bool replace(std::string_view id, std::string text);
    // Rejected edits preserve the value/frame. Diagnostics contain no entered text.
    const std::string &lastError() const { return _error; }

private:
    struct Field {
        std::shared_ptr<Button> button;
        TextBuffer value;
        bool legacy;
        std::vector<std::string> lines;
        std::optional<TextBox> shaped;
    };
    std::unique_ptr<Field> prepare(const std::shared_ptr<Button> &button, std::string text) const;
    Field *focused() const;
    void synchronize();
    bool edit(std::string_view id, TextBuffer value);
    SDL_Window *_window;
    SDL_Renderer *_renderer;
    IcuData _data;
    const FontSet *_fonts;
    ButtonManager *_buttons;
    std::string _locale;
    bool _reference;
    Rgb _background, _foreground;
    TextRenderer _text;
    std::array<std::unique_ptr<Field>, 2> _fields;
    std::optional<std::string> _active;
    bool _windowFocused = true;
    std::string _error;
    std::shared_ptr<bool> _alive = std::make_shared<bool>(true);
};

} // namespace HackerElite
