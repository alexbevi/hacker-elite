// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/remote_text.h"
#include "ui/scroll_bar.h"
#include "resources/resources.h"

namespace HackerElite {
class ScrollText {
public:
    // Renderer, ICU, fonts and controls outlive this read-only text view.
    ScrollText(SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts, const Theme &theme,
               ButtonManager &buttons, const Resources &resources, std::string name, SDL_Rect bounds,
               CatalogSelection text, bool referenceEnglish, ScrollBarText tips);
    ~ScrollText();
    ScrollText(const ScrollText &) = delete;
    ScrollText &operator=(const ScrollText &) = delete;
    void event(const SDL_Event &event);
    void draw();
    void cancel();
    std::vector<std::shared_ptr<Button>> registrations() const;

private:
    SDL_Renderer *_renderer;
    ButtonManager *_buttons;
    std::shared_ptr<Button> _control;
    SDL_Rect _bounds;
    std::vector<std::string> _lines;
    std::optional<TextBox> _shaped;
    TextRenderer _text;
    ButtonBackgrounds _backgrounds;
    Rgb _color, _highlight, _pressed;
    std::unique_ptr<ScrollBar> _scroll;
    std::unique_ptr<ScrollBarView> _view;
};
} // namespace HackerElite
