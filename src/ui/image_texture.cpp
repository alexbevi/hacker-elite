// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/image_texture.h"
#ifndef PACK_ENGINE_NO_GRAPHICS_DIAGNOSTICS
#include "debug/error_report.h"
#endif

#include <stdexcept>
#include <string>
#include <utility>

namespace HackerElite {
#ifndef PACK_ENGINE_NO_GRAPHICS_DIAGNOSTICS
namespace {

const char *purposeName(TexturePurpose purpose) {
    switch (purpose) {
    case TexturePurpose::Image: return "image";
    case TexturePurpose::GlyphMask: return "glyph-mask";
    case TexturePurpose::ButtonBackground: return "button-background";
    }
    return "unknown";
}

} // namespace
#endif

void ImageTexture::checkSdl(bool success, const char *operation, [[maybe_unused]] std::source_location origin) const {
    if (success)
        return;

    const std::string reason = SDL_GetError();
#ifdef PACK_ENGINE_NO_GRAPHICS_DIAGNOSTICS
    throw std::runtime_error(std::string(operation) + ": " + reason);
#else
    const auto *rendererName = SDL_GetRendererName(_renderer);
    auto detail = std::string("texture=") + purposeName(_purpose) + " size=" +
        std::to_string(_width) + "x" + std::to_string(_height) +
        " sampling=" + (_sampling == ImageSampling::Nearest ? "nearest" : "linear") +
        " renderer=" + (rendererName ? rendererName : "unknown") + " sdl=" + reason;
    Debug::ErrorReport report(Debug::Component::Graphics, "texture.sdl-failed", std::move(detail), 0, origin);
    report.frames.emplace_back(operation);
    report.log();
    throw std::runtime_error(std::string(operation) + " (" + Debug::errorReferenceText(report.reference) + "): " + reason);
#endif
}

ImageTexture::ImageTexture(SDL_Renderer &renderer, const Image &image, ImageSampling sampling, TexturePurpose purpose)
    : _renderer(&renderer), _texture(nullptr, SDL_DestroyTexture),
      _width(static_cast<int>(image.width)), _height(static_cast<int>(image.height)),
      _sampling(sampling), _purpose(purpose) {
    image.validate();
    if (sampling!=ImageSampling::Nearest && sampling!=ImageSampling::Linear)
        throw std::invalid_argument("Unknown image sampling mode");
    _texture.reset(SDL_CreateTexture(&renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, _width, _height));
    if (!_texture)
        checkSdl(false, "Create image texture");
    checkSdl(SDL_UpdateTexture(_texture.get(), nullptr, image.rgba.data(), _width * 4), "Upload image pixels");
    checkSdl(SDL_SetTextureScaleMode(_texture.get(), sampling==ImageSampling::Nearest?SDL_SCALEMODE_NEAREST:SDL_SCALEMODE_LINEAR), "Set image sampling");
}

void ImageTexture::draw(int x, int y, ImageDrawMode mode, Rgb tint, std::uint8_t opacity) const {
    draw(x,y,_width,_height,mode,tint,opacity);
}

void ImageTexture::draw(int x, int y, int width, int height, ImageDrawMode mode, Rgb tint, std::uint8_t opacity) const {
    if (width<=0 || height<=0) throw std::invalid_argument("Image draw dimensions must be positive");
    // Native DrawBlend uses source alpha even when TIFF colour samples are associated.
    const auto blend = mode == ImageDrawMode::Blend ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE;
    if (_blend != blend) {
        checkSdl(SDL_SetTextureBlendMode(_texture.get(), blend), "Set image blending");
        _blend = blend;
    }

    if (_tint.r != tint.r || _tint.g != tint.g || _tint.b != tint.b) {
        checkSdl(SDL_SetTextureColorMod(_texture.get(), tint.r, tint.g, tint.b), "Set image tint");
        _tint = tint;
    }

    if (_opacity != opacity) {
        checkSdl(SDL_SetTextureAlphaMod(_texture.get(), opacity), "Set image opacity");
        _opacity = opacity;
    }

    const SDL_FRect destination{static_cast<float>(x), static_cast<float>(y),
                               static_cast<float>(width), static_cast<float>(height)};
    checkSdl(SDL_RenderTexture(_renderer, _texture.get(), nullptr, &destination), "Draw image");
}

} // namespace HackerElite
