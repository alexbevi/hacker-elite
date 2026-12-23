// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/scroll_bar.h"
#include "resources/image.h"
#include "resources/resources.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
void validateBounds(SDL_Rect bounds, int window) {
    if (bounds.w != 15 || bounds.h <= 30 || bounds.h > 16384 || window <= 0 ||
        std::int64_t(bounds.x) + bounds.w > std::numeric_limits<int>::max() ||
        std::int64_t(bounds.y) + bounds.h > std::numeric_limits<int>::max())
        throw std::invalid_argument("Scrollbar requires width 15, height 31..16384 and a positive window");
}
} // namespace
std::shared_ptr<const ScrollBarImages> loadScrollBarImages(const Resources &resources) {
    auto images = std::make_shared<ScrollBarImages>();
    constexpr std::array suffixes{"", "_h", "_c"};
    for (unsigned i = 0; i < 3; ++i)
        for (unsigned direction = 0; direction < 2; ++direction) {
            const auto path = std::string("graphics/") + (direction ? "down" : "up") + suffixes[i] + ".tif";
            (direction ? images->down : images->up)[i] =
                std::make_shared<const Image>(decodeTiff(resources.read(path), path));
        }
    return images;
}
struct ScrollBar::State {
    ButtonManager *buttons;
    SDL_Rect bounds;
    int window, count = 0, index = 0;
    std::shared_ptr<const ScrollBarImages> images;
    std::shared_ptr<const Callback> callback;
    std::vector<std::shared_ptr<Button>> controls;
    bool cancelled = false, dragging = false;
    State(ButtonManager &b, SDL_Rect area, int visible, std::shared_ptr<const ScrollBarImages> art, Callback changed)
        : buttons(&b), bounds(area), window(visible), images(std::move(art)),
          callback(changed ? std::make_shared<const Callback>(std::move(changed)) : nullptr) {}
    ~State() { cancel(); }
    bool active() const {
        return !cancelled && controls.size() == 3 &&
               std::ranges::all_of(controls, [&](const auto &b) { return buttons->contains(b); });
    }
    int limit() const { return std::max(0, count - window); }
    SDL_Rect thumb() const {
        const auto height = bounds.h - 30;
        const int extent =
            count ? static_cast<int>(std::min<long double>(height, height * (static_cast<long double>(window) / count)))
                  : height;
        const int top =
            count ? static_cast<int>(static_cast<long double>(index) / count * height + bounds.y + 15) : bounds.y + 15;
        return {bounds.x, top, bounds.w, extent};
    }
    void cancel() {
        cancelled = true;
        dragging = false;
        callback = {};
        for (const auto &b : controls)
            buttons->remove(b);
        controls.clear();
    }
    void change(int value) {
        index = std::clamp(value, 0, limit());
        // Retain the callable through retirement without allocating during notification.
        const auto notify = callback;
        if (notify)
            (*notify)(index);
    }
    void page() {
        const auto pointer = buttons->pointerPosition();
        if (!pointer)
            return;
        const auto area = thumb();
        if (pointer->y < area.y)
            change(std::max(0, index - window));
        else if (pointer->y > area.y + area.h) {
            const auto next = std::min<std::int64_t>(limit(), std::int64_t(index) + window);
            change(static_cast<int>(next));
        }
    }
};
ScrollBar::ScrollBar(ButtonManager &buttons, std::string name, SDL_Rect bounds, int windowSize,
                     std::shared_ptr<const ScrollBarImages> images, Callback changed, ScrollBarText text) {
    validateBounds(bounds, windowSize);
    if (name.empty() || name.size() > 128 || name.find('\0') != std::string::npos || !images)
        throw std::invalid_argument("Invalid scrollbar identity or images");
    for (const auto &group : {images->up, images->down})
        for (const auto &image : group) {
            if (!image)
                throw std::invalid_argument("Scrollbar requires all six arrow images");
            image->validate();
        }
    const std::array ids{"scrollup " + name, "scrollbar " + name, "scrolldown " + name};
    for (const auto &id : ids)
        if (buttons.get(id))
            throw std::runtime_error("Scrollbar control is already owned");
    const std::array tips{std::move(text.up), std::move(text.track), std::move(text.down)};
    for (const auto &tip : tips)
        buttons.validateTooltip(tip);
    _state = std::make_shared<State>(buttons, bounds, windowSize, std::move(images), std::move(changed));
    auto &s = *_state;
    std::weak_ptr<State> weak = _state;
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    const std::array areas{SDL_Rect{bounds.x, bounds.y, 15, 15}, SDL_Rect{bounds.x, bounds.y + 15, 15, bounds.h - 30},
                           SDL_Rect{bounds.x, bounds.y + bounds.h - 15, 15, 15}};
    s.controls.reserve(3);
    for (unsigned i = 0; i < ids.size(); ++i) {
        auto control = buttons.add(ids[i], areas[i]);
        s.controls.push_back(control);
        control->tooltip = tips[i];
    }
    s.controls[0]->on(PointerAction::Up, [weak](Button &) {
        if (auto s = weak.lock(); s && s->active() && s->index > 0)
            s->change(s->index - 1);
    });
    s.controls[2]->on(PointerAction::Up, [weak](Button &) {
        if (auto s = weak.lock(); s && s->active() && s->index < s->limit())
            s->change(s->index + 1);
    });
    s.controls[1]->on(PointerAction::Down, [weak](Button &) {
        if (auto s = weak.lock(); s && s->active()) {
            s->buttons->press(s->controls[1]);
            if (s->active())
                s->dragging = true;
        }
    });
    s.controls[1]->on(PointerAction::Up, [weak](Button &) {
        if (auto s = weak.lock(); s && s->active())
            s->page();
    });
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
ScrollBar::~ScrollBar() { cancel(); }
void ScrollBar::cancel() {
    if (_state)
        _state->cancel();
}
void ScrollBar::setIndex(int value) {
    auto s = _state;
    if (s->active())
        s->change(value);
}
void ScrollBar::setWindowSize(int count) {
    if (count <= 0) throw std::invalid_argument("Scrollbar window must be positive");
    const auto owner = _state;
    if (owner->active()) { owner->window = count; owner->change(owner->index); }
}
void ScrollBar::setNumItems(int count) {
    if (count < 0)
        throw std::invalid_argument("Scrollbar item count must be nonnegative");
    auto s = _state;
    if (!s->active())
        return;
    s->count = count;
    if (s->index > s->limit())
        s->change(s->limit());
}
void ScrollBar::publishRange(int count, int index) {
    if (count < 0 || index < 0 || index > std::max(0, count - _state->window))
        throw std::invalid_argument("Invalid published scroll range");
    if (!_state->active()) return;
    _state->count = count;
    _state->index = index;
}
int ScrollBar::index() const { return _state->index; }
SDL_Rect ScrollBar::thumbBounds() const { return _state->thumb(); }
const std::vector<std::shared_ptr<Button>> &ScrollBar::registrations() const { return _state->controls; }
void ScrollBar::event(SDL_Renderer &renderer, const SDL_Event &input) {
    auto s = _state;
    if (!s->active())
        return;
    const auto window = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    if (input.type == SDL_EVENT_WINDOW_FOCUS_LOST && input.window.windowID == window) {
        s->dragging = false;
        return;
    }
    if (input.type == SDL_EVENT_MOUSE_BUTTON_UP && input.button.windowID == window &&
        input.button.button == SDL_BUTTON_LEFT) {
        s->dragging = false;
        return;
    }
    if (input.type != SDL_EVENT_MOUSE_MOTION || input.motion.windowID != window || !s->dragging ||
        s->count <= s->window)
        return;
    auto event = input;
    check(SDL_ConvertEventToRenderCoordinates(&renderer, &event));
    const auto coordinate = [](float value) {
        const auto result = std::floor(static_cast<double>(value));
        if (!std::isfinite(result) || result < std::numeric_limits<int>::min() ||
            result > std::numeric_limits<int>::max())
            throw std::invalid_argument("Scrollbar pointer exceeds the logical pixel range");
        return result;
    };
    coordinate(event.motion.x);
    const auto y = coordinate(event.motion.y);
    const auto height = static_cast<long double>(s->bounds.h);
    const auto fraction = std::clamp((y - s->bounds.y) / height - s->thumb().h / height * .5L, 0.0L, 1.0L);
    s->change(static_cast<int>(fraction * s->count));
}
ScrollBarView::ScrollBarView(SDL_Renderer &renderer, const Theme &theme, const ScrollBar &bar)
    : _renderer(&renderer), _owner(bar._state), _backgrounds(renderer, theme),
      _border(theme.color("PanelBorder").rgb()) {
    if (!bar._state->active())
        throw std::invalid_argument("Scrollbar view requires an active owner");
    for (unsigned i = 0; i < 3; ++i) {
        _arrows[0][i] = std::make_unique<ImageTexture>(renderer, *bar._state->images->up[i]);
        _arrows[1][i] = std::make_unique<ImageTexture>(renderer, *bar._state->images->down[i]);
    }
}
void ScrollBarView::draw(const ScrollBar &bar) {
    auto s = _owner.lock();
    if (s != bar._state)
        throw std::invalid_argument("Scrollbar view requires its prepared owner");
    if (!s || !s->active())
        return;
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    SDL_BlendMode blend;
    check(SDL_GetRenderDrawBlendMode(_renderer, &blend));
    Uint8 red, green, blue, alpha;
    check(SDL_GetRenderDrawColor(_renderer, &red, &green, &blue, &alpha));
    struct Restore {
        SDL_Renderer *r;
        bool clipped;
        SDL_Rect rect;
        SDL_BlendMode blend;
        Uint8 red, green, blue, alpha;
        ~Restore() {
            SDL_SetRenderClipRect(r, clipped ? &rect : nullptr);
            SDL_SetRenderDrawBlendMode(r, blend);
            SDL_SetRenderDrawColor(r, red, green, blue, alpha);
        }
    } restore{_renderer, clipped, previous, blend, red, green, blue, alpha};
    const auto track = s->controls[1]->bounds;
    check(SDL_SetRenderClipRect(_renderer, &track));
    _backgrounds.panel(track);
    const auto thumb = s->thumb();
    if (thumb.h > 0)
        _backgrounds.button(thumb, ButtonState::Normal);
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer, _border.r, _border.g, _border.b, 255));
    const SDL_FRect frame{static_cast<float>(track.x), static_cast<float>(track.y), static_cast<float>(track.w - 1),
                          static_cast<float>(track.h - 1)};
    check(SDL_RenderRect(_renderer, &frame));
    for (unsigned i = 0; i < 2; ++i) {
        const auto control = s->controls[i ? 2 : 0];
        const auto state = s->buttons->state(control);
        check(SDL_SetRenderClipRect(_renderer, &control->bounds));
        _arrows[i][state == ButtonState::Pressed       ? 2
                   : state == ButtonState::Highlighted ? 1
                                                       : 0]
            ->draw(control->bounds.x, control->bounds.y, ImageDrawMode::Opaque);
    }
}
} // namespace HackerElite
