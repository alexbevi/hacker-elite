// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/agent_directory_window.h"
#include "game/game_session.h"
#include <algorithm>

namespace HackerElite {
namespace {
constexpr SDL_Rect panel{270, 136, 460, 270};
constexpr SDL_Rect hidden{-100, -100, 0, 0};
constexpr SDL_Rect previousPage{285, 374, 112, 24}, nextPage{411, 374, 112, 24};

SDL_Rect cellBounds(std::size_t row, std::size_t column) {
    return column == 0 ? SDL_Rect{285, 196 + 22 * int(row), 180, 22}
                       : SDL_Rect{477, 196 + 22 * int(row), 230, 22};
}
}

AgentDirectoryWindow::AgentDirectoryWindow(SDL_Renderer &renderer, const IcuData &data, const CatalogSet &catalogs,
                                           const std::string &locale, const FontSet &fonts, const Theme &theme,
                                           ButtonManager &buttons, MessageBox &messages, GameSession &session,
                                           TaskHandle task, bool localized)
    : _renderer(renderer), _session(session), _task(task),
      _controls(data, catalogs, fonts, locale, localized, {&buttons, &messages}),
      _backgrounds(renderer, theme), _painter(renderer, fonts, theme) {
    const auto *directory = session.agentDirectory(task);
    if (!directory) throw std::logic_error("Agent directory is unavailable");
    ButtonManager::Replacement replacement(buttons, {});
    const auto suffix = " " + std::to_string(task.instance);
    auto overlay = _controls.add("agent_directory_panel" + suffix, panel);
    for (auto action : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
        overlay->on(action, {});

    const auto message = [&](std::string_view key) {
        return catalogs.lookup(locale, "org.hackerelite.base:agent-directory.ui." + std::string(key));
    };
    const auto prepare = [&](const CatalogSelection &value, RemoteTextStyle style, SDL_Rect bounds) {
        return prepareRemoteText(data, fonts, value, style, bounds, !localized && locale == "en");
    };
    const auto label = [&](std::string_view key, SDL_Rect bounds) {
        auto text = prepare(message(key), RemoteTextStyle::Button, bounds);
        auto button = _controls.add("agent_directory_" + std::string(key) + suffix, bounds);
        button->caption = text.text;
        _labels.emplace_back(std::move(text), button);
        return button;
    };
    label("title", {285, 142, 325, 25});
    label("handle", {285, 170, 180, 22});
    label("identity", {477, 170, 230, 22});
    _previous = label("previous", previousPage);
    _previous->on(PointerAction::Up, [this](Button &) {
        if (active() && _offset >= pageSize) { _offset -= pageSize; updatePage(); }
    });
    _next = label("next", nextPage);
    _next->on(PointerAction::Up, [this](Button &) {
        if (active() && _offset + pageSize < _rows.size()) { _offset += pageSize; updatePage(); }
    });
    label("close", {599, 374, 108, 24})->on(PointerAction::Up, [this](Button &) { _closeRequested = true; });

    const auto concealed = message("concealed");
    const auto encrypted = message("encrypted");
    for (const auto &row : *directory) {
        auto handle = concealed;
        handle.message.text = row.handle;
        auto identity = row.encrypted ? encrypted : concealed;
        if (row.name) identity.message.text = *row.name;
        const auto slot = _rows.size() % pageSize;
        _rows.push_back({
            prepare(handle, RemoteTextStyle::ClippedText, cellBounds(slot, 0)),
            prepare(identity, RemoteTextStyle::ClippedText, cellBounds(slot, 1))
        });
    }
    for (std::size_t i = 0; i < pageSize; ++i)
        for (std::size_t j = 0; j < _cells[i].size(); ++j)
            _cells[i][j] = _controls.add("agent_directory_row " + std::to_string(i) + " " + std::to_string(j) + suffix,
                                         cellBounds(i, j));
    updatePage();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

bool AgentDirectoryWindow::active() const { return _session.agentDirectory(_task); }

void AgentDirectoryWindow::updatePage() {
    for (std::size_t i = 0; i < pageSize; ++i)
        for (std::size_t j = 0; j < _cells[i].size(); ++j) {
            const auto *text = _offset + i < _rows.size() ? &_rows[_offset + i][j] : nullptr;
            _cells[i][j]->bounds = text ? text->bounds : hidden;
            _cells[i][j]->caption = text ? text->text : "";
        }
    _previous->bounds = _offset ? previousPage : hidden;
    _next->bounds = _offset + pageSize < _rows.size() ? nextPage : hidden;
}

void AgentDirectoryWindow::update() {
    if (_closeRequested && active()) _session.tasks()->remove(_task, TaskRetirement::Closed);
}

void AgentDirectoryWindow::draw() {
    if (!active()) return;
    SDL_Rect clip{};
    const bool clipped = SDL_RenderClipEnabled(&_renderer);
    if (!SDL_GetRenderClipRect(&_renderer, &clip))
        throw std::runtime_error(SDL_GetError());
    struct Restore {
        SDL_Renderer &renderer;
        const SDL_Rect *clip;
        ~Restore() { SDL_SetRenderClipRect(&renderer, clip); }
    } restore{_renderer, clipped ? &clip : nullptr};
    if (!SDL_SetRenderClipRect(&_renderer, &panel)) throw std::runtime_error(SDL_GetError());
    _backgrounds.panel(panel);
    for (const auto &[text, button] : _labels) {
        if (button->bounds.w == 0) continue;
        _backgrounds.button(text.bounds, _controls.buttons().state(button));
        _painter.draw(text);
    }
    for (std::size_t i = _offset; i < std::min(_offset + pageSize, _rows.size()); ++i)
        for (const auto &text : _rows[i]) {
            if (!SDL_SetRenderClipRect(&_renderer, &text.bounds))
                throw std::runtime_error(SDL_GetError());
            _painter.draw(text);
        }
}

void AgentDirectoryWindow::raise() {
    if (active())
        for (const auto &button : _controls.registrations()) _controls.buttons().bringToFront(button->id());
}
} // namespace HackerElite
