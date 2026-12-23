// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/scroll_bar.h"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <limits>

using namespace HackerElite;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F call) {
    try {
        call();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected scrollbar rejection");
}
bool same(SDL_Rect a, SDL_Rect b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }
std::shared_ptr<const ScrollBarImages> images() {
    auto value = std::make_shared<ScrollBarImages>();
    for (unsigned direction = 0; direction < 2; ++direction)
        for (unsigned state = 0; state < 3; ++state) {
            Image image{15, 15, {}};
            for (unsigned i = 0; i < 225; ++i)
                image.rgba.insert(image.rgba.end(), {static_cast<Uint8>(40 + direction * 100 + state * 20),
                                                     static_cast<Uint8>(60 + state * 20), 80, 255});
            (direction ? value->down : value->up)[state] = std::make_shared<const Image>(std::move(image));
        }
    return value;
}
void run() {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Scrollbar contracts", 640, 480, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 640, 480, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    auto art = images();
    Theme theme;
    theme.load(
        "NAME: Authored scrollbar\nAUTHOR: Tests\nCOMMENT: Solid palettes\nPanelBackgroundA 0.1 0.2 "
        "0.3\nPanelBackgroundB 0.1 0.2 0.3\nButtonNormalA 0.4 0.5 0.6\nButtonNormalB 0.4 0.5 0.6\nPanelBorder 1 0 0\n");
    const auto event = [&](Uint32 type, int x, int y, Uint8 button = SDL_BUTTON_LEFT) {
        SDL_Event e{};
        e.type = type;
        if (type == SDL_EVENT_MOUSE_MOTION) {
            e.motion.windowID = SDL_GetWindowID(window.get());
            check(SDL_RenderCoordinatesToWindow(renderer.get(), x, y, &e.motion.x, &e.motion.y));
        } else {
            e.button.windowID = SDL_GetWindowID(window.get());
            e.button.button = button;
            check(SDL_RenderCoordinatesToWindow(renderer.get(), x, y, &e.button.x, &e.button.y));
        }
        return e;
    };
    {
        ButtonManager buttons;
        std::vector<int> changed;
        auto foreign = buttons.add("other", {70, 20, 20, 20});
        buttons.highlight(foreign);
        buttons.requestTooltip("kept", 0);
        ScrollBar bar(buttons, "fixture", {20, 10, 15, 200}, 10, art, [&](int value) { changed.push_back(value); },
                      {"Up selected", "Track selected", "Down selected"});
        require(buttons.highlighted() == foreign && buttons.tooltip() == "kept",
                "Scrollbar preparation reset shared interaction");
        require(same(buttons.get("scrollbar fixture")->bounds, {20, 25, 15, 170}) &&
                    buttons.get("scrollup fixture")->tooltip == "Up selected",
                "Scrollbar source geometry or caller text differs");
        bar.setNumItems(12);
        buttons.activate("scrollup fixture");
        require(changed.empty(), "Top arrow notified without a step");
        for (unsigned i = 0; i < 4; ++i)
            buttons.activate("scrolldown fixture");
        require(bar.index() == 2 && changed == std::vector<int>{1, 2},
                "Arrow steps escaped bounds or notified at the bottom");
        buttons.activate("scrollup fixture");
        bar.setNumItems(4);
        require(bar.index() == 0 && changed.back() == 0, "Shrinking a list did not notify its clamp");
        const auto notices = changed.size();
        bar.setNumItems(0);
        bar.setNumItems(5);
        require(changed.size() == notices && same(bar.thumbBounds(), {20, 25, 15, 170}),
                "Empty/short source list changed its index or full-track thumb");
        bar.setNumItems(40);
        require(same(bar.thumbBounds(), {20, 25, 15, 42}), "Native thumb ratio differs");
        buttons.activate("scrolldown fixture");
        require(same(bar.thumbBounds(), {20, 29, 15, 42}), "Native thumb position/truncation differs");
        bar.setIndex(0);
        const auto notified = changed.size();
        bar.setIndex(-1);
        require(changed.size() == notified + 1 && changed.back() == 0,
                "Bounded setIndex did not preserve source notification semantics");
        bar.publishRange(12, 2);
        rejects([&] { bar.publishRange(11, 2); });
        require(bar.index() == 2 && changed.size() == notified + 1,
                "Publishing a view range dispatched input or accepted an invalid position");
        bar.publishRange(40, 0);
        int presses = 0;
        buttons.setPressFeedback([&] { ++presses; });
        const auto dispatch = [&](const SDL_Event &e) {
            bar.event(*renderer, e);
            buttons.event(*renderer, e);
        };
        dispatch(event(SDL_EVENT_MOUSE_BUTTON_UP, 25, 67));
        require(bar.index() == 0, "Exact thumb bottom paged");
        dispatch(event(SDL_EVENT_MOUSE_BUTTON_UP, 25, 68));
        require(bar.index() == 10, "Below-thumb release did not page by window size");
        dispatch(event(SDL_EVENT_MOUSE_BUTTON_UP, 25, 26));
        require(bar.index() == 0, "Above-thumb release did not page upward");
        dispatch(event(SDL_EVENT_MOUSE_BUTTON_DOWN, 25, 30));
        require(buttons.state(buttons.get("scrollbar fixture")) == ButtonState::Pressed && presses == 1,
                "Track press skipped shared feedback");
        dispatch(event(SDL_EVENT_MOUSE_MOTION, 25, 100));
        require(bar.index() == 13, "Centered native drag differs");
        dispatch(event(SDL_EVENT_MOUSE_MOTION, 500, 500));
        require(bar.index() == 30, "Drag did not continue outside the track");
        dispatch(event(SDL_EVENT_MOUSE_BUTTON_UP, 500, 500));
        dispatch(event(SDL_EVENT_MOUSE_MOTION, 25, 25));
        require(bar.index() == 30, "Release outside the track retained its grab");
        dispatch(event(SDL_EVENT_MOUSE_BUTTON_DOWN, 25, 30));
        auto right = event(SDL_EVENT_MOUSE_BUTTON_UP, 25, 30, SDL_BUTTON_RIGHT);
        dispatch(right);
        auto alien = event(SDL_EVENT_MOUSE_BUTTON_UP, 25, 30);
        alien.button.windowID += 100;
        dispatch(alien);
        dispatch(event(SDL_EVENT_MOUSE_MOTION, 0, 0));
        require(bar.index() == 0, "Right/foreign release incorrectly ended a grab");
        SDL_Event focus{};
        focus.type = SDL_EVENT_WINDOW_FOCUS_LOST;
        focus.window.windowID = SDL_GetWindowID(window.get());
        bar.event(*renderer, focus);
        dispatch(event(SDL_EVENT_MOUSE_MOTION, 500, 500));
        require(bar.index() == 0, "Focus loss retained a stale grab");
        dispatch(event(SDL_EVENT_MOUSE_BUTTON_DOWN, 25, 30));
        bool released = false;
        foreign->on(PointerAction::Up, [&](Button &) {
            const auto before = bar.index();
            bar.event(*renderer, event(SDL_EVENT_MOUSE_MOTION, 500, 500));
            released = bar.index() == before;
        });
        dispatch(event(SDL_EVENT_MOUSE_BUTTON_UP, 75, 25));
        require(released, "Grab was not cleared before release-position callback dispatch");
        bar.setNumItems(std::numeric_limits<int>::max());
        bar.setIndex(std::numeric_limits<int>::max());
        require(bar.index() == std::numeric_limits<int>::max() - 10 && bar.thumbBounds().h == 0,
                "Large list arithmetic overflowed or invented a minimum thumb");
        rejects([&] { bar.setNumItems(-1); });
        require(bar.index() == std::numeric_limits<int>::max() - 10, "Rejected count mutated the index");
        bar.setNumItems(0);
        require(bar.index() == 0, "Large-to-empty clamp failed");
        auto controls = bar.registrations();
        bar.cancel();
        auto replacement = std::make_unique<ScrollBar>(buttons, "fixture", SDL_Rect{20, 10, 15, 200}, 10, art);
        bar.cancel();
        require(buttons.contains(foreign) && buttons.get("scrollbar fixture") != controls[1],
                "Old retirement removed replacement or foreign controls");
    }
    {
        ButtonManager buttons;
        auto foreign = buttons.add("scrollbar collision", {1, 1, 2, 2});
        buttons.press(foreign);
        rejects([&] { ScrollBar bar(buttons, "collision", {20, 10, 15, 200}, 10, art); });
        require(buttons.get("scrollbar collision") == foreign && buttons.state(foreign) == ButtonState::Pressed &&
                    !buttons.get("scrollup collision"),
                "Failed preparation changed foreign controls");
        for (const auto bounds : {SDL_Rect{20, 10, 14, 200}, SDL_Rect{20, 10, 15, 30}, SDL_Rect{20, 10, 15, 16385},
                                  SDL_Rect{20, std::numeric_limits<int>::max(), 15, 200}})
            rejects([&] { ScrollBar bar(buttons, "bad", bounds, 10, art); });
        rejects([&] { ScrollBar bar(buttons, "bad", {20, 10, 15, 200}, 0, art); });
        auto bad = std::make_shared<ScrollBarImages>(*art);
        bad->down[2].reset();
        rejects([&] { ScrollBar bar(buttons, "bad", {20, 10, 15, 200}, 10, bad); });
        bad->down[2] = std::make_shared<const Image>(Image{15, 15, {}});
        rejects([&] { ScrollBar bar(buttons, "bad", {20, 10, 15, 200}, 10, bad); });
        require(buttons.contains(foreign) && !buttons.get("scrollup bad"),
                "Invalid images/geometry published controls");
        ScrollBar huge(buttons, "large-window", {20, 10, 15, 200}, std::numeric_limits<int>::max(), art);
        huge.setNumItems(1);
        require(same(huge.thumbBounds(), {20, 25, 15, 170}), "Large window-to-count ratio overflowed before clamping");
    }
    for (const auto mode : {0, 1, 2, 3}) {
        ButtonManager buttons;
        auto foreign = buttons.add("other", {70, 20, 20, 20});
        std::unique_ptr<ScrollBar> bar;
        int calls = 0;
        bar = std::make_unique<ScrollBar>(buttons, "retire", SDL_Rect{20, 10, 15, 200}, 10, art, [&](int) {
            ++calls;
            bar.reset();
        });
        bar->setNumItems(40);
        if (mode == 0)
            buttons.activate("scrolldown retire");
        else if (mode == 1)
            bar->setIndex(5);
        else if (mode == 2) {
            buttons.setPressFeedback([&] { bar.reset(); });
            auto e = event(SDL_EVENT_MOUSE_BUTTON_DOWN, 25, 30);
            bar->event(*renderer, e);
            buttons.event(*renderer, e);
        } else {
            bar.reset();
            bool destroy = false;
            bar = std::make_unique<ScrollBar>(buttons, "retire", SDL_Rect{20, 10, 15, 200}, 10, art, [&](int) {
                ++calls;
                if (destroy)
                    bar.reset();
            });
            bar->setNumItems(40);
            bar->setIndex(20);
            calls = 0;
            destroy = true;
            bar->setNumItems(5);
        }
        require(!bar && calls == (mode == 2 ? 0 : 1) && buttons.contains(foreign) && !buttons.get("scrollbar retire"),
                "Callback retirement retained controls or accessed a dead owner");
    }
    {
        ButtonManager buttons;
        int delivered = 0;
        ScrollBar bar(buttons, "retained", {20, 10, 15, 200}, 10, art,
                      [calls = 0, &delivered](int) mutable { delivered = ++calls; });
        bar.setIndex(0);
        bar.setIndex(0);
        require(delivered == 2, "Notifications copied and reset mutable callback state");
    }
    {
        ButtonManager buttons;
        bool fail = true;
        ScrollBar bar(buttons, "exception", {20, 10, 15, 200}, 10, art, [&](int) {
            if (fail)
                throw std::runtime_error("callback failure");
        });
        bar.setNumItems(40);
        rejects([&] { bar.setIndex(5); });
        require(bar.index() == 5, "Callback failure silently rewound a published source index");
        fail = false;
        bar.setIndex(6);
        require(bar.index() == 6, "Callback failure disabled later explicit changes");
    }
    {
        ButtonManager buttons;
        ScrollBar bar(buttons, "pixels", {20, 10, 15, 200}, 10, art);
        bar.setNumItems(40);
        ScrollBarView view(*renderer, theme, bar);
        const auto clear = [&] {
            check(SDL_SetRenderClipRect(renderer.get(), nullptr));
            check(SDL_SetRenderDrawColor(renderer.get(), 3, 4, 5, 255));
            check(SDL_RenderClear(renderer.get()));
        };
        const auto pixel = [&](SDL_Surface *surface, int x, int y) {
            Uint8 r, g, b, a;
            check(SDL_ReadSurfacePixel(surface, x, y, &r, &g, &b, &a));
            return std::array{r, g, b};
        };
        const auto capture = [&] {
            auto p = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
            check(bool(p));
            check(SDL_RenderPresent(renderer.get()));
            return p;
        };
        clear();
        const SDL_Rect oldClip{300, 300, 10, 10};
        check(SDL_SetRenderClipRect(renderer.get(), &oldClip));
        check(SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_ADD));
        check(SDL_SetRenderDrawColor(renderer.get(), 7, 8, 9, 10));
        view.draw(bar);
        SDL_Rect restored{};
        SDL_BlendMode blend;
        Uint8 r, g, b, a;
        check(SDL_GetRenderClipRect(renderer.get(), &restored));
        check(SDL_GetRenderDrawBlendMode(renderer.get(), &blend));
        check(SDL_GetRenderDrawColor(renderer.get(), &r, &g, &b, &a));
        require(SDL_RenderClipEnabled(renderer.get()) && same(restored, oldClip) && blend == SDL_BLENDMODE_ADD &&
                    r == 7 && g == 8 && b == 9 && a == 10,
                "Scrollbar view leaked renderer state");
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        auto p = capture();
        require(pixel(p.get(), 25, 12) == std::array<Uint8, 3>{40, 60, 80} &&
                    pixel(p.get(), 25, 200) == std::array<Uint8, 3>{140, 60, 80},
                "Arrow art or placement differs");
        require(pixel(p.get(), 25, 30) == std::array<Uint8, 3>{102, 128, 153} &&
                    pixel(p.get(), 25, 100) == std::array<Uint8, 3>{26, 51, 77} &&
                    pixel(p.get(), 20, 80) == std::array<Uint8, 3>{255, 0, 0},
                "Track/thumb/border palettes or bounds differ");
        require(pixel(p.get(), 19, 100) == std::array<Uint8, 3>{3, 4, 5} &&
                    pixel(p.get(), 35, 100) == std::array<Uint8, 3>{3, 4, 5},
                "Scrollbar painted outside its column");
        buttons.highlight(buttons.get("scrollup pixels"));
        clear();
        view.draw(bar);
        p = capture();
        require(pixel(p.get(), 25, 12) == std::array<Uint8, 3>{60, 80, 80}, "Highlighted arrow image differs");
        buttons.press(buttons.get("scrollup pixels"));
        clear();
        view.draw(bar);
        p = capture();
        require(pixel(p.get(), 25, 12) == std::array<Uint8, 3>{80, 100, 80},
                "Pressed arrow did not take priority over hover");
        buttons.highlight(buttons.get("scrolldown pixels"));
        clear();
        view.draw(bar);
        p = capture();
        require(pixel(p.get(), 25, 200) == std::array<Uint8, 3>{160, 80, 80}, "Highlighted down-arrow image differs");
        buttons.press(buttons.get("scrolldown pixels"));
        clear();
        view.draw(bar);
        p = capture();
        require(pixel(p.get(), 25, 200) == std::array<Uint8, 3>{180, 100, 80}, "Pressed down-arrow image differs");
        bar.setNumItems(std::numeric_limits<int>::max());
        clear();
        view.draw(bar);
        p = capture();
        require(pixel(p.get(), 25, 30) == std::array<Uint8, 3>{26, 51, 77},
                "Zero-height thumb drew an invalid texture");
        bar.setNumItems(0);
        clear();
        view.draw(bar);
        p = capture();
        require(pixel(p.get(), 25, 100) == std::array<Uint8, 3>{102, 128, 153},
                "Empty-list safe thumb does not fill the track");
        ScrollBar other(buttons, "other-bar", {50, 10, 15, 200}, 10, art);
        rejects([&] { view.draw(other); });
        // The observer converts its own event copy, before the manager sees the original.
        check(SDL_SetWindowSize(window.get(), 1280, 960));
        SDL_PumpEvents();
        bar.setNumItems(40);
        auto down = event(SDL_EVENT_MOUSE_BUTTON_DOWN, 25, 30);
        bar.event(*renderer, down);
        buttons.event(*renderer, down);
        auto move = event(SDL_EVENT_MOUSE_MOTION, 25, 100);
        const auto untouched = move;
        bar.event(*renderer, move);
        buttons.event(*renderer, move);
        require(bar.index() == 13 && move.motion.x == untouched.motion.x && move.motion.y == untouched.motion.y,
                "Scaled pointer observation mutated the event or used physical pixels");
        auto invalid = move;
        invalid.motion.y = std::numeric_limits<float>::infinity();
        const auto before = bar.index();
        rejects([&] { bar.event(*renderer, invalid); });
        require(bar.index() == before, "Invalid pointer changed the index");
        invalid = move;
        invalid.motion.x = std::numeric_limits<float>::quiet_NaN();
        rejects([&] { bar.event(*renderer, invalid); });
        require(bar.index() == before, "Invalid horizontal pointer changed the index");
        SDL_Event wheel{};
        wheel.type = SDL_EVENT_MOUSE_WHEEL;
        bar.event(*renderer, wheel);
        require(bar.index() == before, "Scrollbar invented a wheel policy");
    }
    std::cout << "Scrollbar geometry/input, drawing, rollback and callback lifetime contracts passed\n";
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
}
} // namespace
int main(int, char **) {
    try {
        run();
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Scrollbar: " << e.what() << '\n';
        return 1;
    }
}
