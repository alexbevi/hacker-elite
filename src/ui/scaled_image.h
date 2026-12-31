// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/image_texture.h"
#include <stdexcept>
#include <utility>

namespace HackerElite {
class ScaledImage {
public:
    ScaledImage(SDL_Renderer &renderer, Image source, SDL_Point size)
        : _renderer(renderer), _source(std::move(source)) {
        prepare(size);
    }

    void prepare(SDL_Point size) {
        if (_texture && size.x == _size.x && size.y == _size.y)
            return;
        _texture = std::make_unique<ImageTexture>(_renderer, _source.scaled(size.x, size.y));
        _size = size;
    }

    const ImageTexture &texture(SDL_Point size) const {
        if (!_texture || size.x != _size.x || size.y != _size.y)
            throw std::logic_error("Scaled image must be prepared before drawing");
        return *_texture;
    }

private:
    SDL_Renderer &_renderer;
    Image _source;
    SDL_Point _size{};
    std::unique_ptr<ImageTexture> _texture;
};
} // namespace HackerElite
