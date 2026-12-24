// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_menu.h"
#include "app/view_arguments.h"
#include "ui/restore_clip.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
using namespace ViewArguments;
using Args = std::span<const ScriptValue>;

void translate(RemoteText &text, int dy) {
    text.bounds.y += dy;
    if (text.shaped) {
        text.shaped->bounds.y += dy;
        if (text.shaped->baseline) *text.shaped->baseline += dy;
    }
}

int level(const ScriptValue &value, int depth) {
    return number(value, 1, depth) - 1;
}
} // namespace

ViewMenu::ViewMenu(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, std::string target,
                   Dispatch dispatch)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _target(std::move(target)), _dispatch(std::move(dispatch)),
      _backgrounds(renderer, shared.assets->theme), _painter(renderer, shared.assets->fonts, shared.assets->theme) {}

CatalogSelection ViewMenu::text(std::string_view key, const MessageArguments &arguments) const {
    return _shared.content->viewText(_target, _shared.locale, key, arguments);
}

void ViewMenu::prepare(Row &row, const std::string &label, const std::optional<Item> &item) const {
    const bool reference = !_shared.localized && _shared.locale == "en";
    const auto &fonts = _shared.assets->fonts;
    auto &b = row.origin;
    if (!item) {
        row.label = prepareRemoteText(_shared.data, fonts, text(label), RemoteTextStyle::Button, b, reference);
        return;
    }
    const int inset = item->inset;
    if (!label.empty() || inset + item->suffixWidth >= b.w) throw std::runtime_error("Invalid menu item columns");
    const auto width = [&](const CatalogSelection &value, int minimum) {
        if (reference && referenceText(value)) return minimum;
        const auto line = prepareTextLine(_shared.data, value.message.text, value.message.locale, "menu.label", fonts,
                                          {b.x, b.y, 1024 - b.x, b.h}, FontRole::Small);
        return std::max(minimum, line.lines.front().right - line.lines.front().left + 4);
    };
    const int right = width(item->suffix, item->suffixWidth);
    const int left = width(item->caption, b.w - inset - item->suffixWidth);
    b.w = left + right + inset;
    if (b.w > 1024 - b.x) throw std::runtime_error("Menu label exceeds the available width");
    row.label = prepareRemoteText(_shared.data, fonts, item->caption, RemoteTextStyle::MenuLabel,
                                  {b.x + inset, b.y, left, b.h}, reference);
    row.suffix = prepareRemoteText(_shared.data, fonts, item->suffix, RemoteTextStyle::MenuLabel,
                                   {b.x + b.w - right, b.y, right, b.h}, reference);
    row.tag = item->tag;
    row.value = item->value;
}

void ViewMenu::Batch::item(Item value) {
    if (_item) throw std::runtime_error("Duplicate menu item");
    _item = std::move(value);
}

void ViewMenu::Batch::row(Args a) {
    if (_level < 0 || _rows.size() >= 256) throw std::runtime_error("Invalid menu row count");
    auto &row = _rows.emplace_back();
    row.id = string(a[0]);
    row.hover = string(a[9]);
    row.release = string(a[10]);
    if (row.id.empty() || row.id.size() > 128 || row.id.find('\0') != row.id.npos ||
        row.hover.size() > 128 || row.release.size() > 128)
        throw std::runtime_error("Invalid menu row identity or action");
    const int x = number(a[3], 0, 1023), y = number(a[4], -8192, 767);
    row.origin = {x, y, number(a[5], 1, 1024 - x), number(a[6], 1, std::min(64, 768 - y))};
    row.target = number(a[7], -8192, 768 - row.origin.h);
    row.start = _now;
    row.duration = number(a[8], 0, INT32_MAX);
    row.rate = row.duration ? float(row.target - row.origin.y) / float(row.duration) : 0;
    row.pressable = std::get<bool>(a[11]);
    row.opacity = std::uint8_t(number(a[12], 0, 255));
    if (!string(a[2]).empty()) row.tooltip = _menu.text(string(a[2])).message.text;
    _menu._buttons.validateTooltip(row.tooltip);
    _menu.prepare(row, string(a[1]), _item);
    _item.reset();
}

std::vector<ScriptHostFunction> ViewMenu::Batch::bindings() {
    using enum ScriptKind;
    return {
        {"menu", {Integer}, Nil, [this](Args a) -> ScriptValue {
            if (_level >= 0) throw std::runtime_error("Duplicate menu replacement");
            _level = level(a[0], depth);
            if (_level && _menu._layers[_level - 1].rows.empty()) throw std::runtime_error("Missing parent menu");
            return {};
        }},
        {"row", {String, String, String, Integer, Integer, Integer, Integer, Integer, Integer, String, String,
                 Boolean, Integer}, Nil, [this](Args a) -> ScriptValue {
            row(a);
            return {};
        }},
        {"size", {Integer}, Integer, [this](Args a) { return std::int64_t(_menu._layers[level(a[0], depth)].rows.size()); }},
        {"selected", {Integer}, String, [this](Args a) { return _menu._layers[level(a[0], depth)].focus.id; }},
        {"retain", {Integer, String, Boolean, Integer, String}, Nil, [this](Args a) -> ScriptValue {
            const int i = level(a[0], depth);
            const auto &rows = _menu._layers[i].rows;
            const auto &id = string(a[1]), &action = string(a[4]);
            if (_focus[i] || action.size() > 128 || (id.empty() && !action.empty()) ||
                (!id.empty() && std::ranges::find(rows, id, &Row::id) == rows.end()))
                throw std::runtime_error("Invalid menu focus");
            _focus[i] = Focus{id, action, std::get<bool>(a[2]), _now, std::uint32_t(number(a[3], 0, INT32_MAX))};
            return {};
        }}
    };
}

void ViewMenu::Batch::publish(bool initial, bool closing) {
    if (_item || (initial && _level != 0) || (_level == 0 && _rows.empty()))
        throw std::runtime_error("Incomplete menu");
    if (closing) {
        if (_level >= 0 || std::ranges::any_of(_focus, [](const auto &f) { return f.has_value(); }))
            throw std::runtime_error("Menu changes conflict with closing");
        return;
    }
    if (_level >= 0) {
        for (int i = _level; i < depth; ++i)
            if (_focus[i]) throw std::runtime_error("Cannot focus a replaced menu");
        _menu.replace(_level, std::move(_rows));
    }
    for (int i = 0; i < depth; ++i)
        if (_focus[i]) _menu._layers[i].focus = std::move(*_focus[i]);
}

void ViewMenu::replace(int index, std::vector<Row> rows) {
    std::vector<std::shared_ptr<Button>> removed;
    for (int i = index; i < depth; ++i)
        for (const auto &row : _layers[i].rows) removed.push_back(row.control);
    ButtonManager::Replacement transaction(_buttons, removed);
    for (auto &row : rows) {
        if (_buttons.get(row.id)) throw std::runtime_error("Menu control is already owned");
        row.control = _buttons.add(row.id, row.origin);
        auto &button = row.control;
        button->caption = row.label.text + (row.suffix ? row.suffix->text : "");
        button->tooltip = row.tooltip;
        if (!row.pressable) button->on(PointerAction::Down, {});
        if (!row.hover.empty())
            button->on(PointerAction::Move, [send = _dispatch, action = row.hover](Button &b) { send(action, b, Event::Hover); });
        if (row.release.empty()) button->on(PointerAction::Up, {});
        else button->on(PointerAction::Up, [send = _dispatch, action = row.release](Button &b) { send(action, b, Event::Release); });
    }
    for (int i = index; i < depth; ++i) _layers[i] = {};
    _layers[index].rows = std::move(rows);
    transaction.commit(ButtonManager::Replacement::Interaction::Retain);
}

const ViewMenu::Row *ViewMenu::find(const Button &button) const {
    for (const auto &layer : _layers)
        for (const auto &row : layer.rows)
            if (row.control.get() == &button) return &row;
    return nullptr;
}

bool ViewMenu::registered() const {
    for (const auto &layer : _layers)
        for (const auto &row : layer.rows)
            if (!_buttons.contains(row.control)) return false;
    return true;
}

void ViewMenu::clear() {
    for (auto &layer : _layers) {
        for (const auto &row : layer.rows) _buttons.remove(row.control);
        layer = {};
    }
}

void ViewMenu::raise() {
    for (const auto &layer : _layers)
        for (const auto &row : layer.rows)
            if (_buttons.contains(row.control)) _buttons.bringToFront(row.id);
}

bool ViewMenu::animating(std::uint32_t now) const {
    for (const auto &layer : _layers)
        for (const auto &row : layer.rows)
            if (now - row.start < row.duration) return true;
    return false;
}

void ViewMenu::update(std::uint32_t now, bool running) {
    for (auto &layer : _layers)
        for (auto &row : layer.rows) {
            const auto elapsed = now - row.start;
            if (elapsed >= 0x80000000u) continue;
            const int y = elapsed >= row.duration ? row.target : row.origin.y + static_cast<int>(double(elapsed) * row.rate);
            const int dy = y - row.control->bounds.y;
            translate(row.label, dy);
            if (row.suffix) translate(*row.suffix, dy);
            row.control->bounds.y = y;
        }
    if (!running) return;
    for (auto &layer : _layers) {
        auto &focus = layer.focus;
        const auto elapsed = now - focus.start;
        if (focus.action.empty() || elapsed >= 0x80000000u || elapsed < focus.delay) continue;
        const auto row = std::ranges::find(layer.rows, focus.id, &Row::id);
        auto action = std::exchange(focus.action, {});
        _dispatch(action, *row->control, Event::Timer);
        return;
    }
}

void ViewMenu::draw() {
    const RestoreClip restore(&_renderer);
    for (const auto &layer : _layers)
        for (const auto &row : layer.rows) {
            const auto bounds = row.control->bounds;
            if (bounds.y < 0) continue;
            if (!SDL_SetRenderClipRect(&_renderer, nullptr)) throw std::runtime_error(SDL_GetError());
            const bool selected = layer.focus.id == row.id;
            auto state = _buttons.state(row.control);
            if (selected && layer.focus.highlight && state == ButtonState::Normal) state = ButtonState::Highlighted;
            _backgrounds.button(bounds, state);
            const auto alpha = selected || state != ButtonState::Normal ? 255 : row.opacity;
            _painter.draw(row.label, alpha);
            if (row.suffix) _painter.draw(*row.suffix, alpha);
        }
}
} // namespace HackerElite
