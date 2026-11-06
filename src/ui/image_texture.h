// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "resources/image.h"
#include "ui/color.h"

#include <SDL3/SDL.h>
#include <memory>

namespace HackerElite {

enum class ImageDrawMode { Opaque, Blend };
enum class ImageSampling { Nearest, Linear };

class ImageTexture {
public:
    // Use on the SDL main thread; the renderer must outlive this texture.
    // CPU image data is copied on construction.
    ImageTexture(SDL_Renderer &renderer, const Image &image, ImageSampling sampling = ImageSampling::Nearest);
    ImageTexture(const ImageTexture &) = delete;
    ImageTexture &operator=(const ImageTexture &) = delete;

    void draw(int x, int y, ImageDrawMode mode, Rgb tint = {255, 255, 255}, std::uint8_t opacity = 255) const;
    void draw(int x, int y, int width, int height, ImageDrawMode mode, Rgb tint = {255, 255, 255}, std::uint8_t opacity = 255) const;

private:
    SDL_Renderer *_renderer;
    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> _texture;
    int _width;
    int _height;
};

} // namespace HackerElite
