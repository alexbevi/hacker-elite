// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/message_box.h"
#include "debug/log.h"
#include "ui/legacy_text.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace HackerElite {
namespace {

struct DialogButton {
    std::string id;
    SDL_Rect bounds;
    std::string caption;
    std::optional<TextBox> shaped;
};

void check(bool value) {
    if (!value) throw std::runtime_error(std::string("Message box: ") + SDL_GetError());
}
bool reference(const CatalogSelection &text) {
    return text.provider == "org.hackerelite.base" && text.message.locale == "en"
        && std::all_of(text.message.text.begin(), text.message.text.end(), [](unsigned char c) { return c < 128; });
}


TextBox localized(const IcuData &data, const FontSet &fonts, const CatalogSelection &selected,
                  SDL_Rect bounds, bool body) {
    auto box = prepareTextBox(data, selected.message.text, selected.message.locale, "messagebox", fonts,
                              bounds, FontRole::Small, body ? TextAlignment::Start : TextAlignment::Center);
    if (!textFits(box)) throw std::runtime_error("Message-box text/ink does not fit its region");
    if (body) box.baseline = bounds.y + box.above;
    return box;
}

} // namespace

struct MessageBox::State {
    State(const IcuData &data, ButtonManager &dispatcher) : manager(&dispatcher), caption(data) {
        registrations.reserve(7); buttons.reserve(3);
    }
    ~State() { for (const auto &button : registrations) manager->remove(button); }
    State(const State &) = delete;
    State &operator=(const State &) = delete;
    ButtonManager *manager;
    std::vector<std::shared_ptr<Button>> registrations;
    SDL_Rect panel{}, bodyBounds{}, textBounds{};
    CatalogSelection body;
    CaptionReveal caption;
    std::optional<TextBox> shapedBody;
    int bodyBaseline = 0, lineHeight = 0;
    std::vector<DialogButton> buttons;
    std::optional<DialogButton> errorReference;
    bool legacy = false;
};

MessageBox::MessageBox(const IcuData &data, ButtonManager &buttons, const FontSet &fonts, const CatalogSet &catalogs,
                       std::string_view locale, int width, int height, bool forceLocalized)
    : _buttons(&buttons), _data(data), _fonts(&fonts), _width(width), _height(height), _forceLocalized(forceLocalized || locale != "en") {
    if (width < 300 || height < 210)
        throw std::invalid_argument("Message-box screen must fit a 300x140 panel at height/3");
    constexpr std::string_view ids[]{"ui.messagebox.close", "ui.messagebox.close-tooltip", "ui.messagebox.yes", "ui.messagebox.no"};
    for (std::size_t i = 0; i < _labels.size(); ++i)
        _labels[i] = catalogs.lookup(locale, std::string("org.hackerelite.base:") + std::string(ids[i]));
}
MessageBox::~MessageBox() = default;

bool MessageBox::show(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now, Callback callback) {
    return open(title, body, now, Kind::Information, std::move(callback), {});
}
bool MessageBox::showError(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now, Callback callback) {
    return open(title, body, now, Kind::Error, std::move(callback), {});
}
bool MessageBox::showDiagnostic(const CatalogSelection &title, const CatalogSelection &body, std::string_view errorReference,
                                std::uint32_t now) {
    return open(title, body, now, Kind::Error, {}, {}, errorReference);
}
bool MessageBox::showYesNo(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now, Callback yes, Callback no) {
    return open(title, body, now, Kind::Question, std::move(yes), std::move(no));
}
bool MessageBox::showChoices(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now,
                             std::vector<Choice> choices) {
    if (choices.empty() || choices.size() > 4)
        throw std::invalid_argument("Message box needs one to four choices");
    return open(title, body, now, Kind::Choice, {}, {}, {}, std::move(choices));
}
bool MessageBox::open(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now,
                      Kind kind, Callback first, Callback second, std::string_view errorReference,
                      std::vector<Choice> choices) {
    if (_buttons->get("msgbox_background")) return false;
    close();
    for (const auto id : {"msgbox_box", "msgbox_title", "msgbox_text", "msgbox_close", "msgbox_yes", "msgbox_no"})
        if (_buttons->get(id)) throw std::runtime_error("Message-box control is already registered: " + std::string(id));
    const auto count = TextBuffer(_data, body.message.text).graphemes();
    if (count > static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max() / 50))
        throw std::invalid_argument("Message-box duration exceeds the caption clock range");
    const TextBuffer validTitle(_data, title.message.text);
    auto state = std::make_unique<State>(_data, *_buttons);
    state->body = body;
    state->legacy = !_forceLocalized && reference(title) && reference(body)
        && std::all_of(_labels.begin(), _labels.end(), reference)
        && std::ranges::all_of(choices, [](const auto &choice) { return reference(choice.label); });
    const bool yesNo = kind == Kind::Question;
    const int width = !choices.empty() ? std::min(_width, 360) : yesNo ? 300 : 200;
    const int center = _width / 2, top = _height / 3, left = center - width / 2;
    state->panel = {left, top, width, 140};
    state->bodyBounds = {left + 2, top + 20, width - 5, 80};
    state->textBounds = {left + 12, top + 22, width - 25, 76};
    if (!errorReference.empty()) {
        DialogButton footer{{}, {left + 2, top + 125, width - 5, 14}, std::string(errorReference), {}};
        if (state->legacy) _fonts->get(FontRole::Small).layoutLegacy(footer.caption);
        else {
            auto selected = title;
            selected.message.text = footer.caption;
            footer.shaped = localized(_data, *_fonts, selected, footer.bounds, false);
        }
        state->errorReference = std::move(footer);
    }
    const auto add = [&](std::string id, SDL_Rect bounds, const CatalogSelection &caption, std::string tooltip, Callback callback) {
        DialogButton button{std::move(id), bounds, caption.message.text, {}};
        auto registered = _buttons->add(button.id, bounds);
        state->registrations.push_back(registered);
        registered->caption = caption.message.text;
        registered->tooltip = std::move(tooltip);
        registered->on(PointerAction::Up, callback ? Button::Callback([callback = std::move(callback)](Button &) { callback(); })
                                                 : Button::Callback([this](Button &) { close(); }));
        if (state->legacy) _fonts->get(FontRole::Small).shapeRun(button.caption, {TextDirection::LeftToRight, "Latn", "en"});
        else button.shaped = localized(_data, *_fonts, caption, bounds, false);
        state->buttons.push_back(std::move(button));
    };
    const auto passive = [&](std::string id, SDL_Rect bounds) {
        auto button = _buttons->add(std::move(id), bounds);
        state->registrations.push_back(button);
        button->on(PointerAction::Down, {}); button->on(PointerAction::Move, {});
    };
    passive("msgbox_background", {0, 0, _width, _height});
    passive("msgbox_box", state->panel);
    add("msgbox_title", {left + 2, top + 2, width - 5, 15}, title, _labels[1].message.text, {});
    passive("msgbox_text", state->bodyBounds);
    if (yesNo) {
        add("msgbox_yes", {center - 116, top + 110, 100, 15}, _labels[2], _labels[2].message.text, std::move(first));
        add("msgbox_no", {center + 16, top + 110, 100, 15}, _labels[3], _labels[3].message.text, std::move(second));
    } else if (!choices.empty()) {
        const int size = (width - 16) / static_cast<int>(choices.size());
        const int buttonWidth = std::min(100, size - 4);
        const int start = center - (size * static_cast<int>(choices.size() - 1) + buttonWidth) / 2;
        for (std::size_t i = 0; i < choices.size(); ++i) {
            const auto id = "msgbox_choice " + std::to_string(i);
            if (_buttons->get(id)) throw std::runtime_error("Message-box control is already registered: " + id);
            add(id, {start + size * static_cast<int>(i), top + 110, buttonWidth, 15},
                choices[i].label, choices[i].label.message.text, std::move(choices[i].action));
        }
    } else add("msgbox_close", {center - 50, top + 110, 100, 15}, _labels[0], _labels[1].message.text, std::move(first));
    if (state->legacy) {
        for (const auto &line : wrapLegacyText(body.message.text, state->bodyBounds.w, _fonts->get(FontRole::Small)))
            _fonts->get(FontRole::Small).shapeRun(line, {TextDirection::LeftToRight, "Latn", "en"});
    } else {
        auto full = localized(_data, *_fonts, body, state->textBounds, true);
        state->bodyBaseline = *full.baseline;
        state->lineHeight = full.lineHeight;
        auto empty = body; empty.message.text.clear();
        state->shapedBody = localized(_data, *_fonts, empty, state->textBounds, true);
        state->shapedBody->baseline = state->bodyBaseline;
    }
    state->caption.start(body.message.text, now, static_cast<std::uint32_t>(count * 50));
    _state = std::move(state);
    HE_DEBUG(kind == Kind::Error ? 1 : 2, Debug::Component::Ui,
             "Message box opened kind=%s bounds=%d,%d,%d,%d title=%s body=%s%s%s",
             kind == Kind::Error ? "error" : yesNo || choices.size() > 1 ? "question" : "information", left, top, width, 140,
             title.message.text.c_str(), body.message.text.c_str(), errorReference.empty() ? "" : " ref=",
             _state->errorReference ? _state->errorReference->caption.c_str() : "");
    return true;
}

void MessageBox::close() {
    if (_state) HE_DEBUG(2, Debug::Component::Ui, "Message box closed");
    _state.reset();
}
void MessageBox::raise() {
    if (!visible()) return;
    for (const auto &control : _state->registrations)
        if (_buttons->contains(control)) _buttons->bringToFront(control->id());
}
bool MessageBox::visible() const { return _state && _buttons->contains(_state->registrations.front()); }
bool MessageBox::animating() const { return visible() && _buttons->contains(_state->registrations[3]) && _state->caption.active(); }
std::string_view MessageBox::text() const { return visible() ? std::string_view(_state->caption.text()) : std::string_view{}; }
std::string_view MessageBox::errorReference() const {
    return visible() && _state->errorReference ? std::string_view(_state->errorReference->caption) : std::string_view{};
}
std::string_view MessageBox::tooltip() const { return visible() ? std::string_view(_buttons->tooltip()) : std::string_view{}; }

void MessageBox::update(std::uint32_t now, bool animations) {
    if (!visible()) { close(); return; }
    if (!_buttons->contains(_state->registrations[3])) { _state->caption.cancel(); return; }
    if (!_state->caption.active()) return;
    auto &state = *_state;
    state.caption.update(now, animations);
    if (!state.legacy && state.shapedBody->text != state.caption.text()) {
        auto partial = state.body; partial.message.text = state.caption.text();
        auto box = localized(_data, *_fonts, partial, state.textBounds, true);
        if (box.above + box.below > state.lineHeight || state.bodyBaseline - box.above < box.bounds.y
            || state.bodyBaseline + static_cast<int>(box.lines.size() - 1) * state.lineHeight + box.below > box.bounds.y + box.bounds.h)
            throw std::runtime_error("Message-box revealed text/ink does not fit its region");
        box.baseline = state.bodyBaseline;
        box.lineHeight = state.lineHeight;
        state.shapedBody = std::move(box);
    }
}

bool MessageBox::pointer(PointerAction action, int x, int y) {
    return visible() && _buttons->pointer(action, x, y);
}

MessageBoxView::MessageBoxView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme)
    : _renderer(&renderer), _fonts(&fonts), _textColor(theme.color("DefaultText").rgb()), _border(theme.color("PanelBorder").rgb()),
      _text(renderer, fonts.cascade(FontRole::Small)), _background(renderer, theme) {}

void MessageBoxView::draw(const MessageBox &box) {
    if (!box.visible()) return;
    if (box._fonts != _fonts) throw std::invalid_argument("Message box and view must use the same retained fonts");
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{}; check(SDL_GetRenderClipRect(_renderer, &previous));
    struct RestoreClip { SDL_Renderer *renderer; SDL_Rect rect; bool enabled; ~RestoreClip() { SDL_SetRenderClipRect(renderer, enabled ? &rect : nullptr); } } restore{_renderer, previous, clipped};
    const auto clip = [&](SDL_Rect bounds) {
        if (clipped && !SDL_GetRectIntersection(&bounds, &previous, &bounds)) bounds = {0, 0, 0, 0};
        check(SDL_SetRenderClipRect(_renderer, &bounds));
    };
    const auto &state = *box._state;
    if (box._buttons->contains(state.registrations[1])) {
        clip(state.panel); _background.panel(state.panel);
        check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
        check(SDL_SetRenderDrawColor(_renderer, _border.r, _border.g, _border.b, 255));
        const SDL_FRect panel{static_cast<float>(state.panel.x), static_cast<float>(state.panel.y), static_cast<float>(state.panel.w), static_cast<float>(state.panel.h)};
        check(SDL_RenderRect(_renderer, &panel));
    }
    const auto shaped = [&](const TextBox &text) {
        const auto height = static_cast<int>(text.lines.size() - 1) * text.lineHeight + text.above + text.below;
        int baseline = text.baseline.value_or(text.bounds.y + (text.bounds.h - height) / 2 + text.above);
        for (const auto &line : text.lines) {
            int x = text.bounds.x - line.left;
            if (text.alignment == TextAlignment::Center) x += (text.bounds.w - (line.right - line.left)) / 2;
            else if (line.rightToLeft) x = text.bounds.x + text.bounds.w - line.right;
            _text.drawShaped(line.shaped.runs, x, baseline, _textColor);
            baseline += text.lineHeight;
        }
    };
    const auto drawCaption = [&](const DialogButton &button) {
        if (button.shaped) shaped(*button.shaped);
        else {
            const auto width = _fonts->get(FontRole::Small).layoutLegacy(button.caption).width;
            _text.drawLegacy(button.caption, button.bounds.x + button.bounds.w / 2 - width / 2,
                                 button.bounds.y + 2 + button.bounds.h / 2, _textColor);
        }
    };
    for (const auto &button : state.buttons) {
        clip(button.bounds);
        const auto registered = box._buttons->get(button.id);
        if (std::none_of(state.registrations.begin(), state.registrations.end(), [&](const auto &owned) { return owned == registered; })) continue;
        const auto selection = box._buttons->state(registered);
        _background.button(button.bounds, selection);
        drawCaption(button);
    }
    if (state.errorReference) {
        clip(state.errorReference->bounds);
        drawCaption(*state.errorReference);
    }
    if (!box._buttons->contains(state.registrations[3])) return;
    clip(state.bodyBounds);
    if (state.shapedBody) shaped(*state.shapedBody);
    else {
        int baseline = state.bodyBounds.y + 10;
        for (const auto &line : wrapLegacyText(state.caption.text(), state.bodyBounds.w, _fonts->get(FontRole::Small))) {
            _text.drawLegacy(line, state.bodyBounds.x + 10, baseline, _textColor);
            baseline += 15;
        }
    }
}

} // namespace HackerElite
