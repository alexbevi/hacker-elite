/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "ui/mail_address_book.h"
#include <algorithm>

namespace HackerElite {
struct MailAddressBook::State {
    ButtonManager *buttons;
    std::vector<MailAddressRow> rows;
    std::vector<std::shared_ptr<Button>> controls;
    std::vector<float> rates;
    SDL_Rect anchor;
    std::uint32_t start, now;
    std::function<void(std::size_t)> selected;
    ButtonBackgrounds backgrounds;
    RemoteTextPainter painter;
    State(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, ButtonManager &manager, SDL_Rect bounds,
          std::vector<MailAddressRow> values, std::uint32_t time, std::function<void(std::size_t)> callback)
        : buttons(&manager), rows(std::move(values)), anchor(bounds), start(time), now(time),
          selected(std::move(callback)), backgrounds(renderer, theme), painter(renderer, fonts, theme) {}
    ~State() {
        for (const auto &control : controls)
            buttons->remove(control);
    }
    bool registered() const {
        return std::ranges::all_of(controls, [&](const auto &b) { return buttons->contains(b); });
    }
};
MailAddressBook::MailAddressBook(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme,
                                 ButtonManager &buttons, SDL_Rect anchor, std::vector<MailAddressRow> rows,
                                 std::uint32_t now, std::function<void(std::size_t)> selected) {
    if (rows.empty() || rows.size() > 256 || anchor.w != 140 || anchor.h != 15)
        throw std::runtime_error("Invalid mail address rows");
    _state =
        std::make_shared<State>(renderer, fonts, theme, buttons, anchor, std::move(rows), now, std::move(selected));
    auto &s = *_state;
    s.controls.reserve(s.rows.size());
    s.rates.reserve(s.rows.size());
    ButtonManager::Replacement transaction(buttons, {});
    const auto weak = std::weak_ptr<State>(_state);
    for (std::size_t i = 0; i < s.rows.size(); ++i) {
        auto &row = s.rows[i];
        if (row.duration > 2147483647 || row.label.bounds.x != anchor.x || row.label.bounds.y != anchor.y ||
            row.label.bounds.w != anchor.w || row.label.bounds.h != anchor.h)
            throw std::runtime_error("Invalid mail address presentation");
        const auto id = "sendmail_addressbook " + std::to_string(i);
        if (buttons.get(id))
            throw std::runtime_error("Mail address row is already owned");
        buttons.validateTooltip(row.tooltip);
        auto control = buttons.add(id, anchor);
        s.controls.push_back(control);
        control->caption = row.label.text;
        control->tooltip = row.tooltip;
        if (row.contact)
            control->on(PointerAction::Up, [weak, index = *row.contact](Button &) {
                if (auto owner = weak.lock(); owner && owner->registered())
                    owner->selected(index);
            });
        else
            control->on(PointerAction::Up, {});
        row.duration = std::max<std::uint32_t>(1, row.duration);
        s.rates.push_back(static_cast<float>(i * 20) / static_cast<float>(row.duration));
    }
    transaction.commit(ButtonManager::Replacement::Interaction::Retain);
}
MailAddressBook::~MailAddressBook() = default;
bool MailAddressBook::registered() const { return _state->registered(); }
std::vector<std::shared_ptr<Button>> MailAddressBook::registrations() const { return _state->controls; }
void MailAddressBook::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.registered())
        throw std::runtime_error("Mail address registrations changed");
    const auto elapsed = now - s.start;
    if (elapsed >= 0x80000000u)
        return;
    for (std::size_t i = 0; i < s.rows.size(); ++i) {
        auto &row = s.rows[i];
        auto &control = *s.controls[i];
        const int y = s.anchor.y + (elapsed >= row.duration ? static_cast<int>(i * 20)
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
void MailAddressBook::draw() {
    auto &s = *_state;
    if (!s.registered())
        return;
    for (std::size_t i = 0; i < s.rows.size(); ++i) {
        s.backgrounds.button(s.controls[i]->bounds, s.buttons->state(s.controls[i]));
        s.painter.draw(s.rows[i].label);
    }
}
bool MailAddressBook::animating() const {
    const auto &s = *_state;
    const auto elapsed = s.now - s.start;
    return s.registered() && std::ranges::any_of(s.rows, [&](const auto &r) { return elapsed < r.duration; });
}
} // namespace HackerElite
