// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/voice_analyser_window.h"
#include "app/task_input_preparation.h"
#include "app/task_panel.h"
#include "app/view_arguments.h"
#include "app/view_audio.h"
#include "app/view_canvas.h"
#include "app/view_observation.h"
#include "app/view_order.h"
#include "content/view_action.h"
#include "ui/render_state.h"
#include "ui/caption_reveal.h"
#include "ui/panel_group_motion.h"
#include <algorithm>
#include <map>

namespace HackerElite {
namespace {
struct Commit final : VoiceAnalyserCommit {
    std::function<bool()> valid;
    std::function<void()> operation;
    Commit(std::function<bool()> v, std::function<void()> f) : valid(std::move(v)), operation(std::move(f)) {}
    bool current() const noexcept override { return valid(); }
    void publish() noexcept override { operation(); }
};
constexpr std::size_t maxAnchors = 32;
constexpr auto legacyLayers = "title close status waveform play";
constexpr auto captionPolicy = "hacker-elite:voice-analyser-captions";

enum class CaptionFact { Percentage, WorkUnits };

struct CaptionFacts {
    std::int32_t percentage = 0;
    std::int32_t workUnits = 0;
};

struct VoiceObservation {
    double version;
    std::string_view previousPhase, phase;
    const VoiceAnalyserChange &change;

    std::array<ScriptValue, 5> captionArguments() const {
        return {version, std::string(previousPhase), std::string(phase),
                std::int64_t(change.workUnits), std::int64_t(change.state.percentage)};
    }

    std::vector<ScriptHostFunction> bindings() const {
        using ViewObservation::field;
        constexpr std::array events{"none", "start", "finish"};
        std::vector<ScriptHostFunction> hosts{
            field("task_version", version),
            field("previous_phase", std::string(previousPhase)),
            field("phase", std::string(phase)),
            field("work_units", std::int64_t(change.workUnits)),
            field("percentage", std::int64_t(change.state.percentage)),
            field("playback_event", std::string(events.at(static_cast<std::size_t>(change.playback)))),
            field("voice_index", std::int64_t(change.playVoice.value_or(-1))),
            field("source_move_pending", change.sourcePosition.has_value()),
        };
        ViewObservation::addSamples(hosts, change.state.waveform);
        return hosts;
    }
};

struct CaptionRecipe {
    std::string key;
    std::map<std::string, CaptionFact, std::less<>> arguments;
};

struct Timing {
    std::uint32_t graphemeInterval, moveDuration;
};

struct Chrome {
    std::shared_ptr<TaskControlInput> input;
    std::unique_ptr<ViewCanvas> canvas;
    std::vector<std::string> roles;
    std::vector<SDL_Point> offsets;
    std::vector<std::size_t> layers;
    std::size_t origin = 0, play = 0;
    std::shared_ptr<Button> body;
    std::map<std::string, CaptionRecipe, std::less<>> captions;
    std::optional<std::size_t> caption;
    std::optional<Timing> timing;
    std::optional<PanelMotion::Sampling> sourceSampling;
    PointerFollow follow;
    std::vector<std::size_t> inputOrder;
    std::array<bool, std::size_t(VoiceAnalyserPhase::Stored) + 1> playByPhase{};

    const auto &controls() const { return canvas->registrations(); }

    std::optional<std::size_t> roleIndex(std::string_view role) const {
        const auto found = std::ranges::find(roles, role);
        if (found == roles.end()) return {};
        return static_cast<std::size_t>(found - roles.begin());
    }

    void raise(ButtonManager &buttons) const {
        for (const auto index : layers) buttons.bringToFront(controls()[index]->id());
    }

    const CaptionRecipe &requireCaption(std::string_view recipe) const {
        const auto found = captions.find(recipe);
        if (found == captions.end())
            throw std::runtime_error("Missing Voice Analyser caption recipe '" + std::string(recipe) + "'");
        return found->second;
    }

    void showPhase(VoiceAnalyserPhase phase) const noexcept {
        controls()[play]->visible = playByPhase[std::size_t(phase)];
    }
};

using Movement = PanelGroupMotion<maxAnchors>;
} // namespace
struct VoiceAnalyserWindow::State final : VoiceAnalyserPresentation,
                                         std::enable_shared_from_this<State> {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    std::shared_ptr<const ContentSet> accepted;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    TaskHandle handle;
    std::vector<SoundCommand> &audio;
    std::uint64_t revision, serial = 0;
    std::uint32_t now;
    bool alive = true;
    std::string target, viewState;
    Chrome chrome;
    std::function<std::optional<VoicePhoneObservation>()> observePhone;
    VoiceAnalyserClock clock;
    VoicePlaybackPreparation playback;
    TaskWindowActionHandler routeAction;
    std::shared_ptr<CaptionReveal> reveal;
    CatalogSelection captionSelection;
    std::string captionRecipe;
    CaptionFacts captionFacts;
    std::optional<Movement> movement;
    State(SDL_Renderer &r, const CatalogLoginData &data, ButtonManager &b, MessageBox &m,
          GameSession &s, TaskHandle h, std::vector<SoundCommand> &a, std::uint32_t tick,
          std::function<std::optional<VoicePhoneObservation>()> phone, VoiceAnalyserClock timer,
          VoicePlaybackPreparation playback, std::string viewTarget, std::shared_ptr<const ContentSet> viewContent,
          TaskWindowActionHandler route)
        : renderer(r), shared(data), accepted(std::move(viewContent)), buttons(b), messages(m), session(s), handle(h),
          audio(a), revision(s.revision()), now(tick), target(std::move(viewTarget)), observePhone(std::move(phone)),
          clock(std::move(timer)), playback(std::move(playback)), routeAction(std::move(route)) {
        if (!clock) clock = [] { return double(SDL_GetTicksNS()) / 1000000.0; };
    }
    ~State() { retire(); }
    bool active() const noexcept override {
        return alive && session.revision() == revision && session.tasks() && session.tasks()->active() &&
            session.voiceAnalyser(handle) && chrome.canvas &&
            std::ranges::all_of(chrome.controls(), [&](const auto &b) { return buttons.contains(b); });
    }
    void retire() noexcept {
        if (!std::exchange(alive, false)) return;
        if (chrome.canvas) for (const auto &b : chrome.controls()) buttons.remove(b);
    }
    double time() const override { return clock(); }
    std::optional<VoicePhoneObservation> phone() const override { return active() && observePhone ? observePhone() : std::nullopt; }
    const ContentSet &content() const { return accepted ? *accepted : *shared.content; }
    CatalogSelection selectCaption(const ContentSet &source, const CaptionRecipe &caption, CaptionFacts facts) const {
        MessageArguments arguments;
        for (const auto &[name, fact] : caption.arguments) {
            const auto value = fact == CaptionFact::Percentage ? facts.percentage : facts.workUnits;
            arguments.emplace(name, std::int64_t(value));
        }
        return source.viewText(target, shared.locale, caption.key, arguments);
    }
    std::string chooseCaption(const VoiceObservation &observation) const {
        auto recipe = content().invokeView(captionPolicy, "handle", observation.captionArguments(), observation.bindings());
        if (recipe.empty() && !reveal) throw std::runtime_error("Voice Analyser requires an initial caption");
        return recipe;
    }
    bool ready() const {
        return session.voiceAnalyser(handle)->phase == VoiceAnalyserPhase::Ready;
    }
    void dispatch(const std::string &action) {
        const std::array<ScriptValue, 3> args{viewState, action, ready()};
        const auto result = handleView(content(), target, args);
        if (result.state != viewState || (result.command && !result.command->argument.empty()))
            throw std::runtime_error("Invalid Voice Analyser view action");
        if (!result.command) return;
        const auto &command = result.command->name;
        if (command == "select" || command == "close") {
            if (routeAction)
                routeAction(content(), command == "select" ? TaskWindowAction::Select : TaskWindowAction::Close);
            if (!active()) retire();
        } else if (command == "play" && ready()) {
            session.playVoiceAnalyser(handle);
        } else {
            throw std::runtime_error("Unavailable Voice Analyser command");
        }
    }
    Chrome prepareChrome(const ContentSet &source, std::optional<SDL_Point> anchor = {}) {
        using enum ScriptKind;
        using namespace ViewArguments;
        Chrome next;
        next.follow = composePointerFollow(source, "hacker-elite:voice-analyser-pointer-follow");
        for (std::size_t i = 0; i < next.playByPhase.size(); ++i) {
            const std::array<ScriptValue, 1> args{std::string(voiceAnalyserPhaseName(static_cast<VoiceAnalyserPhase>(i)))};
            const auto result = source.invokeView("hacker-elite:voice-analyser-play", "handle", args, {});
            if (result != "show" && result != "hide")
                throw std::runtime_error("Invalid Voice Analyser Play visibility");
            next.playByPhase[i] = result == "show";
        }
        next.input = std::make_shared<TaskControlInput>(buttons, [weak = weak_from_this()]() -> std::optional<std::uint32_t> {
            if (auto owner = weak.lock(); owner && owner->active()) return owner->now;
            return {};
        });
        next.canvas = std::make_unique<ViewCanvas>(renderer, ViewSource(shared, source), buttons, messages,
            target, now, next.input->binding());
        auto hosts = next.canvas->bindings();
        std::optional<std::size_t> declaredOrigin, declaredPlay;
        std::optional<std::string> declaredLayers;
        const auto currentAnchor = [&] {
            if (next.roles.empty() || next.roles.size() != next.controls().size())
                throw std::runtime_error("Voice Analyser control requires an anchor");
            return next.roles.size() - 1;
        };
        hosts.push_back({"anchor", {String, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto &role = string(args[0]);
            if (next.roles.size() >= maxAnchors || next.controls().size() != next.roles.size() + 1 ||
                !validContentPackId(role) || next.roleIndex(role))
                throw std::runtime_error("Invalid or duplicate Voice Analyser anchor");
            next.roles.push_back(role);
            next.offsets.push_back({number(args[1], -1023, 1023), number(args[2], -768, 768)});
            return {};
        }});
        hosts.push_back({"window_origin", {}, Nil, [&](auto) -> ScriptValue {
            if (declaredOrigin) throw std::runtime_error("Duplicate Voice Analyser window origin");
            declaredOrigin = currentAnchor();
            return {};
        }});
        hosts.push_back({"play_control", {}, Nil, [&](auto) -> ScriptValue {
            if (declaredPlay) throw std::runtime_error("Duplicate Voice Analyser Play control");
            declaredPlay = currentAnchor();
            return {};
        }});
        hosts.push_back({"control_order", {String}, Nil, [&](auto args) -> ScriptValue {
            if (declaredLayers) throw std::runtime_error("Duplicate Voice Analyser control order");
            declaredLayers = string(args[0]);
            return {};
        }});
        hosts.push_back({"live_body", {}, Nil, [&](auto) -> ScriptValue {
            if (next.body) throw std::runtime_error("Duplicate Voice Analyser live body");
            next.body = next.controls()[currentAnchor()];
            next.caption = next.canvas->bindBodyCaption();
            return {};
        }});
        const auto declareCaption = [&](auto args) -> CaptionRecipe & {
            const auto &recipe = string(args[0]);
            const auto &key = string(args[1]);
            if (next.captions.size() >= 64 || recipe.size() > 64 || !validContentPackId(recipe) || key.empty())
                throw std::runtime_error("Invalid Voice Analyser caption declaration");
            const auto [entry, inserted] = next.captions.emplace(recipe, CaptionRecipe{key, {}});
            if (!inserted) throw std::runtime_error("Duplicate Voice Analyser caption recipe");
            return entry->second;
        };
        hosts.push_back({"caption", {String, String}, Nil, [&](auto args) -> ScriptValue {
            auto &caption = declareCaption(args);
            if (string(args[0]) == "downloading") caption.arguments.emplace("percentage", CaptionFact::Percentage);
            return {};
        }});
        hosts.push_back({"caption_template", {String, String}, Nil, [&](auto args) -> ScriptValue {
            declareCaption(args);
            return {};
        }});
        hosts.push_back({"caption_argument", {String, String, String}, Nil, [&](auto args) -> ScriptValue {
            const auto caption = next.captions.find(string(args[0]));
            const auto &name = string(args[1]);
            const auto &source = string(args[2]);
            if (source != "percentage" && source != "work_units")
                throw std::runtime_error("Unknown Voice Analyser caption argument source");
            const auto fact = source == "percentage" ? CaptionFact::Percentage : CaptionFact::WorkUnits;
            if (caption == next.captions.end() || !scriptIdentifier(name) || !caption->second.arguments.emplace(name, fact).second)
                throw std::runtime_error("Invalid or duplicate Voice Analyser caption argument");
            return {};
        }});
        hosts.push_back({"timing", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            if (next.timing) throw std::runtime_error("Duplicate Voice Analyser timing");
            next.timing = Timing{static_cast<std::uint32_t>(number(args[0], 1, 60000)),
                                 static_cast<std::uint32_t>(number(args[1], 1, 60000))};
            return {};
        }});
        hosts.push_back({"source_motion", {String}, Nil, [&](auto args) -> ScriptValue {
            if (next.sourceSampling) throw std::runtime_error("Duplicate Voice Analyser source motion profile");
            next.sourceSampling = PanelMotion::samplingProfile(string(args[0]));
            return {};
        }});
        const std::array<ScriptValue, 2> args{viewState, std::to_string(handle.instance)};
        if (source.invokeView(target, "compose", args, std::move(hosts)) != "window" || !next.caption || !next.timing ||
            next.controls().size() != next.roles.size() || next.captions.empty())
            throw std::runtime_error("Incomplete Voice Analyser layout");
        const auto origin = declaredOrigin ? declaredOrigin : next.roleIndex("title");
        const auto play = declaredPlay ? declaredPlay : next.roleIndex("play");
        if (!origin || !play) throw std::runtime_error("Voice Analyser layout requires origin and Play controls");
        next.origin = *origin;
        next.play = *play;
        if (declaredLayers || (!declaredOrigin && !declaredPlay)) {
            next.layers = orderedIndices(declaredLayers.value_or(legacyLayers), next.roles, "Voice Analyser control order");
        } else {
            for (std::size_t i = 0; i < next.controls().size(); ++i) next.layers.push_back(i);
        }
        next.inputOrder = orderedIndices(source.invokeView("hacker-elite:voice-analyser-input-order", "handle", {}, {}),
                                         next.roles, "Voice Analyser input order");
        if (anchor) {
            const auto &title = next.controls()[next.origin]->bounds;
            const auto delta = SDL_Point{anchor->x - title.x, anchor->y - title.y};
            for (const auto &control : next.controls()) {
                control->bounds.x += delta.x;
                control->bounds.y += delta.y;
            }
        }
        next.raise(buttons);
        const auto requirements = source.invokeView(captionPolicy, "compose", {}, {
            {"require_caption", {String}, Nil, [&](auto args) -> ScriptValue {
                (void)next.requireCaption(string(args[0]));
                return {};
            }},
        });
        if (!requirements.empty() && requirements != "caption-requirements")
            throw std::runtime_error("Invalid Voice Analyser caption requirements");
        for (const auto &[id, caption] : next.captions)
            (void)next.canvas->prepareLiveCaption(*next.caption,
                selectCaption(source, caption, {INT32_MIN, INT32_MAX}), RemoteTextStyle::ClippedBody);
        for (auto &role : next.inputOrder) role = next.input->indexOf(next.controls()[role]);
        next.showPhase(session.voiceAnalyser(handle)->phase);
        return next;
    }
    std::unique_ptr<VoiceAnalyserCommit> prepare(const VoiceAnalyserChange &change) override {
        if (!active() || serial == UINT64_MAX) throw std::runtime_error("Voice Analyser view is no longer current");
        const VoiceObservation observation{
            double(session.tasks()->record(handle)->version),
            reveal ? voiceAnalyserPhaseName(session.voiceAnalyser(handle)->phase) : std::string_view{},
            voiceAnalyserPhaseName(change.state.phase), change,
        };
        auto recipe = chooseCaption(observation);
        const CaptionFacts facts{change.state.percentage, change.workUnits};
        std::optional<ViewCanvas::Caption> next;
        auto animation = reveal;
        auto selection = captionSelection;
        if (!recipe.empty()) {
            selection = selectCaption(content(), chrome.requireCaption(recipe), facts);
            auto full = chrome.canvas->prepareLiveCaption(*chrome.caption, selection, RemoteTextStyle::ClippedBody);
            if (!reveal) {
                animation = std::make_shared<CaptionReveal>(shared.data, full.text);
                next = std::move(full);
            } else {
                animation = std::make_shared<CaptionReveal>(shared.data, chrome.body->caption);
                const TextBuffer target(shared.data, full.text);
                const auto interval = chrome.timing->graphemeInterval;
                if (target.graphemes() > INT32_MAX / interval)
                    throw std::runtime_error("Voice Analyser caption duration is exhausted");
                animation->start(full.text, now, static_cast<std::uint32_t>(target.graphemes() * interval));
            }
        }
        auto motion = movement;
        if (change.sourcePosition) {
            const auto p = *change.sourcePosition;
            if (p.x < 0 || p.x > 1024 || p.y < 0 || p.y > 768)
                throw std::invalid_argument("Voice Analyser movement target is outside the logical canvas");
            const auto sampling = chrome.sourceSampling.value_or(PanelMotion::Sampling::FloatRate);
            motion.emplace(chrome.controls(), chrome.offsets, SDL_Point{p.x, p.y}, now, chrome.timing->moveDuration, sampling);
        }
        std::shared_ptr<SoundCommandQueue> sounds;
        if (change.playVoice) {
            sounds = std::make_shared<SoundCommandQueue>();
            const std::array<ScriptValue, 1> args{std::int64_t(*change.playVoice)};
            auto hosts = observation.bindings();
            hosts.push_back(ViewAudio::play(*sounds));
            const auto result = content().invokeView("hacker-elite:voice-analyser-audio", "handle", args, std::move(hosts));
            if (!result.empty() || sounds->stagedCount() != 1)
                throw std::runtime_error("Voice Analyser audio must request one cue and return an empty string");
            sounds->preparePublication(audio);
        }
        std::shared_ptr<VoiceAnalyserCommit> child;
        if (playback && change.playback != VoicePlaybackAction::None)
            child = playback(change.playback, change.state.sample.name);
        return std::make_unique<Commit>([this, expected = serial, child, sounds] {
                return active() && serial == expected && (!child || child->current()) &&
                       (!sounds || sounds->publicationReady(audio));
            },
            [this, next = std::move(next),
            animation = std::move(animation), selection = std::move(selection), motion,
            recipe = std::move(recipe), facts, phase = change.state.phase, sounds, child]() mutable {
                chrome.showPhase(phase);
                if (next) chrome.canvas->publishCaption(std::move(*next));
                if (!recipe.empty()) {
                    captionRecipe = std::move(recipe);
                    captionFacts = facts;
                }
                reveal = std::move(animation);
                captionSelection = std::move(selection);
                movement = motion;
                if (sounds) sounds->publish(audio);
                if (child) child->publish();
                ++serial;
            });
    }
};
VoiceAnalyserWindow::VoiceAnalyserWindow(SDL_Renderer &renderer, const CatalogLoginData &shared,
    ButtonManager &buttons, MessageBox &messages, GameSession &session, TaskHandle task,
    std::vector<SoundCommand> &audio, std::uint32_t now, TaskWindowActionHandler routeAction,
    std::function<std::optional<VoicePhoneObservation>()> phone,
    VoiceAnalyserClock clock, VoicePlaybackPreparation playback, std::string target, std::shared_ptr<const ContentSet> accepted)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, task, audio, now, std::move(phone),
                                   std::move(clock), std::move(playback), std::move(target), std::move(accepted),
                                   std::move(routeAction))) {
    auto &s = *_state;
    if (!session.voiceAnalyser(task)) throw std::runtime_error("Voice Analyser task is not current");
    s.viewState = s.content().invokeView(s.target, "open", {}, {});
    if (s.viewState.empty() || s.viewState.size() > 256)
        throw std::runtime_error("Invalid Voice Analyser view state");
    RenderState restore(renderer);
    ButtonManager::Replacement replacement(buttons, {});
    s.chrome = s.prepareChrome(s.content());
    auto initial = *session.voiceAnalyser(task);
    initial.phase = VoiceAnalyserPhase::Awaiting;
    auto publication = s.prepare({initial, {}, {}, VoicePlaybackAction::None});
    if (!publication->current()) throw std::runtime_error("Voice Analyser attachment changed during preparation");
    session.attachVoiceAnalyser(task, _state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    publication->publish();
}
VoiceAnalyserWindow::~VoiceAnalyserWindow() { _state->retire(); }
TaskHandle VoiceAnalyserWindow::task() const { return _state->handle; }
bool VoiceAnalyserWindow::active() const { return _state->active(); }
bool VoiceAnalyserWindow::followsPointer() const {
    const auto *task = _state->session.voiceAnalyser(_state->handle);
    return task && task->followMouse;
}
void VoiceAnalyserWindow::onFocusSelection() {
    _state->session.enableVoiceAnalyserFollow(_state->handle);
}
std::string_view VoiceAnalyserWindow::layoutView() const { return _state->target; }
bool VoiceAnalyserWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    if (!button || !active()) return false;
    const auto &controls = _state->chrome.controls();
    return std::ranges::find(controls, button) != controls.end();
}
void VoiceAnalyserWindow::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    auto &s = *_state;
    if (!active() || s.serial == UINT64_MAX || s.chrome.input->pending())
        throw std::runtime_error("Voice Analyser reload is inactive");

    RenderState restore(s.renderer);
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, s.chrome.controls());
    const auto &title = s.chrome.controls()[s.chrome.origin]->bounds;
    auto next = s.prepareChrome(*content, SDL_Point{title.x, title.y});
    const auto &captionRecipe = next.requireCaption(s.captionRecipe);
    const bool revealing = s.reveal->active();
    auto selection = revealing ? s.captionSelection : s.selectCaption(*content, captionRecipe, s.captionFacts);
    auto visible = selection;
    if (revealing) {
        auto pending = selection;
        pending.message.text = s.reveal->target();
        (void)next.canvas->prepareLiveCaption(*next.caption, pending, RemoteTextStyle::ClippedBody);
        visible.message.text = s.reveal->text();
    }
    auto caption = next.canvas->prepareLiveCaption(*next.caption, visible, RemoteTextStyle::ClippedBody);
    auto reveal = revealing ? s.reveal : std::make_shared<CaptionReveal>(s.shared.data, caption.text);
    next.canvas->publishCaption(std::move(caption));
    auto movement = s.movement;
    if (movement) {
        for (std::size_t i = 0; i < next.controls().size(); ++i) {
            const auto previous = s.chrome.roleIndex(next.roles[i]).value_or(s.chrome.origin);
            const auto &before = s.chrome.controls()[previous]->bounds;
            const auto &after = next.controls()[i]->bounds;
            movement->rebase(i, *s.movement, previous, {after.x - before.x, after.y - before.y});
        }
    }

    s.chrome = std::move(next);
    s.captionSelection = std::move(selection);
    s.reveal = std::move(reveal);
    s.movement = std::move(movement);
    s.accepted = std::move(content);
    s.now = now;
    ++s.serial;
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}
bool VoiceAnalyserWindow::animating() const {
    return active() && (_state->session.state()->speed || _state->movement ||
        (_state->reveal && _state->reveal->active()));
}
std::string_view VoiceAnalyserWindow::inputPreparationPhase() const {
    return TaskInputPreparation::voiceAnalysers;
}

void VoiceAnalyserWindow::prepareInput(std::uint32_t now) noexcept { _state->now = now; }
void VoiceAnalyserWindow::update(std::uint32_t now, bool blocked) {
    auto &s = *_state;
    s.now = now;
    if (!active()) { s.retire(); return; }
    const auto input = s.chrome.input;
    const auto releases = input->take(blocked);
    if (releases.any()) {
        for (const auto index : s.chrome.inputOrder) {
            const auto *action = input->action(releases, index);
            if (!action) continue;
            s.dispatch(*action);
            if (!s.active()) { s.retire(); return; }
        }
    }
    if (s.movement) {
        if (s.serial == UINT64_MAX) throw std::runtime_error("Voice Analyser view identity is exhausted");
        if (s.movement->advance(s.chrome.controls(), now)) s.movement.reset();
        ++s.serial;
    }
    if (s.reveal) {
        s.reveal->update(now);
        if (s.reveal->text() != s.chrome.body->caption) {
            if (s.serial == UINT64_MAX) throw std::runtime_error("Voice Analyser view identity is exhausted");
            auto selection = s.captionSelection;
            selection.message.text = s.reveal->text();
            auto next = s.chrome.canvas->prepareLiveCaption(*s.chrome.caption, selection, RemoteTextStyle::ClippedBody);
            s.chrome.canvas->publishCaption(std::move(next));
            ++s.serial;
        }
    }
    const auto &follow = s.session.state()->speed ? s.chrome.follow.running : s.chrome.follow.paused;
    if (!blocked && follow && s.session.voiceAnalyser(s.handle)->followMouse &&
        s.session.tasks()->selected() == s.handle) {
        if (const auto p = s.buttons.pointerPosition()) {
            if (s.serial == UINT64_MAX) throw std::runtime_error("Voice Analyser view identity is exhausted");
            const auto origin = offsetPanelPoint(*p, follow->x, follow->y);
            Movement::place(s.chrome.controls(), s.chrome.offsets, origin);
            s.movement.reset();
            ++s.serial;
            raise();
        }
    }
}
void VoiceAnalyserWindow::raise() {
    if (active()) _state->chrome.raise(_state->buttons);
}
void VoiceAnalyserWindow::draw() {
    if (!active()) return;
    auto &s = *_state;
    s.chrome.canvas->signals(0, s.chrome.controls()[s.chrome.play]->visible);
    s.chrome.canvas->draw(false, {}, false, s.session.voiceAnalyser(s.handle)->waveform);
}
} // namespace HackerElite
