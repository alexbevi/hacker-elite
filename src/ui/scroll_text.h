// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/remote_text.h"
#include "ui/scroll_bar.h"
#include "resources/resources.h"
#include "ui/wrapped_text.h"

namespace HackerElite {
struct ScrollTextOptions {
    bool editable = false;
    bool panelBackground = false;
};
enum class TextPublication { Committed, Preview, Reveal, StartReveal };
class ScrollText {
public:
    // Renderer, ICU, fonts and controls outlive this text view.
    ScrollText(SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts, const Theme &theme,
               ButtonManager &buttons, const Resources &resources, std::string name, SDL_Rect bounds,
               WrappedTextInput text, ScrollBarText tips, ScrollTextOptions options = {});
    ~ScrollText();
    ScrollText(const ScrollText &) = delete;
    ScrollText &operator=(const ScrollText &) = delete;
    void event(const SDL_Event &event);
    void draw();
    // Prepare before publication. Preview leaves the caption intact. Reveal keeps the scroll range.
    void setText(WrappedTextInput text, TextPublication publication = TextPublication::Committed);
    int rangeLines() const;
    int lineHeight() const { return _layout.lineHeight; }
    bool measured() const { return _layout.shaped.has_value(); }
    void setRange(int count, int window);
    int scrollIndex() const;
    void scrollToLine(int index);
    void scrollToTop() { scrollToLine(0); }
    void restorePreview();
    SDL_Point caret(std::size_t byteOffset) const;
    void decorate(std::size_t first, std::size_t cursor, std::size_t last);
    void cancel();
    std::vector<std::shared_ptr<Button>> registrations() const;

private:
    SDL_Renderer *_renderer;
    ButtonManager *_buttons;
    std::shared_ptr<Button> _control;
    SDL_Rect _bounds;
    const IcuData *_data;
    const FontSet *_fonts;
    bool _reference, _editable;
    WrappedText _layout;
    struct Preview {
        WrappedText layout;
        int count, window, index;
    };
    std::optional<Preview> _committed;
    int _count = 0, _window = 1;
    TextRenderer _text;
    ButtonBackgrounds _backgrounds;
    Rgb _color, _highlight, _pressed;
    std::optional<Rgb> _panelBorder;
    std::unique_ptr<ScrollBar> _scroll;
    std::unique_ptr<ScrollBarView> _view;
};
} // namespace HackerElite
