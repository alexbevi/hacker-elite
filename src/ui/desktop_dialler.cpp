// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/desktop_dialler.h"
#include "app/view_audio.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
struct DesktopDialler::State {
    ButtonManager *buttons;
    const ContentSet *content;
    std::string target, legacyPhase;
    ButtonGroup group, stagedGroup;
    ButtonGroupView view;
    ScriptCancellation cancellation;
    SoundCommandQueue sounds;
    std::string number;
    std::uint32_t last = 0, delay = 0;
    std::optional<std::uint32_t> wait;
    std::optional<std::string> error;
    std::unique_ptr<ScriptProgram> program;
    bool stepping = false;
    bool completed = false, pending = false, cancelled = false, failed = false;

    State(SDL_Renderer &renderer, const Font &font, const Theme &theme, ButtonManager &manager,
          const Resources &resources, const ContentSet &packs, std::string viewTarget, std::string address,
          ScriptCancellation token)
        : buttons(&manager), content(&packs), target(std::move(viewTarget)),
          group(&resources, font), stagedGroup(&resources, font), view(renderer, font, theme),
          cancellation(std::move(token)), number(std::move(address)) {}
    ~State() { retire(); }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    void retire() {
        cancelled = true;
        pending = false;
        program.reset();
        sounds.clear();
        group.remove(*buttons);
    }
    std::vector<ScriptHostFunction> bindings() {
        using enum ScriptKind;
        std::vector<ScriptHostFunction> host{
            ViewAudio::cache(sounds), ViewAudio::play(sounds),
            {"wait", {Integer}, Nil, [this](auto args) -> ScriptValue {
                if (wait) throw std::runtime_error("Only one timer is allowed per step");
                wait = ViewArguments::number(args[0], 0, INT32_MAX - 1);
                return {};
            }},
        };
        stagedGroup.bind(host);
        for (auto &binding : host) {
            binding.call = [this, call = std::move(binding.call)](auto args) {
                if (!stepping) throw std::runtime_error("Desktop dialler step is inactive");
                return call(args);
            };
        }
        return host;
    }
    void open() {
        auto candidate = content->activateView(target, bindings(), {.hostCalls = 768});
        const std::array<std::string, 3> entries{"open", "compose", "handle"};
        candidate->requireExports(entries);
        const auto result = candidate->invoke("open", {}, cancellation);
        if (result == ScriptValue{true}) {
            program = std::move(candidate);
        } else {
            const auto *phase = std::get_if<std::string>(&result);
            if (!phase || phase->empty() || phase->size() > 256)
                throw std::runtime_error("Invalid desktop dialler state");
            legacyPhase = *phase;
        }
        transition(0, true);
    }
    bool step(bool starting) {
        const auto entry = starting ? "compose" : "handle";
        if (program) {
            const std::array<ScriptValue, 1> args{number};
            return std::get<bool>(program->invoke(entry, starting ? std::span<const ScriptValue>{args}
                                                                 : std::span<const ScriptValue>{}, cancellation));
        }
        const std::array<ScriptValue, 2> args{legacyPhase, number};
        legacyPhase = content->invokeView(target, entry, args, bindings());
        if (legacyPhase.size() > 256) throw std::runtime_error("Invalid desktop dialler state");
        return legacyPhase.empty();
    }
    void transition(std::uint32_t now, bool starting) {
        stagedGroup = group;
        wait.reset();
        stepping = true;
        struct EndStep {
            bool &active;
            ~EndStep() { active = false; }
        } end{stepping};
        const bool finished = step(starting);
        if (!stagedGroup.visible() || finished == wait.has_value() || (starting && finished))
            throw std::runtime_error("Invalid desktop dialler state or timer");
        view.prepare(stagedGroup);
        sounds.preparePublication();
        if (stopped()) throw std::runtime_error("Desktop dialler was cancelled during preparation");
        stagedGroup.publish(*buttons);
        group = std::move(stagedGroup);
        sounds.publish();
        last = now;
        delay = wait.value_or(0);
        completed = pending = finished;
    }
    void fail(const std::exception &why) {
        if (failed)
            return;
        failed = true;
        pending = false;
        program.reset();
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
    _state->open();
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
