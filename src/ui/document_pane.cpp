// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/document_pane.h"
#include "ui/restore_clip.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect panel{725, 187, 296, 534}, title{728, 190, 289, 15};
constexpr std::array footer{SDL_Rect{728, 703, 95, 15}, SDL_Rect{825, 703, 95, 15}, SDL_Rect{922, 703, 95, 15}};
std::string_view suffix(DocumentPane::Action action) {
    using enum DocumentPane::Action;
    switch (action) {
    case Close: return "close";
    case Reply: return "reply";
    case Delete: return "delete";
    case Abandon: return "abandon";
    }
    throw std::logic_error("Unknown document action");
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
}

DocumentPane::DocumentPane(SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts, const Theme &theme,
                           ButtonManager &buttons, Layout layout, bool reference, HeaderText headerText)
    : _renderer(&renderer), _data(&data), _fonts(&fonts), _theme(&theme), _buttons(&buttons), _layout(layout),
      _reference(reference), _headerText(headerText), _backgrounds(renderer, theme), _painter(renderer, fonts, theme),
      _border(theme.color("PanelBorder").rgb()) {}
DocumentPane::~DocumentPane() { cancel(); }

RemoteText DocumentPane::prepareLabel(unsigned index, const CatalogSelection &text) const {
    return prepareRemoteText(*_data, *_fonts, text, RemoteTextStyle::Button, index ? footer[index - 1] : title,
                             _reference);
}
void DocumentPane::setLabel(unsigned index, const CatalogSelection &text) { _labels[index] = prepareLabel(index, text); }
void DocumentPane::setTooltip(unsigned index, std::string tooltip) {
    _buttons->validateTooltip(tooltip);
    _tips[index] = std::move(tooltip);
}
void DocumentPane::setScrollTooltips(ScrollBarText tips) {
    for (const auto &tip : {tips.up, tips.track, tips.down})
        _buttons->validateTooltip(tip);
    _scrollTips = std::move(tips);
}
RemoteText DocumentPane::header(const CatalogSelection &value, SDL_Rect bounds) const {
    if (_headerText)
        return _headerText(*_data, *_fonts, value, bounds, _reference);
    return prepareRemoteText(*_data, *_fonts, value, RemoteTextStyle::LocalText, bounds, _reference);
}
void DocumentPane::prepareCaption(unsigned index, CatalogSelection text, std::uint32_t now, std::uint32_t duration) {
    const auto bounds = _layout.headers[index];
    header(text, bounds);
    auto reveal = std::make_unique<CaptionReveal>(*_data);
    reveal->start(text.message.text, now, duration);
    auto blank = text;
    blank.message.text.clear();
    _captions[index] = Caption{std::move(text), std::move(reveal), header(blank, bounds)};
}
void DocumentPane::attach(const Resources &resources, const CatalogSelection &body,
                          std::array<Action, 3> actions, const std::function<void(Action)> &activate,
                          const char *controlConflict) {
    ButtonManager::Replacement transaction(*_buttons, {});
    const auto add = [&](std::string id, SDL_Rect bounds) {
        if (_buttons->get(id))
            throw std::runtime_error(controlConflict);
        auto control = _buttons->add(std::move(id), bounds);
        _controls.push_back(control);
        return control;
    };
    const auto passive = [&](std::string id, SDL_Rect bounds) {
        auto control = add(std::move(id), bounds);
        for (auto gesture : {PointerAction::Down, PointerAction::Up, PointerAction::Move})
            control->on(gesture, {});
    };
    const auto id = [&](std::string_view suffix) { return std::string(_layout.prefix) + std::string(suffix); };
    const auto active = [&](std::string controlId, SDL_Rect bounds, unsigned index, Action action) {
        auto control = add(std::move(controlId), bounds);
        control->caption = _labels[index]->text;
        control->tooltip = _tips[index];
        control->on(PointerAction::Up, [activate, action](Button &) { activate(action); });
    };
    passive("localint_background", panel);
    active(id("title"), title, 0, Action::Close);
    for (unsigned i = 0; i < _layout.headers.size(); ++i)
        passive(id(_layout.headerIds[i]), _layout.headers[i]);
    _scroll = std::make_unique<ScrollText>(*_renderer, *_data, *_fonts, *_theme, *_buttons, resources,
                                          std::string(_layout.bodyId), _layout.body, wrappedTextInput(body, _reference),
                                          _scrollTips);
    for (unsigned i = 0; i < actions.size(); ++i)
        active(id(suffix(actions[i])), footer[i], i + 1, actions[i]);
    transaction.commit(ButtonManager::Replacement::Interaction::Retain);
}
void DocumentPane::setLastActionLabel(RemoteText &&text) {
    auto caption = text.text;
    _labels.back() = std::move(text);
    _controls.back()->caption.swap(caption);
}
bool DocumentPane::registered() const {
    return std::ranges::all_of(_controls, [&](const auto &button) { return _buttons->contains(button); }) &&
           (!_scroll ||
            std::ranges::all_of(_scroll->registrations(), [&](const auto &button) { return _buttons->contains(button); }));
}
std::vector<std::shared_ptr<Button>> DocumentPane::registrations() const {
    auto result = _controls;
    if (_scroll) {
        auto body = _scroll->registrations();
        result.insert(result.end(), body.begin(), body.end());
    }
    return result;
}
void DocumentPane::event(const SDL_Event &event) { _scroll->event(event); }
void DocumentPane::draw() {
    const RestoreClip restore(_renderer);
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    _backgrounds.panel(panel);
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer, _border.r, _border.g, _border.b, 255));
    const SDL_FRect frame{float(panel.x), float(panel.y), float(panel.w), float(panel.h)};
    check(SDL_RenderRect(_renderer, &frame));
    _backgrounds.button(title, _buttons->state(_controls[1]));
    for (unsigned i = 0; i < _layout.headers.size(); ++i) {
        _backgrounds.button(_layout.headers[i], _buttons->state(_controls[i + 2]));
        _backgrounds.button(footer[i], _buttons->state(_controls[i + 5]));
    }
    _painter.draw(*_labels[0]);
    for (unsigned i = 0; i < _captions.size(); ++i) {
        _painter.draw(_captions[i]->shown);
        _painter.draw(*_labels[i + 1]);
    }
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    _scroll->draw();
}
void DocumentPane::updateCaptions(std::uint32_t now) {
    for (unsigned i = 0; i < _captions.size(); ++i) {
        auto &caption = *_captions[i];
        caption.reveal->update(now);
        if (caption.shown.text == caption.reveal->text())
            continue;
        auto prefix = caption.target;
        prefix.message.text = caption.reveal->text();
        auto prepared = header(prefix, _layout.headers[i]);
        auto bytes = prefix.message.text;
        caption.shown = std::move(prepared);
        _controls[i + 2]->caption.swap(bytes);
    }
}
bool DocumentPane::animating() const {
    return std::ranges::any_of(_captions, [](const auto &caption) { return caption && caption->reveal->active(); });
}
void DocumentPane::stop() {
    for (auto &caption : _captions)
        if (caption)
            caption->reveal->cancel();
}
void DocumentPane::cancel() {
    if (_cancelled)
        return;
    _cancelled = true;
    stop();
    _scroll.reset();
    for (const auto &control : _controls)
        _buttons->remove(control);
}
} // namespace HackerElite
