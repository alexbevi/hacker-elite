// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/mail_picker.h"
#include <algorithm>

namespace HackerElite {
struct MailPicker::State {
    SDL_Renderer *renderer;
    ButtonManager *buttons;
    std::vector<MailPickerRow> rows;
    std::vector<std::shared_ptr<Button>> controls;
    std::vector<float> rates;
    MailPickerLayout layout;
    std::uint32_t start, now;
    std::function<void(std::size_t)> selected;
    ButtonBackgrounds backgrounds;
    RemoteTextPainter painter;
    State(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, ButtonManager &manager,
          MailPickerLayout geometry, std::vector<MailPickerRow> values, std::uint32_t time,
          std::function<void(std::size_t)> callback)
        : renderer(&renderer), buttons(&manager), rows(std::move(values)), layout(std::move(geometry)), start(time), now(time),
          selected(std::move(callback)), backgrounds(renderer, theme), painter(renderer, fonts, theme) {}
    ~State() {
        for (const auto &control : controls)
            buttons->remove(control);
    }
    bool registered() const {
        return std::ranges::all_of(controls, [&](const auto &b) { return buttons->contains(b); });
    }
};
MailPicker::MailPicker(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, ButtonManager &buttons,
                       MailPickerLayout layout, std::vector<MailPickerRow> rows, std::uint32_t now,
                       std::function<void(std::size_t)> selected) {
    const auto anchor = layout.anchor;
    if (rows.empty() || rows.size() > 256 || (anchor.w != 140 && anchor.w != 120) || anchor.h != 15 ||
        (layout.spacing != 20 && layout.spacing != -17) ||
        (layout.prefix != "sendmail_addressbook" && layout.prefix != "sendmail_file"))
        throw std::runtime_error("Invalid mail picker rows");
    _state = std::make_shared<State>(renderer, fonts, theme, buttons, std::move(layout), std::move(rows), now,
                                     std::move(selected));
    auto &s = *_state;
    s.controls.reserve(s.rows.size());
    s.rates.reserve(s.rows.size());
    ButtonManager::Replacement transaction(buttons, {});
    const auto weak = std::weak_ptr<State>(_state);
    for (std::size_t i = 0; i < s.rows.size(); ++i) {
        auto &row = s.rows[i];
        if (row.duration > 2147483647 || row.label.bounds.x != anchor.x || row.label.bounds.y != anchor.y ||
            row.label.bounds.w != anchor.w || row.label.bounds.h != anchor.h)
            throw std::runtime_error("Invalid mail picker presentation");
        const auto id = s.layout.prefix + " " + std::to_string(i);
        if (buttons.get(id))
            throw std::runtime_error("Mail picker row is already owned");
        buttons.validateTooltip(row.tooltip);
        auto control = buttons.add(id, anchor);
        s.controls.push_back(control);
        control->caption = row.label.text;
        control->tooltip = row.tooltip;
        if (row.key)
            control->on(PointerAction::Up, [weak, index = *row.key](Button &) {
                if (auto owner = weak.lock(); owner && owner->registered())
                    owner->selected(index);
            });
        else
            control->on(PointerAction::Up, {});
        row.duration = std::max<std::uint32_t>(1, row.duration);
        s.rates.push_back(static_cast<float>(static_cast<int>(i) * s.layout.spacing) /
                          static_cast<float>(row.duration));
    }
    transaction.commit(ButtonManager::Replacement::Interaction::Retain);
}
MailPicker::~MailPicker() = default;
bool MailPicker::registered() const { return _state->registered(); }
std::vector<std::shared_ptr<Button>> MailPicker::registrations() const { return _state->controls; }
void MailPicker::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.registered())
        throw std::runtime_error("Mail picker registrations changed");
    const auto elapsed = now - s.start;
    if (elapsed >= 0x80000000u)
        return;
    for (std::size_t i = 0; i < s.rows.size(); ++i) {
        auto &row = s.rows[i];
        auto &control = *s.controls[i];
        const int y = s.layout.anchor.y + (elapsed >= row.duration ? static_cast<int>(i) * s.layout.spacing
                                                                   : static_cast<int>(double(elapsed) * s.rates[i]));
        const int dy = y - control.bounds.y;
        control.bounds.y = y;
        row.label.bounds.y += dy;
        if (row.label.shaped) {
            row.label.shaped->bounds.y += dy;
            if (row.label.shaped->baseline)
                *row.label.shaped->baseline += dy;
        }
    }
}
void MailPicker::draw() {
    auto &s = *_state;
    if (!s.registered())
        return;
    const bool clipped = SDL_RenderClipEnabled(s.renderer);
    SDL_Rect previous{};
    if (!SDL_GetRenderClipRect(s.renderer, &previous))
        throw std::runtime_error(SDL_GetError());
    struct Clip {
        SDL_Renderer *renderer;
        bool enabled;
        SDL_Rect bounds;
        ~Clip() { SDL_SetRenderClipRect(renderer, enabled ? &bounds : nullptr); }
    } restore{s.renderer, clipped, previous};
    for (std::size_t i = 0; i < s.rows.size(); ++i) {
        if (!SDL_SetRenderClipRect(s.renderer, &s.controls[i]->bounds))
            throw std::runtime_error(SDL_GetError());
        s.backgrounds.button(s.controls[i]->bounds, s.buttons->state(s.controls[i]));
        s.painter.draw(s.rows[i].label);
    }
}
bool MailPicker::animating() const {
    const auto &s = *_state;
    const auto elapsed = s.now - s.start;
    return s.registered() && std::ranges::any_of(s.rows, [&](const auto &r) { return elapsed < r.duration; });
}
} // namespace HackerElite
