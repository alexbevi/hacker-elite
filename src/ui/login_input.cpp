// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_input.h"
#include "ui/restore_clip.h"
#include "debug/log.h"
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
    : _window(&window), _textInput(window), _renderer(&renderer), _data(data), _fonts(&fonts), _buttons(&buttons),
      _messages(&messages),
      _rejectionTitle(catalogs.lookup(locale, "hacker-elite:ui.input.rejected.title")),
      _rejectionBody(catalogs.lookup(locale, "hacker-elite:ui.input.rejected.body")),
      _locale(std::move(locale)), _reference(referenceEnglish), _background(theme.color("PasswordBoxBackground").rgb()),
      _foreground(theme.color("DefaultText").rgb()), _pageBackground(theme.color("Background").rgb()),
      _textBorder(theme.color("TextBorder").rgb()), _text(renderer, fonts.cascade(FontRole::Small)), _submit(std::move(configuration.submit)),
      _returnAction(configuration.returnAction) {
    if (configuration.fields.empty() || (_returnAction == InputReturnAction::Submit && _submit.empty()) ||
        (_returnAction != InputReturnAction::Submit && _returnAction != InputReturnAction::Newline))
        throw std::invalid_argument("Input requires fields and an explicit Return action");
    std::set<std::string> ids;
    for (const auto &binding : configuration.fields) {
        if (binding.id.empty() || !ids.insert(binding.id).second) throw std::invalid_argument("Input field IDs must be nonempty and unique");
        const auto button = buttons.get(binding.id);
        if (!button) throw std::invalid_argument("Input requires registered field controls");
        const auto &role = binding.role.empty() ? binding.id : binding.role;
        if (!_roleControls.emplace(role, button).second) throw std::invalid_argument("Input roles must be unique");
        _fields.push_back(prepare(button, binding.style, button->caption));
    }
    _submitControl = buttons.get(_submit);
    _textInput.trackCaret(buttons, [this] { return caretField() != nullptr; });
}
LoginInput::~LoginInput() {
    *_alive = false;
    if (const auto captions = _captions.lock()) captions->cancelled = true;
    for (const auto &captions : _committedCaptions)
        if (captions) captions->cancelled = true;
    _textInput.stop();
}

std::unique_ptr<LoginInput::Field> LoginInput::prepare(const std::shared_ptr<Button> &button, InputFieldStyle style, std::string text, bool composition) const {
    (void)colors(style);
    // Both legacy metrics and one shaped run already have this rendering byte ceiling.
    if (text.size() > 65536) throw std::runtime_error("Input exceeds the 65536-byte rendering limit");
    TextBuffer value(_data, std::move(text));
    const bool multiline = this->multiline(style);
    const bool hidden = masked(style);
    const bool lineBreaks = multiline || (_returnAction == InputReturnAction::Newline && hidden);
    if (std::any_of(value.text().begin(), value.text().end(), [lineBreaks](unsigned char c) {
            return (c < 32 && !(lineBreaks && (c == '\n' || c == '\r'))) || c == 127 || c == '`';
        }) || (!lineBreaks && splitTextLines(value.text()).size() != 1))
        throw std::runtime_error("Input contains a reserved or control character");
    const std::string display = hidden ? std::string(value.graphemes(), '*') : value.text();
    const bool legacy = !composition && _reference && !(multiline && display.find('\r') != std::string::npos) && std::all_of(display.begin(), display.end(), [](unsigned char c) { return c < 128; });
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
        auto shaped = multiline
            ? prepareTextBox(_data, display, _locale, button->id(), *_fonts, bounds, FontRole::Small, TextAlignment::Start)
            : prepareTextLine(_data, display, _locale, button->id(), *_fonts, bounds, FontRole::Small);
        if (shaped.above + shaped.below > bounds.h) throw std::runtime_error("Input glyphs exceed the field height");
        result->shaped = std::move(shaped);
    }
    return result;
}

bool LoginInput::multiline(InputFieldStyle style) const {
    return style == InputFieldStyle::TextArea || (_returnAction == InputReturnAction::Newline && !masked(style));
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

struct LoginInput::Publication final : InputFieldPublication {
    struct Edit {
        std::size_t index;
        std::unique_ptr<Field> field;
        std::string caption;
    };
    LoginInput *owner;
    std::weak_ptr<bool> alive;
    std::vector<Edit> edits;
    std::vector<std::pair<std::size_t, std::shared_ptr<Button>>> watched;
    std::shared_ptr<FieldCaptions::State> animation;
    bool consumed = false;
    bool current() const noexcept override {
        const auto live = alive.lock();
        if (!live || !*live || consumed) return false;
        if (!std::ranges::all_of(watched, [&](const auto &watch) {
                return owner->_buttons->contains(watch.second) && owner->_fields[watch.first]->button == watch.second;
            }))
            return false;
        return std::ranges::all_of(edits, [&](const auto &edit) {
            return owner->_buttons->contains(edit.field->button) &&
                   owner->_fields[edit.index]->button == edit.field->button;
        });
    }
    void publish() noexcept override {
        if (!current()) return;
        if (edits.empty() && !animation) {
            consumed = true;
            return;
        }
        const auto affects = [&](std::size_t index) {
            return (animation && index < animation->writes.size() && animation->writes[index]) ||
                   std::ranges::any_of(edits, [&](const auto &edit) { return edit.index == index; });
        };
        if (owner->_composition) {
            const auto field = std::ranges::find_if(
                owner->_fields, [&](const auto &field) { return field->button == owner->_composition->button; });
            if (field != owner->_fields.end() && affects(static_cast<std::size_t>(field - owner->_fields.begin()))) {
                // The committed field wins even if the platform already lost
                // its preedit. Unrelated fields retain their composition.
                if (owner->_textInput.owns()) (void)SDL_ClearComposition(owner->_window);
                owner->_composition.reset();
            }
        }
        const auto cancelAffected = [&](const std::shared_ptr<FieldCaptions::State> &old) {
            if (!old) return;
            for (std::size_t i = 0; i < old->writes.size(); ++i)
                if (affects(i)) {
                    old->writes[i] = false;
                    old->captions[i]->cancel();
                }
        };
        cancelAffected(owner->_captions.lock());
        for (const auto &old : owner->_committedCaptions)
            cancelAffected(old);
        if (animation) {
            for (std::size_t i = 0; i < animation->writes.size(); ++i)
                if (animation->writes[i]) owner->_committedCaptions[i] = animation;
            animation.reset();
        }
        for (auto &edit : edits) {
            edit.field->button->caption.swap(edit.caption);
            owner->_fields[edit.index] = std::move(edit.field);
        }
        owner->_error.clear();
        consumed = true;
    }
};
std::unique_ptr<InputFieldPublication> LoginInput::prepareReplacements(std::span<const InputFieldReplacement> values,
                                                                       std::optional<InputFieldReveal> reveal) {
    const RestoreClip restore(_renderer);
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    auto result = std::make_unique<Publication>();
    result->owner = this;
    result->alive = _alive;
    result->edits.reserve(values.size());
    for (const auto &value : values) {
        const auto found =
            std::ranges::find_if(_fields, [&](const auto &field) { return field->button->id() == value.id; });
        if (found == _fields.end() || !_buttons->contains((*found)->button))
            throw std::runtime_error("Prepared input field is not registered");
        const auto index = static_cast<std::size_t>(found - _fields.begin());
        if (std::ranges::any_of(result->edits, [&](const auto &edit) { return edit.index == index; }))
            throw std::invalid_argument("Duplicate prepared input field");
        auto field = prepare((*found)->button, (*found)->style, value.value);
        if (field->legacy) {
            for (const auto &line : field->lines)
                _text.drawLegacy(line, 64, 64, {255, 255, 255}, 0);
        } else {
            for (const auto &line : field->shaped->lines)
                _text.drawShaped(line.shaped.runs, 64, 64, {255, 255, 255}, 0);
        }
        auto caption = field->value.text();
        result->edits.push_back({index, std::move(field), std::move(caption)});
    }
    if (reveal) {
        if (_fields.size() > 2 || reveal->value.size() > 127 || reveal->duration > INT32_MAX)
            throw std::invalid_argument("Prepared reveal requires one or two fields and a bounded value/duration");
        result->animation = std::make_shared<FieldCaptions::State>();
        result->animation->start = reveal->now;
        bool found = false;
        for (std::size_t i = 0; i < _fields.size(); ++i) {
            const auto &field = *_fields[i];
            if (!_buttons->contains(field.button)) throw std::runtime_error("Prepared reveal field is not registered");
            result->watched.emplace_back(i, field.button);
            auto &caption = result->animation->captions[i];
            caption = std::make_unique<CaptionReveal>(_data, field.value.text());
            const bool writes = field.button->id() == reveal->id;
            result->animation->writes[i] = writes;
            const std::string target = writes ? reveal->value : std::string{};
            if (writes) {
                found = true;
                const TextBuffer text(_data, target);
                for (const auto offset : text.byteOffsets()) {
                    const auto preview = prepare(field.button, field.style, target.substr(0, offset));
                    if (preview->legacy) {
                        for (const auto &line : preview->lines)
                            _text.drawLegacy(line, 64, 64, {255, 255, 255}, 0);
                    } else
                        for (const auto &line : preview->shaped->lines)
                            _text.drawShaped(line.shaped.runs, 64, 64, {255, 255, 255}, 0);
                }
            }
            caption->start(target, reveal->now, reveal->duration);
        }
        if (!found) throw std::invalid_argument("Prepared reveal field is not configured");
    }
    return result;
}

void LoginInput::reject(std::string diagnostic) {
    _error = std::move(diagnostic);
    _messages->showError(_rejectionTitle, _rejectionBody, static_cast<std::uint32_t>(SDL_GetTicks()));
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
    for (const auto &old : _committedCaptions)
        if (old) old->cancelled = true;
    _committedCaptions = {};
    _captions = std::move(pending);
    _error.clear();
    return result;
}

void LoginInput::updateCaptions(std::uint32_t now, bool enabled) {
    const auto advance = [&](const std::shared_ptr<FieldCaptions::State> &pending) {
        if (!pending || pending->cancelled) return;
        if (enabled && static_cast<std::int32_t>(now - pending->start) < 0) return;
        try {
            std::array<std::unique_ptr<Field>, 2> prepared;
            std::array<std::string, 2> captions;
            for (std::size_t i = 0; i < _fields.size(); ++i) {
                auto &caption = *pending->captions[i];
                if (!caption.active()) continue;
                if (!_buttons->contains(_fields[i]->button)) {
                    caption.cancel();
                    continue;
                }
                caption.update(now, enabled);
                if (pending->writes[i]) {
                    prepared[i] = prepare(_fields[i]->button, _fields[i]->style, caption.text());
                    captions[i] = prepared[i]->value.text();
                }
            }
            if (_composition)
                for (std::size_t i = 0; i < prepared.size(); ++i)
                    if (prepared[i] && prepared[i]->button == _composition->button) {
                        cancelComposition();
                        break;
                    }
            for (std::size_t i = 0; i < prepared.size(); ++i)
                if (prepared[i]) {
                    prepared[i]->button->caption.swap(captions[i]);
                    _fields[i] = std::move(prepared[i]);
                }
        } catch (const std::exception &failure) {
            pending->cancelled = true;
            reject(failure.what());
        }
    };
    const auto external = _captions.lock();
    advance(external);
    for (std::size_t i = 0; i < _committedCaptions.size(); ++i)
        if (_committedCaptions[i] != external && (i == 0 || _committedCaptions[i] != _committedCaptions[0]))
            advance(_committedCaptions[i]);
}

std::optional<InputFieldReveal> LoginInput::committedReveal(std::string_view id) const {
    for (std::size_t i = 0; i < _fields.size() && i < _committedCaptions.size(); ++i) {
        const auto &field = _fields[i];
        if (field->button->id() != id) continue;
        const auto &pending = _committedCaptions[i];
        if (!pending || pending->cancelled || !pending->writes[i]) return {};
        const auto &caption = *pending->captions[i];
        if (!caption.active()) return {};
        return InputFieldReveal{field->button->id(), std::string(caption.target()), caption.duration(), pending->start};
    }
    return {};
}

void LoginInput::cancelComposition() {
    if (_composition) {
        HE_DEBUG(2, Debug::Component::Input, "Composition cancelled field=%s", _composition->button->id().c_str());
        _textInput.clearComposition();
        _composition.reset();
    }
}

void LoginInput::composition(const SDL_TextEditingEvent &event, const Field &field) {
    if (!event.text || !*event.text) {
        if (_composition) HE_DEBUG(2, Debug::Component::Input, "Composition ended field=%s", field.button->id().c_str());
        _composition.reset();
        return;
    }
    if (!_composition) HE_DEBUG(2, Debug::Component::Input, "Composition started field=%s", field.button->id().c_str());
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
    } catch (const std::exception &error) {
        reject(error.what());
    }
}

int LoginInput::originX(const Field &field) const {
    const auto &box = *field.shaped; const auto &line = box.lines[caretLine(field, field.value.text().size())];
    return line.rightToLeft ? box.bounds.x + box.bounds.w - line.right : box.bounds.x - line.left;
}
int LoginInput::baseline(const Field &field) const {
    const auto &b = field.button->bounds; const auto &box = *field.shaped;
    if (multiline(field.style))
        return b.y + box.above + int(caretLine(field, field.value.text().size())) * box.lineHeight;
    return b.y + (b.h - box.above - box.below) / 2 + box.above;
}
std::size_t LoginInput::caretLine(const Field &field, std::size_t offset) const {
    if (!multiline(field.style)) return 0;
    const auto &lines = field.shaped->lines;
    for (std::size_t i = 1; i < lines.size(); ++i)
        if (offset < lines[i].shaped.first) return i - 1;
    return lines.size() - 1;
}
int LoginInput::caretX(const Field &field, std::size_t offset) const {
    const auto &b = field.button->bounds;
    if (field.legacy) {
        if (!multiline(field.style) && !masked(field.style) && field.lines.size() > 2) return b.x + b.w - 1;
        const auto &line = multiline(field.style) ? field.lines[field.lines.size() > 1 ? field.lines.size() - 2 : 0] : field.lines.front();
        return b.x + 10 + static_cast<int>(std::ceil(_fonts->get(FontRole::Small).layoutLegacy(line).advance));
    }
    const auto &box = *field.shaped;
    const auto &line = box.lines[caretLine(field, offset)];
    const auto spans = textClusters(line);
    const int origin = line.rightToLeft ? box.bounds.x + box.bounds.w - line.right : box.bounds.x - line.left;
    // Prefer the following cluster's leading edge at a bidi boundary. Interior
    // positions snap to a shaped cluster edge, including unsplittable ligatures.
    for (const auto &span : spans) if (span.first == offset)
        return origin + (span.rtl ? span.right : span.left);
    for (const auto &span : spans) if (span.first < offset && offset <= span.last)
        return origin + (span.rtl ? span.left : span.right);
    // An invisible bidi-control run may have no glyphs. Keep the preceding
    // logical cluster's trailing edge rather than jumping to the line origin.
    const TextCluster *previous = nullptr;
    for (const auto &span : spans)
        if (span.last <= offset && (!previous || span.last > previous->last)) previous = &span;
    if (previous) return origin + (previous->rtl ? previous->left : previous->right);
    return origin;
}

void LoginInput::decorate(const Field &field, const Composition &composition) {
    const auto &b = field.button->bounds;
    const auto &box = *field.shaped;
    const auto color = colors(field.style).text;
    check(SDL_SetRenderDrawColor(_renderer, color.r, color.g, color.b, 255));
    for (std::size_t i = 0; i < box.lines.size(); ++i) {
        const auto &line = box.lines[i];
        const int origin = line.rightToLeft ? box.bounds.x + box.bounds.w - line.right : box.bounds.x - line.left;
        const int y = multiline(field.style) ? b.y + box.above + int(i) * box.lineHeight + box.below
                                                              : std::min(b.y + b.h - 2, baseline(field) + box.below);
        for (const auto &span : textClusters(line)) {
            if (span.last <= composition.first) continue;
            const float left = float(origin + span.left), right = float(origin + span.right);
            check(SDL_RenderLine(_renderer, left, float(y), right, float(y)));
            if (composition.last > composition.cursor && span.first < composition.last && span.last > composition.cursor)
                check(SDL_RenderLine(_renderer, left, float(y - 1), right, float(y - 1)));
        }
    }
    const float x = float(std::clamp(caretX(field, composition.cursor), b.x, b.x + b.w - 1));
    const auto y = multiline(field.style) ? b.y + box.above + int(caretLine(field, composition.cursor)) * box.lineHeight : baseline(field);
    check(SDL_RenderLine(_renderer, x, float(multiline(field.style) ? y - box.above : b.y + 2),
                        x, float(multiline(field.style) ? y + box.below : b.y + b.h - 2)));
}

bool LoginInput::animating() const {
    if (const auto pending = _captions.lock();
        pending && !pending->cancelled && (pending->captions[0]->active() || pending->captions[1]->active()))
        return true;
    for (const auto &pending : _committedCaptions)
        if (pending && !pending->cancelled)
            for (std::size_t i = 0; i < pending->writes.size(); ++i)
                if (pending->writes[i] && pending->captions[i]->active()) return true;
    return !_buttons->caretPhase() && caretField();
}

const LoginInput::Field *LoginInput::caretField() const {
    const auto *field = _windowFocused ? focused() : nullptr;
    if (!field || _composition || _messages->visible() || masked(field->style) ||
        _buttons->state(field->button) == ButtonState::Pressed)
        return nullptr;
    return field;
}

std::optional<std::string> LoginInput::focusedRole() const {
    const auto control = _buttons->highlighted();
    if (!control) return {};
    const auto match = std::ranges::find_if(_roleControls, [&](const auto &entry) { return entry.second == control; });
    if (match == _roleControls.end()) return {};
    return match->first;
}

std::shared_ptr<Button> LoginInput::fieldForRole(std::string_view role) const {
    const auto match = _roleControls.find(role);
    if (match == _roleControls.end() || !_buttons->contains(match->second)) return {};
    return match->second;
}

void LoginInput::handoffFocus(LoginInput &previous) {
    _windowFocused = previous._windowFocused;
    try {
        synchronize();
    } catch (...) {
        _textInput.stop();
        previous.synchronize();
        throw;
    }
}

void LoginInput::synchronize() {
    const auto field = _windowFocused ? focused() : nullptr;
    const auto desired = field ? field->button : nullptr;
    if (_composition && (!field || field->button != _composition->button)) cancelComposition();
    const auto active = _active.lock();
    if (active != desired || bool(desired) != _textInput.owns()) {
        if (active || _textInput.owns()) {
            _textInput.stop();
            _active.reset();
            HE_DEBUG(2, Debug::Component::Input, "Editable focus released");
        }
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
                masked(field->style) ? SDL_TEXTINPUT_TYPE_TEXT_PASSWORD_HIDDEN :
                multiline(field->style) ? SDL_TEXTINPUT_TYPE_TEXT : SDL_TEXTINPUT_TYPE_TEXT_USERNAME));
            check(SDL_SetNumberProperty(properties.id, SDL_PROP_TEXTINPUT_CAPITALIZATION_NUMBER, SDL_CAPITALIZE_NONE));
            check(SDL_SetBooleanProperty(properties.id, SDL_PROP_TEXTINPUT_AUTOCORRECT_BOOLEAN, false));
            check(SDL_SetBooleanProperty(properties.id, SDL_PROP_TEXTINPUT_MULTILINE_BOOLEAN, multiline(field->style)));
            _textInput.start(properties.id);
            _active = desired;
            HE_DEBUG(2, Debug::Component::Input, "Editable focus acquired field=%s", desired->id().c_str());
        }
    }
    if (field) {
        const auto &b = field->button->bounds;
        float left, top, right, bottom;
        check(SDL_RenderCoordinatesToWindow(_renderer, static_cast<float>(b.x), static_cast<float>(b.y), &left, &top));
        check(SDL_RenderCoordinatesToWindow(_renderer, static_cast<float>(b.x + b.w), static_cast<float>(b.y + b.h), &right, &bottom));
        SDL_Rect area{static_cast<int>(std::floor(left)), static_cast<int>(std::floor(top)),
            static_cast<int>(std::ceil(right) - std::floor(left)), static_cast<int>(std::ceil(bottom) - std::floor(top))};
        const auto &shown = _composition && _composition->preview ? *_composition->preview : *field;
        const auto offset = _composition && _composition->preview ? _composition->cursor : (shown.shaped ? shown.shaped->text.size() : shown.value.text().size());
        const int logical = std::clamp(caretX(shown, offset), b.x, b.x + b.w - 1);
        float cursorX, cursorY;
        const auto logicalY=multiline(field->style)
            ? std::clamp(shown.legacy ? b.y + int(shown.lines.size() > 1 ? shown.lines.size() - 2 : 0) * 15
                : b.y + int(caretLine(shown, offset)) * shown.shaped->lineHeight, b.y, b.y + b.h - 1) : b.y;
        check(SDL_RenderCoordinatesToWindow(_renderer, float(logical), float(logicalY), &cursorX, &cursorY));
        if (multiline(field->style)) {
            float endX,endY;
            const auto height=shown.legacy ? 15 : shown.shaped->lineHeight;
            check(SDL_RenderCoordinatesToWindow(_renderer,float(logical),float(std::min(b.y+b.h,logicalY+height)),&endX,&endY));
            area.y=int(std::floor(cursorY)); area.h=std::max(1,int(std::ceil(endY))-area.y);
        }
        check(SDL_SetTextInputArea(_window, &area, static_cast<int>(std::floor(cursorX)) - area.x));
    }
}

bool LoginInput::event(const SDL_Event &event,
                       const std::function<std::optional<bool>(const SDL_KeyboardEvent &)> &onKey) {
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
        if (onKey) {
            if (const auto handled = onKey(event.key)) return *handled;
        }
        if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) {
            if (const auto field = focused(); field &&
                (multiline(field->style) || _returnAction == InputReturnAction::Newline)) {
                auto value = field->value;
                value.setCaret(value.graphemes()); value.insert("\n");
                edit(field->button->id(), std::move(value)); synchronize();
                return true;
            }
            if (_returnAction == InputReturnAction::Newline) return false;
            const auto submit = _submitControl.lock();
            _buttons->activate(_buttons->contains(submit) ? submit->id() : _submit);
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
            if (_composition) HE_DEBUG(2, Debug::Component::Input, "Composition committed field=%s", field->button->id().c_str());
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
    case InputFieldStyle::TextArea:
    case InputFieldStyle::BoxedText:
    case InputFieldStyle::OverlayText:
    case InputFieldStyle::Text: return {_pageBackground,_foreground,_textBorder,0};
    case InputFieldStyle::Password: return {_pageBackground,{255,255,255},{255,255,255},0};
    }
    throw std::invalid_argument("Unknown input field style");
}

void LoginInput::draw(std::int64_t now) {
    synchronize();
    const RestoreClip restore(_renderer);
    const auto *caret = caretField();
    for (const auto &stored : _fields) {
        if (!_buttons->contains(stored->button)) continue;
        const auto *field = _composition && _composition->button == stored->button && _composition->preview
            ? _composition->preview.get() : stored.get();
        const bool cursor = caret == stored.get() && _buttons->cursorVisible(now);
        const auto &b = field->button->bounds;
        const auto palette = colors(field->style);
        auto clip = b;
        if (!restore.intersect(clip))
            clip = {0, 0, 0, 0};
        check(SDL_SetRenderClipRect(_renderer, &clip));
        check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
        check(SDL_SetRenderDrawColor(_renderer, palette.background.r, palette.background.g, palette.background.b, 255));
        const SDL_FRect fill{static_cast<float>(b.x), static_cast<float>(b.y), static_cast<float>(b.w - palette.rightInset), static_cast<float>(b.h)};
        if (field->style != InputFieldStyle::OverlayText) check(SDL_RenderFillRect(_renderer, &fill));
        if (field->style == InputFieldStyle::TextArea || field->style == InputFieldStyle::BoxedText || _buttons->state(field->button) != ButtonState::Normal) {
            check(SDL_SetRenderDrawColor(_renderer, palette.border.r, palette.border.g, palette.border.b, 255));
            const SDL_FRect border{fill.x, fill.y, static_cast<float>(b.w), fill.h}; check(SDL_RenderRect(_renderer, &border));
        }
        if (field->legacy) {
            int baseline = b.y + 10;
            for (const auto &line : cursor ? field->cursorLines : field->lines) { _text.drawLegacy(line, b.x + 10, baseline, palette.text); baseline += 15; }
        } else {
            const auto &box = *field->shaped;
            if (multiline(field->style)) {
                for (std::size_t i = 0; i < box.lines.size(); ++i) {
                    const auto &line = box.lines[i];
                    const auto x = line.rightToLeft ? box.bounds.x + box.bounds.w - line.right : box.bounds.x - line.left;
                    _text.drawShaped(line.shaped.runs, x, b.y + box.above + int(i) * box.lineHeight, palette.text);
                }
            } else _text.drawShaped(box.lines.front().shaped.runs, originX(*field), baseline(*field), palette.text);
            if (cursor) {
                const int x = std::clamp(caretX(*field, field->value.text().size()), b.x, b.x + b.w - 1);
                check(SDL_SetRenderDrawColor(_renderer, palette.text.r, palette.text.g, palette.text.b, 255));
                const auto y = baseline(*field);
                check(SDL_RenderLine(_renderer, static_cast<float>(x),
                    static_cast<float>(multiline(field->style) ? y - box.above : b.y + 2),
                    static_cast<float>(x), static_cast<float>(multiline(field->style) ? y + box.below : b.y + b.h - 2)));
            }
        }
        if (_composition && _composition->preview.get() == field) decorate(*field, *_composition);
    }
}

} // namespace HackerElite
