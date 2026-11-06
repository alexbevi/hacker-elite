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

#include "ui/hardware_pane.h"
#include "ui/caption_reveal.h"
#include <algorithm>
#include <limits>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.hardware";
constexpr SDL_Rect panel{725, 187, 296, 480}, title{728, 190, 289, 15}, hardware{768, 227, 80, 20},
    cpu{728, 257, 286, 15}, modem{728, 272, 286, 15}, memory{728, 287, 286, 15}, devices{728, 317, 286, 240},
    upgradesTitle{748, 477, 80, 20}, upgrades{728, 497, 286, 60}, layout{728, 649, 289, 15};
constexpr std::array ids{
    "localint_background", "hw_title",    "hw_hardwaretitle",    "hw_cpu",         "hw_modem",
    "hw_memory",           "hw_hardware", "hw_hudupgradestitle", "hw_hudupgrades", "hw_showgateway"};
constexpr std::array bounds{panel, title, hardware, cpu, modem, memory, devices, upgradesTitle, upgrades, layout};
constexpr std::array<unsigned, 5> captionControls{3, 4, 5, 6, 8};
constexpr std::array<std::string_view, 5> slots{"cpu", "bandwidth", "memory", "devices", "upgrades"};
using Style = RemoteTextStyle;
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct Caption {
    CatalogSelection target;
    std::unique_ptr<CaptionReveal> reveal;
    RemoteText shown;
};
struct Page {
    RemoteText title, hardware, upgrades, layout;
    std::string closeTooltip, layoutTooltip;
    std::array<std::optional<Caption>, 5> captions;
};
} // namespace
struct HardwarePane::State {
    const IcuData *data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    const GatewayDefinition *definition;
    SessionGateway snapshot;
    std::string locale, agent;
    std::uint64_t revision;
    bool reference;
    ScriptCancellation cancellation;
    std::weak_ptr<State> self;
    std::array<std::shared_ptr<Button>, 10> controls;
    std::weak_ptr<Button> dialog;
    std::unique_ptr<BehaviorInstance> instance;
    std::unique_ptr<Page> page;
    std::optional<HardwareAction> request, stagedRequest;
    std::optional<std::string> error;
    std::uint32_t now;
    enum class Call { None, Start, Activate } call = Call::None;
    bool cancelled = false, failed = false;
    State(const IcuData &d, const ContentSet &c, const FontSet &f, ButtonManager &b, MessageBox &m, GameSession &s,
          const GatewayDefinition &def, std::string language, std::uint32_t time, bool localized,
          ScriptCancellation token)
        : data(&d), content(&c), fonts(&f), buttons(&b), messages(&m), session(&s), definition(&def),
          snapshot(s.state()->gateway), locale(std::move(language)), agent(s.state()->profile.registration.name),
          revision(s.revision()), reference(!localized && locale == "en"), cancellation(std::move(token)), now(time) {}
    ~State() { cancel(); }
    bool live() const {
        const auto model = session->state();
        return !cancelled && !(cancellation && cancellation->load()) && model && model->bootComplete &&
               session->revision() == revision && model->profile.registration.name == agent;
    }
    bool registered() const {
        return std::ranges::all_of(controls, [&](const auto &button) { return buttons->contains(button); });
    }
    void stopCaptions() {
        if (page)
            for (auto &caption : page->captions)
                if (caption)
                    caption->reveal->cancel();
    }
    void cancel() {
        cancelled = true;
        request.reset();
        stagedRequest.reset();
        stopCaptions();
        if (instance)
            instance->cancel();
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
        for (const auto &control : controls)
            buttons->remove(control);
    }
    void guard(Call required) const {
        if (!live() || failed || call != required)
            throw std::runtime_error("Hardware host requires its active exported call");
    }
    CatalogSelection lookup(std::string_view id) const { return content->lookup(behavior, locale, id); }
    RemoteText prepare(const CatalogSelection &value, Style style, SDL_Rect region) const {
        return prepareRemoteText(*data, *fonts, value, style, region, reference);
    }
    std::size_t slot(std::string_view name, bool list) const {
        const auto found = std::find(slots.begin(), slots.end(), name);
        if (found == slots.end() || (static_cast<std::size_t>(found - slots.begin()) >= 3) != list)
            throw std::runtime_error("Unknown hardware caption slot");
        return static_cast<std::size_t>(found - slots.begin());
    }
    void caption(std::size_t index, CatalogSelection target, std::int64_t rate, std::int64_t duration) {
        guard(Call::Start);
        if (!page || page->captions[index])
            throw std::runtime_error("Hardware requires presentation and one caption per slot");
        constexpr auto maximum = std::numeric_limits<std::int32_t>::max();
        if (rate < 0 || rate > maximum || duration < 0 || duration > maximum || (rate == 0) == (duration == 0))
            throw std::runtime_error("Hardware caption requires one positive rate or duration below 2^31 ms");
        if (rate)
            duration = static_cast<std::int64_t>(TextBuffer(*data, target.message.text).graphemes()) * rate;
        if (duration > maximum)
            throw std::runtime_error("Hardware caption duration exceeds 2^31 ms");
        const auto region = bounds[captionControls[index]];
        prepare(target, Style::LocalText, region);
        auto reveal = std::make_unique<CaptionReveal>(*data);
        reveal->start(target.message.text, now, static_cast<std::uint32_t>(duration));
        auto blank = target;
        blank.message.text.clear();
        page->captions[index] = Caption{std::move(target), std::move(reveal), prepare(blank, Style::LocalText, region)};
    }
    void failure(const std::exception &why) {
        if (failed)
            return;
        failed = true;
        instance->cancel();
        request.reset();
        stagedRequest.reset();
        stopCaptions();
        error = why.what();
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    void activate(std::string_view action) {
        if (!live() || failed || request || messages->visible())
            return;
        if (call != Call::None)
            throw std::logic_error("Hardware invocation is already active");
        call = Call::Activate;
        stagedRequest.reset();
        struct Invocation {
            State &s;
            explicit Invocation(State &value) : s(value) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() {
                s.call = Call::None;
                s.stagedRequest.reset();
            }
        } invocation(*this);
        try {
            if (!registered())
                throw std::runtime_error("Hardware registrations changed");
            const std::array<ScriptValue, 1> args{std::string(action)};
            instance->invoke("activate", args, cancellation);
            if (live())
                request = stagedRequest;
        } catch (const std::exception &why) {
            failure(why);
        }
    }
};
HardwarePane::HardwarePane(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                           ButtonManager &buttons, MessageBox &messages, GameSession &session,
                           const GatewayDefinition &definition, std::uint32_t now, bool localized,
                           ScriptCancellation cancellation) {
    if (!session.state() || !session.state()->bootComplete || definition.bandwidth < 1 ||
        session.state()->gateway.definition != definition.name)
        throw std::runtime_error("Hardware requires a live booted session and its selected gateway definition");
    const auto selected = content.behavior(behavior);
    if (!selected.requirements.contains("desktop-hardware-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 2)
        throw std::runtime_error("Hardware requires desktop-hardware-v1 and transient start/activate exports");
    for (const auto name : {"start", "activate"}) {
        const auto found = selected.declaration.exports.find(name);
        const auto arguments =
            name == std::string_view("start") ? std::vector<ScriptKind>{} : std::vector{ScriptKind::String};
        if (found == selected.declaration.exports.end() || found->second.arguments != arguments ||
            found->second.result != ScriptKind::Nil)
            throw std::runtime_error("Hardware requires start()/activate(string) -> nil");
    }
    _state = std::make_shared<State>(data, content, fonts, buttons, messages, session, definition, std::move(locale),
                                     now, localized, std::move(cancellation));
    auto &s = *_state;
    s.self = _state;
    const auto owner = [weak = s.self] {
        auto s = weak.lock();
        if (!s || !s->live())
            throw std::runtime_error("Hardware owner is inactive");
        return s;
    };
    std::vector<ScriptHostFunction> hosts{
        {"present", std::vector<ScriptKind>(6, ScriptKind::String), ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             if (s->page)
                 throw std::runtime_error("Hardware presentation already supplied");
             auto page = std::make_unique<Page>();
             const auto value = [&](unsigned i) { return s->lookup(std::get<std::string>(args[i])); };
             page->title = s->prepare(value(0), Style::Button, title);
             page->closeTooltip = value(1).message.text;
             // Mini-titles paint beyond their nominal 80-pixel input bounds, as native does.
             page->hardware =
                 s->prepare(value(2), Style::MiniTitle, {hardware.x, hardware.y, 1024 - hardware.x, hardware.h});
             page->upgrades = s->prepare(value(3), Style::MiniTitle,
                                         {upgradesTitle.x, upgradesTitle.y, 1024 - upgradesTitle.x, upgradesTitle.h});
             page->layout = s->prepare(value(4), Style::Button, layout);
             page->layoutTooltip = value(5).message.text;
             s->buttons->validateTooltip(page->closeTooltip);
             s->buttons->validateTooltip(page->layoutTooltip);
             s->page = std::move(page);
             return {};
         }},
        {"value",
         {ScriptKind::String},
         ScriptKind::Integer,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             const auto &key = std::get<std::string>(args[0]);
             if (key == "cpu-count")
                 return std::int64_t(s->snapshot.cpus.size());
             if (key == "modem")
                 return std::int64_t(s->snapshot.modem);
             if (key == "bandwidth-limit")
                 return std::int64_t(s->definition->bandwidth);
             if (key == "memory")
                 return std::int64_t(s->snapshot.memory);
             if (key == "device-count")
                 return std::int64_t(s->snapshot.security.size());
             if (key == "upgrade-count")
                 return std::int64_t(s->snapshot.upgrades.size());
             throw std::runtime_error("Unknown hardware value");
         }},
        {"cpu",
         {ScriptKind::Integer},
         ScriptKind::Integer,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             const auto index = std::get<std::int64_t>(args[0]);
             if (index < 1 || static_cast<std::uint64_t>(index) > s->snapshot.cpus.size())
                 throw std::runtime_error("Hardware CPU index out of range");
             return std::int64_t(s->snapshot.cpus[static_cast<std::size_t>(index - 1)]);
         }},
        {"item",
         {ScriptKind::String, ScriptKind::Integer},
         ScriptKind::String,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             const auto &kind = std::get<std::string>(args[0]);
             if (kind != "devices" && kind != "upgrades")
                 throw std::runtime_error("Unknown hardware list");
             const auto &items = kind == "devices" ? s->snapshot.security : s->snapshot.upgrades;
             const auto index = std::get<std::int64_t>(args[1]);
             if (index < 1 || static_cast<std::uint64_t>(index) > items.size())
                 throw std::runtime_error("Hardware item index out of range");
             return items[static_cast<std::size_t>(index - 1)];
         }},
        {"text",
         {ScriptKind::String},
         ScriptKind::String,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             return s->lookup(std::get<std::string>(args[0])).message.text;
         }},
        {"stat",
         {ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             const auto index = s->slot(std::get<std::string>(args[0]), false);
             constexpr std::array fields{"speed", "bandwidth", "memory"};
             s->caption(index,
                        s->content->format(behavior, s->locale, std::get<std::string>(args[1]),
                                           {{fields[index], std::get<std::int64_t>(args[2])}}),
                        std::get<std::int64_t>(args[3]), std::get<std::int64_t>(args[4]));
             return {};
         }},
        {"list",
         {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             const auto index = s->slot(std::get<std::string>(args[0]), true);
             s->caption(index,
                        s->content->format(behavior, s->locale, std::get<std::string>(args[1]),
                                           {{"items", std::get<std::string>(args[2])}}),
                        std::get<std::int64_t>(args[3]), std::get<std::int64_t>(args[4]));
             return {};
         }},
        {"request", {ScriptKind::String}, ScriptKind::Nil, [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Activate);
             if (s->stagedRequest)
                 throw std::runtime_error("Hardware accepts one request per activation");
             const auto &action = std::get<std::string>(args[0]);
             if (action != "close" && action != "layout")
                 throw std::runtime_error("Unknown hardware action");
             s->stagedRequest = action == "close" ? HardwareAction::Close : HardwareAction::Layout;
             return {};
         }}};
    s.instance = content.activate(behavior, std::move(hosts), s.cancellation);
    s.call = State::Call::Start;
    try {
        s.instance->invoke("start", {}, s.cancellation);
    } catch (...) {
        s.instance->cancel();
        s.call = State::Call::None;
        throw;
    }
    s.call = State::Call::None;
    if (!s.live() || !s.page || std::ranges::any_of(s.page->captions, [](const auto &caption) { return !caption; }))
        throw std::runtime_error("Hardware start requires a complete pane");
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    for (const auto id : ids)
        if (buttons.get(id))
            throw std::runtime_error("Hardware control is already owned");
    for (unsigned i = 0; i < ids.size(); ++i) {
        s.controls[i] = buttons.add(ids[i], bounds[i]);
        if (i != 1 && i != 9)
            for (const auto action : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
                s.controls[i]->on(action, {});
    }
    s.controls[1]->caption = s.page->title.text;
    s.controls[1]->tooltip = s.page->closeTooltip;
    s.controls[2]->caption = s.page->hardware.text;
    s.controls[7]->caption = s.page->upgrades.text;
    s.controls[9]->caption = s.page->layout.text;
    s.controls[9]->tooltip = s.page->layoutTooltip;
    for (const auto index : {1u, 9u})
        s.controls[index]->on(PointerAction::Up, [weak = s.self, index](Button &) {
            if (auto s = weak.lock())
                s->activate(index == 1 ? "close" : "layout");
        });
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
HardwarePane::~HardwarePane() = default;
void HardwarePane::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void HardwarePane::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.live()) {
        s.cancel();
        return;
    }
    if (s.failed)
        return;
    try {
        if (!s.registered())
            throw std::runtime_error("Hardware registrations changed");
        std::array<std::optional<RemoteText>, 5> prepared;
        std::array<std::string, 5> captions;
        for (unsigned i = 0; i < 5; ++i) {
            auto &caption = *s.page->captions[i];
            caption.reveal->update(now);
            if (caption.shown.text == caption.reveal->text())
                continue;
            auto prefix = caption.target;
            prefix.message.text = caption.reveal->text();
            prepared[i] = s.prepare(prefix, Style::LocalText, bounds[captionControls[i]]);
            captions[i] = prefix.message.text;
        }
        if (!s.live()) {
            s.cancel();
            return;
        }
        for (unsigned i = 0; i < 5; ++i)
            if (prepared[i]) {
                s.page->captions[i]->shown = std::move(*prepared[i]);
                s.controls[captionControls[i]]->caption.swap(captions[i]);
            }
    } catch (const std::exception &why) {
        s.failure(why);
    }
}
std::optional<HardwareAction> HardwarePane::takeRequest() {
    return _state->live() ? std::exchange(_state->request, {}) : std::nullopt;
}
std::optional<std::string> HardwarePane::takeError() { return std::exchange(_state->error, {}); }
void HardwarePane::cancel() { _state->cancel(); }
std::vector<std::shared_ptr<Button>> HardwarePane::registrations() const {
    return {_state->controls.begin(), _state->controls.end()};
}
HardwarePaneView::HardwarePaneView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme)
    : _renderer(&renderer), _fonts(&fonts), _backgrounds(renderer, theme), _text(renderer, fonts, theme),
      _border(theme.color("PanelBorder").rgb()) {}
void HardwarePaneView::draw(const HardwarePane &pane) {
    const auto &s = *pane._state;
    if (!s.live() || !s.page || !s.registered())
        return;
    if (s.fonts != _fonts)
        throw std::invalid_argument("Hardware view requires its pane's fonts");
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Clip {
        SDL_Renderer *r;
        bool enabled;
        SDL_Rect rect;
        ~Clip() { SDL_SetRenderClipRect(r, enabled ? &rect : nullptr); }
    } restore{_renderer, clipped, previous};
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    _backgrounds.panel(panel);
    check(SDL_SetRenderDrawColor(_renderer, _border.r, _border.g, _border.b, 255));
    const SDL_FRect frame{float(panel.x), float(panel.y), float(panel.w), float(panel.h)};
    check(SDL_RenderRect(_renderer, &frame));
    _backgrounds.button(title, s.buttons->state(s.controls[1]));
    _text.draw(s.page->title);
    _text.draw(s.page->hardware);
    for (unsigned i = 0; i < 4; ++i)
        _text.draw(s.page->captions[i]->shown);
    _text.draw(s.page->upgrades);
    _text.draw(s.page->captions[4]->shown);
    _backgrounds.button(layout, s.buttons->state(s.controls[9]));
    _text.draw(s.page->layout);
}
} // namespace HackerElite
