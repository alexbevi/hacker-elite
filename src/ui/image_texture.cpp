// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/image_texture.h"

#include <stdexcept>
#include <string>

namespace HackerElite {
namespace {

void checkSdl(bool success, const char *operation) {
    if (!success)
        throw std::runtime_error(std::string(operation) + ": " + SDL_GetError());
}

} // namespace

ImageTexture::ImageTexture(SDL_Renderer &renderer, const Image &image)
    : _renderer(&renderer), _texture(nullptr, SDL_DestroyTexture),
      _width(static_cast<int>(image.width)), _height(static_cast<int>(image.height)) {
    image.validate();
    _texture.reset(SDL_CreateTexture(&renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, _width, _height));
    if (!_texture)
        checkSdl(false, "Create image texture");
    checkSdl(SDL_UpdateTexture(_texture.get(), nullptr, image.rgba.data(), _width * 4), "Upload image pixels");
    checkSdl(SDL_SetTextureScaleMode(_texture.get(), SDL_SCALEMODE_NEAREST), "Set image sampling");
}

void ImageTexture::draw(int x, int y, ImageDrawMode mode, Rgb tint) const {
    // Native DrawBlend uses source alpha even when TIFF colour samples are associated.
    const auto blend = mode == ImageDrawMode::Blend ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE;
    checkSdl(SDL_SetTextureBlendMode(_texture.get(), blend), "Set image blending");
    checkSdl(SDL_SetTextureColorMod(_texture.get(), tint.r, tint.g, tint.b), "Set image tint");
    const SDL_FRect destination{static_cast<float>(x), static_cast<float>(y),
                               static_cast<float>(_width), static_cast<float>(_height)};
    checkSdl(SDL_RenderTexture(_renderer, _texture.get(), nullptr, &destination), "Draw image");
}

} // namespace HackerElite
