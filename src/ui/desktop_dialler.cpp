// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/desktop_dialler.h"
#include "audio/resource_key.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.dialler";
}
struct DesktopDialler::State {
    enum class Progress { None, Display, Complete };
    ButtonManager *buttons;
    PhoneDialler dialler;
    PhoneDiallerView view;
    ScriptCancellation cancellation;
    SoundCommandQueue sounds;
    std::unique_ptr<BehaviorInstance> instance;
    std::optional<PhoneDialler> staged;
    std::optional<std::string> error;
    Progress progress = Progress::None;
    bool invoking = false, starting = false, shown = false;
    bool completed = false, pending = false, cancelled = false, failed = false;

    State(SDL_Renderer &renderer, const Font &font, const Theme &theme, ButtonManager &manager,
          const Resources &resources, ScriptCancellation token)
        : buttons(&manager), dialler(&resources, font), view(renderer, font, theme), cancellation(std::move(token)) {}
    ~State() { retire(); }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    void removeControls() {
        for (const auto &control : dialler._controls)
            buttons->remove(control);
    }
    void retire() {
        cancelled = true;
        pending = false;
        if (instance)
            instance->cancel();
        sounds.clear();
        removeControls();
    }
    void guard() const {
        if (!invoking || stopped() || failed || completed)
            throw std::runtime_error("Desktop dialler hosts require an active exported call");
    }
    PhoneDialler &candidate() {
        guard();
        if (!staged)
            staged = dialler;
        return *staged;
    }
    bool registered() const {
        return std::ranges::all_of(dialler._controls,
                                   [this](const auto &control) { return buttons->contains(control); });
    }
    void invoke(std::string_view operation, std::span<const ScriptValue> args) {
        invoking = true;
        starting = operation == "start";
        shown = false;
        progress = Progress::None;
        struct Invocation {
            State &state;
            ~Invocation() {
                state.invoking = false;
                state.staged.reset();
                state.sounds.discardStaged();
            }
        } invocation{*this};
        instance->invoke(operation, args, cancellation);
        if (stopped())
            throw std::runtime_error("Desktop dialler was cancelled during preparation");
        if (starting && !shown)
            throw std::runtime_error("Desktop dialler start must show a keypad");
        if (staged)
            view.prepare(*staged);
        sounds.preparePublication();
        // Only start creates registrations. Digit updates retain the controls;
        // publish prepares its caption allocation before changing their state.
        std::unique_ptr<ButtonManager::Replacement> registration;
        if (starting)
            registration =
                std::make_unique<ButtonManager::Replacement>(*buttons, std::span<const std::shared_ptr<Button>>{});
        if (staged) {
            staged->publish(*buttons);
            dialler = std::move(*staged);
        }
        if (progress == Progress::Complete) {
            completed = pending = true;
            instance->cancel();
        }
        sounds.publish();
        if (registration)
            registration->commit(ButtonManager::Replacement::Interaction::Retain);
    }
    void fail(const std::exception &why) {
        if (failed)
            return;
        failed = true;
        pending = false;
        instance->cancel();
        sounds.clear();
        error = std::string(behavior) + ": " + why.what();
    }
    bool checkOwnership() {
        if (registered())
            return true;
        fail(std::runtime_error("Desktop dialler registrations changed"));
        removeControls();
        return false;
    }
};
DesktopDialler::DesktopDialler(SDL_Renderer &renderer, const ContentSet &content, const Font &font, const Theme &theme,
                               ButtonManager &buttons, const Resources &resources, std::string number,
                               ScriptCancellation cancellation) {
    if (number.size() > 63 || !std::ranges::all_of(number, [](unsigned char c) { return c >= 32 && c < 127; }))
        throw std::invalid_argument("Desktop dialler number requires at most 63 printable ASCII bytes");
    const auto selected = content.behavior(behavior);
    if (!selected.requirements.contains("desktop-dialler-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 2)
        throw std::runtime_error("Desktop dialler requires desktop-dialler-v1 and transient start/advance exports");
    for (const auto name : {"start", "advance"}) {
        const auto found = selected.declaration.exports.find(name);
        const auto args =
            name == std::string_view("start") ? std::vector{ScriptKind::String} : std::vector{ScriptKind::Integer};
        if (found == selected.declaration.exports.end() || found->second.arguments != args ||
            found->second.result != ScriptKind::Nil)
            throw std::runtime_error("Desktop dialler requires start(string)/advance(integer) -> nil");
    }
    _state = std::make_unique<State>(renderer, font, theme, buttons, resources, std::move(cancellation));
    auto &state = *_state;
    std::vector<ScriptHostFunction> hosts{
        {"show",
         {ScriptKind::Integer, ScriptKind::Integer},
         ScriptKind::Nil,
         [&state](std::span<const ScriptValue> args) -> ScriptValue {
             state.guard();
             if (!state.starting || state.shown)
                 throw std::runtime_error("Desktop dialler show requires start and one keypad");
             const auto x = std::get<std::int64_t>(args[0]), y = std::get<std::int64_t>(args[1]);
             if (x < 10 || y < 10 || x > 4096 || y > 4096)
                 throw std::runtime_error("Desktop dialler origin must be 10..4096");
             state.candidate().show(static_cast<int>(x), static_cast<int>(y));
             state.shown = true;
             return {};
         }},
        {"display",
         {ScriptKind::String, ScriptKind::Integer},
         ScriptKind::Nil,
         [&state](std::span<const ScriptValue> args) -> ScriptValue {
             state.guard();
             const auto digit = std::get<std::int64_t>(args[1]);
             if (state.progress != State::Progress::None || digit < 1 || digit > 9)
                 throw std::runtime_error("Desktop dialler accepts one display or completion and digits 1..9");
             state.candidate().display(std::get<std::string>(args[0]), static_cast<int>(digit));
             state.progress = State::Progress::Display;
             return {};
         }},
        {"complete",
         {},
         ScriptKind::Nil,
         [&state](std::span<const ScriptValue>) -> ScriptValue {
             state.guard();
             if (state.progress != State::Progress::None)
                 throw std::runtime_error("Desktop dialler accepts one display or completion");
             state.progress = State::Progress::Complete;
             return {};
         }},
        {"cache_sound",
         {ScriptKind::String},
         ScriptKind::Nil,
         [&state](std::span<const ScriptValue> args) -> ScriptValue {
             state.guard();
             if (!state.starting)
                 throw std::runtime_error("Desktop dialler cache_sound requires start");
             state.sounds.stage(CacheSound{Detail::audioResourceKey(std::get<std::string>(args[0]))});
             return {};
         }},
        {"play_sound",
         {ScriptKind::String, ScriptKind::Number},
         ScriptKind::Nil,
         [&state](std::span<const ScriptValue> args) -> ScriptValue {
             state.guard();
             const auto gain = std::get<double>(args[1]);
             if (state.progress != State::Progress::Display || !std::isfinite(gain) || gain < 0 || gain > 1)
                 throw std::runtime_error("Desktop dialler sound requires a display and finite gain within 0..1");
             state.sounds.stage(
                 PlaySound{Detail::audioResourceKey(std::get<std::string>(args[0])), static_cast<float>(gain)});
             return {};
         }}};
    state.instance = content.activate(behavior, std::move(hosts), state.cancellation);
    const std::array<ScriptValue, 1> args{std::move(number)};
    state.invoke("start", args);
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
        const std::array<ScriptValue, 1> args{static_cast<std::int64_t>(now)};
        state.invoke("advance", args);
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
