// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/desktop_dialler.h"
#include "app/view_audio.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
struct DesktopDialler::State {
    ButtonManager *buttons;
    const ContentSet *content;
    std::string target, phase;
    ButtonGroup group;
    ButtonGroupView view;
    ScriptCancellation cancellation;
    SoundCommandQueue sounds;
    std::string number;
    std::uint32_t last = 0, delay = 0;
    std::optional<std::string> error;
    bool completed = false, pending = false, cancelled = false, failed = false;

    State(SDL_Renderer &renderer, const Font &font, const Theme &theme, ButtonManager &manager,
          const Resources &resources, const ContentSet &packs, std::string viewTarget, std::string address,
          ScriptCancellation token)
        : buttons(&manager), content(&packs), target(std::move(viewTarget)),
          group(&resources, font), view(renderer, font, theme), cancellation(std::move(token)), number(std::move(address)) {}
    ~State() { retire(); }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    void retire() {
        cancelled = true;
        pending = false;
        sounds.clear();
        group.remove(*buttons);
    }
    void transition(std::uint32_t now, bool starting) {
        using enum ScriptKind;
        auto candidate = group;
        std::optional<std::uint32_t> wait;
        std::vector<ScriptHostFunction> host{
            ViewAudio::cache(sounds), ViewAudio::play(sounds),
            {"wait", {Integer}, Nil, [&](std::span<const ScriptValue> args) -> ScriptValue {
                if (wait) throw std::runtime_error("Only one timer is allowed per step");
                wait = ViewArguments::number(args[0], 0, INT32_MAX - 1);
                return {};
            }},
        };
        candidate.bind(host);
        const std::array<ScriptValue, 2> args{phase, number};
        auto next = content->invokeView(target, starting ? "compose" : "handle", args, std::move(host));
        if (!candidate.visible() || next.size() > 256 || next.empty() == wait.has_value() || (starting && !wait))
            throw std::runtime_error("Invalid desktop dialler state or timer");
        view.prepare(candidate);
        sounds.preparePublication();
        if (stopped()) throw std::runtime_error("Desktop dialler was cancelled during preparation");
        candidate.publish(*buttons);
        group = std::move(candidate);
        sounds.publish();
        phase = std::move(next);
        last = now;
        delay = wait.value_or(0);
        completed = pending = phase.empty();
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
        if (group.registered(*buttons))
            return true;
        fail(std::runtime_error("Desktop dialler registrations changed"));
        group.remove(*buttons);
        return false;
    }
};
DesktopDialler::DesktopDialler(SDL_Renderer &renderer, const Font &font, const Theme &theme,
                               ButtonManager &buttons, const Resources &resources, const ContentSet &content,
                               std::string viewTarget, std::string number, ScriptCancellation cancellation) {
    if (number.size() > 63 || !std::ranges::all_of(number, [](unsigned char c) { return c >= 32 && c < 127; }))
        throw std::invalid_argument("Desktop dialler number requires at most 63 printable ASCII bytes");
    _state = std::make_unique<State>(renderer, font, theme, buttons, resources, content, std::move(viewTarget),
                                     std::move(number), std::move(cancellation));
    auto &state = *_state;
    state.phase = content.invokeView(state.target, "open", {}, {});
    if (state.phase.empty() || state.phase.size() > 256) throw std::runtime_error("Invalid desktop dialler state");
    state.transition(0, true);
}
std::vector<std::shared_ptr<Button>> DesktopDialler::registrations() const {
    return _state->group.registrations();
}
void DesktopDialler::raise() noexcept {
    _state->group.raise(*_state->buttons);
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
    if (!running || now - state.last <= state.delay)
        return;
    try {
        state.transition(now, false);
    } catch (const std::exception &why) {
        state.fail(why);
    }
}
void DesktopDialler::draw() {
    if (_state->stopped())
        _state->retire();
    else
        _state->view.draw(_state->group, *_state->buttons);
}
bool DesktopDialler::active() const { return !_state->stopped() && !_state->failed && !_state->completed; }
bool DesktopDialler::completionPending() {
    if (_state->stopped())
        _state->retire();
    if (_state->pending)
        _state->checkOwnership();
    return _state->pending;
}
bool DesktopDialler::takeCompletion() {
    if (!completionPending()) return false;
    _state->pending = false;
    return true;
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
