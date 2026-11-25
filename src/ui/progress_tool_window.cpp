// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/progress_tool_window.h"
#include "math/extended_float.h"
#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/text_box.h"
#include <algorithm>
#include <cmath>

namespace HackerElite {
namespace {
void check(bool ok) { if (!ok) throw std::runtime_error(SDL_GetError()); }
template<class Base> struct Commit final : Base {
    std::function<void()> operation;
    explicit Commit(std::function<void()> value) : operation(std::move(value)) {}
    void publish() noexcept override { operation(); }
};
struct Caption {
    std::string language;
    bool reference = false;
    CaptionReveal reveal;
    std::optional<TextBox> shaped;
    Caption(const IcuData &data, std::string text) : reveal(data, std::move(text)) {}
};
struct RenderState {
    SDL_Renderer &renderer;
    SDL_Rect clip{};
    bool clipped;
    SDL_BlendMode blend;
    float r, g, b, a;
    explicit RenderState(SDL_Renderer &value) : renderer(value), clipped(SDL_RenderClipEnabled(&value)) {
        check(SDL_GetRenderClipRect(&renderer, &clip));
        check(SDL_GetRenderDrawBlendMode(&renderer, &blend));
        check(SDL_GetRenderDrawColorFloat(&renderer, &r, &g, &b, &a));
    }
    ~RenderState() {
        SDL_SetRenderClipRect(&renderer, clipped ? &clip : nullptr);
        SDL_SetRenderDrawBlendMode(&renderer, blend);
        SDL_SetRenderDrawColorFloat(&renderer, r, g, b, a);
    }
    RenderState(const RenderState &) = delete;
    RenderState &operator=(const RenderState &) = delete;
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
    std::string catalogPrefix, controlPrefix;
    const FontSet &fonts;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    std::uint64_t revision;
    std::uint32_t now;
    bool reference, alive = true, go = false, closeRequested = false;
    bool lanScan, lanProbe, lanSpoof, lanForce;
    std::vector<SoundCommand> *sounds = nullptr;
    struct Movement { SDL_Point from, to; std::uint32_t start; };
    std::optional<Movement> movement;
    std::function<void(const SessionState &, const std::function<void()> &)> world;
    std::array<std::shared_ptr<Button>, 4> controls;
    std::unique_ptr<ImageTexture> icon;
    std::array<std::unique_ptr<ImageTexture>, 3> close, borders;
    TextRenderer legacy, shaped;
    std::unique_ptr<Caption> caption;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string l, const FontSet &f,
        ButtonManager &b, GameSession &s, TaskHandle h, std::uint32_t time, bool local)
        : renderer(r), data(d), content(c), locale(std::move(l)), fonts(f), buttons(b), session(s), handle(h),
          revision(s.revision()), now(time), reference(!local && locale == "en"),
          legacy(r, f.get(FontRole::Small)), shaped(r, f.cascade(FontRole::Small)) {
        const auto record = session.tasks() ? session.tasks()->record(h) : std::nullopt;
        if (!record || (record->title != "Proxy_Disable" && record->title != "Firewall_Disable" &&
                        record->title != "LAN_Scan" && record->title != "LAN_Probe" && record->title != "LAN_Spoof" &&
                        record->title != "LAN_Force"))
            throw std::invalid_argument("Invalid progress tool");
        const bool firewall = record->title == "Firewall_Disable";
        lanScan = record->title == "LAN_Scan";
        lanProbe = record->title == "LAN_Probe";
        lanSpoof = record->title == "LAN_Spoof";
        lanForce = record->title == "LAN_Force";
        catalogPrefix = lanForce ? "lan-force" : lanSpoof ? "lan-spoof" : lanProbe ? "lan-probe" :
                        lanScan ? "lan-scan" : firewall ? "firewall-disable" : "proxy-disable";
        controlPrefix = lanForce ? "lanforce_" : lanSpoof ? "lanspoof_" : lanProbe ? "lanprobe_" :
                        lanScan ? "lanscan_" : firewall ? "firewalldisable_" : "proxydisable_";
    }
    ~State() { retire(); }
    bool targetsLanNode() const { return lanProbe || lanSpoof || lanForce; }
    bool isLanTool() const { return lanScan || targetsLanNode(); }
    bool active() const noexcept override {
        return alive && session.revision() == revision && session.tasks() && session.tasks()->active() &&
            (isLanTool() ? bool(session.lanDiscovery(handle)) : bool(session.securityDisable(handle))) &&
            std::ranges::all_of(controls, [&](const auto &b) {return b && buttons.contains(b);});
    }
    void retire() noexcept { alive = false; for (const auto &control : controls) buttons.remove(control); }
    CatalogSelection selected(std::string_view key) const {
        return content.catalogs().lookup(locale, "org.hackerelite.base:" + catalogPrefix + ".ui." + std::string(key));
    }
    void shape(Caption &value) {
        const auto &text = value.reveal.text();
        if (value.reference) (void)fonts.get(FontRole::Small).layoutLegacy(text);
        else value.shaped = prepareTextLine(data, text, value.language, catalogPrefix + ".caption", fonts,
            {0, 0, 120, 13}, FontRole::Small);
    }
    void paint(const Caption &value, int x, int y, std::uint8_t opacity = 255) {
        RenderState restore(renderer); check(SDL_SetRenderClipRect(&renderer, nullptr));
        if (value.reference) legacy.drawLegacy(value.reveal.text(),x+5,y+9,{255,255,255},opacity);
        else if (value.shaped) {
            const auto &line = value.shaped->lines.front();
            const SDL_Rect box{x+5,y,115,13}; check(SDL_SetRenderClipRect(&renderer,&box));
            shaped.drawShaped(line.shaped.runs,x+5-line.left,y+9,{255,255,255},opacity);
        }
    }
    std::unique_ptr<Caption> prepareCaption(std::string_view key, bool animate) {
        const auto message = selected(key);
        const auto &text = message.message.text;
        if (text.find_first_of("\r\n\v\f") != text.npos) throw std::runtime_error("Progress caption must be a single line");
        auto result = std::make_unique<Caption>(data, text);
        result->language = message.message.locale;
        result->reference = reference && message.provider == "org.hackerelite.base" && message.message.locale == "en" &&
            std::ranges::all_of(text, [](unsigned char c) {return c < 128;});
        shape(*result); paint(*result,0,0,0);
        if (animate) {
            const TextBuffer buffer(data, text);
            if (buffer.graphemes() > INT32_MAX / 50) throw std::runtime_error("Security Disable caption duration exhausted");
            result->reveal = CaptionReveal(data, caption->reveal.text());
            result->reveal.start(text, now, buffer.graphemes() * 50);
            shape(*result);
        }
        return result;
    }
    std::unique_ptr<SecurityDisableCommit> prepare(const SecurityDisableChange &change) override {
        if (!active()) throw std::runtime_error("Security Disable view is inactive");
        auto next = std::make_shared<std::unique_ptr<Caption>>();
        if (!change.retired && change.work && change.before.phase != change.after.phase) {
            if (change.after.phase == SecurityDisablePhase::Success) *next = prepareCaption("status.success", true);
            if (change.after.phase == SecurityDisablePhase::Failed) *next = prepareCaption("status.failed", true);
        }
        const auto width = change.work ? securityDisableProgressWidth(*change.work) : controls[2]->bounds.w;
        return std::make_unique<Commit<SecurityDisableCommit>>([self = shared_from_this(), next, width, retired = change.retired]() mutable {
            self->controls[2]->bounds.w = width;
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
            if (placement && (finished || after.phase == LanDiscoveryPhase::Failed)) return controls[2]->bounds.w;
            const auto &displayed = finalSystemWork ? *finalSystemWork : after;
            if (!displayed.required) return 0;
            const int work = int(std::int64_t(displayed.completed) * (lanProbe ? 60 : 120) / displayed.required);
            return work + (displayed.phase == LanDiscoveryPhase::ScanningLinks || (lanProbe && finished) ? 60 : 0);
        }();
        auto next = std::make_shared<std::unique_ptr<Caption>>();
        if (after.phase != LanDiscoveryPhase::Targeted && after.phase != session.lanDiscovery(handle)->phase) {
            const auto key = after.phase == LanDiscoveryPhase::Scanning ? "status.scanning" :
                             links ? "status.links" :
                             after.phase == LanDiscoveryPhase::Finished ? "status.finished" :
                             after.phase == LanDiscoveryPhase::Failed ? "status.failed" : "status.unavailable";
            *next = prepareCaption(key, false);
        }
        std::optional<SoundCommand> cue;
        if (sound == LanDiscoveryCue::Discovery && sounds) {
            cue.emplace(PlaySound{"sounds/done.wav", 1});
            sounds->reserve(sounds->size() + 1);
        }
        return std::make_unique<Commit<LanDiscoveryCommit>>([self = shared_from_this(), next, width, placement, cue = std::move(cue)]() mutable {
            self->controls[2]->bounds.w = width;
            if (*next) self->caption = std::move(*next);
            if (cue && self->sounds) self->sounds->push_back(std::move(*cue));
            if (placement) {
                const auto origin = self->controls[0]->bounds;
                self->movement = Movement{{origin.x, origin.y}, {placement->x, placement->y}, self->now};
            }
        });
    }
    void advanceMovement() {
        if (!movement) return;
        const auto elapsed = std::min(now - movement->start, 300U);
        const auto x = std::lerp(double(movement->from.x), double(movement->to.x), elapsed / 300.0);
        const auto y = std::lerp(double(movement->from.y), double(movement->to.y), elapsed / 300.0);
        const int dx = int(x) - controls[0]->bounds.x, dy = int(y) - controls[0]->bounds.y;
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
    TaskHandle task, std::uint32_t now, bool localized,
    std::function<void(const SessionState &, const std::function<void()> &)> publishWorld,
    std::vector<SoundCommand> *sounds)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), fonts, buttons, session, task, now, localized)) {
    auto &s = *_state; s.world = std::move(publishWorld); s.sounds = sounds;
    if (s.isLanTool() ? !session.lanDiscovery(task) : !session.securityDisable(task) || !s.world)
        throw std::runtime_error("Progress tool is not current");
    ButtonManager::Replacement replacement(buttons, {});
    constexpr std::array names{"title ", "border ", "progress ", "close "};
    constexpr std::array boxes{SDL_Rect{265,422,20,15}, SDL_Rect{285,422,120,15},
        SDL_Rect{285,423,0,13}, SDL_Rect{405,423,13,13}};
    const std::weak_ptr<State> weak = _state;
    for (std::size_t i = 0; i < s.controls.size(); ++i) {
        const auto id = s.controlPrefix + std::string(names[i]) + std::to_string(task.instance);
        if (buttons.get(id)) throw std::runtime_error("Security Disable control is already registered");
        auto bounds = boxes[i];
        if (s.targetsLanNode()) bounds.y += 28;
        s.controls[i] = buttons.add(id, bounds);
        for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up}) s.controls[i]->on(action, {});
        if (s.targetsLanNode() ? i == 0 : i == 1 || i == 2) continue;
        s.controls[i]->on(PointerAction::Move, [weak](Button &b) {
            if (const auto self = weak.lock(); self && self->active()) self->buttons.hover(self->buttons.get(b.id()), self->now);
        });
        s.controls[i]->on(PointerAction::Down, [weak](Button &b) {
            if (const auto self = weak.lock(); self && self->active()) self->buttons.press(self->buttons.get(b.id()));
        });
        s.controls[i]->on(PointerAction::Up, [weak, i](Button &) {
            if (const auto self = weak.lock(); self && self->active()) {
                if (i == 0 || (self->targetsLanNode() && i < 3)) self->go = true;
                if (i == 3) self->closeRequested = true;
            }
        });
    }
    const auto image = [&](const std::string &name) {
        return std::make_unique<ImageTexture>(renderer, decodeTiff(resources.read("graphics/" + name), name));
    };
    s.icon = image(s.targetsLanNode() ? "software/lan.tif" : "software/go.tif");
    s.close = {image("close.tif"), image("close_h.tif"), image("close_c.tif")};
    s.borders = {
        std::make_unique<ImageTexture>(renderer, makeButtonBackground(120,15,{.2f,.2f,.4f},{.3f,.3f,.5f})),
        std::make_unique<ImageTexture>(renderer, makeButtonBackground(120,15,{.2f,.2f,.5f},{.5f,.5f,.6f})),
        std::make_unique<ImageTexture>(renderer, makeButtonBackground(120,15,{.5f,.5f,.6f},{.7f,.7f,.6f}))};
    for (const auto &[i, key] : std::array{std::pair{0,"go.tooltip"}, std::pair{2,"progress.tooltip"}, std::pair{3,"close.tooltip"}}) {
        auto tip = s.selected(key).message.text; buttons.validateTooltip(tip); s.controls[i]->tooltip = std::move(tip);
    }
    s.caption = s.prepareCaption("title", false); s.controls[2]->caption = s.caption->reveal.text();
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
    try {
        if (close) { s.session.tasks()->remove(s.handle, TaskRetirement::Closed); s.retire(); return; }
        if (go) {
            if (s.targetsLanNode()) s.session.tasks()->select(s.handle);
            else if (s.lanScan) s.session.goLanScan(s.handle);
            else s.session.goSecurityDisable(s.handle);
        }
        (void)s.caption->reveal.update(now);
        if (s.controls[2]->caption != s.caption->reveal.text()) {
            s.shape(*s.caption); s.controls[2]->caption = s.caption->reveal.text();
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
    const auto &icon = s.controls[0]->bounds, &border = s.controls[1]->bounds, &bar = s.controls[2]->bounds, &close = s.controls[3]->bounds;
    s.icon->draw(icon.x, icon.y, ImageDrawMode::Blend);
    const auto appearance = s.buttons.state(s.controls[1]);
    s.borders[unsigned(appearance)]->draw(border.x, border.y, ImageDrawMode::Blend, {255,255,255}, 217);
    check(SDL_SetRenderDrawBlendMode(&s.renderer, SDL_BLENDMODE_BLEND));
    if (appearance != ButtonState::Normal) {
        check(SDL_SetRenderDrawColorFloat(&s.renderer,.3f,.3f,.7f,1));
        const SDL_FRect box{float(border.x),float(border.y),120,15}; check(SDL_RenderRect(&s.renderer,&box));
    }
    float shade = float(bar.w) / 100.f;
    if (s.buttons.state(s.controls[2]) == ButtonState::Highlighted) shade *= 2;
    check(SDL_SetRenderDrawColorFloat(&s.renderer,0,std::clamp(1.5f-shade,0.f,1.f),std::clamp(shade,0.f,1.f),.6f));
    SDL_Rect viewport{}; check(SDL_GetRenderViewport(&s.renderer,&viewport));
    const auto edge = std::int64_t(bar.x) + bar.w;
    const auto left = std::max<std::int64_t>(0,std::min<std::int64_t>(bar.x,edge));
    const auto right = std::min<std::int64_t>(viewport.w,std::max<std::int64_t>(bar.x,edge));
    if (right > left) { const SDL_FRect box{float(left),float(bar.y),float(right-left),13}; check(SDL_RenderFillRect(&s.renderer,&box)); }
    s.paint(*s.caption,bar.x,bar.y);
    s.close[unsigned(s.buttons.state(s.controls[3]))]->draw(close.x,close.y,ImageDrawMode::Blend);
}
} // namespace HackerElite
