// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/voice_analyser_window.h"
#include "app/task_input_preparation.h"
#include "app/task_panel.h"
#include "app/view_arguments.h"
#include "app/view_audio.h"
#include "app/view_canvas.h"
#include "app/view_order.h"
#include "content/view_action.h"
#include "ui/render_state.h"
#include "ui/caption_reveal.h"
#include "ui/panel_motion.h"
#include <algorithm>

namespace HackerElite {
namespace {
struct Commit final : VoiceAnalyserCommit {
    std::function<bool()> valid;
    std::function<void()> operation;
    Commit(std::function<bool()> v, std::function<void()> f) : valid(std::move(v)), operation(std::move(f)) {}
    bool current() const noexcept override { return valid(); }
    void publish() noexcept override { operation(); }
};
constexpr std::array<std::string_view, 5> roles{"title", "close", "status", "waveform", "play"};
constexpr std::array<std::string_view, 9> captionRecipes{"awaiting-voice", "awaiting-data", "recording", "analysing",
    "analysed", "playing", "played", "downloading", "downloaded"};

struct Timing {
    std::uint32_t graphemeInterval, moveDuration;
};

struct Chrome {
    std::unique_ptr<ViewCanvas> canvas;
    std::array<std::shared_ptr<Button>, roles.size()> controls;
    std::array<SDL_Point, roles.size()> offsets{};
    std::array<std::string, captionRecipes.size()> captions;
    std::optional<std::size_t> caption;
    std::optional<Timing> timing;
    PointerFollow follow;
    std::array<std::size_t, roles.size()> inputOrder{};
    std::array<bool, std::size_t(VoiceAnalyserPhase::Stored) + 1> playByPhase{};

    void showPhase(VoiceAnalyserPhase phase) const noexcept {
        controls.back()->visible = playByPhase[std::size_t(phase)];
    }
};

std::size_t indexOf(std::span<const std::string_view> names, std::string_view name) {
    const auto found = std::ranges::find(names, name);
    if (found == names.end()) throw std::runtime_error("Unknown Voice Analyser role or caption");
    return static_cast<std::size_t>(found - names.begin());
}

struct Movement {
    std::array<PanelMotion, 5> points;
    std::array<SDL_Point, 5> sizes;
};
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
    std::array<std::optional<std::string>, roles.size()> requested;
    std::function<std::optional<VoicePhoneObservation>()> observePhone;
    VoiceAnalyserClock clock;
    VoicePlaybackPreparation playback;
    TaskWindowActionHandler routeAction;
    std::shared_ptr<CaptionReveal> reveal;
    CatalogSelection captionSelection;
    std::size_t captionRecipe = 0;
    std::int32_t percentage = 0;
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
            session.voiceAnalyser(handle) && std::ranges::all_of(chrome.controls, [&](const auto &b) { return b && buttons.contains(b); });
    }
    void retire() noexcept {
        if (!std::exchange(alive, false)) return;
        for (const auto &b : chrome.controls) if (b) buttons.remove(b);
    }
    double time() const override { return clock(); }
    std::optional<VoicePhoneObservation> phone() const override { return active() && observePhone ? observePhone() : std::nullopt; }
    const ContentSet &content() const { return accepted ? *accepted : *shared.content; }
    CatalogSelection selectCaption(const ContentSet &source, const Chrome &layout,
                                   std::size_t recipe, std::int32_t value) const {
        MessageArguments arguments;
        if (captionRecipes.at(recipe) == "downloading") arguments.emplace("percentage", std::int64_t(value));
        return source.viewText(target, shared.locale, layout.captions.at(recipe), arguments);
    }
    std::optional<std::size_t> chooseCaption(const VoiceAnalyserChange &change) const {
        const auto before = session.voiceAnalyser(handle)->phase;
        const auto phase = change.state.phase;
        const std::array<ScriptValue, 5> args{
            double(session.tasks()->record(handle)->version),
            reveal ? std::string(voiceAnalyserPhaseName(before)) : std::string{},
            std::string(voiceAnalyserPhaseName(phase)), std::int64_t(change.workUnits), std::int64_t(change.state.percentage),
        };
        const auto recipe = content().invokeView("hacker-elite:voice-analyser-captions", "handle", args, {});
        if (!recipe.empty()) return indexOf(captionRecipes, recipe);
        if (!reveal) throw std::runtime_error("Voice Analyser requires an initial caption");
        return {};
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
    std::optional<std::size_t> interactiveRole(const Button &button) const {
        if (!active() || !button.visible) return {};
        const auto found = std::ranges::find_if(chrome.controls, [&](const auto &control) { return control.get() == &button; });
        if (found == chrome.controls.end()) return {};
        return static_cast<std::size_t>(found - chrome.controls.begin());
    }

    Chrome prepareChrome(const ContentSet &source, std::optional<SDL_Point> anchor = {}) {
        using enum ScriptKind;
        using namespace ViewArguments;
        Chrome next;
        next.follow = composePointerFollow(source, "hacker-elite:voice-analyser-pointer-follow");
        next.inputOrder = orderedIndices(source.invokeView("hacker-elite:voice-analyser-input-order", "handle", {}, {}),
                                         roles, "Voice Analyser input order");
        for (std::size_t i = 0; i < next.playByPhase.size(); ++i) {
            const std::array<ScriptValue, 1> args{std::string(voiceAnalyserPhaseName(static_cast<VoiceAnalyserPhase>(i)))};
            const auto result = source.invokeView("hacker-elite:voice-analyser-play", "handle", args, {});
            if (result != "show" && result != "hide")
                throw std::runtime_error("Invalid Voice Analyser Play visibility");
            next.playByPhase[i] = result == "show";
        }
        const auto current = [weak = weak_from_this()](const Button &button) {
            auto owner = weak.lock();
            auto role = owner ? owner->interactiveRole(button) : std::nullopt;
            return std::pair{std::move(owner), role};
        };
        next.canvas = std::make_unique<ViewCanvas>(renderer, ViewSource(shared, source), buttons, messages, target, now,
            [current](const auto &control, std::string action) {
                control->on(PointerAction::Move, [current](Button &button) {
                    if (auto [owner, role] = current(button); role) owner->buttons.hover(owner->chrome.controls[*role], owner->now);
                });
                control->on(PointerAction::Down, [current](Button &button) {
                    if (auto [owner, role] = current(button); role) owner->buttons.press(owner->chrome.controls[*role]);
                });
                control->on(PointerAction::Up, [current, action = std::move(action)](Button &button) {
                    if (auto [owner, role] = current(button); role) owner->requested[*role] = action;
                });
            });
        auto hosts = next.canvas->bindings();
        hosts.push_back({"anchor", {String, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto role = indexOf(roles, string(args[0]));
            const auto &controls = next.canvas->registrations();
            if (controls.empty() || next.controls[role] || std::ranges::find(next.controls, controls.back()) != next.controls.end())
                throw std::runtime_error("Invalid or duplicate Voice Analyser anchor");
            next.controls[role] = controls.back();
            next.offsets[role] = {number(args[1], -1023, 1023), number(args[2], -767, 767)};
            return {};
        }});
        hosts.push_back({"live_body", {}, Nil, [&](auto) -> ScriptValue {
            const auto &controls = next.canvas->registrations();
            if (controls.empty() || controls.back() != next.controls[2] || next.caption)
                throw std::runtime_error("Live body requires the status region");
            next.caption = next.canvas->bindBodyCaption();
            return {};
        }});
        hosts.push_back({"caption", {String, String}, Nil, [&](auto args) -> ScriptValue {
            auto &key = next.captions[indexOf(captionRecipes, string(args[0]))];
            if (!key.empty() || string(args[1]).empty()) throw std::runtime_error("Invalid or duplicate Voice Analyser caption");
            key = string(args[1]);
            return {};
        }});
        hosts.push_back({"timing", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            if (next.timing) throw std::runtime_error("Duplicate Voice Analyser timing");
            next.timing = Timing{static_cast<std::uint32_t>(number(args[0], 1, 60000)),
                                 static_cast<std::uint32_t>(number(args[1], 1, 60000))};
            return {};
        }});
        const std::array<ScriptValue, 2> args{viewState, std::to_string(handle.instance)};
        if (source.invokeView(target, "compose", args, std::move(hosts)) != "window" || !next.caption || !next.timing ||
            next.canvas->registrations().size() != roles.size() ||
            std::ranges::any_of(next.controls, [](const auto &control) { return !control; }) ||
            std::ranges::any_of(next.captions, [](const auto &key) { return key.empty(); }))
            throw std::runtime_error("Incomplete Voice Analyser layout");
        if (anchor) {
            const auto &title = next.controls[0]->bounds;
            const auto delta = SDL_Point{anchor->x - title.x, anchor->y - title.y};
            for (const auto &control : next.controls) {
                control->bounds.x += delta.x;
                control->bounds.y += delta.y;
            }
        }
        for (const auto &button : next.controls) buttons.bringToFront(button->id());
        for (std::size_t i = 0; i < captionRecipes.size(); ++i)
            (void)next.canvas->prepareLiveCaption(*next.caption,
                selectCaption(source, next, i, INT32_MIN), RemoteTextStyle::ClippedBody);
        next.showPhase(session.voiceAnalyser(handle)->phase);
        return next;
    }
    std::unique_ptr<VoiceAnalyserCommit> prepare(const VoiceAnalyserChange &change) override {
        if (!active() || serial == UINT64_MAX) throw std::runtime_error("Voice Analyser view is no longer current");
        const auto recipe = chooseCaption(change);
        std::optional<ViewCanvas::Caption> next;
        auto animation = reveal;
        auto selection = captionSelection;
        if (recipe) {
            selection = selectCaption(content(), chrome, *recipe, change.state.percentage);
            auto full = chrome.canvas->prepareLiveCaption(*chrome.caption, selection, RemoteTextStyle::ClippedBody);
            if (!reveal) {
                animation = std::make_shared<CaptionReveal>(shared.data, full.text);
                next = std::move(full);
            } else {
                animation = std::make_shared<CaptionReveal>(shared.data, chrome.controls[2]->caption);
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
            Movement move{};
            for (std::size_t i = 0; i < chrome.controls.size(); ++i) {
                const auto &bounds = chrome.controls[i]->bounds;
                const auto to = offsetPanelPoint({p.x, p.y}, chrome.offsets[i].x, chrome.offsets[i].y);
                move.points[i] = PanelMotion({bounds.x, bounds.y}, to, now, chrome.timing->moveDuration,
                                             PanelMotion::Sampling::FloatRate);
                move.sizes[i] = {bounds.w, bounds.h};
            }
            motion = move;
        }
        std::optional<PlaySound> sound;
        if (change.playVoice) {
            if (audio.size() >= maxPendingSoundCommands) throw std::runtime_error("Voice Analyser sound queue is full");
            const std::array<ScriptValue, 1> args{std::int64_t(*change.playVoice)};
            const auto result = content().invokeView("hacker-elite:voice-analyser-audio", "handle", args,
                                                     {ViewAudio::cue("play", sound)});
            if (!result.empty() || !sound)
                throw std::runtime_error("Voice Analyser audio must request one cue and return an empty string");
            audio.reserve(audio.size() + 1);
        }
        std::shared_ptr<VoiceAnalyserCommit> child;
        if (playback && change.playback != VoicePlaybackAction::None)
            child = playback(change.playback, change.state.sample.name);
        return std::make_unique<Commit>([this, expected = serial, child] {
                return active() && serial == expected && (!child || child->current());
            },
            [this, next = std::move(next),
            animation = std::move(animation), selection = std::move(selection), motion,
            recipe, value = change.state.percentage, phase = change.state.phase, sound = std::move(sound), child]() mutable {
                chrome.showPhase(phase);
                if (next) chrome.canvas->publishCaption(std::move(*next));
                if (recipe) {
                    captionRecipe = *recipe;
                    percentage = value;
                }
                reveal = std::move(animation);
                captionSelection = std::move(selection);
                movement = motion;
                if (sound) audio.push_back(std::move(*sound));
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
    const auto &controls = _state->chrome.controls;
    return button && active() && std::ranges::find(controls, button) != controls.end();
}
void VoiceAnalyserWindow::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    auto &s = *_state;
    if (!active() || s.serial == UINT64_MAX || std::ranges::any_of(s.requested, [](const auto &pending) { return pending.has_value(); }))
        throw std::runtime_error("Voice Analyser reload is inactive");

    RenderState restore(s.renderer);
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, s.chrome.controls);
    const auto &title = s.chrome.controls[0]->bounds;
    auto next = s.prepareChrome(*content, SDL_Point{title.x, title.y});
    const bool revealing = s.reveal->active();
    auto selection = revealing ? s.captionSelection : s.selectCaption(*content, next, s.captionRecipe, s.percentage);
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
        for (std::size_t i = 0; i < next.controls.size(); ++i) {
            const auto &before = s.chrome.controls[i]->bounds;
            const auto &after = next.controls[i]->bounds;
            movement->points[i].translate({after.x - before.x, after.y - before.y});
            movement->sizes[i] = {after.w, after.h};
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
    const auto requested = std::exchange(s.requested, {});
    if (!blocked) {
        for (const auto role : s.chrome.inputOrder) {
            if (!requested[role] || !s.interactiveRole(*s.chrome.controls[role])) continue;
            s.dispatch(*requested[role]);
            if (!s.active()) { s.retire(); return; }
        }
    }
    if (s.movement) {
        if (s.serial == UINT64_MAX) throw std::runtime_error("Voice Analyser view identity is exhausted");
        const auto &move = *s.movement;
        for (std::size_t i = 0; i < s.chrome.controls.size(); ++i) {
            const auto point = move.points[i].position(now);
            s.chrome.controls[i]->bounds = {point.x, point.y, move.sizes[i].x, move.sizes[i].y};
        }
        if (move.points.front().finished(now)) s.movement.reset();
        ++s.serial;
    }
    if (s.reveal) {
        s.reveal->update(now);
        if (s.reveal->text() != s.chrome.controls[2]->caption) {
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
            std::array<SDL_Point, 5> positions;
            for (std::size_t i = 0; i < s.chrome.controls.size(); ++i)
                positions[i] = offsetPanelPoint(origin, s.chrome.offsets[i].x, s.chrome.offsets[i].y);
            s.movement.reset();
            for (std::size_t i = 0; i < s.chrome.controls.size(); ++i) {
                s.chrome.controls[i]->bounds.x = positions[i].x;
                s.chrome.controls[i]->bounds.y = positions[i].y;
            }
            ++s.serial;
            raise();
        }
    }
}
void VoiceAnalyserWindow::raise() {
    if (active()) for (const auto &b : _state->chrome.controls) _state->buttons.bringToFront(b->id());
}
void VoiceAnalyserWindow::draw() {
    if (!active()) return;
    auto &s = *_state;
    s.chrome.canvas->signals(0, s.chrome.controls.back()->visible);
    s.chrome.canvas->draw(false, {}, false, s.session.voiceAnalyser(s.handle)->waveform);
}
} // namespace HackerElite
