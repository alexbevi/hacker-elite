// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/voice_analyser_window.h"
#include "app/view_arguments.h"
#include "content/view_action.h"
#include "ui/render_state.h"
#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/view_image.h"
#include <algorithm>
#include <cmath>

namespace HackerElite {
namespace {
void check(bool ok) { if (!ok) throw std::runtime_error(SDL_GetError()); }
struct Commit final : VoiceAnalyserCommit {
    std::function<bool()> valid;
    std::function<void()> operation;
    Commit(std::function<bool()> v, std::function<void()> f) : valid(std::move(v)), operation(std::move(f)) {}
    bool current() const noexcept override { return valid(); }
    void publish() noexcept override { operation(); }
};
constexpr std::array<std::string_view, 5> roles{"title", "close", "status", "waveform", "play"};
constexpr std::array<std::string_view, 9> phases{"awaiting-voice", "awaiting-data", "recording", "analysing",
    "analysed", "playing", "played", "downloading", "downloaded"};

std::size_t indexOf(std::span<const std::string_view> names, std::string_view name) {
    const auto found = std::ranges::find(names, name);
    if (found == names.end()) throw std::runtime_error("Unknown Voice Analyser window role or phase");
    return static_cast<std::size_t>(found - names.begin());
}

struct VoiceLayout {
    struct Control {
        SDL_Rect bounds{};
        SDL_Point offset{};
        std::string id, action, label, tooltip;
        std::array<std::string, 3> sprites;
    };
    std::array<Control, 5> controls;
    std::array<std::string, 9> captions;
};

VoiceLayout compose(const ContentSet &content, std::string_view target, std::string_view state, TaskHandle handle) {
    using enum ScriptKind;
    using namespace ViewArguments;
    VoiceLayout layout;
    const std::array<ScriptValue, 2> args{std::string(state), std::to_string(handle.instance)};
    const auto result = content.invokeView(target, "compose", args, {
        {"control", {String, String, Integer, Integer, Integer, Integer, Integer, Integer, String, String, String},
            Nil, [&](auto values) -> ScriptValue {
                auto &control = layout.controls[indexOf(roles, string(values[0]))];
                const auto &id = string(values[1]);
                if (!control.id.empty() || id.empty() || id.size() > 128 || id.find(char(0)) != id.npos)
                    throw std::runtime_error("Invalid or duplicate Voice Analyser control");
                control.id = id;
                control.bounds = region(values.subspan(2, 4));
                control.offset = {number(values[6], -1023, 1023), number(values[7], -767, 767)};
                control.action = string(values[8]);
                control.label = string(values[9]);
                control.tooltip = string(values[10]);
                if (control.action.size() > 64)
                    throw std::runtime_error("Voice Analyser action is too long");
                return {};
            }},
        {"sprites", {String, String, String, String}, Nil, [&](auto values) -> ScriptValue {
            const auto role = indexOf(roles, string(values[0]));
            auto &sprites = layout.controls[role].sprites;
            if ((role != 1 && role != 4) || !sprites.front().empty())
                throw std::runtime_error("Invalid or duplicate Voice Analyser sprites");
            for (std::size_t i = 0; i < sprites.size(); ++i) {
                const auto &name = string(values[i + 1]);
                if (!viewAssetName(name) || !name.ends_with(".tif"))
                    throw std::runtime_error("Invalid Voice Analyser sprite");
                sprites[i] = name;
            }
            return {};
        }},
        {"caption", {String, String}, Nil, [&](auto values) -> ScriptValue {
            auto &key = layout.captions[indexOf(phases, string(values[0]))];
            if (!key.empty() || string(values[1]).empty())
                throw std::runtime_error("Invalid or duplicate Voice Analyser caption");
            key = string(values[1]);
            return {};
        }},
    });
    const auto missing = [](const auto &key) { return key.empty(); };
    if (result != "window" || layout.controls[0].label.empty() ||
        layout.controls[1].sprites.front().empty() || layout.controls[4].sprites.front().empty() ||
        std::ranges::any_of(layout.captions, missing) ||
        std::ranges::any_of(layout.controls, [&](const auto &control) { return missing(control.id); }))
        throw std::runtime_error("Incomplete Voice Analyser layout");
    return layout;
}

struct Movement {
    std::array<SDL_Rect, 5> from, to;
    std::uint32_t started;
};
} // namespace
struct VoiceAnalyserWindow::State final : VoiceAnalyserPresentation {
    SDL_Renderer &renderer;
    const IcuData &data;
    const ContentSet &content;
    std::string locale;
    const FontSet &fonts;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    std::vector<SoundCommand> &audio;
    std::uint64_t revision, serial = 0;
    std::uint32_t now;
    bool reference, alive = true;
    std::string target, viewState;
    VoiceLayout layout;
    std::array<bool, 5> requested{};
    std::function<std::optional<VoicePhoneObservation>()> observePhone;
    VoiceAnalyserClock clock;
    VoicePlaybackPreparation playback;
    std::array<std::shared_ptr<Button>, 5> controls;
    std::array<std::unique_ptr<ImageTexture>, 3> close, play;
    ButtonBackgrounds backgrounds;
    TextRenderer legacy, shaped;
    RemoteText title;
    std::shared_ptr<RemoteText> caption;
    std::shared_ptr<CaptionReveal> reveal;
    CatalogSelection captionSelection;
    VoiceAnalyserCaption captionKind = VoiceAnalyserCaption::AwaitingVoice;
    std::int32_t percentage = 0;
    std::optional<Movement> movement;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string l, const FontSet &f, const Theme &theme,
        ButtonManager &b, GameSession &s, TaskHandle h, std::vector<SoundCommand> &a, std::uint32_t tick, bool local,
        std::function<std::optional<VoicePhoneObservation>()> phone, VoiceAnalyserClock timer, VoicePlaybackPreparation playback, std::string viewTarget)
        : renderer(r), data(d), content(c), locale(std::move(l)), fonts(f), buttons(b), session(s), handle(h),
          audio(a), revision(s.revision()), now(tick), reference(!local && locale == "en"), target(std::move(viewTarget)),
          observePhone(std::move(phone)), clock(std::move(timer)), playback(std::move(playback)), backgrounds(r, theme),
          legacy(r, f.get(FontRole::Small)), shaped(r, f.cascade(FontRole::Small)) {
        if (!clock) clock = [] { return double(SDL_GetTicksNS()) / 1000000.0; };
    }
    ~State() { retire(); }
    bool active() const noexcept override {
        return alive && session.revision() == revision && session.tasks() && session.tasks()->active() &&
            session.voiceAnalyser(handle) && std::ranges::all_of(controls, [&](const auto &b) { return b && buttons.contains(b); });
    }
    void retire() noexcept {
        if (!std::exchange(alive, false)) return;
        for (const auto &b : controls) if (b) buttons.remove(b);
    }
    double time() const override { return clock(); }
    std::optional<VoicePhoneObservation> phone() const override { return active() && observePhone ? observePhone() : std::nullopt; }
    CatalogSelection selected(std::string_view key, const MessageArguments &arguments = {}) const {
        return content.viewText(target, locale, key, arguments);
    }
    CatalogSelection selectCaption(VoiceAnalyserCaption kind, std::int32_t value) const {
        MessageArguments arguments;
        if (kind == VoiceAnalyserCaption::Downloading) arguments.emplace("percentage", std::int64_t(value));
        return selected(layout.captions.at(static_cast<unsigned>(kind)), arguments);
    }
    RemoteText prepareCaption(const CatalogSelection &selection) {
        const auto &bounds = layout.controls[2].bounds;
        const SDL_Rect box{0, 0, bounds.w, bounds.h};
        auto text = prepareRemoteText(data, fonts, selection, RemoteTextStyle::ClippedBody, box, reference);
        paint(text, box, false, 0);
        return text;
    }
    bool ready() const {
        return session.voiceAnalyser(handle)->phase == VoiceAnalyserPhase::Ready;
    }
    void dispatch(std::size_t control) {
        const std::array<ScriptValue, 3> args{viewState, layout.controls[control].action, ready()};
        const auto result = handleView(content, target, args);
        if (result.state != viewState || (result.command && !result.command->argument.empty()))
            throw std::runtime_error("Invalid Voice Analyser view action");
        if (!result.command) return;
        if (result.command->name == "close") {
            session.tasks()->remove(handle, TaskRetirement::Closed);
            retire();
        } else if (result.command->name == "select") {
            session.selectVoiceAnalyser(handle);
        } else if (result.command->name == "play" && ready()) {
            session.playVoiceAnalyser(handle);
        } else {
            throw std::runtime_error("Unavailable Voice Analyser command");
        }
    }
    void paint(const RemoteText &text, SDL_Rect box, bool centered, std::uint8_t opacity = 255) {
        RenderState restore(renderer);
        check(SDL_SetRenderClipRect(&renderer, &box));
        if (text.legacy) {
            int baseline = box.y + (centered ? box.h / 2 + 2 : 10);
            for (const auto &line : text.lines) {
                const int x = centered ? box.x + (box.w - fonts.get(FontRole::Small).layoutLegacy(line).width) / 2 : box.x + 10;
                legacy.drawLegacy(line, x, baseline, {255, 255, 255}, opacity);
                baseline += 15;
            }
        } else if (text.shaped) {
            const auto &value = *text.shaped;
            int baseline = box.y + (centered ? (box.h - value.above - value.below) / 2 + value.above : std::max(10, value.above));
            for (const auto &line : value.lines) {
                const int x = centered ? box.x + (box.w - (line.right - line.left)) / 2 - line.left
                    : line.rightToLeft ? box.x + box.w - line.right : box.x + 10 - line.left;
                shaped.drawShaped(line.shaped.runs, x, baseline, {255, 255, 255}, opacity);
                baseline += value.lineHeight;
            }
        }
    }
    std::unique_ptr<VoiceAnalyserCommit> prepare(const VoiceAnalyserChange &change) override {
        if (!active() || serial == UINT64_MAX) throw std::runtime_error("Voice Analyser view is no longer current");
        const bool changed = change.refreshCaption || !caption || captionKind != change.state.caption ||
            (change.state.caption == VoiceAnalyserCaption::Downloading && percentage != change.state.percentage);
        auto next = caption;
        auto animation = reveal;
        auto selection = captionSelection;
        const bool initial = !caption;
        auto text = std::string{};
        if (changed) {
            selection = selectCaption(change.state.caption, change.state.percentage);
            auto full = prepareCaption(selection);
            if (initial) {
                next = std::make_shared<RemoteText>(std::move(full));
                text = next->text;
                animation = std::make_shared<CaptionReveal>(data, text);
            } else {
                animation = std::make_shared<CaptionReveal>(data, caption->text);
                const TextBuffer target(data, full.text);
                if (target.graphemes() > INT32_MAX / 50)
                    throw std::runtime_error("Voice Analyser caption duration is exhausted");
                animation->start(full.text, now, static_cast<std::uint32_t>(target.graphemes() * 50));
            }
        }
        auto motion = movement;
        if (change.sourcePosition) {
            const auto p = *change.sourcePosition;
            if (p.x < 0 || p.x > 1024 || p.y < 0 || p.y > 768)
                throw std::invalid_argument("Voice Analyser movement target is outside the logical canvas");
            Movement move{};
            move.started = now;
            for (std::size_t i = 0; i < controls.size(); ++i) {
                move.from[i] = move.to[i] = controls[i]->bounds;
                move.to[i].x = p.x + layout.controls[i].offset.x;
                move.to[i].y = p.y + layout.controls[i].offset.y;
            }
            motion = move;
        }
        std::optional<SoundCommand> sound;
        if (change.playVoice) {
            if (audio.size() >= maxPendingSoundCommands) throw std::runtime_error("Voice Analyser sound queue is full");
            sound = PlaySound{"sounds/analyser/verifyme" + std::to_string(*change.playVoice) + ".wav", 1};
            audio.reserve(audio.size() + 1);
        }
        std::shared_ptr<VoiceAnalyserCommit> child;
        if (playback && change.playback != VoicePlaybackAction::None)
            child = playback(change.playback, change.state.sample.name);
        return std::make_unique<Commit>([this, expected = serial, child] {
                return active() && serial == expected && (!child || child->current());
            },
            [this, initial, next = std::move(next), text = std::move(text),
            animation = std::move(animation), selection = std::move(selection), motion,
            kind = change.state.caption, value = change.state.percentage, sound = std::move(sound), child]() mutable {
                caption = std::move(next);
                captionKind = kind;
                percentage = value;
                reveal = std::move(animation);
                captionSelection = std::move(selection);
                if (initial) controls[2]->caption.swap(text);
                movement = motion;
                if (sound) audio.push_back(std::move(*sound));
                if (child) child->publish();
                ++serial;
            });
    }
};
VoiceAnalyserWindow::VoiceAnalyserWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
    std::string locale, const FontSet &fonts, const Theme &theme, const Resources &resources, ButtonManager &buttons,
    GameSession &session, TaskHandle task, std::vector<SoundCommand> &audio, std::uint32_t now, bool localized,
    std::function<std::optional<VoicePhoneObservation>()> phone, VoiceAnalyserClock clock, VoicePlaybackPreparation playback,
    std::string target)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), fonts, theme, buttons, session,
                                   task, audio, now, localized, std::move(phone), std::move(clock), std::move(playback), std::move(target))) {
    auto &s = *_state;
    if (!session.voiceAnalyser(task)) throw std::runtime_error("Voice Analyser task is not current");
    s.viewState = content.invokeView(s.target, "open", {}, {});
    if (s.viewState.empty() || s.viewState.size() > 256)
        throw std::runtime_error("Invalid Voice Analyser view state");
    s.layout = compose(content, s.target, s.viewState, task);
    RenderState restore(renderer);
    ButtonManager::Replacement replacement(buttons, {});
    const std::weak_ptr<State> weak = _state;
    for (std::size_t i = 0; i < s.controls.size(); ++i) {
        const auto &spec = s.layout.controls[i];
        if (buttons.get(spec.id)) throw std::runtime_error("Voice Analyser control is already registered");
        auto &control = s.controls[i];
        control = buttons.add(spec.id, spec.bounds);
        for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up}) control->on(action, {});
        if (!spec.label.empty()) control->caption = s.selected(spec.label).message.text;
        if (!spec.tooltip.empty()) {
            control->tooltip = s.selected(spec.tooltip).message.text;
            buttons.validateTooltip(control->tooltip);
        }
        if (spec.action.empty()) continue;
        const auto available = [weak, i] {
            auto owner = weak.lock();
            if (!owner || !owner->active() || (i == 4 && !owner->ready())) return std::shared_ptr<State>{};
            return owner;
        };
        control->on(PointerAction::Up, [available, i](Button &) {
            if (const auto owner = available()) owner->requested[i] = true;
        });
        control->on(PointerAction::Down, [available](Button &b) {
            if (const auto owner = available()) owner->buttons.press(owner->buttons.get(b.id()));
        });
        control->on(PointerAction::Move, [available](Button &b) {
            if (const auto owner = available()) owner->buttons.hover(owner->buttons.get(b.id()), owner->now);
        });
    }
    const auto &title = s.layout.controls[0];
    const SDL_Rect titleBox{0, 0, title.bounds.w, title.bounds.h};
    s.title = prepareRemoteText(data, fonts, s.selected(title.label), RemoteTextStyle::Button, titleBox, s.reference);
    std::size_t bytes = 0;
    for (std::size_t i = 0; i < 3; ++i) {
        s.close[i] = std::make_unique<ImageTexture>(renderer,
            loadViewImage(resources, s.layout.controls[1].sprites[i], 85, i * 2, bytes));
        s.play[i] = std::make_unique<ImageTexture>(renderer,
            loadViewImage(resources, s.layout.controls[4].sprites[i], 85, i * 2 + 1, bytes));
        s.backgrounds.button(titleBox, static_cast<ButtonState>(i));
    }
    s.paint(s.title, titleBox, true, 0);
    for (std::size_t i = 0; i < phases.size(); ++i)
        (void)s.prepareCaption(s.selectCaption(static_cast<VoiceAnalyserCaption>(i), INT32_MIN));
    auto initial = *session.voiceAnalyser(task);
    initial.phase = VoiceAnalyserPhase::Awaiting;
    initial.caption = session.tasks()->record(task)->version >= 2 ? VoiceAnalyserCaption::AwaitingData : VoiceAnalyserCaption::AwaitingVoice;
    auto publication = s.prepare({initial, {}, {}, VoicePlaybackAction::None});
    if (!publication->current()) throw std::runtime_error("Voice Analyser attachment changed during preparation");
    session.attachVoiceAnalyser(task, _state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    publication->publish();
}
VoiceAnalyserWindow::~VoiceAnalyserWindow() { _state->retire(); }
TaskHandle VoiceAnalyserWindow::task() const { return _state->handle; }
bool VoiceAnalyserWindow::active() const { return _state->active(); }
bool VoiceAnalyserWindow::animating() const {
    return active() && (_state->session.state()->speed || _state->movement ||
        (_state->reveal && _state->reveal->active()));
}
void VoiceAnalyserWindow::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void VoiceAnalyserWindow::update(std::uint32_t now, bool blocked) {
    auto &s = *_state;
    s.now = now;
    if (!active()) { s.retire(); return; }
    const auto requested = std::exchange(s.requested, {});
    if (!blocked) {
        for (const auto role : {1u, 0u, 4u, 2u, 3u}) {
            if (requested[role]) s.dispatch(role);
            if (!s.alive) return;
        }
    }
    if (s.movement) {
        if (s.serial == UINT64_MAX) throw std::runtime_error("Voice Analyser view identity is exhausted");
        const auto move = *s.movement;
        const auto elapsed = std::min(now - move.started, 1000u);
        for (std::size_t i = 0; i < s.controls.size(); ++i) {
            auto next = move.to[i];
            if (elapsed < 1000) {
                next.x = move.from[i].x + static_cast<int>(static_cast<double>((move.to[i].x-move.from[i].x)/1000.f)*elapsed);
                next.y = move.from[i].y + static_cast<int>(static_cast<double>((move.to[i].y-move.from[i].y)/1000.f)*elapsed);
            }
            s.controls[i]->bounds = next;
        }
        if (elapsed == 1000) s.movement.reset();
        ++s.serial;
    }
    if (s.reveal) {
        s.reveal->update(now);
        if (s.reveal->text() != s.caption->text) {
            if (s.serial == UINT64_MAX) throw std::runtime_error("Voice Analyser view identity is exhausted");
            auto selection = s.captionSelection;
            selection.message.text = s.reveal->text();
            auto next = std::make_shared<RemoteText>(s.prepareCaption(selection));
            auto text = next->text;
            s.caption = std::move(next);
            s.controls[2]->caption.swap(text);
            ++s.serial;
        }
    }
    if (!blocked && s.session.state()->speed && s.session.voiceAnalyser(s.handle)->followMouse &&
        s.session.tasks()->selected() == s.handle) {
        if (const auto p = s.buttons.pointerPosition()) {
            if (s.serial == UINT64_MAX) throw std::runtime_error("Voice Analyser view identity is exhausted");
            s.movement.reset();
            for (std::size_t i = 0; i < s.controls.size(); ++i) {
                s.controls[i]->bounds.x = p->x + 3 + s.layout.controls[i].offset.x;
                s.controls[i]->bounds.y = p->y + s.layout.controls[i].offset.y;
            }
            ++s.serial;
            raise();
        }
    }
}
void VoiceAnalyserWindow::raise() {
    if (active()) for (const auto &b : _state->controls) _state->buttons.bringToFront(b->id());
}
void VoiceAnalyserWindow::draw() {
    if (!active()) return;
    auto &s = *_state;
    RenderState restore(s.renderer);
    check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(&s.renderer, SDL_BLENDMODE_BLEND));
    s.backgrounds.button(s.controls[0]->bounds, s.buttons.state(s.controls[0]));
    s.paint(s.title, s.controls[0]->bounds, true);
    const auto &b = s.controls[2]->bounds;
    const SDL_FColor dark{8 / 255.f, 20 / 255.f, 0, 1}, blue{8 / 255.f, 20 / 255.f, 124 / 255.f, 1};
    const std::array<SDL_Vertex, 4> vertices{{{{float(b.x), float(b.y)}, blue, {}},
                                            {{float(b.x + b.w), float(b.y)}, dark, {}},
                                            {{float(b.x), float(b.y + b.h)}, dark, {}},
                                            {{float(b.x + b.w), float(b.y + b.h)}, blue, {}}}};
    constexpr std::array<int, 6> indices{0, 1, 2, 1, 3, 2};
    check(SDL_RenderGeometry(&s.renderer, nullptr, vertices.data(), 4, indices.data(), 6));
    check(SDL_SetRenderDrawColor(&s.renderer, 81, 138, 215, 255));
    const SDL_FRect border{float(b.x), float(b.y), float(b.w - 1), float(b.h - 1)};
    check(SDL_RenderRect(&s.renderer, &border));
    s.paint(*s.caption, b, false);
    check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    const auto &w = s.controls[3]->bounds;
    check(SDL_SetRenderDrawColor(&s.renderer, 0, 0, 0, 255));
    const SDL_FRect area{float(w.x), float(w.y), float(w.w), float(w.h)};
    check(SDL_RenderFillRect(&s.renderer, &area));
    const auto &wave = s.session.voiceAnalyser(s.handle)->waveform;
    const auto step = float(w.w) / wave.size();
    const auto scale = float(w.h) / 50;
    for (std::size_t i = 1; i < wave.size(); ++i) {
        const float x0 = w.x + (i - 1) * step, x1 = w.x + i * step,
                    y0 = w.y + w.h - 1.f - wave[i - 1] * scale, y1 = w.y + w.h - 1.f - wave[i] * scale;
        const float length = std::hypot(x1 - x0, y1 - y0), nx = -(y1 - y0) / length * .5f,
                    ny = (x1 - x0) / length * .5f;
        const auto color = [](int height) {
            return SDL_FColor{std::max(0.f, .7f - height / 40.f), .1f, height / 40.f, 1};
        };
        const std::array<SDL_Vertex, 4> segment{{{{x0 + nx, y0 + ny}, color(wave[i - 1]), {}},
                                               {{x1 + nx, y1 + ny}, color(wave[i]), {}},
                                               {{x0 - nx, y0 - ny}, color(wave[i - 1]), {}},
                                               {{x1 - nx, y1 - ny}, color(wave[i]), {}}}};
        check(SDL_RenderGeometry(&s.renderer, nullptr, segment.data(), 4, indices.data(), 6));
    }
    check(SDL_SetRenderDrawColor(&s.renderer, 255, 255, 255, 255));
    const SDL_FRect waveBorder{float(w.x), float(w.y), float(w.w - 1), float(w.h - 1)};
    check(SDL_RenderRect(&s.renderer, &waveBorder));
    const auto &close = s.controls[1]->bounds;
    s.close[static_cast<unsigned>(s.buttons.state(s.controls[1]))]->draw(close.x, close.y, close.w, close.h, ImageDrawMode::Blend);
    if (s.ready()) {
        const auto &play = s.controls[4]->bounds;
        s.play[static_cast<unsigned>(s.buttons.state(s.controls[4]))]->draw(play.x, play.y, play.w, play.h, ImageDrawMode::Blend);
    }
}
} // namespace HackerElite
