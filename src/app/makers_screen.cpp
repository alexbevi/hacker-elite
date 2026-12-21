// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/makers_screen.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect nameBounds{478, 227, 420, 56};
constexpr std::uint32_t nameInterval = 100;

void check(bool result) {
    if (!result)
        throw std::runtime_error(SDL_GetError());
}
} // namespace

MakersScreen::MakersScreen(SDL_Renderer &renderer, const CatalogLoginData &shared)
    : messages(shared.data, buttons, shared.assets->fonts, shared.content->catalogs(), shared.locale, 1024, 768,
               shared.localized),
      _renderer(renderer), _shared(shared), _painter(renderer, shared.assets->fonts, shared.assets->theme),
      _dialogs(renderer, shared.assets->fonts, shared.assets->theme) {
    const auto catalog = [&](std::string_view key) {
        return shared.content->catalogs().lookup(shared.locale, "org.hackerelite.base:makers." + std::string(key));
    };

    _title = prepare(catalog("title"), RemoteTextStyle::Title, {110, 100, 780, 55});
    _exit = prepare(catalog("exit"), RemoteTextStyle::Button, {750, 613, 148, 42});
    _exitControl = buttons.add("makers_exit", _exit.bounds);
    _exitControl->caption = _exit.text;
    _exitControl->on(PointerAction::Up, [request = std::weak_ptr<bool>(_exitRequested)](Button &) {
        if (auto exit = request.lock())
            *exit = true;
    });

    constexpr std::array memberIds{"delay", "arundel", "morris", "knottenbelt"};
    int y = 218;
    for (const auto *member : memberIds) {
        const auto id = std::string(member);
        auto name = catalog(id + ".name");
        auto label = prepare(name, RemoteTextStyle::Button, {110, y, 310, 48});
        auto detail = prepare(catalog(id + ".detail"), RemoteTextStyle::ClippedBody, {478, 298, 420, 180});
        auto control = buttons.add("makers_" + id, label.bounds);
        control->caption = label.text;
        _members.push_back({std::move(control), std::move(label), std::move(detail), std::move(name)});
        y += 64;
    }
}

RemoteText MakersScreen::prepare(const CatalogSelection &selection, RemoteTextStyle style, SDL_Rect bounds) const {
    return prepareRemoteText(_shared.data, _shared.assets->fonts, selection, style, bounds, false);
}

void MakersScreen::select(std::size_t member, std::uint32_t now) {
    if (_selected == member)
        return;

    _name.emplace(_shared.data, _members[member].name.message.text);
    _selected = member;
    _selectedAt = now;
    _visibleCount = 0;
    _visibleName.reset();
}

void MakersScreen::event(const SDL_Event &event, std::uint32_t now) {
    buttons.event(_renderer, event);
    if (event.type != SDL_EVENT_MOUSE_MOTION)
        return;

    for (std::size_t i = 0; i < _members.size(); ++i) {
        if (buttons.state(_members[i].control) == ButtonState::Highlighted) {
            select(i, now);
            break;
        }
    }
}

void MakersScreen::update(std::uint32_t now) {
    messages.update(now);
    if (!_name || _visibleCount == _name->graphemes() || static_cast<std::int32_t>(now - _selectedAt) < 0)
        return;

    const auto count = std::min<std::size_t>((now - _selectedAt) / nameInterval, _name->graphemes());
    if (count == _visibleCount)
        return;

    auto name = _members[*_selected].name;
    name.message.text = _name->reveal(count);
    _visibleName = prepare(name, RemoteTextStyle::ClippedTitle, nameBounds);
    _visibleCount = count;
}

void MakersScreen::draw() {
    check(SDL_SetRenderClipRect(&_renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(&_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(&_renderer, 13, 21, 32, 255));
    check(SDL_RenderClear(&_renderer));

    const auto panel = [&](SDL_Rect bounds, bool highlighted) {
        const SDL_FRect rectangle{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
        check(SDL_SetRenderDrawColor(&_renderer, 30, highlighted ? 82 : 46, highlighted ? 106 : 62, 255));
        check(SDL_RenderFillRect(&_renderer, &rectangle));
    };
    _painter.draw(_title);
    panel({458, 208, 460, 284}, false);
    for (std::size_t i = 0; i < _members.size(); ++i) {
        const auto &member = _members[i];
        panel(member.label.bounds, _selected == i);
        _painter.draw(member.label);
    }
    if (_selected)
        _painter.draw(_members[*_selected].detail);
    if (_visibleName)
        _painter.draw(*_visibleName);

    panel(_exit.bounds, buttons.state(_exitControl) != ButtonState::Normal);
    _painter.draw(_exit);
    _dialogs.draw(messages);
}

bool MakersScreen::animating() const {
    return messages.animating() || (_name && _visibleCount < _name->graphemes());
}

bool MakersScreen::takeExitRequest() {
    return std::exchange(*_exitRequested, false);
}

} // namespace HackerElite
