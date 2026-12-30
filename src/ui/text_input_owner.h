// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <SDL3/SDL.h>
#include <functional>

namespace HackerElite {
class ButtonManager;
class TextInputOwner {
public:
    // Main thread only. The SDL window outlives every editor using this owner.
    explicit TextInputOwner(SDL_Window &window) : _window(&window) {}
    ~TextInputOwner();
    TextInputOwner(const TextInputOwner &) = delete;
    TextInputOwner &operator=(const TextInputOwner &) = delete;
    bool owns() const;
    void trackCaret(const ButtonManager &buttons, std::function<bool()> eligible);
    static bool caretActive(SDL_Window &window, const ButtonManager &buttons);
    void start(SDL_PropertiesID properties);
    void stop() noexcept;
    void clearComposition();

private:
    SDL_Window *_window;
    const ButtonManager *_buttons = nullptr;
    std::function<bool()> _caretEligible;
};
} // namespace HackerElite
