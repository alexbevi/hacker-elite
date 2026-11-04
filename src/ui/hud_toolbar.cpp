// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/hud_toolbar.h"
#include <algorithm>
#include <limits>
#include <utility>
#include <variant>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.toolbar";
struct Item {
    const char *id, *asset, *action;
};
constexpr std::array items{Item{"hud_software", "software", "software"}, Item{"hud_hardware", "hardware", "hardware"},
                           Item{"hud_memory", "memory", "memory"},       Item{"hud_status", "status", "status"},
                           Item{"hud_finance", "finance", "finance"},    Item{"hud_sendmail", "newmail", "send-mail"}};
constexpr std::array names{"none", "hardware", "memory", "status", "finance", "send-mail", "software"};
std::string_view actionName(HudAction action) {
    const auto index = static_cast<unsigned>(action);
    if (index >= names.size())
        throw std::invalid_argument("Unknown HUD destination");
    return names[index];
}
HudAction actionValue(std::string_view name) {
    auto it = std::find(names.begin(), names.end(), name);
    if (it == names.end())
        throw std::invalid_argument("Unknown HUD destination");
    return static_cast<HudAction>(it - names.begin());
}
struct ToolbarMessage {
    CatalogSelection title, body;
};
using Effect = std::variant<HudAction, ToolbarMessage>;
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
} // namespace
struct HudToolbar::State {
    const ContentSet *content;
    std::string locale;
    ButtonManager *buttons;
    MessageBox *messages;
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
    std::array<std::array<Image, 3>, 6> images;
    std::array<std::shared_ptr<Button>, 6> controls;
    std::array<std::uint32_t, 5> durations{};
    std::array<float, 5> rates{};
    std::array<bool, 5> moving{true, true, true, true, true};
    std::weak_ptr<Button> ownedDialog;
    std::optional<Effect> staged;
    std::optional<HudAction> request;
    std::optional<std::string> error;
    HudAction selected = HudAction::None;
    std::uint32_t start, now;
    bool invoking = false, updated = false, failed = false, cancelled = false;
    State(const ContentSet &packs, std::string language, ButtonManager &manager, MessageBox &dialogs,
          std::uint32_t time, ScriptCancellation token)
        : content(&packs), locale(std::move(language)), buttons(&manager), messages(&dialogs),
          cancellation(std::move(token)), start(time), now(time) {}
    ~State() {
        closeOwned();
        for (const auto &control : controls)
            buttons->remove(control);
    }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    void closeOwned() {
        if (auto title = ownedDialog.lock(); title && buttons->contains(title))
            messages->close();
        ownedDialog.reset();
    }
    void stage(Effect effect) {
        if (staged)
            throw std::runtime_error("Toolbar accepts one effect per activation");
        staged = std::move(effect);
    }
    void activate(std::string_view action) {
        if (stopped() || failed || request || messages->visible())
            return;
        if (invoking)
            throw std::logic_error("Toolbar activation is already running");
        invoking = true;
        struct Invocation {
            State &state;
            explicit Invocation(State &s) : state(s) {}
            Invocation(const Invocation &) = delete;
            Invocation &operator=(const Invocation &) = delete;
            ~Invocation() {
                state.invoking = false;
                state.staged.reset();
            }
        } call(*this);
        try {
            const std::array<ScriptValue, 2> args{std::string(action), std::string(actionName(selected))};
            instance->invoke("activate", args, cancellation);
            if (stopped() || !staged)
                return;
            if (auto *target = std::get_if<HudAction>(&*staged))
                request = *target;
            else {
                const auto &message = std::get<ToolbarMessage>(*staged);
                closeOwned();
                if (messages->show(message.title, message.body, now))
                    ownedDialog = buttons->get("msgbox_title");
            }
        } catch (const std::exception &failure) {
            instance->cancel();
            if (stopped())
                return;
            failed = true;
            error = failure.what();
            closeOwned();
            if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                               content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
                ownedDialog = buttons->get("msgbox_title");
        }
    }
};
HudToolbar::HudToolbar(const ContentSet &content, std::string locale, ButtonManager &buttons, MessageBox &messages,
                       const Resources &resources, int height, std::uint32_t now, ScriptCancellation cancellation) {
    if (height < 70)
        throw std::invalid_argument("Toolbar height must contain the software icon");
    const auto selected = content.behavior(behavior);
    if (!selected.requirements.contains("desktop-toolbar-v1") || selected.declaration.exports.size() != 2)
        throw std::runtime_error("Toolbar requires desktop-toolbar-v1 and duration/activate exports");
    const auto duration = selected.declaration.exports.find("duration"),
               activate = selected.declaration.exports.find("activate");
    if (duration == selected.declaration.exports.end() ||
        duration->second.arguments != std::vector{ScriptKind::Integer} ||
        duration->second.result != ScriptKind::Integer || activate == selected.declaration.exports.end() ||
        activate->second.arguments != std::vector{ScriptKind::String, ScriptKind::String} ||
        activate->second.result != ScriptKind::Nil)
        throw std::runtime_error("Toolbar requires duration(integer) -> integer and activate(string, string) -> nil");
    for (const auto &item : items)
        if (buttons.get(item.id))
            throw std::runtime_error("Toolbar controls are already registered");
    _state = std::make_shared<State>(content, std::move(locale), buttons, messages, now, std::move(cancellation));
    const std::weak_ptr<State> weak = _state;
    const auto owner = [weak] {
        auto state = weak.lock();
        if (!state || state->stopped() || !state->invoking)
            throw std::runtime_error("Toolbar hosts require an active activate call");
        return state;
    };
    _state->instance =
        content.activate(behavior,
                         {{"navigate",
                           {ScriptKind::String},
                           ScriptKind::Nil,
                           [owner](std::span<const ScriptValue> args) -> ScriptValue {
                               auto state = owner();
                               state->stage(actionValue(std::get<std::string>(args[0])));
                               return {};
                           }},
                          {"show_message",
                           {ScriptKind::String, ScriptKind::String},
                           ScriptKind::Nil,
                           [owner](std::span<const ScriptValue> args) -> ScriptValue {
                               auto state = owner();
                               state->stage(ToolbarMessage{
                                   state->content->lookup(behavior, state->locale, std::get<std::string>(args[0])),
                                   state->content->lookup(behavior, state->locale, std::get<std::string>(args[1]))});
                               return {};
                           }}},
                         _state->cancellation);
    for (unsigned i = 0; i < 5; ++i) {
        const std::array<ScriptValue, 1> args{std::int64_t(i)};
        const auto value = std::get<std::int64_t>(_state->instance->invoke("duration", args, _state->cancellation));
        if (value < 0 || value > std::numeric_limits<std::int32_t>::max())
            throw std::runtime_error("Toolbar duration must be 0..2147483647 milliseconds");
        _state->durations[i] = std::max(std::uint32_t{1}, static_cast<std::uint32_t>(value));
        _state->rates[i] = static_cast<float>(static_cast<double>(i * 27) / _state->durations[i]);
    }
    std::array<std::string, 6> captions, tips;
    for (unsigned i = 0; i < items.size(); ++i) {
        const std::string key = std::string("org.hackerelite.base:hud.toolbar.") + items[i].action;
        if (i)
            captions[i] = content.catalogs().lookup(_state->locale, key + ".label").message.text;
        tips[i] = content.catalogs().lookup(_state->locale, key + ".tooltip").message.text;
        buttons.validateTooltip(tips[i]);
        for (unsigned j = 0; j < 3; ++j) {
            const std::string path =
                std::string("graphics/hud/") + items[i].asset + std::array{".tif", "_h.tif", "_c.tif"}[j];
            _state->images[i][j] = decodeTiff(resources.read(path), path);
            _state->images[i][j].setAlpha(0.85f);
        }
    }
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
    _state->instance->cancel();
    _state->closeOwned();
    for (const auto &control : _state->controls)
        _state->buttons->remove(control);
}
void HudToolbar::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void HudToolbar::event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now) {
    if (!_state->stopped()) {
        _state->now = now;
        _state->buttons->event(renderer, event);
    }
}
void HudToolbar::update(std::uint32_t now, bool animations) {
    auto &state = *_state;
    if (state.stopped())
        return;
    state.updated = true;
    state.now = now;
    const auto elapsed = now - state.start;
    if (animations && elapsed >= 0x80000000U)
        return;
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
    if (!_state->stopped() && !_state->updated)
        _state->start = now;
}
void HudToolbar::setSelection(HudAction action) {
    actionName(action);
    if (action == HudAction::Software)
        throw std::invalid_argument("Software menu does not select a local toolbar pane");
    if (!_state->stopped())
        _state->selected = action;
}
bool HudToolbar::animating() const {
    return !_state->stopped() &&
           std::any_of(_state->moving.begin(), _state->moving.end(), [](bool value) { return value; });
}
std::optional<HudAction> HudToolbar::takeRequest() {
    auto request = std::exchange(_state->request, {});
    return _state->stopped() ? std::nullopt : request;
}
std::optional<std::string> HudToolbar::takeError() { return std::exchange(_state->error, {}); }
const std::string &HudToolbar::provider() const { return _state->instance->provider(); }
HudToolbarView::HudToolbarView(SDL_Renderer &renderer, const HudToolbar &toolbar) : _renderer(&renderer) {
    for (unsigned i = 0; i < 6; ++i)
        for (unsigned j = 0; j < 3; ++j)
            _images[i][j] = std::make_unique<ImageTexture>(renderer, toolbar._state->images[i][j]);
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
    for (unsigned i = 0; i < 6; ++i)
        if (state.buttons->contains(state.controls[i])) {
            const auto &control = state.controls[i];
            auto appearance = static_cast<unsigned>(state.buttons->state(control));
            if (i && state.selected == actionValue(items[i].action))
                appearance = appearance == 2 ? 0 : 2;
            check(SDL_SetRenderClipRect(_renderer, &control->bounds));
            _images[i][appearance]->draw(control->bounds.x, control->bounds.y, ImageDrawMode::Opaque);
        }
}
} // namespace HackerElite
