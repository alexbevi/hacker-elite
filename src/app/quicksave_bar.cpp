// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/quicksave_bar.h"
#include "game/game_date_text.h"
#include "ui/message_box.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <utility>

namespace HackerElite {
namespace {
bool readable(const std::optional<QuicksaveInfo> &slot) { return slot && slot->date; }
}
QuicksaveBar::QuicksaveBar(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                           MessageBox &messages, Placement placement)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages), _placement(placement),
      _backgrounds(renderer, shared.assets->theme) {}
QuicksaveBar::~QuicksaveBar() {
    for (const auto &control : _controls)
        if (control) _buttons.remove(control);
}
void QuicksaveBar::setSlots(const QuicksaveSlots &slots) {
    const bool recovery = _placement == Placement::Recovery;
    if (recovery && !std::ranges::any_of(slots, readable)) return;
    const auto &catalogs = _shared.content->catalogs();
    std::array<std::string, QuicksaveSlots{}.size()> tips;
    for (unsigned i = 0; i < slots.size(); ++i) {
        const auto &slot = slots[i];
        MessageArguments arguments{{"slot", std::int64_t(i + 1)}};
        const char *id = "org.hackerelite.base:quicksave.empty";
        if (readable(slot)) {
            id = recovery ? "org.hackerelite.base:quicksave.recover" : "org.hackerelite.base:quicksave.filled";
            using namespace std::chrono;
            const auto day = year_month_day(floor<days>(sys_seconds(seconds(slot->savedAt))));
            std::array<char, 16> date{};
            std::snprintf(date.data(), date.size(), "%04d-%02u-%02u", int(day.year()),
                          unsigned(day.month()), unsigned(day.day()));
            arguments.emplace("game_date", formatGameDate(catalogs, _shared.locale, GameDate(slot->date)).longText.message.text);
            arguments.emplace("saved_date", date.data());
        } else if (slot) id = "org.hackerelite.base:quicksave.damaged";
        tips[i] = catalogs.format(_shared.locale, id, arguments).message.text;
        _buttons.validateTooltip(tips[i]);
    }
    if (!_controls.front()) {
        ButtonManager::Replacement replacement(_buttons, {});
        auto controls = _controls;
        for (unsigned i = 0; i < controls.size(); ++i) {
            const auto prefix = recovery ? "recovery_quicksave " : "hud_quicksave ";
            const auto bounds = SDL_Rect{(recovery ? 892 : 632) + int(i) * 17, recovery ? 736 : 3, 15, 15};
            controls[i] = _buttons.add(prefix + std::to_string(i), bounds);
            controls[i]->on(PointerAction::Up, [this, i, recovery](Button &) {
                if (!_messages.visible() && (!recovery || readable(_slots[i]))) _request = i;
            });
        }
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
        _controls = std::move(controls);
    }
    for (unsigned i = 0; i < slots.size(); ++i) _controls[i]->tooltip.swap(tips[i]);
    _slots = slots;
}
std::optional<unsigned> QuicksaveBar::takeRequest() { return std::exchange(_request, {}); }
std::optional<QuicksaveBar::RecoverySlot> QuicksaveBar::takeRecoveryRequest() {
    const auto slot = takeRequest();
    if (!slot || !readable(_slots[*slot])) return {};
    return RecoverySlot{*slot, *_slots[*slot]};
}
void QuicksaveBar::draw() {
    if (!_controls.front()) return;
    const auto background = _shared.assets->theme.color("Background").rgb();
    for (unsigned i = 0; i < _controls.size(); ++i) {
        const auto &control = _controls[i];
        if (!control || !_buttons.contains(control)) continue;
        _backgrounds.button(control->bounds, _buttons.state(control));
        if (_slots[i] && (_placement == Placement::Desktop || readable(_slots[i]))) continue;
        const auto &bounds = control->bounds;
        const SDL_FRect inside{float(bounds.x + 2), float(bounds.y + 2), float(bounds.w - 4), float(bounds.h - 4)};
        if (!SDL_SetRenderDrawColor(&_renderer, background.r, background.g, background.b, 255) ||
            !SDL_RenderFillRect(&_renderer, &inside))
            throw std::runtime_error(SDL_GetError());
    }
}
}
