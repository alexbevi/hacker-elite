// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/button_manager.h"
#include "i18n/text_buffer.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"
#include "ui/theme.h"
#include "ui/message_box.h"

namespace HackerElite {

class LoginInput {
public:
    // Main thread. Window/renderer, fonts, manager and message box outlive this session.
    // Register Name/Code before construction; use replace() for programmatic field updates.
    LoginInput(SDL_Window &window, SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts,
               ButtonManager &buttons, MessageBox &messages, const CatalogSet &catalogs,
               const Theme &theme, std::string locale, bool referenceEnglish);
    ~LoginInput();
    LoginInput(const LoginInput &) = delete;
    LoginInput &operator=(const LoginInput &) = delete;
    bool event(const SDL_Event &event);
    // Current whole wall-clock seconds; the shared manager retains the native deadline.
    void draw(std::int64_t now);
    bool animating() const;
    bool replace(std::string_view id, std::string text);
    // Rejected edits preserve the value/frame. Diagnostics contain no entered text.
    const std::string &lastError() const { return _error; }

private:
    struct Field {
        std::shared_ptr<Button> button;
        TextBuffer value;
        bool legacy;
        std::vector<std::string> lines;
        std::vector<std::string> cursorLines;
        std::optional<TextBox> shaped;
    };
    struct Composition {
        std::shared_ptr<Button> button;
        std::unique_ptr<Field> preview;
        std::size_t first = 0, cursor = 0, last = 0;
    };
    std::unique_ptr<Field> prepare(const std::shared_ptr<Button> &button, std::string text, bool composition = false) const;
    Field *focused() const;
    void synchronize();
    void cancelComposition();
    void composition(const SDL_TextEditingEvent &event, const Field &field);
    void reject(std::string diagnostic);
    int caretX(const Field &field, std::size_t offset) const;
    int originX(const Field &field) const;
    int baseline(const Field &field) const;
    void decorate(const Field &field, const Composition &composition);
    bool edit(std::string_view id, TextBuffer value);
    SDL_Window *_window;
    SDL_Renderer *_renderer;
    IcuData _data;
    const FontSet *_fonts;
    ButtonManager *_buttons;
    MessageBox *_messages;
    CatalogSelection _rejectionTitle, _rejectionBody;
    std::string _locale;
    bool _reference;
    Rgb _background, _foreground;
    TextRenderer _text;
    std::array<std::unique_ptr<Field>, 2> _fields;
    std::optional<std::string> _active;
    std::optional<Composition> _composition;
    bool _windowFocused = true;
    std::string _error;
    std::shared_ptr<bool> _alive = std::make_shared<bool>(true);
};

} // namespace HackerElite
