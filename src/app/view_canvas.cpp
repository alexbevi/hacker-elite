// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_canvas.h"
#include "ui/caption_batch.h"
#include "ui/render_state.h"
#include "ui/view_image.h"
#include "app/view_arguments.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>
#include <utility>

namespace HackerElite {
namespace {
using Style = RemoteTextStyle;
using namespace ViewArguments;

ImageSampling sampling(const std::string &filter) {
    if (filter == "linear") return ImageSampling::Linear;
    if (filter == "nearest") return ImageSampling::Nearest;
    throw std::runtime_error("Unknown image filter");
}

std::vector<std::string> imageList(const Resources &resources, const std::string &key) {
    if (!viewAssetName(key) || !key.ends_with("/filenames.txt"))
        throw std::runtime_error("Invalid graphics list key");
    std::vector<std::uint8_t> bytes;
    try {
        bytes = resources.read("graphics/" + key);
    } catch (const std::runtime_error &) {
        return {};
    }
    if (bytes.size() > 65536) return {};
    std::istringstream stream(std::string(bytes.begin(), bytes.end()));
    std::vector<std::string> names;
    for (std::string name; stream >> name;) {
        if (!viewAssetName(name) || !name.ends_with(".tif")) continue;
        if (names.size() == 256) return {};
        names.push_back(std::move(name));
    }
    return names;
}

Style textStyle(const std::string &name) {
    if (name == "location") return Style::Location;
    if (name == "text") return Style::Text;
    if (name == "inset-large") return Style::InsetLarge;
    if (name == "inset-medium") return Style::InsetMedium;
    if (name == "inset-wrapped") return Style::InsetWrapped;
    if (name == "overlay-title") return Style::OverlayTitle;
    if (name == "mini-title") return Style::MiniTitle;
    if (name == "title") return Style::Title;
    if (name == "clipped-title") return Style::ClippedTitle;
    if (name == "subtitle") return Style::Subtitle;
    if (name == "link" || name == "clipped-text" || name == "text-button") return Style::ClippedText;
    if (name == "local-text" || name == "local-row") return Style::LocalText;
    if (name == "option" || name == "option-button") return Style::MenuOption;
    if (name == "dimmed-option" || name == "dimmed-option-button") return Style::DimmedMenuOption;
    if (name == "body") return Style::Body;
    if (name == "clipped-body" || name == "clipped-row" || name == "wrapped-link") return Style::ClippedBody;
    if (name == "clipped-button" || name == "column-header") return Style::ClippedButton;
    if (name == "centered-clipped-button") return Style::CenteredClippedButton;
    if (name == "button" || name == "center" || name == "panel-label") return Style::Button;
    throw std::runtime_error("Unknown view text style '" + name + "'");
}

void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
RemoteText positioned(RemoteText text, SDL_Rect bounds) {
    const int dx = bounds.x - text.bounds.x, dy = bounds.y - text.bounds.y;
    text.bounds = bounds;
    if (text.shaped) {
        text.shaped->bounds.x += dx;
        text.shaped->bounds.y += dy;
        if (text.shaped->baseline) *text.shaped->baseline += dy;
    }
    return text;
}
void drawBorder(SDL_Renderer &renderer, SDL_Rect bounds, Rgb color, std::uint8_t opacity = 255) {
    const SDL_FRect frame{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
    if (opacity < 255)
        check(SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_BLEND));
    check(SDL_SetRenderDrawColor(&renderer, color.r, color.g, color.b, opacity));
    check(SDL_RenderRect(&renderer, &frame));
}

} // namespace

ViewCanvas::ViewCanvas(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons,
                       MessageBox &messages, std::string target, std::uint32_t now, Bind bind)
    : _renderer(renderer), _shared(shared),
      _controls(shared.data, shared.content, shared.assets.fonts, shared.locale, shared.localized,
                {&buttons, &messages}),
      _painter(renderer, shared.assets.fonts, shared.assets.theme), _backgrounds(renderer, shared.assets.theme),
      _target(std::move(target)), _started(now), _bind(std::move(bind)),
      _localized(shared.localized || shared.locale != "en") {}

bool ViewCanvas::inputRegion(std::string_view id) const {
    return std::ranges::any_of(_items, [&](const auto &item) {
        return item.region && !item.duration && item.destination.w > 0 && item.destination.h > 0 &&
               item.control->id() == id;
    });
}

std::vector<ScriptHostFunction> ViewCanvas::inputBindings(InputLayout &layout) const {
    using enum ScriptKind;
    return {
        {"editor", {String, String, String}, Nil, [&layout](Args args) -> ScriptValue {
            const auto &role = string(args[0]);
            const auto &id = string(args[1]);
            const auto &style = string(args[2]);
            if (role.empty() || std::ranges::any_of(layout.config.fields, [&](const auto &field) {
                    return field.id == id || field.role == role;
                })) throw std::runtime_error("Invalid or duplicate form editor");
            InputFieldStyle kind;
            if (style == "text") kind = InputFieldStyle::Text;
            else if (style == "boxed") kind = InputFieldStyle::BoxedText;
            else if (style == "area") kind = InputFieldStyle::TextArea;
            else if (style == "password") kind = InputFieldStyle::Password;
            else throw std::runtime_error("Invalid editor style");
            layout.config.fields.push_back({id, kind, role});
            return {};
        }},
        {"inputs", {String, String}, Nil, [this, &layout](Args args) -> ScriptValue {
            if (layout.placeholder) throw std::runtime_error("Duplicate input configuration");
            const auto &key = string(args[0]);
            layout.placeholder = key.empty() ? std::string{} : lookup(key).message.text;
            layout.config.submit = string(args[1]);
            if (layout.config.submit.empty()) layout.config.returnAction = InputReturnAction::Newline;
            return {};
        }}
    };
}

std::unique_ptr<LoginInput> ViewCanvas::prepareInput(InputConfiguration config,
                                                      std::span<const InputFieldReplacement> values,
                                                      std::span<const std::shared_ptr<Button>> controls,
                                                      bool referenceEnglish) {
    auto &buttons = _controls.buttons();
    const auto owned = [&](std::string_view id) {
        const auto control = buttons.get(id);
        return control && std::ranges::find(controls, control) != controls.end();
    };
    if (!config.submit.empty() && !owned(config.submit))
        throw std::runtime_error("Missing form submit control");
    for (const auto &field : config.fields) {
        if (!owned(field.id) || !inputRegion(field.id))
            throw std::runtime_error("Editor requires a stationary region on this view");
    }
    for (const auto &value : values) {
        if (std::ranges::find(config.fields, value.id, &InputFieldBinding::id) == config.fields.end())
            throw std::runtime_error("Initial input value requires a configured editor");
    }
    for (const auto &value : values) buttons.get(value.id)->caption = value.value;

    const auto bindings = config.fields;
    auto input = std::make_unique<LoginInput>(*SDL_GetRenderWindow(&_renderer), _renderer, _shared.data,
        _shared.assets.fonts, buttons, _controls.messages(), _shared.content.catalogs(), _shared.assets.theme,
        _shared.locale, referenceEnglish, std::move(config));
    for (const auto &binding : bindings) buttons.makeEditable(binding.id);
    return input;
}

void ViewCanvas::setRegionAppearance(std::string_view id, Rgb color, const std::string &tooltipKey) {
    const auto item = std::ranges::find_if(_items, [&](const auto &entry) { return entry.control->id() == id; });
    if (item == _items.end() || !item->region || item->duration || item->destination.w <= 0 || item->destination.h <= 0)
        throw std::runtime_error("Appearance requires an existing stationary region");
    auto tooltip = tooltipKey.empty() ? std::string{} : lookup(tooltipKey).message.text;
    _controls.buttons().validateTooltip(tooltip);
    item->fill = color;
    item->control->tooltip = std::move(tooltip);
}

CatalogSelection ViewCanvas::lookup(const std::string &key) const {
    return _shared.content.viewText(_target, _shared.locale, key);
}

bool ViewCanvas::localize(const CatalogSelection &value) {
    _localized = _localized || !referenceText(value);
    return _localized;
}

ViewCanvas::Item &ViewCanvas::control(const std::string &id, SDL_Rect bounds, bool interactive) {
    auto &item = _items.emplace_back();
    item.destination = bounds;
    try {
        item.control = registerControl(id, bounds);
    } catch (...) {
        _items.pop_back();
        throw;
    }
    if (!interactive) {
        item.control->on(PointerAction::Move, {});
        item.control->on(PointerAction::Down, {});
    }
    return item;
}

void ViewCanvas::sprite(Args a, const std::function<std::string(const ContentSet &)> &diagram) {
    if (_sprites >= 1200) throw std::runtime_error("Too many diagram sprites");
    const SDL_Rect bounds{number(a[2], -4096, 36863), number(a[3], -4096, 36863),
                          number(a[4], 1, 4096), number(a[5], 1, 4096)};
    const auto &name = string(a[1]);
    const int opacity = number(a[6], 0, 100);
    const bool interactive = std::get<bool>(a[7]);
    auto &item = control(string(a[0]), bounds, interactive);
    item.sprite = true;
    ++_sprites;
    if (interactive) item.control->caption = " ";
    if (name == "@diagram") {
        if (_diagram) throw std::runtime_error("Duplicate diagram");
        const auto path = diagram(_shared.content);
        auto decoded = decodeTiff(_shared.resources.read(path), path);
        decoded.setAlpha(opacity / 100.f);
        _diagram = std::make_unique<ImageTexture>(_renderer, decoded);
        item.images.fill(_diagram.get());
    } else if (!name.empty()) {
        item.images.fill(image(name, opacity));
    }
}

ViewCanvas::Item &ViewCanvas::add(Args args, std::size_t geometry, std::size_t action) {
    const auto &event = string(args[action]);
    const auto &tip = string(args[action + 1]);
    if (_items.size() - _sprites >= 256 || event.size() > 128)
        throw std::runtime_error("View control or action limit exceeded");
    const SDL_Rect bounds{number(args[geometry], 0, 1024), number(args[geometry + 1], 0, 768),
                          number(args[geometry + 2], 0, 1024), number(args[geometry + 3], 0, 768)};
    if (bounds.x + bounds.w > 1024 || bounds.y + bounds.h > 768 ||
        (geometry != 1 && (!bounds.w || !bounds.h)))
        throw std::runtime_error("View control exceeds the canvas");
    auto &item = control(string(args[0]), bounds, !event.empty());
    if (!tip.empty()) {
        item.control->tooltip = lookup(tip).message.text;
        _controls.buttons().validateTooltip(item.control->tooltip);
    }
    if (!event.empty()) {
        if (!_bind) throw std::runtime_error("A static frame cannot bind actions");
        _bind(item.control, event);
    }
    return item;
}

std::shared_ptr<Button> ViewCanvas::registerRegion(const std::string &id, SDL_Rect bounds) {
    auto &item = control(id, bounds, true);
    item.region = true;
    return item.control;
}

std::shared_ptr<Button> ViewCanvas::addRegion(Args args) {
    auto &item = add(args, 1, 5);
    item.region = true;
    return item.control;
}

void ViewCanvas::bindControlImages(const std::shared_ptr<Button> &control, std::span<const ScriptValue, 3> names,
                                   int opacity, ImageDrawMode mode) {
    auto &item = _items[controlIndex(control)];
    if (item.images.front()) throw std::runtime_error("Control already has images");
    for (std::size_t i = 0; i < names.size(); ++i)
        item.images[i] = image(string(names[i]), opacity);
    item.imageMode = mode;
}

bool ViewCanvas::hasControlImages(const std::shared_ptr<Button> &control) const {
    return _items[controlIndex(control)].images.front() != nullptr;
}

const ImageTexture *ViewCanvas::image(const std::string &name, int opacity, ImageSampling sampling) {
    const auto key = std::tuple{name, opacity, sampling};
    if (const auto it = _images.textures.find(key); it != _images.textures.end()) return it->second.get();
    auto bytes = _images.bytes + _generatedBytes;
    auto decoded = loadViewImage(_shared.resources, name, opacity, _images.textures.size(), bytes, 24);
    _images.bytes = bytes - _generatedBytes;
    auto texture = std::make_shared<ImageTexture>(_renderer, decoded, sampling);
    return _images.textures.emplace(key, std::move(texture)).first->second.get();
}

std::vector<ScriptHostFunction> ViewCanvas::bindings(std::function<CatalogSelection(const ScriptValue &)> resolve) {
    using enum ScriptKind;
    return {
        {"use_measured", {}, Nil, [this](Args) -> ScriptValue {
            _localized = true;
            return {};
        }},
        {"measured", {String}, Boolean, [this](Args a) {
            return _localized || !referenceText(lookup(string(a[0])));
        }},
        {"localized", {String}, Boolean, [this](Args a) {
            return localize(lookup(string(a[0])));
        }},
        {"width", {String, Integer, Integer}, Integer, [this](Args a) -> ScriptValue {
            const auto value = lookup(string(a[0]));
            const SDL_Rect bounds{0, 0, number(a[1], 1, 1024), number(a[2], 1, 768)};
            const auto box = prepareTextLine(_shared.data, value.message.text, value.message.locale, "view.width",
                                             _shared.assets.fonts, bounds, FontRole::Small);
            if (box.above + box.below > bounds.h) throw std::runtime_error("View font is too tall");
            return std::int64_t(box.lines.front().right - box.lines.front().left);
        }},
        {"height", {String, Integer, Integer}, Integer, [this](Args a) -> ScriptValue {
            const SDL_Rect bounds{0, 0, number(a[1], 21, 1024), number(a[2], 5, 768)};
            const auto text = prepareRemoteText(_shared.data, _shared.assets.fonts, lookup(string(a[0])),
                                                Style::Body, bounds, false);
            const auto &box = *text.shaped;
            return std::int64_t(box.above + box.below + int(box.lines.size() - 1) * box.lineHeight + 4);
        }},
        {"region", {String, Integer, Integer, Integer, Integer, String, String}, Nil, [this](Args a) -> ScriptValue {
            addRegion(a);
            return {};
        }},
        {"region_caption", {String, String}, Nil, [this](Args a) -> ScriptValue {
            if (_items.empty()) throw std::runtime_error("Caption requires a region");
            bindRegionCaption(_items.size() - 1, lookup(string(a[0])), textStyle(string(a[1])));
            return {};
        }},
        {"text", {String, String, String, Integer, Integer, Integer, Integer, String, String}, Nil,
         [this, resolve](Args a) -> ScriptValue {
            auto &item = add(a, 3, 7);
            item.source = resolve ? resolve(a[1]) : lookup(string(a[1]));
            const auto &name = string(a[2]);
            item.link = name == "link" || name == "wrapped-link";
            if (name == "panel-label") item.shape = Shape::PanelLabel;
            item.button = name == "column-header" || name == "button" || name == "text-button" ||
                          name == "option-button" || name == "dimmed-option-button" ||
                          name == "clipped-button" || name == "centered-clipped-button" ||
                          name == "clipped-row" || name == "local-row";
            const auto style = textStyle(name);
            if ((style == Style::InsetLarge || style == Style::InsetMedium) && item.destination.w <= 10)
                throw std::runtime_error("Inset caption requires space inside its margin");
            if (style == Style::Body && (item.destination.w <= 20 || item.destination.h <= 4))
                throw std::runtime_error("Body requires space inside its margins");
            item.text = prepareRemoteText(_shared.data, _shared.assets.fonts, *item.source, style,
                                          item.destination, !_localized);
            if (style == Style::InsetLarge || style == Style::InsetMedium)
                item.text->ink = Rgb{255, 255, 255};
            if (name == "column-header") {
                item.text->ink = Rgb{255, 255, 255};
                item.text->legacyOverflow = true;
                if (auto &box = item.text->shaped) {
                    const auto &area = item.destination;
                    box->baseline = area.y + std::clamp(area.h / 2 + 2, box->above, area.h - box->below);
                }
            }
            item.control->caption = item.text->text;
            return {};
        }},
        {"hover_border", {}, Nil, [this](Args) -> ScriptValue {
            if (_items.empty() || !_items.back().text) throw std::runtime_error("Expected a label");
            _items.back().hoverBorder = true;
            return {};
        }},
        {"caption_tip", {String, String}, Nil, [this](Args a) -> ScriptValue {
            if (_items.empty() || !_items.back().source) throw std::runtime_error("Expected a catalog label");
            auto &item = _items.back();
            const auto tip = _shared.content.viewText(_target, _shared.locale, string(a[0]),
                                                      {{string(a[1]), item.source->message.text}});
            _controls.buttons().validateTooltip(tip.message.text);
            item.control->tooltip = tip.message.text;
            return {};
        }},
        {"hit_box", {Integer, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
            if (_items.empty() || !_items.back().text || _items.back().duration || _items.back().hidden || _items.back().hitBox)
                throw std::runtime_error("Hit box requires a new static label");
            _items.back().control->bounds = region(a);
            _items.back().hitBox = true;
            return {};
        }},
        {"path", {String, Integer}, Nil, [this](Args a) -> ScriptValue {
            if (_paths.size() >= 32) throw std::runtime_error("Too many view paths");
            _paths.push_back({_shared.assets.theme.color(string(a[0])).rgb(), number(a[1], 0, 8), {}});
            return {};
        }},
        {"segment", {Integer, Integer, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
            if (_paths.size() >= 32) throw std::runtime_error("Too many view paths");
            const auto point = [&](int offset) {
                return SDL_FPoint{float(number(a[offset], 0, 1023)), float(number(a[offset + 1], 0, 767))};
            };
            _paths.push_back({packedColor(a[4]), 0, {point(0), point(2)}});
            return {};
        }},
        {"point", {Number, Number}, Nil, [this](Args a) -> ScriptValue {
            if (_paths.empty() || _paths.back().points.size() >= 256)
                throw std::runtime_error("Expected an open view path with space");
            auto &path = _paths.back();
            const auto x = std::get<double>(a[0]), y = std::get<double>(a[1]);
            if (x < path.radius || x > 1023 - path.radius || y < path.radius || y > 767 - path.radius)
                throw std::runtime_error("View point exceeds the canvas");
            path.points.push_back({float(x), float(y)});
            return {};
        }},
        {"underlay", {Integer, Integer, Integer, Integer, Integer, Integer, Integer}, Nil,
         [this](Args a) -> ScriptValue {
            if (_underlays.size() >= 256) throw std::runtime_error("Too many background rectangles");
            const auto channel = [&](int i) { return static_cast<std::uint8_t>(number(a[i], 0, 255)); };
            _underlays.emplace_back(region(a), Rgb{channel(4), channel(5), channel(6)});
            return {};
        }},
        {"preload_image", {String}, Nil, [this](Args a) -> ScriptValue {
            image(string(a[0]), 100);
            return {};
        }},
        {"image", {String, String, String, String, Integer, Integer, Integer, Integer, Integer, String, String}, Nil,
         [this](Args a) -> ScriptValue {
            auto &item = add(a, 4, 9);
            bindControlImages(item.control, a.subspan<1, 3>(), number(a[8], -1, 100));
            return {};
        }},
        {"scaled_image", {String, String, String, Integer, Integer, Integer, Integer, String, String}, Nil,
         [this](Args a) -> ScriptValue {
            const auto filter = sampling(string(a[2]));
            auto &item = add(a, 3, 7);
            item.images.fill(image(string(a[1]), 100, filter));
            item.scaled = true;
            return {};
        }},
        {"corner_background", {Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
            if (_items.empty()) throw std::runtime_error("Corner background requires a region");
            auto &item = _items.back();
            const auto &bounds = item.destination;
            if (!item.region || bounds.w <= 0 || bounds.h <= 0 || item.images.front())
                throw std::runtime_error("Invalid or duplicate corner background");
            const auto bytes = std::size_t(bounds.w) * bounds.h * 4;
            if (_images.bytes + _generatedBytes + bytes > viewImageByteBudget) throw std::runtime_error("View image budget exceeded");
            const auto color = [&](std::size_t index) {
                const auto rgb = packedColor(a[index]);
                return ThemeColor{rgb.r / 255.f, rgb.g / 255.f, rgb.b / 255.f};
            };
            item.imageOpacity = static_cast<std::uint8_t>(number(a[2], 0, 255));
            auto raster = makeButtonBackground(bounds.w, bounds.h, color(0), color(1));
            auto &texture = _generatedImages.emplace_back(std::make_unique<ImageTexture>(_renderer, raster));
            _generatedBytes += bytes;
            item.images.fill(texture.get());
            item.imageMode = ImageDrawMode::Blend;
            return {};
        }},
        {"paint_box", {String, Integer}, Nil, [this](Args a) -> ScriptValue {
            if (_items.empty()) throw std::runtime_error("Box requires a control");
            const auto &style = string(a[0]);
            if (style != "fill" && style != "outline" && style != "active-fill" && style != "active-outline")
                throw std::runtime_error("Unknown box style");
            _items.back().outline = style == "outline" || style == "active-outline";
            _items.back().activeOnly = style == "active-fill" || style == "active-outline";
            _items.back().boxColor = packedColor(a[1]);
            return {};
        }},
        {"fit_image", {}, Nil, [this](Args) -> ScriptValue {
            if (_items.empty() || !_items.back().images.front()) throw std::runtime_error("Expected an image");
            _items.back().scaled = true;
            return {};
        }},
        {"tooltip", {String}, Nil, [this, resolve = std::move(resolve)](Args a) -> ScriptValue {
            if (_items.empty()) throw std::runtime_error("Tooltip requires a control");
            const auto tip = resolve ? resolve(a[0]) : lookup(string(a[0]));
            _controls.buttons().validateTooltip(tip.message.text);
            _items.back().control->tooltip = tip.message.text;
            return {};
        }},
        {"blend_image", {}, Nil, [this](Args) -> ScriptValue {
            if (_items.empty() || !_items.back().images.front()) throw std::runtime_error("Expected an image");
            _items.back().imageMode = ImageDrawMode::Blend;
            return {};
        }},
        {"visible_when_enabled", {}, Nil, [this](Args) -> ScriptValue {
            if (_items.empty()) throw std::runtime_error("Visibility requires a control");
            _items.back().enabledOnly = true;
            return {};
        }},
        {"sample_plot", {Integer, Integer, Number, Number, Number, Number, Number, Number}, Nil,
         [this](Args a) -> ScriptValue {
            if (_items.empty() || !_items.back().gradient || _items.back().plot)
                throw std::runtime_error("Sample plot requires a gradient");
            const auto channel = [&](std::size_t i, double minimum) {
                const auto value = std::get<double>(a[i]);
                if (!(value >= minimum && value <= 1)) throw std::runtime_error("Invalid sample plot color");
                return static_cast<float>(value);
            };
            _items.back().plot = SamplePlot{float(number(a[0], 1, 65535)), float(number(a[1], 1, 65535)),
                {channel(2, 0), channel(3, 0), channel(4, 0)}, {channel(5, -1), channel(6, -1), channel(7, -1)}};
            return {};
        }},
        {"plot_baseline", {Integer}, Nil, [this](Args a) -> ScriptValue {
            if (_items.empty() || !_items.back().plot) throw std::runtime_error("Plot baseline requires a sample plot");
            auto &item = _items.back();
            item.plot->baselineInset = number(a[0], 0, item.destination.h - 1);
            return {};
        }},
        {"text_ink", {Integer}, Nil, [this](Args a) -> ScriptValue {
            if (_items.empty() || !_items.back().text) throw std::runtime_error("Text ink requires a label");
            auto &item = _items.back();
            item.text->ink = packedColor(a[0]);
            _painter.draw(positioned(*item.text, {0, 0, item.destination.w, item.destination.h}), 0);
            return {};
        }},
        {"image_switch", {}, Nil, [this](Args) -> ScriptValue {
            if (_items.empty() || !_items.back().images.front()) throw std::runtime_error("Expected an image");
            _items.back().imageSwitch = true;
            return {};
        }},
        {"signal_gradient", {Number, Number, Number, Number, Number, Number, Number}, Nil,
         [this](Args a) -> ScriptValue {
            if (_items.empty() || !_items.back().region || _items.back().signalGradient)
                throw std::runtime_error("Signal gradient requires a region");
            const auto channel = [&](std::size_t i) {
                const auto value = std::get<double>(a[i]);
                if (!(value >= 0 && value <= 1) && !(i < 6 && value == -1))
                    throw std::runtime_error("Signal gradient channel is out of range");
                return static_cast<float>(value);
            };
            const float alpha = channel(6);
            _items.back().signalGradient = std::array{
                SDL_FColor{channel(0), channel(1), channel(2), alpha},
                SDL_FColor{channel(3), channel(4), channel(5), alpha}};
            return {};
        }},
        {"image_label", {String}, Nil, [this](Args a) -> ScriptValue {
            if (_items.empty() || !_items.back().images.front()) throw std::runtime_error("Expected an image");
            _items.back().control->caption = lookup(string(a[0])).message.text;
            return {};
        }},
        {"icon", {String, String, String, String, Integer, Integer, Integer, Integer, String, String}, Nil,
         [this](Args a) -> ScriptValue {
            auto &item = add(a, 4, 8);
            if (item.destination.w < 5 || item.destination.h < 5) throw std::runtime_error("Icon frame is too small");
            item.shape = Shape::Icon;
            for (std::size_t i = 0; i < item.images.size(); ++i) item.images[i] = image(string(a[i + 1]), 100);
            return {};
        }},
        {"fill", {String, String, Integer, Integer, Integer, Integer, String, String}, Nil,
         [this](Args a) -> ScriptValue {
            auto &item = add(a, 2, 6);
            item.fill = _shared.assets.theme.color(string(a[1])).rgb();
            return {};
        }},
        {"gradient", {String, Integer, Integer, Integer, Integer, Integer, Integer, Integer, String, String}, Nil,
         [this](Args a) -> ScriptValue {
            const auto bounds = region(a.subspan(1));
            if (bounds.w < 2 || bounds.h < 2) throw std::runtime_error("Gradient is too small");
            add(a, 1, 8).gradient = std::array{packedColor(a[5]), packedColor(a[6]), packedColor(a[7])};
            return {};
        }},
        {"shape", {String, String, Integer, Integer, Integer, Integer, String, String}, Nil,
         [this](Args a) -> ScriptValue {
            auto &item = add(a, 2, 6);
            if (string(a[1]) == "panel") item.shape = Shape::Panel;
            else if (string(a[1]) == "flat-panel") item.shape = Shape::PanelLabel;
            else if (string(a[1]) == "button") item.shape = Shape::Button;
            else if (string(a[1]) == "button-frame") {
                if (item.destination.w <= 4 || item.destination.h <= 4) throw std::runtime_error("Button is too small");
                item.shape = Shape::ButtonFrame;
            } else if (string(a[1]) == "highlight") item.shape = Shape::Highlight;
            else if (string(a[1]) == "text-frame") item.shape = Shape::TextFrame;
            else if (string(a[1]) == "frame") item.shape = Shape::Frame;
            else if (string(a[1]) == "menu-frame") item.shape = Shape::MenuFrame;
            else if (item.destination.w < 10 || item.destination.h < 8) throw std::runtime_error("Arrow is too small");
            else if (string(a[1]) == "up") item.shape = Shape::Up;
            else if (string(a[1]) == "down") item.shape = Shape::Down;
            else throw std::runtime_error("Unknown view shape");
            return {};
        }},
        {"slide", {Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
            if (_items.empty() || _items.back().duration || _items.back().hidden || _items.back().hitBox || _items.back().control == _surface ||
                (_indicator && _items.back().control == _indicator->control))
                throw std::runtime_error("Slide requires a movable control");
            auto &item = _items.back();
            item.origin = {number(a[0], -1024, 1024), number(a[1], -768, 768)};
            item.duration = number(a[2], 1, 60000);
            item.control->bounds.x = item.origin.x;
            item.control->bounds.y = item.origin.y;
            return {};
        }},
        {"caption_reveal", {String, String, String, Integer}, Nil, [this](Args a) -> ScriptValue {
            const auto &name = string(a[0]);
            const auto &id = string(a[1]);
            const auto item = std::ranges::find_if(_items, [&](const auto &entry) { return entry.control->id() == id; });
            if (name.empty() || name.size() > 256 || _captionReveals.contains(name) ||
                item == _items.end() || !item->source || !item->text)
                throw std::runtime_error("Invalid named caption reveal");

            const auto index = static_cast<std::size_t>(item - _items.begin());
            auto label = lookup(string(a[2]));
            auto caption = prepareCaption(index, label, item->text->style);
            const auto rate = number(a[3], 1, 60000);
            const auto duration = std::uint64_t(TextBuffer(_shared.data, caption.text).graphemes()) * rate;
            if (!duration || duration > INT32_MAX)
                throw std::runtime_error("Invalid named caption reveal duration");
            _captionReveals.emplace(name, NamedReveal{index, std::move(label), static_cast<std::uint32_t>(duration)});
            return {};
        }},
        {"reveal", {Integer}, Nil, [this](Args a) -> ScriptValue {
            reveal(number(a[0], 1, 60000), {});
            return {};
        }},
        {"reveal_rate", {Integer}, Nil, [this](Args a) -> ScriptValue {
            if (_items.empty() || !_items.back().source || _items.back().text->style != Style::LocalText ||
                _items.back().caption)
                throw std::runtime_error("Rate reveal requires a new local text label");
            auto &item = _items.back();
            const auto interval = static_cast<std::uint32_t>(number(a[0], 1, 60000));
            const auto count = TextBuffer(_shared.data, item.text->text).graphemes();
            if (count > INT32_MAX / interval) throw std::runtime_error("Caption duration exceeds 2^31 ms");
            item.caption.emplace(_shared.data);
            item.caption->start(item.text->text, _started, static_cast<std::uint32_t>(count) * interval);
            showPrefix(item);
            return {};
        }},
        {"reveal_steps", {Integer}, Nil, [this](Args a) -> ScriptValue {
            if (_items.empty() || !_items.back().text || _items.back().text->style != Style::ClippedTitle ||
                _items.back().caption)
                throw std::runtime_error("Stepped reveal requires a new clipped title");
            auto &item = _items.back();
            item.caption.emplace(_shared.data);
            item.caption->startStepped(item.text->text, _started, number(a[0], 1, 60000));
            showPrefix(item);
            return {};
        }},
        {"reveal_from", {Integer, String}, Nil, [this](Args a) -> ScriptValue {
            reveal(number(a[0], 1, 60000), string(a[1]));
            return {};
        }},
    };
}

void ViewCanvas::drawFrame() {
    using enum ScriptKind;
    const auto state = _shared.content.invokeView(_target, "open", {}, {});
    if (state != "ready") throw std::runtime_error("Expected a ready frame");

    auto host = bindings();
    std::optional<std::vector<std::string>> names;
    host.push_back({"image_list", {String}, Integer, [&](Args a) {
        if (names) throw std::runtime_error("Only one image list is allowed per frame");
        names = imageList(_shared.resources, string(a[0]));
        return std::int64_t(names->size());
    }});
    host.push_back({"image_name", {Integer}, String, [&](Args a) {
        if (!names) throw std::runtime_error("Missing image list");
        return names->at(number(a[0], 1, static_cast<int>(names->size())) - 1);
    }});
    host.push_back({"random_index", {Integer}, Integer, [](Args a) {
        std::random_device random;
        return std::uniform_int_distribution<std::int64_t>(1, number(a[0], 1, 256))(random);
    }});
    bool attempted = false;
    host.push_back({"try_image", {String, String}, Boolean, [&](Args a) {
        if (std::exchange(attempted, true)) throw std::runtime_error("Only one optional image is allowed per frame");
        const auto filter = sampling(string(a[1]));
        try {
            image(string(a[0]), 100, filter);
            return true;
        } catch (const std::runtime_error &) {
            return false;
        }
    }});
    if (!_shared.content.invokeView(_target, "compose", {}, std::move(host)).empty())
        throw std::runtime_error("Unexpected frame result");
    draw(true);
}

void ViewCanvas::reveal(int duration, std::string initialKey) {
    if (_items.empty() || !_items.back().source || _items.back().caption || _items.back().shown)
        throw std::runtime_error("Reveal requires a new caption");
    auto &item = _items.back();
    const auto style = item.text->style;
    if (style != Style::Body && (!initialKey.empty() || (style != Style::LocalText && style != Style::ClippedBody)))
        throw std::runtime_error("Expected a body or local text caption");
    item.caption.emplace(_shared.data);
    item.caption->start(item.text->text, _started, duration);
    if (initialKey.empty()) return showPrefix(item);
    const auto initial = lookup(initialKey);
    item.shown = prepareRemoteText(_shared.data, _shared.assets.fonts, initial, Style::Body, item.destination,
                                   !_localized);
    item.control->caption = item.shown->text;
}

RemoteText ViewCanvas::preparePrefix(const Item &item) const {
    auto value = *item.source;
    value.message.text = item.caption->text();
    if (item.captionBaseline) return prepareBaselineLine(value, item.destination.w - item.captionBaseline->x);
    const bool reference = item.liveBody ? !_localized : item.text->legacy;
    auto shown = prepareRemoteText(_shared.data, _shared.assets.fonts, value, item.text->style, item.destination,
                                   reference);
    shown.ink = item.text->ink;
    if (shown.style == Style::Body && shown.shaped) {
        const auto &full = *item.text->shaped;
        if (shown.shaped->above > full.above || shown.shaped->lineHeight > full.lineHeight ||
            *full.baseline + int(shown.shaped->lines.size() - 1) * full.lineHeight + shown.shaped->below >
                full.bounds.y + full.bounds.h)
            throw std::runtime_error("Caption prefix exceeds its accepted layout");
        shown.shaped->baseline = full.baseline;
        shown.shaped->lineHeight = full.lineHeight;
    }
    return shown;
}

void ViewCanvas::showPrefix(Item &item) {
    item.shown = preparePrefix(item);
    item.control->caption = item.caption->text();
}

void ViewCanvas::restartSlides(std::uint32_t now) noexcept {
    _started = now;
    for (auto &item : _items) {
        if (!item.duration) continue;
        item.settled = false;
        item.control->bounds.x = item.origin.x;
        item.control->bounds.y = item.origin.y;
    }
}

void ViewCanvas::update(std::uint32_t now, bool animateButtons) {
    const auto elapsed = now - _started;
    const bool started = elapsed < 0x80000000U;
    for (auto &item : _items) {
        if (item.duration && !item.settled) {
            if (!animateButtons || (started && elapsed >= item.duration)) {
                item.control->bounds = item.destination;
                item.settled = true;
            } else if (started) {
                const auto position = [&](int from, int to) {
                    return from + int(double(elapsed) * float(double(to - from) / item.duration));
                };
                item.control->bounds.x = position(item.origin.x, item.destination.x);
                item.control->bounds.y = position(item.origin.y, item.destination.y);
            }
        }
    }
    if (started && elapsed) updateCaptions(now);
}

void ViewCanvas::stageCaptionPrefix(Item &item, std::uint32_t now, CaptionBatch &changes) {
    if (!item.caption || !item.caption->active()) return;
    item.caption->update(now);
    if (item.shown && item.shown->text == item.caption->text()) return;
    try {
        auto prefix = preparePrefix(item);
        if (item.liveBody) preflightText(prefix);
        changes.stage(item.shown, *item.control, std::move(prefix));
    } catch (...) {
        item.caption->cancel();
        throw;
    }
}

bool ViewCanvas::captionRevealing(std::size_t index) const {
    const auto &caption = _items.at(index).caption;
    return caption && caption->active();
}

bool ViewCanvas::updateCaption(std::size_t index, std::uint32_t now) {
    CaptionBatch changes;
    stageCaptionPrefix(_items.at(index), now, changes);
    return changes.publish();
}

void ViewCanvas::updateCaptions(std::uint32_t now) {
    CaptionBatch changes;
    for (auto &item : _items) stageCaptionPrefix(item, now, changes);
    changes.publish();
}

bool ViewCanvas::animating(std::uint32_t now) const {
    const auto elapsed = now - _started;
    return std::ranges::any_of(_items, [&](const Item &item) {
        const bool moving = item.duration && !item.settled && (elapsed >= 0x80000000U || elapsed < item.duration);
        return moving || (item.caption && item.caption->active());
    });
}

void ViewCanvas::clear(SDL_Rect bounds) {
    fill(bounds, _shared.assets.theme.color("Background").rgb());
}

void ViewCanvas::fill(SDL_Rect bounds, Rgb color) {
    check(SDL_SetRenderClipRect(&_renderer, nullptr));
    drawFill(bounds, color);
}

void ViewCanvas::drawFill(SDL_Rect bounds, Rgb color) {
    const SDL_FRect rect{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
    check(SDL_SetRenderDrawColor(&_renderer, color.r, color.g, color.b, 255));
    check(SDL_RenderFillRect(&_renderer, &rect));
}

void ViewCanvas::border(SDL_Rect bounds, Rgb color, std::uint8_t opacity) {
    drawBorder(_renderer, bounds, color, opacity);
}

void ViewCanvas::gradient(SDL_Rect bounds, const std::array<Rgb, 3> &colors, const SamplePlot *plot,
                          std::span<const int> samples) {
    const auto color = [](Rgb c) { return SDL_FColor{c.r / 255.f, c.g / 255.f, c.b / 255.f, 1}; };
    check(SDL_SetRenderClipRect(&_renderer, nullptr));
    cornerGradient(bounds, color(colors[0]), color(colors[1]));
    if (plot) {
        check(SDL_SetRenderClipRect(&_renderer, &bounds));
        plotSamples(bounds, *plot, samples);
        check(SDL_SetRenderClipRect(&_renderer, nullptr));
    }
    border({bounds.x, bounds.y, bounds.w - 1, bounds.h - 1}, colors[2]);
}

void ViewCanvas::plotSamples(SDL_Rect bounds, const SamplePlot &plot, std::span<const int> samples) {
    if (samples.size() < 2) return;
    const auto step = float(bounds.w) / samples.size();
    const auto scale = float(bounds.h) / plot.height;
    const float baseline = float(bounds.y + bounds.h - plot.baselineInset);
    const auto color = [&](int sample) {
        const auto level = sample / plot.colorRange;
        const auto channel = [&](std::size_t i) { return std::clamp(plot.base[i] + level * plot.slope[i], 0.f, 1.f); };
        return SDL_FColor{channel(0), channel(1), channel(2), 1};
    };
    constexpr std::array<int, 6> indices{0, 1, 2, 1, 3, 2};
    for (std::size_t i = 1; i < samples.size(); ++i) {
        const float x0 = bounds.x + (i - 1) * step, x1 = bounds.x + i * step;
        const float y0 = baseline - samples[i - 1] * scale;
        const float y1 = baseline - samples[i] * scale;
        const float length = std::hypot(x1 - x0, y1 - y0);
        if (length == 0.f) continue;
        const float nx = -(y1 - y0) / length * .5f, ny = (x1 - x0) / length * .5f;
        const auto a = color(samples[i - 1]), b = color(samples[i]);
        const std::array<SDL_Vertex, 4> vertices{{
            {{x0 + nx, y0 + ny}, a, {}}, {{x1 + nx, y1 + ny}, b, {}},
            {{x0 - nx, y0 - ny}, a, {}}, {{x1 - nx, y1 - ny}, b, {}},
        }};
        check(SDL_RenderGeometry(&_renderer, nullptr, vertices.data(), 4, indices.data(), 6));
    }
}

void ViewCanvas::cornerGradient(SDL_Rect bounds, SDL_FColor a, SDL_FColor b) {
    const float x = bounds.x, y = bounds.y, right = x + bounds.w, bottom = y + bounds.h;
    const std::array<SDL_Vertex, 4> vertices{{
        {{x, y}, a, {}}, {{right, y}, b, {}}, {{x, bottom}, b, {}}, {{right, bottom}, a, {}}
    }};
    constexpr std::array<int, 6> indices{0, 1, 2, 1, 3, 2};
    check(SDL_RenderGeometry(&_renderer, nullptr, vertices.data(), 4, indices.data(), 6));
}

std::size_t ViewCanvas::bindCaption() {
    if (_items.empty() || _items.back().shape != Shape::Button || _items.back().text)
        throw std::runtime_error("Live caption requires a button");
    _items.back().text.emplace();
    return _items.size() - 1;
}

std::size_t ViewCanvas::bindCenteredCaption(int normalOpacity) {
    if (_items.empty() || !_items.back().region || _items.back().text)
        throw std::runtime_error("Centered caption requires a new region");
    _items.back().text.emplace();
    _items.back().normalTextOpacity = static_cast<std::uint8_t>(normalOpacity);
    return _items.size() - 1;
}

std::size_t ViewCanvas::bindBodyCaption() {
    if (_items.empty() || !_items.back().gradient || _items.back().text || _items.back().destination.w <= 10)
        throw std::runtime_error("Body caption requires a new gradient with space for its inset");
    _items.back().text.emplace();
    _items.back().liveBody = true;
    return _items.size() - 1;
}

std::size_t ViewCanvas::bindFillCaption() {
    if (_items.empty() || !_items.back().fill || _items.back().text)
        throw std::runtime_error("Live caption requires a new filled control");
    _items.back().text.emplace();
    return _items.size() - 1;
}

std::size_t ViewCanvas::bindBaselineCaption(const std::shared_ptr<Button> &control, SDL_Point offset) {
    const auto index = controlIndex(control);
    auto &item = _items[index];
    if (item.text || item.captionBaseline || offset.x < 0 || offset.x >= item.destination.w)
        throw std::runtime_error("Invalid baseline caption binding");
    item.captionBaseline = offset;
    return index;
}

void ViewCanvas::drawBaselineCaption(std::size_t index) {
    const auto &item = _items.at(index);
    const auto &line = item.caption ? item.shown : item.text;
    if (!line) return;
    const auto offset = item.captionBaseline.value();
    const auto &bounds = item.control->bounds;
    drawText(*line, {bounds.x + offset.x, bounds.y + offset.y});
}

void ViewCanvas::publishProgressWidth(std::size_t index, int width) noexcept {
    _items[index].control->bounds.w = width;
}

namespace {
void sizeBaselineCaption(RemoteText &line, int width) {
    const int above = line.shaped ? line.shaped->above : 0;
    const int height = line.shaped ? above + line.shaped->below : line.bounds.h;
    positionMeasuredLine(line, {0, -above, width, height}, 0, {255, 255, 255});
    line.legacyOverflow = true;
}
}

RemoteText ViewCanvas::prepareBaselineLine(const CatalogSelection &value, int width) const {
    auto line = prepareMeasuredLine(_shared.data, _shared.assets.fonts, value, FontRole::Small, 13, 0, !_localized);
    sizeBaselineCaption(line, width);
    return line;
}

ViewCanvas::Caption ViewCanvas::prepareCaption(std::size_t index, const CatalogSelection &value,
                                                RemoteTextStyle style) const {
    const auto &item = _items.at(index);
    if (item.captionBaseline) {
        const int width = item.destination.w - item.captionBaseline->x;
        return {index, prepareBaselineLine(value, width), value.message.text};
    }
    auto label = prepareRemoteText(_shared.data, _shared.assets.fonts, value, style, item.destination, !_localized);
    if (item.liveBody) label.ink = Rgb{255, 255, 255};
    return {index, std::move(label), value.message.text};
}

ViewCanvas::Caption ViewCanvas::prepareLiveCaption(std::size_t index, const CatalogSelection &value,
                                                    RemoteTextStyle style) {
    auto caption = prepareCaption(index, value, style);
    caption.label.ink = Rgb{255, 255, 255};
    preflightCaption(caption);
    return caption;
}

std::size_t ViewCanvas::controlIndex(const std::shared_ptr<Button> &control) const {
    const auto it = std::ranges::find(_items, control, &Item::control);
    if (it == _items.end()) throw std::runtime_error("Caption control is outside the view");
    return static_cast<std::size_t>(it - _items.begin());
}

void ViewCanvas::bindRegionCaption(std::size_t index, const CatalogSelection &source, RemoteTextStyle style) {
    auto &item = _items.at(index);
    if (!item.region || item.text || item.destination.w <= 20 || item.destination.h <= 4)
        throw std::runtime_error("Caption requires an unbound region with room for text");
    if (style != Style::InsetWrapped && style != Style::ClippedBody &&
        style != Style::ClippedText && style != Style::ClippedButton)
        throw std::runtime_error("Unsupported region caption style");
    item.source = source;
    item.regionCaption = true;
    auto initial = source;
    initial.message.text.clear();
    publishCaption(prepareCaption(index, initial, style));
}

void ViewCanvas::bindRegionCaption(const std::shared_ptr<Button> &control, const CatalogSelection &source,
                                   RemoteTextStyle style) {
    bindRegionCaption(controlIndex(control), source, style);
}

void ViewCanvas::bindRegionButton(const std::shared_ptr<Button> &control, const std::string &labelKey) {
    const auto index = controlIndex(control);
    auto &item = _items[index];
    if (!item.region || item.text || item.duration)
        throw std::runtime_error("Button caption requires an unlabeled stationary region");
    publishCaption(prepareCaption(index, lookup(labelKey), Style::CenteredButton));
    item.button = true;
}

std::string_view ViewCanvas::captionText(const std::shared_ptr<Button> &control) const {
    const auto &text = _items[controlIndex(control)].text;
    return text ? text->text : std::string_view{};
}

ViewCanvas::Caption ViewCanvas::prepareRegionCaption(const std::shared_ptr<Button> &control, std::string_view text) const {
    const auto index = controlIndex(control);
    const auto &item = _items[index];
    if (!item.regionCaption) throw std::runtime_error("Region has no live caption");
    auto source = *item.source;
    source.message.text = text;
    return prepareCaption(index, source, item.text->style);
}

std::array<ViewCanvas::Caption, 2> ViewCanvas::alternateCaptions(const std::shared_ptr<Button> &control,
                                                               const CatalogSelection &alternate) const {
    const auto index = controlIndex(control);
    const auto &item = _items[index];
    if (!item.button || !item.text)
        throw std::runtime_error("Alternate captions require a labeled button");
    return {Caption{index, *item.text, item.text->text}, prepareCaption(index, alternate, item.text->style)};
}

void ViewCanvas::preflightText(const RemoteText &text) {
    _painter.draw(positioned(text, {0, 0, text.bounds.w, text.bounds.h}), 0);
}

void ViewCanvas::preflightCaption(const Caption &caption) {
    preflightText(caption.label);
}

void ViewCanvas::publishCaption(Caption value) noexcept {
    auto &item = _items[value.index];
    item.text = std::move(value.label);
    item.control->caption = std::move(value.text);
}

ViewCanvas::PreparedReveal ViewCanvas::prepareCaptionReveal(std::size_t index, CatalogSelection source,
                                                            RemoteTextStyle style, std::uint32_t rate,
                                                            std::uint32_t now) {
    auto target = prepareCaption(index, source, style);
    preflightCaption(target);
    const auto duration = std::uint64_t(TextBuffer(_shared.data, target.text).graphemes()) * rate;
    if ((!duration && !_items[index].captionBaseline && !_items[index].liveBody) || duration > INT32_MAX)
        throw std::runtime_error("Caption reveal timing is invalid");
    CaptionReveal timer(_shared.data, _items[index].control->caption);
    timer.start(target.text, now, static_cast<std::uint32_t>(duration));
    return {std::move(target), std::move(source), std::move(timer)};
}

void ViewCanvas::publishCaptionReveal(PreparedReveal value) noexcept {
    auto &item = _items[value.target.index];
    if (!item.caption && !item.shown) item.shown = std::move(item.text);
    item.text = std::move(value.target.label);
    item.source = std::move(value.source);
    item.caption = std::move(value.timer);
}

void ViewCanvas::restoreCaptionReveal(std::size_t index, const ViewCanvas &previous, std::size_t previousIndex) {
    const auto &old = previous._items.at(previousIndex);
    if (!old.caption) return;
    auto target = prepareCaption(index, *old.source, old.text->style);
    auto visible = *old.source;
    visible.message.text = old.control->caption;
    auto shown = prepareCaption(index, visible, old.text->style);
    preflightCaption(target);
    preflightCaption(shown);
    publishCaptionReveal({std::move(target), *old.source, old.caption->clone()});
    _items[index].shown = std::move(shown.label);
    _items[index].control->caption = std::move(shown.text);
}

void ViewCanvas::restoreBaselineCaption(std::size_t index, const ViewCanvas &previous, std::size_t previousIndex) {
    const auto &old = previous._items.at(previousIndex);
    if (old.caption) {
        restoreCaptionReveal(index, previous, previousIndex);
    } else if (old.text) {
        const auto &item = _items.at(index);
        auto line = *old.text;
        sizeBaselineCaption(line, item.destination.w - item.captionBaseline.value().x);
        publishCaption({index, std::move(line), old.control->caption});
    }
}

void ViewCanvas::clearCaption(std::size_t index) noexcept {
    auto &item = _items[index];
    item.caption.reset();
    item.source.reset();
    item.shown.reset();
    item.text.reset();
    item.control->caption.clear();
}

void ViewCanvas::startCaptionReveal(std::string_view name, std::uint32_t started, std::uint32_t now) {
    const auto found = _captionReveals.find(name);
    if (found == _captionReveals.end()) throw std::runtime_error("Unknown caption reveal");
    auto [index, label, duration] = found->second;
    auto &item = _items[index];
    auto next = prepareCaption(index, label, item.text->style);
    CaptionReveal timer(_shared.data);
    timer.start(next.text, started, duration);

    publishCaptionReveal({std::move(next), std::move(label), std::move(timer)});
    if (started != now) {
        item.caption->update(now);
        if (!item.caption->text().empty()) showPrefix(item);
    }
}

void ViewCanvas::pressWhen(int value, bool invertPress) {
    if (_items.empty() || !_items.back().images.front() || _items.back().pressedWhen)
        throw std::runtime_error("Selection requires an image");
    _items.back().pressedWhen = value;
    _items.back().invertPress = invertPress;
}

void ViewCanvas::drawShape(const Item &item, SDL_Rect bounds, ButtonState state) {
    check(SDL_SetRenderClipRect(&_renderer, nullptr));
    if (item.shape == Shape::Button) return _backgrounds.button(bounds, state);
    if (item.shape == Shape::ButtonFrame) {
        _backgrounds.button(bounds, state);
        return clear({bounds.x + 2, bounds.y + 2, bounds.w - 4, bounds.h - 4});
    }
    if (item.shape == Shape::Highlight) return _backgrounds.button(bounds, ButtonState::Highlighted);
    if (item.shape == Shape::PanelLabel) return _backgrounds.panel(bounds);
    if (item.shape == Shape::TextFrame) return border(bounds, _shared.assets.theme.color("TextBorder").rgb());
    if (item.shape == Shape::Frame) return border(bounds, {255, 255, 255});
    if (item.shape == Shape::MenuFrame) return border(bounds, _shared.assets.theme.color("MenuText").rgb());
    const bool icon = item.shape == Shape::Icon;
    if (item.shape == Shape::Panel || (icon && state == ButtonState::Normal))
        _backgrounds.panel(bounds);
    else
        _backgrounds.button(bounds, state);
    if (icon)
        item.images[static_cast<unsigned>(state)]->draw(bounds.x + 2, bounds.y + 2, bounds.w - 4, bounds.h - 4,
                                                        ImageDrawMode::Opaque);
    const auto color = _shared.assets.theme.color(icon && state != ButtonState::Normal
                                                ? "PanelHighlightBorder" : "PanelBorder").rgb();
    if (icon || item.shape == Shape::Panel) {
        border(bounds, color);
    } else {
        check(SDL_SetRenderDrawColor(&_renderer, color.r, color.g, color.b, 255));
        const float x = bounds.x + bounds.w / 2.f, y = bounds.y + bounds.h / 2.f;
        const float rise = item.shape == Shape::Up ? 3.f : -3.f;
        const SDL_FPoint points[]{{x - 4.f, y + rise}, {x, y - rise}, {x + 4.f, y + rise}};
        check(SDL_RenderLines(&_renderer, points, 3));
    }
}

void ViewCanvas::drawImage(const Item &item, SDL_Rect bounds, ButtonState state) {
    auto appearance = state;
    if (item.imageSwitch)
        appearance = _enabled ? ButtonState::Normal : ButtonState::Pressed;
    else if (_selected && item.pressedWhen == _selected)
        appearance = item.invertPress && state == ButtonState::Pressed ? ButtonState::Normal : ButtonState::Pressed;
    const auto *texture = item.images[static_cast<unsigned>(appearance)];
    if (item.scaled)
        texture->draw(bounds.x, bounds.y, bounds.w, bounds.h, item.imageMode, {255, 255, 255}, item.imageOpacity);
    else texture->draw(bounds.x, bounds.y, item.imageMode, {255, 255, 255}, item.imageOpacity);
}

std::shared_ptr<const ImageTexture> ViewCanvas::panelBackground(SDL_Point size, Rgb first, Rgb last) {
    const std::array<int, 8> key{size.x, size.y, first.r, first.g, first.b, last.r, last.g, last.b};
    if (auto found = _panelBackgrounds.find(key); found != _panelBackgrounds.end())
        if (auto texture = found->second.lock())
            return texture;

    std::erase_if(_panelBackgrounds, [](const auto &entry) { return entry.second.expired(); });
    const auto corner = [](Rgb color) { return ThemeColor{color.r / 255.f, color.g / 255.f, color.b / 255.f}; };
    auto image = makeButtonBackground(size.x, size.y, corner(first), corner(last));
    auto texture = std::make_shared<const ImageTexture>(_renderer, image);
    _panelBackgrounds.emplace(key, texture);
    return texture;
}

std::vector<ViewCanvas::SurfaceElement> ViewCanvas::prepareSurface(const ContentSet &content, std::string_view target,
                                                                  SDL_Point size, std::span<const ScriptValue> borderColors,
                                                                  std::string_view overlay) {
    using enum ScriptKind;
    using namespace ViewArguments;
    using Args = std::span<const ScriptValue>;
    std::vector<SurfaceElement> elements;
    bool hasImage = false;
    bool hasOverlay = false;
    const auto rect = [size](Args args) -> SDL_Rect {
        const int x = number(args[0], 0, size.x - 1);
        const int y = number(args[1], 0, size.y - 1);
        return {x, y, number(args[2], 1, size.x - x), number(args[3], 1, size.y - y)};
    };
    const bool styledBorder = !borderColors.empty();
    std::vector<ScriptHostFunction> hosts{
        {"image_clip", std::vector(4, Integer), Nil, [&](Args args) -> ScriptValue {
            if (std::exchange(hasImage, true)) throw std::runtime_error("Repeated surface image layer");
            elements.emplace_back(rect(args));
            return {};
        }},
        {"border", std::vector(styledBorder ? 6 : 5, Integer), Nil, [&](Args args) -> ScriptValue {
            const auto normal = packedColor(args[4]);
            elements.emplace_back(SurfaceBorder{rect(args), normal, styledBorder ? packedColor(args[5]) : normal});
            return {};
        }},
    };
    if (!overlay.empty()) {
        hosts.push_back({std::string(overlay), {}, Nil, [&](Args) -> ScriptValue {
            if (std::exchange(hasOverlay, true)) throw std::runtime_error("Repeated surface layer: " + std::string(overlay));
            elements.emplace_back(SurfaceOverlay{});
            return {};
        }});
    }
    const auto view = content.activateView(target, std::move(hosts), ScriptLimits{.hostCalls = 9});
    std::vector<ScriptValue> facts{std::int64_t(size.x), std::int64_t(size.y)};
    facts.insert(facts.end(), borderColors.begin(), borderColors.end());
    if (!std::holds_alternative<std::monostate>(view->invoke("compose", facts)) ||
        !hasImage || (!overlay.empty() && !hasOverlay))
        throw std::runtime_error("Incomplete surface drawing");
    return elements;
}

void ViewCanvas::drawSurface(SDL_Renderer &renderer, const ImageTexture &image, SDL_Rect bounds,
                             SDL_Point imageOffset, std::span<const SurfaceElement> elements,
                             bool highlighted, const std::function<void()> &overlay) {
    RenderState state(renderer);
    check(SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_NONE));
    const auto translate = [&](SDL_Rect rect) {
        return SDL_Rect{bounds.x + rect.x, bounds.y + rect.y, rect.w, rect.h};
    };
    for (const auto &element : elements) {
        if (const auto *clip = std::get_if<SDL_Rect>(&element)) {
            const auto requested = translate(*clip);
            SDL_Rect region;
            if (SDL_GetRectIntersection(&bounds, &requested, &region) && state.within(region))
                image.draw(bounds.x - imageOffset.x, bounds.y - imageOffset.y, ImageDrawMode::Opaque);
        } else if (const auto *stroke = std::get_if<SurfaceBorder>(&element)) {
            if (state.within(bounds))
                drawBorder(renderer, translate(stroke->bounds), highlighted ? stroke->highlighted : stroke->normal);
        } else {
            state.restoreClip();
            overlay();
            check(SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_NONE));
        }
    }
}

void ViewCanvas::drawHalos(SDL_Renderer &renderer, std::span<const SDL_Rect> targets, const Halo &style, float intensity) {
    const RenderState restore(renderer);
    check(SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_BLEND));
    const auto [red, green, blue, alpha] = style.inner;
    const SDL_FColor inner{red * intensity, green * intensity, blue * intensity, alpha};
    const auto &outer = style.outer;
    const float width = style.width;
    constexpr std::array indices{
        4, 5, 1, 4, 1, 0, 6, 7, 2, 6, 2, 1, 8, 9, 3, 8, 3, 2,
        10, 11, 0, 10, 0, 3, 4, 0, 11, 5, 6, 1, 7, 8, 2, 9, 10, 3,
    };
    for (const auto bounds : targets) {
        if (bounds.w <= 0 || bounds.h <= 0) continue;
        const float left = static_cast<float>(bounds.x), top = static_cast<float>(bounds.y);
        const float right = left + bounds.w, bottom = top + bounds.h;
        const std::array<SDL_Vertex, 12> vertices{{
            {{left, top}, inner, {}}, {{right, top}, inner, {}},
            {{right, bottom}, inner, {}}, {{left, bottom}, inner, {}},
            {{left, top - width}, outer, {}}, {{right, top - width}, outer, {}},
            {{right + width, top}, outer, {}}, {{right + width, bottom}, outer, {}},
            {{right, bottom + width}, outer, {}}, {{left, bottom + width}, outer, {}},
            {{left - width, bottom}, outer, {}}, {{left - width, top}, outer, {}},
        }};
        check(SDL_RenderGeometry(&renderer, nullptr, vertices.data(), static_cast<int>(vertices.size()), indices.data(),
                                 static_cast<int>(indices.size())));
    }
}

void ViewCanvas::drawPanel(std::span<const PanelElement> elements, SDL_Point origin, const SDL_Rect &clip) {
    for (const auto &element : elements) {
        if (const auto *texture = std::get_if<std::shared_ptr<const ImageTexture>>(&element)) {
            (*texture)->draw(origin.x, origin.y, ImageDrawMode::Opaque);
        } else if (const auto *stroke = std::get_if<PanelBorder>(&element)) {
            const auto b = stroke->bounds;
            border({b.x + origin.x, b.y + origin.y, b.w, b.h}, stroke->color);
        } else {
            drawText(std::get<RemoteText>(element), origin, &clip);
        }
    }
}

void ViewCanvas::drawText(const RemoteText &text, SDL_Point origin, const SDL_Rect *clip, std::uint8_t opacity) {
    _painter.draw(text, opacity, clip, origin);
}

void ViewCanvas::drawClippedControl(const std::shared_ptr<Button> &control, SDL_Rect clip,
                                    std::span<const Fill> decorations) {
    const auto &item = _items[controlIndex(control)];
    const auto bounds = control->bounds;
    const auto state = _controls.buttons().state(control);
    if (item.fill)
        drawFill(bounds, *item.fill);
    else if (item.images.front())
        drawImage(item, bounds, state);
    for (const auto &[rect, color] : decorations)
        drawFill({bounds.x + rect.x, bounds.y + rect.y, rect.w, rect.h}, color);
    if (item.button)
        _backgrounds.button(bounds, state);
    const auto &label = item.caption ? item.shown : item.text;
    if (label)
        _painter.draw(*label, 255, &clip);
}

void ViewCanvas::render(bool complete, bool highlightIdle, std::span<const int> samples) {
    for (const auto &[bounds, color] : _underlays) fill(bounds, color);
    for (const auto &[color, radius, points] : _paths) {
        if (points.size() < 2) throw std::runtime_error("A view path requires two points");
        check(SDL_SetRenderDrawColor(&_renderer, color.r, color.g, color.b, 255));
        check(SDL_RenderLines(&_renderer, points.data(), int(points.size())));
        if (!radius) continue;
        const float r = float(radius);
        for (const auto &point : points) {
            const SDL_FRect marker{point.x - r, point.y - r, 2 * r + 1, 2 * r + 1};
            check(SDL_RenderFillRect(&_renderer, &marker));
        }
    }
    for (const auto &item : _items) {
        if (item.captionBaseline) continue;
        if (!complete && (!item.control->visible || item.hidden || (item.enabledOnly && !_enabled))) continue;
        const auto &bounds = complete || item.hitBox ? item.destination : item.control->bounds;
        if (!item.sprite && item.duration && (bounds.x < 0 || bounds.y < 0)) continue;
        auto state = _controls.buttons().state(item.control);
        if (highlightIdle && state == ButtonState::Normal) state = ButtonState::Highlighted;
        if (item.control == _surface) {
            check(SDL_SetRenderClipRect(&_renderer, &bounds));
            _paintSurface(bounds, state);
            check(SDL_SetRenderClipRect(&_renderer, nullptr));
        } else if (_indicator && item.control == _indicator->control) {
            const auto index = _indicator->enabled;
            if (const auto *image = _indicator->images[index]) {
                check(SDL_SetRenderClipRect(&_renderer, &bounds));
                image->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
            } else {
                _painter.draw(_indicator->labels[index]);
            }
        } else if (item.signalGradient) {
            const auto signal = [level = std::clamp(_level, 0.f, 1.f)](SDL_FColor color) {
                if (color.r < 0) color.r = level;
                if (color.g < 0) color.g = level;
                if (color.b < 0) color.b = level;
                return color;
            };
            SDL_BlendMode blend;
            check(SDL_GetRenderDrawBlendMode(&_renderer, &blend));
            check(SDL_SetRenderDrawBlendMode(&_renderer, SDL_BLENDMODE_BLEND));
            check(SDL_SetRenderClipRect(&_renderer, &bounds));
            cornerGradient(bounds, signal((*item.signalGradient)[0]), signal((*item.signalGradient)[1]));
            check(SDL_SetRenderDrawBlendMode(&_renderer, blend));
        } else if (item.gradient) {
            gradient(bounds, *item.gradient, item.plot ? &*item.plot : nullptr, samples);
        } else if (item.fill) {
            fill(bounds, *item.fill);
        } else if (item.shape != Shape::None) {
            drawShape(item, bounds, state);
        } else if (item.images.front()) {
            check(SDL_SetRenderClipRect(&_renderer, &bounds));
            drawImage(item, bounds, state);
        }
        if (item.boxColor && (!item.activeOnly || state != ButtonState::Normal)) {
            const auto &box = item.hitBox ? item.control->bounds : bounds;
            check(SDL_SetRenderClipRect(&_renderer, nullptr));
            if (item.outline) border(box, *item.boxColor);
            else fill(box, *item.boxColor);
        }
        if (!item.text) continue;
        if (item.button) {
            check(SDL_SetRenderClipRect(&_renderer, nullptr));
            _backgrounds.button(bounds, state);
        }
        if (item.link) clear(bounds);
        const auto &text = !complete && item.shown ? *item.shown : *item.text;
        const bool inset = text.style == Style::InsetLarge || text.style == Style::InsetMedium;
        const auto opacity = inset ? 217 : state == ButtonState::Normal ? item.normalTextOpacity : 255;
        if (!complete && !item.hitBox && (bounds.x != item.destination.x || bounds.y != item.destination.y))
            _painter.draw(positioned(text, bounds), opacity);
        else _painter.draw(text, opacity);
        if (inset && state != ButtonState::Normal) {
            check(SDL_SetRenderClipRect(&_renderer, nullptr));
            border(bounds, {255, 255, 255}, opacity);
        }
        if ((item.link || item.hoverBorder) && state != ButtonState::Normal) {
            check(SDL_SetRenderClipRect(&_renderer, nullptr));
            border(bounds, _shared.assets.theme.color("TextBorder").rgb());
        }
    }
}

void ViewCanvas::draw(bool complete, const std::function<void()> &overlay, bool highlightIdle,
                      std::span<const int> samples) {
    auto *renderer = &_renderer;
    const bool clipped = SDL_RenderClipEnabled(renderer);
    SDL_Rect previous{};
    SDL_BlendMode blend;
    float r, g, b, a;
    check(SDL_GetRenderClipRect(renderer, &previous));
    check(SDL_GetRenderDrawBlendMode(renderer, &blend));
    check(SDL_GetRenderDrawColorFloat(renderer, &r, &g, &b, &a));
    struct Restore {
        SDL_Renderer *r;
        bool clipped;
        SDL_Rect clip;
        SDL_BlendMode blend;
        float red, green, blue, alpha;
        ~Restore() {
            SDL_SetRenderClipRect(r, clipped ? &clip : nullptr);
            SDL_SetRenderDrawBlendMode(r, blend);
            SDL_SetRenderDrawColorFloat(r, red, green, blue, alpha);
        }
    } restore{renderer, clipped, previous, blend, r, g, b, a};
    render(complete, highlightIdle, samples);
    if (overlay) {
        check(SDL_SetRenderClipRect(renderer, nullptr));
        overlay();
    }
}
} // namespace HackerElite
