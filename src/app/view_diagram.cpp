// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_diagram.h"
#include "app/view_arguments.h"
#include "ui/view_image.h"
#include <algorithm>
#include <cstdlib>

namespace HackerElite {
namespace {
using namespace ViewArguments;
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
void clearIconBorder(Image &image, Rgb background) {
    const std::size_t width = image.width;
    const std::size_t height = image.height;
    std::vector<std::size_t> pending;
    const auto clearPixel = [&](std::size_t index) {
        auto *pixel = image.rgba.data() + index * 4;
        if (pixel[3] && pixel[0] == background.r && pixel[1] == background.g && pixel[2] == background.b) {
            pixel[3] = 0;
            pending.push_back(index);
        }
    };
    for (std::size_t x = 0; x < width; ++x) {
        clearPixel(x);
        clearPixel((height - 1) * width + x);
    }
    for (std::size_t y = 0; y < height; ++y) {
        clearPixel(y * width);
        clearPixel(y * width + width - 1);
    }
    while (!pending.empty()) {
        const auto index = pending.back();
        pending.pop_back();
        const auto x = index % width;
        const auto y = index / width;
        if (x > 0) clearPixel(index - 1);
        if (x + 1 < width) clearPixel(index + 1);
        if (y > 0) clearPixel(index - width);
        if (y + 1 < height) clearPixel(index + width);
    }
}
}

void ViewDiagram::Line::draw(SDL_Renderer &renderer, std::uint32_t now) const {
    check(SDL_SetRenderDrawColor(&renderer, color.r, color.g, color.b, 255));
    const int dx = (to.x > from.x) - (to.x < from.x);
    const int dy = (to.y > from.y) - (to.y < from.y);
    const int distance = std::max(std::abs(to.x - from.x), std::abs(to.y - from.y));
    const int phase = int(now / interval % period);
    for (int i = -(phase + offset) % period; i < distance; i += period) {
        const int start = std::max(0, i), end = std::min(distance, i + length);
        if (end > start)
            check(SDL_RenderLine(&renderer, float(from.x + start * dx), float(from.y + start * dy),
                                 float(from.x + end * dx), float(from.y + end * dy)));
    }
}

void ViewDiagram::load(Args a) {
    const auto &name = string(a[0]);
    const auto &key = string(a[4]);
    if (name.empty() || _icons.contains(name)) throw std::runtime_error("Expected a unique diagram icon");
    auto &icon = _icons[name];
    icon.mode = key.empty() ? ImageDrawMode::Opaque : ImageDrawMode::Blend;
    for (std::size_t i = 0; i < icon.images.size(); ++i) {
        const auto &file = string(a[i + 1]);
        if (i && file.empty()) {
            icon.images[i] = icon.images.front();
            continue;
        }
        auto image = loadViewImage(_frame._shared.resources, file, 100, _textures++, _bytes, 24);
        if (!key.empty()) clearIconBorder(image, _frame._shared.assets.theme.color(key).rgb());
        icon.images[i] = std::make_shared<ImageTexture>(_frame._renderer, image);
    }
}

void ViewDiagram::label(Args a) {
    if (_labels.size() >= 64) throw std::runtime_error("Too many diagram labels");
    const auto &view = _frame._shared;
    MessageArguments arguments;
    if (!string(a[6]).empty()) arguments.emplace(string(a[6]), string(a[7]));
    auto value = view.content.viewText(_frame._target, view.locale, string(a[1]), arguments);
    auto &label = _labels.emplace_back(prepareRemoteText(view.data, view.assets.fonts, value,
        RemoteTextStyle::ClippedText, region(a.subspan(2)), !_frame.localize(value)));
    if (string(a[0]).empty()) return;
    auto &button = *_nodes.at(string(a[0])).button;
    button.caption = label.text;
    if (!string(a[8]).empty()) {
        button.tooltip = view.content.viewText(_frame._target, view.locale, string(a[8]),
                                               {{string(a[9]), label.text}}).message.text;
        _frame._controls.buttons().validateTooltip(button.tooltip);
    }
}

std::vector<ScriptHostFunction> ViewDiagram::bindings(bool initial) {
    using enum ScriptKind;
    _lines.clear();
    _labels.clear();
    for (auto &[id, node] : _nodes) {
        node.button->bounds = {-1, -1, 0, 0};
        node.button->caption.clear();
        node.button->tooltip.clear();
        node.icon = nullptr;
        node.row = 0;
    }
    auto host = initial ? _frame.bindings() : std::vector<ScriptHostFunction>{};
    if (initial) {
        host.push_back({"icon_set", {String, String, String, String, String}, Nil, [this](Args a) -> ScriptValue {
            load(a);
            return {};
        }});
        host.push_back({"node", {String, String}, Nil, [this](Args a) -> ScriptValue {
            if (_nodes.size() >= 64) throw std::runtime_error("Too many diagram nodes");
            const auto &id = string(a[0]);
            const auto &action = string(a[1]);
            if (action.size() > 128) throw std::runtime_error("Diagram action too long");
            auto button = _frame.control(id, {-1, -1, 0, 0}, true).control;
            if (!action.empty()) _frame._bind(button, action);
            _nodes.emplace(id, Node{button});
            return {};
        }});
    }
    host.push_back({"place", {String, String, Integer, Integer, Integer, Integer, Integer}, Nil,
                    [this](Args a) -> ScriptValue {
        auto &node = _nodes.at(string(a[0]));
        if (node.icon) throw std::runtime_error("Duplicate node placement");
        node.icon = &_icons.at(string(a[1]));
        node.button->bounds = region(a.subspan(2));
        node.row = number(a[6], 0, 65535);
        return {};
    }});
    host.push_back({"legend", {String, String, Integer, Integer, Integer, Integer, String, String, String, String},
                    Nil, [this](Args a) -> ScriptValue {
        label(a);
        return {};
    }});
    host.push_back({"dash", {Integer, Integer, Integer, Integer, Integer, Integer, Integer, Integer, Integer},
                    Nil, [this](Args a) -> ScriptValue {
        const SDL_Point from{number(a[0], 0, 1023), number(a[1], 0, 767)};
        const SDL_Point to{number(a[2], 0, 1023), number(a[3], 0, 767)};
        if (_lines.size() >= 64 || (from.x != to.x && from.y != to.y))
            throw std::runtime_error("Expected a bounded axis-aligned path");
        const int period = number(a[5], 2, 1024);
        _lines.push_back({from, to, packedColor(a[4]), period, number(a[6], 1, period),
                          number(a[7], 0, 65535), number(a[8], 1, 60000)});
        return {};
    }});
    return host;
}

int ViewDiagram::row(const Button &button) const {
    const auto node = _nodes.find(button.id());
    return node == _nodes.end() ? 0 : node->second.row;
}

void ViewDiagram::draw(std::uint32_t now) {
    _frame.draw(false, [&] {
        for (const auto &line : _lines) line.draw(_frame._renderer, now);
        for (const auto &[id, node] : _nodes) {
            if (!node.icon) continue;
            const auto state = _frame._controls.buttons().state(node.button);
            const auto &bounds = node.button->bounds;
            node.icon->images[static_cast<unsigned>(state)]->draw(bounds.x, bounds.y, node.icon->mode);
        }
        for (const auto &label : _labels) _frame._painter.draw(label);
    });
}
}
