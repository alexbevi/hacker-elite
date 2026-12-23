// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_canvas.h"
#include "ui/scroll_text.h"

namespace HackerElite {
class ViewList {
public:
    struct Model {
        int count;
        bool hasSelection, selectionChanged;
        std::function<bool(int)> selected;
        std::function<std::optional<CatalogSelection>(int, std::string_view)> cell;
    };
    using Dispatch = std::function<void(const std::string &, int)>;

    ViewList(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
             std::string target, Dispatch dispatch);
    void compose(const std::string &state, const std::string &address, const Model &model, std::uint32_t now);
    void draw();
    void event(const SDL_Event &event);
    void update(std::uint32_t now);
    bool animating() const;
    const auto &registrations() const { return _registrations; }

private:
    struct Line {
        RemoteText text;
        std::uint8_t opacity;
    };
    struct Row {
        std::string caption;
        std::shared_ptr<ImageTexture> background;
        Rgb border;
        std::vector<Line> lines;
    };
    struct Reveal {
        CaptionReveal caption;
        WrappedTextInput shown;
    };
    struct Batch;
    void layoutBindings(std::vector<ScriptHostFunction> &host);
    void drawRows();
    ViewCanvas _canvas;
    Dispatch _dispatch;
    std::vector<std::shared_ptr<Button>> _registrations, _slots;
    std::vector<SDL_Rect> _bounds;
    std::vector<Row> _rows;
    using Gradients = std::map<std::pair<std::string, std::string>, std::shared_ptr<ImageTexture>>;
    Gradients _gradients;
    std::unique_ptr<ScrollBar> _scroll;
    std::unique_ptr<ScrollBarView> _rail;
    std::unique_ptr<ScrollText> _document;
    std::unique_ptr<Reveal> _reveal;
    int _count = 0, _offset = 0;
    std::uint32_t _now = 0;
};
} // namespace HackerElite
