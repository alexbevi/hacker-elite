// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/progress_tool_window.h"
#include "app/view_arguments.h"
#include "ui/render_state.h"
#include "math/extended_float.h"
#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/text_box.h"
#include "ui/view_image.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace HackerElite {
namespace {
void check(bool ok) { if (!ok) throw std::runtime_error(SDL_GetError()); }
template<class Base> struct Commit final : Base {
    std::function<void()> operation;
    explicit Commit(std::function<void()> value) : operation(std::move(value)) {}
    void publish() noexcept override { operation(); }
};
enum ControlRole : std::size_t { Title, Border, Progress, Close, ControlCount };
constexpr std::array<std::string_view, ControlCount> controlRoles{"title", "border", "progress", "close"};
constexpr std::array<std::string_view, 3> appearances{"normal", "hover", "pressed"};

std::size_t indexOf(auto const &names, const ScriptValue &value) {
    const auto found = std::ranges::find(names, ViewArguments::string(value));
    if (found == names.end()) throw std::runtime_error("Unknown progress panel role");
    return std::size_t(found - names.begin());
}

struct CaptionSpec {
    std::string key;
    int millisPerGrapheme;
};

struct Caption {
    std::string language;
    bool reference = false;
    CaptionReveal reveal;
    std::optional<TextBox> shaped;
    Caption(const IcuData &data, std::string text) : reveal(data, std::move(text)) {}
};
}
std::int32_t securityDisableProgressWidth(const SecurityDisableWork &work) {
    if (work.required < 0 || work.completed < 0) throw std::invalid_argument("Invalid Security Disable progress counters");
    // Native zero division produces x87 integer-indefinite. Bound only drawing.
    if (!work.required) return INT32_MIN;
    try {
        auto width = ExtendedFloat::fromInteger(work.completed) / ExtendedFloat::fromInteger(work.required);
        width = width * ExtendedFloat::fromInteger(work.stage == SecurityDisableStage::Analyze ? 40 : 80);
        if (work.stage == SecurityDisableStage::Disable) width = width + ExtendedFloat::fromInteger(40);
        return width.truncate();
    } catch (const std::range_error &) { return INT32_MIN; }
}
struct ProgressToolWindow::State final : SecurityDisablePresentation, LanDiscoveryPresentation, std::enable_shared_from_this<State> {
    SDL_Renderer &renderer;
    const IcuData &data;
    const ContentSet &content;
    std::string locale;
    std::string target;
    std::map<std::string, CaptionSpec, std::less<>> captions;
    const FontSet &fonts;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    std::uint64_t revision;
    std::uint32_t now;
    bool reference, alive = true, go = false, closeRequested = false;
    bool lanScan = false, lanProbe = false, lanNode = false;
    std::vector<SoundCommand> *sounds = nullptr;
    struct Movement { SDL_Point from, to; std::uint32_t start; };
    std::optional<Movement> movement;
    std::function<void(const SessionState &, const std::function<void()> &)> world;
    TaskWindowActionHandler routeAction;
    std::array<std::shared_ptr<Button>, ControlCount> controls;
    std::unique_ptr<ImageTexture> icon;
    std::array<std::unique_ptr<ImageTexture>, 3> close, borders;
    TextRenderer legacy, shaped;
    std::unique_ptr<Caption> caption;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string l, const FontSet &f,
        ButtonManager &b, GameSession &s, TaskHandle h, std::uint32_t time, bool local, std::string view)
        : renderer(r), data(d), content(c), locale(std::move(l)), target(std::move(view)), fonts(f), buttons(b),
          session(s), handle(h), revision(s.revision()), now(time), reference(!local && locale == "en"),
          legacy(r, f.get(FontRole::Small)), shaped(r, f.cascade(FontRole::Small)) {}
    ~State() { retire(); }
    bool targetsLanNode() const { return lanNode; }
    bool isLanTool() const { return lanScan || lanNode; }
    bool active() const noexcept override {
        return alive && session.revision() == revision && session.tasks() && session.tasks()->active() &&
            (isLanTool() ? bool(session.lanDiscovery(handle)) : bool(session.securityDisable(handle))) &&
            std::ranges::all_of(controls, [&](const auto &b) {return b && buttons.contains(b);});
    }
    void retire() noexcept { alive = false; for (const auto &control : controls) buttons.remove(control); }
    CatalogSelection selected(std::string_view key) const {
        return content.viewText(target, locale, key);
    }
    void shape(Caption &value) {
        const auto &text = value.reveal.text();
        if (value.reference) (void)fonts.get(FontRole::Small).layoutLegacy(text);
        else value.shaped = prepareTextLine(data, text, value.language, target, fonts,
            {0, 0, controls[Border]->bounds.w, controls[Progress]->bounds.h}, FontRole::Small);
    }
    void paint(const Caption &value, int x, int y, std::uint8_t opacity = 255) {
        RenderState restore(renderer); check(SDL_SetRenderClipRect(&renderer, nullptr));
        if (value.reference) legacy.drawLegacy(value.reveal.text(),x+5,y+9,{255,255,255},opacity);
        else if (value.shaped) {
            const auto &line = value.shaped->lines.front();
            const SDL_Rect box{x+5,y,controls[Border]->bounds.w - 5,controls[Progress]->bounds.h}; check(SDL_SetRenderClipRect(&renderer,&box));
            shaped.drawShaped(line.shaped.runs,x+5-line.left,y+9,{255,255,255},opacity);
        }
    }
    std::unique_ptr<Caption> prepareCaption(std::string_view phase) {
        const auto &spec = captions.at(std::string(phase));
        const auto message = selected(spec.key);
        const auto &text = message.message.text;
        if (text.find_first_of("\r\n\v\f") != text.npos) throw std::runtime_error("Progress caption must be a single line");
        auto result = std::make_unique<Caption>(data, text);
        result->language = message.message.locale;
        result->reference = reference && message.provider == "hacker-elite" && message.message.locale == "en" &&
            std::ranges::all_of(text, [](unsigned char c) {return c < 128;});
        shape(*result); paint(*result,0,0,0);
        if (spec.millisPerGrapheme) {
            const TextBuffer buffer(data, text);
            if (buffer.graphemes() > std::size_t(INT32_MAX / spec.millisPerGrapheme))
                throw std::runtime_error("Progress tool caption duration exhausted");
            result->reveal = CaptionReveal(data, caption->reveal.text());
            result->reveal.start(text, now, buffer.graphemes() * spec.millisPerGrapheme);
            shape(*result);
        }
        return result;
    }
    std::unique_ptr<SecurityDisableCommit> prepare(const SecurityDisableChange &change) override {
        if (!active()) throw std::runtime_error("Security Disable view is inactive");
        auto next = std::make_shared<std::unique_ptr<Caption>>();
        if (!change.retired && change.work && change.before.phase != change.after.phase) {
            if (change.after.phase == SecurityDisablePhase::Success) *next = prepareCaption("success");
            if (change.after.phase == SecurityDisablePhase::Failed) *next = prepareCaption("failed");
        }
        const auto width = change.work ? securityDisableProgressWidth(*change.work) : controls[Progress]->bounds.w;
        return std::make_unique<Commit<SecurityDisableCommit>>([self = shared_from_this(), next, width, retired = change.retired]() mutable {
            self->controls[Progress]->bounds.w = width;
            if (*next) self->caption = std::move(*next);
            if (retired) self->retire();
        });
    }
    std::unique_ptr<LanDiscoveryCommit> prepare(const LanDiscoveryState &after, LanDiscoveryCue sound,
                                               std::optional<LanProbePlacement> placement,
                                               std::optional<LanDiscoveryState> finalSystemWork) override {
        if (!active()) throw std::runtime_error("LAN discovery view is inactive");
        const bool links = after.phase == LanDiscoveryPhase::ScanningLinks;
        const bool finished = after.phase == LanDiscoveryPhase::Finished;
        const auto width = [&] {
            if (placement && (finished || after.phase == LanDiscoveryPhase::Failed)) return controls[Progress]->bounds.w;
            const auto &displayed = finalSystemWork ? *finalSystemWork : after;
            if (!displayed.required) return 0;
            const int work = int(std::int64_t(displayed.completed) * (lanProbe ? 60 : 120) / displayed.required);
            return work + (displayed.phase == LanDiscoveryPhase::ScanningLinks || (lanProbe && finished) ? 60 : 0);
        }();
        auto next = std::make_shared<std::unique_ptr<Caption>>();
        if (after.phase != LanDiscoveryPhase::Targeted && after.phase != session.lanDiscovery(handle)->phase) {
            const auto key = after.phase == LanDiscoveryPhase::Scanning ? "scanning" :
                             links ? "links" :
                             after.phase == LanDiscoveryPhase::Finished ? "finished" :
                             after.phase == LanDiscoveryPhase::Failed ? "failed" : "unavailable";
            *next = prepareCaption(key);
        }
        std::optional<SoundCommand> cue;
        if (sound == LanDiscoveryCue::Discovery && sounds) {
            cue.emplace(PlaySound{"sounds/done.wav", 1});
            sounds->reserve(sounds->size() + 1);
        }
        return std::make_unique<Commit<LanDiscoveryCommit>>([self = shared_from_this(), next, width, placement, cue = std::move(cue)]() mutable {
            self->controls[Progress]->bounds.w = width;
            if (*next) self->caption = std::move(*next);
            if (cue && self->sounds) self->sounds->push_back(std::move(*cue));
            if (placement) {
                const auto origin = self->controls[Title]->bounds;
                self->movement = Movement{{origin.x, origin.y}, {placement->x, placement->y}, self->now};
            }
        });
    }
    void advanceMovement() {
        if (!movement) return;
        const auto elapsed = std::min(now - movement->start, 300U);
        const auto x = std::lerp(double(movement->from.x), double(movement->to.x), elapsed / 300.0);
        const auto y = std::lerp(double(movement->from.y), double(movement->to.y), elapsed / 300.0);
        const int dx = int(x) - controls[Title]->bounds.x, dy = int(y) - controls[Title]->bounds.y;
        for (const auto &control : controls) { control->bounds.x += dx; control->bounds.y += dy; }
        if (elapsed == 300) movement.reset();
    }
    void publishWorld(const SessionState &preview, const std::function<void()> &publish) override {
        if (!active() || !world) throw std::runtime_error("Security Disable world presentation is inactive");
        world(preview, publish);
    }
};
ProgressToolWindow::ProgressToolWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
    std::string locale, const FontSet &fonts, const Resources &resources, ButtonManager &buttons, GameSession &session,
    TaskHandle task, std::uint32_t now, bool localized, std::string target,
    std::function<void(const SessionState &, const std::function<void()> &)> publishWorld,
    TaskWindowActionHandler routeAction, std::vector<SoundCommand> *sounds)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), fonts, buttons, session, task, now, localized, std::move(target))) {
    auto &s = *_state;
    s.world = std::move(publishWorld);
    s.routeAction = std::move(routeAction);
    s.sounds = sounds;
    const auto record = session.tasks() ? session.tasks()->record(task) : std::nullopt;
    if (!record || !s.routeAction) throw std::runtime_error("Progress tool is not current");

    const bool lan = session.lanDiscovery(task) != nullptr;
    s.lanScan = lan && record->title == "LAN_Scan";
    s.lanProbe = lan && record->title == "LAN_Probe";
    s.lanNode = lan && !s.lanScan;
    if (!lan && (!session.securityDisable(task) || !s.world))
        throw std::runtime_error("Progress tool cannot publish work");

    ButtonManager::Replacement replacement(buttons, {});
    const auto layout = content.invokeView(s.target, "open", {}, {});
    if (layout.empty() || layout.size() > 256) throw std::runtime_error("Invalid progress tool view state");

    const std::weak_ptr<State> weak = _state;
    using namespace ViewArguments;
    using enum ScriptKind;
    std::size_t imageBytes = 0;
    const auto image = [&](const ScriptValue &asset) {
        return std::make_unique<ImageTexture>(renderer, loadViewImage(resources, string(asset), -1, 0, imageBytes));
    };
    const std::array<ScriptValue, 3> args{layout, std::to_string(task.instance), record->title};
    const auto result = content.invokeView(s.target, "compose", args, {
        {"control", {String, String, Integer, Integer, Integer, Integer, String, String}, Nil,
         [&](auto a) -> ScriptValue {
            const auto role = indexOf(controlRoles, a[0]);
            const auto &id = string(a[1]);
            const auto &action = string(a[6]);
            const auto &tip = string(a[7]);
            if (s.controls[role] || id.empty() || id.size() > 256 || id.find('\0') != id.npos || buttons.get(id))
                throw std::runtime_error("Invalid or duplicate progress tool control");
            if (!action.empty() && action != "primary" && action != "close")
                throw std::runtime_error("Unknown progress tool action");
            const SDL_Rect bounds{number(a[2], 0, 1023), number(a[3], 0, 767),
                number(a[4], role == Progress ? 0 : 1, 1024), number(a[5], 1, 768)};
            if (bounds.x + bounds.w > 1024 || bounds.y + bounds.h > 768 || (role == Border && bounds.w <= 5))
                throw std::runtime_error("Progress tool control exceeds the canvas");

            auto &control = s.controls[role];
            control = buttons.add(id, bounds);
            if (!tip.empty()) {
                control->tooltip = s.selected(tip).message.text;
                buttons.validateTooltip(control->tooltip);
            }
            if (action.empty()) {
                for (const auto pointer : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                    control->on(pointer, {});
                return {};
            }
            control->on(PointerAction::Move, [weak](Button &button) {
                if (const auto self = weak.lock(); self && self->active())
                    self->buttons.hover(self->buttons.get(button.id()), self->now);
            });
            control->on(PointerAction::Down, [weak](Button &button) {
                if (const auto self = weak.lock(); self && self->active())
                    self->buttons.press(self->buttons.get(button.id()));
            });
            control->on(PointerAction::Up, [weak, close = action == "close"](Button &) {
                if (const auto self = weak.lock(); self && self->active()) {
                    if (close) self->closeRequested = true;
                    else self->go = true;
                }
            });
            return {};
        }},
        {"icon", {String}, Nil, [&](auto a) -> ScriptValue {
            if (s.icon) throw std::runtime_error("Duplicate progress tool icon");
            s.icon = image(a[0]);
            return {};
        }},
        {"close_images", {String, String, String}, Nil, [&](auto a) -> ScriptValue {
            if (s.close.front()) throw std::runtime_error("Duplicate progress tool close artwork");
            for (std::size_t i = 0; i < s.close.size(); ++i) s.close[i] = image(a[i]);
            return {};
        }},
        {"border", {String, Number, Number, Number, Number, Number, Number}, Nil, [&](auto a) -> ScriptValue {
            const auto appearance = indexOf(appearances, a[0]);
            if (!s.controls[Border] || s.borders[appearance]) throw std::runtime_error("Invalid progress tool border");
            const auto channel = [&](std::size_t i) {
                const auto value = std::get<double>(a[i]);
                if (!(value >= 0 && value <= 1)) throw std::runtime_error("Progress tool border color out of range");
                return static_cast<float>(value);
            };
            const auto bounds = s.controls[Border]->bounds;
            s.borders[appearance] = std::make_unique<ImageTexture>(renderer, makeButtonBackground(bounds.w, bounds.h,
                {channel(1), channel(2), channel(3)}, {channel(4), channel(5), channel(6)}));
            return {};
        }},
        {"caption", {String, String, Integer}, Nil, [&](auto a) -> ScriptValue {
            const auto &phase = string(a[0]);
            const auto &key = string(a[1]);
            const auto delay = number(a[2], 0, 1000);
            if (phase.empty() || phase.size() > 32 || key.empty() || !s.captions.emplace(phase, CaptionSpec{key, delay}).second)
                throw std::runtime_error("Invalid progress tool caption");
            return {};
        }},
    });
    const auto hasEntry = [](const auto &entry) { return bool(entry); };
    const auto hasCaption = [&](std::string_view phase) { return s.captions.contains(phase); };
    constexpr std::array lanPhases{"scanning", "links", "finished", "failed", "unavailable"};
    if (result != "window" || !std::ranges::all_of(s.controls, hasEntry) || !s.icon || !s.close.front() ||
        !std::ranges::all_of(s.borders, hasEntry) || !hasCaption("title") ||
        (lan ? !std::ranges::all_of(lanPhases, hasCaption) : !hasCaption("success") || !hasCaption("failed")))
        throw std::runtime_error("Incomplete progress tool layout");
    if (s.captions.at("title").millisPerGrapheme)
        throw std::runtime_error("Initial progress tool caption must be immediate");

    s.caption = s.prepareCaption("title");
    s.controls[Progress]->caption = s.caption->reveal.text();
    if (s.isLanTool()) session.attachLanDiscovery(task, _state);
    else session.attachSecurityDisable(task, _state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
ProgressToolWindow::~ProgressToolWindow() { _state->retire(); }
TaskHandle ProgressToolWindow::task() const { return _state->handle; }
bool ProgressToolWindow::active() const { return _state->active(); }
bool ProgressToolWindow::animating() const { return active() && (_state->movement || _state->caption->reveal.active()); }
void ProgressToolWindow::update(std::uint32_t now, bool blocked) {
    auto &s = *_state; s.now = now;
    if (!active()) {s.retire(); return;}
    s.advanceMovement();
    const auto go = std::exchange(s.go, false), close = std::exchange(s.closeRequested, false);
    if (blocked) return;
    if (close && s.routeAction(s.content, TaskWindowAction::Close)) {
        s.retire();
        return;
    }
    if (go && s.targetsLanNode()) s.routeAction(s.content, TaskWindowAction::Select);
    try {
        if (go && !s.targetsLanNode()) {
            if (s.lanScan) s.session.goLanScan(s.handle);
            else s.session.goSecurityDisable(s.handle);
        }
        (void)s.caption->reveal.update(now);
        if (s.controls[Progress]->caption != s.caption->reveal.text()) {
            s.shape(*s.caption); s.controls[Progress]->caption = s.caption->reveal.text();
        }
    } catch (...) {
        s.retire();
        if (auto *tasks = s.session.tasks(); tasks && tasks->record(s.handle)) {
            try { if (tasks->active()) tasks->remove(s.handle, TaskRetirement::Failed); else tasks->cancel(); }
            catch (...) { tasks->cancel(); }
        }
        throw;
    }
}
void ProgressToolWindow::raise() {
    if (active()) for (const auto &control : _state->controls) _state->buttons.bringToFront(control->id());
}
void ProgressToolWindow::draw() {
    if (!active()) return;
    auto &s = *_state; RenderState restore(s.renderer); check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    const auto &icon = s.controls[Title]->bounds, &border = s.controls[Border]->bounds, &bar = s.controls[Progress]->bounds, &close = s.controls[Close]->bounds;
    s.icon->draw(icon.x, icon.y, ImageDrawMode::Blend);
    const auto appearance = s.buttons.state(s.controls[Border]);
    s.borders[unsigned(appearance)]->draw(border.x, border.y, ImageDrawMode::Blend, {255,255,255}, 217);
    check(SDL_SetRenderDrawBlendMode(&s.renderer, SDL_BLENDMODE_BLEND));
    if (appearance != ButtonState::Normal) {
        check(SDL_SetRenderDrawColorFloat(&s.renderer,.3f,.3f,.7f,1));
        const SDL_FRect box{float(border.x),float(border.y),float(border.w),float(border.h)}; check(SDL_RenderRect(&s.renderer,&box));
    }
    float shade = float(bar.w) / 100.f;
    if (s.buttons.state(s.controls[Progress]) == ButtonState::Highlighted) shade *= 2;
    check(SDL_SetRenderDrawColorFloat(&s.renderer,0,std::clamp(1.5f-shade,0.f,1.f),std::clamp(shade,0.f,1.f),.6f));
    SDL_Rect viewport{}; check(SDL_GetRenderViewport(&s.renderer,&viewport));
    const auto edge = std::int64_t(bar.x) + bar.w;
    const auto left = std::max<std::int64_t>(0,std::min<std::int64_t>(bar.x,edge));
    const auto right = std::min<std::int64_t>(viewport.w,std::max<std::int64_t>(bar.x,edge));
    if (right > left) { const SDL_FRect box{float(left),float(bar.y),float(right-left),float(bar.h)}; check(SDL_RenderFillRect(&s.renderer,&box)); }
    s.paint(*s.caption,bar.x,bar.y);
    s.close[unsigned(s.buttons.state(s.controls[Close]))]->draw(close.x,close.y,ImageDrawMode::Blend);
}
} // namespace HackerElite
