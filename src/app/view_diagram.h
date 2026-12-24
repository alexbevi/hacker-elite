// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_canvas.h"

namespace HackerElite {
class ViewDiagram {
public:
    explicit ViewDiagram(ViewCanvas &frame) : _frame(frame) {}
    std::vector<ScriptHostFunction> bindings(bool initial);
    int row(const Button &button) const;
    void draw(std::uint32_t now);
    bool animating() const { return !_lines.empty(); }

private:
    struct Icon {
        std::array<std::shared_ptr<ImageTexture>, 3> images;
        ImageDrawMode mode;
    };
    struct Line {
        SDL_Point from, to;
        Rgb color;
        int period, length, offset, interval;
        void draw(SDL_Renderer &renderer, std::uint32_t now) const;
    };
    struct Node {
        std::shared_ptr<Button> button;
        const Icon *icon = nullptr;
        int row = 0;
    };
    using Args = std::span<const ScriptValue>;
    void load(Args args);
    void label(Args args);

    ViewCanvas &_frame;
    std::size_t _bytes = 0, _textures = 0;
    std::map<std::string, Icon> _icons;
    std::map<std::string, Node> _nodes;
    std::vector<Line> _lines;
    std::vector<RemoteText> _labels;
};
}
