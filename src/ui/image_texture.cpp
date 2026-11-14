// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/image_texture.h"
#include "debug/log.h"

#include <stdexcept>
#include <string>

namespace HackerElite {
namespace {

void checkSdl(bool success, const char *operation) {
    if (!success) {
        HE_DEBUG(1, Debug::Component::Graphics, "Texture operation failed stage=%s", operation);
        throw std::runtime_error(std::string(operation) + ": " + SDL_GetError());
    }
}

} // namespace

ImageTexture::ImageTexture(SDL_Renderer &renderer, const Image &image, ImageSampling sampling)
    : _renderer(&renderer), _texture(nullptr, SDL_DestroyTexture),
      _width(static_cast<int>(image.width)), _height(static_cast<int>(image.height)) {
    image.validate();
    if (sampling!=ImageSampling::Nearest && sampling!=ImageSampling::Linear)
        throw std::invalid_argument("Unknown image sampling mode");
    _texture.reset(SDL_CreateTexture(&renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, _width, _height));
    if (!_texture)
        checkSdl(false, "Create image texture");
    checkSdl(SDL_UpdateTexture(_texture.get(), nullptr, image.rgba.data(), _width * 4), "Upload image pixels");
    checkSdl(SDL_SetTextureScaleMode(_texture.get(), sampling==ImageSampling::Nearest?SDL_SCALEMODE_NEAREST:SDL_SCALEMODE_LINEAR), "Set image sampling");
    HE_DEBUG(3, Debug::Component::Graphics, "Texture prepared size=%dx%d sampling=%u", _width, _height, static_cast<unsigned>(sampling));
}

void ImageTexture::draw(int x, int y, ImageDrawMode mode, Rgb tint, std::uint8_t opacity) const {
    draw(x,y,_width,_height,mode,tint,opacity);
}

void ImageTexture::draw(int x, int y, int width, int height, ImageDrawMode mode, Rgb tint, std::uint8_t opacity) const {
    if (width<=0 || height<=0) throw std::invalid_argument("Image draw dimensions must be positive");
    // Native DrawBlend uses source alpha even when TIFF colour samples are associated.
    const auto blend = mode == ImageDrawMode::Blend ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE;
    checkSdl(SDL_SetTextureBlendMode(_texture.get(), blend), "Set image blending");
    checkSdl(SDL_SetTextureColorMod(_texture.get(), tint.r, tint.g, tint.b), "Set image tint");
    checkSdl(SDL_SetTextureAlphaMod(_texture.get(), opacity), "Set image opacity");
    const SDL_FRect destination{static_cast<float>(x), static_cast<float>(y),
                               static_cast<float>(width), static_cast<float>(height)};
    checkSdl(SDL_RenderTexture(_renderer, _texture.get(), nullptr, &destination), "Draw image");
}

} // namespace HackerElite
