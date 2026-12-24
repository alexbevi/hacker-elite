// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "resources/resources.h"
#include "scripts/program.h"
#include "ui/button_background.h"
#include "ui/text_renderer.h"

namespace HackerElite {

// Copies stage changes without modifying live registrations or duplicating decoded art.
class ButtonGroup {
public:
    ButtonGroup(const Resources *resources, const Font &font) : _resources(resources), _font(&font) {}
    void bind(std::vector<ScriptHostFunction> &host);
    void publish(ButtonManager &buttons);
    void remove(ButtonManager &buttons);
    void raise(ButtonManager &buttons) const noexcept;
    bool visible() const { return _visible; }
    bool registered(const ButtonManager &buttons) const;
    const auto &registrations() const { return _controls; }

private:
    friend class ButtonGroupView;
    enum class Kind { Panel, Field, Image };
    struct Art { Image normal, active; };
    struct Part {
        Kind kind;
        std::string id;
        SDL_Rect bounds;
        std::string caption;
        std::shared_ptr<const Art> art;
    };
    Part &add(Kind kind, const std::string &id, SDL_Rect bounds);
    std::size_t find(const std::string &id, Kind kind) const;

    const Resources *_resources;
    const Font *_font;
    std::vector<Part> _parts;
    std::vector<std::shared_ptr<Button>> _controls;
    std::size_t _bytes = 0, _images = 0;
    std::optional<std::size_t> _highlight;
    bool _visible = false;
};

class ButtonGroupView {
public:
    ButtonGroupView(SDL_Renderer &renderer, const Font &font, const Theme &theme);
    void prepare(const ButtonGroup &group);
    void draw(const ButtonGroup &group, const ButtonManager &buttons);
private:
    struct Textures {
        std::shared_ptr<const ButtonGroup::Art> art;
        std::unique_ptr<ImageTexture> normal, active;
    };
    SDL_Renderer *_renderer;
    const Font *_font;
    Rgb _foreground, _border;
    ButtonBackgrounds _backgrounds;
    TextRenderer _text;
    std::vector<Textures> _textures;
};
} // namespace HackerElite
