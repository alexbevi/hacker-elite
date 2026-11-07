// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "resources/resources.h"
#include "ui/button_background.h"
#include "ui/text_renderer.h"

namespace HackerElite {

// Copyable candidate presentation. Its controller owns digits, pacing and completion.
// Resources/fonts outlive the screen; publish is the only control mutation.
class PhoneDialler {
public:
    PhoneDialler(const Resources *resources, const Font &font) : _resources(resources), _font(&font) {}
    void preload();
    void show(int x, int y);
    void display(std::string prefix, int digit);
    void hide() { _visible = false; }
    void publish(ButtonManager &buttons);
private:
    friend class PhoneDiallerView;
    friend class DesktopDialler;
    using Images = std::array<std::array<Image, 2>, 9>;
    const Resources *_resources;
    const Font *_font;
    std::shared_ptr<const Images> _images;
    std::array<std::shared_ptr<Button>, 11> _controls;
    std::string _prefix;
    int _x = 0, _y = 0, _digit = 0;
    bool _visible = false, _displayChanged = false, _recreate = false;
};

class PhoneDiallerView {
public:
    PhoneDiallerView(SDL_Renderer &renderer, const Font &font, const Theme &theme);
    void prepare(const PhoneDialler &dialler);
    void draw(const PhoneDialler &dialler, const ButtonManager &buttons);
private:
    SDL_Renderer *_renderer;
    const Font *_font;
    Rgb _foreground, _border;
    ButtonBackgrounds _backgrounds;
    TextRenderer _text;
    std::shared_ptr<const PhoneDialler::Images> _images;
    std::array<std::array<std::unique_ptr<ImageTexture>, 2>, 9> _textures;
};
} // namespace HackerElite
