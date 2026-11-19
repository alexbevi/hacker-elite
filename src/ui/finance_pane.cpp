// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/finance_pane.h"
#include "game/player_financial.h"
#include "ui/legacy_text.h"
#include <algorithm>
#include <bit>
#include <utility>

namespace HackerElite {
namespace {
// Native panel geometry at the application's 1024x768 logical resolution.
constexpr SDL_Rect panel{725, 187, 296, 480}, title{728, 190, 289, 15}, total{728, 237, 289, 15},
    headings{728, 267, 289, 15}, account{728, 287, 289, 15};
constexpr std::array ids{"localint_background", "finance_title", "finance_balance", "finance_acctitle"};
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
    struct Row {
        FinancialAccountReference account;
        std::array<Text, 4> fields;
        std::string caption;
        std::optional<std::int32_t> balance;
    };
    std::vector<Row> rows;
    std::string closeTooltip, accountTooltip;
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
    std::vector<std::shared_ptr<Button>> controls;
    std::weak_ptr<Button> dialog;
    std::weak_ptr<State> self;
    std::unique_ptr<Page> page;
    std::optional<FinanceRequest> request;
    std::optional<std::string> error;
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
            auto region =
                column ? SDL_Rect{bounds.x, bounds.y, 1024 - bounds.x, std::max(bounds.h, 768 - bounds.y)}
                       : bounds;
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
        if (messages->showError(title, body, now))
            dialog = buttons->get("msgbox_title");
    }
    std::vector<FinancialAccountReference> accounts(const SessionState &model) const {
        if (model.financial && model.financial->playerAccounts)
            return *model.financial->playerAccounts;
        return {{model.account.bank, model.account.number}};
    }
    std::shared_ptr<Button> rowControl(std::size_t i, const Page &next) {
        auto control = buttons->add("finance_account " + std::to_string(i),
                                    {account.x, account.y + 20 * int(i), account.w, account.h});
        control->caption = next.rows[i].caption;
        control->tooltip = next.accountTooltip;
        control->on(PointerAction::Up, [weak = self, i](Button &) {
            if (auto state = weak.lock())
                state->invoke(Call::Activate, [&] {
                    if (state->live() && i < state->page->rows.size())
                        state->request = FinanceRequest{FinanceAction::Account, state->page->rows[i].account};
                });
        });
        return control;
    }
    bool publish(std::unique_ptr<Page> next) {
        if (!live())
            return false;
        if (call == Call::Start) {
            page = std::move(next);
            return true;
        }
        auto caption = next->total.text;
        std::vector<std::string> rows;
        for (const auto &row : next->rows)
            rows.push_back(row.caption);
        if (next->rows.size() != page->rows.size()) {
            std::vector<std::shared_ptr<Button>> removed(controls.begin() + 4, controls.end());
            ButtonManager::Replacement replacement(*buttons, removed);
            std::vector<std::shared_ptr<Button>> prepared(controls.begin(), controls.begin() + 4);
            for (std::size_t i = 0; i < next->rows.size(); ++i)
                prepared.push_back(rowControl(i, *next));
            if (!live())
                return false;
            controls.swap(prepared);
            replacement.commit(ButtonManager::Replacement::Interaction::Retain);
        }
        controls[2]->caption.swap(caption);
        for (std::size_t i = 0; i < rows.size(); ++i)
            controls[4 + i]->caption.swap(rows[i]);
        page = std::move(next);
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
        for (const auto &reference : accounts(*live())) {
            Page::Row row{reference, {}, loading.message.text, {}};
            const int y = account.y + 20 * int(next->rows.size());
            auto text = column(loading, 0, y);
            if (text.legacy) {
                std::size_t start = 0;
                for (unsigned i = 0; i < 4; ++i) {
                    start = loading.message.text.find_first_not_of(' ', start);
                    if (start == std::string::npos)
                        break;
                    const auto end = loading.message.text.find(' ', start);
                    auto word = loading;
                    word.message.text =
                        loading.message.text.substr(start, end == std::string::npos ? end : end - start);
                    row.fields[i] = column(word, i, y);
                    if (end == std::string::npos)
                        break;
                    start = end;
                }
            } else
                row.fields[0] = std::move(text);
            next->rows.push_back(std::move(row));
        }
        publish(std::move(next));
    }
    std::unique_ptr<Page> accountPage(const SessionState &model) const {
        auto next = std::make_unique<Page>(*page);
        next->rows.clear();
        const auto references = accounts(model);
        const auto totalBalance = model.financial && model.financial->playerAccounts
                                      ? playerBalance(*content, model, cancellation)
                                      : model.account.balance;
        next->total = prepare(catalog("total", {{"balance", std::int64_t(totalBalance)}}), total);
        for (std::size_t i = 0; i < references.size(); ++i) {
            const auto &ref = references[i];
            const auto snapshot = model.financial && model.financial->playerAccounts
                                      ? model.financialAccount(ref)
                                      : std::optional<FinancialAccountSummary>{
                                            {agent, model.account.balance, model.account.loan}};
            if (!snapshot)
                throw std::runtime_error("Finance account is missing");
            const auto balance = snapshot->balance;
            Page::Row row{ref, {}, {}, balance};
            const int y = account.y + 20 * int(i);
            row.fields[0] = column(catalog("account.number", {{"number", std::int64_t(ref.number)}}), 0, y);
            row.fields[1] = column(catalog("account.bank", {{"bank", ref.bank}}), 1, y);
            row.fields[2] = column(catalog("account.balance", {{"balance", std::int64_t(balance)}}), 2, y);
            const auto previous = i < page->rows.size() ? page->rows[i].balance : std::nullopt;
            if (previous && *previous != -1 && *previous != balance) {
                const auto change = std::int64_t(
                    std::bit_cast<std::int32_t>(std::uint32_t(balance) - std::uint32_t(*previous)));
                row.fields[3] = column(
                    catalog(balance > *previous ? "delta.positive" : "delta.negative", {{"change", change}}),
                    3, y);
            }
            row.caption = row.fields[0].text + "    " + row.fields[1].text + "    " + row.fields[2].text;
            if (!row.fields[3].text.empty())
                row.caption += "     " + row.fields[3].text;
            next->rows.push_back(std::move(row));
        }
        return next;
    }
    void poll() {
        const auto seconds = now / 1000;
        if (lastPoll && std::uint32_t(seconds - *lastPoll) <= 5)
            return;
        const auto *model = live();
        if (model && publish(accountPage(*model)))
            lastPoll = seconds;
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
    s.self = _state;
    s.invoke(State::Call::Start, [&] { s.present(); });
    if (!s.live() || !s.page)
        throw std::runtime_error("Finance preparation was cancelled");
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    for (const auto id : ids)
        if (buttons.get(id))
            throw std::runtime_error("Finance control is already owned");
    constexpr std::array bounds{panel, title, total, headings};
    for (unsigned i = 0; i < ids.size(); ++i) {
        auto control = buttons.add(ids[i], bounds[i]);
        s.controls.push_back(control);
        if (i != 1)
            for (const auto action : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
                control->on(action, {});
    }
    s.controls[1]->caption = s.page->title.text;
    s.controls[1]->tooltip = s.page->closeTooltip;
    s.controls[3]->caption =
        s.page->headings[0].text + "     " + s.page->headings[1].text + "            " + s.page->headings[2].text;
    s.controls[1]->on(PointerAction::Up, [weak = std::weak_ptr<State>(_state)](Button &) {
        if (auto state = weak.lock())
            state->invoke(State::Call::Activate, [&] {
                if (state->live())
                    state->request = FinanceRequest{FinanceAction::Close, {}};
            });
    });
    for (std::size_t i = 0; i < s.page->rows.size(); ++i)
        s.controls.push_back(s.rowControl(i, *s.page));
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
FinancePane::~FinancePane() = default;
void FinancePane::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void FinancePane::update(std::uint32_t now) {
    _state->now = now;
    _state->invoke(State::Call::Advance, [&] { _state->poll(); });
}
std::optional<FinanceRequest> FinancePane::takeRequest() {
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
      _border(theme.color("PanelBorder").rgb()), _title(theme.color("TitleText").rgb()),
      _background(theme.color("Background").rgb()) {}
void FinancePaneView::preflight(const FinancePane &pane, const SessionState &model) {
    auto &state = *pane._state;
    if (!state.live() || state.failed || !state.registered()) throw std::runtime_error("Finance view is inactive");
    auto next = state.accountPage(model);
    state.page.swap(next);
    struct Restore {
        FinancePane::State &state;
        std::unique_ptr<Page> &page;
        ~Restore() { state.page.swap(page); }
    } restore{state, next};
    draw(pane, model);
}
void FinancePaneView::draw(const FinancePane &pane) {
    if (const auto *model = pane._state->live())
        draw(pane, *model);
}
void FinancePaneView::draw(const FinancePane &pane, const SessionState &model) {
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
    for (std::size_t i = 0; i < s.page->rows.size(); ++i) {
        const auto &row = s.page->rows[i];
        const int y = account.y + 20 * int(i);
        check(SDL_SetRenderClipRect(_renderer, nullptr));
        const SDL_FRect frame{float(account.x), float(y), float(account.w), float(account.h)};
        if (row.account.bank == model.account.bank && row.account.number == model.account.number)
            _selected.draw(account.x, y, ImageDrawMode::Blend);
        else {
            check(SDL_SetRenderDrawColor(_renderer, _background.r, _background.g, _background.b, 255));
            check(SDL_RenderFillRect(_renderer, &frame));
        }
        for (const auto &part : row.fields)
            draw(part);
        if (4 + i < s.controls.size() && s.buttons->state(s.controls[4 + i]) != ButtonState::Normal) {
            check(SDL_SetRenderClipRect(_renderer, nullptr));
            check(SDL_SetRenderDrawColor(_renderer, 255, 255, 255, 255));
            check(SDL_RenderRect(_renderer, &frame));
        }
    }
}
} // namespace HackerElite
