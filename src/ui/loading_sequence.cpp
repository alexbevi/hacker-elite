// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/loading_sequence.h"
#include "ui/profile_feedback.h"
#include "app/view_arguments.h"
#include "ui/sequence_panel.h"
#include "app/view_audio.h"
#include "app/game_entry.h"

#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect statusBounds{654, 738, 370, 20};
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
} // namespace

struct LoadingSequence::Control {
    RemoteText label;
    std::string tooltip, action;
};

struct LoadingSequence::State {
    struct RetryControls { Control completion, startup; };
    struct Timer { std::uint32_t start, delay; };
    const char *operation;
    std::uint32_t preparedAt, paused = 0;
    bool mac;
    std::string view, phase;
    struct Caption { CatalogSelection message; std::uint32_t duration; RemoteText full; };
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    const char *statusId;
    std::string locale;
    bool reference;
    ButtonManager *buttons;
    MessageBox *messages;
    ScriptCancellation cancellation;
    CaptionReveal caption;
    LoadingScene scene;
    SequencePanel panel;
    PhoneDialler dialler;
    std::optional<Timer> timer;
    SoundCommandQueue sounds;
    std::optional<CatalogSelection> selected;
    std::optional<RemoteText> target, shown;
    std::optional<std::string> error;
    std::string controlsView;
    Control back;
    std::optional<RetryControls> retries;
    bool completionFailed = false, completionRetry = false, completed = false;
    bool cancelled = false, failed = false, returning = false;
    bool completion = false;

    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, std::string language,
          bool force, ButtonManager &controls, MessageBox &dialogs, ScriptCancellation token, const Resources *resources, ResourceVariant variant,
          const char *route, const char *status, std::uint32_t now)
        : operation(route), preparedAt(now), mac(variant == ResourceVariant::MacOS), data(runtime), content(&packs), fonts(&faces), statusId(status), locale(std::move(language)), reference(!force && locale == "en"),
          buttons(&controls), messages(&dialogs), cancellation(std::move(token)), caption(runtime), scene(resources), dialler(resources, faces.get(FontRole::Small)) {}
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    RemoteText prepareStatus(const CatalogSelection &message) const {
        const bool legacy = reference && message.provider == "hacker-elite" && message.message.locale == "en"
            && std::all_of(message.message.text.begin(), message.message.text.end(), [](unsigned char c) { return c < 128; });
        if (!legacy)
            return prepareRemoteText(data, *fonts, message, RemoteTextStyle::Text, {10, 738, 1004, 20}, false);
        return prepareRemoteText(data, *fonts, message, RemoteTextStyle::PanelText, statusBounds, true);
    }

    Control prepareControl(std::string_view method, const std::string &argument) const {
        using enum ScriptKind;
        using namespace ViewArguments;
        std::optional<Control> result;
        const std::array<ScriptValue, 1> args{argument};
        auto action = content->invokeView(controlsView, method, args, {
            {"button", {String, String, Integer, Integer, Integer, Integer}, Nil,
             [&](std::span<const ScriptValue> values) -> ScriptValue {
                if (result) throw std::runtime_error("Duplicate loading button");
                const auto bounds = region(values.subspan(2));
                const auto label = content->viewText(controlsView, locale, string(values[0]));
                auto tip = content->viewText(controlsView, locale, string(values[1])).message.text;
                buttons->validateTooltip(tip);
                result = Control{prepareRemoteText(data, *fonts, label, RemoteTextStyle::Button, bounds, reference),
                                 std::move(tip), {}};
                return {};
            }},
        });
        if (!result || !scriptIdentifier(action)) throw std::runtime_error("Expected a loading button and action");
        result->action = std::move(action);
        return std::move(*result);
    }

    const Control &retry() const { return completed ? retries->startup : retries->completion; }

    void input(const Engine::Input &event, bool repeated = false) {
        if (stopped()) return;
        try {
            std::string stage = "running";
            if (completionFailed) stage = completed ? "startup" : "completion";
            const std::array<ScriptValue, 6> args{stage, event.kind, event.key, event.x, event.y, repeated};
            const auto action = content->invokeView(controlsView, "handle", args, {});
            if (action == "return") returning = true;
            else if (action == "retry" && completionFailed) completionRetry = true;
            else if (!action.empty()) throw std::runtime_error("Unavailable loading action");
        } catch (const std::exception &failure) {
            error = failure.what();
        }
    }

    void reject(const std::exception &failure, std::uint32_t now) {
        sounds.clear();
        timer.reset(); caption.cancel(); scene.cancel(); panel.stop();
        if (stopped()) return;
        failed = true; error = failure.what();
        messages->showError(content->catalogs().lookup(locale, "hacker-elite:ui.action.failed.title"),
            content->catalogs().lookup(locale, "hacker-elite:ui.action.failed.body"), now);
    }
    struct Frame {
        State &owner;
        std::uint32_t now;
        std::optional<LoadingScene> scene;
        std::optional<SequencePanel> panel;
        std::optional<PhoneDialler> keypad;
        std::optional<Caption> caption;
        std::optional<Timer> timer;
        bool finished = false;

        Frame(State &state, std::uint32_t ticks) : owner(state), now(ticks - state.paused) {}

        SequencePanel &controls() {
            if (!panel) panel = owner.panel;
            return *panel;
        }

        CatalogSelection lookup(std::string_view key, const MessageArguments &args = {}) const {
            return owner.content->viewText(owner.view, owner.locale, key, args);
        }

        RemoteText prepare(const CatalogSelection &message, SDL_Rect bounds) const {
            return prepareRemoteText(owner.data, *owner.fonts, message, RemoteTextStyle::Text, bounds, owner.reference);
        }

        LoadingScene &art() {
            if (!scene) scene = owner.scene;
            return *scene;
        }

        PhoneDialler &keys() {
            if (!keypad) keypad = owner.dialler;
            return *keypad;
        }

        std::vector<ScriptHostFunction> bindings() {
            using Args = std::span<const ScriptValue>;
            using enum ScriptKind;
            using namespace ViewArguments;
            return {
                ViewAudio::cache(owner.sounds),
                ViewAudio::play(owner.sounds),
                {"label", {String, String, Integer, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                    auto bounds = region(a.subspan(2));
                    const auto &key = string(a[1]);
                    if (key.empty() || key == " ")
                        controls().add(string(a[0]), {key, RemoteTextStyle::Text, FontRole::Small, bounds, true, {key}, {}});
                    else
                        controls().add(string(a[0]), prepare(lookup(key), bounds));
                    return {};
                }},
                {"set_label", {String, String}, Nil, [this](Args a) -> ScriptValue {
                    auto &label = controls().label(string(a[0]));
                    label.text = prepare(lookup(string(a[1])), label.text.bounds);
                    return {};
                }},
                {"format_label", {String, String, String, Integer, Boolean}, Nil, [this](Args a) -> ScriptValue {
                    auto &label = controls().label(string(a[0]));
                    auto message = lookup(string(a[1]), {{string(a[2]), std::get<std::int64_t>(a[3])}});
                    if (std::get<bool>(a[4])) {
                        owner.buttons->validateTooltip(message.message.text);
                        label.tooltip = std::move(message.message.text);
                    } else {
                        label.text = prepare(message, label.text.bounds);
                    }
                    return {};
                }},
                {"progress", {String, String, Integer, Integer, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                    auto tooltip = lookup(string(a[1])).message.text;
                    owner.buttons->validateTooltip(tooltip);
                    controls().progress(string(a[0]), std::move(tooltip), region(a.subspan(2)), number(a[6], 1, INT32_MAX));
                    return {};
                }},
                {"width", {String}, Integer, [this](Args a) -> ScriptValue {
                    return controls().width(string(a[0]));
                }},
                {"clear_panel", {}, Nil, [this](Args) -> ScriptValue {
                    panel.emplace();
                    return {};
                }},
                {"show_panel", {Boolean}, Nil, [this](Args a) -> ScriptValue {
                    controls().visible(std::get<bool>(a[0]));
                    return {};
                }},
                {"wait", {Integer}, Nil, [this](Args a) -> ScriptValue {
                    if (timer) throw std::runtime_error("Only one timer is allowed per step");
                    timer = Timer{now, static_cast<std::uint32_t>(number(a[0], 0, INT32_MAX - 1))};
                    return {};
                }},
                {"finish", {}, Nil, [this](Args) -> ScriptValue {
                    if (finished) throw std::runtime_error("Duplicate completion");
                    finished = true;
                    return {};
                }},
                {"caption", {String, Integer}, Nil, [this](Args a) -> ScriptValue {
                    if (!owner.statusId) throw std::runtime_error("Sequence has no status caption");
                    if (caption) throw std::runtime_error("Only one caption is allowed per step");
                    auto message = lookup(string(a[0]));
                    auto full = owner.prepareStatus(message);
                    caption = Caption{std::move(message), static_cast<std::uint32_t>(number(a[1], 1, INT32_MAX)),
                                      std::move(full)};
                    return {};
                }},
                {"preload_image", {String}, Nil, [this](Args a) -> ScriptValue {
                    art().preload(string(a[0]));
                    return {};
                }},
                {"image", {String, String, Integer, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                    art().image(string(a[0]), string(a[1]), region(a.subspan(2)));
                    return {};
                }},
                {"link", {String, Integer, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                    art().link(string(a[0]), region(a.subspan(1)));
                    return {};
                }},
                {"diagonal", {String, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                    art().diagonal(string(a[0]), number(a[1], 0, 4096), number(a[2], 0, 4096), number(a[3], 3, 2048));
                    return {};
                }},
                {"bound", {String, String}, Integer, [this](Args a) -> ScriptValue {
                    const auto rect = art().bounds(string(a[0]));
                    const auto &field = string(a[1]);
                    if (field == "x") return rect.x;
                    if (field == "y") return rect.y;
                    if (field == "w") return rect.w;
                    if (field == "h") return rect.h;
                    throw std::runtime_error("Invalid bounds field");
                }},
                {"move", {String, Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                    art().move(string(a[0]), number(a[1], 0, 4096), number(a[2], 0, 4096), now, number(a[3], 1, INT32_MAX));
                    return {};
                }},
                {"remove", {String}, Nil, [this](Args a) -> ScriptValue {
                    art().remove(string(a[0]));
                    return {};
                }},
                {"send_back", {String}, Nil, [this](Args a) -> ScriptValue {
                    art().sendToBack(string(a[0]));
                    return {};
                }},
                {"preload_keypad", {}, Nil, [this](Args) -> ScriptValue {
                    keys().preload();
                    return {};
                }},
                {"keypad", {Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                    keys().show(number(a[0], 10, 4096), number(a[1], 10, 4096));
                    return {};
                }},
                {"highlight", {String, Integer}, Nil, [this](Args a) -> ScriptValue {
                    keys().display(string(a[0]), number(a[1], 1, 9));
                    return {};
                }},
                {"hide_keypad", {}, Nil, [this](Args) -> ScriptValue {
                    keys().hide();
                    return {};
                }},
            };
        }

        void publish() {
            owner.sounds.preparePublication();
            if (scene) {
                owner.scene = std::move(*scene);
                owner.scene.publish(*owner.buttons);
            }
            if (caption) {
                owner.caption.start(caption->message.message.text, now, caption->duration);
                owner.selected = std::move(caption->message);
                owner.target = std::move(caption->full);
            }
            owner.timer = timer;
            if (keypad) owner.dialler = std::move(*keypad);
            if (keypad || scene) owner.dialler.publish(*owner.buttons);
            if (panel) owner.panel.publish(*owner.buttons, std::move(*panel), now);
            if (finished) {
                owner.completion = true;
                owner.panel.stop();
            }
            owner.sounds.publish();
        }
    };

    void transition(bool starting, std::uint32_t now) {
        if (stopped() || failed || completionFailed || completed) return;
        try {
            if (starting) {
                view = GameEntry::formTarget(*content, operation, "", "Loading sequence");
                phase = content->invokeView(view, "open", {}, {});
                if (phase.empty() || phase.size() > 256) throw std::runtime_error("Invalid initial loading state");
            }
            Frame frame(*this, now);
            const std::array<ScriptValue, 3> args{phase, std::int64_t(now), mac};
            auto next = content->invokeView(view, starting ? "compose" : "handle", args, frame.bindings());
            if (frame.timer) {
                if (frame.finished || next.empty() || next.size() > 256)
                    throw std::runtime_error("A timer requires one nonterminal loading state");
            } else if (!next.empty()) {
                throw std::runtime_error("A loading state requires a timer");
            }
            if (stopped()) {
                sounds.clear();
                return;
            }
            frame.publish();
            phase = std::move(next);
        } catch (const std::exception &failure) {
            reject(failure, now);
        }
    }
};
LoadingSequence::LoadingSequence(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                           bool force, std::uint32_t now, ScriptCancellation cancellation, const Resources *resources, ResourceVariant variant, LoadingSequenceKind kind)
    : messages(data, buttons, fonts, content.catalogs(), locale, 1024, 768, force) {
    const char *operation;
    const char *statusId = nullptr;
    switch (kind) {
    case LoadingSequenceKind::Initial:
        operation = "onboarding.connect";
        statusId = "firsttimeloading_text";
        break;
    case LoadingSequenceKind::Gateway:
        operation = "gateway.connect";
        statusId = "gatewayconnecting_text";
        break;
    case LoadingSequenceKind::Boot:
        operation = "gateway.startup";
        break;
    default:
        throw std::invalid_argument("Unknown loading sequence kind");
    }
    _state = std::make_shared<State>(data, content, fonts, locale, force, buttons, messages, std::move(cancellation),
                                     resources, variant, operation, statusId, now);
    if (statusId) {
        auto status = buttons.add(statusId, statusBounds);
        for (const auto action : {PointerAction::Up, PointerAction::Down, PointerAction::Move}) status->on(action, {});
    }
    buttons.enableTooltips(data, fonts, locale, 768, _state->reference);
    _state->controlsView = GameEntry::formTarget(content, "loading.controls", "", "Loading controls");
    _state->back = _state->prepareControl("open", operation);
    if (kind == LoadingSequenceKind::Gateway) {
        _state->retries = State::RetryControls{_state->prepareControl("compose", "completion"),
                                               _state->prepareControl("compose", "startup")};
    }
    bind("onboarding_return", _state->back);
    _state->transition(true,now);
}
LoadingSequence::~LoadingSequence() { cancel(); }
void LoadingSequence::cancel() {
    _state->sounds.clear();
    _state->cancelled = true; _state->timer.reset(); _state->caption.cancel(); _state->scene.cancel();
    _state->dialler.hide(); _state->dialler.publish(buttons);
    _state->panel = {};
    _state->completion = false;
    _state->returning = false; _state->completionRetry = false;
    messages.close(); buttons.clear();
}
void LoadingSequence::bind(const char *id, const Control &control) {
    auto button = buttons.add(id, control.label.bounds);
    button->caption = control.label.text;
    button->tooltip = control.tooltip;
    const std::weak_ptr<State> weak = _state;
    button->on(PointerAction::Up, [weak, action = control.action](Button &) {
        if (auto owner = weak.lock()) owner->input({"action", action});
    });
}

void LoadingSequence::event(SDL_Renderer &renderer, const SDL_Event &event) {
    if (_state->stopped()) return;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&renderer)))
        _state->input({"key", SDL_GetKeyName(event.key.key)}, event.key.repeat);
    else buttons.event(renderer, event);
}
bool LoadingSequence::takeCompletionRetry() { return std::exchange(_state->completionRetry,false) && !_state->stopped(); }
void LoadingSequence::reportCompletionFailure(std::string_view reason, std::uint32_t now, std::string_view reference) {
    auto &state=*_state; if (state.stopped()) return;
    if (!state.retries) throw std::logic_error("Completion retry requires a gateway sequence");
    state.sounds.clear();
    state.completionFailed=true; state.completionRetry=false;
    state.timer.reset(); state.caption.cancel(); state.scene.cancel(); state.panel.stop();
    if (!buttons.get("gateway_retry")) bind("gateway_retry", state.retry());
    messages.close();
    try {
        const auto [title, body] = profileFeedback(*state.content, state.locale, "gateway", reason);
        messages.showDiagnostic(title, body, reference, now);
    } catch (const std::exception &failure) {
        state.error = failure.what();
        const auto &catalogs = state.content->catalogs();
        messages.showDiagnostic(catalogs.lookup(state.locale, "hacker-elite:ui.action.failed.title"),
                                catalogs.lookup(state.locale, "hacker-elite:ui.action.failed.body"), reference, now);
    }
}
void LoadingSequence::reportStartupFailure(std::string_view reason, std::uint32_t now, std::string_view reference) {
    if (!_state->completed) throw std::logic_error("Session startup requires a connected checkpoint");
    reportCompletionFailure(reason, now, reference);
}
void LoadingSequence::commitCompletion() {
    auto &state=*_state; if (state.stopped() || state.completed) return;
    if (!state.retries) throw std::logic_error("Completion requires a gateway sequence");
    // Freeze the accepted connection until its real destination is prepared and
    // the session has published. A startup retry must not replay acknowledgement.
    state.sounds.clear();
    state.completed=true; state.completionFailed=false; state.completionRetry=false; state.completion=false;
    state.timer.reset(); state.caption.cancel(); state.scene.cancel(); state.panel.stop();
    messages.close(); buttons.remove("gateway_retry");
}
void LoadingSequence::rebaseClock(std::uint32_t now) noexcept {
    _state->paused = now - _state->preparedAt;
}
void LoadingSequence::update(std::uint32_t now) {
    auto &state = *_state; if (state.stopped()) return;
    const auto ticks = now - state.paused;
    if (state.timer) {
        const auto elapsed = ticks - state.timer->start;
        if (elapsed < 0x80000000U && elapsed > state.timer->delay) { state.timer.reset(); state.transition(false, now); }
    }
    try {
        // A timer samples the previous frame before motion or progress advances.
        state.scene.update(buttons, ticks);
        state.panel.update(buttons, ticks);
        state.caption.update(ticks);
        if (state.selected && (state.shown ? state.shown->text != state.caption.text() : !state.caption.text().empty())) {
            auto prefix = *state.selected; prefix.message.text = state.caption.text();
            state.shown = prefix.message.text == state.selected->message.text ? *state.target : state.prepareStatus(prefix);
            const auto status = buttons.get(state.statusId);
            status->caption = state.caption.text();
            status->bounds = state.shown->bounds;
        }
    } catch (const std::exception &failure) { state.reject(failure, now); }
    messages.update(now); buttons.updateTooltip(now);
}
bool LoadingSequence::animating() const { return !_state->stopped() && (_state->timer || _state->completion || _state->panel.animating() || _state->scene.animating() || _state->caption.active() || messages.animating() || buttons.tooltipAnimating()); }
bool LoadingSequence::takeReturnRequest() { return std::exchange(_state->returning, false) && !_state->stopped(); }
std::vector<SoundCommand> LoadingSequence::takeSoundCommands() {
    if (_state->stopped() || _state->failed) { _state->sounds.clear(); return {}; }
    return _state->sounds.take();
}
bool LoadingSequence::takeCompletionRequest() {
    return std::exchange(_state->completion, false) && !_state->stopped() && !_state->completed;
}
std::optional<std::string> LoadingSequence::takeError() { return std::exchange(_state->error, {}); }
const std::string &LoadingSequence::text() const { return _state->caption.text(); }

LoadingSequenceView::LoadingSequenceView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const LoadingSequence *candidate)
    : _renderer(&renderer), _fonts(&fonts), _background(theme.color("Background").rgb()),
      _buttons(renderer, theme), _tooltips(renderer, fonts, theme), _messages(renderer, fonts, theme), _scene(renderer), _dialler(renderer, fonts.get(FontRole::Small), theme), _labels(renderer, fonts, theme) {
    if (candidate) { _scene.prepare(candidate->_state->scene); _dialler.prepare(candidate->_state->dialler); }
}
void LoadingSequenceView::draw(const LoadingSequence &screen) {
    if (_fonts != screen._state->fonts) throw std::invalid_argument("Loading view requires its screen's fonts");
    check(SDL_SetRenderClipRect(_renderer, nullptr)); check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer, _background.r, _background.g, _background.b, 255)); check(SDL_RenderClear(_renderer));
    _scene.draw(screen._state->scene, screen.buttons);
    _dialler.draw(screen._state->dialler, screen.buttons);
    screen._state->panel.draw(screen.buttons, _buttons, _labels);
    const auto &state = *screen._state;
    if (state.shown && screen.buttons.get(state.statusId)) _labels.draw(*state.shown);
    const auto drawButton = [&](const std::shared_ptr<Button> &button, const LoadingSequence::Control &control) {
        check(SDL_SetRenderClipRect(_renderer, &button->bounds));
        _buttons.button(button->bounds, screen.buttons.state(button));
        _labels.draw(control.label);
    };
    if (auto back = screen.buttons.get("onboarding_return")) drawButton(back, state.back);
    if (auto retry = screen.buttons.get("gateway_retry")) drawButton(retry, state.retry());
    check(SDL_SetRenderClipRect(_renderer, nullptr)); _tooltips.draw(screen.buttons); _messages.draw(screen.messages);
}
} // namespace HackerElite
