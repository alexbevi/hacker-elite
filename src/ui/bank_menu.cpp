// SPDX-License-Identifier: GPL-3.0-or-later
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

#include "ui/bank_menu.h"
#include <algorithm>
#include <limits>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.bank-menu";
constexpr SDL_Rect titleBounds{80, 60, 350, 25}, subtitleBounds{80, 80, 350, 20};
constexpr std::array<std::string_view, 5> actions{"account", "statement", "transfer", "loans", "done"};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct BankRow {
    std::string action, tooltip;
    RemoteText label;
    std::uint32_t duration;
    float iconX, textX, rateY;
    bool moving = true;
};
struct BankPage {
    RemoteText title, subtitle;
    std::vector<BankRow> rows;
};
struct BankMessage {
    CatalogSelection title, body;
};
RemoteText translated(RemoteText text, SDL_Rect bounds) {
    const auto dx = bounds.x - text.bounds.x, dy = bounds.y - text.bounds.y;
    text.bounds = bounds;
    if (text.shaped) {
        text.shaped->bounds.x += dx;
        text.shaped->bounds.y += dy;
        if (text.shaped->baseline)
            *text.shaped->baseline += dy;
    }
    return text;
}
} // namespace
struct BankMenu::State {
    const IcuData *data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    PublicServerControls controls;
    std::string locale, bank;
    bool reference, cancelled = false, failed = false;
    ScriptCancellation cancellation;
    std::weak_ptr<State> self;
    std::unique_ptr<BehaviorInstance> instance;
    std::unique_ptr<BankPage> page, staged;
    std::shared_ptr<const BankMenuImages> images;
    std::optional<std::string> request, error;
    std::optional<BankMessage> message;
    std::uint32_t now, start;
    enum class Call { None, Start, Activate } call = Call::None;
    State(const IcuData &d, const ContentSet &c, const FontSet &f, ButtonManager &b, MessageBox &m,
          std::string language, const SessionText &owner, std::uint32_t time, bool localized, ScriptCancellation token)
        : data(&d), content(&c), fonts(&f), buttons(&b), controls(d, c.catalogs(), f, language, localized, {&b, &m}),
          locale(std::move(language)), bank(formatSessionText(c, locale, owner)),
          reference(!localized && locale == "en"), cancellation(std::move(token)), now(time), start(time) {}
    ~State() { cancel(); }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    bool registered() const {
        return std::ranges::all_of(controls.registrations(), [&](const auto &b) { return buttons->contains(b); });
    }
    void cancel() {
        cancelled = true;
        request.reset();
        if (instance)
            instance->cancel();
        controls.cancel();
    }
    void guard(Call required) const {
        if (stopped() || failed || call != required)
            throw std::runtime_error("Bank host requires its active exported call");
    }
    CatalogSelection lookup(std::string_view key) const { return content->lookup(behavior, locale, key); }
    RemoteText prepare(const CatalogSelection &value, RemoteTextStyle style, SDL_Rect area) const {
        return prepareRemoteText(*data, *fonts, value, style, area, reference);
    }
    void invoke(std::string_view operation, std::span<const ScriptValue> args = {}) {
        if (stopped() || failed || (operation == "activate" && controls.messages().visible()))
            return;
        if (call != Call::None)
            throw std::logic_error("Bank invocation is already active");
        call = operation == "start" ? Call::Start : Call::Activate;
        struct Invocation {
            State &s;
            explicit Invocation(State &v) : s(v) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() {
                s.call = Call::None;
                s.staged.reset();
                s.message.reset();
            }
        } invocation(*this);
        try {
            if (call != Call::Start && !registered())
                throw std::runtime_error("Bank registrations changed");
            instance->invoke(operation, args, cancellation);
            if (call == Call::Start && (!staged || staged->rows.size() != actions.size()))
                throw std::runtime_error("Bank start must present all five menu actions");
            if (stopped())
                return;
            if (staged)
                page = std::move(staged);
            else if (message)
                controls.show(message->title, message->body, now);
        } catch (const std::exception &why) {
            instance->cancel();
            request.reset();
            if (call == Call::Start)
                throw;
            failed = true;
            error = why.what();
            if (page)
                for (auto &row : page->rows)
                    row.moving = false;
            controls.show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                          content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now);
        }
    }
};
BankMenu::BankMenu(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                   ButtonManager &buttons, MessageBox &messages, const Resources &resources, const SessionText &owner,
                   std::uint32_t now, bool localized, std::shared_ptr<const BankMenuImages> images,
                   ScriptCancellation token) {
    const auto selected = content.behavior(behavior);
    if (!selected.requirements.contains("desktop-bank-menu-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 2)
        throw std::runtime_error("Bank menu requires desktop-bank-menu-v1 and transient start/activate exports");
    for (const auto name : {"start", "activate"}) {
        const auto found = selected.declaration.exports.find(name);
        const auto args =
            name == std::string_view("start") ? std::vector<ScriptKind>{} : std::vector{ScriptKind::String};
        if (found == selected.declaration.exports.end() || found->second.arguments != args ||
            found->second.result != ScriptKind::Nil)
            throw std::runtime_error("Bank menu requires start()/activate(string) -> nil");
    }
    _state = std::make_shared<State>(data, content, fonts, buttons, messages, std::move(locale), owner, now, localized,
                                     std::move(token));
    auto &s = *_state;
    s.self = _state;
    const auto active = [weak = s.self] {
        auto s = weak.lock();
        if (!s || s->stopped() || s->failed || s->call == State::Call::None)
            throw std::runtime_error("Bank owner is inactive");
        return s;
    };
    std::vector<ScriptHostFunction> host{
        {"present",
         {ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [active](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = active();
             s->guard(State::Call::Start);
             if (s->staged)
                 throw std::runtime_error("Bank accepts one initial presentation");
             auto page = std::make_unique<BankPage>();
             page->title = s->prepare(
                 s->content->format(behavior, s->locale, std::get<std::string>(args[0]), {{"bank", s->bank}}),
                 RemoteTextStyle::Title, titleBounds);
             page->subtitle =
                 s->prepare(s->lookup(std::get<std::string>(args[1])), RemoteTextStyle::Subtitle, subtitleBounds);
             s->staged = std::move(page);
             return {};
         }},
        {"option",
         {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer},
         ScriptKind::Nil,
         [active](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = active();
             s->guard(State::Call::Start);
             const auto &action = std::get<std::string>(args[0]);
             const auto duration = std::get<std::int64_t>(args[3]);
             if (!s->staged || std::ranges::find(actions, action) == actions.end() ||
                 s->staged->rows.size() >= actions.size() ||
                 std::ranges::any_of(s->staged->rows, [&](const auto &r) { return r.action == action; }) ||
                 duration < 0 || duration > INT32_MAX)
                 throw std::runtime_error("Bank option requires one unique known action and a bounded duration");
             const auto index = static_cast<int>(s->staged->rows.size());
             const auto ms = std::max(std::uint32_t{1}, static_cast<std::uint32_t>(duration));
             const auto tip = s->lookup(std::get<std::string>(args[2])).message.text;
             s->buttons->validateTooltip(tip);
             s->staged->rows.push_back({action, tip,
                                        s->prepare(s->lookup(std::get<std::string>(args[1])),
                                                   RemoteTextStyle::MenuOption, {140, 125 + index * 30, 300, 32}),
                                        ms, static_cast<float>(450.0 / ms), static_cast<float>(440.0 / ms),
                                        static_cast<float>(10.0 / ms), true});
             return {};
         }},
        {"request",
         {ScriptKind::String},
         ScriptKind::Nil,
         [active](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = active();
             s->guard(State::Call::Activate);
             const auto &action = std::get<std::string>(args[0]);
             if (s->request || s->message || std::ranges::find(actions, action) == actions.end())
                 throw std::runtime_error("Invalid or conflicting bank request");
             s->request = action;
             return {};
         }},
        {"show_message",
         {ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [active](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = active();
             s->guard(State::Call::Activate);
             if (s->request || s->message)
                 throw std::runtime_error("Bank accepts one action effect");
             s->message =
                 BankMessage{s->lookup(std::get<std::string>(args[0])), s->lookup(std::get<std::string>(args[1]))};
             return {};
         }}};
    s.instance = content.activate(behavior, std::move(host), s.cancellation);
    s.invoke("start");
    if (s.stopped() || !s.page)
        throw std::runtime_error("Bank preparation was cancelled");
    if (!images) {
        BankMenuImages loaded;
        const std::array paths{"menuscreenoption.tif", "menuscreenoption_h.tif", "menuscreenoption_c.tif"};
        for (unsigned i = 0; i < paths.size(); ++i) {
            auto image =
                std::make_shared<Image>(decodeTiff(resources.read("graphics/" + std::string(paths[i])), paths[i]));
            image->setAlpha(.85f);
            loaded[i] = std::move(image);
        }
        images = std::make_shared<const BankMenuImages>(std::move(loaded));
    }
    s.images = std::move(images);
    if (s.stopped())
        throw std::runtime_error("Bank preparation was cancelled");
    if (!std::ranges::all_of(*s.images, [](const auto &image) { return bool(image); }))
        throw std::runtime_error("Bank menu requires three prepared images");
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    const auto passive = [&](const char *id, const RemoteText &text) {
        auto b = s.controls.add(id, text.bounds);
        b->caption = text.text;
        for (auto event : {PointerAction::Up, PointerAction::Down, PointerAction::Move})
            b->on(event, {});
    };
    passive("bank_maintitle", s.page->title);
    passive("bank_subtitle", s.page->subtitle);
    for (unsigned i = 0; i < s.page->rows.size(); ++i) {
        const auto &row = s.page->rows[i];
        auto icon = s.controls.add("bank_icon" + std::to_string(i), {-350, 120 + 30 * static_cast<int>(i), 16, 16});
        auto text = s.controls.add("bank_option" + std::to_string(i), {-300, 115 + 30 * static_cast<int>(i), 300, 32});
        text->caption = row.label.text;
        icon->tooltip = text->tooltip = row.tooltip;
        for (const auto &b : {icon, text})
            b->on(PointerAction::Up, [weak = s.self, action = row.action](Button &) {
                if (auto s = weak.lock()) {
                    const std::array<ScriptValue, 1> args{action};
                    s->invoke("activate", args);
                }
            });
    }
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
BankMenu::~BankMenu() = default;
void BankMenu::showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
    _state->controls.show(title, body, now);
}
void BankMenu::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void BankMenu::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (s.stopped() || s.failed || !s.registered())
        return;
    const auto elapsed = now - s.start;
    if (elapsed >= 0x80000000U)
        return;
    for (unsigned i = 0; i < s.page->rows.size(); ++i) {
        auto &row = s.page->rows[i];
        if (!row.moving)
            continue;
        const bool done = elapsed >= row.duration;
        const auto position = [&](int origin, float rate, int target) {
            return done ? target : origin + static_cast<int>(static_cast<double>(elapsed) * rate);
        };
        const auto &controls = s.controls.registrations();
        controls[2 + 2 * i]->bounds = {position(-350, row.iconX, 100), position(120 + 30 * i, row.rateY, 130 + 30 * i),
                                       16, 16};
        controls[3 + 2 * i]->bounds = {position(-300, row.textX, 140), position(115 + 30 * i, row.rateY, 125 + 30 * i),
                                       300, 32};
        row.moving = !done;
    }
}
bool BankMenu::animating() const {
    return !_state->stopped() && !_state->failed &&
           std::ranges::any_of(_state->page->rows, [](const auto &r) { return r.moving; });
}
std::optional<std::string> BankMenu::takeRequest() {
    return _state->stopped() ? std::nullopt : std::exchange(_state->request, {});
}
std::optional<std::string> BankMenu::takeError() { return std::exchange(_state->error, {}); }
const std::vector<std::shared_ptr<Button>> &BankMenu::registrations() const { return _state->controls.registrations(); }
std::shared_ptr<const BankMenuImages> BankMenu::images() const { return _state->images; }
void BankMenu::cancel() { _state->cancel(); }
BankMenuView::BankMenuView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const BankMenu &menu)
    : _renderer(&renderer), _fonts(&fonts), _text(renderer, fonts, theme) {
    for (unsigned i = 0; i < _icons.size(); ++i)
        _icons[i] = std::make_unique<ImageTexture>(renderer, *menu._state->images->at(i));
}
void BankMenuView::draw(const BankMenu &menu) {
    const auto &s = *menu._state;
    if (s.stopped() || !s.registered())
        return;
    if (_fonts != s.fonts)
        throw std::runtime_error("Bank view requires its page's fonts");
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect clip{};
    check(SDL_GetRenderClipRect(_renderer, &clip));
    struct Restore {
        SDL_Renderer *r;
        bool enabled;
        SDL_Rect clip;
        ~Restore() { SDL_SetRenderClipRect(r, enabled ? &clip : nullptr); }
    } restore{_renderer, clipped, clip};
    _text.draw(s.page->title);
    _text.draw(s.page->subtitle);
    const auto &controls = s.controls.registrations();
    for (unsigned i = 0; i < s.page->rows.size(); ++i) {
        const auto icon = controls[2 + i * 2], text = controls[3 + i * 2];
        if (icon->bounds.x >= 0 && icon->bounds.y >= 0) {
            check(SDL_SetRenderClipRect(_renderer, &icon->bounds));
            _icons[static_cast<unsigned>(s.buttons->state(icon))]->draw(icon->bounds.x, icon->bounds.y,
                                                                        ImageDrawMode::Opaque);
        }
        if (text->bounds.x >= 0 && text->bounds.y >= 0)
            _text.draw(translated(s.page->rows[i].label, text->bounds));
    }
}
} // namespace HackerElite
