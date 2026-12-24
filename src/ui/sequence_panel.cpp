// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/sequence_panel.h"
#include "ui/button_background.h"
#include <algorithm>

namespace HackerElite {
void SequencePanel::validate(std::string_view id) const {
    if (!scriptIdentifier(id) || id.starts_with("msgbox_") || id == "onboarding_return" || id == "gateway_retry")
        throw std::invalid_argument("Invalid sequence panel identifier");
    if ((_bar && _bar->id == id) || std::ranges::find(_labels, id, &Label::id) != _labels.end())
        throw std::invalid_argument("Duplicate sequence panel identifier");
}

void SequencePanel::add(std::string id, RemoteText text) {
    validate(id);
    if (_labels.size() == 64) throw std::invalid_argument("Sequence panel exceeds 64 labels");
    _labels.push_back({std::move(id), std::move(text), {}});
}

SequencePanel::Label &SequencePanel::label(std::string_view id) {
    auto found = std::ranges::find(_labels, id, &Label::id);
    if (found == _labels.end()) throw std::invalid_argument("Unknown sequence label");
    return *found;
}

void SequencePanel::setText(Label &part, RemoteText text) {
    if (_reveal && _reveal->id == part.id) _reveal.reset();
    part.text = std::move(text);
}

void SequencePanel::reveal(const IcuData &data, std::string id, CatalogSelection message, RemoteText target,
                           std::uint32_t now, std::uint32_t duration) {
    CaptionReveal caption(data, label(id).text.text);
    caption.start(message.message.text, now, duration);
    _reveal = std::make_shared<Reveal>(Reveal{std::move(id), std::move(message), std::move(target), std::move(caption)});
}

void SequencePanel::progress(std::string id, std::string tooltip, SDL_Rect bounds, std::uint32_t duration) {
    validate(id);
    if (_bar) throw std::invalid_argument("Sequence panel already has a progress bar");
    _bar = Bar{std::move(id), std::move(tooltip), bounds, duration, {}};
}

int SequencePanel::width(std::string_view id) const {
    if (!_bar || _bar->id != id) throw std::invalid_argument("Unknown sequence progress bar");
    return _bar->width;
}

void SequencePanel::publish(ButtonManager &buttons, SequencePanel next, std::uint32_t now) {
    for (const auto &part : _labels)
        if (!next._visible || std::ranges::find(next._labels, part.id, &Label::id) == next._labels.end())
            buttons.remove(part.id);
    if (_bar && (!next._visible || !next._bar || next._bar->id != _bar->id))
        buttons.remove(_bar->id);
    *this = std::move(next);
    if (!_visible) return;

    if (_bar) {
        if (!_bar->start) _bar->start = now;
        auto button = buttons.get(_bar->id);
        if (!button) button = buttons.add(_bar->id, _bar->bounds);
        button->bounds = _bar->bounds;
        button->bounds.w = _bar->width;
        button->tooltip = _bar->tooltip;
    }
    for (const auto &part : _labels) {
        auto button = buttons.get(part.id);
        if (!button) {
            button = buttons.add(part.id, part.text.bounds);
            for (const auto action : {PointerAction::Up, PointerAction::Down, PointerAction::Move})
                button->on(action, {});
        }
        button->bounds = part.text.bounds;
        button->caption = part.text.text;
        button->tooltip = part.tooltip;
    }
    buttons.bringToFront("onboarding_return");
}

void SequencePanel::update(ButtonManager &buttons, const IcuData &data, const FontSet &fonts, std::uint32_t now) {
    if (!_visible) return;
    if (_reveal) {
        auto &request = *_reveal;
        auto &part = label(request.id);
        const bool done = request.caption.update(now);
        if (done || part.text.text != request.caption.text()) {
            if (done) {
                part.text = std::move(request.target);
            } else {
                const auto &target = request.target;
                request.message.message.text = request.caption.text();
                part.text = prepareRemoteText(data, fonts, request.message, target.style, target.bounds, target.legacy);
            }
            const auto button = buttons.get(part.id);
            button->caption = part.text.text;
            button->bounds = part.text.bounds;
        }
        if (done) _reveal.reset();
    }
    if (!_bar || !_bar->resizing) return;
    auto &bar = *_bar;
    const auto elapsed = now - *bar.start;
    if (elapsed >= 0x80000000U) return;
    if (elapsed >= bar.duration) {
        bar.width = bar.bounds.w;
        bar.resizing = false;
    } else {
        const float rate = static_cast<float>(static_cast<double>(bar.bounds.w) / bar.duration);
        bar.width = static_cast<int>(static_cast<double>(elapsed) * rate);
    }
    buttons.get(bar.id)->bounds.w = bar.width;
}

void SequencePanel::draw(const ButtonManager &buttons, ButtonBackgrounds &backgrounds, RemoteTextPainter &text) const {
    if (!_visible) return;
    if (_bar && _bar->width > 0) {
        const auto bar = buttons.get(_bar->id);
        backgrounds.button(bar->bounds, buttons.state(bar));
    }
    for (const auto &part : _labels) text.draw(part.text);
}
} // namespace HackerElite
