// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/hud_toolbar.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
struct Item {
    const char *id, *asset, *key;
    HudAction action;
};
constexpr std::array items{
    Item{"hud_software", "software", "software", HudAction::Software},
    Item{"hud_hardware", "hardware", "hardware", HudAction::Hardware},
    Item{"hud_memory", "memory", "memory", HudAction::Memory},
    Item{"hud_status", "status", "status", HudAction::Status},
    Item{"hud_finance", "finance", "finance", HudAction::Finance},
    Item{"hud_sendmail", "newmail", "send-mail", HudAction::SendMail}};
constexpr int analysisSize = 24;
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
} // namespace
struct HudToolbar::State {
    ButtonManager *buttons;
    MessageBox *messages;
    ScriptCancellation cancellation;
    std::array<std::array<Image, 3>, items.size()> images;
    std::array<Image, 3> analysisImages;
    std::array<std::shared_ptr<Button>, 6> controls;
    std::shared_ptr<Button> analysis;
    std::optional<std::uint32_t> analysisStart;
    int height;
    std::array<std::uint32_t, 5> durations{};
    std::array<float, 5> rates{};
    std::array<bool, 5> moving{true, true, true, true, true};
    std::optional<HudAction> request;
    HudAction selected = HudAction::None;
    std::uint32_t start;
    bool updated = false, cancelled = false;
    State(ButtonManager &manager, MessageBox &dialogs, std::uint32_t time, int screenHeight, ScriptCancellation token)
        : buttons(&manager), messages(&dialogs), cancellation(std::move(token)), height(screenHeight), start(time) {}
    ~State() {
        buttons->remove(analysis);
        for (const auto &control : controls)
            buttons->remove(control);
    }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    void activate(HudAction action) {
        if (stopped() || request || messages->visible())
            return;
        request = action != HudAction::Software && action == selected ? HudAction::None : action;
    }
};
HudToolbar::HudToolbar(const ContentSet &content, std::string locale, ButtonManager &buttons, MessageBox &messages,
                       const Resources &resources, int height, std::uint32_t now, ScriptCancellation cancellation) {
    if (height < 70)
        throw std::invalid_argument("Toolbar height must contain the software icon");
    for (const auto &item : items)
        if (buttons.get(item.id))
            throw std::runtime_error("Toolbar controls are already registered");
    _state = std::make_shared<State>(buttons, messages, now, height, std::move(cancellation));
    const std::weak_ptr<State> weak = _state;
    for (unsigned i = 0; i < 5; ++i) {
        _state->durations[i] = 200 + i * 100;
        _state->rates[i] = static_cast<float>(static_cast<double>(i * 27) / _state->durations[i]);
    }
    const auto loadImages = [&](std::string_view asset, std::array<Image, 3> &images) {
        constexpr std::array suffixes{".tif", "_h.tif", "_c.tif"};
        for (std::size_t i = 0; i < images.size(); ++i) {
            const auto path = "graphics/hud/" + std::string(asset) + suffixes[i];
            images[i] = decodeTiff(resources.read(path), path);
            images[i].setAlpha(0.85f);
        }
    };
    std::array<std::string, items.size()> captions, tips;
    for (unsigned i = 0; i < items.size(); ++i) {
        const std::string key = std::string("org.hackerelite.base:hud.toolbar.") + items[i].key;
        if (i)
            captions[i] = content.catalogs().lookup(locale, key + ".label").message.text;
        tips[i] = content.catalogs().lookup(locale, key + ".tooltip").message.text;
        buttons.validateTooltip(tips[i]);
        loadImages(items[i].asset, _state->images[i]);
    }
    loadImages("analyser", _state->analysisImages);
    if (_state->stopped())
        throw std::runtime_error("Toolbar preparation cancelled");
    for (unsigned i = 0; i < items.size(); ++i) {
        auto control =
            buttons.add(items[i].id, i ? SDL_Rect{60, height - 42, 24, 24} : SDL_Rect{3, height - 70, 53, 53});
        _state->controls[i] = control;
        control->caption = std::move(captions[i]);
        control->tooltip = std::move(tips[i]);
        control->on(PointerAction::Up, [weak, i](Button &) {
            if (auto state = weak.lock())
                state->activate(items[i].action);
        });
    }
}
HudToolbar::~HudToolbar() { cancel(); }
void HudToolbar::cancel() {
    _state->cancelled = true;
    _state->request.reset();
    _state->moving.fill(false);
    _state->analysisStart.reset();
    _state->buttons->remove(_state->analysis);
    for (const auto &control : _state->controls)
        _state->buttons->remove(control);
}
void HudToolbar::event(SDL_Renderer &renderer, const SDL_Event &event) {
    if (!_state->stopped())
        _state->buttons->event(renderer, event);
}
void HudToolbar::update(std::uint32_t now, bool animations) {
    auto &state = *_state;
    if (state.stopped())
        return;
    state.updated = true;
    const auto elapsed = now - state.start;
    if (animations && elapsed >= 0x80000000U)
        return;
    if (state.analysisStart && state.buttons->contains(state.analysis)) {
        const auto analysisElapsed = now - *state.analysisStart;
        if (!animations || analysisElapsed >= 700) {
            state.analysis->bounds.x = 195;
            state.analysisStart.reset();
        } else {
            state.analysis->bounds.x = 60 + static_cast<int>(135 * analysisElapsed / 700);
        }
    }
    for (unsigned i = 0; i < 5; ++i)
        if (state.moving[i]) {
            const bool done = !animations || elapsed >= state.durations[i];
            if (state.buttons->contains(state.controls[i + 1]))
                state.controls[i + 1]->bounds.x =
                    done ? 60 + static_cast<int>(i) * 27
                         : 60 + static_cast<int>(static_cast<double>(elapsed) * state.rates[i]);
            state.moving[i] = !done;
        }
}
void HudToolbar::rebaseClock(std::uint32_t now) noexcept {
    if (!_state->stopped() && !_state->updated) {
        _state->start = now;
        if (_state->analysisStart)
            _state->analysisStart = now;
    }
}
void HudToolbar::setSelection(HudAction action) {
    if (static_cast<unsigned>(action) > static_cast<unsigned>(HudAction::ConnectionAnalysis))
        throw std::invalid_argument("Unknown HUD destination");
    if (action == HudAction::Software)
        throw std::invalid_argument("Software menu does not select a local toolbar pane");
    if (!_state->stopped())
        _state->selected = action;
}
void HudToolbar::installConnectionAnalysis(const ContentSet &content, std::string_view locale, std::uint32_t now) {
    auto &state = *_state;
    if (state.stopped() || state.buttons->contains(state.analysis))
        return;
    if (state.buttons->get("hud_analyser"))
        throw std::runtime_error("Connection Analysis toolbar control is already registered");
    auto tooltip = content.catalogs().lookup(locale, "org.hackerelite.base:hud.toolbar.connection-analysis.tooltip").message.text;
    state.buttons->validateTooltip(tooltip);
    auto control = state.buttons->add("hud_analyser", {60, state.height - 42, analysisSize, analysisSize});
    control->tooltip = std::move(tooltip);
    control->on(PointerAction::Up, [weak = std::weak_ptr<State>(_state)](Button &) {
        if (auto active = weak.lock())
            active->activate(HudAction::ConnectionAnalysis);
    });
    state.analysis = std::move(control);
    state.analysisStart = now;
}
void HudToolbar::removeConnectionAnalysis() {
    auto &state = *_state;
    state.buttons->remove(state.analysis);
    state.analysis.reset();
    state.analysisStart.reset();
    if (state.request == HudAction::ConnectionAnalysis) state.request.reset();
    if (state.selected == HudAction::ConnectionAnalysis) state.selected = HudAction::None;
}
bool HudToolbar::animating() const {
    return !_state->stopped() &&
           ((_state->analysisStart && _state->buttons->contains(_state->analysis)) ||
            std::any_of(_state->moving.begin(), _state->moving.end(), [](bool value) { return value; }));
}
std::optional<HudAction> HudToolbar::takeRequest() {
    auto request = std::exchange(_state->request, {});
    return _state->stopped() ? std::nullopt : request;
}
HudToolbarView::HudToolbarView(SDL_Renderer &renderer, const HudToolbar &toolbar) : _renderer(&renderer) {
    for (unsigned i = 0; i < _images.size(); ++i)
        for (unsigned j = 0; j < _images[i].size(); ++j)
            _images[i][j] = std::make_unique<ImageTexture>(renderer, toolbar._state->images[i][j]);
    for (std::size_t i = 0; i < _analysisImages.size(); ++i)
        _analysisImages[i] = std::make_unique<ImageTexture>(renderer, toolbar._state->analysisImages[i]);
}
void HudToolbarView::draw(const HudToolbar &toolbar) {
    const auto &state = *toolbar._state;
    if (state.stopped())
        return;
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Clip {
        SDL_Renderer *renderer;
        bool enabled;
        SDL_Rect rect;
        ~Clip() { SDL_SetRenderClipRect(renderer, enabled ? &rect : nullptr); }
    } restore{_renderer, clipped, previous};
    const auto drawControl = [&](const std::shared_ptr<Button> &control, HudAction action, const auto &images) {
        if (!state.buttons->contains(control))
            return;
        auto appearance = state.buttons->state(control);
        if (state.selected == action)
            appearance = appearance == ButtonState::Pressed ? ButtonState::Normal : ButtonState::Pressed;
        const auto &bounds = control->bounds;
        check(SDL_SetRenderClipRect(_renderer, &bounds));
        images[static_cast<unsigned>(appearance)]->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
    };
    for (std::size_t i = 0; i < items.size(); ++i)
        drawControl(state.controls[i], items[i].action, _images[i]);
    drawControl(state.analysis, HudAction::ConnectionAnalysis, _analysisImages);
}
} // namespace HackerElite
