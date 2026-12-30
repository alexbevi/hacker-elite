// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

namespace HackerElite::Engine {

class SdlDisplayError : public std::runtime_error {
public:
    explicit SdlDisplayError(const char *operation)
        : std::runtime_error(std::string(operation) + ": " + SDL_GetError()) {}
};

class SdlDisplay {
public:
    struct Canvas {
        int width;
        int height;
    };

    SdlDisplay(const char *title, int width, int height, SDL_WindowFlags flags, std::optional<Canvas> canvas) {
        if (!SDL_Init(SDL_INIT_VIDEO)) throw SdlDisplayError("Initialize video");

        _window.reset(SDL_CreateWindow(title, width, height, flags));
        if (!_window) throw SdlDisplayError("Create window");

        _renderer.reset(SDL_CreateRenderer(_window.get(), nullptr));
        if (!_renderer) throw SdlDisplayError("Create renderer");

        if (canvas && !SDL_SetRenderLogicalPresentation(_renderer.get(), canvas->width, canvas->height,
                                                        SDL_LOGICAL_PRESENTATION_LETTERBOX))
            throw SdlDisplayError("Set logical canvas");
    }

    SDL_Window *window() const { return _window.get(); }
    SDL_Renderer *renderer() const { return _renderer.get(); }

private:
    struct SdlLifetime {
        SdlLifetime() = default;
        SdlLifetime(const SdlLifetime &) = delete;
        SdlLifetime &operator=(const SdlLifetime &) = delete;
        ~SdlLifetime() { SDL_Quit(); }
    } _sdl;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> _window{nullptr, SDL_DestroyWindow};
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> _renderer{nullptr, SDL_DestroyRenderer};
};

} // namespace HackerElite::Engine
