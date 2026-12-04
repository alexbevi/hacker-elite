// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/revelation_tracker_window.h"
#include "app/catalog_login_options.h"
#include "game/game_date.h"
#include "game/game_session.h"

namespace HackerElite {
namespace {
constexpr SDL_Rect panel{56, 116, 334, 244};
constexpr SDL_Rect titleBounds{64, 124, 246, 24};
constexpr SDL_Rect closeBounds{318, 124, 64, 24};
constexpr SDL_Rect bodyBounds{64, 156, 318, 196};
constexpr std::string_view textPrefix = "org.hackerelite.base:revelation-tracker.ui.";

CatalogSelection caption(const CatalogLoginData &shared, std::string_view key) {
    return shared.content->catalogs().lookup(shared.locale, std::string(textPrefix) + std::string(key));
}
}

RevelationTrackerWindow::RevelationTrackerWindow(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                                 ButtonManager &buttons, MessageBox &messages, GameSession &session,
                                                 TaskHandle task, std::uint32_t now)
    : _shared(shared), _session(session), _task(task), _listeningUntil(now + 4000 - now % 1000),
      _controls(shared.data, shared.content->catalogs(), shared.assets->fonts, shared.locale, shared.localized,
                {&buttons, &messages}),
      _backgrounds(renderer, shared.assets->theme), _painter(renderer, shared.assets->fonts, shared.assets->theme) {
    if (!active() || !shared.resources) throw std::logic_error("Revelation Tracker requires a live task and resources");
    ButtonManager::Replacement replacement(buttons, {});
    const auto suffix = " " + std::to_string(task.instance);
    auto background = _controls.add("revelation_tracker_panel" + suffix, panel);
    for (auto action : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
        background->on(action, {});
    const bool reference = !shared.localized && shared.locale == "en";
    const auto button = [&](std::string_view key, SDL_Rect bounds) {
        auto text = prepareRemoteText(shared.data, shared.assets->fonts, caption(shared, key),
                                      RemoteTextStyle::Button, bounds, reference);
        auto control = _controls.add("revelation_tracker_" + std::string(key) + suffix, bounds);
        control->caption = text.text;
        _labels.emplace_back(std::move(text), control);
        return control;
    };
    button("title", titleBounds)->on(PointerAction::Up, [this](Button &) {
        if (active()) _session.tasks()->select(_task);
    });
    button("close", closeBounds)->on(PointerAction::Up, [this](Button &) { _closeRequested = true; });
    _text = std::make_unique<ScrollText>(renderer, shared.data, shared.assets->fonts, shared.assets->theme, buttons,
        *shared.resources, "revelation_tracker_list" + suffix, bodyBounds,
        wrappedTextInput(caption(shared, "listening"), reference),
        ScrollBarText{caption(shared, "scroll-up").message.text, caption(shared, "scroll-track").message.text,
                      caption(shared, "scroll-down").message.text},
        ScrollTextOptions{.panelBackground = true});
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

bool RevelationTrackerWindow::active() const { return _session.revelationTracker(_task); }
void RevelationTrackerWindow::event(const SDL_Event &event) {
    if (active()) _text->event(event);
}

void RevelationTrackerWindow::update(std::uint32_t now) {
    if (!active()) return;
    if (_closeRequested) {
        _session.tasks()->remove(_task, TaskRetirement::Closed);
        return;
    }
    if (_listening && now - _listeningUntil >= 0x80000000u) return;

    const auto &state = *_session.state();
    std::optional<Report> next;
    if (state.plotInfections) {
        next.emplace();
        next->hasTrackedAddresses = !state.plotInfections->empty();
        next->infections.reserve(state.plotInfections->size());
        for (const auto &address : *state.plotInfections) {
            const auto *computer = state.findComputer(address);
            if (computer && computer->revelationVersion > 0.0f)
                next->infections.push_back({address, computer->revelationDate});
        }
    }
    if (!_listening && next == _displayed) return;

    const auto &catalogs = _shared.content->catalogs();
    auto text = caption(_shared, !next ? "unknown" : next->hasTrackedAddresses ? "infected" : "clear").message.text;
    if (next) {
        for (const auto &infection : next->infections) {
            MessageArguments arguments{{"address", infection.address}};
            std::string key(textPrefix);
            if (infection.date) {
                const auto time = GameDate(*infection.date).fields();
                arguments.emplace("hour", std::to_string(time.hour));
                arguments.emplace("minute", std::to_string(time.minute));
                key += "entry";
            } else {
                key += "entry-undated";
            }
            text += '\n';
            text += catalogs.format(_shared.locale, key, arguments).message.text;
        }
    }
    _text->setText({std::move(text), _shared.locale, !_shared.localized && _shared.locale == "en"});
    if (!next || next->infections.empty()) _text->scrollToTop();
    _displayed = std::move(next);
    _listening = false;
}

void RevelationTrackerWindow::draw() {
    if (!active()) return;
    _backgrounds.panel(panel);
    for (const auto &[text, button] : _labels) {
        _backgrounds.button(text.bounds, _controls.buttons().state(button));
        _painter.draw(text);
    }
    _text->draw();
}
void RevelationTrackerWindow::raise() {
    if (!active()) return;
    for (const auto &button : _controls.registrations()) _controls.buttons().bringToFront(button->id());
    for (const auto &button : _text->registrations()) _controls.buttons().bringToFront(button->id());
}
} // namespace HackerElite
