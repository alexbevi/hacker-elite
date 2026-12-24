// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/loading_sequence.h"
#include "ui/profile_feedback.h"
#include "ui/legacy_text.h"
#include "ui/sequence_panel.h"
#include "app/view_audio.h"
#include "content/view_route.h"

#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect statusBounds{654, 738, 370, 20}, returnBounds{864, 10, 150, 20}, retryBounds{270,380,100,20};
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
struct Prepared {
    std::string text;
    bool legacy;
    std::vector<std::string> lines;
    std::optional<TextBox> shaped;
};
}
struct LoadingSequence::State {
    struct Timer { std::uint32_t start, delay; };
    const char *operation;
    std::uint32_t preparedAt, paused = 0;
    bool mac;
    std::string view, phase;
    struct Caption { CatalogSelection message; std::uint32_t duration; Prepared full; };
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
    std::optional<Prepared> target;
    Prepared shown{{}, true, {}, {}}, returnLabel;
    std::optional<std::string> error;
    std::optional<Prepared> retryLabel;
    std::string retryTooltip;
    bool completionFailed = false, completionRetry = false, completed = false;
    bool cancelled = false, failed = false, returning = false;
    bool completion = false;

    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, std::string language,
          bool force, ButtonManager &controls, MessageBox &dialogs, ScriptCancellation token, const Resources *resources, ResourceVariant variant,
          const char *route, const char *status, std::uint32_t now)
        : operation(route), preparedAt(now), mac(variant == ResourceVariant::MacOS), data(runtime), content(&packs), fonts(&faces), statusId(status), locale(std::move(language)), reference(!force && locale == "en"),
          buttons(&controls), messages(&dialogs), cancellation(std::move(token)), caption(runtime), scene(resources), dialler(resources, faces.get(FontRole::Small)), returnLabel{{}, false, {}, {}} {}
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    Prepared prepare(const CatalogSelection &message, SDL_Rect bounds, bool centered) const {
        if (message.message.text.size() > 65536) throw std::runtime_error("Loading text exceeds the rendering byte limit");
        const bool legacy = reference && message.provider == "hacker-elite" && message.message.locale == "en"
            && std::all_of(message.message.text.begin(), message.message.text.end(), [](unsigned char c) { return c < 128; });
        Prepared value{message.message.text, legacy, {}, {}};
        if (legacy) {
            value.lines = wrapLegacyText(value.text, bounds.w, fonts->get(FontRole::Small));
            for (const auto &line : value.lines) fonts->get(FontRole::Small).shapeRun(line, {TextDirection::LeftToRight, "Latn", "en"});
        } else {
            // Localized status may use the whole footer; the native English
            // control retains its exact geometry and byte wrapping.
            if (!centered) bounds = {10, 738, 1004, 20};
            value.shaped = prepareTextBox(data, value.text, message.message.locale, "onboarding.loading", *fonts, bounds,
                FontRole::Small, centered ? TextAlignment::Center : TextAlignment::Start);
            if (!textFits(*value.shaped)) throw std::runtime_error("Loading text does not fit its control");
        }
        return value;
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
                    auto full = owner.prepare(message, statusBounds, false);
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
                auto route = lookupView(*content, "hacker-elite:entry", operation);
                if (route.target.empty() || !route.collection.empty() || !route.parent.empty() || !route.snapshot.empty())
                    throw std::runtime_error("Expected a standalone loading view");
                view = std::move(route.target);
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
    const auto label = content.catalogs().lookup(locale, "hacker-elite:onboarding.return.label");
    _state->returnLabel = _state->prepare(label, returnBounds, true);
    auto back = buttons.add("onboarding_return", returnBounds); back->caption = label.message.text;
    back->tooltip = content.catalogs().lookup(locale, "hacker-elite:onboarding.return.tooltip").message.text;
    buttons.enableTooltips(data, fonts, locale, 768, _state->reference);
    buttons.validateTooltip(back->tooltip);
    if (kind == LoadingSequenceKind::Gateway) {
        _state->retryLabel = _state->prepare(content.catalogs().lookup(locale,"hacker-elite:gateway.completion.retry"),retryBounds,true);
        _state->retryTooltip = content.catalogs().lookup(locale,"hacker-elite:gateway.completion.retry-tooltip").message.text;
        buttons.validateTooltip(_state->retryTooltip);
    }
    const std::weak_ptr<State> weak = _state;
    back->on(PointerAction::Up, [weak](Button &) { if (const auto state = weak.lock(); state && !state->stopped()) state->returning = true; });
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
void LoadingSequence::event(SDL_Renderer &renderer, const SDL_Event &event) {
    if (_state->stopped()) return;
    if (_state->completionFailed && event.type == SDL_EVENT_KEY_DOWN
        && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&renderer))
        && (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)) buttons.activate("gateway_retry");
    else buttons.event(renderer,event);
}
bool LoadingSequence::takeCompletionRetry() { return std::exchange(_state->completionRetry,false) && !_state->stopped(); }
void LoadingSequence::reportCompletionFailure(std::string_view reason, std::uint32_t now, std::string_view reference) {
    auto &state=*_state; if (state.stopped()) return;
    if (!state.retryLabel) throw std::logic_error("Completion retry requires a gateway sequence");
    state.sounds.clear();
    state.completionFailed=true; state.completionRetry=false;
    state.timer.reset(); state.caption.cancel(); state.scene.cancel(); state.panel.stop();
    if (!buttons.get("gateway_retry")) {
        auto retry=buttons.add("gateway_retry",retryBounds); retry->caption=state.retryLabel->text; retry->tooltip=state.retryTooltip;
        const std::weak_ptr<State> weak=_state;
        retry->on(PointerAction::Up,[weak](Button &) { if (const auto owner=weak.lock();owner && !owner->stopped()) owner->completionRetry=true; });
    }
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
    const auto tooltip=_state->content->catalogs().lookup(_state->locale,"hacker-elite:session.open.retry-tooltip").message.text;
    buttons.validateTooltip(tooltip);
    reportCompletionFailure(reason, now, reference);
    if (auto retry=buttons.get("gateway_retry")) retry->tooltip=tooltip;
}
void LoadingSequence::commitCompletion() {
    auto &state=*_state; if (state.stopped() || state.completed) return;
    if (!state.retryLabel) throw std::logic_error("Completion requires a gateway sequence");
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
        if (state.selected && state.shown.text != state.caption.text()) {
            auto prefix = *state.selected; prefix.message.text = state.caption.text();
            state.shown = prefix.message.text == state.selected->message.text ? *state.target : state.prepare(prefix, statusBounds, false);
            const auto status = buttons.get(state.statusId);
            status->caption = state.caption.text(); status->bounds = state.shown.shaped ? state.shown.shaped->bounds : statusBounds;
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
    : _renderer(&renderer), _fonts(&fonts), _background(theme.color("Background").rgb()), _foreground(theme.color("DefaultText").rgb()),
      _text(renderer, fonts.cascade(FontRole::Small)), _buttons(renderer, theme), _tooltips(renderer, fonts, theme), _messages(renderer, fonts, theme), _scene(renderer), _dialler(renderer, fonts.get(FontRole::Small), theme), _labels(renderer, fonts, theme) {
    if (candidate) { _scene.prepare(candidate->_state->scene); _dialler.prepare(candidate->_state->dialler); }
}
void LoadingSequenceView::draw(const LoadingSequence &screen) {
    if (_fonts != screen._state->fonts) throw std::invalid_argument("Loading view requires its screen's fonts");
    check(SDL_SetRenderClipRect(_renderer, nullptr)); check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer, _background.r, _background.g, _background.b, 255)); check(SDL_RenderClear(_renderer));
    const auto draw = [&](const Prepared &text, SDL_Rect bounds, bool centered) {
        check(SDL_SetRenderClipRect(_renderer, &bounds));
        if (text.legacy) {
            int baseline = bounds.y + 10;
            for (const auto &line : text.lines) {
                const int x = centered ? bounds.x + (bounds.w - _fonts->get(FontRole::Small).layoutLegacy(line).width) / 2 : bounds.x + 10;
                _text.drawLegacy(line, x, centered ? bounds.y + bounds.h / 2 + 2 : baseline, _foreground); baseline += 15;
            }
        } else if (text.shaped) {
            const auto &box = *text.shaped; int baseline = box.bounds.y + (box.bounds.h - box.above - box.below - static_cast<int>(box.lines.size() - 1) * box.lineHeight) / 2 + box.above;
            for (const auto &line : box.lines) {
                int x = box.bounds.x - line.left;
                if (centered) x += (box.bounds.w - (line.right - line.left)) / 2;
                else if (line.rightToLeft) x = box.bounds.x + box.bounds.w - line.right;
                _text.drawShaped(line.shaped.runs, x, baseline, _foreground); baseline += box.lineHeight;
            }
        }
    };
    _scene.draw(screen._state->scene, screen.buttons);
    _dialler.draw(screen._state->dialler, screen.buttons);
    screen._state->panel.draw(screen.buttons, _buttons, _labels);
    if (screen._state->statusId) {
        if (const auto status = screen.buttons.get(screen._state->statusId))
            draw(screen._state->shown, status->bounds, false);
    }
    if (const auto back = screen.buttons.get("onboarding_return")) {
        check(SDL_SetRenderClipRect(_renderer, &returnBounds)); _buttons.button(returnBounds, screen.buttons.state(back));
        draw(screen._state->returnLabel, returnBounds, true);
    }
    if (const auto retry=screen.buttons.get("gateway_retry")) {
        check(SDL_SetRenderClipRect(_renderer,&retryBounds)); _buttons.button(retryBounds,screen.buttons.state(retry));
        draw(*screen._state->retryLabel,retryBounds,true);
    }
    check(SDL_SetRenderClipRect(_renderer, nullptr)); _tooltips.draw(screen.buttons); _messages.draw(screen.messages);
}
} // namespace HackerElite
