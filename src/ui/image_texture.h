// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "resources/image.h"
#include "ui/color.h"

#include <SDL3/SDL.h>
#include <memory>
#include <source_location>

namespace HackerElite {

enum class ImageDrawMode { Opaque, Blend };
enum class ImageSampling { Nearest, Linear };
enum class TexturePurpose { Image, GlyphMask, ButtonBackground };

class ImageTexture {
public:
    // Use on the SDL main thread; the renderer must outlive this texture.
    // CPU image data is copied on construction.
    ImageTexture(SDL_Renderer &renderer, const Image &image, ImageSampling sampling = ImageSampling::Nearest,
                 TexturePurpose purpose = TexturePurpose::Image);
    ImageTexture(const ImageTexture &) = delete;
    ImageTexture &operator=(const ImageTexture &) = delete;

    void draw(int x, int y, ImageDrawMode mode, Rgb tint = {255, 255, 255}, std::uint8_t opacity = 255) const;
    void draw(int x, int y, int width, int height, ImageDrawMode mode, Rgb tint = {255, 255, 255}, std::uint8_t opacity = 255) const;

private:
    void checkSdl(bool success, const char *operation,
                  std::source_location origin = std::source_location::current()) const;

    SDL_Renderer *_renderer;
    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> _texture;
    int _width;
    int _height;
    ImageSampling _sampling;
    TexturePurpose _purpose;
    mutable SDL_BlendMode _blend = SDL_BLENDMODE_INVALID;
    mutable Rgb _tint{255, 255, 255};
    mutable std::uint8_t _opacity = 255;
};

} // namespace HackerElite
