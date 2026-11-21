// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/loading_sequence.h"
#include "ui/legacy_text.h"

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
    enum class GatewayPhase { Disconnect, Depart, Arrive, ShowDialler, Dial, Complete, Finished };
    GatewayPhase gatewayPhase = GatewayPhase::Disconnect;
    enum class InitialPhase { Connecting, Local, Arrival, ShowDialler, Dial, Complete, Finished };
    InitialPhase initialPhase = InitialPhase::Connecting;
    LoadingSequenceKind kind;
    std::size_t digitIndex = 0;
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
    PhoneDialler dialler;
    std::optional<PhoneDialler> stagedDialler;
    std::optional<LoadingScene> stagedScene;
    std::uint32_t transitionTime = 0;
    std::optional<Timer> timer;
    SoundCommandQueue sounds;
    std::optional<Caption> stagedCaption;
    std::optional<std::uint32_t> stagedDelay;
    std::optional<CatalogSelection> selected;
    std::optional<Prepared> target;
    Prepared shown{{}, true, {}, {}}, returnLabel;
    std::optional<std::string> error;
    std::optional<Prepared> retryLabel;
    std::string retryTooltip;
    bool completionFailed = false, completionRetry = false, completed = false;
    bool transitioning = false, cancelled = false, failed = false, returning = false, publicServer = false, stagedPublicServer = false;
    bool gatewayCompletion = false, stagedGatewayCompletion = false;

    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, std::string language,
          bool force, ButtonManager &controls, MessageBox &dialogs, ScriptCancellation token, const Resources *resources, ResourceVariant variant,
          LoadingSequenceKind sequenceKind, const char *status)
        : kind(sequenceKind), data(runtime), content(&packs), fonts(&faces), statusId(status), locale(std::move(language)), reference(!force && locale == "en"),
          buttons(&controls), messages(&dialogs), cancellation(std::move(token)), caption(runtime), scene(resources, variant), dialler(resources, faces.get(FontRole::Small)), returnLabel{{}, false, {}, {}} {}
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    Prepared prepare(const CatalogSelection &message, SDL_Rect bounds, bool centered) const {
        if (message.message.text.size() > 65536) throw std::runtime_error("Loading text exceeds the rendering byte limit");
        const bool legacy = reference && message.provider == "org.hackerelite.base" && message.message.locale == "en"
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
    void active() const {
        if (!transitioning || stopped()) throw std::runtime_error("Loading sequence requires an active transition");
    }
    LoadingScene &candidate() {
        active();
        if (!stagedScene) stagedScene = scene;
        return *stagedScene;
    }
    PhoneDialler &diallerCandidate() {
        active();
        if (!stagedDialler) stagedDialler = dialler;
        return *stagedDialler;
    }
    void stageSound(SoundCommand command) {
        active();
        sounds.stage(std::move(command));
    }
    void reject(const std::exception &failure, std::uint32_t now) {
        sounds.clear();
        timer.reset(); caption.cancel(); scene.cancel();
        if (stopped()) return;
        failed = true; error = failure.what();
        messages->showError(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
            content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now);
    }
    void statusCaption(std::string_view id, std::uint32_t duration) {
        auto message = content->catalogs().lookup(locale, std::string("org.hackerelite.base:") + std::string(id));
        auto full = prepare(message, statusBounds, false);
        stagedCaption = Caption{std::move(message), duration, std::move(full)};
    }
    void startGateway() {
        stageSound(CacheSound{"sounds/newmailreverse.wav"});
        stageSound(CacheSound{"sounds/newmail.wav"});
        for (int digit = 1; digit <= 9; ++digit) stageSound(CacheSound{"sounds/" + std::to_string(digit) + ".wav"});
        auto &next = candidate();
        next.preload("gateway-computer");
        diallerCandidate().preload();
        next.image("start_target", "public-server", {490,320,100,100});
        next.image("start_localhost", "local-computer", {230,200,64,78});
        next.image("start_key", "key", {330,220,32,32});
        next.link("start_keylink", {287,235,42,4});
        next.image("start_lock", "lock", {450,340,32,32});
        next.link("start_locklink", {482,355,31,4});
        next.diagonal("start_link",354,244,104);
        stagedDelay = 800;
    }
    void departGateway() {
        auto &next = candidate();
        const auto lock = next.bounds("start_lock");
        next.move("start_target",690,320,transitionTime,500);
        next.move("start_lock",650,340,transitionTime,500);
        next.move("start_locklink",lock.x+200+lock.w,lock.y-1+lock.h/2,transitionTime,500);
        stageSound(PlaySound{"sounds/newmailreverse.wav",0.25f});
        statusCaption("gateway.connection.establishing",600);
        stagedDelay = 1000;
        gatewayPhase = GatewayPhase::Arrive;
    }
    void dial() {
        const bool initial = kind == LoadingSequenceKind::Initial;
        const std::string_view number = initial ? "234.773.0.666" : "127.0.0.1";
        if (digitIndex == number.size()) {
            auto &next = candidate();
            const auto key = next.bounds("start_key"), lock = next.bounds("start_lock");
            next.diagonal("start_link",key.x+8+key.w/2,key.y+8+key.h/2,lock.x-key.x-16);
            statusCaption(initial ? "onboarding.loading.acknowledging" : "gateway.connection.acknowledging",initial ? 800 : 700);
            if (initial) stageSound(PlaySound{"sounds/ringout.wav",0.25f});
            stagedDelay = initial ? 900 : 3500;
            diallerCandidate().hide();
            if (initial) initialPhase = InitialPhase::Complete;
            else gatewayPhase = GatewayPhase::Complete;
            return;
        }
        char digit;
        do { digit = number[digitIndex++]; }
        while ((digit < '1' || digit > '9') && digitIndex < number.size());
        if (digit >= '1' && digit <= '9') {
            diallerCandidate().display(std::string(number.substr(0,digitIndex)),digit-'0');
            stageSound(PlaySound{std::string("sounds/")+digit+".wav",0.25f});
        }
        stagedDelay = 109;
    }
    void startInitial() {
        for (const auto cue : {"newmail", "ringout", "phonepickup"})
            stageSound(CacheSound{std::string("sounds/")+cue+".wav"});
        for (int digit = 1; digit <= 9; ++digit) stageSound(CacheSound{"sounds/"+std::to_string(digit)+".wav"});
        stagedDelay = 2000;
    }
    void advanceInitial() {
        switch (initialPhase) {
        case InitialPhase::Connecting:
            statusCaption("onboarding.loading.connecting",1500);
            stagedDelay = 1500;
            initialPhase = InitialPhase::Local;
            break;
        case InitialPhase::Local: {
            auto &next = candidate();
            next.image("start_localhost","local-computer",{230,200,64,78});
            next.image("start_key","key",{330,220,32,32});
            next.link("start_keylink",{287,235,42,4});
            stagedDelay = 800;
            initialPhase = InitialPhase::Arrival;
            break;
        }
        case InitialPhase::Arrival: {
            auto &next = candidate();
            next.image("start_target","public-server",{690,320,100,100});
            next.image("start_lock","lock",{650,340,32,32});
            next.link("start_locklink",{682,355,31,4});
            next.move("start_target",490,320,transitionTime,500);
            next.move("start_lock",450,340,transitionTime,500);
            next.move("start_locklink",482,355,transitionTime,500);
            stageSound(PlaySound{"sounds/newmail.wav",0.25f});
            stagedDelay = 800;
            initialPhase = InitialPhase::ShowDialler;
            break;
        }
        case InitialPhase::ShowDialler:
            diallerCandidate().show(400,170);
            initialPhase = InitialPhase::Dial;
            if (transitionTime > 109) dial();
            else stagedDelay = 109-transitionTime;
            break;
        case InitialPhase::Dial:
            dial();
            break;
        case InitialPhase::Complete:
            stageSound(PlaySound{"sounds/phonepickup.wav",0.25f});
            stagedPublicServer = true;
            initialPhase = InitialPhase::Finished;
            break;
        case InitialPhase::Finished:
            break;
        }
    }
    void advanceGateway() {
        switch (gatewayPhase) {
        case GatewayPhase::Disconnect:
            candidate().remove("start_link");
            stagedDelay = 600;
            gatewayPhase = GatewayPhase::Depart;
            break;
        case GatewayPhase::Depart:
            departGateway();
            break;
        case GatewayPhase::Arrive: {
            auto &next = candidate();
            const auto x = next.bounds("start_target").x;
            if (x < 640) departGateway();
            else if (x > 640) {
                const auto lock = next.bounds("start_lock");
                next.remove("start_target");
                next.image("start_target2","gateway-computer",{706,320,64,80});
                next.sendToBack("start_target2");
                next.move("start_target2",506,320,transitionTime,500);
                next.move("start_lock",450,340,transitionTime,500);
                next.move("start_locklink",450+lock.w,339+lock.h/2,transitionTime,500);
                stageSound(PlaySound{"sounds/newmail.wav",0.25f});
                stagedDelay = 1000;
                gatewayPhase = GatewayPhase::ShowDialler;
            }
            break;
        }
        case GatewayPhase::ShowDialler:
            diallerCandidate().show(400,170);
            gatewayPhase = GatewayPhase::Dial;
            if (transitionTime > 109) dial();
            else stagedDelay = 109-transitionTime;
            break;
        case GatewayPhase::Dial:
            dial();
            break;
        case GatewayPhase::Complete:
            stagedGatewayCompletion = true;
            gatewayPhase = GatewayPhase::Finished;
            break;
        case GatewayPhase::Finished:
            break;
        }
    }
    void transition(bool starting, std::uint32_t now) {
        if (stopped() || failed || completionFailed || completed) return;
        if (transitioning) throw std::logic_error("Loading sequence is already running");
        sounds.discardStaged();
        stagedCaption.reset(); stagedDelay.reset(); stagedScene.reset(); stagedDialler.reset(); stagedPublicServer = false; stagedGatewayCompletion = false; transitionTime = now; transitioning = true;
        struct Transition {
            State *state;
            explicit Transition(State &value) : state(&value) {}
            Transition(const Transition &) = delete;
            Transition &operator=(const Transition &) = delete;
            ~Transition() { state->sounds.discardStaged(); state->transitioning = false; state->stagedCaption.reset(); state->stagedDelay.reset(); state->stagedScene.reset(); state->stagedDialler.reset(); }
        } transition(*this);
        try {
            if (kind == LoadingSequenceKind::Initial) {
                if (starting) startInitial(); else advanceInitial();
            } else {
                if (starting) startGateway(); else advanceGateway();
            }
            if (stopped()) return;
            sounds.preparePublication();
            if (stagedScene) { scene = std::move(*stagedScene); scene.publish(*buttons); }
            if (stagedCaption) {
                caption.start(stagedCaption->message.message.text, now, stagedCaption->duration);
                selected = std::move(stagedCaption->message);
                target = std::move(stagedCaption->full);
            }
            if (stagedDelay) timer = Timer{now, *stagedDelay};
            // Completion publishes its scene/caption/timer before dialler removal.
            if (stagedDialler) dialler = std::move(*stagedDialler);
            if (stagedDialler || stagedScene) dialler.publish(*buttons);
            if (stagedPublicServer) publicServer = true;
            if (stagedGatewayCompletion) gatewayCompletion = true;
            sounds.publish();
        } catch (const std::exception &failure) {
            reject(failure, now);
        }
    }
};
LoadingSequence::LoadingSequence(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                           bool force, std::uint32_t now, ScriptCancellation cancellation, const Resources *resources, ResourceVariant variant, LoadingSequenceKind kind)
    : messages(data, buttons, fonts, content.catalogs(), locale, 1024, 768, force) {
    if (kind != LoadingSequenceKind::Initial && kind != LoadingSequenceKind::Gateway) throw std::invalid_argument("Unknown loading sequence kind");
    const bool gateway = kind == LoadingSequenceKind::Gateway;
    _state = std::make_shared<State>(data, content, fonts, locale, force, buttons, messages, std::move(cancellation), resources, variant,
        kind, gateway ? "gatewayconnecting_text" : "firsttimeloading_text");
    auto status = buttons.add(_state->statusId, statusBounds);
    for (const auto action : {PointerAction::Up, PointerAction::Down, PointerAction::Move}) status->on(action, {});
    const auto label = content.catalogs().lookup(locale, "org.hackerelite.base:onboarding.return.label");
    _state->returnLabel = _state->prepare(label, returnBounds, true);
    auto back = buttons.add("onboarding_return", returnBounds); back->caption = label.message.text;
    back->tooltip = content.catalogs().lookup(locale, "org.hackerelite.base:onboarding.return.tooltip").message.text;
    buttons.enableTooltips(data, fonts, locale, 768, _state->reference);
    if (gateway) {
        _state->retryLabel = _state->prepare(content.catalogs().lookup(locale,"org.hackerelite.base:gateway.completion.retry"),retryBounds,true);
        _state->retryTooltip = content.catalogs().lookup(locale,"org.hackerelite.base:gateway.completion.retry-tooltip").message.text;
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
    _state->publicServer = false;
    _state->gatewayCompletion = false;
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
void LoadingSequence::reportCompletionFailure(std::string_view messageId, std::uint32_t now, std::string_view reference) {
    auto &state=*_state; if (state.stopped()) return;
    if (!state.retryLabel) throw std::logic_error("Completion retry requires a gateway sequence");
    state.sounds.clear();
    state.completionFailed=true; state.completionRetry=false;
    state.timer.reset(); state.caption.cancel(); state.scene.cancel();
    if (!buttons.get("gateway_retry")) {
        auto retry=buttons.add("gateway_retry",retryBounds); retry->caption=state.retryLabel->text; retry->tooltip=state.retryTooltip;
        const std::weak_ptr<State> weak=_state;
        retry->on(PointerAction::Up,[weak](Button &) { if (const auto owner=weak.lock();owner && !owner->stopped()) owner->completionRetry=true; });
    }
    messages.close();
    const auto title = state.content->catalogs().lookup(state.locale,"org.hackerelite.base:ui.action.failed.title");
    const auto body = state.content->catalogs().lookup(state.locale,messageId);
    if (reference.empty()) messages.showError(title, body, now);
    else messages.showDiagnostic(title, body, reference, now);
}
void LoadingSequence::reportStartupFailure(std::string_view messageId, std::uint32_t now, std::string_view reference) {
    if (!_state->completed) throw std::logic_error("Session startup requires a connected checkpoint");
    const auto tooltip=_state->content->catalogs().lookup(_state->locale,"org.hackerelite.base:session.open.retry-tooltip").message.text;
    buttons.validateTooltip(tooltip);
    reportCompletionFailure(messageId, now, reference);
    if (auto retry=buttons.get("gateway_retry")) retry->tooltip=tooltip;
}
void LoadingSequence::commitCompletion() {
    auto &state=*_state; if (state.stopped() || state.completed) return;
    if (!state.retryLabel) throw std::logic_error("Completion requires a gateway sequence");
    // Freeze the accepted connection until its real destination is prepared and
    // the session has published. A startup retry must not replay acknowledgement.
    state.sounds.clear();
    state.completed=true; state.completionFailed=false; state.completionRetry=false; state.gatewayCompletion=false;
    state.timer.reset(); state.caption.cancel(); state.scene.cancel();
    messages.close(); buttons.remove("gateway_retry");
}
void LoadingSequence::update(std::uint32_t now) {
    auto &state = *_state; if (state.stopped()) return;
    if (state.timer) {
        const auto elapsed = now - state.timer->start;
        if (elapsed < 0x80000000U && elapsed > state.timer->delay) { state.timer.reset(); state.transition(false, now); }
    }
    try {
        state.scene.update(buttons, now);
        state.caption.update(now);
        if (state.selected && state.shown.text != state.caption.text()) {
            auto prefix = *state.selected; prefix.message.text = state.caption.text();
            state.shown = prefix.message.text == state.selected->message.text ? *state.target : state.prepare(prefix, statusBounds, false);
            const auto status = buttons.get(state.statusId);
            status->caption = state.caption.text(); status->bounds = state.shown.shaped ? state.shown.shaped->bounds : statusBounds;
        }
    } catch (const std::exception &failure) { state.reject(failure, now); }
    messages.update(now); buttons.updateTooltip(now);
}
bool LoadingSequence::animating() const { return !_state->stopped() && (_state->timer || _state->scene.animating() || _state->caption.active() || messages.animating() || buttons.tooltipAnimating()); }
bool LoadingSequence::takeReturnRequest() { return std::exchange(_state->returning, false) && !_state->stopped(); }
std::vector<SoundCommand> LoadingSequence::takeSoundCommands() {
    if (_state->stopped() || _state->failed) { _state->sounds.clear(); return {}; }
    return _state->sounds.take();
}
bool LoadingSequence::takePublicServerRequest() { return std::exchange(_state->publicServer,false) && !_state->stopped(); }
bool LoadingSequence::takeGatewayCompletionRequest() { return std::exchange(_state->gatewayCompletion,false) && !_state->stopped() && !_state->completed; }
std::optional<std::string> LoadingSequence::takeError() { return std::exchange(_state->error, {}); }
const std::string &LoadingSequence::text() const { return _state->caption.text(); }

LoadingSequenceView::LoadingSequenceView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const LoadingSequence *candidate)
    : _renderer(&renderer), _fonts(&fonts), _background(theme.color("Background").rgb()), _foreground(theme.color("DefaultText").rgb()),
      _text(renderer, fonts.cascade(FontRole::Small)), _buttons(renderer, theme), _tooltips(renderer, fonts, theme), _messages(renderer, fonts, theme), _scene(renderer), _dialler(renderer, fonts.get(FontRole::Small), theme) {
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
    if (const auto status = screen.buttons.get(screen._state->statusId)) draw(screen._state->shown, status->bounds, false);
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
