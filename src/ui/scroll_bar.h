// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/button_background.h"
#include <functional>

namespace HackerElite {
class Resources;
struct ScrollBarImages {
    std::array<std::shared_ptr<const Image>, 3> up, down;
};
std::shared_ptr<const ScrollBarImages> loadScrollBarImages(const Resources &resources);
struct ScrollBarText {
    // Already resolved by the caller's selected catalog provider.
    std::string up, track, down;
};
class ScrollBar {
public:
    using Callback = std::function<void(int)>;
    // Shared controls outlive this widget. Images are retained; callbacks may retire it.
    ScrollBar(ButtonManager &buttons, std::string name, SDL_Rect bounds, int windowSize,
              std::shared_ptr<const ScrollBarImages> images, Callback changed = {}, ScrollBarText text = {});
    ~ScrollBar();
    ScrollBar(const ScrollBar &) = delete;
    ScrollBar &operator=(const ScrollBar &) = delete;
    void setNumItems(int count);
    void publishRange(int count, int index);
    void setWindowSize(int count);
    // Bounded source adapter: notify even if the clamped index is unchanged.
    void setIndex(int index);
    int index() const;
    SDL_Rect thumbBounds() const;
    // Observe before shared ButtonManager dispatch; this never dispatches controls itself.
    // Release/focus loss ends a grab. Motion may continue outside the track/viewport.
    void event(SDL_Renderer &renderer, const SDL_Event &event);
    void cancel();
    const std::vector<std::shared_ptr<Button>> &registrations() const;

private:
    friend class ScrollBarView;
    struct State;
    std::shared_ptr<State> _state;
};
class ScrollBarView {
public:
    // Renderer outlives the textures. CPU image bytes are copied during preparation.
    ScrollBarView(SDL_Renderer &renderer, const Theme &theme, const ScrollBar &bar);
    void draw(const ScrollBar &bar);

private:
    SDL_Renderer *_renderer;
    std::weak_ptr<ScrollBar::State> _owner;
    ButtonBackgrounds _backgrounds;
    std::array<std::array<std::unique_ptr<ImageTexture>, 3>, 2> _arrows;
    Rgb _border;
};
} // namespace HackerElite
