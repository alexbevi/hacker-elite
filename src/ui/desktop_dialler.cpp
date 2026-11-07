// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/desktop_dialler.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
struct DesktopDialler::State {
    ButtonManager *buttons;
    PhoneDialler dialler;
    PhoneDiallerView view;
    ScriptCancellation cancellation;
    SoundCommandQueue sounds;
    std::string number;
    std::size_t index = 0;
    std::uint32_t last = 0;
    std::optional<std::string> error;
    bool completed = false, pending = false, cancelled = false, failed = false;

    State(SDL_Renderer &renderer, const Font &font, const Theme &theme, ButtonManager &manager,
          const Resources &resources, std::string target, ScriptCancellation token)
        : buttons(&manager), dialler(&resources, font), view(renderer, font, theme), cancellation(std::move(token)),
          number(std::move(target)) {}
    ~State() { retire(); }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    void removeControls() {
        for (const auto &control : dialler._controls)
            buttons->remove(control);
    }
    void retire() {
        cancelled = true;
        pending = false;
        sounds.clear();
        removeControls();
    }
    bool registered() const {
        return std::ranges::all_of(dialler._controls,
                                   [this](const auto &control) { return buttons->contains(control); });
    }
    void publish(PhoneDialler candidate, bool starting = false) {
        view.prepare(candidate);
        sounds.preparePublication();
        if (stopped())
            throw std::runtime_error("Desktop dialler was cancelled during preparation");
        // Only start creates registrations. Digit updates retain the controls;
        // publish prepares its caption allocation before changing their state.
        std::unique_ptr<ButtonManager::Replacement> registration;
        if (starting)
            registration =
                std::make_unique<ButtonManager::Replacement>(*buttons, std::span<const std::shared_ptr<Button>>{});
        candidate.publish(*buttons);
        dialler = std::move(candidate);
        sounds.publish();
        if (registration)
            registration->commit(ButtonManager::Replacement::Interaction::Retain);
    }
    void advance(std::uint32_t now) {
        if (now - last <= 109)
            return;
        if (index == number.size()) {
            completed = pending = true;
        } else {
            auto next = index;
            char digit;
            do {
                digit = number[next++];
            } while ((digit < '1' || digit > '9') && next < number.size());
            if (digit >= '1' && digit <= '9') {
                auto candidate = dialler;
                candidate.display(number.substr(0, next), digit - '0');
                sounds.stage(PlaySound{std::string("sounds/") + digit + ".wav", 0.25f});
                publish(std::move(candidate));
            }
            index = next;
        }
        last = now;
    }
    void fail(const std::exception &why) {
        if (failed)
            return;
        failed = true;
        pending = false;
        sounds.clear();
        error = std::string("Desktop dialler: ") + why.what();
    }
    bool checkOwnership() {
        if (registered())
            return true;
        fail(std::runtime_error("Desktop dialler registrations changed"));
        removeControls();
        return false;
    }
};
DesktopDialler::DesktopDialler(SDL_Renderer &renderer, const Font &font, const Theme &theme,
                               ButtonManager &buttons, const Resources &resources, std::string number,
                               ScriptCancellation cancellation) {
    if (number.size() > 63 || !std::ranges::all_of(number, [](unsigned char c) { return c >= 32 && c < 127; }))
        throw std::invalid_argument("Desktop dialler number requires at most 63 printable ASCII bytes");
    _state = std::make_unique<State>(renderer, font, theme, buttons, resources, std::move(number), std::move(cancellation));
    auto &state = *_state;
    for (unsigned digit = 1; digit <= 9; ++digit)
        state.sounds.stage(CacheSound{"sounds/" + std::to_string(digit) + ".wav"});
    auto candidate = state.dialler;
    candidate.show(100, 100);
    state.publish(std::move(candidate), true);
}
std::vector<std::shared_ptr<Button>> DesktopDialler::registrations() const {
    return {_state->dialler._controls.begin(), _state->dialler._controls.end()};
}
void DesktopDialler::raise() noexcept {
    for (const auto &control : _state->dialler._controls)
        if (control && _state->buttons->contains(control))
            _state->buttons->bringToFront(control->id());
}
DesktopDialler::~DesktopDialler() = default;
void DesktopDialler::update(std::uint32_t now, bool running) {
    auto &state = *_state;
    if (state.stopped()) {
        state.retire();
        return;
    }
    if (state.failed || state.completed)
        return;
    if (!state.checkOwnership())
        return;
    if (!running)
        return;
    try {
        state.advance(now);
    } catch (const std::exception &why) {
        state.fail(why);
    }
}
void DesktopDialler::draw() {
    if (_state->stopped())
        _state->retire();
    else
        _state->view.draw(_state->dialler, *_state->buttons);
}
bool DesktopDialler::active() const { return !_state->stopped() && !_state->failed && !_state->completed; }
bool DesktopDialler::takeCompletion() {
    if (_state->stopped())
        _state->retire();
    if (_state->pending)
        _state->checkOwnership();
    return std::exchange(_state->pending, false);
}
std::vector<SoundCommand> DesktopDialler::takeSoundCommands() {
    if (_state->stopped() || _state->failed) {
        _state->sounds.clear();
        return {};
    }
    return _state->sounds.take();
}
std::optional<std::string> DesktopDialler::takeError() { return std::exchange(_state->error, {}); }
void DesktopDialler::cancel() { _state->retire(); }
} // namespace HackerElite
