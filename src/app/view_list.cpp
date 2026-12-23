// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_list.h"
#include "app/view_arguments.h"
#include <algorithm>

namespace HackerElite {
namespace {
using namespace ViewArguments;
using Args = std::span<const ScriptValue>;
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}

SDL_Rect region(Args args) {
    SDL_Rect area{number(args[0], 0, 1023), number(args[1], 0, 767),
                  number(args[2], 1, 1024), number(args[3], 1, 768)};
    if (area.x + area.w > 1024 || area.y + area.h > 768)
        throw std::runtime_error("Region exceeds the canvas");
    return area;
}
} // namespace

ViewList::ViewList(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
                   std::string target, Dispatch dispatch)
    : _canvas(renderer, shared, buttons, messages, std::move(target), 0,
              [dispatch](const std::shared_ptr<Button> &button, std::string action) {
                  button->on(PointerAction::Up, [dispatch, action = std::move(action)](Button &) { dispatch(action, 0); });
              }),
      _dispatch(std::move(dispatch)) {}

void ViewList::layoutBindings(std::vector<ScriptHostFunction> &host) {
    using enum ScriptKind;
    const auto tips = [this](Args a) {
        return ScrollBarText{_canvas.lookup(string(a[0])).message.text, _canvas.lookup(string(a[1])).message.text,
                             _canvas.lookup(string(a[2])).message.text};
    };
    host.push_back({"list", {String, Integer, Integer, Integer, Integer, Integer, Integer, String}, Nil,
        [this](Args a) -> ScriptValue {
            if (!_slots.empty()) throw std::runtime_error("Duplicate list");
            const auto &prefix = string(a[0]);
            const int x = number(a[1], 0, 1023), y = number(a[2], 0, 767), w = number(a[3], 1, 1024);
            const int pitch = number(a[4], 1, 768), h = number(a[5], 1, pitch), size = number(a[6], 1, 64);
            if (prefix.empty() || prefix.size() > 128 || prefix.find('\0') != prefix.npos ||
                x + w > 1024 || y + pitch * (size - 1) + h > 768 || string(a[7]).size() > 128)
                throw std::runtime_error("Invalid list geometry or identity");
            for (int i = 0; i < size; ++i) {
                const auto id = prefix + std::to_string(i);
                if (_canvas._controls.buttons().get(id)) throw std::runtime_error("Duplicate list control");
                _bounds.push_back({x, y + i * pitch, w, h});
                auto button = _canvas._controls.add(id, _bounds.back());
                button->on(PointerAction::Up, [send = _dispatch, action = string(a[7]), i](Button &) {
                    send(action, i + 1);
                });
                _slots.push_back(std::move(button));
            }
            return {};
        }});
    host.push_back({"scrollbar", {String, Integer, Integer, Integer, String, String, String, String}, Nil,
        [this, tips](Args a) -> ScriptValue {
            const int x = number(a[1], 0, 1009), y = number(a[2], 0, 737), h = number(a[3], 31, 768 - y);
            if (_scroll || _slots.empty() || string(a[4]).size() > 128)
                throw std::runtime_error("Expected one scrollbar after list creation");
            _scroll = std::make_unique<ScrollBar>(_canvas._controls.buttons(), string(a[0]), SDL_Rect{x, y, 15, h},
                static_cast<int>(_slots.size()), loadScrollBarImages(*_canvas._shared.resources),
                [this, action = string(a[4])](int index) {
                    if (index == _offset) return;
                    _scroll->publishRange(_count, _offset);
                    _dispatch(action, index);
                }, tips(a.subspan(5)));
            _rail = std::make_unique<ScrollBarView>(_canvas._renderer, _canvas._shared.assets->theme, *_scroll);
            return {};
        }});
    host.push_back({"document", {String, Integer, Integer, Integer, Integer, String, String, String}, Nil,
        [this, tips](Args a) -> ScriptValue {
            if (_document) throw std::runtime_error("Duplicate document");
            const auto &shared = _canvas._shared;
            _document = std::make_unique<ScrollText>(_canvas._renderer, shared.data, shared.assets->fonts,
                shared.assets->theme, _canvas._controls.buttons(), *shared.resources, string(a[0]), region(a.subspan(1)),
                WrappedTextInput{"", shared.locale, !_canvas._localized}, tips(a.subspan(5)),
                ScrollTextOptions{.panelBackground = true});
            return {};
        }});
}

struct ViewList::Batch {
    ViewList &list;
    ViewCanvas &canvas;
    const Model &model;
    std::map<std::string, CatalogSelection> values;
    Gradients gradients;
    std::vector<Row> rows;
    std::optional<WrappedTextInput> document;
    int offset = -1, duration = 0;

    Batch(ViewList &owner, const Model &source) : list(owner), canvas(owner._canvas), model(source) {}

    std::string retain(std::optional<CatalogSelection> value) {
        if (!value) return {};
        const auto id = "@" + std::to_string(values.size());
        values.emplace(id, std::move(*value));
        return id;
    }
    CatalogSelection lookup(const ScriptValue &ref) const {
        const auto &key = string(ref);
        return key.starts_with('@') ? values.at(key) : canvas.lookup(key);
    }
    int visibleIndex(const ScriptValue &value) const {
        const int index = number(value, 1, model.count);
        if (offset < 0 || index <= offset || index > offset + int(list._slots.size()))
            throw std::runtime_error("List cell outside the visible range");
        return index;
    }
    void addRow(Args a) {
        const auto slot = number(a[0], 1, static_cast<int>(list._slots.size()));
        if (slot != int(rows.size()) + 1) throw std::runtime_error("List rows must be consecutive");
        const auto &theme = canvas._shared.assets->theme;
        const auto &area = list._bounds.front();
        const auto colors = std::pair{string(a[2]), string(a[3])};
        auto &background = gradients[colors];
        if (const auto it = list._gradients.find(colors); it != list._gradients.end())
            background = it->second;
        if (!background) {
            auto pixels = makeButtonBackground(area.w, area.h, theme.color(colors.first), theme.color(colors.second));
            background = std::make_shared<ImageTexture>(canvas._renderer, pixels);
        }
        rows.push_back({lookup(a[1]).message.text, background, theme.color(string(a[4])).rgb(), {}});
    }
    void addLine(Args a) {
        if (rows.empty()) throw std::runtime_error("Line requires a row");
        const auto &row = list._bounds[rows.size() - 1];
        auto box = region(a.subspan(1));
        box.x += row.x;
        box.y += row.y;
        if (box.x + box.w > row.x + row.w || box.y + box.h > 768 || box.w <= 10)
            throw std::runtime_error("Line exceeds list region");
        const auto &shared = canvas._shared;
        auto line = prepareRemoteText(shared.data, shared.assets->fonts, lookup(a[0]), RemoteTextStyle::ClippedText,
                                      box, !canvas._localized);
        rows.back().lines.push_back({std::move(line), static_cast<std::uint8_t>(number(a[5], 0, 255))});
    }
    void bindings(std::vector<ScriptHostFunction> &host) {
        using enum ScriptKind;
        host.push_back({"range", {Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
            const int count = std::max(0, model.count);
            if (offset >= 0 || list._slots.empty() || number(a[0], 0, count) != count)
                throw std::runtime_error("Expected one range matching the model");
            offset = number(a[1], 0, std::max(0, count - int(list._slots.size())));
            return {};
        }});
        host.push_back({"cell", {Integer, String}, String, [this](Args a) {
            const int index = std::get<std::int64_t>(a[0]) == 0 ? 0 : visibleIndex(a[0]);
            return retain(model.cell(index, string(a[1])));
        }});
        host.push_back({"selected", {Integer}, Boolean, [this](Args a) {
            return model.selected(visibleIndex(a[0]));
        }});
        host.push_back({"empty", {String}, Boolean, [this](Args a) {
            return string(a[0]).empty() || lookup(a[0]).message.text.empty();
        }});
        host.push_back({"firstLine", {String}, String, [this](Args a) -> ScriptValue {
            if (string(a[0]).empty()) return std::string{};
            auto value = lookup(a[0]);
            const auto end = value.message.text.find('\n');
            if (!end || end == std::string::npos) return std::string{};
            value.message.text.resize(end);
            return retain(std::move(value));
        }});
        host.push_back({"row", {Integer, String, String, String, String}, Nil,
                        [this](Args a) -> ScriptValue { addRow(a); return {}; }});
        host.push_back({"line", {String, Integer, Integer, Integer, Integer, Integer}, Nil,
                        [this](Args a) -> ScriptValue { addLine(a); return {}; }});
        host.push_back({"display", {String, Integer}, Nil, [this](Args a) -> ScriptValue {
            if (document) throw std::runtime_error("Duplicate document change");
            duration = number(a[1], 0, 60000);
            if (string(a[0]).empty()) document = WrappedTextInput{"", canvas._shared.locale, !canvas._localized};
            else document = wrappedTextInput(lookup(a[0]), !canvas._localized);
            return {};
        }});
    }
    void publish(std::uint32_t now) {
        const int count = std::max(0, model.count);
        if (offset < 0 || !list._scroll || !list._document ||
            int(rows.size()) != std::min(count - offset, int(list._slots.size())))
            throw std::runtime_error("Incomplete list composition");
        if (document) {
            std::unique_ptr<Reveal> next;
            if (duration) {
                next = std::make_unique<Reveal>(Reveal{CaptionReveal(canvas._shared.data), *document});
                next->caption.start(document->text, now, duration);
                next->shown.text.clear();
            }
            list._document->setText(std::move(*document), duration ? TextPublication::StartReveal : TextPublication::Committed);
            list._document->scrollToTop();
            list._reveal = std::move(next);
        }
        for (std::size_t i = 0; i < list._slots.size(); ++i) {
            auto &button = *list._slots[i];
            button.bounds = i < rows.size() ? list._bounds[i] : SDL_Rect{-2, -2, 0, 0};
            if (i < rows.size()) button.caption.swap(rows[i].caption);
            else button.caption.clear();
        }
        list._rows = std::move(rows);
        list._gradients = std::move(gradients);
        list._count = count;
        list._offset = offset;
        list._scroll->publishRange(count, offset);
    }
};

void ViewList::compose(const std::string &state, const std::string &address, const Model &model, std::uint32_t now) {
    const bool initial = _registrations.empty();
    std::vector<ScriptHostFunction> host;
    if (initial) {
        host = _canvas.bindings();
        layoutBindings(host);
    }
    Batch batch(*this, model);
    batch.bindings(host);
    const std::array<ScriptValue, 6> args{state, address, initial, std::int64_t(model.count),
                                          model.hasSelection, model.selectionChanged};
    if (_canvas._shared.content->invokeView(_canvas._target, "compose", args, std::move(host)) != "list")
        throw std::runtime_error("Expected a list view");
    batch.publish(now);
    if (initial) {
        _registrations = _document->registrations();
        const auto &rail = _scroll->registrations();
        _registrations.insert(_registrations.end(), rail.begin(), rail.end());
        const auto &controls = _canvas.registrations();
        _registrations.insert(_registrations.end(), controls.begin(), controls.end());
    }
}

void ViewList::event(const SDL_Event &event) {
    _scroll->event(_canvas._renderer, event);
    _document->event(event);
}

void ViewList::update(std::uint32_t now) {
    _now = now;
    _canvas.update(now);
    if (!_reveal) return;
    try {
        const bool done = _reveal->caption.update(now);
        if (_reveal->shown.text != _reveal->caption.text()) {
            _reveal->shown.text = _reveal->caption.text();
            _document->setText(_reveal->shown, TextPublication::Reveal);
        }
        if (done) _reveal.reset();
    } catch (...) {
        _reveal.reset();
        throw;
    }
}
bool ViewList::animating() const { return _reveal || _canvas.animating(_now); }

void ViewList::drawRows() {
    auto &renderer = _canvas._renderer;
    for (std::size_t i = 0; i < _rows.size(); ++i) {
        const auto &row = _rows[i];
        const auto bounds = _slots[i]->bounds;
        row.background->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
        if (_canvas._controls.buttons().state(_slots[i]) == ButtonState::Highlighted) {
            const SDL_FRect frame{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
            check(SDL_SetRenderDrawColor(&renderer, row.border.r, row.border.g, row.border.b, 255));
            check(SDL_RenderRect(&renderer, &frame));
        }
        for (const auto &line : row.lines) _canvas._painter.draw(line.text, line.opacity);
    }
    _rail->draw(*_scroll);
    check(SDL_SetRenderClipRect(&renderer, nullptr));
    _document->draw();
}
void ViewList::draw() { _canvas.draw(false, [this] { drawRows(); }); }
} // namespace HackerElite
