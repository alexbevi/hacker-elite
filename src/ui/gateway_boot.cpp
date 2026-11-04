/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "ui/gateway_boot.h"
#include "audio/resource_key.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view behavior = "org.hackerelite.base:session.boot";
constexpr SDL_Rect returnBounds{864, 10, 150, 20};
struct Part {
    std::string id;
    RemoteText text;
};
struct Download {
    std::uint32_t start, duration;
    int width = 0;
    bool resizing = true;
    std::string tooltip, progressTooltip;
};
struct Presentation {
    std::vector<Part> parts;
    std::optional<Download> download;
    unsigned checks = 0;
};
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
std::uint32_t duration(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    if (number < 1 || number > 600000)
        throw std::runtime_error("Boot duration must be 1..600000 ms");
    return static_cast<std::uint32_t>(number);
}
const std::string &string(const ScriptValue &value) {
    return std::get<std::string>(value);
}
} // namespace
struct GatewayBoot::State {
    struct Timer {
        std::uint32_t start, delay;
    };
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    std::string locale;
    bool reference;
    ButtonManager *buttons;
    MessageBox *messages;
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
    RemoteText back;
    Presentation shown;
    std::optional<Presentation> staged;
    std::optional<Timer> timer;
    std::optional<std::uint32_t> stagedDelay;
    std::optional<std::string> error;
    SoundCommandQueue sounds;
    std::uint32_t now = 0;
    bool invoking = false, effect = false, stagedCompletion = false;
    bool failed = false, cancelled = false, returning = false, completed = false, completion = false;

    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, std::string language, bool force,
          ButtonManager &controls, MessageBox &dialogs, ScriptCancellation token)
        : data(runtime), content(&packs), fonts(&faces), locale(std::move(language)),
          reference(!force && locale == "en"), buttons(&controls), messages(&dialogs), cancellation(std::move(token)),
          back{} {}
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    CatalogSelection lookup(std::string_view id) const { return content->lookup(behavior, locale, id); }
    RemoteText prepare(const CatalogSelection &selected, SDL_Rect bounds) const {
        return prepareRemoteText(data, *fonts, selected, RemoteTextStyle::Text, bounds, reference);
    }
    RemoteText prepare(std::string_view id, SDL_Rect bounds) const { return prepare(lookup(id), bounds); }
    CatalogSelection percent(std::string_view id, std::int64_t value) const {
        return content->format(behavior, locale, id, {{"percent", value}});
    }
    void active() const {
        if (!invoking || stopped())
            throw std::runtime_error("Boot hosts require an exported invocation");
    }
    Presentation &candidate() {
        active();
        if (effect)
            throw std::runtime_error("Boot accepts one presentation or completion effect per invocation");
        effect = true;
        staged = shown;
        return *staged;
    }
    void publish() {
        for (const auto &part : shown.parts)
            if (std::none_of(staged->parts.begin(), staged->parts.end(),
                             [&](const Part &next) { return next.id == part.id; }))
                buttons->remove(part.id);
        if (!staged->download)
            buttons->remove("downloadingUOS");
        shown = std::move(*staged);
        for (const auto &part : shown.parts) {
            auto button = buttons->get(part.id);
            if (!button)
                button = buttons->add(part.id, part.text.bounds);
            button->caption = part.text.text;
            if (part.id == "downloadingUOS_prog")
                button->tooltip = shown.download->progressTooltip;
            for (const auto action : {PointerAction::Up, PointerAction::Down, PointerAction::Move})
                button->on(action, {});
            if (part.id == "downloadingUOS_title" && !buttons->get("downloadingUOS")) {
                auto bar = buttons->add("downloadingUOS", {190, 210, shown.download->width, 15});
                bar->tooltip = shown.download->tooltip;
            }
        }
    }
    void invoke(std::string_view operation, std::uint32_t time) {
        if (stopped() || failed || completed)
            return;
        now = time;
        invoking = true;
        effect = false;
        stagedCompletion = false;
        staged.reset();
        stagedDelay.reset();
        sounds.discardStaged();
        struct Invocation {
            State &state;
            explicit Invocation(State &value) : state(value) {}
            Invocation(const Invocation &) = delete;
            Invocation &operator=(const Invocation &) = delete;
            ~Invocation() {
                state.invoking = false;
                state.staged.reset();
                state.stagedDelay.reset();
                state.sounds.discardStaged();
            }
        } invocation(*this);
        try {
            instance->invoke(operation, {}, cancellation);
            if (stopped())
                return;
            sounds.preparePublication();
            if (staged)
                publish();
            if (stagedDelay)
                timer = Timer{now, *stagedDelay};
            if (stagedCompletion) {
                completed = true;
                completion = true;
                timer.reset();
                if (shown.download)
                    shown.download->resizing = false;
            }
            sounds.publish();
        } catch (const std::exception &failure) {
            sounds.clear();
            instance->cancel();
            timer.reset();
            if (shown.download)
                shown.download->resizing = false;
            if (stopped())
                return;
            failed = true;
            error = failure.what();
            messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now);
        }
    }
};
GatewayBoot::GatewayBoot(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                         bool force, std::uint32_t now, ScriptCancellation cancellation)
    : messages(data, buttons, fonts, content.catalogs(), locale, 1024, 768, force) {
    const auto selected = content.behavior(behavior);
    if (!selected.requirements.contains("gateway-boot-v1") || selected.declaration.exports.size() != 2)
        throw std::runtime_error("Gateway boot requires gateway-boot-v1 and exactly start/advance exports");
    if (selected.declaration.stateSchema)
        throw std::runtime_error("Gateway boot persistent provider state is unsupported");
    for (const auto name : {"start", "advance"}) {
        const auto found = selected.declaration.exports.find(name);
        if (found == selected.declaration.exports.end() || !found->second.arguments.empty() ||
            found->second.result != ScriptKind::Nil)
            throw std::runtime_error("Gateway boot requires start() -> nil and advance() -> nil");
    }
    _state = std::make_shared<State>(data, content, fonts, locale, force, buttons, messages, std::move(cancellation));
    _state->back = prepareRemoteText(data, fonts,
                                     content.catalogs().lookup(locale, "org.hackerelite.base:onboarding.return.label"),
                                     RemoteTextStyle::Button, returnBounds, _state->reference);
    buttons.enableTooltips(data, fonts, locale, 768, _state->reference);
    auto back = buttons.add("onboarding_return", returnBounds);
    back->caption = _state->back.text;
    back->tooltip = content.catalogs().lookup(locale, "org.hackerelite.base:onboarding.return.tooltip").message.text;
    buttons.validateTooltip(back->tooltip);
    const std::weak_ptr<State> weak = _state;
    back->on(PointerAction::Up, [weak](Button &) {
        if (auto state = weak.lock(); state && !state->stopped())
            state->returning = true;
    });
    const auto owner = [weak] {
        auto state = weak.lock();
        if (!state)
            throw std::runtime_error("Gateway boot owner was destroyed");
        state->active();
        return state;
    };
    std::vector<ScriptHostFunction> host{
        {"wait",
         {ScriptKind::Integer},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto state = owner();
             if (state->stagedDelay || state->stagedCompletion)
                 throw std::runtime_error("Boot accepts one wait without completion");
             state->stagedDelay = duration(args[0]);
             return {};
         }},
        {"download_width",
         {},
         ScriptKind::Integer,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto state = owner();
             if (!state->shown.download)
                 throw std::runtime_error("Boot has no download bar");
             return std::int64_t(state->shown.download->width);
         }},
        {"begin_download",
         {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto state = owner();
             auto &next = state->candidate();
             if (next.download || next.checks)
                 throw std::runtime_error("Boot download may start only on a blank page");
             auto tooltip = state->lookup(string(args[1])).message.text;
             auto progress = state->percent(string(args[2]), 0).message.text;
             state->buttons->validateTooltip(tooltip);
             state->buttons->validateTooltip(progress);
             next.download = Download{state->now, duration(args[3]), 0, true, std::move(tooltip), std::move(progress)};
             next.parts.push_back({"downloadingUOS_title", state->prepare(string(args[0]), {180, 180, 300, 20})});
             next.parts.push_back({"downloadingUOS_prog",
                                   {"", RemoteTextStyle::Text, FontRole::Small, {150, 210, 40, 15}, true, {""}, {}}});
             next.parts.push_back(
                 {"downloadingUOS_current",
                  {" ", RemoteTextStyle::Text, FontRole::Small, {190, 230, 300, 15}, true, {" "}, {}}});
             return {};
         }},
        {"progress",
         {ScriptKind::Integer, ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto state = owner();
             auto &next = state->candidate();
             const auto value = std::get<std::int64_t>(args[0]);
             if (!next.download || value < 0 || value > 100)
                 throw std::runtime_error("Boot progress requires a download and percent 0..100");
             const auto replace = [&](std::string id, RemoteText text) {
                 std::erase_if(next.parts, [&](const Part &part) { return part.id == id; });
                 next.parts.push_back({std::move(id), std::move(text)});
             };
             replace("downloadingUOS_prog", state->prepare(state->percent(string(args[1]), value), {150, 210, 40, 15}));
             if (!string(args[2]).empty())
                 replace("downloadingUOS_current", state->prepare(string(args[2]), {190, 230, 300, 15}));
             return {};
         }},
        {"check",
         {ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto state = owner();
             auto &next = state->candidate();
             if (next.checks >= 28)
                 throw std::runtime_error("Boot check rows exceed the canvas");
             if (next.checks == 0) {
                 next.parts.clear();
                 next.download.reset();
             } else
                 next.parts.push_back(
                     {"syscheckUOS_OK_" + std::to_string(next.checks - 1),
                      state->prepare(string(args[1]), {450, 110 + static_cast<int>(next.checks) * 20, 30, 15})});
             next.parts.push_back(
                 {"syscheckUOS_" + std::to_string(next.checks),
                  state->prepare(string(args[0]), {20, 130 + static_cast<int>(next.checks) * 20, 400, 15})});
             ++next.checks;
             return {};
         }},
        {"request_completion", {}, ScriptKind::Nil, [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto state = owner();
             if (state->effect || state->stagedDelay)
                 throw std::runtime_error("Boot completion must be the only effect");
             state->effect = true;
             state->stagedCompletion = true;
             return {};
         }}};
    if (selected.requirements.contains("gateway-boot-sounds-v1")) {
        host.push_back({"cache_sound",
                        {ScriptKind::String},
                        ScriptKind::Nil,
                        [owner](std::span<const ScriptValue> args) -> ScriptValue {
                            owner()->sounds.stage(CacheSound{Detail::audioResourceKey(string(args[0]))});
                            return {};
                        }});
        host.push_back({"play_sound",
                        {ScriptKind::String, ScriptKind::Number},
                        ScriptKind::Nil,
                        [owner](std::span<const ScriptValue> args) -> ScriptValue {
                            const auto gain = std::get<double>(args[1]);
                            if (!std::isfinite(gain) || gain < 0 || gain > 1)
                                throw std::invalid_argument("Boot sound gain must be finite within 0..1");
                            owner()->sounds.stage(
                                PlaySound{Detail::audioResourceKey(string(args[0])), static_cast<float>(gain)});
                            return {};
                        }});
    }
    _state->instance = content.activate(behavior, std::move(host), _state->cancellation);
    _state->invoke("start", now);
}
GatewayBoot::~GatewayBoot() {
    cancel();
}
void GatewayBoot::rebaseClock(std::uint32_t now) noexcept {
    auto &state = *_state;
    const auto shift = now - state.now;
    if (state.timer)
        state.timer->start += shift;
    if (state.shown.download)
        state.shown.download->start += shift;
    state.now = now;
}
void GatewayBoot::event(SDL_Renderer &renderer, const SDL_Event &event) {
    if (!_state->stopped())
        buttons.event(renderer, event);
}
void GatewayBoot::update(std::uint32_t now) {
    auto &state = *_state;
    if (state.stopped())
        return;
    // Timers sample the previous frame's integer width before this frame resizes it.
    if (state.timer && now - state.timer->start > state.timer->delay) {
        state.timer.reset();
        state.invoke("advance", now);
    }
    if (state.shown.download && state.shown.download->resizing) {
        auto &bar = *state.shown.download;
        const auto elapsed = now - bar.start;
        if (elapsed >= bar.duration) {
            bar.width = 200;
            bar.resizing = false;
        } else
            bar.width = static_cast<int>(static_cast<double>(elapsed) * static_cast<float>(200.0 / bar.duration));
        buttons.get("downloadingUOS")->bounds.w = bar.width;
    }
    messages.update(now);
    buttons.updateTooltip(now);
}
void GatewayBoot::cancel() {
    _state->cancelled = true;
    _state->sounds.clear();
    if (_state->instance)
        _state->instance->cancel();
    _state->timer.reset();
    _state->completion = false;
    _state->returning = false;
    _state->shown = {};
    messages.close();
    buttons.clear();
}
bool GatewayBoot::animating() const {
    return !_state->stopped() && (_state->completion || _state->timer || (_state->shown.download && _state->shown.download->resizing) ||
                                  messages.animating() || buttons.tooltipAnimating());
}
bool GatewayBoot::takeReturnRequest() {
    return std::exchange(_state->returning, false) && !_state->stopped();
}
std::vector<SoundCommand> GatewayBoot::takeSoundCommands() {
    if (_state->stopped() || _state->failed) {
        _state->sounds.clear();
        return {};
    }
    return _state->sounds.take();
}
bool GatewayBoot::takeCompletionRequest() {
    return std::exchange(_state->completion, false) && !_state->stopped();
}
std::optional<std::string> GatewayBoot::takeError() {
    return std::exchange(_state->error, {});
}
const std::string &GatewayBoot::provider() const {
    return _state->instance->provider();
}
GatewayBootView::GatewayBootView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme)
    : _renderer(&renderer), _fonts(&fonts), _background(theme.color("Background").rgb()), _text(renderer, fonts, theme),
      _buttons(renderer, theme), _tooltips(renderer, fonts, theme), _messages(renderer, fonts, theme) {
}
void GatewayBootView::draw(const GatewayBoot &screen) {
    if (_fonts != screen._state->fonts)
        throw std::invalid_argument("Gateway boot view requires its screen's fonts");
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer, _background.r, _background.g, _background.b, 255));
    check(SDL_RenderClear(_renderer));
    if (const auto bar = screen.buttons.get("downloadingUOS"); bar && bar->bounds.w > 0)
        _buttons.button(bar->bounds, screen.buttons.state(bar));
    for (const auto &part : screen._state->shown.parts)
        _text.draw(part.text);
    if (const auto back = screen.buttons.get("onboarding_return")) {
        _buttons.button(back->bounds, screen.buttons.state(back));
        _text.draw(screen._state->back);
    }
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    _tooltips.draw(screen.buttons);
    _messages.draw(screen.messages);
}
} // namespace HackerElite
