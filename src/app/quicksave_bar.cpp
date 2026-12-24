// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/quicksave_bar.h"
#include "app/game_entry.h"
#include "app/view_list.h"
#include "game/game_date_text.h"
#include <chrono>
#include <utility>

namespace HackerElite {
namespace {
std::int64_t metadata(const std::optional<QuicksaveInfo> &slot, std::string_view field) {
    if (field == "present") return slot.has_value();
    if (field == "date") return slot ? slot->date : 0;
    using namespace std::chrono;
    const auto day = year_month_day(floor<days>(sys_seconds(seconds(slot.value().savedAt))));
    if (field == "year") return int(day.year());
    if (field == "month") return unsigned(day.month());
    if (field == "day") return unsigned(day.day());
    throw std::runtime_error("Unknown quicksave field");
}
}

struct QuicksaveBar::Display {
    GameEntry::Form form;
    QuicksaveSlots slots;
    std::unique_ptr<ViewList> view;
    std::string action;

    Display(const ContentSet &content, const QuicksaveSlots &snapshot)
        : form(content, "quicksaves", "slots", "Quicksave widget"), slots(snapshot) {}
};

QuicksaveBar::QuicksaveBar(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                           MessageBox &messages, Placement placement)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages), _placement(placement) {}
QuicksaveBar::~QuicksaveBar() = default;

void QuicksaveBar::setSlots(const QuicksaveSlots &slots) {
    replace(*_shared.content, slots, SDL_GetTicks());
}

void QuicksaveBar::reload(const ContentSet &content, std::uint32_t now, const std::function<void()> &reloadPage) {
    if (!_display) return reloadPage();
    replace(content, _display->slots, now, reloadPage);
}

void QuicksaveBar::replace(const ContentSet &content, const QuicksaveSlots &slots, std::uint32_t now,
                           const std::function<void()> &reloadPage) {
    using Controls = std::span<const std::shared_ptr<Button>>;
    ButtonManager::Replacement replacement(_buttons, _display ? Controls(_display->view->registrations()) : Controls{});
    auto next = std::make_shared<Display>(content, slots);
    next->view = std::make_unique<ViewList>(_renderer, ViewSource(_shared, content), _buttons, _messages,
        next->form.target, [this, weak = std::weak_ptr(next)](const std::string &action, int) {
            if (auto display = weak.lock(); display && !_messages.visible()) display->action = action;
        });

    ViewList::Model model{int(slots.size()), false, false, {}, {}};
    model.layout = ViewList::Layout::Form;
    model.allowEmpty = true;
    model.extra = {_placement == Placement::Recovery};
    model.number = [&](int row, std::string_view field) { return metadata(slots.at(row - 1), field); };
    model.cell = [&](int row, std::string_view field) {
        const auto &slot = slots.at(row - 1);
        if (field != "game_date" || !slot || !slot->date) throw std::runtime_error("Invalid quicksave date");
        return formatGameDate(content.catalogs(), _shared.locale, GameDate(slot->date)).longText;
    };
    next->view->compose(next->form.page, "", model, now);
    if (reloadPage) reloadPage();
    _display = std::move(next);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

std::optional<unsigned> QuicksaveBar::takeRequest() {
    if (!_display || _display->action.empty()) return {};
    auto action = std::exchange(_display->action, {});
    try {
        auto command = _display->form.dispatch({"action", action}, _placement == Placement::Recovery).command;
        if (!command) return {};
        const auto &index = command->argument;
        if (command->name != "select" || index.size() != 1 || index.front() < '1' ||
            index.front() > '0' + int(_display->slots.size()))
            throw std::runtime_error("Invalid quicksave selection");
        return unsigned(index.front() - '1');
    } catch (const std::exception &) {
        _display->view->showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", SDL_GetTicks());
        return {};
    }
}

std::optional<QuicksaveBar::RecoverySlot> QuicksaveBar::takeRecoveryRequest() {
    const auto slot = takeRequest();
    if (!slot) return {};
    const auto &info = _display->slots.at(*slot);
    if (!info || !info->date) return {};
    return RecoverySlot{*slot, *info};
}

void QuicksaveBar::draw() {
    if (_display) _display->view->draw();
}
}
