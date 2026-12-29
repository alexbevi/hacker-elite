// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/button_manager.h"
#include "ui/caption_reveal.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"
#include "ui/theme.h"
#include "ui/tooltip_layout.h"

namespace HackerElite {

// CPU state owned by ButtonManager. The manager and fonts outlive this service.
class Tooltip {
public:
    Tooltip(ButtonManager &buttons, const IcuData &data, const FontSet &fonts,
            std::string locale, TooltipLayout layout, bool referenceEnglish);
    Tooltip(const Tooltip &) = delete;
    Tooltip &operator=(const Tooltip &) = delete;

private:
    friend class ButtonManager;
    friend class TooltipView;
    struct Presentation {
        SDL_Rect bounds;
        std::vector<std::string> legacy;
        std::optional<TextBox> shaped;
    };
    Presentation prepare(std::string text) const;
    Presentation prefix(const Presentation &full, std::string text) const;
    void request(std::string text, std::uint32_t now);
    void update(std::uint32_t now, bool enabled);
    void reset();
    bool active() const;
    ButtonManager *_buttons;
    IcuData _data;
    const FontSet *_fonts;
    std::string _locale;
    TooltipLayout _layout;
    bool _reference;
    std::shared_ptr<Button> _button;
    CaptionReveal _caption;
    Presentation _full, _shown;
    std::uint32_t _start = 0;
    bool _newTarget = false;
};

class TooltipView {
public:
    // Main thread. Renderer/fonts outlive this glyph cache; the manager stays CPU-only.
    TooltipView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    // Draw after the scene clear and before controls/dialogs; restores the previous clip.
    void draw(const ButtonManager &buttons);

private:
    SDL_Renderer *_renderer;
    Rgb _background, _foreground;
    TextRenderer _text;
};

} // namespace HackerElite
