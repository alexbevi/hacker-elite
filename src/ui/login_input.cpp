// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_input.h"
#include "ui/legacy_text.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <set>

namespace HackerElite {
namespace {
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
bool masked(InputFieldStyle style) { return style == InputFieldStyle::LoginCode || style == InputFieldStyle::Password; }

struct Cluster {
    std::size_t first, last;
    int left, right;
    bool rtl;
};
std::vector<Cluster> clusters(const TextBox &box) {
    std::vector<Cluster> result;
    std::int64_t pen = 0;
    for (const auto &run : box.lines.front().shaped.runs) {
        std::vector<std::size_t> boundaries{run.source.last};
        for (const auto &glyph : run.shaped.glyphs) boundaries.push_back(glyph.cluster);
        std::sort(boundaries.begin(), boundaries.end());
        boundaries.erase(std::unique(boundaries.begin(), boundaries.end()), boundaries.end());
        for (std::size_t i = 0; i < run.shaped.glyphs.size();) {
            const auto first = run.shaped.glyphs[i].cluster;
            const auto start = pen;
            do { pen += run.shaped.glyphs[i++].xAdvance; }
            while (i < run.shaped.glyphs.size() && run.shaped.glyphs[i].cluster == first);
            const auto end = *std::upper_bound(boundaries.begin(), boundaries.end(), first);
            result.push_back({first, end, static_cast<int>(std::floor(double(std::min(start, pen)) / 64)),
                static_cast<int>(std::ceil(double(std::max(start, pen)) / 64)), (run.source.level & 1) != 0});
        }
    }
    return result;
}
}

struct FieldCaptions::State {
    std::array<std::unique_ptr<CaptionReveal>, 2> captions;
    std::array<bool, 2> writes{};
    bool cancelled = false;
    std::uint32_t start = 0;
};
FieldCaptions::FieldCaptions(std::shared_ptr<State> state) : _state(std::move(state)) {}
FieldCaptions::~FieldCaptions() { cancel(); }
void FieldCaptions::cancel() { _state->cancelled = true; }
bool FieldCaptions::active() const {
    return !_state->cancelled && (_state->captions[0]->active() || _state->captions[1]->active());
}

LoginInput::LoginInput(SDL_Window &window, SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts,
                       ButtonManager &buttons, MessageBox &messages, const CatalogSet &catalogs,
                       const Theme &theme, std::string locale, bool referenceEnglish)
    : LoginInput(window, renderer, data, fonts, buttons, messages, catalogs, theme, std::move(locale), referenceEnglish,
        {{{"userid_name",InputFieldStyle::LoginName},{"userid_code",InputFieldStyle::LoginCode}},"userid_proceed"}) {}

LoginInput::LoginInput(SDL_Window &window, SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts,
                       ButtonManager &buttons, MessageBox &messages, const CatalogSet &catalogs,
                       const Theme &theme, std::string locale, bool referenceEnglish, InputConfiguration configuration)
    : _window(&window), _renderer(&renderer), _data(data), _fonts(&fonts), _buttons(&buttons),
      _messages(&messages),
      _rejectionTitle(catalogs.lookup(locale, "org.hackerelite.base:ui.input.rejected.title")),
      _rejectionBody(catalogs.lookup(locale, "org.hackerelite.base:ui.input.rejected.body")),
      _locale(std::move(locale)), _reference(referenceEnglish), _background(theme.color("PasswordBoxBackground").rgb()),
      _foreground(theme.color("DefaultText").rgb()), _pageBackground(theme.color("Background").rgb()),
      _textBorder(theme.color("TextBorder").rgb()), _text(renderer, fonts.cascade(FontRole::Small)), _submit(std::move(configuration.submit)) {
    if (configuration.fields.empty() || _submit.empty()) throw std::invalid_argument("Input requires fields and a submit control ID");
    std::set<std::string> ids;
    for (const auto &binding : configuration.fields) {
        if (binding.id.empty() || !ids.insert(binding.id).second) throw std::invalid_argument("Input field IDs must be nonempty and unique");
        const auto button = buttons.get(binding.id);
        if (!button) throw std::invalid_argument("Input requires registered field controls");
        _fields.push_back(prepare(button, binding.style, button->caption));
    }
}
LoginInput::~LoginInput() {
    *_alive = false;
    if (const auto captions = _captions.lock()) captions->cancelled = true;
    if (_active) SDL_StopTextInput(_window);
}

std::unique_ptr<LoginInput::Field> LoginInput::prepare(const std::shared_ptr<Button> &button, InputFieldStyle style, std::string text, bool composition) const {
    (void)colors(style);
    // Both legacy metrics and one shaped run already have this rendering byte ceiling.
    if (text.size() > 65536) throw std::runtime_error("Input exceeds the 65536-byte rendering limit");
    TextBuffer value(_data, std::move(text));
    if (std::any_of(value.text().begin(), value.text().end(), [](unsigned char c) { return c < 32 || c == 127 || c == '`'; })
        || splitTextLines(value.text()).size() != 1)
        throw std::runtime_error("Input contains a reserved or control character");
    const bool hidden = masked(style);
    const std::string display = hidden ? std::string(value.graphemes(), '*') : value.text();
    const bool legacy = !composition && _reference && std::all_of(display.begin(), display.end(), [](unsigned char c) { return c < 128; });
    auto result = std::make_unique<Field>(Field{button, style, std::move(value), legacy, {}, {}, {}});
    if (legacy) {
        const auto &font = _fonts->get(FontRole::Small);
        if (hidden) result->lines.push_back(display);
        else result->lines = wrapLegacyText(display, button->bounds.w, font);
        if (!hidden) result->cursorLines = wrapLegacyText(display + "_", button->bounds.w, font);
        for (const auto &line : result->cursorLines) {
            font.shapeRun(line, {TextDirection::LeftToRight, "Latn", "en"});
            font.layoutLegacy(line);
        }
        for (const auto &line : result->lines) {
            font.shapeRun(line, {TextDirection::LeftToRight, "Latn", "en"});
            font.layoutLegacy(line);
        }
    } else {
        auto bounds = button->bounds; bounds.x += 10; bounds.w -= 20;
        auto shaped = prepareTextLine(_data, display, _locale, button->id(), *_fonts, bounds, FontRole::Small);
        if (shaped.above + shaped.below > bounds.h) throw std::runtime_error("Input glyphs exceed the field height");
        result->shaped = std::move(shaped);
    }
    return result;
}

LoginInput::Field *LoginInput::focused() const {
    const auto button = _buttons->highlighted();
    if (!button || !_buttons->editable(button->id())) return nullptr;
    for (const auto &field : _fields) if (field->button == button && _buttons->contains(button)) return field.get();
    return nullptr;
}
bool LoginInput::edit(std::string_view id, TextBuffer value) { return replace(id, value.text()); }
bool LoginInput::replace(std::string_view id, std::string text) {
    for (auto &field : _fields) {
        if (field->button->id() != id || !_buttons->contains(field->button)) continue;
        try {
            auto staged = prepare(field->button, field->style, std::move(text));
            std::string caption = staged->value.text();
            if (_composition && _composition->button == field->button) cancelComposition();
            field->button->caption.swap(caption);
            field = std::move(staged);
            _error.clear();
            return true;
        } catch (const std::exception &error) { reject(error.what()); return false; }
    }
    reject("Input field is not registered");
    return false;
}

void LoginInput::reject(std::string diagnostic) {
    _error = std::move(diagnostic);
    _messages->show(_rejectionTitle, _rejectionBody, static_cast<std::uint32_t>(SDL_GetTicks()));
}

std::unique_ptr<FieldCaptions> LoginInput::animateFields(std::string name, std::string code,
                                                       std::int64_t millisecondsPerGrapheme, std::uint32_t now) {
    if (_fields.size() != 2) throw std::logic_error("Caption animation requires two configured fields");
    constexpr auto maximum = std::numeric_limits<std::int32_t>::max();
    if (millisecondsPerGrapheme < 0 || millisecondsPerGrapheme > maximum)
        throw std::invalid_argument("Field caption pace must be 0..2147483647 milliseconds per grapheme");
    auto pending = std::make_shared<FieldCaptions::State>();
    pending->start = now;
    std::array<std::string, 2> values{std::move(name), std::move(code)};
    for (std::size_t i = 0; i < _fields.size(); ++i) {
        if (!_buttons->contains(_fields[i]->button)) throw std::runtime_error("Animated input field is not registered");
        const auto target = prepare(_fields[i]->button, _fields[i]->style, values[i]);
        const auto duration = target->value.graphemes() * static_cast<std::uint64_t>(millisecondsPerGrapheme);
        if (duration > static_cast<std::uint64_t>(maximum))
            throw std::invalid_argument("Field caption duration must be below 2^31 milliseconds");
        pending->writes[i] = !values[i].empty();
        pending->captions[i] = std::make_unique<CaptionReveal>(_data, _fields[i]->value.text());
        pending->captions[i]->start(std::move(values[i]), now, static_cast<std::uint32_t>(duration));
    }
    auto result = std::unique_ptr<FieldCaptions>(new FieldCaptions(pending));
    cancelComposition();
    if (const auto old = _captions.lock()) old->cancelled = true;
    _captions = std::move(pending);
    _error.clear();
    return result;
}

void LoginInput::updateCaptions(std::uint32_t now, bool enabled) {
    const auto pending = _captions.lock();
    if (!pending || pending->cancelled) return;
    if (enabled && static_cast<std::int32_t>(now - pending->start) < 0) return;
    try {
        std::array<std::unique_ptr<Field>, 2> prepared;
        std::array<std::string, 2> captions;
        for (std::size_t i = 0; i < _fields.size(); ++i) {
            auto &caption = *pending->captions[i];
            if (!caption.active()) continue;
            if (!_buttons->contains(_fields[i]->button)) { caption.cancel(); continue; }
            caption.update(now, enabled);
            if (pending->writes[i]) {
                prepared[i] = prepare(_fields[i]->button, _fields[i]->style, caption.text());
                captions[i] = prepared[i]->value.text();
            }
        }
        if (_composition) for (std::size_t i = 0; i < prepared.size(); ++i)
            if (prepared[i] && prepared[i]->button == _composition->button) { cancelComposition(); break; }
        for (std::size_t i = 0; i < prepared.size(); ++i) if (prepared[i]) {
            prepared[i]->button->caption.swap(captions[i]);
            _fields[i] = std::move(prepared[i]);
        }
    } catch (const std::exception &failure) {
        pending->cancelled = true; reject(failure.what());
    }
}

void LoginInput::cancelComposition() {
    if (_composition) { check(SDL_ClearComposition(_window)); _composition.reset(); }
}

void LoginInput::composition(const SDL_TextEditingEvent &event, const Field &field) {
    if (!event.text || !*event.text) { _composition.reset(); return; }
    _composition = Composition{field.button, {}};
    try {
        const TextBuffer preedit(_data, event.text);
        std::vector<std::size_t> scalars;
        for (std::size_t i = 0; i < preedit.text().size(); ++i)
            if ((static_cast<unsigned char>(preedit.text()[i]) & 0xc0) != 0x80) scalars.push_back(i);
        scalars.push_back(preedit.text().size());
        const auto start = event.start == -1 ? scalars.size() - 1 : static_cast<std::size_t>(event.start);
        const auto length = event.length == -1 ? 0 : static_cast<std::size_t>(event.length);
        if (start >= scalars.size() || length > scalars.size() - 1 - start)
            throw std::invalid_argument("IME selection exceeds the composition");
        const auto prefix = field.value.text().size();
        auto preview = prepare(field.button, field.style, field.value.text() + preedit.text(), true);
        const auto &offsets = preview->value.byteOffsets();
        const bool hidden = masked(field.style);
        const auto snap = [&](std::size_t offset, bool end) {
            auto it = end ? std::lower_bound(offsets.begin(), offsets.end(), offset)
                          : std::prev(std::upper_bound(offsets.begin(), offsets.end(), offset));
            return hidden ? static_cast<std::size_t>(it - offsets.begin()) : *it;
        };
        _composition->first = snap(prefix, false);
        _composition->cursor = snap(prefix + scalars[start], false);
        _composition->last = snap(prefix + scalars[start + length], length != 0);
        _composition->preview = std::move(preview);
        _error.clear();
    } catch (const std::exception &error) { reject(error.what()); }
}

int LoginInput::originX(const Field &field) const {
    const auto &box = *field.shaped; const auto &line = box.lines.front();
    return line.rightToLeft ? box.bounds.x + box.bounds.w - line.right : box.bounds.x - line.left;
}
int LoginInput::baseline(const Field &field) const {
    const auto &b = field.button->bounds; const auto &box = *field.shaped;
    return b.y + (b.h - box.above - box.below) / 2 + box.above;
}
int LoginInput::caretX(const Field &field, std::size_t offset) const {
    const auto &b = field.button->bounds;
    if (field.legacy) {
        if (!masked(field.style) && field.lines.size() > 2) return b.x + b.w - 1;
        const auto &line = field.lines.front();
        return b.x + 10 + static_cast<int>(std::ceil(_fonts->get(FontRole::Small).layoutLegacy(line).advance));
    }
    const auto spans = clusters(*field.shaped);
    const int origin = originX(field);
    // Prefer the following cluster's leading edge at a bidi boundary. Interior
    // positions snap to a shaped cluster edge, including unsplittable ligatures.
    for (const auto &span : spans) if (span.first == offset)
        return origin + (span.rtl ? span.right : span.left);
    for (const auto &span : spans) if (span.first < offset && offset <= span.last)
        return origin + (span.rtl ? span.left : span.right);
    // An invisible bidi-control run may have no glyphs. Keep the preceding
    // logical cluster's trailing edge rather than jumping to the line origin.
    const Cluster *previous = nullptr;
    for (const auto &span : spans)
        if (span.last <= offset && (!previous || span.last > previous->last)) previous = &span;
    if (previous) return origin + (previous->rtl ? previous->left : previous->right);
    return origin;
}

void LoginInput::decorate(const Field &field, const Composition &composition) {
    const auto &b = field.button->bounds;
    const auto &box = *field.shaped;
    const int origin = originX(field), y = std::min(b.y + b.h - 2, baseline(field) + box.below);
    const auto color = colors(field.style).text;
    check(SDL_SetRenderDrawColor(_renderer, color.r, color.g, color.b, 255));
    for (const auto &span : clusters(box)) {
        if (span.last <= composition.first) continue;
        const float left = static_cast<float>(origin + span.left), right = static_cast<float>(origin + span.right);
        check(SDL_RenderLine(_renderer, left, static_cast<float>(y), right, static_cast<float>(y)));
        if (composition.last > composition.cursor && span.first < composition.last && span.last > composition.cursor)
            check(SDL_RenderLine(_renderer, left, static_cast<float>(y - 1), right, static_cast<float>(y - 1)));
    }
    const float x = static_cast<float>(std::clamp(caretX(field, composition.cursor), b.x, b.x + b.w - 1));
    check(SDL_RenderLine(_renderer, x, static_cast<float>(b.y + 2), x, static_cast<float>(b.y + b.h - 2)));
}

bool LoginInput::animating() const {
    if (const auto pending = _captions.lock(); pending && !pending->cancelled
        && (pending->captions[0]->active() || pending->captions[1]->active())) return true;
    const auto field = _windowFocused ? focused() : nullptr;
    return !_composition && field && !masked(field->style)
        && _buttons->state(field->button) != ButtonState::Pressed;
}

void LoginInput::synchronize() {
    const auto field = _windowFocused ? focused() : nullptr;
    const std::optional<std::string> desired = field ? std::optional<std::string>(field->button->id()) : std::nullopt;
    if (_composition && (!field || field->button != _composition->button)) cancelComposition();
    if (_active != desired) {
        if (_active) { check(SDL_StopTextInput(_window)); _active.reset(); }
        if (desired) {
            struct Properties {
                Properties() = default;
                Properties(const Properties &) = delete;
                Properties &operator=(const Properties &) = delete;
                SDL_PropertiesID id = SDL_CreateProperties();
                ~Properties() { SDL_DestroyProperties(id); }
            } properties;
            check(properties.id != 0);
            check(SDL_SetNumberProperty(properties.id, SDL_PROP_TEXTINPUT_TYPE_NUMBER,
                masked(field->style) ? SDL_TEXTINPUT_TYPE_TEXT_PASSWORD_HIDDEN : SDL_TEXTINPUT_TYPE_TEXT_USERNAME));
            check(SDL_SetNumberProperty(properties.id, SDL_PROP_TEXTINPUT_CAPITALIZATION_NUMBER, SDL_CAPITALIZE_NONE));
            check(SDL_SetBooleanProperty(properties.id, SDL_PROP_TEXTINPUT_AUTOCORRECT_BOOLEAN, false));
            check(SDL_SetBooleanProperty(properties.id, SDL_PROP_TEXTINPUT_MULTILINE_BOOLEAN, false));
            check(SDL_StartTextInputWithProperties(_window, properties.id));
            _active = desired;
        }
    }
    if (field) {
        const auto &b = field->button->bounds;
        float left, top, right, bottom;
        check(SDL_RenderCoordinatesToWindow(_renderer, static_cast<float>(b.x), static_cast<float>(b.y), &left, &top));
        check(SDL_RenderCoordinatesToWindow(_renderer, static_cast<float>(b.x + b.w), static_cast<float>(b.y + b.h), &right, &bottom));
        const SDL_Rect area{static_cast<int>(std::floor(left)), static_cast<int>(std::floor(top)),
            static_cast<int>(std::ceil(right) - std::floor(left)), static_cast<int>(std::ceil(bottom) - std::floor(top))};
        const auto &shown = _composition && _composition->preview ? *_composition->preview : *field;
        const auto offset = _composition && _composition->preview ? _composition->cursor : (shown.shaped ? shown.shaped->text.size() : shown.value.text().size());
        const int logical = std::clamp(caretX(shown, offset), b.x, b.x + b.w - 1);
        float cursorX, cursorY;
        check(SDL_RenderCoordinatesToWindow(_renderer, static_cast<float>(logical), static_cast<float>(b.y), &cursorX, &cursorY));
        check(SDL_SetTextInputArea(_window, &area, static_cast<int>(std::floor(cursorX)) - area.x));
    }
}

bool LoginInput::event(const SDL_Event &event) {
    const auto window = SDL_GetWindowID(_window);
    if (event.type == SDL_EVENT_TEXT_EDITING && event.edit.windowID == window && _windowFocused) {
        if (const auto field = focused()) { composition(event.edit, *field); synchronize(); return true; }
        return false;
    }
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == window && _windowFocused) {
        if (_composition) {
            if (event.key.key == SDLK_ESCAPE) { cancelComposition(); synchronize(); return true; }
            if (event.key.key != SDLK_TAB) return true; // IME owns editing and confirmation until commit/cancel.
            cancelComposition();
        }
        if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) {
            _buttons->activate(_submit);
            return true; // Activation may destroy this session; do not synchronize after calling out.
        }
        if (event.key.key == SDLK_TAB) { _buttons->highlightNextEditable(); synchronize(); return true; }
        if (event.key.key == SDLK_BACKSPACE || event.key.key == SDLK_ESCAPE) {
            if (const auto field = focused()) {
                auto value = field->value;
                value.setCaret(value.graphemes());
                if (event.key.key == SDLK_BACKSPACE) value.erasePrevious();
                else value.replace(0, value.graphemes(), {});
                edit(field->button->id(), std::move(value)); synchronize(); return true;
            }
        }
        return false;
    }
    if (event.type == SDL_EVENT_TEXT_INPUT && event.text.windowID == window && _windowFocused) {
        if (const auto field = focused()) {
            _composition.reset(); // SDL sends the committed replacement after preedit.
            if (event.text.text) {
                try {
                    auto value = field->value;
                    value.setCaret(value.graphemes()); value.insert(event.text.text);
                    edit(field->button->id(), std::move(value));
                } catch (const std::exception &error) { reject(error.what()); }
            }
            synchronize(); return true;
        }
        return false;
    }
    if (event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST && event.window.windowID == window) {
        if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) _windowFocused = false;
        else if (event.type == SDL_EVENT_WINDOW_FOCUS_GAINED) _windowFocused = true;
    }
    const auto alive = _alive;
    const bool handled = _buttons->event(*_renderer, event);
    if (*alive) synchronize();
    return handled;
}

LoginInput::Colors LoginInput::colors(InputFieldStyle style) const {
    switch (style) {
    case InputFieldStyle::LoginName:
    case InputFieldStyle::LoginCode: return {_background,_foreground,_foreground,_reference?1:0};
    case InputFieldStyle::Text: return {_pageBackground,_foreground,_textBorder,0};
    case InputFieldStyle::Password: return {_pageBackground,{255,255,255},{255,255,255},0};
    }
    throw std::invalid_argument("Unknown input field style");
}

void LoginInput::draw(std::int64_t now) {
    synchronize();
    const bool enabled = SDL_RenderClipEnabled(_renderer); SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Clip {
        SDL_Renderer *renderer; SDL_Rect previous; bool enabled;
        ~Clip() { SDL_SetRenderClipRect(renderer, enabled ? &previous : nullptr); }
    } restore{_renderer, previous, enabled};
    for (const auto &stored : _fields) {
        if (!_buttons->contains(stored->button)) continue;
        const auto *field = _composition && _composition->button == stored->button && _composition->preview
            ? _composition->preview.get() : stored.get();
        const bool cursor = !_composition && _windowFocused && focused() == stored.get()
            && !masked(field->style) && _buttons->state(field->button) != ButtonState::Pressed
            && _buttons->cursorVisible(now);
        const auto &b = field->button->bounds;
        const auto palette = colors(field->style);
        auto clip = b;
        if (enabled && !SDL_GetRectIntersection(&clip, &previous, &clip)) clip = {0, 0, 0, 0};
        check(SDL_SetRenderClipRect(_renderer, &clip));
        check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
        check(SDL_SetRenderDrawColor(_renderer, palette.background.r, palette.background.g, palette.background.b, 255));
        const SDL_FRect fill{static_cast<float>(b.x), static_cast<float>(b.y), static_cast<float>(b.w - palette.rightInset), static_cast<float>(b.h)};
        check(SDL_RenderFillRect(_renderer, &fill));
        if (_buttons->state(field->button) != ButtonState::Normal) {
            check(SDL_SetRenderDrawColor(_renderer, palette.border.r, palette.border.g, palette.border.b, 255));
            const SDL_FRect border{fill.x, fill.y, static_cast<float>(b.w), fill.h}; check(SDL_RenderRect(_renderer, &border));
        }
        if (field->legacy) {
            int baseline = b.y + 10;
            for (const auto &line : cursor ? field->cursorLines : field->lines) { _text.drawLegacy(line, b.x + 10, baseline, palette.text); baseline += 15; }
        } else {
            const auto &box = *field->shaped; const auto &line = box.lines.front();
            _text.drawShaped(line.shaped.runs, originX(*field), baseline(*field), palette.text);
            if (cursor) {
                const int x = std::clamp(caretX(*field, field->value.text().size()), b.x, b.x + b.w - 1);
                check(SDL_SetRenderDrawColor(_renderer, palette.text.r, palette.text.g, palette.text.b, 255));
                check(SDL_RenderLine(_renderer, static_cast<float>(x), static_cast<float>(b.y + 2),
                    static_cast<float>(x), static_cast<float>(b.y + b.h - 2)));
            }
        }
        if (_composition && _composition->preview.get() == field) decorate(*field, *_composition);
    }
}

} // namespace HackerElite
