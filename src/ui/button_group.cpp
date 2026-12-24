// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/button_group.h"
#include "app/view_arguments.h"
#include "ui/view_image.h"
#include <algorithm>

namespace HackerElite {
namespace {
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }

void validateCaption(const std::string &text) {
    if (text.size() > 63 || !std::ranges::all_of(text, [](unsigned char c) { return c >= 32 && c < 127; }))
        throw std::invalid_argument("Control caption requires at most 63 printable ASCII bytes");
}
}

ButtonGroup::Part &ButtonGroup::add(Kind kind, const std::string &id, SDL_Rect bounds) {
    const auto dot = id.find('.');
    if (dot == id.npos || !scriptIdentifier(id.substr(0, dot)) || !scriptIdentifier(id.substr(dot + 1)) ||
        id.starts_with("loading.") || _visible || !_controls.empty() || _parts.size() >= 32 ||
        std::ranges::find(_parts, id, &Part::id) != _parts.end())
        throw std::invalid_argument("Invalid or duplicate group control");
    return _parts.emplace_back(Part{kind, id, bounds, {}, {}});
}

std::size_t ButtonGroup::find(const std::string &id, Kind kind) const {
    auto part = std::ranges::find(_parts, id, &Part::id);
    if (!_visible || part == _parts.end() || part->kind != kind)
        throw std::invalid_argument("Unknown or hidden group control");
    return static_cast<std::size_t>(part - _parts.begin());
}

void ButtonGroup::bind(std::vector<ScriptHostFunction> &host) {
    using namespace ViewArguments;
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    host.push_back({"group_panel", {String, Integer, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
        add(Kind::Panel, string(a[0]), region(a.subspan(1)));
        return {};
    }});
    host.push_back({"group_field", {String, Integer, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
        add(Kind::Field, string(a[0]), region(a.subspan(1)));
        return {};
    }});
    host.push_back({"group_image", {String, String, String, String, Integer, Integer, Integer, Integer}, Nil,
        [this](Args a) -> ScriptValue {
            if (!_resources) throw std::runtime_error("Image button requires selected resources");
            auto &part = add(Kind::Image, string(a[0]), region(a.subspan(4)));
            validateCaption(string(a[1]));
            part.caption = string(a[1]);
            auto art = std::make_shared<Art>();
            art->normal = loadViewImage(*_resources, string(a[2]), 85, _images++, _bytes, 32);
            art->active = loadViewImage(*_resources, string(a[3]), 85, _images++, _bytes, 32);
            part.art = std::move(art);
            return {};
        }});
    host.push_back({"group_show", {}, Nil, [this](Args) -> ScriptValue {
        if (_parts.empty()) throw std::invalid_argument("Empty button group");
        _visible = true;
        return {};
    }});
    host.push_back({"group_text", {String, String}, Nil, [this](Args a) -> ScriptValue {
        auto &field = _parts[find(string(a[0]), Kind::Field)];
        validateCaption(string(a[1]));
        _font->shapeRun(string(a[1]), {TextDirection::LeftToRight, "Latn", "en"});
        field.caption = string(a[1]);
        return {};
    }});
    host.push_back({"group_highlight", {String}, Nil, [this](Args a) -> ScriptValue {
        _highlight = find(string(a[0]), Kind::Image);
        return {};
    }});
    host.push_back({"group_hide", {}, Nil, [this](Args) -> ScriptValue {
        _visible = false;
        _highlight.reset();
        for (auto &part : _parts)
            if (part.kind == Kind::Field) part.caption.clear();
        return {};
    }});
}

bool ButtonGroup::registered(const ButtonManager &buttons) const {
    return !_controls.empty() && std::ranges::all_of(_controls, [&](const auto &button) { return buttons.contains(button); });
}

void ButtonGroup::remove(ButtonManager &buttons) {
    for (const auto &button : _controls) buttons.remove(button);
    _controls.clear();
    _visible = false;
}

void ButtonGroup::raise(ButtonManager &buttons) const noexcept {
    for (const auto &button : _controls)
        if (buttons.contains(button)) buttons.bringToFront(button->id());
}

void ButtonGroup::publish(ButtonManager &buttons) {
    if (!_visible) return remove(buttons);
    if (_controls.empty()) {
        ButtonManager::Replacement registration(buttons, {});
        for (const auto &part : _parts) {
            if (buttons.get(part.id)) throw std::runtime_error("Group control is already owned");
            auto button = buttons.add(part.id, part.bounds);
            if (part.kind == Kind::Panel)
                for (auto action : {PointerAction::Up, PointerAction::Down, PointerAction::Move})
                    button->on(action, {});
            button->caption = part.caption;
            _controls.push_back(std::move(button));
        }
        registration.commit(ButtonManager::Replacement::Interaction::Retain);
    } else {
        if (!registered(buttons)) throw std::runtime_error("Group registrations changed");
        for (std::size_t i = 0; i < _parts.size(); ++i)
            if (_parts[i].kind == Kind::Field) _controls[i]->caption = _parts[i].caption;
    }
    if (_highlight) buttons.highlight(_controls[*_highlight]);
    _highlight.reset();
    raise(buttons);
}

ButtonGroupView::ButtonGroupView(SDL_Renderer &renderer, const Font &font, const Theme &theme)
    : _renderer(&renderer), _font(&font), _foreground(theme.color("DefaultText").rgb()),
      _border(theme.color("PanelBorder").rgb()), _backgrounds(renderer, theme), _text(renderer, font) {}

void ButtonGroupView::prepare(const ButtonGroup &group) {
    _textures.resize(group._parts.size());
    for (std::size_t i = 0; i < group._parts.size(); ++i) {
        const auto &art = group._parts[i].art;
        if (art && _textures[i].art != art)
            _textures[i] = {art, std::make_unique<ImageTexture>(*_renderer, art->normal),
                            std::make_unique<ImageTexture>(*_renderer, art->active)};
    }
}

void ButtonGroupView::draw(const ButtonGroup &group, const ButtonManager &buttons) {
    if (!group._visible) return;
    prepare(group);
    for (std::size_t i = 0; i < group._controls.size(); ++i) {
        const auto &button = group._controls[i];
        if (!buttons.contains(button)) continue;
        const auto bounds = button->bounds;
        check(SDL_SetRenderClipRect(_renderer, &bounds));
        switch (group._parts[i].kind) {
        case ButtonGroup::Kind::Panel: {
            _backgrounds.panel(bounds);
            check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
            check(SDL_SetRenderDrawColor(_renderer, _border.r, _border.g, _border.b, 255));
            SDL_FRect border;
            SDL_RectToFRect(&bounds, &border);
            check(SDL_RenderRect(_renderer, &border));
            break;
        }
        case ButtonGroup::Kind::Image: {
            const auto &pair = _textures[i];
            const auto &texture = buttons.state(button) == ButtonState::Normal ? pair.normal : pair.active;
            texture->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
            break;
        }
        case ButtonGroup::Kind::Field:
            _backgrounds.button(bounds, buttons.state(button));
            _text.drawLegacy(button->caption, bounds.x + (bounds.w - _font->layoutLegacy(button->caption).width) / 2,
                             bounds.y + bounds.h / 2 + 2, _foreground);
            break;
        }
    }
    check(SDL_SetRenderClipRect(_renderer, nullptr));
}
} // namespace HackerElite
