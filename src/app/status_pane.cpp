// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/status_pane.h"
#include "app/view_audio.h"
#include "app/view_form.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
StatusPane::StatusPane(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                       MessageBox &messages, HudStatusState snapshot, IsCurrent current, std::uint32_t now)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages), _snapshot(std::move(snapshot)),
      _current(std::move(current)), _now(now) {
    if (!_current || !_current()) throw std::runtime_error("Status requires a live booted session");
    _view = compose(_snapshot.ratings, _closeSound);
    if (!_current()) throw std::runtime_error("Status was cancelled during preparation");
}

StatusPane::~StatusPane() { cancel(); }

std::unique_ptr<ViewForm> StatusPane::compose(HudStatusRatings ratings, std::optional<PlaySound> &cue) {
    using enum ScriptKind;
    ViewForm::Model model{"pane.status", "", {}, {}, _now};
    model.numbers = {{"uplink", ratings.uplinkRating}, {"neuromancer", ratings.neuromancerRating}};
    std::vector<ScriptHostFunction> bindings{
        ViewAudio::cue("close_sound", cue),
        {"completed", {Integer}, Boolean, [this](auto args) {
            const auto id = std::get<std::int64_t>(args[0]);
            if (id < 0 || id > UINT32_MAX) throw std::runtime_error("Invalid objective ID");
            return std::ranges::binary_search(_snapshot.completedObjectives, static_cast<std::uint32_t>(id));
        }}
    };
    auto dispatch = [this](ViewForm::Event event) {
        if (!_view || !_current() || _failed || _close || _messages.visible()) return;
        try {
            if (!registered()) throw std::runtime_error("Status registrations changed");
            const auto command = _view->handle(event).command;
            if (!command) return;
            if (command->name != "close" || !command->argument.empty())
                throw std::runtime_error("Invalid Status command");
            _close = true;
        } catch (const std::exception &why) {
            failure(why);
        }
    };
    return std::make_unique<ViewForm>(_renderer, _shared, *_shared.content, _buttons, _messages, std::move(model),
                                      std::move(dispatch), std::move(bindings));
}

bool StatusPane::registered() const {
    return _view && std::ranges::all_of(_view->registrations(), [this](const auto &b) { return _buttons.contains(b); });
}

void StatusPane::preflight(HudStatusRatings ratings) {
    if (!_view || !_current() || _failed) throw std::runtime_error("Status preview is inactive");
    // Roll back even a successful preview. Status retains its entry snapshot until reopened.
    ButtonManager::Replacement preview(_buttons, _view->registrations());
    std::optional<PlaySound> cue;
    compose(ratings, cue);
}

void StatusPane::failure(const std::exception &why) {
    _failed = true;
    _close = false;
    _error = why.what();
    const auto &catalogs = _shared.content->catalogs();
    if (_messages.showError(catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.title"),
                            catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.body"), _now))
        _dialog = _buttons.get("msgbox_title");
}

void StatusPane::update(std::uint32_t now) {
    _now = now;
    if (!_view) return;
    if (!_current()) return cancel();
    if (_failed) return;
    try {
        if (!registered()) throw std::runtime_error("Status registrations changed");
        _view->update(now);
    } catch (const std::exception &why) {
        failure(why);
    }
}

bool StatusPane::animating() const {
    return _view && !_failed && _view->animating();
}

void StatusPane::draw() {
    if (registered() && _current()) _view->draw();
}

std::vector<std::shared_ptr<Button>> StatusPane::registrations() const {
    if (!_view) return {};
    return _view->registrations();
}

bool StatusPane::takeCloseRequest() { return _view && _current() && std::exchange(_close, false); }
std::optional<std::string> StatusPane::takeError() { return std::exchange(_error, {}); }

void StatusPane::cancel() {
    _view.reset();
    if (auto dialog = _dialog.lock(); dialog && _buttons.contains(dialog)) _messages.close();
    _dialog.reset();
}
} // namespace HackerElite
