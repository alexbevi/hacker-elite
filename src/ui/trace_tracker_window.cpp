// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/trace_tracker_window.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
struct Clip {
    SDL_Renderer &renderer;
    bool enabled;
    SDL_Rect previous{};
    explicit Clip(SDL_Renderer &r) : renderer(r), enabled(SDL_RenderClipEnabled(&r)) {
        check(SDL_GetRenderClipRect(&r, &previous));
    }
    ~Clip() { SDL_SetRenderClipRect(&renderer, enabled ? &previous : nullptr); }
};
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
} // namespace
struct TraceTrackerWindow::State final : TraceTrackerPresentation {
    SDL_Renderer &renderer;
    const IcuData &data;
    const ContentSet &content;
    std::string locale;
    const FontSet &fonts;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    std::vector<SoundCommand> &audio;
    std::uint64_t revision;
    bool reference, alive = true, closeRequested = false, audioRequested = false;
    std::uint32_t started, now;
    TaskClock clock;
    std::array<std::shared_ptr<Button>, 3> controls;
    std::array<std::unique_ptr<ImageTexture>, 3> close, on, off;
    TextRenderer legacy, shaped;
    Caption caption;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string l, const FontSet &f, ButtonManager &b,
          GameSession &s, TaskHandle h, std::vector<SoundCommand> &a, std::uint32_t time, bool local)
        : renderer(r), data(d), content(c), locale(std::move(l)), fonts(f), buttons(b), session(s), handle(h), audio(a),
          revision(s.revision()), reference(!local && locale == "en"), started(time), now(time),
          legacy(r, f.get(FontRole::Small)), shaped(r, f.cascade(FontRole::Small)) {}
    ~State() { retire(); }
    bool active() const noexcept override {
        return alive && session.revision() == revision && session.tasks() && session.tasks()->active() &&
               session.traceTracker(handle) &&
               std::ranges::all_of(controls, [&](const auto &b) { return b && buttons.contains(b); });
    }
    void retire() noexcept {
        alive = false;
        for (const auto &control : controls)
            if (control) buttons.remove(control);
    }
    CatalogSelection text(const TraceTrackerState &value) const {
        constexpr std::array keys{"title",           "status.traced",   "status.none",       "status.begun",
                                  "status.progress", "status.imminent", "status.percentage", "status.seconds",
                                  "status.estimate"};
        MessageArguments args;
        if (value.caption == TraceTrackerCaption::Percentage) args.emplace("percentage", std::int64_t(value.value));
        if (value.caption == TraceTrackerCaption::Seconds || value.caption == TraceTrackerCaption::Estimate)
            args.emplace("seconds", std::int64_t(value.value));
        if (value.caption == TraceTrackerCaption::Estimate) args.emplace("estimate", std::int64_t(value.estimate));
        return content.catalogs().format(locale,
                                         "org.hackerelite.base:trace-tracker.ui." +
                                             std::string(keys.at(static_cast<std::size_t>(value.caption))),
                                         args);
    }
    Caption prepareCaption(const TraceTrackerState &value) {
        const auto selected = text(value);
        if (selected.message.text.find_first_of("\r\n\v\f") != std::string::npos)
            throw std::runtime_error("Trace Tracker captions must be single lines");
        Caption result{selected.message.text, {}, 0};
        if (reference && selected.provider == "org.hackerelite.base" && selected.message.locale == "en" &&
            std::ranges::all_of(result.text, [](unsigned char c) { return c < 128; }))
            result.width = fonts.get(FontRole::Small).layoutLegacy(result.text).width;
        else {
            result.shaped = prepareTextLine(data, result.text, selected.message.locale, "trace-tracker.caption", fonts,
                                            {0, 0, 100, 13}, FontRole::Small);
            result.width = result.shaped->lines.front().right - result.shaped->lines.front().left;
        }
        drawCaption(result, {0, 0, 100, 13}, 0);
        return result;
    }
    void drawCaption(const Caption &value, SDL_Rect box, std::uint8_t opacity) {
        Clip clip(renderer);
        check(SDL_SetRenderClipRect(&renderer, &box));
        const int x = box.x + box.w / 2 - value.width / 2, baseline = box.y + 2 + box.h / 2;
        if (value.shaped) {
            const auto &line = value.shaped->lines.front();
            shaped.drawShaped(line.shaped.runs, x - line.left, baseline, {255, 255, 255}, opacity);
        } else legacy.drawLegacy(value.text, x, baseline, {255, 255, 255}, opacity);
    }
    std::unique_ptr<TraceTrackerCommit> prepare(const TraceTrackerUpdate &change) override {
        if (!active()) throw std::runtime_error("Trace Tracker view is no longer current");
        auto next = prepareCaption(change.state);
        auto copy = next.text;
        std::optional<SoundCommand> sound;
        if (change.beep) {
            if (audio.size() == maxPendingSoundCommands) throw std::runtime_error("Trace Tracker sound queue is full");
            sound = PlaySound{"sounds/tracebleep.wav", .25f};
            audio.reserve(audio.size() + 1);
        }
        return std::make_unique<Commit>(
            [this, next = std::move(next), copy = std::move(copy), sound = std::move(sound)]() mutable {
                caption = std::move(next);
                controls[0]->caption.swap(copy);
                if (sound) audio.push_back(std::move(*sound));
            });
    }
};
TraceTrackerWindow::TraceTrackerWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
                                       std::string locale, const FontSet &fonts, const Resources &resources,
                                       ButtonManager &buttons, GameSession &session, TaskHandle task,
                                       std::vector<SoundCommand> &audio, std::uint32_t now, bool localized,
                                       TaskClock clock)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), fonts, buttons, session, task, audio,
                                     now, localized)) {
    auto &s = *_state;
    s.clock = clock ? std::move(clock) : TaskClock([&s] { return s.now; });
    if (!session.traceTracker(task)) throw std::runtime_error("Trace Tracker task is not current");
    ButtonManager::Replacement replacement(buttons, {});
    constexpr std::array names{"tracetracker_display ", "tracetracker_close ", "tracetracker_audio "};
    constexpr std::array boxes{SDL_Rect{25, 300, 100, 13}, SDL_Rect{125, 300, 13, 13}, SDL_Rect{5, 300, 20, 13}};
    const std::weak_ptr<State> weak = _state;
    for (std::size_t i = 0; i < 3; ++i) {
        auto id = std::string(names[i]) + std::to_string(task.instance);
        if (buttons.get(id)) throw std::runtime_error("Trace Tracker control is already registered");
        s.controls[i] = buttons.add(std::move(id), boxes[i]);
        for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            s.controls[i]->on(action, {});
        if (!i) continue;
        s.controls[i]->on(PointerAction::Up, [weak, i](Button &) {
            if (auto owner = weak.lock(); owner && owner->active()) {
                if (i == 1) owner->closeRequested = true;
                else owner->audioRequested = true;
            }
        });
        s.controls[i]->on(PointerAction::Down, [weak](Button &b) {
            if (auto owner = weak.lock(); owner && owner->active()) owner->buttons.press(owner->buttons.get(b.id()));
        });
        s.controls[i]->on(PointerAction::Move, [weak](Button &b) {
            if (auto owner = weak.lock(); owner && owner->active())
                owner->buttons.hover(owner->buttons.get(b.id()), owner->now);
        });
    }
    for (const auto &[i, key] :
         std::array{std::pair{0, "title"}, std::pair{1, "close.tooltip"}, std::pair{2, "audio.tooltip"}}) {
        auto tip = content.catalogs()
                       .lookup(s.locale, "org.hackerelite.base:trace-tracker.ui." + std::string(key))
                       .message.text;
        buttons.validateTooltip(tip);
        s.controls[i]->tooltip = std::move(tip);
    }
    for (std::size_t i = 0; i < 3; ++i) {
        const auto suffix = std::array{".tif", "_h.tif", "_c.tif"}[i];
        for (const auto &[name, target] :
             std::array{std::pair{"graphics/close", &s.close}, std::pair{"graphics/software/audioon", &s.on},
                        std::pair{"graphics/software/audiooff", &s.off}}) {
            const std::string path = std::string(name) + suffix;
            auto image = decodeTiff(resources.read(path), path);
            image.setAlpha(.85f);
            (*target)[i] = std::make_unique<ImageTexture>(renderer, image);
        }
    }
    for (int i = 0; i <= static_cast<int>(TraceTrackerCaption::Estimate); ++i) {
        TraceTrackerState value;
        value.caption = static_cast<TraceTrackerCaption>(i);
        (void)s.prepareCaption(value);
    }
    auto initial = *session.traceTracker(task);
    initial.recreate();
    auto publication = s.prepare({initial, false});
    SoundCommand cache = CacheSound{"sounds/tracebleep.wav"};
    if (audio.size() == maxPendingSoundCommands) throw std::runtime_error("Trace Tracker sound queue is full");
    audio.reserve(audio.size() + 1);
    session.attachTraceTracker(task, _state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    publication->publish();
    audio.push_back(std::move(cache));
}
TraceTrackerWindow::~TraceTrackerWindow() { _state->retire(); }
TaskHandle TraceTrackerWindow::task() const { return _state->handle; }
bool TraceTrackerWindow::active() const { return _state->active(); }
bool TraceTrackerWindow::animating() const {
    return active() && (_state->now - _state->started < 500 ||
                        (_state->session.security() && _state->session.security()->progress.tracing));
}
void TraceTrackerWindow::update(std::uint32_t now, bool blocked) {
    auto &s = *_state;
    s.now = now;
    if (!active()) {
        s.retire();
        return;
    }
    const auto elapsed = std::min(now - s.started, 500u);
    // Desktop keeps a 1024x768 logical canvas, including when its window is resized.
    constexpr int targetX = 1024 - 115, targetY = 768 - 15;
    const int x =
        elapsed == 500 ? targetX : 25 + static_cast<int>(static_cast<double>((targetX - 25) / 500.f) * elapsed);
    const int y =
        elapsed == 500 ? targetY : 300 + static_cast<int>(static_cast<double>((targetY - 300) / 500.f) * elapsed);
    s.controls[0]->bounds = {x, y, 100, 13};
    s.controls[1]->bounds = {x + 100, y, 13, 13};
    s.controls[2]->bounds = {x - 20, y, 20, 13};
    const bool close = std::exchange(s.closeRequested, false), audio = std::exchange(s.audioRequested, false);
    if (blocked) return;
    if (close) {
        try {
            s.session.tasks()->remove(s.handle, TaskRetirement::Closed);
        } catch (...) {
            if (!s.session.tasks()->active()) s.session.tasks()->cancel();
            throw;
        }
        s.retire();
    } else if (audio) s.session.toggleTraceTrackerAudio(s.handle);
}
void TraceTrackerWindow::raise() {
    for (const auto &b : _state->controls)
        if (_state->buttons.contains(b)) _state->buttons.bringToFront(b->id());
}
void TraceTrackerWindow::draw() {
    auto &s = *_state;
    if (!active()) return;
    Clip clip(s.renderer);
    const auto &b = s.controls[0]->bounds;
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
    s.drawCaption(s.caption, b, s.buttons.state(s.controls[0]) == ButtonState::Normal ? 217 : 255);
    check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    const auto &c = s.controls[1]->bounds;
    s.close[static_cast<unsigned>(s.buttons.state(s.controls[1]))]->draw(c.x, c.y, ImageDrawMode::Blend);
    const auto &a = s.controls[2]->bounds;
    const bool on = s.session.traceTracker(s.handle)->audio;
    (on ? s.on[0] : s.off[2])->draw(a.x, a.y, ImageDrawMode::Blend);
}
} // namespace HackerElite
