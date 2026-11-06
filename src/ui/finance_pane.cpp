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

#include "ui/finance_pane.h"
#include "ui/legacy_text.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.finance";
// Native panel geometry at the application's 1024x768 logical resolution.
constexpr SDL_Rect panel{725, 187, 296, 480}, title{728, 190, 289, 15}, total{728, 237, 289, 15},
    headings{728, 267, 289, 15}, account{728, 287, 289, 15};
constexpr std::array ids{"localint_background", "finance_title", "finance_balance", "finance_acctitle",
                         "finance_account 0"};
constexpr std::array<int, 4> offsets{0, 55, 150, 220};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct Text {
    std::string text;
    SDL_Rect bounds{};
    bool legacy = false, centered = false, column = false;
    std::vector<std::string> lines;
    std::optional<TextBox> shaped;
};
struct Page {
    Text title, total;
    std::array<Text, 3> headings;
    std::array<Text, 4> row;
    std::string closeTooltip, accountTooltip, rowCaption;
};
struct FinanceMessage {
    CatalogSelection title, body;
};
Image selectedBackground() {
    auto image = makeButtonBackground(account.w, account.h, {.4f, .4f, .4f}, {.6f, .6f, .6f});
    // The source renderer quantizes the native 0.85 overlay to this RGBA8 alpha.
    for (std::size_t i = 3; i < image.rgba.size(); i += 4)
        image.rgba[i] = 217;
    return image;
}
} // namespace
struct FinancePane::State {
    const IcuData *data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    std::string locale, agent;
    std::uint64_t revision;
    bool reference;
    ScriptCancellation cancellation;
    std::weak_ptr<State> self;
    std::array<std::shared_ptr<Button>, 5> controls;
    std::weak_ptr<Button> dialog;
    std::unique_ptr<BehaviorInstance> instance;
    std::unique_ptr<Page> page, staged;
    std::optional<FinanceAction> request;
    std::optional<FinanceMessage> message;
    std::optional<std::string> error;
    SessionAccount snapshot;
    std::uint32_t now = 0;
    enum class Call { None, Start, Advance, Activate } call = Call::None;
    enum class Effect { None, Page, Request, Message } effect = Effect::None;
    bool cancelled = false, failed = false;
    State(const IcuData &d, const ContentSet &c, const FontSet &f, ButtonManager &b, MessageBox &m, GameSession &s,
          std::string language, bool localized, ScriptCancellation token)
        : data(&d), content(&c), fonts(&f), buttons(&b), messages(&m), session(&s), locale(std::move(language)),
          agent(s.state()->profile.registration.name), revision(s.revision()), reference(!localized && locale == "en"),
          cancellation(std::move(token)) {}
    ~State() { cancel(); }
    SessionState *live() const {
        const auto model = session->state();
        return !cancelled && !(cancellation && cancellation->load()) && model && model->bootComplete &&
                       session->revision() == revision && model->profile.registration.name == agent
                   ? model
                   : nullptr;
    }
    bool registered() const {
        return std::ranges::all_of(controls, [&](const auto &b) { return buttons->contains(b); });
    }
    void cancel() {
        cancelled = true;
        request.reset();
        if (instance)
            instance->cancel();
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
        for (const auto &control : controls)
            buttons->remove(control);
    }
    void guard(Call required) const {
        if (!live() || failed || call != required || effect != Effect::None)
            throw std::runtime_error("Finance host requires its active exported call and one effect");
    }
    Text prepare(CatalogSelection value, SDL_Rect bounds, bool centered = false, bool column = false) const {
        const bool legacy = reference && value.provider == "org.hackerelite.base" && value.message.locale == "en" &&
                            std::ranges::all_of(value.message.text, [](unsigned char c) { return c < 128; });
        Text result{value.message.text, bounds, legacy, centered, column, {}, {}};
        if (legacy) {
            result.lines = centered ? std::vector<std::string>{result.text}
                                    : wrapLegacyText(result.text, column ? 256 : bounds.w, fonts->get(FontRole::Small));
            for (const auto &line : result.lines)
                fonts->get(FontRole::Small).layoutLegacy(line);
        } else {
            auto region = column ? SDL_Rect{bounds.x, bounds.y, 1024 - bounds.x, 768 - bounds.y} : bounds;
            if (!centered && !column) {
                region.x += 10;
                region.w -= 10;
            }
            result.shaped = prepareTextBox(*data, result.text, value.message.locale, "finance.text", *fonts, region,
                                           FontRole::Small, centered ? TextAlignment::Center : TextAlignment::Start);
            if (!textFits(*result.shaped))
                throw std::runtime_error("Finance text does not fit its region");
            if (!centered)
                result.shaped->baseline = bounds.y + std::max(10, result.shaped->above);
        }
        return result;
    }
    Text column(const CatalogSelection &value, unsigned index, int y) const {
        return prepare(value, {account.x + 10 + offsets[index], y, 256, 15}, false, true);
    }
    void show(const CatalogSelection &title, const CatalogSelection &body) {
        if (messages->show(title, body, now))
            dialog = buttons->get("msgbox_title");
    }
    void invoke(std::string_view operation, std::span<const ScriptValue> args = {}) {
        if (!live() || failed || (operation == "activate" && messages->visible()))
            return;
        if (call != Call::None)
            throw std::logic_error("Finance invocation is already active");
        call = operation == "start" ? Call::Start : operation == "advance" ? Call::Advance : Call::Activate;
        struct Invocation {
            State &owner;
            explicit Invocation(State &s) : owner(s) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() {
                owner.call = Call::None;
                owner.effect = Effect::None;
                owner.staged.reset();
                owner.message.reset();
            }
        } invocation(*this);
        try {
            if (call != Call::Start && !registered())
                throw std::runtime_error("Finance registrations changed");
            snapshot = live()->account;
            instance->invoke(operation, args, cancellation);
            if (call == Call::Start && (effect != Effect::Page || !staged))
                throw std::runtime_error("Finance start must present a pane");
            if (!live())
                return;
            if (staged) {
                auto totalCaption = staged->total.text, rowCaption = staged->rowCaption;
                page = std::move(staged);
                if (call != Call::Start) {
                    controls[2]->caption.swap(totalCaption);
                    controls[4]->caption.swap(rowCaption);
                }
            } else if (message)
                show(message->title, message->body);
        } catch (const std::exception &why) {
            instance->cancel();
            request.reset();
            if (call == Call::Start)
                throw;
            failed = true;
            error = why.what();
            show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                 content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"));
        }
    }
};
FinancePane::FinancePane(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                         ButtonManager &buttons, MessageBox &messages, GameSession &session, bool localized,
                         ScriptCancellation cancellation) {
    if (!session.state() || !session.state()->bootComplete)
        throw std::runtime_error("Finance requires a live booted session");
    const auto selected = content.behavior(behavior);
    if (!selected.requirements.contains("desktop-finance-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 3)
        throw std::runtime_error("Finance requires desktop-finance-v1 and transient start/advance/activate exports");
    for (const auto name : {"start", "advance", "activate"}) {
        const auto found = selected.declaration.exports.find(name);
        const auto args =
            name == std::string_view("start")
                ? std::vector<ScriptKind>{}
                : std::vector{name == std::string_view("advance") ? ScriptKind::Integer : ScriptKind::String};
        if (found == selected.declaration.exports.end() || found->second.arguments != args ||
            found->second.result != ScriptKind::Nil)
            throw std::runtime_error("Finance requires start()/advance(integer)/activate(string) -> nil");
    }
    _state = std::make_shared<State>(data, content, fonts, buttons, messages, session, std::move(locale), localized,
                                     std::move(cancellation));
    auto &s = *_state;
    s.self = _state;
    const auto owner = [weak = s.self] {
        auto s = weak.lock();
        if (!s || !s->live())
            throw std::runtime_error("Finance owner is inactive");
        return s;
    };
    std::vector<ScriptHostFunction> hosts{
        {"present", std::vector<ScriptKind>(7, ScriptKind::String), ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Start);
             auto page = std::make_unique<Page>();
             const auto lookup = [&](unsigned i) {
                 return s->content->lookup(behavior, s->locale, std::get<std::string>(args[i]));
             };
             page->title = s->prepare(lookup(0), title, true);
             page->closeTooltip = lookup(1).message.text;
             page->accountTooltip = lookup(6).message.text;
             s->buttons->validateTooltip(page->closeTooltip);
             s->buttons->validateTooltip(page->accountTooltip);
             for (unsigned i = 0; i < 3; ++i)
                 page->headings[i] = s->column(lookup(i + 2), i, headings.y);
             const auto loading = lookup(5);
             page->rowCaption = loading.message.text;
             auto text = s->column(loading, 0, account.y);
             if (text.legacy) {
                 // Native split drawing places up to four ASCII words in separate columns.
                 std::size_t start = 0;
                 for (unsigned i = 0; i < 4; ++i) {
                     start = loading.message.text.find_first_not_of(' ', start);
                     if (start == std::string::npos)
                         break;
                     const auto end = loading.message.text.find(' ', start);
                     auto word = loading;
                     word.message.text =
                         loading.message.text.substr(start, end == std::string::npos ? end : end - start);
                     page->row[i] = s->column(word, i, account.y);
                     if (end == std::string::npos)
                         break;
                     start = end;
                 }
             } else
                 page->row[0] = std::move(text);
             s->staged = std::move(page);
             s->effect = State::Effect::Page;
             return {};
         }},
        {"balance",
         {},
         ScriptKind::Integer,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             if (s->failed || s->call != State::Call::Advance)
                 throw std::runtime_error("Finance balance requires advance");
             return std::int64_t(s->snapshot.balance);
         }},
        {"update",
         {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String,
          ScriptKind::Integer},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             s->guard(State::Call::Advance);
             if (!s->page)
                 throw std::runtime_error("Finance update requires presentation");
             auto page = std::make_unique<Page>(*s->page);
             const auto format = [&](unsigned i, MessageArguments arguments) {
                 return s->content->format(behavior, s->locale, std::get<std::string>(args[i]), arguments);
             };
             const auto balance = std::int64_t(s->snapshot.balance);
             page->total = s->prepare(format(0, {{"balance", balance}}), total);
             page->row[0] = s->column(format(1, {{"number", std::int64_t(s->snapshot.number)}}), 0, account.y);
             page->row[1] = s->column(format(2, {{"bank", s->snapshot.bank}}), 1, account.y);
             page->row[2] = s->column(format(3, {{"balance", balance}}), 2, account.y);
             page->row[3] = std::get<std::string>(args[4]).empty()
                                ? Text{}
                                : s->column(format(4, {{"change", std::get<std::int64_t>(args[5])}}), 3, account.y);
             page->rowCaption = page->row[0].text + "    " + page->row[1].text + "    " + page->row[2].text;
             if (!page->row[3].text.empty())
                 page->rowCaption += "     " + page->row[3].text;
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
             const auto &action = std::get<std::string>(args[0]);
             if (action != "close" && action != "account")
                 throw std::runtime_error("Unknown finance action");
             s->request = action == "close" ? FinanceAction::Close : FinanceAction::Account;
             s->effect = State::Effect::Request;
             return {};
         }},
        {"show_message",
         {ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             if (s->call == State::Call::None || s->call == State::Call::Start || s->effect != State::Effect::None)
                 throw std::runtime_error("Finance message requires an active runtime call");
             s->message = FinanceMessage{s->content->lookup(behavior, s->locale, std::get<std::string>(args[0])),
                                         s->content->lookup(behavior, s->locale, std::get<std::string>(args[1]))};
             s->effect = State::Effect::Message;
             return {};
         }}};
    s.instance = content.activate(behavior, std::move(hosts), s.cancellation);
    s.invoke("start");
    if (!s.live() || !s.page)
        throw std::runtime_error("Finance preparation was cancelled");
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    for (const auto id : ids)
        if (buttons.get(id))
            throw std::runtime_error("Finance control is already owned");
    constexpr std::array bounds{panel, title, total, headings, account};
    for (unsigned i = 0; i < ids.size(); ++i) {
        auto control = buttons.add(ids[i], bounds[i]);
        s.controls[i] = control;
        if (i != 1 && i != 4)
            for (const auto action : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
                control->on(action, {});
    }
    s.controls[1]->caption = s.page->title.text;
    s.controls[1]->tooltip = s.page->closeTooltip;
    s.controls[3]->caption =
        s.page->headings[0].text + "     " + s.page->headings[1].text + "            " + s.page->headings[2].text;
    s.controls[4]->caption = s.page->rowCaption;
    s.controls[4]->tooltip = s.page->accountTooltip;
    for (const auto index : {1u, 4u})
        s.controls[index]->on(PointerAction::Up, [weak = s.self, index](Button &) {
            if (auto s = weak.lock()) {
                const std::array<ScriptValue, 1> args{std::string(index == 1 ? "close" : "account")};
                s->invoke("activate", args);
            }
        });
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
FinancePane::~FinancePane() = default;
void FinancePane::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void FinancePane::update(std::uint32_t now) {
    _state->now = now;
    const std::array<ScriptValue, 1> args{std::int64_t(now)};
    _state->invoke("advance", args);
}
std::optional<FinanceAction> FinancePane::takeRequest() {
    return _state->live() ? std::exchange(_state->request, {}) : std::nullopt;
}
std::optional<std::string> FinancePane::takeError() { return std::exchange(_state->error, {}); }
void FinancePane::cancel() { _state->cancel(); }
std::vector<std::shared_ptr<Button>> FinancePane::registrations() const {
    return {_state->controls.begin(), _state->controls.end()};
}
FinancePaneView::FinancePaneView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme)
    : _renderer(&renderer), _fonts(&fonts), _backgrounds(renderer, theme),
      _legacy(renderer, fonts.get(FontRole::Small)), _shaped(renderer, fonts.cascade(FontRole::Small)),
      _selected(renderer, selectedBackground()), _text(theme.color("DefaultText").rgb()),
      _border(theme.color("PanelBorder").rgb()), _title(theme.color("TitleText").rgb()) {}
void FinancePaneView::draw(const FinancePane &pane) {
    const auto &s = *pane._state;
    if (!s.live() || !s.page || !s.registered())
        return;
    if (s.fonts != _fonts)
        throw std::invalid_argument("Finance view requires its pane's fonts");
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
    const auto draw = [&](const Text &part) {
        if (part.text.empty())
            return;
        check(SDL_SetRenderClipRect(_renderer, part.column ? nullptr : &part.bounds));
        if (part.legacy) {
            int y = part.bounds.y + (part.centered ? part.bounds.h / 2 + 2 : 10);
            for (const auto &line : part.lines) {
                const int x =
                    part.centered
                        ? part.bounds.x + (part.bounds.w - _fonts->get(FontRole::Small).layoutLegacy(line).width) / 2
                        : part.bounds.x + (part.column ? 0 : 10);
                _legacy.drawLegacy(line, x, y, _text);
                y += 15;
            }
        } else if (part.shaped) {
            const auto &box = *part.shaped;
            int y = box.baseline.value_or(
                box.bounds.y +
                (box.bounds.h - box.above - box.below - static_cast<int>(box.lines.size() - 1) * box.lineHeight) / 2 +
                box.above);
            check(SDL_SetRenderClipRect(_renderer, &box.bounds));
            for (const auto &line : box.lines) {
                int x = box.bounds.x - line.left;
                if (box.alignment == TextAlignment::Center)
                    x += (box.bounds.w - line.right + line.left) / 2;
                else if (line.rightToLeft)
                    x = box.bounds.x + box.bounds.w - line.right;
                _shaped.drawShaped(line.shaped.runs, x, y, _text);
                y += box.lineHeight;
            }
        }
    };
    draw(s.page->title);
    draw(s.page->total);
    for (const auto &part : s.page->headings)
        draw(part);
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    check(SDL_SetRenderDrawColor(_renderer, _title.r, _title.g, _title.b, 255));
    check(SDL_RenderLine(_renderer, float(headings.x), float(headings.y + headings.h),
                         float(headings.x + headings.w - 1), float(headings.y + headings.h)));
    _selected.draw(account.x, account.y, ImageDrawMode::Blend);
    for (const auto &part : s.page->row)
        draw(part);
    if (s.buttons->state(s.controls[4]) != ButtonState::Normal) {
        check(SDL_SetRenderClipRect(_renderer, nullptr));
        check(SDL_SetRenderDrawColor(_renderer, 255, 255, 255, 255));
        const SDL_FRect row{float(account.x), float(account.y), float(account.w), float(account.h)};
        check(SDL_RenderRect(_renderer, &row));
    }
}
} // namespace HackerElite
