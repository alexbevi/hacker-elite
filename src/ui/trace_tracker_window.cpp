// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/trace_tracker_window.h"
#include "ui/restore_clip.h"
#include "ui/render_state.h"
#include "ui/task_view_layout.h"
#include "content/view_action.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
struct Commit final : TraceTrackerCommit {
    std::function<void()> operation;
    explicit Commit(std::function<void()> value) : operation(std::move(value)) {}
    void publish() noexcept override { operation(); }
};
struct Caption {
    std::string text;
    std::optional<TextBox> shaped;
    int width = 0;
};
constexpr std::array<std::string_view, 3> roles{"display", "close", "audio"};
constexpr std::array<std::string_view, 3> spriteRoles{"close", "audio-on", "audio-off"};
constexpr std::array<std::string_view, 9> phases{
    "title", "traced", "none", "begun", "progress", "imminent", "percentage", "seconds", "estimate"};

struct TraceLayout {
    std::array<TaskView::Control, roles.size()> controls;
    std::array<TaskView::SpriteSet, spriteRoles.size()> sprites;
    std::array<std::string, phases.size()> captions;
    SDL_Point destination{};
    std::uint32_t duration = 0;
    std::string cue;
    int gain = 0;

    SDL_Rect endBounds(const TaskView::Control &control) const {
        return {destination.x + control.offset.x, destination.y + control.offset.y,
                control.bounds.w, control.bounds.h};
    }
};

TraceLayout compose(const ContentSet &content, std::string_view target, std::string_view state, TaskHandle task) {
    using enum ScriptKind;
    using namespace ViewArguments;
    TraceLayout layout;
    const std::array<ScriptValue, 2> args{std::string(state), std::to_string(task.instance)};
    const auto result = content.invokeView(target, "compose", args, {
        TaskView::controlBinding(roles, layout.controls),
        TaskView::spriteBinding(spriteRoles, layout.sprites),
        TaskView::captionBinding(phases, layout.captions),
        {"entrance", {Integer, Integer, Integer}, Nil, [&](auto values) -> ScriptValue {
            if (layout.duration) throw std::runtime_error("Duplicate Trace Tracker entrance");
            layout.destination = {number(values[0], 0, 1023), number(values[1], 0, 767)};
            layout.duration = number(values[2], 1, 10000);
            return {};
        }},
        {"beep", {String, Integer}, Nil, [&](auto values) -> ScriptValue {
            const auto &path = string(values[0]);
            if (!layout.cue.empty() || !viewAssetName(path) || !path.starts_with("sounds/") || !path.ends_with(".wav"))
                throw std::runtime_error("Invalid or duplicate Trace Tracker cue");
            layout.cue = path;
            layout.gain = number(values[1], 0, 100);
            return {};
        }},
    });
    if (result != "window" || !layout.duration || layout.cue.empty() || !layout.controls[0].action.empty() ||
        std::ranges::any_of(layout.captions, [](const auto &key) { return key.empty(); }) ||
        std::ranges::any_of(layout.sprites, [](const auto &set) { return set.front().empty(); }))
        throw std::runtime_error("Incomplete Trace Tracker layout");
    for (const auto &control : layout.controls) {
        const auto box = layout.endBounds(control);
        if (control.id.empty() || !control.label.empty() || box.x < 0 || box.y < 0 ||
            box.x + box.w > 1024 || box.y + box.h > 768)
            throw std::runtime_error("Invalid Trace Tracker control layout");
    }
    return layout;
}

struct Chrome {
    TraceLayout layout;
    std::array<std::shared_ptr<Button>, roles.size()> controls;
    std::array<std::array<std::unique_ptr<ImageTexture>, 3>, spriteRoles.size()> textures;
    Caption caption;
};

int interpolate(int from, int to, std::uint32_t elapsed, std::uint32_t duration) {
    if (elapsed == duration) return to;
    return from + static_cast<int>(static_cast<double>((to - from) / float(duration)) * elapsed);
}
SDL_Rect position(const TraceLayout &layout, const TaskView::Control &spec, std::uint32_t elapsed) {
    const auto step = std::min(elapsed, layout.duration);
    auto end = layout.endBounds(spec);
    end.x = interpolate(spec.bounds.x, end.x, step, layout.duration);
    end.y = interpolate(spec.bounds.y, end.y, step, layout.duration);
    return end;
}
} // namespace
struct TraceTrackerWindow::State final : TraceTrackerPresentation, std::enable_shared_from_this<State> {
    SDL_Renderer &renderer;
    const IcuData &data;
    const ContentSet &base;
    const Resources &resources;
    std::shared_ptr<const ContentSet> accepted;
    std::string locale;
    const FontSet &fonts;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    std::vector<SoundCommand> &audio;
    std::uint64_t revision;
    bool reference, alive = true;
    std::array<bool, roles.size()> requested{};
    std::uint32_t started, now;
    TaskClock clock;
    std::string target, viewState;
    Chrome chrome;
    TextRenderer legacy, shaped;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string l, const FontSet &f,
          const Resources &res, ButtonManager &b, GameSession &s, TaskHandle h, std::vector<SoundCommand> &a,
          std::uint32_t time, bool local, std::string viewTarget, std::shared_ptr<const ContentSet> viewContent)
        : renderer(r), data(d), base(c), resources(res), accepted(std::move(viewContent)), locale(std::move(l)),
          fonts(f), buttons(b), session(s), handle(h), audio(a), revision(s.revision()),
          reference(!local && locale == "en"), started(time), now(time), target(std::move(viewTarget)),
          legacy(r, f.get(FontRole::Small)), shaped(r, f.cascade(FontRole::Small)) {}
    ~State() { retire(); }
    const ContentSet &content() const { return accepted ? *accepted : base; }
    bool active() const noexcept override {
        return alive && session.revision() == revision && session.tasks() && session.tasks()->active() &&
               session.traceTracker(handle) &&
               std::ranges::all_of(chrome.controls, [&](const auto &b) { return b && buttons.contains(b); });
    }
    void retire() noexcept {
        alive = false;
        for (const auto &control : chrome.controls)
            if (control) buttons.remove(control);
    }
    CatalogSelection text(const ContentSet &source, const TraceLayout &layout, const TraceTrackerState &value) const {
        MessageArguments args;
        if (value.caption == TraceTrackerCaption::Percentage) args.emplace("percentage", std::int64_t(value.value));
        if (value.caption == TraceTrackerCaption::Seconds || value.caption == TraceTrackerCaption::Estimate)
            args.emplace("seconds", std::int64_t(value.value));
        if (value.caption == TraceTrackerCaption::Estimate) args.emplace("estimate", std::int64_t(value.estimate));
        return source.viewText(target, locale, layout.captions.at(static_cast<std::size_t>(value.caption)), args);
    }
    Caption prepareCaption(const ContentSet &source, const TraceLayout &layout, const TraceTrackerState &value) {
        const auto selected = text(source, layout, value);
        if (selected.message.text.find_first_of("\r\n\v\f") != std::string::npos)
            throw std::runtime_error("Trace Tracker captions must be single lines");
        const SDL_Rect box{0, 0, layout.controls[0].bounds.w, layout.controls[0].bounds.h};
        Caption result{selected.message.text, {}, 0};
        if (reference && selected.provider == "hacker-elite" && selected.message.locale == "en" &&
            std::ranges::all_of(result.text, [](unsigned char c) { return c < 128; }))
            result.width = fonts.get(FontRole::Small).layoutLegacy(result.text).width;
        else {
            result.shaped = prepareTextLine(data, result.text, selected.message.locale, "trace-tracker.caption", fonts,
                                            box, FontRole::Small);
            result.width = result.shaped->lines.front().right - result.shaped->lines.front().left;
        }
        drawCaption(result, box, 0);
        return result;
    }
    void drawCaption(const Caption &value, SDL_Rect box, std::uint8_t opacity) {
        const RestoreClip clip(&renderer);
        check(SDL_SetRenderClipRect(&renderer, &box));
        const int x = box.x + box.w / 2 - value.width / 2, baseline = box.y + 2 + box.h / 2;
        if (value.shaped) {
            const auto &line = value.shaped->lines.front();
            shaped.drawShaped(line.shaped.runs, x - line.left, baseline, {255, 255, 255}, opacity);
        } else legacy.drawLegacy(value.text, x, baseline, {255, 255, 255}, opacity);
    }
    Chrome prepareChrome(const ContentSet &source, const TraceTrackerState &current,
                         std::uint32_t elapsed, bool settled) {
        Chrome next;
        next.layout = compose(source, target, viewState, handle);
        const std::weak_ptr<State> weak = weak_from_this();
        for (std::size_t i = 0; i < next.controls.size(); ++i) {
            const auto &spec = next.layout.controls[i];
            if (buttons.get(spec.id)) throw std::runtime_error("Trace Tracker control is already registered");
            auto &control = next.controls[i];
            control = buttons.add(spec.id, position(next.layout, spec, settled ? next.layout.duration : elapsed));
            if (!spec.tooltip.empty()) {
                control->tooltip = source.viewText(target, locale, spec.tooltip).message.text;
                buttons.validateTooltip(control->tooltip);
            }
            for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                control->on(action, {});
            if (spec.action.empty()) continue;
            const auto available = [weak, i](const Button &button) {
                auto owner = weak.lock();
                if (!owner || owner->chrome.controls[i].get() != &button || !owner->active())
                    return std::shared_ptr<State>{};
                return owner;
            };
            control->on(PointerAction::Up, [available, i](Button &b) {
                if (auto owner = available(b)) owner->requested[i] = true;
            });
            control->on(PointerAction::Down, [available, i](Button &b) {
                if (auto owner = available(b)) owner->buttons.press(owner->chrome.controls[i]);
            });
            control->on(PointerAction::Move, [available, i](Button &b) {
                if (auto owner = available(b)) owner->buttons.hover(owner->chrome.controls[i], owner->now);
            });
        }
        std::size_t bytes = 0;
        for (std::size_t group = 0; group < next.textures.size(); ++group) {
            const auto &sprites = next.layout.sprites[group];
            for (std::size_t i = 0; i < sprites.size(); ++i) {
                auto image = loadViewImage(resources, sprites[i], 85, group * sprites.size() + i, bytes);
                next.textures[group][i] = std::make_unique<ImageTexture>(renderer, image);
            }
        }
        for (std::size_t i = 0; i < phases.size(); ++i) {
            TraceTrackerState value;
            value.caption = static_cast<TraceTrackerCaption>(i);
            (void)prepareCaption(source, next.layout, value);
        }
        next.caption = prepareCaption(source, next.layout, current);
        next.controls[0]->caption = next.caption.text;
        return next;
    }
    std::unique_ptr<TraceTrackerCommit> prepare(const TraceTrackerUpdate &change) override {
        if (!active()) throw std::runtime_error("Trace Tracker view is no longer current");
        auto next = prepareCaption(content(), chrome.layout, change.state);
        auto copy = next.text;
        std::optional<SoundCommand> sound;
        if (change.beep) {
            if (audio.size() == maxPendingSoundCommands) throw std::runtime_error("Trace Tracker sound queue is full");
            sound = PlaySound{chrome.layout.cue, float(chrome.layout.gain) / 100.f};
            audio.reserve(audio.size() + 1);
        }
        return std::make_unique<Commit>(
            [this, next = std::move(next), copy = std::move(copy), sound = std::move(sound)]() mutable {
                chrome.caption = std::move(next);
                chrome.controls[0]->caption.swap(copy);
                if (sound) audio.push_back(std::move(*sound));
            });
    }
};
TraceTrackerWindow::TraceTrackerWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
                                       std::string locale, const FontSet &fonts, const Resources &resources,
                                       ButtonManager &buttons, GameSession &session, TaskHandle task,
                                       std::vector<SoundCommand> &audio, std::uint32_t now, bool localized,
                                       TaskClock clock, std::string target, std::shared_ptr<const ContentSet> accepted)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), fonts, resources, buttons, session,
                                     task, audio, now, localized, std::move(target), std::move(accepted))) {
    auto &s = *_state;
    s.clock = clock ? std::move(clock) : TaskClock([&s] { return s.now; });
    if (!session.traceTracker(task)) throw std::runtime_error("Trace Tracker task is not current");
    ButtonManager::Replacement replacement(buttons, {});
    s.viewState = s.content().invokeView(s.target, "open", {}, {});
    if (s.viewState.empty() || s.viewState.size() > 256)
        throw std::runtime_error("Invalid Trace Tracker view state");
    auto initial = *session.traceTracker(task);
    initial.recreate();
    s.chrome = s.prepareChrome(s.content(), initial, 0, false);
    SoundCommand cache = CacheSound{s.chrome.layout.cue};
    if (audio.size() == maxPendingSoundCommands) throw std::runtime_error("Trace Tracker sound queue is full");
    audio.reserve(audio.size() + 1);
    session.attachTraceTracker(task, _state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    audio.push_back(std::move(cache));
}
TraceTrackerWindow::~TraceTrackerWindow() { _state->retire(); }
TaskHandle TraceTrackerWindow::task() const { return _state->handle; }
bool TraceTrackerWindow::active() const { return _state->active(); }
bool TraceTrackerWindow::animating() const {
    return active() && (_state->now - _state->started < _state->chrome.layout.duration ||
                        (_state->session.security() && _state->session.security()->progress.tracing));
}
std::string_view TraceTrackerWindow::layoutView() const { return _state->target; }
bool TraceTrackerWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    const auto &controls = _state->chrome.controls;
    return button && active() && std::ranges::find(controls, button) != controls.end();
}
void TraceTrackerWindow::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    auto &s = *_state;
    if (!active() || std::ranges::any_of(s.requested, [](bool pending) { return pending; }))
        throw std::runtime_error("Trace Tracker reload is inactive");

    RenderState render(s.renderer);
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, s.chrome.controls);
    const auto elapsed = now - s.started;
    const bool settled = elapsed >= s.chrome.layout.duration;
    auto next = s.prepareChrome(*content, *s.session.traceTracker(s.handle), elapsed, settled);
    std::optional<SoundCommand> cache;
    if (next.layout.cue != s.chrome.layout.cue) {
        if (s.audio.size() == maxPendingSoundCommands) throw std::runtime_error("Trace Tracker sound queue is full");
        cache = CacheSound{next.layout.cue};
        s.audio.reserve(s.audio.size() + 1);
    }

    if (settled) s.started = now - next.layout.duration;
    s.now = now;
    s.chrome = std::move(next);
    s.accepted = std::move(content);
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
    if (cache) s.audio.push_back(std::move(*cache));
}
void TraceTrackerWindow::update(std::uint32_t now, bool blocked) {
    auto &s = *_state;
    s.now = now;
    if (!active()) {
        s.retire();
        return;
    }
    const auto elapsed = now - s.started;
    const auto &layout = s.chrome.layout;
    for (std::size_t i = 0; i < s.chrome.controls.size(); ++i)
        s.chrome.controls[i]->bounds = position(layout, layout.controls[i], elapsed);
    const auto requested = std::exchange(s.requested, {});
    if (blocked) return;
    for (std::size_t i = 0; i < requested.size(); ++i) {
        if (!requested[i]) continue;
        const std::array<ScriptValue, 2> args{s.viewState, layout.controls[i].action};
        auto result = handleView(s.content(), s.target, args);
        s.viewState = std::move(result.state);
        if (!result.command) continue;
        const auto &command = *result.command;
        if (!command.argument.empty()) throw std::runtime_error("Unexpected Trace Tracker command argument");
        if (command.name == "close") {
            try {
                s.session.tasks()->remove(s.handle, TaskRetirement::Closed);
            } catch (...) {
                if (!s.session.tasks()->active()) s.session.tasks()->cancel();
                throw;
            }
            s.retire();
            return;
        }
        if (command.name != "toggle-audio") throw std::runtime_error("Unknown Trace Tracker command");
        s.session.toggleTraceTrackerAudio(s.handle);
    }
}
void TraceTrackerWindow::raise() {
    for (const auto &b : _state->chrome.controls)
        if (_state->buttons.contains(b)) _state->buttons.bringToFront(b->id());
}
void TraceTrackerWindow::draw() {
    auto &s = *_state;
    if (!active()) return;
    const RestoreClip clip(&s.renderer);
    const auto &b = s.chrome.controls[0]->bounds;
    check(SDL_SetRenderClipRect(&s.renderer, &b));
    const auto *security = s.session.security();
    const float shade = std::clamp(
        s.session.traceTracker(s.handle)->highlight(s.clock, security && security->progress.tracing), 0.f, 1.f);
    const SDL_FColor lo{shade, shade, .4f, .5f}, hi{shade, shade, .7f, .5f};
    const std::array<SDL_Vertex, 4> vertices{{{{float(b.x), float(b.y)}, lo, {}},
                                              {{float(b.x + b.w), float(b.y)}, hi, {}},
                                              {{float(b.x), float(b.y + b.h)}, hi, {}},
                                              {{float(b.x + b.w), float(b.y + b.h)}, lo, {}}}};
    constexpr std::array<int, 6> indices{0, 1, 2, 1, 3, 2};
    SDL_BlendMode previous;
    check(SDL_GetRenderDrawBlendMode(&s.renderer, &previous));
    check(SDL_SetRenderDrawBlendMode(&s.renderer, SDL_BLENDMODE_BLEND));
    const bool drawn = SDL_RenderGeometry(&s.renderer, nullptr, vertices.data(), 4, indices.data(), 6);
    SDL_SetRenderDrawBlendMode(&s.renderer, previous);
    check(drawn);
    s.drawCaption(s.chrome.caption, b, s.buttons.state(s.chrome.controls[0]) == ButtonState::Normal ? 217 : 255);
    check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    const auto &c = s.chrome.controls[1]->bounds;
    s.chrome.textures[0][static_cast<unsigned>(s.buttons.state(s.chrome.controls[1]))]->draw(c.x, c.y, ImageDrawMode::Blend);
    const auto &a = s.chrome.controls[2]->bounds;
    const bool on = s.session.traceTracker(s.handle)->audio;
    (on ? s.chrome.textures[1][0] : s.chrome.textures[2][2])->draw(a.x, a.y, ImageDrawMode::Blend);
}
} // namespace HackerElite
