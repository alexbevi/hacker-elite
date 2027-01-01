// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_list.h"
#include "app/view_arguments.h"
#include "app/view_audio.h"
#include "content/view_action.h"
#include "game/game_date_text.h"
#include <algorithm>
#include <sstream>

namespace HackerElite {
namespace {
using namespace ViewArguments;
using Args = std::span<const ScriptValue>;
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}

} // namespace

ViewList::ViewList(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons, MessageBox &messages,
                   std::string target, Dispatch dispatch, Button::Callback hover)
    : _canvas(renderer, shared, buttons, messages, std::move(target), 0,
              [dispatch, hover](const std::shared_ptr<Button> &button, std::string action) {
                  if (hover) button->on(PointerAction::Move, hover);
                  button->on(PointerAction::Up, [dispatch, action = std::move(action)](Button &) { dispatch(action, 0); });
              }),
      _dispatch(std::move(dispatch)), _hover(std::move(hover)) {}

ViewList::ViewList(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons, MessageBox &messages,
                   std::string target, std::uint32_t now, ViewCanvas::Bind bind)
    : _canvas(renderer, shared, buttons, messages, std::move(target), now, std::move(bind)), _now(now) {}

std::string ViewList::composeCanvas(Args args, std::uint32_t now, std::optional<ScriptHostFunction> query) {
    _now = now;
    _canvas._started = now;
    auto host = _canvas.bindings();
    if (query) host.push_back(std::move(*query));
    auto role = _canvas._shared.content.invokeView(_canvas._target, "compose", args, std::move(host));
    _registrations = _canvas.registrations();
    if (_registrations.empty()) throw std::runtime_error("Empty remote view");
    _canvas.draw(true);
    return role;
}

ViewCanvas::Caption ViewList::prepareLabel(std::string_view id, const CatalogSelection &value) {
    const auto &items = _canvas._items;
    const auto item = std::ranges::find_if(items, [&](const auto &entry) { return entry.control->id() == id; });
    if (item == items.end() || !item->text || item->duration || item->caption)
        throw std::runtime_error("Expected a stationary label");
    auto caption = _canvas.prepareCaption(static_cast<std::size_t>(item - items.begin()), value, item->text->style);
    caption.label.ink = item->text->ink;
    _canvas._painter.draw(caption.label, 0);
    return caption;
}

ViewCanvas::Caption ViewList::alternateCaption(const std::string &key) const {
    const auto &items = _canvas._items;
    if (items.empty() || !items.back().button || !items.back().text ||
        items.back().text->style != RemoteTextStyle::Button)
        throw std::runtime_error("Alternate caption requires a button label");
    return _canvas.prepareCaption(items.size() - 1, _canvas.lookup(key), RemoteTextStyle::Button);
}

ScriptHostFunction ViewList::feedbackBinding() {
    using enum ScriptKind;
    return {"feedback", {String, String, String}, Nil, [this](Args args) -> ScriptValue {
        if (_feedback.size() >= 16 || !_feedback.try_emplace(string(args[0]), string(args[1]), string(args[2])).second)
            throw std::runtime_error("Invalid view feedback");
        return {};
    }};
}

void ViewList::showFeedback(const std::string &reason, std::uint32_t now, const MessageBox::Callback &publish) {
    const auto &[title, body] = _feedback.at(reason);
    if (!publish) return showError(title, body, now);
    if (!_canvas.showErrorWith(title, body, now, publish))
        throw std::logic_error("Dialog cannot publish feedback while a message is visible");
}

void ViewList::showError(const std::string &title, const std::string &body, std::uint32_t now) {
    _canvas.showError(title, body, now);
}

void ViewList::setIndicator(bool enabled) noexcept {
    if (!_canvas._indicator) return;
    auto &indicator = *_canvas._indicator;
    if (indicator.enabled == enabled) return;
    indicator.control->caption.swap(indicator.alternate);
    indicator.enabled = enabled;
}

SDL_Rect ViewList::surfaceBounds() const {
    if (!_canvas._surface) throw std::logic_error("View has no drawing surface");
    return _canvas._surface->bounds;
}

ScriptHostFunction ViewList::captionRegionBinding(std::optional<std::size_t> &index) {
    using enum ScriptKind;
    return {"caption_region", {String, Integer, Integer, Integer, Integer, String, String}, Nil,
        [this, &index](Args a) -> ScriptValue {
            if (index) throw std::runtime_error("Duplicate caption region");
            region(a.subspan(1));
            _canvas.add(a, 1, 5);
            index = _canvas._items.size() - 1;
            return {};
        }};
}

ViewAction ViewList::handleEffects(Args args, std::uint32_t now) {
    using enum ScriptKind;
    std::optional<Outline> outline;
    std::optional<PlaySound> sound;
    ScriptHostFunction expand{"expand_outline", {Integer, Integer, Integer, Integer, Integer, Integer, Integer, Integer},
        Nil, [&](Args a) -> ScriptValue {
            if (outline || _outlines.size() >= 256) throw std::runtime_error("Too many animated outlines");
            const int x = number(a[0], 1, 1023);
            const int y = number(a[1], 1, 767);
            const int w = 2 * std::min(x, 1024 - x);
            const int h = 2 * std::min(y, 768 - y);
            outline.emplace(x, y, number(a[2], 1, w), number(a[3], 1, h), number(a[4], 1, w),
                            number(a[5], 1, h), packedColor(a[6]), now, number(a[7], 1, 60000));
            return {};
        }};
    auto result = handleView(_canvas._shared.content, _canvas._target, args, {expand, ViewAudio::cue("play", sound)});
    if (!result.state.empty() && result.state != string(args.front()))
        throw std::runtime_error("Unexpected form state");
    if (!sound && !outline) return result;
    if (result.command || result.state.empty()) throw std::runtime_error("Effects require a local action");
    if (sound) {
        if (_sounds.size() >= maxPendingSoundCommands) throw std::runtime_error("Sound command queue is full");
        _sounds.reserve(_sounds.size() + 1);
    }
    if (outline) _outlines.push_back(*outline);
    if (sound) _sounds.emplace_back(std::move(*sound));
    _now = now;
    return result;
}

void ViewList::resumeEffects(ViewList &previous) noexcept {
    _outlines = std::move(previous._outlines);
    _sounds = std::move(previous._sounds);
}

void ViewList::showLines(int first) {
    if (!_pagedLabel || first < 0 || first > _windowLines.last)
        throw std::runtime_error("Invalid text offset");
    auto &item = _canvas._items.at(*_pagedLabel);
    const auto &lines = item.text->shaped->lines;
    const auto begin = lines.begin() + first;
    std::vector<TextBoxLine> visible(begin, begin + _windowLines.capacity);
    item.shown->shaped->lines.swap(visible);
    _windowLines.first = first;
}

bool ViewList::revealedButton(std::string_view id) const {
    return std::ranges::any_of(_revealButtons, [&](std::size_t index) {
        const auto &item = _canvas._items[index];
        return !item.hidden && item.control->id() == id;
    });
}

bool ViewList::inputRegion(std::string_view id) const {
    return _canvas.inputRegion(id);
}

std::unique_ptr<LoginInput> ViewList::prepareInput(InputConfiguration config,
                                                  std::span<const InputFieldReplacement> values) {
    return _canvas.prepareInput(std::move(config), values, registrations(), !localized());
}

int ViewList::highlightRow(int slot) {
    const auto &row = _rows.at(slot - 1);
    _canvas._controls.buttons().highlight(_slots.at(slot - 1));
    return row.group;
}

void ViewList::layoutBindings(std::vector<ScriptHostFunction> &host) {
    using enum ScriptKind;
    const auto tips = [this](Args a) {
        const auto tip = [&](const ScriptValue &id) {
            return string(id).empty() ? std::string{} : _canvas.lookup(string(id)).message.text;
        };
        return ScrollBarText{tip(a[0]), tip(a[1]), tip(a[2])};
    };
    const auto layout = [this](Args a, bool extend = false) {
        if (!_bounds.empty()) throw std::runtime_error("Duplicate list");
        const int x = number(a[0], 0, 1023), y = number(a[1], 0, 767), w = number(a[2], 1, 1024);
        const int pitch = number(a[3], 1, 768), h = number(a[4], 1, pitch), size = number(a[5], 1, extend ? 256 : 64);
        if (x + w > 1024 || (!extend && y + pitch * (size - 1) + h > 768) || string(a[6]).size() > 128)
            throw std::runtime_error("Invalid list geometry or action");
        _window = size;
        for (int i = 0; i < size; ++i) _bounds.push_back({x, y + i * pitch, w, h});
    };
    host.push_back({"paginate", {}, Boolean, [this](Args) -> ScriptValue {
        if (_pagedLabel || _canvas._items.empty()) throw std::runtime_error("Expected one paged label");
        auto &item = _canvas._items.back();
        if (!item.text || item.text->style != RemoteTextStyle::ClippedBody || !item.text->shaped ||
            item.caption || item.shown || item.button || item.link)
            throw std::runtime_error("Paging requires a clipped body");
        const auto &box = *item.text->shaped;
        const int bottom = box.baseline.value() - box.bounds.y + box.below;
        const int capacity = 1 + std::max(0, box.bounds.h - bottom) / box.lineHeight;
        const int count = int(box.lines.size());
        _pagedLabel = _canvas._items.size() - 1;
        _windowLines = {0, std::min(capacity, count), std::max(0, count - capacity)};
        item.shown = item.text;
        item.shown->shaped->lines.resize(_windowLines.capacity);
        return count > capacity;
    }});
    host.push_back({"reveal_button", {Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
        if (_canvas._items.empty()) throw std::runtime_error("Missing reveal button");
        auto &item = _canvas._items.back();
        if (!item.button || !item.text || item.text->style != RemoteTextStyle::Button ||
            item.duration || item.caption || item.hitBox || item.text->text.empty())
            throw std::runtime_error("Expected a stationary button with a caption");
        const auto delay = number(a[0], 0, 60000);
        const auto duration = number(a[1], 1, 60000);
        item.caption.emplace(_canvas._shared.data);
        item.caption->start(item.text->text, _canvas._started + delay, duration);
        _canvas.showPrefix(item);
        item.hidden = true;
        item.control->bounds = {-1, -1, 0, 0};
        _revealButtons.push_back(_canvas._items.size() - 1);
        return {};
    }});
    host.push_back({"list", {String, Integer, Integer, Integer, Integer, Integer, Integer, String}, Nil,
        [this, layout](Args a) -> ScriptValue {
            const auto &prefix = string(a[0]);
            if (prefix.empty() || prefix.size() > 128 || prefix.find('\0') != prefix.npos)
                throw std::runtime_error("Invalid list identity");
            layout(a.subspan(1));
            for (const auto &bounds : _bounds) {
                const auto id = prefix + std::to_string(_slots.size());
                if (_canvas._controls.buttons().get(id)) throw std::runtime_error("Duplicate list control");
                auto button = _canvas._controls.add(id, bounds);
                if (_hover) button->on(PointerAction::Move, _hover);
                button->on(PointerAction::Up, [send = _dispatch, action = string(a[7]), i = int(_slots.size())](Button &) {
                    send(action, i + 1);
                });
                _slots.push_back(std::move(button));
            }
            return {};
        }});
    host.push_back({"keyed_list", {Integer, Integer, Integer, Integer, Integer, Integer, String}, Nil,
        [this, layout](Args a) -> ScriptValue {
            layout(a, _layout == Layout::Form);
            _keyed.emplace(Keyed{string(a[6]), {}, {}});
            return {};
        }});
    host.push_back({"fixed_window", {Integer}, Nil, [this](Args a) -> ScriptValue {
        if (_slots.empty() || _scroll || _backdrop) throw std::runtime_error("Expected a fixed list before its scrollbar");
        _window = number(a[0], 1, int(_slots.size()));
        const auto &first = _bounds.front();
        const int pitch = _bounds.size() > 1 ? _bounds[1].y - first.y : first.h;
        _backdrop = SDL_Rect{first.x, first.y, first.w, std::min(768 - first.y, pitch * int(_slots.size()))};
        return {};
    }});
    host.push_back({"scrollbar", {String, Integer, Integer, Integer, String, String, String, String}, Nil,
        [this, tips](Args a) -> ScriptValue {
            const int x = number(a[1], 0, 1009), y = number(a[2], 0, 737), h = number(a[3], 31, 768 - y);
            if (_scroll || _slots.empty() || string(a[4]).size() > 128)
                throw std::runtime_error("Expected one scrollbar after list creation");
            if (_createScroll) throw std::runtime_error("Duplicate scrollbar");
            _createScroll = [this, id = string(a[0]), x, y, h, action = string(a[4]), text = tips(a.subspan(5))] {
                auto bar = std::make_unique<ScrollBar>(_canvas._controls.buttons(), id, SDL_Rect{x, y, 15, h},
                    _window, loadScrollBarImages(_canvas._shared.resources),
                    [this, send = _dispatch, action](int index) {
                        if (index == _offset && _layout != Layout::Sparse) return;
                        syncScrollbar();
                        send(action, index);
                    }, text);
                _rail = std::make_unique<ScrollBarView>(_canvas._renderer, _canvas._shared.assets.theme, *bar);
                _scroll = std::move(bar);
            };
            if (_layout != Layout::Sparse) _createScroll();
            return {};
        }});
    host.push_back({"row_tip", {String}, Nil, [this](Args a) -> ScriptValue {
        if (_bounds.empty()) throw std::runtime_error("Expected a list before the row tooltip");
        const auto tip = _canvas.lookup(string(a[0])).message.text;
        _canvas._controls.buttons().validateTooltip(tip);
        if (_keyed) _keyed->tooltip = tip;
        for (const auto &slot : _slots) slot->tooltip = tip;
        return {};
    }});
    host.push_back({"column", {String, Integer, Integer, String, String}, Nil, [this](Args a) -> ScriptValue {
        if (_bounds.empty() || _columns.size() >= 8) throw std::runtime_error("Invalid table column");
        const int x = number(a[1], 0, _bounds.front().w - 1);
        _columns.push_back({string(a[0]), x, number(a[2], 1, _bounds.front().w - x), string(a[3]), string(a[4])});
        return {};
    }});
    host.push_back({"panel", {String, Integer, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
        const auto &id = string(a[0]);
        const auto bounds = region(a.subspan(1));
        if (_panel || _document || bounds.w <= 20 || id.empty() || id.size() > 128 || id.find('\0') != id.npos ||
            _canvas._controls.buttons().get(id))
            throw std::runtime_error("Invalid or duplicate panel");
        _panel = _canvas._controls.add(id, bounds);
        _panel->on(PointerAction::Down, {});
        _panel->on(PointerAction::Move, {});
        return {};
    }});
    host.push_back({"document", {String, Integer, Integer, Integer, Integer, String, String, String}, Nil,
        [this, tips](Args a) -> ScriptValue {
            if (_document || _panel) throw std::runtime_error("Duplicate document");
            const auto &shared = _canvas._shared;
            _document = std::make_unique<ScrollText>(_canvas._renderer, shared.data, shared.assets.fonts,
                shared.assets.theme, _canvas._controls.buttons(), shared.resources, string(a[0]), region(a.subspan(1)),
                WrappedTextInput{"", shared.locale, !_canvas._localized}, tips(a.subspan(5)),
                ScrollTextOptions{.panelBackground = _layout != Layout::Form});
            return {};
        }});
}

struct ViewList::Batch {
    ViewList &list;
    ViewCanvas &canvas;
    const Model &model;
    std::map<std::string, CatalogSelection> values;
    Gradients gradients;
    MessageArguments arguments;
    std::vector<Row> rows;
    std::optional<CatalogSelection> document;
    std::list<CatalogSelection> pending;
    std::vector<RemoteText> previews;
    bool consumed = false, showScroll = false, wrapped = false, ranged = false;
    int offset = -1, duration = 0;
    Fields fields;
    std::map<std::string, std::string> captions;
    int lineHeight = 0, measuredColumns = 0;
    std::size_t buttonFields = 0;
    std::map<std::string, std::shared_ptr<ImageTexture>> pictures;
    std::size_t imageBytes = 0;
    std::uint32_t now;
    std::size_t tableBytes = 0;

    Batch(ViewList &owner, const Model &source, std::uint32_t time)
        : list(owner), canvas(owner._canvas), model(source), fields(owner._fields), now(time) {}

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
    std::string formatDate(std::uint32_t seconds, const std::string &key) {
        const auto &shared = canvas._shared;
        return retain(shared.content.viewText(canvas._target, shared.locale, key,
                                              gameDateArguments(GameDate(seconds).fields())));
    }
    int visibleIndex(const ScriptValue &value) const {
        const int index = number(value, 1, model.count);
        if (model.layout == Layout::Form) return index;
        if (offset < 0 || index <= offset || index > offset + int(list._bounds.size()))
            throw std::runtime_error("List cell outside the visible range");
        return model.windowRelative ? index - offset : index;
    }
    Row &addRow(Args a) {
        const auto slot = number(a[0], 1, static_cast<int>(list._bounds.size()));
        if (offset < 0 || slot != int(rows.size()) + 1 || offset + slot > model.count)
            throw std::runtime_error("List rows must be consecutive and visible");
        const auto &theme = canvas._shared.assets.theme;
        const auto &area = list._bounds.front();
        const auto color = [&](int index) -> ThemeColor {
            if (model.layout != Layout::Sparse) return theme.color(string(a[index]));
            const auto rgb = number(a[index], 0, 0xffffff);
            return {float(rgb >> 16) / 255, float((rgb >> 8) & 255) / 255, float(rgb & 255) / 255};
        };
        if (model.layout == Layout::Sparse && std::get<std::int64_t>(a[2]) == -1 && std::get<std::int64_t>(a[3]) == -1)
            return rows.emplace_back(Row{{}, {}, color(4).rgb(), {}});
        const auto key = [&](int index) {
            if (model.layout == Layout::Sparse) return std::to_string(number(a[index], 0, 0xffffff));
            return string(a[index]);
        };
        const auto colors = std::pair{key(2), key(3)};
        auto &background = gradients[colors];
        if (const auto it = list._gradients.find(colors); it != list._gradients.end())
            background = it->second;
        if (!background && (!colors.first.empty() || !colors.second.empty())) {
            auto pixels = makeButtonBackground(area.w, area.h, color(2), color(3));
            background = std::make_shared<ImageTexture>(canvas._renderer, pixels);
        }
        return rows.emplace_back(Row{{}, background, color(4).rgb(), {}});
    }
    void countText(const CatalogSelection &value) {
        tableBytes += value.message.text.size();
        if (tableBytes > 256 * 1024) throw std::runtime_error("Table text budget exceeded");
    }
    void addPair(Args a) {
        auto &row = addRow(a);
        const auto shade = static_cast<std::uint8_t>(number(a[1], 0, 255));
        const auto &area = list._bounds[rows.size() - 1];
        const auto &shared = canvas._shared;
        auto first = lookup(a[5]), second = lookup(a[7]);
        countText(first);
        countText(second);
        row.caption = first.message.text + "    " + second.message.text;
        const auto draw = [&](const CatalogSelection &value, const ScriptValue &start) {
            const int x = number(start, 0, area.w - 1);
            auto cell = prepareRemoteText(shared.data, shared.assets.fonts, value, RemoteTextStyle::Column,
                                          {area.x + x, area.y, area.w - x, area.h}, !canvas._localized);
            cell.ink = Rgb{shade, shade, shade};
            row.lines.push_back({std::move(cell), 255});
        };
        draw(second, a[8]);
        draw(first, a[6]);
    }
    CatalogSelection columnValue(int index, const Column &column) {
        const auto &shared = canvas._shared;
        auto value = column.format.empty() ? model.cell(index, column.field).value()
            : shared.content.viewText(canvas._target, shared.locale, column.format,
                {{column.argument, std::int64_t(model.number(index, column.field))}});
        countText(value);
        return value;
    }
    void addRecord(Args a) {
        if (list._columns.empty()) throw std::runtime_error("Table requires columns");
        auto &row = addRow(a);
        row.framed = std::get<bool>(a[5]);
        const int index = offset + int(rows.size());
        const auto style = std::get<bool>(a[1]) ? RemoteTextStyle::DimmedColumn : RemoteTextStyle::Column;
        const auto &shared = canvas._shared;
        const auto &area = list._bounds[rows.size() - 1];
        for (const auto &column : list._columns) {
            auto value = columnValue(index, column);
            const SDL_Rect bounds{area.x + column.x, area.y, column.width, area.h};
            auto cell = prepareRemoteText(shared.data, shared.assets.fonts, value,
                list._keyed ? RemoteTextStyle::ClippedText : style, bounds, !canvas._localized);
            if (column.right) {
                if (cell.shaped) {
                    cell.shaped->alignment = TextAlignment::Right;
                } else {
                    const int width = shared.assets.fonts.get(FontRole::Small).layoutLegacy(cell.text).width;
                    cell.bounds.x += bounds.w - width;
                    cell.bounds.w = width;
                }
            }
            if (model.layout != Layout::Sheet || row.lines.empty()) {
                if (!row.caption.empty()) row.caption += list._keyed ? "  " : "    ";
                row.caption += value.message.text;
            }
            const bool dimmed = list._keyed && std::get<bool>(a[1]);
            row.lines.push_back({std::move(cell), static_cast<std::uint8_t>(dimmed ? 128 : 255)});
        }
    }
    void addColumn(Args a) {
        if (rows.empty() || rows.back().lines.size() >= 16) throw std::runtime_error("Invalid column count");
        const auto &area = list._bounds[rows.size() - 1];
        const int x = number(a[1], 0, area.w - 1);
        const int width = number(a[2], 1, area.w - x);
        auto &row = rows.back();
        if (!row.lines.empty()) row.caption += "    ";
        if (string(a[0]).empty()) return;
        const auto value = lookup(a[0]);
        countText(value);
        const auto &shared = canvas._shared;
        auto cell = prepareRemoteText(shared.data, shared.assets.fonts, value, RemoteTextStyle::Column,
                                      {area.x + x, area.y, width, area.h}, !canvas._localized);
        cell.ink = Rgb{255, 255, 255};
        cell.legacyOverflow = true;
        row.caption += cell.text;
        row.lines.push_back({std::move(cell), 255});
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
        auto line = prepareRemoteText(shared.data, shared.assets.fonts, lookup(a[0]), RemoteTextStyle::ClippedText,
                                      box, !canvas._localized);
        if (model.layout == Layout::Sparse) {
            if (box.y != row.y || box.h > row.h) throw std::runtime_error("Cell exceeds row bounds");
            if (!rows.back().caption.empty()) rows.back().caption += "    ";
            rows.back().caption += line.text;
        }
        rows.back().lines.push_back({std::move(line), static_cast<std::uint8_t>(number(a[5], 0, 255))});
    }
    void argument(const std::string &name, MessageArgument value) {
        if (name.empty() || name.size() > 64 || arguments.size() >= 16 || !arguments.emplace(name, std::move(value)).second)
            throw std::runtime_error("Invalid or duplicate message argument");
    }
    void fieldBindings(std::vector<ScriptHostFunction> &host) {
        using enum ScriptKind;
        if (list._registrations.empty()) {
            host.push_back({"field", {String, Integer, Integer, Integer, Integer, String}, Nil, [this](Args a) -> ScriptValue {
                const auto &id = string(a[0]);
                if (fields.size() - buttonFields >= 16 || id.empty() || id.size() > 128 || id.find('\0') != id.npos ||
                    canvas._controls.buttons().get(id))
                    throw std::runtime_error("Invalid or duplicate field");
                auto button = canvas._controls.add(id, region(a.subspan(1)));
                button->on(PointerAction::Down, {});
                button->on(PointerAction::Move, {});
                fields.emplace(id, Field{button, string(a[5]), {}, {}, {}});
                return {};
            }});
            host.push_back({"button_field", {String, Integer, Integer, Integer, Integer, String, String}, Nil,
                [this](Args a) -> ScriptValue {
                    if (buttonFields >= 64 || string(a[5]).empty())
                        throw std::runtime_error("Expected an actionable button field");
                    const auto bounds = region(a.subspan(1));
                    if (bounds.w <= 1 || bounds.h <= 1) throw std::runtime_error("Button field is too small");
                    const auto &item = canvas.add(a, 1, 5);
                    fields.emplace(string(a[0]), Field{item.control, {}, {}, {}, {}, true});
                    ++buttonFields;
                    return {};
                }});
            host.push_back({"localize_ref", {String}, Boolean, [this](Args a) {
                return canvas.localize(lookup(a[0]));
            }});
            host.push_back({"right_align", {}, Nil, [this](Args) -> ScriptValue {
                if (list._columns.empty()) throw std::runtime_error("Expected a column");
                list._columns.back().right = true;
                return {};
            }});
            host.push_back({"measure_column", {String, String, String}, Integer, [this](Args a) {
                if (++measuredColumns > 8) throw std::runtime_error("Column measurement budget exceeded");
                const Column column{string(a[0]), 0, 0, string(a[1]), string(a[2])};
                const auto &shared = canvas._shared;
                int width = 0;
                for (int i = 1; i <= model.count; ++i) {
                    const auto value = columnValue(i, column);
                    const auto box = prepareTextLine(shared.data, value.message.text, value.message.locale, "view.column",
                        shared.assets.fonts, {0, 0, 1024, 40}, FontRole::Small);
                    width = std::max(width, box.lines.front().right - box.lines.front().left);
                    lineHeight = std::max(lineHeight, std::max(10, box.above) + box.below);
                }
                return std::int64_t(width);
            }});
            host.push_back({"line_height", {String}, Integer, [this](Args a) {
                const auto &shared = canvas._shared;
                const auto value = lookup(a[0]);
                const auto box = prepareTextLine(shared.data, value.message.text, value.message.locale, "view.label",
                    shared.assets.fonts, {0, 0, 1024, 40}, FontRole::Small);
                return std::int64_t(std::max(lineHeight, box.above + box.below));
            }});
        }
        host.push_back({"append", {String, String}, String, [this](Args a) {
            auto value = lookup(a[0]);
            value.message.text += lookup(a[1]).message.text;
            tableBytes += value.message.text.size();
            if (tableBytes > 256 * 1024) throw std::runtime_error("Table text budget exceeded");
            return retain(std::move(value));
        }});
        host.push_back({"measure_caption", {String, String}, Integer, [this](Args a) {
            auto value = lookup(a[1]);
            countText(value);
            previews.push_back(list.fieldText(fields.at(string(a[0])), value));
            return std::int64_t(TextBuffer(canvas._shared.data, value.message.text).graphemes());
        }});
        host.push_back({"caption", {String, String, String, Integer}, Nil, [this](Args a) -> ScriptValue {
            const auto &id = string(a[0]);
            auto &field = fields.at(id);
            if (field.image || captions.contains(id)) throw std::runtime_error("Duplicate field update");
            auto value = lookup(a[1]);
            const auto ms = number(a[3], 0, 65536 * 50);
            field.full.reset();
            field.full = std::make_shared<RemoteText>(list.fieldText(field, value));
            auto shown = value;
            if (ms) {
                if (field.content) shown.message.text = field.control->caption;
                else shown.message.text = string(a[2]).empty() ? "" : lookup(a[2]).message.text;
            }
            CaptionReveal reveal(canvas._shared.data, shown.message.text);
            if (ms) reveal.start(value.message.text, now, ms);
            field.content = std::make_shared<Panel>(Panel{std::move(value), list.fieldText(field, shown), std::move(reveal)});
            captions.emplace(id, std::move(shown.message.text));
            return {};
        }});
        if (model.image) host.push_back({"picture", {String, String}, Nil, [this](Args a) -> ScriptValue {
            auto &field = fields.at(string(a[0]));
            if (field.content || field.button) throw std::runtime_error("Expected an image field");
            const auto path = model.image(string(a[1]));
            auto &image = pictures[path];
            if (!image) {
                auto pixels = decodeTiff(canvas._shared.resources.read(path), path);
                imageBytes += pixels.rgba.size();
                if (imageBytes > 16 * 1024 * 1024) throw std::runtime_error("Image field budget exceeded");
                image = std::make_shared<ImageTexture>(canvas._renderer, pixels);
            }
            field.image = image;
            return {};
        }});
    }
    void queueBindings(std::vector<ScriptHostFunction> &host) {
        using enum ScriptKind;
        if (model.queue == Queue::Append) {
            host.push_back({"enqueue", {String, String}, Nil, [this](Args a) -> ScriptValue {
                if (pending.size() + list._queue.size() >= 256) throw std::runtime_error("Caption queue is full");
                auto &field = fields.at(string(a[0]));
                if (field.border != "line") throw std::runtime_error("Expected a clipped line field");
                auto &value = pending.emplace_back(lookup(a[1]));
                countText(value);
                previews.push_back(list.fieldText(field, value));
                return {};
            }});
        } else if (model.queue == Queue::Advance) {
            host.push_back({"next_line", {}, String, [this](Args) {
                if (consumed || list._queue.empty()) throw std::runtime_error("No pending caption");
                consumed = true;
                return retain(list._queue.front());
            }});
            host.push_back({"previous", {String}, String, [this](Args a) {
                const auto &field = list._fields.at(string(a[0]));
                return field.content ? retain(field.content->value) : std::string{};
            }});
        }
    }
    void gridBindings(std::vector<ScriptHostFunction> &host) {
        using enum ScriptKind;
        if (list._registrations.empty()) {
            host.push_back({"row_style", {String, Integer, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                if (!list._keyed || list._grid) throw std::runtime_error("Expected a keyed list before its row style");
                const auto &area = list._bounds.front();
                const auto color = [](const ScriptValue &value) {
                    const auto c = packedColor(value);
                    return ThemeColor{c.r / 255.f, c.g / 255.f, c.b / 255.f};
                };
                auto image = makeButtonBackground(area.w, area.h, color(a[1]), color(a[2]));
                const auto alpha = number(a[3], 0, 255);
                for (std::size_t i = 3; i < image.rgba.size(); i += 4) image.rgba[i] = alpha;
                list._grid.emplace(Grid{canvas._shared.assets.theme.color(string(a[0])).rgb(), packedColor(a[4]),
                                        std::make_unique<ImageTexture>(canvas._renderer, image)});
                return {};
            }});
        }
        host.push_back({"grid_row", {String}, Nil, [this](Args a) -> ScriptValue {
            const auto &id = string(a[0]);
            if (!list._grid || rows.size() >= list._bounds.size() || id.empty() || id.size() > 256 ||
                id.find('\0') != id.npos) throw std::runtime_error("Invalid grid row");
            rows.emplace_back().id = id;
            return {};
        }});
        host.push_back({"grid_text", {String, Integer, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
            if (rows.empty() || rows.back().lines.size() >= 16) throw std::runtime_error("Invalid grid cell");
            const auto &area = list._bounds[rows.size() - 1];
            const int x = area.x + number(a[1], 0, area.w - 1);
            const int width = number(a[2], 1, 1024);
            const int spaces = number(a[3], 0, 64);
            const int word = number(a[4], 0, 16);
            auto value = lookup(a[0]);
            countText(value);
            auto &row = rows.back();
            if (word <= 1) {
                row.caption.append(spaces, ' ');
                row.caption += value.message.text;
            }
            const bool legacy = !canvas._localized && referenceText(value);
            if (word) {
                if (!legacy) throw std::runtime_error("Word columns require reference text");
                std::istringstream words(value.message.text);
                for (int i = 0; i < word; ++i) {
                    if (!(words >> value.message.text)) return {};
                }
            }
            const SDL_Rect bounds{x, area.y, legacy ? width : 1024 - x, std::max(area.h, 768 - area.y)};
            const auto &shared = canvas._shared;
            auto cell = prepareRemoteText(shared.data, shared.assets.fonts, value, RemoteTextStyle::GridCell,
                                          bounds, legacy);
            cell.legacyOverflow = true;
            row.lines.push_back({std::move(cell), 255});
            return {};
        }});
    }
    void stripBindings(std::vector<ScriptHostFunction> &host) {
        using enum ScriptKind;
        if (list._registrations.empty()) {
            host.push_back({"row_hover", {String}, Nil, [this](Args a) -> ScriptValue {
                if (list._slots.empty() || string(a[0]).empty() || string(a[0]).size() > 128)
                    throw std::runtime_error("Expected a hover action after list creation");
                int slot = 0;
                for (auto &control : list._slots) {
                    control->on(PointerAction::Move, [send = list._dispatch, action = string(a[0]), i = ++slot](Button &) {
                        send(action, i);
                    });
                }
                return {};
            }});
            host.push_back({"strip_style", {String, Integer, Number, Number, Number, Number, Number, Number,
                                            Number, Number, Number, Integer}, Nil, [this](Args a) -> ScriptValue {
                const auto &id = string(a[0]);
                if (list._slots.empty() || list._strips.size() >= 8 || id.empty() || id.size() > 128 ||
                    list._strips.contains(id))
                    throw std::runtime_error("Invalid strip style");
                const auto channel = [&](int i) {
                    const auto value = std::get<double>(a[i]);
                    if (!(value >= 0 && value <= 1)) throw std::runtime_error("Invalid gradient color");
                    return static_cast<float>(value);
                };
                const auto color = [&](int i) { return RowGradient::Color{channel(i), channel(i+1), channel(i+2)}; };
                const int width = list._bounds.front().w;
                list._strips.try_emplace(id, canvas._renderer, width, number(a[1], 0, width - 2),
                                         color(2), color(5), color(8), number(a[11], 0, 255));
                return {};
            }});
        }
        host.push_back({"strip", {String, Integer, Boolean, Boolean}, Nil, [this](Args a) -> ScriptValue {
            if (offset < 0 || rows.size() >= list._slots.size()) throw std::runtime_error("Invalid strip row");
            auto &row = rows.emplace_back();
            if (!string(a[0]).empty()) row.strip = &list._strips.at(string(a[0]));
            row.group = number(a[1], 0, 65536);
            row.first = std::get<bool>(a[2]);
            row.last = std::get<bool>(a[3]);
            return {};
        }});
        host.push_back({"strip_text", {String, Integer, Integer, Integer, Integer, Integer}, Nil,
            [this](Args a) -> ScriptValue {
                if (rows.empty() || rows.back().lines.size() >= 8) throw std::runtime_error("Invalid strip caption");
                auto b = list._bounds[rows.size() - 1];
                b.x += number(a[1], 0, b.w - 1);
                b.w = number(a[2], 1, 1024 - b.x);
                b.h = number(a[3], 1, 768 - b.y);
                const int baseline = number(a[4], 0, b.h);
                const auto value = lookup(a[0]);
                countText(value);
                const auto &shared = canvas._shared;
                auto text = prepareRemoteText(shared.data, shared.assets.fonts, value, RemoteTextStyle::Text, b,
                                              !canvas._localized);
                text.ink = Rgb{255, 255, 255};
                text.legacyOverflow = true;
                text.baseline = b.y + baseline;
                if (text.shaped) text.shaped->baseline = b.y + std::max(baseline, text.shaped->above);
                rows.back().lines.push_back({std::move(text), std::uint8_t(number(a[5], 0, 255))});
                return {};
            }});
    }
    void documentBindings(std::vector<ScriptHostFunction> &host) {
        using enum ScriptKind;
        host.push_back({"wrap", {String}, Integer, [this](Args a) {
            if (!list._document || wrapped) throw std::runtime_error("Expected one document before wrapping");
            const auto value = lookup(a[0]);
            list._document->setText(wrappedTextInput(value, !canvas._localized), TextPublication::Reveal);
            wrapped = true;
            return std::int64_t(list._document->rangeLines());
        }});
        host.push_back({"line_pitch", {}, Integer, [this](Args) {
            if (!wrapped) throw std::runtime_error("Expected wrapped text");
            return std::int64_t(list._document->lineHeight());
        }});
        host.push_back({"measured_lines", {}, Boolean, [this](Args) {
            if (!wrapped) throw std::runtime_error("Expected wrapped text");
            return list._document->measured();
        }});
        host.push_back({"scroll_range", {Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
            if (!wrapped || ranged) throw std::runtime_error("Expected one range after wrapping");
            list._document->setRange(number(a[0], 0, 131072), number(a[1], 1, 768));
            ranged = true;
            return {};
        }});
    }
    void bindings(std::vector<ScriptHostFunction> &host) {
        if (model.scrollable) documentBindings(host);
        if (model.grid) gridBindings(host);
        using enum ScriptKind;
        if (model.layout == Layout::Sheet || model.layout == Layout::Form || model.layout == Layout::Strips)
            fieldBindings(host);
        if (model.layout == Layout::Sparse) {
            host.push_back({"show_scrollbar", {}, Nil, [this](Args) -> ScriptValue {
                showScroll = true;
                return {};
            }});
            host.push_back({"column_line", {String, Integer, Integer}, Nil,
                            [this](Args a) -> ScriptValue { addColumn(a); return {}; }});
            host.push_back({"caption", {String}, String, [this](Args a) { return lookup(a[0]).message.text; }});
            host.push_back({"band", {Integer, Boolean, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                addRow(a).framed = std::get<bool>(a[1]);
                return {};
            }});
        }
        if (model.layout == Layout::Form) queueBindings(host);
        if (model.decimal) {
            host.push_back({"decimal_arg", {String, Integer, String}, Boolean, [this](Args a) {
                const auto value = model.decimal(visibleIndex(a[1]), string(a[2]));
                if (value) argument(string(a[0]), *value);
                return value.has_value();
            }});
        }
        host.push_back({"integer_arg", {String, Integer}, Nil, [this](Args a) -> ScriptValue {
            argument(string(a[0]), std::get<std::int64_t>(a[1]));
            return {};
        }});
        host.push_back({"string_arg", {String, String}, Nil, [this](Args a) -> ScriptValue {
            argument(string(a[0]), string(a[1]));
            return {};
        }});
        host.push_back({"message_text", {String}, String, [this](Args a) {
            auto value = lookup(a[0]);
            countText(value);
            return std::move(value.message.text);
        }});
        host.push_back({"text_arg", {String, String}, Nil, [this](Args a) -> ScriptValue {
            argument(string(a[0]), lookup(a[1]).message.text);
            return {};
        }});
        host.push_back({"format", {String}, String, [this](Args a) {
            const auto &shared = canvas._shared;
            auto result = shared.content.viewText(canvas._target, shared.locale, string(a[0]), arguments);
            arguments.clear();
            tableBytes += result.message.text.size();
            if (tableBytes > 256 * 1024) throw std::runtime_error("Table text budget exceeded");
            return retain(std::move(result));
        }});
        host.push_back({"row_id", {String}, Nil, [this](Args a) -> ScriptValue {
            const auto &id = string(a[0]);
            if (!list._keyed || rows.empty() || !rows.back().id.empty() || id.empty() || id.size() > 256 ||
                id.find('\0') != id.npos)
                throw std::runtime_error("Invalid row identity");
            rows.back().id = id;
            return {};
        }});
        host.push_back({"range", {Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
            const int count = std::max(0, model.count);
            if (offset >= 0 || list._bounds.empty() || number(a[0], 0, count) != count)
                throw std::runtime_error("Expected one range matching the model");
            offset = number(a[1], 0, model.layout == Layout::Sheet ? 65536 :
                            std::max(0, count - list._window));
            return {};
        }});
        if (model.layout == Layout::Strips) {
            stripBindings(host);
            return;
        }
        if (model.value) {
            host.push_back({"value", {Integer, String, Integer}, String, [this](Args a) {
                return model.value(visibleIndex(a[0]), string(a[1]), number(a[2], 0, 64));
            }});
        }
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
        if (model.rowDate) {
            host.push_back({"date_cell", {Integer, String}, String, [this](Args a) {
                return formatDate(model.rowDate(visibleIndex(a[0])), string(a[1]));
            }});
        }
        if (model.number) {
            host.push_back({"number", {Integer, String}, Integer, [this](Args a) {
                const int index = model.layout != Layout::List && std::get<std::int64_t>(a[0]) == 0 ? 0 : visibleIndex(a[0]);
                return std::int64_t(model.number(index, string(a[1])));
            }});
            host.push_back({"date", {Integer, String}, String, [this](Args a) {
                const auto seconds = std::get<std::int64_t>(a[0]);
                if (seconds < 0 || seconds > UINT32_MAX) throw std::runtime_error("Invalid calendar time");
                return formatDate(static_cast<std::uint32_t>(seconds), string(a[1]));
            }});
        }
        if (model.layout == Layout::Sparse || !model.number) {
            host.push_back({"line", {String, Integer, Integer, Integer, Integer, Integer}, Nil,
                            [this](Args a) -> ScriptValue { addLine(a); return {}; }});
        }
        if (model.layout == Layout::Sparse) return;
        if (model.number) {
            host.push_back({"pair", {Integer, Integer, String, String, String, String, Integer, String, Integer}, Nil,
                            [this](Args a) -> ScriptValue { addPair(a); return {}; }});
            host.push_back({"record", {Integer, Boolean, String, String, String, Boolean}, Nil,
                            [this](Args a) -> ScriptValue { addRecord(a); return {}; }});
        } else {
            host.push_back({"row", {Integer, String, String, String, String}, Nil, [this](Args a) -> ScriptValue {
                addRow(a).caption = lookup(a[1]).message.text;
                return {};
            }});
        }
        host.push_back({"bytes", {String}, Integer, [this](Args a) {
            return std::int64_t(lookup(a[0]).message.text.size());
        }});
        host.push_back({"display", {String, Integer}, Nil, [this](Args a) -> ScriptValue {
            if (document) throw std::runtime_error("Duplicate document change");
            duration = number(a[1], 0, list._panel ? 65536 * 50 : 60000);
            if (string(a[0]).empty()) document = CatalogSelection{{"", canvas._shared.locale, false}, {}, "hacker-elite"};
            else document = lookup(a[0]);
            return {};
        }});
    }
    void publishPanel(std::uint32_t now) {
        std::unique_ptr<Panel> next;
        std::string caption;
        if (document) {
            auto text = list.panelText(*document);
            next = std::make_unique<Panel>(Panel{std::move(*document), std::move(text),
                CaptionReveal(canvas._shared.data, model.resetPanel ? std::string{} : list._panel->caption)});
            if (duration) {
                canvas.draw(true, [&] { list.drawRows(rows, &next->text); });
                next->caption.start(next->value.message.text, now, duration);
                next->value.message.text = next->caption.text();
                next->text = list.panelText(next->value);
            }
            caption = next->value.message.text;
        }
        const bool replace = next || model.resetPanel;
        const auto *body = replace ? next.get() : list._body.get();
        canvas.draw(false, [&] { list.drawRows(rows, body ? &body->text : nullptr); });
        if (model.accept) model.accept();
        if (replace) {
            list._panel->caption.swap(caption);
            list._body = std::move(next);
        }
    }
    template<class Publish>
    void publishKeyed(Publish publish) {
        auto &keyed = *list._keyed;
        if (!model.replaceRows && std::ranges::equal(rows, list._rows, {}, &Row::id, &Row::id)) {
            publish();
            return;
        }
        auto &buttons = canvas._controls.buttons();
        ButtonManager::Replacement replacement(buttons, list._slots);
        const auto &shared = canvas._shared;
        auto controls = std::make_shared<PublicServerControls>(shared.data, shared.content, shared.assets.fonts,
            shared.locale, shared.localized, PublicServerPageHost{&buttons, &canvas._controls.messages()});
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const auto &id = rows[i].id;
            if (id.empty() || buttons.get(id)) throw std::runtime_error("Missing or duplicate row identity");
            auto button = controls->add(id, list._bounds[i]);
            button->tooltip = keyed.tooltip;
            if (list._hover) button->on(PointerAction::Move, list._hover);
            button->on(PointerAction::Up, [owner = std::weak_ptr(controls), send = list._dispatch,
                                            action = keyed.action, i](Button &) {
                if (owner.lock()) send(action, int(i + 1));
            });
        }
        auto slots = controls->registrations();
        auto registrations = canvas.registrations();
        registrations.insert(registrations.end(), slots.begin(), slots.end());
        publish();
        if (model.preview) return;
        list._slots.swap(slots);
        list._registrations.swap(registrations);
        keyed.controls = std::move(controls);
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }
    void publishSparse(std::uint32_t now) {
        if (list._slots.empty() || list._document || list._panel || list._keyed || !list._createScroll)
            throw std::runtime_error("Expected a fixed list with a scrollbar");
        if (bool(list._scroll) == showScroll) return publishPanel(now);

        auto registrations = canvas.registrations();
        auto previous = std::move(list._scroll);
        auto rail = std::move(list._rail);
        try {
            if (showScroll) {
                list._createScroll();
                list._scroll->publishRange(model.count, offset);
                const auto &added = list._scroll->registrations();
                registrations.insert(registrations.end(), added.begin(), added.end());
            }
            publishPanel(now);
            list._registrations.swap(registrations);
        } catch (...) {
            list._rail = std::move(rail);
            list._scroll = std::move(previous);
            throw;
        }
    }
    void publish(std::uint32_t now) {
        const int count = std::max(0, model.count);
        if (!arguments.empty()) throw std::runtime_error("Unconsumed message arguments");
        if (model.layout == Layout::Form) {
            if (model.grid && list._grid) {
                if (int(rows.size()) != count) throw std::runtime_error("Incomplete grid");
            } else if (!list._bounds.empty() || (!model.allowEmpty && canvas.registrations().empty()))
                throw std::runtime_error("Invalid form");
            offset = 0;
        } else if (model.layout == Layout::Strips) {
            if (offset < 0 || rows.size() != list._slots.size() || list._backdrop || list._slots.empty())
                throw std::runtime_error("Incomplete strip list");
        } else if (offset < 0 || int(rows.size()) != std::clamp(count - offset, 0, int(list._bounds.size()))) {
            throw std::runtime_error("Incomplete list composition");
        }
        if (model.layout == Layout::Sparse) {
            publishSparse(now);
        } else if (model.layout != Layout::List) {
            if ((list._keyed && !list._grid) || (list._document && !ranged) || list._panel || document)
                throw std::runtime_error("Unexpected field layout");
            const auto preview = [&](bool full) {
                canvas.draw(full, [&] {
                    list.drawRows(rows, nullptr, model.selectedRow);
                    list.drawFields(fields, full);
                });
            };
            if (model.queue == Queue::Advance && !consumed) throw std::runtime_error("Expected a caption dequeue");
            if (!previews.empty()) canvas.draw(true, [&] {
                for (const auto &text : previews) canvas._painter.draw(text);
            });
            if (canvas._indicator && list._registrations.empty()) {
                list.setIndicator(!canvas._indicator->enabled);
                preview(true);
                list.setIndicator(!canvas._indicator->enabled);
            } else if (!captions.empty() || !list._cues.empty() ||
                       std::ranges::any_of(canvas._items, [](const auto &item) { return item.shown.has_value(); })) {
                preview(true);
            }
            const auto publish = [&] {
                preview(false);
                if (model.accept) model.accept();
            };
            if (list._grid) publishKeyed(publish);
            else publish();
            if (model.preview) return;
            for (auto &[id, text] : captions) fields.at(id).control->caption.swap(text);
            list._fields.swap(fields);
            if (consumed) list._queue.pop_front();
            list._queue.splice(list._queue.end(), pending);
        } else if ((!list._keyed && !list._scroll) || (list._keyed && !model.number) ||
                   (model.number ? !list._panel : !list._document)) {
            throw std::runtime_error("Incomplete list layout");
        } else if (list._keyed) {
            publishKeyed([&] { publishPanel(now); });
        } else if (list._panel) {
            publishPanel(now);
        } else if (document) {
            auto input = wrappedTextInput(*document, !canvas._localized);
            std::unique_ptr<Reveal> next;
            if (duration) {
                next = std::make_unique<Reveal>(Reveal{CaptionReveal(canvas._shared.data), input});
                next->caption.start(input.text, now, duration);
                next->shown.text.clear();
            }
            list._document->setText(std::move(input), duration ? TextPublication::StartReveal : TextPublication::Committed);
            list._document->scrollToTop();
            list._reveal = std::move(next);
        }
        for (std::size_t i = 0; i < list._slots.size(); ++i) {
            auto &button = *list._slots[i];
            const bool active = list._backdrop || model.layout != Layout::List || i < rows.size();
            button.bounds = active ? list._bounds[i] : SDL_Rect{-2, -2, 0, 0};
            if (i < rows.size()) button.caption.swap(rows[i].caption);
            else button.caption.clear();
        }
        list._rows = std::move(rows);
        list._gradients = std::move(gradients);
        list._count = count;
        list._offset = offset;
        list.syncScrollbar();
    }
};

void ViewList::syncScrollbar() {
    if (_scroll) _scroll->publishRange(_count, std::min(_offset, std::max(0, _count - _window)));
}

ViewList::Label ViewList::takeLabel(std::string_view id) {
    for (auto &item : _canvas._items) {
        if (!item.control || item.control->id() != id) continue;
        if (!item.source || !item.text || item.duration || item.button || item.link || item.hidden ||
            item.shape != ViewCanvas::Shape::None || !item.control->tooltip.empty() ||
            (item.caption && !item.control->caption.empty()))
            break;
        return {std::move(*item.source), std::move(*item.text), item.caption ? item.caption->duration() : 0};
    }
    throw std::runtime_error("Expected a static label for " + std::string(id));
}

void ViewList::compose(const std::string &state, const std::string &address, const Model &model, std::uint32_t now) {
    const bool initial = _registrations.empty();
    Batch batch(*this, model, now);
    std::vector<ScriptHostFunction> host;
    if (initial) {
        _now = now;
        _layout = model.layout;
        if (model.images) _canvas._images = *model.images;
        _canvas._started = now;
        host = _canvas.bindings([&batch](const auto &ref) { return batch.lookup(ref); });
        layoutBindings(host);
        if (model.diagram) {
            using enum ScriptKind;
            host.push_back({"scaled", {Integer, Integer, Integer}, Integer, [](Args a) {
                return std::int64_t(scaled(number(a[0], 1, 32767), number(a[1], 1, 32767), number(a[2], 1, 32767)));
            }});
            host.push_back({"sprite", {String, String, Integer, Integer, Integer, Integer, Integer, Boolean}, Nil,
                [this, diagram = model.diagram](Args a) -> ScriptValue {
                    _canvas.sprite(a, diagram);
                    return {};
                }});
        }
        if (model.timed) {
            using enum ScriptKind;
            startTimers(now);
            const auto enqueue = [this](Args args) -> ScriptValue {
                schedule(args);
                return {};
            };
            host.push_back({"reveal_after", {Integer, Integer, Integer}, Nil, enqueue});
            host.push_back({"show_after", {Integer, Integer}, Nil, enqueue});
        }
        if (model.indicator) {
            using enum ScriptKind;
            host.push_back({"indicator", {String, Integer, Integer, Integer, Integer, String, String,
                                          String, String, String, String}, Nil, [this](Args a) -> ScriptValue {
                if (_canvas._indicator) throw std::runtime_error("Duplicate indicator");
                const auto bounds = region(a.subspan(1));
                auto &indicator = _canvas._indicator.emplace();
                indicator.control = _canvas.add(a, 1, 5).control;
                const auto &shared = _canvas._shared;
                for (int i = 0; i < 2; ++i) {
                    const auto label = _canvas.lookup(string(a[7 + 2 * i]));
                    indicator.labels[i] = prepareRemoteText(shared.data, shared.assets.fonts, label,
                        RemoteTextStyle::Button, bounds, !_canvas._localized);
                    const auto &image = string(a[8 + 2 * i]);
                    if (!image.empty()) indicator.images[i] = _canvas.image(image, 100);
                }
                indicator.control->caption = indicator.labels[0].text;
                indicator.alternate = indicator.labels[1].text;
                return {};
            }});
        }
        if (model.surface) {
            using enum ScriptKind;
            _canvas._paintSurface = model.surface;
            host.push_back({"surface", {String, Integer, Integer, Integer, Integer, String, String}, Nil,
                [this](Args a) -> ScriptValue {
                    if (_canvas._surface) throw std::runtime_error("Duplicate drawing surface");
                    region(a.subspan(1));
                    _canvas._surface = _canvas.add(a, 1, 5).control;
                    return {};
                }});
        }
    }
    batch.bindings(host);
    host.insert(host.end(), model.bindings.begin(), model.bindings.end());
    std::vector<ScriptValue> args{state, address, initial, std::int64_t(model.count),
                                  model.hasSelection, model.selectionChanged};
    args.insert(args.end(), model.extra.begin(), model.extra.end());
    const auto role = model.layout == Layout::Form ? "form" : "list";
    ScriptLimits limits;
    if (model.diagram || model.grid || model.scrollable || model.layout == Layout::Strips) {
        limits.hostCalls = 7168;
        limits.instructions = model.scrollable ? 2000000 : 250000;
    }
    if (_canvas._shared.content.invokeView(_canvas._target, "compose", args, std::move(host), limits) != role)
        throw std::runtime_error("Expected a list view");
    if (_canvas._paintSurface && !_canvas._surface) throw std::runtime_error("Missing drawing surface");
    if (initial && model.indicator) {
        if (!_canvas._indicator) throw std::runtime_error("Missing indicator");
        setIndicator(*model.indicator);
    }
    batch.publish(now);
    if (initial && _keyed && _registrations.empty()) _registrations = _canvas.registrations();
    if (initial && !_keyed && _registrations.empty()) {
        if (_document) _registrations = _document->registrations();
        if (_scroll) {
            const auto &rail = _scroll->registrations();
            _registrations.insert(_registrations.end(), rail.begin(), rail.end());
        }
        const auto &controls = _canvas.registrations();
        _registrations.insert(_registrations.end(), controls.begin(), controls.end());
        if (!model.reservedPrefix.empty()) {
            for (const auto &control : _registrations)
                if (control->id().starts_with(model.reservedPrefix))
                    throw std::runtime_error("Reserved form control");
        }
        for (const auto &cue : _cues) {
            auto &item = _canvas._items[cue.item];
            if (!item.hidden) continue;
            _canvas._controls.buttons().remove(item.control);
            std::erase(_registrations, item.control);
        }
    }
}

void ViewList::schedule(Args args) {
    if (_canvas._items.empty()) throw std::runtime_error("A timer requires a control");
    const auto index = _canvas._items.size() - 1;
    auto &item = _canvas._items[index];
    if (item.duration || item.caption || item.hidden)
        throw std::runtime_error("Expected a stationary control without a timer");
    const auto delay = number(args[0], 1, 60000);
    const auto quantum = number(args[1], 1, delay);
    if (delay % quantum) throw std::runtime_error("Delay requires whole clock units");
    auto &cue = _cues.emplace_back(index, delay, quantum, 0);
    if (args.size() == 3) {
        if (!item.text || (item.text->style != RemoteTextStyle::ClippedBody &&
                           item.text->style != RemoteTextStyle::Button))
            throw std::runtime_error("Expected a clipped body or centered caption");
        cue.duration = number(args[2], 1, 3600000);
        item.caption.emplace(_canvas._shared.data, " ");
        _canvas.showPrefix(item);
    } else {
        if (!item.images.front()) throw std::runtime_error("Expected an image to show");
        item.hidden = true;
    }
}

void ViewList::behindOverlays() {
    auto &buttons = _canvas._controls.buttons();
    for (auto it = _registrations.rbegin(); it != _registrations.rend(); ++it)
        buttons.sendToBack((*it)->id());
}

void ViewList::advance(std::uint32_t now) {
    if (_next == _cues.size()) return;
    const auto &cue = _cues[_next];
    const auto elapsed = now - _origin;
    if (elapsed >= 0x80000000u || elapsed + _origin % cue.quantum < cue.delay) return;

    auto &item = _canvas._items[cue.item];
    if (cue.duration) {
        item.caption->start(item.text->text, now, cue.duration);
    } else {
        auto &buttons = _canvas._controls.buttons();
        ButtonManager::Replacement publication(buttons, {});
        publication.attach({&item.control, 1});
        _registrations.clear();
        for (const auto &control : _canvas.registrations())
            if (buttons.contains(control)) _registrations.push_back(control);
        behindOverlays();
        publication.commit();
        item.hidden = false;
    }
    _origin = now;
    ++_next;
}

void ViewList::event(const SDL_Event &event) {
    if (_scroll) _scroll->event(_canvas._renderer, event);
    if (_document) _document->event(event);
}

void ViewList::update(std::uint32_t now, bool animateButtons) {
    _now = now;
    std::erase_if(_outlines, [now](const auto &outline) { return now - outline.start >= outline.duration; });
    advance(now);
    _canvas.update(now, animateButtons);
    for (const auto index : _revealButtons) {
        auto &item = _canvas._items[index];
        if (item.hidden && !item.control->caption.empty()) {
            item.control->bounds = item.destination;
            item.hidden = false;
        }
    }
    for (auto &[id, field] : _fields) {
        if (!field.content || !field.content->caption.active()) continue;
        auto &content = *field.content;
        content.caption.update(now);
        if (field.control->caption == content.caption.text()) continue;
        auto value = content.value;
        value.message.text = content.caption.text();
        content.text = fieldText(field, value);
        field.control->caption.swap(value.message.text);
    }
    if (_body && _body->caption.active()) {
        _body->caption.update(now);
        if (_body->caption.text() != _panel->caption) {
            _body->value.message.text = _body->caption.text();
            auto text = panelText(_body->value);
            _panel->caption = _body->caption.text();
            _body->text = std::move(text);
        }
    }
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
bool ViewList::animating() const {
    if (std::ranges::any_of(_fields, [](const auto &entry) {
        const auto &field = entry.second;
        return field.content && field.content->caption.active();
    })) return true;
    return !_outlines.empty() || _next < _cues.size() || _reveal || (_body && _body->caption.active()) || _canvas.animating(_now);
}

RemoteText ViewList::panelText(const CatalogSelection &value) const {
    const auto &shared = _canvas._shared;
    return prepareRemoteText(shared.data, shared.assets.fonts, value, _keyed ? RemoteTextStyle::Body : RemoteTextStyle::PanelText,
                             _panel->bounds, !_canvas._localized);
}

void ViewList::drawRows(std::span<const Row> rows, const RemoteText *panel, int selectedRow) {
    auto &renderer = _canvas._renderer;
    if (_backdrop) _canvas.clear(*_backdrop);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto &row = rows[i];
        const auto bounds = _bounds[i];
        if (_layout == Layout::Strips) {
            if (row.strip) {
                check(SDL_SetRenderClipRect(&renderer, nullptr));
                const bool hovered = _canvas._controls.buttons().state(_slots[i]) == ButtonState::Highlighted;
                row.strip->draw(bounds, hovered, row.group && row.group == selectedRow, row.first, row.last);
            }
            for (const auto &line : row.lines) _canvas._painter.draw(line.text, line.opacity);
            continue;
        }
        if (_grid) {
            check(SDL_SetRenderClipRect(&renderer, nullptr));
            if (int(i + 1) == selectedRow) _grid->highlight->draw(bounds.x, bounds.y, ImageDrawMode::Blend);
            else _canvas.fill(bounds, _grid->background);
            for (const auto &line : row.lines) _canvas._painter.draw(line.text, line.opacity);
            if (i < _slots.size() && _canvas._controls.buttons().state(_slots[i]) != ButtonState::Normal) {
                check(SDL_SetRenderClipRect(&renderer, nullptr));
                _canvas.border(bounds, _grid->border);
            }
            continue;
        }
        if (_layout == Layout::Sparse && row.lines.empty()) {
            _canvas.clear(bounds);
            continue;
        }
        if (row.background) row.background->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
        const auto &buttons = _canvas._controls.buttons();
        const auto drawLines = [&] {
            for (const auto &line : row.lines) _canvas._painter.draw(line.text, line.opacity);
        };
        const bool borderLast = _layout == Layout::Sparse && !_backdrop;
        if (borderLast) drawLines();
        if (_keyed) {
            auto state = ButtonState::Normal;
            if (row.framed) state = ButtonState::Highlighted;
            else if (i < _slots.size() && _slots[i]->id() == row.id) state = buttons.state(_slots[i]);
            if (state != ButtonState::Normal) {
                check(SDL_SetRenderClipRect(&renderer, nullptr));
                _canvas._backgrounds.button(bounds, state);
            }
        } else if (_layout == Layout::Sheet && buttons.highlighted() == _slots[i]) {
            _canvas.border(bounds, _canvas._shared.assets.theme.color("PanelHighlightBorder").rgb());
        } else {
            const bool highlight = _panel ? buttons.highlighted() == _slots[i] :
                                           buttons.state(_slots[i]) == ButtonState::Highlighted;
            if (row.framed || highlight) _canvas.border(bounds, row.border);
        }
        if (!borderLast) drawLines();
    }
    if (_layout == Layout::Sheet || _layout == Layout::Sparse) {
        for (std::size_t i = rows.size(); i < _bounds.size(); ++i) _canvas.clear(_bounds[i]);
    }
    if (_rail) _rail->draw(*_scroll);
    check(SDL_SetRenderClipRect(&renderer, nullptr));
    if (_document) _document->draw();
    if (_panel) {
        _canvas._backgrounds.panel(_panel->bounds);
        _canvas.border(_panel->bounds, _canvas._shared.assets.theme.color("PanelBorder").rgb());
        if (panel) _canvas._painter.draw(*panel);
    }
}
RemoteText ViewList::fieldText(const Field &field, const CatalogSelection &value) const {
    const auto &shared = _canvas._shared;
    const auto bounds = field.control->bounds;
    if (field.button)
        return prepareRemoteText(shared.data, shared.assets.fonts, value, RemoteTextStyle::Button,
                                 bounds, !_canvas._localized);
    if (field.border == "value") {
        if (bounds.w <= 10) throw std::runtime_error("Value field is too narrow");
        const SDL_Rect area{bounds.x + 10, bounds.y, bounds.w - 10, bounds.h};
        auto text = prepareRemoteText(shared.data, shared.assets.fonts, value, RemoteTextStyle::Column,
                                      area, !_canvas._localized);
        if (text.shaped && !textFits(*text.shaped)) throw std::runtime_error("Value does not fit");
        return text;
    }
    if (field.border == "line" || field.border == "clipped-body")
        return prepareRemoteText(shared.data, shared.assets.fonts, value,
                                 field.border == "line" ? RemoteTextStyle::ClippedText : RemoteTextStyle::ClippedBody,
                                 bounds, !_canvas._localized);
    if (bounds.w <= 20) throw std::runtime_error("Text field is too narrow");
    auto text = prepareRemoteText(shared.data, shared.assets.fonts, value, RemoteTextStyle::PanelText,
                                  bounds, !_canvas._localized);
    if (auto &box = text.shaped) {
        if (!textFits(*box) || *box->baseline + (int(box->lines.size()) - 1) * box->lineHeight + box->below > bounds.y + bounds.h)
            throw std::runtime_error("Field text does not fit");
        if (field.full && field.full->shaped) {
            box->baseline = field.full->shaped->baseline;
            box->lineHeight = field.full->shaped->lineHeight;
        }
    }
    return text;
}

void ViewList::drawFields(const Fields &fields, bool complete) {
    auto *renderer = &_canvas._renderer;
    const auto &theme = _canvas._shared.assets.theme;
    for (const auto &[id, field] : fields) {
        const auto bounds = field.control->bounds;
        if (field.button) {
            check(SDL_SetRenderClipRect(renderer, &bounds));
            _canvas._backgrounds.button(bounds, _canvas._controls.buttons().state(field.control));
        } else if (field.border != "none" && field.border != "clipped-body" && field.border != "value") {
            _canvas.clear(bounds);
        }
        if (field.image) {
            check(SDL_SetRenderClipRect(renderer, &bounds));
            field.image->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
        }
        if (field.content) _canvas._painter.draw(complete ? *field.full : field.content->text);
        check(SDL_SetRenderClipRect(renderer, nullptr));
        if (field.border.empty() || field.border == "none" || field.border == "line" ||
            field.border == "clipped-body" || field.border == "value") continue;
        const auto color = field.border == "white" ? Rgb{255, 255, 255} : theme.color(field.border).rgb();
        _canvas.border(bounds, color);
    }
}
bool ViewList::hasSamplePlot() const {
    return std::ranges::any_of(_canvas._items, [](const auto &item) { return item.plot.has_value(); });
}

void ViewList::draw(int selectedRow, std::span<const int> samples) {
    _canvas.draw(false, [this, selectedRow] {
        drawRows(_rows, _body ? &_body->text : nullptr, selectedRow);
        drawFields(_fields, false);
        for (const auto &item : _outlines) {
            const auto elapsed = _now - item.start;
            if (elapsed >= item.duration) continue;
            const float t = float(elapsed) / item.duration;
            const float w = item.width + t * (item.targetWidth - item.width);
            const float h = item.height + t * (item.targetHeight - item.height);
            const SDL_FRect box{item.x - w / 2, item.y - h / 2, w, h};
            check(SDL_SetRenderDrawColor(&_canvas._renderer, item.color.r, item.color.g, item.color.b, 255));
            check(SDL_RenderRect(&_canvas._renderer, &box));
        }
    }, false, samples);
}
} // namespace HackerElite
