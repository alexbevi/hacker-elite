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

#include "ui/bank_account.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.bank-account";
constexpr std::array<std::string_view, 4> fields{"owner", "number", "balance", "loan"};
constexpr std::array<std::string_view, 4> valueIds{"accountscreen_accountname", "accountscreen_accountnumber",
                                                   "accountscreen_balance", "accountscreen_loan"};
constexpr SDL_Rect titleBounds{80, 60, 350, 25}, subtitleBounds{80, 80, 350, 20}, rateBounds{300, 225, 80, 15},
    closeBounds{150, 300, 100, 15};
SDL_Rect valueBounds(unsigned index) { return {190, 150 + static_cast<int>(index) * 25, index ? 100 : 200, 15}; }
SDL_Rect labelBounds(unsigned index) { return {70, 150 + static_cast<int>(index) * 25, 100, 15}; }
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct Page {
    RemoteText title, subtitle, close, rate;
    std::array<RemoteText, 4> labels, values;
    std::array<std::string, 4> tooltips;
    std::array<bool, 4> declared{};
    std::string closeTooltip;
};
struct AccountMessage {
    CatalogSelection title, body;
};
} // namespace
struct BankAccountPage::State {
    const IcuData *data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    GameSession *session;
    PublicServerControls controls;
    std::string locale, agent, bank;
    std::uint32_t number, now;
    std::uint64_t revision;
    bool reference, cancelled = false, failed = false, request = false;
    ScriptCancellation cancellation;
    std::weak_ptr<State> self;
    std::unique_ptr<BehaviorInstance> instance;
    std::unique_ptr<Page> page, staged;
    std::optional<AccountMessage> message;
    std::optional<std::string> error;
    SessionAccount snapshot;
    enum class Call { None, Start, Advance, Activate } call = Call::None;
    enum class Effect { None, Page, Request, Message } effect = Effect::None;
    State(const IcuData &d, const ContentSet &c, const FontSet &f, ButtonManager &b, MessageBox &m, GameSession &s,
          std::string language, std::uint32_t time, bool localized, ScriptCancellation token)
        : data(&d), content(&c), fonts(&f), buttons(&b), session(&s), controls(d, c.catalogs(), f, language, localized, {&b, &m}),
          locale(std::move(language)), agent(s.state()->profile.registration.name), bank(s.state()->account.bank),
          number(s.state()->account.number), now(time), revision(s.revision()), reference(!localized && locale == "en"),
          cancellation(std::move(token)) {}
    ~State() { cancel(); }
    const SessionState *live() const {
        const auto *model = session->state();
        return !cancelled && !(cancellation && cancellation->load()) && session->revision() == revision && model &&
                       model->bootComplete && model->profile.registration.name == agent &&
                       model->account.bank == bank && model->account.number == number
                   ? model
                   : nullptr;
    }
    void cancel() {
        cancelled = true;
        request = false;
        if (instance)
            instance->cancel();
        controls.cancel();
    }
    void guard(Call required) const {
        if (!live() || failed || call != required || effect != Effect::None)
            throw std::runtime_error("Account host requires its active call and one effect");
    }
    CatalogSelection lookup(std::string_view key) const { return content->lookup(behavior, locale, key); }
    RemoteText prepare(const CatalogSelection &value, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(*data, *fonts, value, style, bounds, reference);
    }
    RemoteText value(const CatalogSelection &text, SDL_Rect bounds) const {
        auto result = prepare(text, RemoteTextStyle::Text, {bounds.x + 10, bounds.y, bounds.w - 10, bounds.h});
        if (result.shaped)
            result.shaped->baseline = bounds.y + std::max(10, result.shaped->above);
        return result;
    }
    void invoke(std::string_view operation, std::span<const ScriptValue> args = {}) {
        const auto *model = live();
        if (!model || failed || (operation == "activate" && controls.messages().visible()))
            return;
        if (call != Call::None)
            throw std::logic_error("Account invocation is already active");
        call = operation == "start" ? Call::Start : operation == "advance" ? Call::Advance : Call::Activate;
        struct Invocation {
            State &s;
            explicit Invocation(State &v) : s(v) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() {
                s.call = Call::None;
                s.effect = Effect::None;
                s.staged.reset();
                s.message.reset();
            }
        } invocation(*this);
        try {
            if (call != Call::Start && !controls.registrations().empty() &&
                !std::ranges::all_of(controls.registrations(), [&](const auto &b) { return buttons->contains(b); }))
                throw std::runtime_error("Account registrations changed");
            snapshot = model->account;
            instance->invoke(operation, args, cancellation);
            if (call == Call::Start && (!staged || !std::ranges::all_of(staged->declared, [](bool v) { return v; })))
                throw std::runtime_error("Account start must present all four fields");
            if (!live())
                return;
            if (staged) {
                std::array<std::string, 5> captions;
                for (unsigned i = 0; i < 4; ++i)
                    captions[i] = staged->values[i].text;
                captions[4] = staged->rate.text;
                page = std::move(staged);
                if (call != Call::Start && !controls.registrations().empty()) {
                    for (unsigned i = 0; i < 4; ++i)
                        buttons->get(valueIds[i])->caption.swap(captions[i]);
                    buttons->get("accountscreen_loanrate")->caption.swap(captions[4]);
                }
            } else if (message) {
                if (controls.registrations().empty())
                    throw std::runtime_error("Account preparation cannot show a dialog");
                controls.show(message->title, message->body, now);
            }
        } catch (const std::exception &why) {
            instance->cancel();
            request = false;
            if (call == Call::Start || controls.registrations().empty())
                throw;
            failed = true;
            error = why.what();
            controls.show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                          content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now);
        }
    }
};
BankAccountPage::BankAccountPage(const IcuData &data, const ContentSet &content, std::string locale,
                                 const FontSet &fonts, ButtonManager &buttons, MessageBox &messages,
                                 GameSession &session, std::uint32_t now, bool localized,
                                 ScriptCancellation cancellation) {
    if (!session.state() || !session.state()->bootComplete || !session.state()->findHost(session.state()->account.bank))
        throw std::runtime_error("Account page requires a current booted account");
    const auto selected = content.behavior(behavior);
    if (!selected.requirements.contains("desktop-bank-account-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 3)
        throw std::runtime_error("Account page requires desktop-bank-account-v1 and transient exports");
    for (const auto name : {"start", "advance", "activate"}) {
        const auto found = selected.declaration.exports.find(name);
        const auto args =
            name == std::string_view("start")
                ? std::vector<ScriptKind>{}
                : std::vector{name == std::string_view("advance") ? ScriptKind::Integer : ScriptKind::String};
        if (found == selected.declaration.exports.end() || found->second.arguments != args ||
            found->second.result != ScriptKind::Nil)
            throw std::runtime_error("Account page requires start()/advance(integer)/activate(string) -> nil");
    }
    _state = std::make_shared<State>(data, content, fonts, buttons, messages, session, std::move(locale), now,
                                     localized, std::move(cancellation));
    auto &s = *_state;
    s.self = _state;
    const auto owner = [weak = s.self] {
        auto s = weak.lock();
        if (!s || !s->live())
            throw std::runtime_error("Account owner is inactive");
        return s;
    };
    std::vector<ScriptHostFunction> hosts{
        {"present", std::vector<ScriptKind>(7, ScriptKind::String), ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             auto page = std::make_unique<Page>();
             const auto key = [&](unsigned i) { return std::get<std::string>(args[i]); };
             const auto &model = *s->session->state();
             page->title =
                 s->prepare(s->content->format(
                                behavior, s->locale, key(0),
                                {{"bank", formatSessionText(*s->content, s->locale, model.findHost(s->bank)->owner)}}),
                            RemoteTextStyle::Title, titleBounds);
             page->subtitle = s->prepare(s->lookup(key(1)), RemoteTextStyle::Subtitle, subtitleBounds);
             page->values[0] =
                 s->value(s->content->format(behavior, s->locale, key(2), {{"owner", s->agent}}), valueBounds(0));
             page->values[1] =
                 s->value(s->content->format(behavior, s->locale, key(3), {{"number", std::int64_t(s->number)}}),
                          valueBounds(1));
             for (unsigned i = 2; i < 4; ++i)
                 page->values[i] = s->value(s->lookup(key(6)), valueBounds(i));
             auto blank = s->lookup(key(6));
             blank.message.text.clear();
             page->rate = s->value(blank, rateBounds);
             page->close = s->prepare(s->lookup(key(4)), RemoteTextStyle::Button, closeBounds);
             page->closeTooltip = s->lookup(key(5)).message.text;
             s->buttons->validateTooltip(page->closeTooltip);
             s->staged = std::move(page);
             s->effect = State::Effect::Page;
             return {};
         }},
        {"field", std::vector<ScriptKind>(3, ScriptKind::String), ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             if (s->call != State::Call::Start || s->effect != State::Effect::Page || !s->staged)
                 throw std::runtime_error("Account field requires staged start presentation");
             const auto &field = std::get<std::string>(args[0]);
             const auto found = std::ranges::find(fields, field);
             if (found == fields.end())
                 throw std::runtime_error("Unknown account field");
             const auto i = static_cast<unsigned>(found - fields.begin());
             if (s->staged->declared[i])
                 throw std::runtime_error("Duplicate account field");
             s->staged->labels[i] =
                 s->prepare(s->lookup(std::get<std::string>(args[1])), RemoteTextStyle::Button, labelBounds(i));
             s->staged->tooltips[i] = s->lookup(std::get<std::string>(args[2])).message.text;
             s->buttons->validateTooltip(s->staged->tooltips[i]);
             s->staged->declared[i] = true;
             return {};
         }},
        {"balance",
         {},
         ScriptKind::Integer,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             if (s->call != State::Call::Advance || s->failed)
                 throw std::runtime_error("Account balance requires advance");
             return std::int64_t(s->snapshot.balance);
         }},
        {"loan",
         {},
         ScriptKind::Integer,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             if (s->call != State::Call::Advance || s->failed)
                 throw std::runtime_error("Account loan requires advance");
             return std::int64_t(s->snapshot.loan);
         }},
        {"update",
         {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Advance);
             if (!s->page)
                 throw std::runtime_error("Account update requires presentation");
             auto page = std::make_unique<Page>(*s->page);
             const auto format = [&](unsigned i, MessageArguments a) {
                 return s->content->format(behavior, s->locale, std::get<std::string>(args[i]), a);
             };
             page->values[2] = s->value(format(0, {{"balance", std::int64_t(s->snapshot.balance)}}), valueBounds(2));
             page->values[3] = s->value(format(1, {{"loan", std::int64_t(s->snapshot.loan)}}), valueBounds(3));
             page->rate = s->value(format(2, {{"rate", std::get<std::int64_t>(args[3])}}), rateBounds);
             s->staged = std::move(page);
             s->effect = State::Effect::Page;
             return {};
         }},
        {"request",
         {ScriptKind::String},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Activate);
             if (std::get<std::string>(args[0]) != "menu")
                 throw std::runtime_error("Unknown account destination");
             s->request = true;
             s->effect = State::Effect::Request;
             return {};
         }},
        {"show_message",
         {ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             if (s->call != State::Call::Advance && s->call != State::Call::Activate)
                 throw std::runtime_error("Account message requires runtime call");
             s->guard(s->call);
             s->message =
                 AccountMessage{s->lookup(std::get<std::string>(args[0])), s->lookup(std::get<std::string>(args[1]))};
             s->effect = State::Effect::Message;
             return {};
         }}};
    s.instance = content.activate(behavior, std::move(hosts), s.cancellation);
    s.invoke("start");
    if (!s.live() || !s.page)
        throw std::runtime_error("Account preparation was cancelled");
    const std::array<ScriptValue, 1> time{std::int64_t(now)};
    s.invoke("advance", time);
    if (!s.live())
        throw std::runtime_error("Account preparation was cancelled");
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    const auto add = [&](std::string id, const RemoteText &text, bool passive) {
        auto control = s.controls.add(std::move(id), text.bounds);
        control->caption = text.text;
        if (passive)
            for (const auto a : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
                control->on(a, {});
        return control;
    };
    add("accountscreen_maintitle", s.page->title, true);
    add("accountscreen_subtitle", s.page->subtitle, true);
    for (unsigned i = 0; i < 4; ++i) {
        auto label = add(std::string(valueIds[i]) + "_title", s.page->labels[i], false);
        label->tooltip = s.page->tooltips[i];
        auto control = add(std::string(valueIds[i]), s.page->values[i], true);
        control->bounds = valueBounds(i);
    }
    auto rate = add("accountscreen_loanrate", s.page->rate, true);
    rate->bounds = rateBounds;
    auto close = add("accountscreen_close", s.page->close, false);
    close->tooltip = s.page->closeTooltip;
    close->on(PointerAction::Up, [weak = s.self](Button &) {
        if (auto s = weak.lock()) {
            const std::array<ScriptValue, 1> args{std::string("close")};
            s->invoke("activate", args);
        }
    });
    replacement.commit();
}
BankAccountPage::~BankAccountPage() { cancel(); }
void BankAccountPage::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void BankAccountPage::update(std::uint32_t now) {
    _state->now = now;
    const std::array<ScriptValue, 1> args{std::int64_t(now)};
    _state->invoke("advance", args);
}
void BankAccountPage::escape() {
    const std::array<ScriptValue, 1> args{std::string("close")};
    _state->invoke("activate", args);
}
bool BankAccountPage::takeMenuRequest() { return _state->live() ? std::exchange(_state->request, false) : false; }
std::optional<std::string> BankAccountPage::takeError() { return std::exchange(_state->error, {}); }
const std::vector<std::shared_ptr<Button>> &BankAccountPage::registrations() const {
    return _state->controls.registrations();
}
void BankAccountPage::cancel() {
    if (_state)
        _state->cancel();
}
void BankAccountPage::showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
    _state->controls.show(title, body, now);
}
BankAccountView::BankAccountView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme)
    : _renderer(&renderer), _text(renderer, fonts, theme), _backgrounds(renderer, theme),
      _legacy(renderer, fonts.cascade(FontRole::Small)), _foreground(theme.color("DefaultText").rgb()) {}
void BankAccountView::draw(const BankAccountPage &account) {
    const auto &s = *account._state;
    if (!s.page || !s.live())
        return;
    _text.draw(s.page->title);
    _text.draw(s.page->subtitle);
    for (unsigned i = 0; i < 4; ++i) {
        const auto &label = s.page->labels[i];
        check(SDL_SetRenderClipRect(_renderer, &label.bounds));
        _backgrounds.button(label.bounds, s.buttons->state(s.buttons->get(std::string(valueIds[i]) + "_title")));
        _text.draw(label);
    }
    const auto value = [&](const RemoteText &text) {
        if (text.legacy) {
            check(SDL_SetRenderClipRect(_renderer, &text.bounds));
            _legacy.drawLegacy(text.text, text.bounds.x, text.bounds.y + 10, _foreground);
        } else
            _text.draw(text);
    };
    for (const auto &text : s.page->values)
        value(text);
    value(s.page->rate);
    check(SDL_SetRenderClipRect(_renderer, &closeBounds));
    _backgrounds.button(closeBounds, s.buttons->state(s.buttons->get("accountscreen_close")));
    _text.draw(s.page->close);
}
} // namespace HackerElite
