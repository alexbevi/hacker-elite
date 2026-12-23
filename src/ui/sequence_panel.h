// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/button_manager.h"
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
    void progress(std::string id, std::string tooltip, SDL_Rect bounds, std::uint32_t duration);
    int width(std::string_view id) const;
    void visible(bool value) { _visible = value; }
    void publish(ButtonManager &buttons, SequencePanel next, std::uint32_t now);
    void update(ButtonManager &buttons, std::uint32_t now);
    void draw(const ButtonManager &buttons, ButtonBackgrounds &backgrounds, RemoteTextPainter &text) const;
    bool animating() const { return _visible && _bar && _bar->resizing; }
    void stop() { if (_bar) _bar->resizing = false; }

private:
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
    bool _visible = true;
};
} // namespace HackerElite
