/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "ui/loading_scene.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace HackerElite {
namespace {
void position(int x, int y) {
    if (x < 0 || x > 4096 || y < 0 || y > 4096) throw std::invalid_argument("Loading position must be 0..4096");
}
std::string control(std::string_view id) { return "loading." + std::string(id); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}
void LoadingScene::add(std::string id, SDL_Rect bounds, std::shared_ptr<const Image> image) {
    if (id.empty() || id.size() > 64 || !std::all_of(id.begin(), id.end(), [](unsigned char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
    })) throw std::invalid_argument("Loading element requires a 1..64-byte lowercase identifier");
    if (_elements.size() == 64) throw std::invalid_argument("Loading scene exceeds 64 elements");
    if (std::any_of(_elements.begin(), _elements.end(), [&](const auto &item) { return item.id == id; }))
        throw std::invalid_argument("Loading element already exists");
    position(bounds.x, bounds.y);
    if (bounds.w < 1 || bounds.w > 2048 || bounds.h < 1 || bounds.h > 2048)
        throw std::invalid_argument("Loading extents must be 1..2048");
    _elements.push_back({std::move(id), bounds, std::move(image), {}});
}
std::shared_ptr<const Image> LoadingScene::loadImage(std::string_view asset) {
    std::string path;
    if (asset == "local-computer") path = _variant == ResourceVariant::MacOS ? "start/localhost_mac.tif" : "start/localhost_linux.tif";
    else if (asset == "key") path = "analyser/nonsecure.tif";
    else if (asset == "public-server") path = "start/publicaccessserver.tif";
    else if (asset == "lock") path = "analyser/secure.tif";
    else if (asset == "gateway-computer") path = "start/gateway.tif";
    else throw std::invalid_argument("Unknown loading image");
    if (!_resources) throw std::runtime_error("Loading images require the selected retail resources");
    auto found = _images.find(path);
    if (found == _images.end()) {
        auto image = std::make_shared<Image>(decodeTiff(_resources->read("graphics/" + path), path));
        image->setAlpha(0.85f);
        found = _images.emplace(path, std::move(image)).first;
    }
    return found->second;
}
void LoadingScene::image(std::string id, std::string_view asset, SDL_Rect bounds) {
    add(std::move(id), bounds, loadImage(asset));
}
void LoadingScene::preload(std::string_view asset) { loadImage(asset); }
SDL_Rect LoadingScene::bounds(std::string_view id) const {
    const auto found = std::find_if(_elements.begin(), _elements.end(), [&](const auto &item) { return item.id == id; });
    if (found == _elements.end()) throw std::invalid_argument("Loading bounds require an existing element");
    return found->bounds;
}
void LoadingScene::remove(std::string_view id) {
    const auto found = std::find_if(_elements.begin(), _elements.end(), [&](const auto &item) { return item.id == id; });
    if (found == _elements.end()) throw std::invalid_argument("Loading removal requires an existing element");
    if (_removed.size() == 64 && !_removed.contains(found->id)) throw std::invalid_argument("Loading pending removal limit exceeded");
    _removed.insert(found->id); _elements.erase(found);
}
void LoadingScene::sendToBack(std::string_view id) {
    const auto found = std::find_if(_elements.begin(), _elements.end(), [&](const auto &item) { return item.id == id; });
    if (found == _elements.end()) throw std::invalid_argument("Loading ordering requires an existing element");
    std::rotate(_elements.begin(), found, found + 1);
}
void LoadingScene::link(std::string id, SDL_Rect bounds) {
    if (bounds.h != 4 || bounds.w < 2) throw std::invalid_argument("Loading link requires width >=2 and height 4");
    add(std::move(id), bounds, {});
}
void LoadingScene::diagonal(std::string id, int x, int y, int size) {
    if (size < 3) throw std::invalid_argument("Loading diagonal requires size >=3");
    add(std::move(id), {x,y,size,size}, {}); _elements.back().diagonal = true;
}
void LoadingScene::move(std::string_view id, int x, int y, std::uint32_t now, std::uint32_t duration) {
    position(x, y);
    if (duration > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()))
        throw std::invalid_argument("Loading movement duration must be below 2^31 milliseconds");
    const auto found = std::find_if(_elements.begin(), _elements.end(), [&](const auto &item) { return item.id == id; });
    if (found == _elements.end()) throw std::invalid_argument("Loading movement requires an existing scene element");
    duration = std::max<std::uint32_t>(1, duration);
    found->movement = Movement{found->bounds.x, found->bounds.y, x, y,
        static_cast<float>(static_cast<double>(x - found->bounds.x) / duration),
        static_cast<float>(static_cast<double>(y - found->bounds.y) / duration), now, duration};
}
void LoadingScene::publish(ButtonManager &buttons) {
    for (const auto &id : _removed) buttons.remove(control(id));
    _removed.clear();
    for (const auto &item : _elements) {
        const auto id = control(item.id);
        if (buttons.get(id)) continue;
        auto button = buttons.add(id, item.bounds); button->caption = " "; button->tooltip = " ";
        if (!item.image) for (const auto action : {PointerAction::Down, PointerAction::Move}) button->on(action, {});
    }
    // Scene art stays behind engine-owned controls, with the same relative
    // draw and pointer order. Reordering preserves accepted control identities.
    for (auto it = _elements.rbegin(); it != _elements.rend(); ++it) buttons.sendToBack(control(it->id));
    buttons.bringToFront("onboarding_return");
}
void LoadingScene::update(ButtonManager &buttons, std::uint32_t now) {
    for (auto &item : _elements) {
        if (item.movement) {
            const auto &m = *item.movement;
            const auto elapsed = now - m.start;
            if (elapsed < 0x80000000U) {
                if (elapsed >= m.duration) { item.bounds.x = m.targetX; item.bounds.y = m.targetY; item.movement.reset(); }
                else {
                    // Native stores float rates, then truncates signed displacement.
                    item.bounds.x = m.x + static_cast<int>(static_cast<double>(elapsed) * m.rateX);
                    item.bounds.y = m.y + static_cast<int>(static_cast<double>(elapsed) * m.rateY);
                }
            }
        }
        if (auto button = buttons.get(control(item.id))) button->bounds = item.bounds;
    }
}
void LoadingScene::clear(ButtonManager &buttons) {
    for (const auto &item : _elements) buttons.remove(control(item.id));
    _elements.clear(); _images.clear(); _removed.clear();
}
void LoadingScene::cancel() { for (auto &item : _elements) item.movement.reset(); }
bool LoadingScene::animating() const {
    return std::any_of(_elements.begin(), _elements.end(), [](const auto &item) { return item.movement.has_value(); });
}
void LoadingSceneView::prepare(const LoadingScene &scene) {
    for (const auto &[path, image] : scene._images)
        if (!_images.contains(image)) _images.emplace(image, std::make_unique<ImageTexture>(*_renderer, *image));
}
void LoadingSceneView::draw(const LoadingScene &scene, const ButtonManager &buttons) {
    prepare(scene);
    for (const auto &item : scene._elements) {
        const auto button = buttons.get(control(item.id));
        if (!button) continue;
        const auto bounds = button->bounds;
        check(SDL_SetRenderClipRect(_renderer, &bounds));
        if (item.image) {
            _images.at(item.image)->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
        } else {
            // Source connection coverage uses a two-row pen under the control clip.
            check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
            check(SDL_SetRenderDrawColor(_renderer, 77, 128, 255, 255));
            if (item.diagonal) {
                for (int i = 1; i < bounds.w - 1; ++i) {
                    const SDL_FRect pixel{static_cast<float>(bounds.x + i),static_cast<float>(bounds.y + i),1,2};
                    check(SDL_RenderFillRect(_renderer,&pixel));
                }
            } else {
                const SDL_FRect line{static_cast<float>(bounds.x + 1), static_cast<float>(bounds.y), static_cast<float>(bounds.w - 1), 2};
                check(SDL_RenderFillRect(_renderer, &line));
            }
        }
    }
    check(SDL_SetRenderClipRect(_renderer, nullptr));
}
} // namespace HackerElite
