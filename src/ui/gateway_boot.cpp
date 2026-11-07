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

#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
struct Package { int limit; const char *name; };
constexpr std::array packages{
    Package{5,"core"}, Package{10,"kernel"}, Package{15,"loader"}, Package{20,"gateway"},
    Package{25,"memory"}, Package{30,"status"}, Package{35,"finance"}, Package{40,"mail"},
    Package{45,"mission"}, Package{50,"clock"}, Package{55,"multitasking"}, Package{60,"map"},
    Package{75,"communications"}, Package{80,"security"}, Package{85,"utilities"},
    Package{90,"tutorial"}, Package{95,"renderer"}, Package{100,"connect"}
};
constexpr std::array checks{"cpu", "modem", "memory", "integrity", "security", "files", "tsr",
    "run-kernel", "kernel-init", "network", "copier", "deleter", "tasks", "gui"};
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
    enum class Phase { Waiting, Downloading, Checking, Finishing, Complete };
    Phase phase = Phase::Waiting;
    Presentation preparedDownload;
    RemoteText back;
    Presentation shown;
    std::optional<Presentation> staged;
    std::optional<Timer> timer;
    std::optional<std::uint32_t> stagedDelay;
    std::optional<std::string> error;
    SoundCommandQueue sounds;
    std::uint32_t now = 0;
    bool transitioning = false, effect = false, stagedCompletion = false;
    bool failed = false, cancelled = false, returning = false, completed = false, completion = false;

    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, std::string language, bool force,
          ButtonManager &controls, MessageBox &dialogs, ScriptCancellation token)
        : data(runtime), content(&packs), fonts(&faces), locale(std::move(language)),
          reference(!force && locale == "en"), buttons(&controls), messages(&dialogs), cancellation(std::move(token)),
          back{} {}
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    CatalogSelection lookup(std::string_view id) const { return content->catalogs().lookup(locale, "org.hackerelite.base:boot."+std::string(id)); }
    RemoteText prepare(const CatalogSelection &selected, SDL_Rect bounds) const {
        return prepareRemoteText(data, *fonts, selected, RemoteTextStyle::Text, bounds, reference);
    }
    RemoteText prepare(std::string_view id, SDL_Rect bounds) const { return prepare(lookup(id), bounds); }
    CatalogSelection percent(std::int64_t value) const {
        return content->catalogs().format(locale, "org.hackerelite.base:boot.percent", {{"percent", value}});
    }
    void active() const {
        if (!transitioning || stopped())
            throw std::runtime_error("Boot requires an active transition");
    }
    Presentation &candidate() {
        active();
        if (effect)
            throw std::runtime_error("Boot accepts one presentation per transition");
        effect = true;
        staged = shown;
        return *staged;
    }
    void prepareDownload() {
        auto tooltip = lookup("download-tooltip").message.text;
        auto progress = percent(0).message.text;
        buttons->validateTooltip(tooltip);
        buttons->validateTooltip(progress);
        preparedDownload.download = Download{0,5000,0,true,std::move(tooltip),std::move(progress)};
        preparedDownload.parts.push_back({"downloadingUOS_title",prepare("download",{180,180,300,20})});
        preparedDownload.parts.push_back({"downloadingUOS_prog",{"",RemoteTextStyle::Text,FontRole::Small,{150,210,40,15},true,{""},{}}});
        preparedDownload.parts.push_back({"downloadingUOS_current",{" ",RemoteTextStyle::Text,FontRole::Small,{190,230,300,15},true,{" "},{}}});
    }
    void advance() {
        switch (phase) {
        case Phase::Waiting: {
            auto &next = candidate();
            next = std::move(preparedDownload);
            next.download->start = now;
            stagedDelay = 100;
            phase = Phase::Downloading;
            break;
        }
        case Phase::Downloading: {
            const auto value = shown.download->width/2;
            auto &next = candidate();
            const auto replace = [&](std::string id, RemoteText text) {
                std::erase_if(next.parts,[&](const Part &part) { return part.id==id; });
                next.parts.push_back({std::move(id),std::move(text)});
            };
            replace("downloadingUOS_prog",prepare(percent(value),{150,210,40,15}));
            for (const auto &package : packages) {
                if (value < package.limit) {
                    replace("downloadingUOS_current",prepare("package."+std::string(package.name),{190,230,300,15}));
                    break;
                }
            }
            if (value >= 100) { phase = Phase::Checking; stagedDelay = 500; }
            else stagedDelay = 100;
            break;
        }
        case Phase::Checking:
            if (shown.checks < checks.size()) {
                auto &next = candidate();
                if (next.checks==0) { next.parts.clear(); next.download.reset(); }
                else next.parts.push_back({"syscheckUOS_OK_"+std::to_string(next.checks-1),
                    prepare("ok",{450,110+static_cast<int>(next.checks)*20,30,15})});
                next.parts.push_back({"syscheckUOS_"+std::to_string(next.checks),
                    prepare("check."+std::string(checks[next.checks]),{20,130+static_cast<int>(next.checks)*20,400,15})});
                ++next.checks;
                sounds.stage(PlaySound{"sounds/done.wav",0.25f});
            } else phase = Phase::Finishing;
            stagedDelay = 250;
            break;
        case Phase::Finishing:
            stagedCompletion = true;
            phase = Phase::Complete;
            break;
        case Phase::Complete:
            break;
        }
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
    void transition(bool starting, std::uint32_t time) {
        if (stopped() || failed || completed)
            return;
        now = time;
        transitioning = true;
        effect = false;
        stagedCompletion = false;
        staged.reset();
        stagedDelay.reset();
        sounds.discardStaged();
        struct Transition {
            State &state;
            explicit Transition(State &value) : state(value) {}
            Transition(const Transition &) = delete;
            Transition &operator=(const Transition &) = delete;
            ~Transition() {
                state.transitioning = false;
                state.staged.reset();
                state.stagedDelay.reset();
                state.sounds.discardStaged();
            }
        } transition(*this);
        try {
            if (starting) {
                sounds.stage(CacheSound{"sounds/done.wav"});
                stagedDelay = 100;
            } else advance();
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
    _state->prepareDownload();
    _state->transition(true,now);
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
        state.transition(false, now);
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
