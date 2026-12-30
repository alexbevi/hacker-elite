// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/message_box.h"
#include "app/view_arguments.h"
#include "content/content_set.h"
#include "ui/restore_clip.h"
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
    return text.provider == "hacker-elite" && text.message.locale == "en"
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

struct MessageBox::Layouts {
    struct Layout {
        SDL_Rect panel{}, title{}, body{}, text{}, reference{};
        std::array<SDL_Rect, 4> actions{};
        std::uint32_t revealInterval = 0;
    };

    Layouts(const ContentSet &content, int width, int height) {
        using enum ScriptKind;
        using ViewArguments::number;
        if (width <= 0 || height <= 0)
            throw std::invalid_argument("Message-box canvas must have positive dimensions");

        Layout *pending = nullptr;
        int count = 0;
        const auto rect = [width, height](std::span<const ScriptValue> args) {
            const int x = number(args[0], 0, width - 1);
            const int y = number(args[1], 0, height - 1);
            return SDL_Rect{x, y, number(args[2], 1, width - x), number(args[3], 1, height - y)};
        };
        const auto declare = [&](SDL_Rect &target, std::span<const ScriptValue> args) {
            if (target.w != 0)
                throw std::runtime_error("Duplicate message-box region");
            target = rect(args);
        };
        auto view = content.activateView("hacker-elite:message-box", {
            {"region", {String, Integer, Integer, Integer, Integer}, Nil,
                [&](std::span<const ScriptValue> args) -> ScriptValue {
                    if (!pending) throw std::runtime_error("Message-box region outside compose");
                    const auto &name = ViewArguments::string(args[0]);
                    if (name == "panel") declare(pending->panel, args.subspan(1));
                    else if (name == "title") declare(pending->title, args.subspan(1));
                    else if (name == "body") declare(pending->body, args.subspan(1));
                    else if (name == "text") declare(pending->text, args.subspan(1));
                    else if (name == "reference") declare(pending->reference, args.subspan(1));
                    else throw std::runtime_error("Unknown message-box region: " + name);
                    return {};
                }},
            {"reveal", {Integer}, Nil,
                [&](std::span<const ScriptValue> args) -> ScriptValue {
                    if (!pending || pending->revealInterval)
                        throw std::runtime_error("Unexpected message-box reveal declaration");
                    pending->revealInterval = static_cast<std::uint32_t>(number(args[0], 1, 30000));
                    return {};
                }},
            {"action", {Integer, Integer, Integer, Integer, Integer}, Nil,
                [&](std::span<const ScriptValue> args) -> ScriptValue {
                    if (!pending) throw std::runtime_error("Message-box action outside compose");
                    const int index = number(args[0], 1, count) - 1;
                    declare(pending->actions[index], args.subspan(1));
                    return {};
                }},
        });

        const auto compose = [&](Kind kind, std::string_view name, int actions) {
            auto &layout = layouts[index(kind, actions)];
            const std::array<ScriptValue, 4> facts{
                std::string(name), std::int64_t(width), std::int64_t(height), std::int64_t(actions)};
            count = actions;
            pending = &layout;
            const auto result = view->invoke("compose", facts);
            pending = nullptr;
            if (std::get<std::string>(result) != "form")
                throw std::runtime_error("Message-box compose must return form");
            validate(layout, kind, count);
        };
        compose(Kind::Information, "notice", 1);
        compose(Kind::Error, "error", 1);
        compose(Kind::Question, "confirmation", 2);
        for (int actions = 1; actions <= 4; ++actions)
            compose(Kind::Choice, "choice", actions);
    }

    const Layout &get(Kind kind, int choices) const {
        return layouts[index(kind, choices)];
    }

private:
    static std::size_t index(Kind kind, int choices) {
        return static_cast<std::size_t>(kind) + (kind == Kind::Choice ? choices - 1 : 0);
    }

    static void validate(const Layout &layout, Kind kind, int count) {
        if (layout.revealInterval == 0)
            throw std::runtime_error("Missing message-box reveal declaration");

        const auto contains = [](SDL_Rect outer, SDL_Rect inner) {
            return inner.w > 0 && inner.x >= outer.x && inner.y >= outer.y
                && inner.x + inner.w <= outer.x + outer.w && inner.y + inner.h <= outer.y + outer.h;
        };
        if (!contains(layout.panel, layout.title) || !contains(layout.panel, layout.body)
            || !contains(layout.body, layout.text)
            || (kind == Kind::Error ? !contains(layout.panel, layout.reference) : layout.reference.w != 0))
            throw std::runtime_error("Missing or misplaced message-box region");

        // The input dispatcher includes right and bottom edges.
        const auto overlaps = [](SDL_Rect a, SDL_Rect b) {
            return a.x <= b.x + b.w && b.x <= a.x + a.w
                && a.y <= b.y + b.h && b.y <= a.y + a.h;
        };
        if (overlaps(layout.title, layout.body))
            throw std::runtime_error("Overlapping message-box title and body");
        for (int i = 0; i < count; ++i) {
            const auto action = layout.actions[i];
            if (!contains(layout.panel, action) || overlaps(layout.title, action) || overlaps(layout.body, action))
                throw std::runtime_error("Missing or misplaced message-box action");
            for (int j = 0; j < i; ++j)
                if (overlaps(action, layout.actions[j]))
                    throw std::runtime_error("Overlapping message-box actions");
        }
    }

    std::array<Layout, 7> layouts;
};

struct MessageBox::State {
    State(const IcuData &data, ButtonManager &dispatcher) : manager(&dispatcher), caption(data) {
        registrations.reserve(8); buttons.reserve(5);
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

MessageBox::MessageBox(const IcuData &data, ButtonManager &buttons, const FontSet &fonts, const ContentSet &content,
                       std::string_view locale, int width, int height, bool forceLocalized)
    : _buttons(&buttons), _data(data), _fonts(&fonts), _width(width), _height(height),
      _forceLocalized(forceLocalized || locale != "en"), _layouts(std::make_unique<Layouts>(content, width, height)) {
    const auto &catalogs = content.catalogs();
    constexpr std::string_view ids[]{"ui.messagebox.close", "ui.messagebox.close-tooltip", "ui.messagebox.yes", "ui.messagebox.no"};
    for (std::size_t i = 0; i < _labels.size(); ++i)
        _labels[i] = catalogs.lookup(locale, std::string("hacker-elite:") + std::string(ids[i]));
}
MessageBox::~MessageBox() = default;

bool MessageBox::show(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now, Callback callback) {
    return open(title, body, now, Kind::Information, std::move(callback), {});
}
bool MessageBox::showError(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now, Callback callback) {
    return open(title, body, now, Kind::Error, std::move(callback), {});
}
bool MessageBox::showErrorWith(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now,
                               const Callback &publish) {
    return open(title, body, now, Kind::Error, {}, {}, {}, {}, publish);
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
                      std::vector<Choice> choices, const Callback &publish) {
    if (_buttons->get("msgbox_background")) return false;
    close();
    for (const auto id : {"msgbox_box", "msgbox_title", "msgbox_text", "msgbox_close", "msgbox_yes", "msgbox_no"})
        if (_buttons->get(id)) throw std::runtime_error("Message-box control is already registered: " + std::string(id));
    const auto &layout = _layouts->get(kind, static_cast<int>(choices.size()));
    const auto count = TextBuffer(_data, body.message.text).graphemes();
    if (count > static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max() / layout.revealInterval))
        throw std::invalid_argument("Message-box duration exceeds the caption clock range");
    const TextBuffer validTitle(_data, title.message.text);
    auto state = std::make_unique<State>(_data, *_buttons);
    state->body = body;
    state->legacy = !_forceLocalized && reference(title) && reference(body)
        && std::all_of(_labels.begin(), _labels.end(), reference)
        && std::ranges::all_of(choices, [](const auto &choice) { return reference(choice.label); });
    const bool yesNo = kind == Kind::Question;
    state->panel = layout.panel;
    state->bodyBounds = layout.body;
    state->textBounds = layout.text;
    if (!errorReference.empty()) {
        DialogButton footer{{}, layout.reference, std::string(errorReference), {}};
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
    add("msgbox_title", layout.title, title, _labels[1].message.text, {});
    passive("msgbox_text", state->bodyBounds);
    if (yesNo) {
        add("msgbox_yes", layout.actions[0], _labels[2], _labels[2].message.text, std::move(first));
        add("msgbox_no", layout.actions[1], _labels[3], _labels[3].message.text, std::move(second));
    } else if (!choices.empty()) {
        for (std::size_t i = 0; i < choices.size(); ++i) {
            const auto id = "msgbox_choice " + std::to_string(i);
            if (_buttons->get(id)) throw std::runtime_error("Message-box control is already registered: " + id);
            add(id, layout.actions[i],
                choices[i].label, choices[i].label.message.text, std::move(choices[i].action));
        }
    } else add("msgbox_close", layout.actions[0], _labels[0], _labels[1].message.text, std::move(first));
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
    state->caption.start(body.message.text, now, static_cast<std::uint32_t>(count * layout.revealInterval));
    if (publish) publish();
    _state = std::move(state);
    HE_DEBUG(kind == Kind::Error ? 1 : 2, Debug::Component::Ui,
             "Message box opened kind=%s bounds=%d,%d,%d,%d title=%s body=%s%s%s",
             kind == Kind::Error ? "error" : yesNo || choices.size() > 1 ? "question" : "information",
             layout.panel.x, layout.panel.y, layout.panel.w, layout.panel.h,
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
    const RestoreClip restore(_renderer);
    const auto clip = [&](SDL_Rect bounds) {
        if (!restore.intersect(bounds))
            bounds = {0, 0, 0, 0};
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
        int baseline = state.textBounds.y + 8;
        for (const auto &line : wrapLegacyText(state.caption.text(), state.bodyBounds.w, _fonts->get(FontRole::Small))) {
            _text.drawLegacy(line, state.textBounds.x, baseline, _textColor);
            baseline += 15;
        }
    }
}

} // namespace HackerElite
