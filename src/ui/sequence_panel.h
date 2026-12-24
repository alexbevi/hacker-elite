// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/button_manager.h"
#include "ui/caption_reveal.h"
#include "ui/remote_text.h"

namespace HackerElite {
class ButtonBackgrounds;

class SequencePanel {
public:
    struct Label {
        std::string id;
        RemoteText text;
        std::string tooltip;
    };
    void add(std::string id, RemoteText text);
    Label &label(std::string_view id);
    void setText(Label &label, RemoteText text);
    void reveal(const IcuData &data, std::string id, CatalogSelection message, RemoteText target,
                std::uint32_t now, std::uint32_t duration);
    void progress(std::string id, std::string tooltip, SDL_Rect bounds, std::uint32_t duration);
    int width(std::string_view id) const;
    void visible(bool value) { _visible = value; }
    void publish(ButtonManager &buttons, SequencePanel next, std::uint32_t now);
    void update(ButtonManager &buttons, const IcuData &data, const FontSet &fonts, std::uint32_t now);
    void draw(const ButtonManager &buttons, ButtonBackgrounds &backgrounds, RemoteTextPainter &text) const;
    bool animating() const { return _visible && (_reveal || (_bar && _bar->resizing)); }
    void stop() {
        _reveal.reset();
        if (_bar) _bar->resizing = false;
    }

private:
    struct Reveal {
        std::string id;
        CatalogSelection message;
        RemoteText target;
        CaptionReveal caption;
    };
    struct Bar {
        std::string id, tooltip;
        SDL_Rect bounds;
        std::uint32_t duration;
        std::optional<std::uint32_t> start;
        int width = 0;
        bool resizing = true;
    };
    void validate(std::string_view id) const;
    std::vector<Label> _labels;
    std::optional<Bar> _bar;
    // A staged panel can replace the reveal. Only the published panel advances it.
    std::shared_ptr<Reveal> _reveal;
    bool _visible = true;
};
} // namespace HackerElite
