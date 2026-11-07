// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/loading_sequence.h"
#include "ui/legacy_text.h"
#include "audio/resource_key.h"
#include <cmath>

#include <algorithm>
#include <limits>
#include <set>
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
    std::size_t digitIndex = 0;
    struct Caption { CatalogSelection message; std::uint32_t duration; Prepared full; };
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    const char *behavior, *statusId;
    std::string locale;
    bool reference;
    ButtonManager *buttons;
    MessageBox *messages;
    ScriptCancellation cancellation;
    CaptionReveal caption;
    LoadingScene scene;
    PhoneDialler dialler;
    std::optional<PhoneDialler> stagedDialler;
    std::set<std::string> diallerCommands;
    std::optional<LoadingScene> stagedScene;
    std::set<std::string> moved;
    std::uint32_t invocationTime = 0;
    unsigned sceneCommands = 0;
    std::unique_ptr<BehaviorInstance> instance;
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
    bool invoking = false, cancelled = false, failed = false, returning = false, publicServer = false, stagedPublicServer = false;
    bool gatewayCompletion = false, stagedGatewayCompletion = false;

    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, std::string language,
          bool force, ButtonManager &controls, MessageBox &dialogs, ScriptCancellation token, const Resources *resources, ResourceVariant variant,
          const char *targetBehavior, const char *status)
        : data(runtime), content(&packs), fonts(&faces), behavior(targetBehavior), statusId(status), locale(std::move(language)), reference(!force && locale == "en"),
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
        if (!invoking || stopped()) throw std::runtime_error("Loading hosts require an exported invocation");
    }
    LoadingScene &candidate() {
        active();
        if (sceneCommands++ >= 64) throw std::runtime_error("Loading accepts 64 scene commands per invocation");
        if (!stagedScene) stagedScene = scene;
        return *stagedScene;
    }
    PhoneDialler &diallerCandidate(std::string command) {
        active();
        if (sceneCommands++ >= 64) throw std::runtime_error("Loading accepts 64 presentation commands per invocation");
        if (!diallerCommands.insert(std::move(command)).second) throw std::runtime_error("Loading accepts each dialler command once per invocation");
        if (!stagedDialler) stagedDialler = dialler;
        return *stagedDialler;
    }
    void stageSound(SoundCommand command) {
        active();
        sounds.stage(std::move(command));
    }
    void reject(const std::exception &failure, std::uint32_t now) {
        sounds.clear();
        if (instance) instance->cancel();
        timer.reset(); caption.cancel(); scene.cancel();
        if (stopped()) return;
        failed = true; error = failure.what();
        messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
            content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now);
    }
    void gatewayCaption(std::string_view id, std::uint32_t duration) {
        auto message = content->catalogs().lookup(locale, std::string("org.hackerelite.base:gateway.connection.") + std::string(id));
        auto full = prepare(message, statusBounds, false);
        stagedCaption = Caption{std::move(message), duration, std::move(full)};
    }
    void startGateway() {
        stageSound(CacheSound{"sounds/newmailreverse.wav"});
        stageSound(CacheSound{"sounds/newmail.wav"});
        for (int digit = 1; digit <= 9; ++digit) stageSound(CacheSound{"sounds/" + std::to_string(digit) + ".wav"});
        auto &next = candidate();
        next.preload("gateway-computer");
        diallerCandidate("cache").preload();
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
        next.move("start_target",690,320,invocationTime,500);
        next.move("start_lock",650,340,invocationTime,500);
        next.move("start_locklink",lock.x+200+lock.w,lock.y-1+lock.h/2,invocationTime,500);
        stageSound(PlaySound{"sounds/newmailreverse.wav",0.25f});
        gatewayCaption("establishing",600);
        stagedDelay = 1000;
        gatewayPhase = GatewayPhase::Arrive;
    }
    void dialGateway() {
        constexpr std::string_view number = "127.0.0.1";
        if (digitIndex == number.size()) {
            auto &next = candidate();
            const auto key = next.bounds("start_key"), lock = next.bounds("start_lock");
            next.diagonal("start_link",key.x+8+key.w/2,key.y+8+key.h/2,lock.x-key.x-16);
            gatewayCaption("acknowledging",700);
            stagedDelay = 3500;
            diallerCandidate("hide").hide();
            gatewayPhase = GatewayPhase::Complete;
            return;
        }
        char digit;
        do { digit = number[digitIndex++]; }
        while ((digit < '1' || digit > '9') && digitIndex < number.size());
        if (digit >= '1' && digit <= '9') {
            diallerCandidate("display").display(std::string(number.substr(0,digitIndex)),digit-'0');
            stageSound(PlaySound{std::string("sounds/")+digit+".wav",0.25f});
        }
        stagedDelay = 109;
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
                next.move("start_target2",506,320,invocationTime,500);
                next.move("start_lock",450,340,invocationTime,500);
                next.move("start_locklink",450+lock.w,339+lock.h/2,invocationTime,500);
                stageSound(PlaySound{"sounds/newmail.wav",0.25f});
                stagedDelay = 1000;
                gatewayPhase = GatewayPhase::ShowDialler;
            }
            break;
        }
        case GatewayPhase::ShowDialler:
            diallerCandidate("show").show(400,170);
            gatewayPhase = GatewayPhase::Dial;
            if (invocationTime > 109) dialGateway();
            else stagedDelay = 109-invocationTime;
            break;
        case GatewayPhase::Dial:
            dialGateway();
            break;
        case GatewayPhase::Complete:
            stagedGatewayCompletion = true;
            gatewayPhase = GatewayPhase::Finished;
            break;
        case GatewayPhase::Finished:
            break;
        }
    }
    void invoke(std::string_view operation, std::uint32_t now) {
        if (stopped() || failed || completionFailed || completed) return;
        if (invoking) throw std::logic_error("Loading sequence is already running");
        sounds.discardStaged();
        stagedCaption.reset(); stagedDelay.reset(); stagedScene.reset(); stagedDialler.reset(); stagedPublicServer = false; stagedGatewayCompletion = false; diallerCommands.clear(); moved.clear(); sceneCommands = 0; invocationTime = now; invoking = true;
        struct Invocation {
            State *state;
            explicit Invocation(State &value) : state(&value) {}
            Invocation(const Invocation &) = delete;
            Invocation &operator=(const Invocation &) = delete;
            ~Invocation() { state->sounds.discardStaged(); state->invoking = false; state->stagedCaption.reset(); state->stagedDelay.reset(); state->stagedScene.reset(); state->stagedDialler.reset(); }
        } invocation(*this);
        try {
            if (instance) instance->invoke(operation, {}, cancellation);
            else if (operation == "start") startGateway();
            else advanceGateway();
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
        "org.hackerelite.base:onboarding.initial-loading", gateway ? "gatewayconnecting_text" : "firsttimeloading_text");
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
    if (gateway) { _state->invoke("start",now); return; }
    constexpr auto behavior = "org.hackerelite.base:onboarding.initial-loading";
    const auto selected = content.behavior(behavior);
    const auto expected = "Loading provider '" + selected.provider + "', script '" + selected.declaration.script
        + "' requires initial-loading-v1 and start/advance() -> nil";
    if (!selected.requirements.contains("initial-loading-v1") || selected.declaration.exports.size()!=2) throw std::runtime_error(expected);
    for (const auto operation : {"start","advance"}) {
        const auto found=selected.declaration.exports.find(operation);
        if (found==selected.declaration.exports.end() || !found->second.arguments.empty() || found->second.result!=ScriptKind::Nil)
            throw std::runtime_error(expected);
    }
    const auto owner = [weak] { const auto state = weak.lock(); if (!state) throw std::runtime_error("Loading owner is no longer active"); state->active(); return state; };
    std::vector<ScriptHostFunction> host{
        {"wait", {ScriptKind::Integer}, ScriptKind::Nil, [owner](std::span<const ScriptValue> args) -> ScriptValue {
            const auto state = owner(); const auto delay = std::get<std::int64_t>(args[0]);
            if (delay < 0 || delay >= std::numeric_limits<std::int32_t>::max()) throw std::runtime_error("Loading wait must be 0..2147483646 milliseconds");
            if (state->stagedDelay) throw std::runtime_error("Loading accepts one wait per invocation");
            state->stagedDelay = static_cast<std::uint32_t>(delay); return {};
        }},
        {"reveal_status", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil, [owner](std::span<const ScriptValue> args) -> ScriptValue {
            const auto state = owner(); const auto duration = std::get<std::int64_t>(args[1]);
            if (duration < 0 || duration > std::numeric_limits<std::int32_t>::max()) throw std::runtime_error("Loading reveal must be 0..2147483647 milliseconds");
            if (state->stagedCaption) throw std::runtime_error("Loading accepts one caption per invocation");
            auto message = state->content->lookup(state->behavior, state->locale, std::get<std::string>(args[0]));
            auto prepared = state->prepare(message, statusBounds, false);
            state->stagedCaption = State::Caption{std::move(message), static_cast<std::uint32_t>(duration), std::move(prepared)}; return {};
        }}
    };
    if (selected.requirements.contains("initial-loading-sounds-v1")) {
        if (selected.declaration.stateSchema)
            throw std::runtime_error("Loading sound commands require transient state");
        host.push_back({"cache_sound", {ScriptKind::String}, ScriptKind::Nil,
            [owner](std::span<const ScriptValue> args) -> ScriptValue {
                owner()->stageSound(CacheSound{Detail::audioResourceKey(std::get<std::string>(args[0]))}); return {};
            }});
        host.push_back({"play_sound", {ScriptKind::String, ScriptKind::Number}, ScriptKind::Nil,
            [owner](std::span<const ScriptValue> args) -> ScriptValue {
                const auto gain = std::get<double>(args[1]);
                if (!std::isfinite(gain) || gain < 0 || gain > 1)
                    throw std::invalid_argument("Loading sound gain must be finite within 0..1");
                owner()->stageSound(PlaySound{Detail::audioResourceKey(std::get<std::string>(args[0])), static_cast<float>(gain)}); return {};
            }});
    }
    if (selected.requirements.contains("initial-loading-scene-v1")) {
        const auto integer = [](const ScriptValue &value, std::int64_t maximum) {
            const auto number = std::get<std::int64_t>(value);
            if (number < 0 || number > maximum) throw std::runtime_error("Loading scene integer is outside its supported range");
            return static_cast<int>(number);
        };
        host.push_back({"show_image", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [owner, integer](std::span<const ScriptValue> args) -> ScriptValue {
                const auto state = owner();
                if (std::get<std::string>(args[1]) == "gateway-computer") throw std::runtime_error("Gateway image is unavailable to initial loading");
                state->candidate().image(std::get<std::string>(args[0]), std::get<std::string>(args[1]),
                    {integer(args[2],4096), integer(args[3],4096), integer(args[4],2048), integer(args[5],2048)}); return {};
            }});
        host.push_back({"show_link", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [owner, integer](std::span<const ScriptValue> args) -> ScriptValue {
                const auto state = owner();
                state->candidate().link(std::get<std::string>(args[0]), {integer(args[1],4096),integer(args[2],4096),integer(args[3],2048),4}); return {};
            }});
        host.push_back({"move", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [owner, integer](std::span<const ScriptValue> args) -> ScriptValue {
                const auto state = owner(); const auto &id = std::get<std::string>(args[0]);
                if (!state->moved.insert(id).second) throw std::runtime_error("Loading accepts one movement per element per invocation");
                state->candidate().move(id,integer(args[1],4096),integer(args[2],4096),state->invocationTime,
                    static_cast<std::uint32_t>(integer(args[3],std::numeric_limits<std::int32_t>::max()))); return {};
            }});
    }
    if (selected.requirements.contains("initial-loading-dialler-v1")) {
        const auto coordinate = [](const ScriptValue &value, int maximum) {
            const auto number = std::get<std::int64_t>(value);
            if (number < 0 || number > maximum) throw std::runtime_error("Loading presentation integer is outside its supported range");
            return static_cast<int>(number);
        };
        host.push_back({"uptime", {}, ScriptKind::Integer, [owner](std::span<const ScriptValue>) -> ScriptValue {
            return static_cast<std::int64_t>(owner()->invocationTime);
        }});
        host.push_back({"show_dialler", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [owner, coordinate](std::span<const ScriptValue> args) -> ScriptValue {
                owner()->diallerCandidate("show").show(coordinate(args[0],4096),coordinate(args[1],4096)); return {};
            }});
        host.push_back({"set_dialler", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [owner, coordinate](std::span<const ScriptValue> args) -> ScriptValue {
                owner()->diallerCandidate("display").display(std::get<std::string>(args[0]),coordinate(args[1],9)); return {};
            }});
        host.push_back({"hide_dialler", {}, ScriptKind::Nil, [owner](std::span<const ScriptValue>) -> ScriptValue {
            owner()->diallerCandidate("hide").hide(); return {};
        }});
        {
            host.push_back({"show_diagonal", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
                [owner, coordinate](std::span<const ScriptValue> args) -> ScriptValue {
                    owner()->candidate().diagonal(std::get<std::string>(args[0]),coordinate(args[1],4096),coordinate(args[2],4096),coordinate(args[3],2048)); return {};
                }});
        }
    }
    if (selected.requirements.contains("initial-loading-handoff-v1")) {
        host.push_back({"request_public_server", {}, ScriptKind::Nil, [owner](std::span<const ScriptValue>) -> ScriptValue {
            auto state=owner();
            if(state->stagedPublicServer)throw std::runtime_error("Loading accepts one public-server request per invocation");
            state->stagedPublicServer=true;return{};
        }});
    }
    _state->instance = content.activate(behavior, std::move(host), _state->cancellation);
    _state->invoke("start", now);
}
LoadingSequence::~LoadingSequence() { cancel(); }
void LoadingSequence::cancel() {
    _state->sounds.clear();
    _state->cancelled = true; _state->timer.reset(); _state->caption.cancel(); _state->scene.cancel();
    if (_state->instance) _state->instance->cancel();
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
void LoadingSequence::reportCompletionFailure(std::string_view messageId, std::uint32_t now) {
    auto &state=*_state; if (state.stopped()) return;
    if (!state.retryLabel) throw std::logic_error("Completion retry requires a gateway sequence");
    state.sounds.clear();
    state.completionFailed=true; state.completionRetry=false;
    if (state.instance) state.instance->cancel();
    state.timer.reset(); state.caption.cancel(); state.scene.cancel();
    if (!buttons.get("gateway_retry")) {
        auto retry=buttons.add("gateway_retry",retryBounds); retry->caption=state.retryLabel->text; retry->tooltip=state.retryTooltip;
        const std::weak_ptr<State> weak=_state;
        retry->on(PointerAction::Up,[weak](Button &) { if (const auto owner=weak.lock();owner && !owner->stopped()) owner->completionRetry=true; });
    }
    messages.close(); messages.show(state.content->catalogs().lookup(state.locale,"org.hackerelite.base:ui.action.failed.title"),
        state.content->catalogs().lookup(state.locale,messageId),now);
}
void LoadingSequence::reportStartupFailure(std::string_view messageId, std::uint32_t now) {
    if (!_state->completed) throw std::logic_error("Session startup requires a connected checkpoint");
    const auto tooltip=_state->content->catalogs().lookup(_state->locale,"org.hackerelite.base:session.open.retry-tooltip").message.text;
    buttons.validateTooltip(tooltip);
    reportCompletionFailure(messageId,now);
    if (auto retry=buttons.get("gateway_retry")) retry->tooltip=tooltip;
}
void LoadingSequence::commitCompletion() {
    auto &state=*_state; if (state.stopped() || state.completed) return;
    if (!state.retryLabel) throw std::logic_error("Completion requires a gateway sequence");
    // Freeze the accepted connection until its real destination is prepared and
    // the session has published. A startup retry must not replay acknowledgement.
    state.sounds.clear();
    state.completed=true; state.completionFailed=false; state.completionRetry=false; state.gatewayCompletion=false;
    if (state.instance) state.instance->cancel();
    state.timer.reset(); state.caption.cancel(); state.scene.cancel();
    messages.close(); buttons.remove("gateway_retry");
}
void LoadingSequence::update(std::uint32_t now) {
    auto &state = *_state; if (state.stopped()) return;
    if (state.timer) {
        const auto elapsed = now - state.timer->start;
        if (elapsed < 0x80000000U && elapsed > state.timer->delay) { state.timer.reset(); state.invoke("advance", now); }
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
const std::string &LoadingSequence::provider() const {
    if (!_state->instance) throw std::logic_error("C++ gateway connection has no script provider");
    return _state->instance->provider();
}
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
