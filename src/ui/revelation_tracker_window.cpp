// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/revelation_tracker_window.h"
#include "game/game_date.h"
#include "game/game_session.h"

namespace HackerElite {
namespace {
constexpr SDL_Rect panel{56, 116, 334, 244};
constexpr SDL_Rect titleBounds{64, 124, 246, 24};
constexpr SDL_Rect closeBounds{318, 124, 64, 24};
constexpr SDL_Rect bodyBounds{64, 156, 318, 196};
constexpr std::string_view textPrefix = "org.hackerelite.base:revelation-tracker.ui.";
}

CatalogSelection RevelationTrackerWindow::caption(std::string_view key) const {
    return _catalogs.lookup(_locale, std::string(textPrefix) + std::string(key));
}

RevelationTrackerWindow::RevelationTrackerWindow(SDL_Renderer &renderer, const IcuData &data,
                                                 const CatalogSet &catalogs, std::string locale,
                                                 const FontSet &fonts, const Theme &theme, const Resources &resources,
                                                 ButtonManager &buttons, MessageBox &messages, GameSession &session,
                                                 TaskHandle task, std::uint32_t now, bool localized)
    : _catalogs(catalogs), _locale(std::move(locale)), _reference(!localized && _locale == "en"),
      _session(session), _task(task), _listeningUntil(now + 4000 - now % 1000),
      _controls(data, catalogs, fonts, _locale, localized, {&buttons, &messages}),
      _backgrounds(renderer, theme), _painter(renderer, fonts, theme) {
    if (!active()) throw std::logic_error("Revelation Tracker requires a live task and resources");
    ButtonManager::Replacement replacement(buttons, {});
    const auto suffix = " " + std::to_string(task.instance);
    auto background = _controls.add("revelation_tracker_panel" + suffix, panel);
    for (auto action : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
        background->on(action, {});
    const auto button = [&](std::string_view key, SDL_Rect bounds) {
        auto text = prepareRemoteText(data, fonts, caption(key),
                                      RemoteTextStyle::Button, bounds, _reference);
        auto control = _controls.add("revelation_tracker_" + std::string(key) + suffix, bounds);
        control->caption = text.text;
        _labels.emplace_back(std::move(text), control);
        return control;
    };
    button("title", titleBounds)->on(PointerAction::Up, [this](Button &) {
        if (active()) _session.tasks()->select(_task);
    });
    button("close", closeBounds)->on(PointerAction::Up, [this](Button &) { _closeRequested = true; });
    _text = std::make_unique<ScrollText>(renderer, data, fonts, theme, buttons,
        resources, "revelation_tracker_list" + suffix, bodyBounds,
        wrappedTextInput(caption("listening"), _reference),
        ScrollBarText{caption("scroll-up").message.text, caption("scroll-track").message.text,
                      caption("scroll-down").message.text},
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

    auto next = sessionRevelationTrackerReport(*_session.state());
    if (!_listening && next == _displayed) return;

    auto text = caption(!next ? "unknown" : next->hasTrackedAddresses ? "infected" : "clear").message.text;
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
            text += _catalogs.format(_locale, key, arguments).message.text;
        }
    }
    _text->setText({std::move(text), _locale, _reference});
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
