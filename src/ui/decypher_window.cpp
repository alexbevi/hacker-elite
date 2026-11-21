// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/decypher_window.h"
#include "math/extended_float.h"
#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/text_box.h"
#include <algorithm>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct Commit final : DecypherPresentationCommit {
    std::function<bool()> valid;
    std::function<void()> operation;
    Commit(std::function<bool()> v, std::function<void()> o) : valid(std::move(v)), operation(std::move(o)) {}
    bool current() const noexcept override { return valid(); }
    void publish() noexcept override { operation(); }
};
struct Caption {
    std::string language;
    bool reference = false;
    CaptionReveal reveal;
    std::optional<TextBox> shaped;
    Caption(const IcuData &data, std::string text) : reveal(data, std::move(text)) {}
};
struct Movement {
    SDL_Point from, to;
    std::uint32_t started;
    float xRate, yRate;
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
} // namespace
std::int32_t decypherProgressWidth(const DecypherState &state) {
    if (!state.required)
        return INT32_MIN;
    try {
        return ((ExtendedFloat::fromInteger(state.completed) / ExtendedFloat::fromInteger(state.required)) *
                ExtendedFloat::fromInteger(120))
            .truncate();
    } catch (const std::range_error &) {
        return INT32_MIN;
    }
}
struct DecypherWindow::State final : DecypherPresentation, std::enable_shared_from_this<State> {
    SDL_Renderer &renderer;
    const IcuData &data;
    const ContentSet &content;
    std::string locale;
    const FontSet &fonts;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    std::uint64_t revision, serial = 0;
    std::uint32_t now;
    bool reference, alive = true, selectRequested = false, closeRequested = false;
    std::function<std::shared_ptr<DecypherGrid>()> resolveGrid;
    std::array<std::shared_ptr<Button>, 4> controls;
    std::unique_ptr<ImageTexture> icon;
    std::array<std::unique_ptr<ImageTexture>, 3> close, borders;
    TextRenderer legacy, shaped;
    std::unique_ptr<Caption> caption;
    std::optional<std::array<Movement, 4>> movement;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string l, const FontSet &f,
          ButtonManager &b, GameSession &s, TaskHandle h, std::uint32_t time, bool local,
          std::function<std::shared_ptr<DecypherGrid>()> resolve)
        : renderer(r), data(d), content(c), locale(std::move(l)), fonts(f), buttons(b), session(s), handle(h),
          revision(s.revision()), now(time), reference(!local && locale == "en"),
          resolveGrid(std::move(resolve)), legacy(r, f.get(FontRole::Small)),
          shaped(r, f.cascade(FontRole::Small)) {}
    ~State() { retire(); }
    bool active() const noexcept override {
        return alive && session.revision() == revision && session.tasks() && session.tasks()->active() &&
               session.decypher(handle) &&
               std::ranges::all_of(controls, [&](const auto &b) { return b && buttons.contains(b); });
    }
    void retire() noexcept {
        if (!std::exchange(alive, false))
            return;
        for (const auto &b : controls)
            buttons.remove(b);
    }
    std::shared_ptr<DecypherGrid> grid() const override { return active() ? resolveGrid() : nullptr; }
    CatalogSelection selected(std::string_view key) const {
        return content.catalogs().lookup(locale, "org.hackerelite.base:decypher.ui." + std::string(key));
    }
    void shape(Caption &value) {
        if (value.reference)
            (void)fonts.get(FontRole::Small).layoutLegacy(value.reveal.text());
        else
            value.shaped = prepareTextLine(data, value.reveal.text(), value.language, "decypher.caption",
                                           fonts, {0, 0, 120, 13}, FontRole::Small);
    }
    void paint(const Caption &value, int x, int y, std::uint8_t opacity = 255) {
        RenderState restore(renderer);
        check(SDL_SetRenderClipRect(&renderer, nullptr));
        if (value.reference)
            legacy.drawLegacy(value.reveal.text(), x + 5, y + 9, {255, 255, 255}, opacity);
        else if (value.shaped) {
            const auto &line = value.shaped->lines.front();
            const SDL_Rect clip{x + 5, y, 115, 13};
            check(SDL_SetRenderClipRect(&renderer, &clip));
            shaped.drawShaped(line.shaped.runs, x + 5 - line.left, y + 9, {255, 255, 255}, opacity);
        }
    }
    std::unique_ptr<Caption> prepareCaption(std::string_view key, bool animate) {
        const auto value = selected(key);
        const auto &text = value.message.text;
        if (text.find_first_of("\r\n\v\f") != text.npos)
            throw std::runtime_error("Decypher caption must be a single line");
        auto result = std::make_unique<Caption>(data, text);
        result->language = value.message.locale;
        result->reference = reference && value.provider == "org.hackerelite.base" &&
                            value.message.locale == "en" &&
                            std::ranges::all_of(text, [](unsigned char c) { return c < 128; });
        shape(*result);
        paint(*result, 0, 0, 0);
        if (animate) {
            const TextBuffer buffer(data, text);
            if (buffer.graphemes() > INT32_MAX / 50)
                throw std::runtime_error("Decypher caption duration exhausted");
            result->reveal = CaptionReveal(data, caption->reveal.text());
            result->reveal.start(text, now, buffer.graphemes() * 50);
            shape(*result);
        }
        return result;
    }
    std::unique_ptr<DecypherPresentationCommit> prepare(const DecypherChange &change) override {
        if (!active() || serial == UINT64_MAX)
            throw std::runtime_error("Decypher window is stale or exhausted");
        auto next = std::make_shared<std::unique_ptr<Caption>>();
        if (change.position)
            *next = prepareCaption("status.working", true);
        const auto width = change.work ? decypherProgressWidth(change.after) : controls[2]->bounds.w;
        auto motion = movement;
        std::array<SDL_Rect, 4> before;
        for (unsigned i = 0; i < 4; ++i)
            before[i] = controls[i]->bounds;
        if (change.position) {
            const auto &p = *change.position;
            if (p.x < INT32_MIN + 153 || p.x > INT32_MAX - 153 || p.y < INT32_MIN + 15 ||
                p.y > INT32_MAX - 15)
                throw std::runtime_error("Decypher movement exceeds control coordinates");
            constexpr std::array offsets{SDL_Point{0, 0}, SDL_Point{20, 0}, SDL_Point{20, 1},
                                         SDL_Point{140, 1}};
            motion = std::array<Movement, 4>{};
            for (unsigned i = 0; i < 4; ++i) {
                const SDL_Point to{p.x + offsets[i].x, p.y + offsets[i].y};
                const auto dx = std::int64_t(to.x) - before[i].x, dy = std::int64_t(to.y) - before[i].y;
                if (dx < INT32_MIN || dx > INT32_MAX || dy < INT32_MIN || dy > INT32_MAX)
                    throw std::runtime_error("Decypher movement displacement exhausted");
                (*motion)[i] = {{before[i].x, before[i].y}, to, now, float(dx) / 1000.f, float(dy) / 1000.f};
            }
        }
        const auto expected = serial;
        const auto sampled = now;
        const auto text = controls[2]->caption;
        const std::weak_ptr<State> weak = shared_from_this();
        auto valid = [weak, expected, sampled, before, text] {
            const auto self = weak.lock();
            if (!self || !self->active() || self->serial != expected || self->now != sampled ||
                self->controls[2]->caption != text)
                return false;
            for (unsigned i = 0; i < 4; ++i) {
                const auto &a = self->controls[i]->bounds, &b = before[i];
                if (a.x != b.x || a.y != b.y || a.w != b.w || a.h != b.h)
                    return false;
            }
            return true;
        };
        return std::make_unique<Commit>(std::move(valid),
                                        [weak, next, width, motion, retired = change.retired]() mutable {
                                            const auto self = weak.lock();
                                            self->controls[2]->bounds.w = width;
                                            self->movement = motion;
                                            if (*next)
                                                self->caption = std::move(*next);
                                            ++self->serial;
                                            if (retired)
                                                self->retire();
                                        });
    }
    void moveTo(SDL_Point p) noexcept {
        controls[0]->bounds.x = p.x;
        controls[0]->bounds.y = p.y;
        for (unsigned i = 1; i < 4; ++i) {
            controls[i]->bounds.x = p.x + (i == 3 ? 140 : 20);
            controls[i]->bounds.y = p.y + (i == 1 ? 0 : 1);
        }
    }
};
DecypherWindow::DecypherWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
                               std::string locale, const FontSet &fonts, const Resources &resources,
                               ButtonManager &buttons, GameSession &session, TaskHandle task,
                               std::uint32_t now, bool localized,
                               std::function<std::shared_ptr<DecypherGrid>()> resolveGrid)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), fonts, buttons, session,
                                     task, now, localized, std::move(resolveGrid))) {
    auto &s = *_state;
    if (!session.decypher(task) || !s.resolveGrid)
        throw std::runtime_error("Decypher task or context is unavailable");
    ButtonManager::Replacement replacement(buttons, {});
    constexpr std::array names{"title ", "border ", "progress ", "close "};
    constexpr std::array boxes{SDL_Rect{265, 450, 20, 15}, SDL_Rect{285, 450, 120, 15},
                               SDL_Rect{285, 450, 120, 13}, SDL_Rect{405, 450, 13, 13}};
    const std::weak_ptr<State> weak = _state;
    for (unsigned i = 0; i < 4; ++i) {
        const auto id = "decypher_" + std::string(names[i]) + std::to_string(task.instance);
        if (buttons.get(id))
            throw std::runtime_error("Decypher control is already registered");
        s.controls[i] = buttons.add(id, boxes[i]);
        s.controls[i]->on(PointerAction::Move, [weak](Button &b) {
            if (const auto self = weak.lock(); self && self->active())
                self->buttons.hover(self->buttons.get(b.id()), self->now);
        });
        s.controls[i]->on(PointerAction::Down, [weak](Button &b) {
            if (const auto self = weak.lock(); self && self->active())
                self->buttons.press(self->buttons.get(b.id()));
        });
        s.controls[i]->on(PointerAction::Up, [weak, i](Button &) {
            if (const auto self = weak.lock(); self && self->active()) {
                if (i == 1 || i == 2)
                    self->selectRequested = true;
                else if (i == 3)
                    self->closeRequested = true;
            }
        });
    }
    const auto image = [&](const std::string &name) {
        return std::make_unique<ImageTexture>(renderer, decodeTiff(resources.read("graphics/" + name), name));
    };
    s.icon = image("software/dec.tif");
    s.close = {image("close.tif"), image("close_h.tif"), image("close_c.tif")};
    s.borders = {std::make_unique<ImageTexture>(
                     renderer, makeButtonBackground(120, 15, {.2f, .2f, .4f}, {.3f, .3f, .5f})),
                 std::make_unique<ImageTexture>(
                     renderer, makeButtonBackground(120, 15, {.2f, .2f, .5f}, {.5f, .5f, .6f})),
                 std::make_unique<ImageTexture>(
                     renderer, makeButtonBackground(120, 15, {.5f, .5f, .6f}, {.7f, .7f, .6f}))};
    for (const auto &[i, key] : std::array{std::pair{0, "icon.tooltip"}, std::pair{2, "progress.tooltip"},
                                           std::pair{3, "close.tooltip"}}) {
        auto tip = s.selected(key).message.text;
        buttons.validateTooltip(tip);
        s.controls[i]->tooltip = std::move(tip);
    }
    s.caption = s.prepareCaption("status.target", false);
    s.controls[2]->caption = s.caption->reveal.text();
    session.attachDecypher(task, _state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
DecypherWindow::~DecypherWindow() { _state->retire(); }
TaskHandle DecypherWindow::task() const { return _state->handle; }
bool DecypherWindow::active() const { return _state->active(); }
bool DecypherWindow::animating() const {
    return active() && (_state->movement || _state->caption->reveal.active());
}
void DecypherWindow::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void DecypherWindow::raise() {
    if (active())
        for (const auto &b : _state->controls)
            _state->buttons.bringToFront(b->id());
}
void DecypherWindow::update(std::uint32_t now, bool blocked) {
    auto &s = *_state;
    s.now = now;
    if (!active()) {
        s.retire();
        return;
    }
    try {
        if (s.serial == UINT64_MAX)
            throw std::runtime_error("Decypher window revision exhausted");
        ++s.serial;
        const bool close = std::exchange(s.closeRequested, false),
                   select = std::exchange(s.selectRequested, false);
        if (!blocked && close) {
            s.session.tasks()->remove(s.handle, TaskRetirement::Closed);
            s.retire();
            return;
        }
        if (!blocked && select) {
            s.session.tasks()->select(s.handle);
            s.movement.reset();
            raise();
        }
        if (s.movement) {
            bool done = true;
            for (unsigned i = 0; i < 4; ++i) {
                const auto &m = (*s.movement)[i];
                const auto elapsed = std::min(now - m.started, 1000u);
                const auto p = elapsed == 1000 ? m.to
                                               : SDL_Point{m.from.x + int(double(m.xRate) * elapsed),
                                                           m.from.y + int(double(m.yRate) * elapsed)};
                s.controls[i]->bounds.x = p.x;
                s.controls[i]->bounds.y = p.y;
                done = done && elapsed == 1000;
            }
            if (done)
                s.movement.reset();
        }
        if (!blocked && s.session.state()->speed && s.session.tasks()->selected() == s.handle) {
            if (const auto p = s.buttons.pointerPosition()) {
                s.movement.reset();
                s.moveTo({p->x + 3, p->y});
                raise();
            }
        }
        s.caption->reveal.update(now);
        if (s.controls[2]->caption != s.caption->reveal.text()) {
            s.shape(*s.caption);
            s.controls[2]->caption = s.caption->reveal.text();
        }
    } catch (...) {
        s.retire();
        if (auto *tasks = s.session.tasks(); tasks && tasks->record(s.handle)) {
            try {
                if (tasks->active())
                    tasks->remove(s.handle, TaskRetirement::Failed);
                else
                    tasks->cancel();
            } catch (...) {
                tasks->cancel();
            }
        }
        throw;
    }
}
void DecypherWindow::draw() {
    if (!active())
        return;
    auto &s = *_state;
    RenderState restore(s.renderer);
    check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    const auto &icon = s.controls[0]->bounds, &border = s.controls[1]->bounds, &bar = s.controls[2]->bounds,
               &close = s.controls[3]->bounds;
    s.icon->draw(icon.x, icon.y, ImageDrawMode::Blend);
    const auto appearance = s.buttons.state(s.controls[1]);
    s.borders[unsigned(appearance)]->draw(border.x, border.y, ImageDrawMode::Blend, {255, 255, 255}, 217);
    check(SDL_SetRenderDrawBlendMode(&s.renderer, SDL_BLENDMODE_BLEND));
    if (appearance != ButtonState::Normal) {
        check(SDL_SetRenderDrawColorFloat(&s.renderer, .3f, .3f, .7f, 1));
        const SDL_FRect box{float(border.x), float(border.y), 120, 15};
        check(SDL_RenderRect(&s.renderer, &box));
    }
    float shade = float(bar.w) / 100.f;
    if (s.buttons.state(s.controls[2]) == ButtonState::Highlighted)
        shade *= 2;
    check(SDL_SetRenderDrawColorFloat(&s.renderer, 0, std::clamp(1.5f - shade, 0.f, 1.f),
                                      std::clamp(shade, 0.f, 1.f), .6f));
    SDL_Rect viewport{};
    check(SDL_GetRenderViewport(&s.renderer, &viewport));
    const auto edge = std::int64_t(bar.x) + bar.w;
    const auto left = std::max<std::int64_t>(0, std::min<std::int64_t>(bar.x, edge)),
               right = std::min<std::int64_t>(viewport.w, std::max<std::int64_t>(bar.x, edge));
    if (right > left) {
        const SDL_FRect box{float(left), float(bar.y), float(right - left), 13};
        check(SDL_RenderFillRect(&s.renderer, &box));
    }
    s.paint(*s.caption, bar.x, bar.y);
    s.close[unsigned(s.buttons.state(s.controls[3]))]->draw(close.x, close.y, ImageDrawMode::Blend);
}
} // namespace HackerElite
