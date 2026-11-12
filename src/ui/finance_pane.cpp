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
#include <bit>
#include <utility>

namespace HackerElite {
namespace {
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
    std::array<std::shared_ptr<Button>, 5> controls;
    std::weak_ptr<Button> dialog;
    std::unique_ptr<Page> page;
    std::optional<FinanceAction> request;
    std::optional<std::string> error;
    std::optional<std::int32_t> previous;
    std::optional<std::uint32_t> lastPoll;
    std::uint32_t now = 0;
    enum class Call { None, Start, Advance, Activate } call = Call::None;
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
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
        for (const auto &control : controls)
            buttons->remove(control);
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = "org.hackerelite.base:desktop.finance." + std::string(key);
        return arguments.empty() ? content->catalogs().lookup(locale, id)
                                 : content->catalogs().format(locale, id, arguments);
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
    bool publish(std::unique_ptr<Page> next) {
        auto totalCaption = next->total.text, rowCaption = next->rowCaption;
        if (!live())
            return false;
        page = std::move(next);
        if (call != Call::Start) {
            controls[2]->caption.swap(totalCaption);
            controls[4]->caption.swap(rowCaption);
        }
        return true;
    }
    void present() {
        auto next = std::make_unique<Page>();
        next->title = prepare(catalog("title"), title, true);
        next->closeTooltip = catalog("close.tooltip").message.text;
        next->accountTooltip = catalog("account.tooltip").message.text;
        buttons->validateTooltip(next->closeTooltip);
        buttons->validateTooltip(next->accountTooltip);
        constexpr std::array headingKeys{"heading.number", "heading.bank", "heading.balance"};
        for (unsigned i = 0; i < headingKeys.size(); ++i)
            next->headings[i] = column(catalog(headingKeys[i]), i, headings.y);
        const auto loading = catalog("loading");
        next->rowCaption = loading.message.text;
        auto text = column(loading, 0, account.y);
        if (text.legacy) {
            // Native split drawing places up to four ASCII words in separate columns.
            std::size_t start = 0;
            for (unsigned i = 0; i < 4; ++i) {
                start = loading.message.text.find_first_not_of(' ', start);
                if (start == std::string::npos)
                    break;
                const auto end = loading.message.text.find(' ', start);
                auto word = loading;
                word.message.text = loading.message.text.substr(start, end == std::string::npos ? end : end - start);
                next->row[i] = column(word, i, account.y);
                if (end == std::string::npos)
                    break;
                start = end;
            }
        } else
            next->row[0] = std::move(text);
        publish(std::move(next));
    }
    std::unique_ptr<Page> accountPage(const SessionAccount &snapshot) const {
        const auto balance = std::int64_t(snapshot.balance);
        auto next = std::make_unique<Page>(*page);
        next->total = prepare(catalog("total", {{"balance", balance}}), total);
        next->row[0] = column(catalog("account.number", {{"number", std::int64_t(snapshot.number)}}), 0, account.y);
        next->row[1] = column(catalog("account.bank", {{"bank", snapshot.bank}}), 1, account.y);
        next->row[2] = column(catalog("account.balance", {{"balance", balance}}), 2, account.y);
        next->row[3] = {};
        if (previous && *previous != -1 && *previous != snapshot.balance) {
            // Compare signed values, but retain the native 32-bit subtraction without signed overflow.
            const auto bits = std::uint32_t(snapshot.balance) - std::uint32_t(*previous);
            const auto change = std::int64_t(std::bit_cast<std::int32_t>(bits));
            next->row[3] = column(catalog(snapshot.balance > *previous ? "delta.positive" : "delta.negative",
                                          {{"change", change}}), 3, account.y);
        }
        next->rowCaption = next->row[0].text + "    " + next->row[1].text + "    " + next->row[2].text;
        if (!next->row[3].text.empty())
            next->rowCaption += "     " + next->row[3].text;
        return next;
    }
    void poll() {
        const auto seconds = now / 1000;
        if (lastPoll && std::uint32_t(seconds - *lastPoll) <= 5) return;
        const auto model = live();
        if (!model) return;
        const auto snapshot = model->account;
        if (publish(accountPage(snapshot))) {
            previous = snapshot.balance;
            lastPoll = seconds;
        }
    }

    template <typename Prepare> void invoke(Call operation, Prepare prepare) {
        if (!live() || failed || (operation == Call::Activate && messages->visible()))
            return;
        if (call != Call::None)
            throw std::logic_error("Finance invocation is already active");
        call = operation;
        struct Invocation {
            State &owner;
            explicit Invocation(State &s) : owner(s) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() { owner.call = Call::None; }
        } invocation(*this);
        try {
            if (call != Call::Start && !registered())
                throw std::runtime_error("Finance registrations changed");
            prepare();
        } catch (const std::exception &why) {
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
    _state = std::make_shared<State>(data, content, fonts, buttons, messages, session, std::move(locale), localized,
                                     std::move(cancellation));
    auto &s = *_state;
    s.invoke(State::Call::Start, [&] { s.present(); });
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
        s.controls[index]->on(PointerAction::Up, [weak = std::weak_ptr<State>(_state), index](Button &) {
            if (auto s = weak.lock()) {
                s->invoke(State::Call::Activate, [&] {
                    if (s->live())
                        s->request = index == 1 ? FinanceAction::Close : FinanceAction::Account;
                });
            }
        });
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
FinancePane::~FinancePane() = default;
void FinancePane::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void FinancePane::update(std::uint32_t now) {
    _state->now = now;
    _state->invoke(State::Call::Advance, [&] { _state->poll(); });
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
void FinancePaneView::preflight(const FinancePane &pane, const SessionState &model) {
    auto &state = *pane._state;
    if (!state.live() || state.failed || !state.registered()) throw std::runtime_error("Finance view is inactive");
    auto next = state.accountPage(model.account);
    state.page.swap(next);
    struct Restore {
        FinancePane::State &state;
        std::unique_ptr<Page> &page;
        ~Restore() { state.page.swap(page); }
    } restore{state, next};
    draw(pane);
}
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
