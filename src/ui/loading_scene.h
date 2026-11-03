// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "resources/resources.h"
#include "ui/button_manager.h"
#include "ui/image_texture.h"
#include <map>
#include <optional>
#include <set>

namespace HackerElite {

// Copyable candidate state. Script calls edit a copy before publishing controls.
// Resources are borrowed; decoded images are shared immutable values.
class LoadingScene {
public:
    LoadingScene(const Resources *resources, ResourceVariant variant) : _resources(resources), _variant(variant) {}
    void image(std::string id, std::string_view asset, SDL_Rect bounds);
    void link(std::string id, SDL_Rect bounds);
    void diagonal(std::string id, int x, int y, int size);
    void move(std::string_view id, int x, int y, std::uint32_t now, std::uint32_t duration);
    void preload(std::string_view asset);
    SDL_Rect bounds(std::string_view id) const;
    void remove(std::string_view id);
    void sendToBack(std::string_view id);
    void publish(ButtonManager &buttons);
    void update(ButtonManager &buttons, std::uint32_t now);
    void cancel();
    void clear(ButtonManager &buttons);
    bool animating() const;
private:
    friend class LoadingSceneView;
    struct Movement { int x, y, targetX, targetY; float rateX, rateY; std::uint32_t start, duration; };
    struct Element {
        std::string id;
        SDL_Rect bounds;
        std::shared_ptr<const Image> image;
        std::optional<Movement> movement;
        bool diagonal = false;
    };
    void add(std::string id, SDL_Rect bounds, std::shared_ptr<const Image> image);
    std::shared_ptr<const Image> loadImage(std::string_view asset);
    const Resources *_resources;
    ResourceVariant _variant;
    std::map<std::string, std::shared_ptr<const Image>> _images;
    std::vector<Element> _elements;
    std::set<std::string> _removed;
};

class LoadingSceneView {
public:
    explicit LoadingSceneView(SDL_Renderer &renderer) : _renderer(&renderer) {}
    void prepare(const LoadingScene &scene);
    void draw(const LoadingScene &scene, const ButtonManager &buttons);
private:
    SDL_Renderer *_renderer;
    // Retain the image as well as the texture so cache keys cannot dangle.
    std::map<std::shared_ptr<const Image>, std::unique_ptr<ImageTexture>> _images;
};
} // namespace HackerElite
