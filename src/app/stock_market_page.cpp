// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/stock_market_page.h"
#include "game/game_date_text.h"
#include "game/world_name_index.h"
#include "ui/button_background.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <array>
#include <bit>
#include <ctime>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto filterField = "stock_market_filter";
constexpr auto applyFilter = "stock_market_apply_filter";
constexpr std::size_t pageSize = 14;
constexpr SDL_Rect hidden{};

std::string foldName(std::string text) {
    for (auto &c : text) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return text;
}

std::int32_t monthlyChange(const CompanyStockHistory &stock) {
    const auto previous = stock.prices[(stock.month + stock.prices.size() - 1) % stock.prices.size()];
    if (!previous) return 0;
    const auto difference = std::bit_cast<std::int32_t>(std::uint32_t(stock.prices[stock.month]) - std::uint32_t(previous));
    const auto percent = std::int64_t(difference) * 100 / previous;
    return percent < INT32_MIN || percent > INT32_MAX ? INT32_MIN : static_cast<std::int32_t>(percent);
}
} // namespace

struct StockMarketPage::State {
    struct Row {
        std::shared_ptr<Button> control;
        SDL_Rect bounds;
        std::optional<RemoteText> caption;
    };
    struct History {
        std::size_t company;
        int year;
        std::optional<CompanyStockHistory> stock;
    };
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    GameSession &session;
    PublicServerControls controls;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::weak_ptr<State> self;
    std::unique_ptr<LoginInput> input;
    std::vector<std::string> names;
    std::vector<std::size_t> matches;
    RemoteText heading;
    std::vector<RemoteText> actions;
    std::vector<std::shared_ptr<Button>> actionButtons;
    std::vector<RemoteText> detail;
    std::array<std::shared_ptr<Button>, 12> monthLabels;
    std::vector<Row> rows;
    std::vector<std::optional<CompanyStockHistory>> lastQuotes;
    std::vector<std::string> route;
    std::optional<History> selected;
    std::shared_ptr<Button> search;
    std::uint64_t revision, epoch;
    RemotePrincipal principal;
    std::size_t offset = 0;
    bool started = false, returning = false, dirty = true, failed = false;
    std::optional<std::string> error;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game)
        : renderer(r), shared(s), buttons(b), session(game),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          painter(r, s.assets->fonts, s.assets->theme), backgrounds(r, s.assets->theme),
          revision(game.revision()), epoch(game.remoteAccessEpoch()) {
        const auto *world = game.state();
        const auto *identity = game.remotePrincipal();
        if (!world || !world->connected || world->route.size() < 2 || !world->companyWorld ||
            !world->initializedWorld || world->initializedWorld->role(world->route.back()) != InitializedComputerRole::StockMarket ||
            !identity || !game.usesGameplay(*s.content) || !game.permitsRemote(RemoteOperation::BrowseStocks))
            throw std::logic_error("Stock quotes require the authenticated stock market");
        route = world->route;
        principal = *identity;
        const auto &companies = world->companyWorld->companies;
        for (auto index : namePreorder(companies.size(), [&](auto i) { return std::string_view(companies[i].name); })) {
            const auto &company = companies[index];
            if (company.type >= 1 && company.type <= 3) names.push_back(company.name);
        }
    }
    bool current() const {
        const auto *world = session.state();
        const auto *identity = session.remotePrincipal();
        return world && world->companyWorld && world->bootComplete && world->connected && world->route == route &&
            session.revision() == revision && session.remoteAccessEpoch() == epoch && identity && *identity == principal &&
            std::ranges::all_of(controls.registrations(), [&](const auto &button) { return buttons.contains(button); });
    }
    bool interactive() { return started && !failed && current() && !controls.messages().visible(); }
    RemoteText label(std::string_view key, SDL_Rect bounds, const MessageArguments &args = {},
                     RemoteTextStyle style = RemoteTextStyle::ClippedBody) const {
        const auto id = "org.hackerelite.base:stock-market." + std::string(key);
        const auto &catalog = shared.content->catalogs();
        const auto value = args.empty() ? catalog.lookup(shared.locale, id) : catalog.format(shared.locale, id, args);
        return prepareRemoteText(shared.data, shared.assets->fonts, value, style, bounds, false);
    }
    std::optional<CompanyStockHistory> quote(std::size_t index) const {
        const auto &companies = session.state()->companyWorld->companies;
        const auto company = std::ranges::find(companies, names.at(index), &SessionCompany::name);
        return company == companies.end() ? std::nullopt : company->stock;
    }
    void filter() {
        const auto needle = foldName(search->caption);
        matches.clear();
        for (std::size_t i = 0; i < names.size(); ++i)
            if (needle.empty() || foldName(names[i]).find(needle) != std::string::npos) matches.push_back(i);
        offset = 0;
        dirty = true;
    }
    void movePage(bool forward) {
        if (forward && offset + pageSize < matches.size()) offset += pageSize;
        if (!forward && offset >= pageSize) offset -= pageSize;
        dirty = true;
    }
    void refresh() {
        std::vector<std::optional<CompanyStockHistory>> quotes;
        const auto count = selected ? 0 : std::min(pageSize, matches.size() - offset);
        for (std::size_t i = 0; i < count; ++i) quotes.push_back(quote(matches[offset + i]));
        if (!dirty && quotes == lastQuotes) return;

        lastQuotes = std::move(quotes);
        search->bounds = selected ? hidden : SDL_Rect{46, 103, 248, 22};
        actionButtons[0]->bounds = selected ? hidden : actions[0].bounds;
        actionButtons[1]->bounds = !selected && offset > 0 ? actions[1].bounds : hidden;
        actionButtons[2]->bounds = !selected && offset + pageSize < matches.size() ? actions[2].bounds : hidden;
        for (const auto &month : monthLabels) {
            month->bounds = hidden;
            month->caption.clear();
        }
        detail.clear();
        for (std::size_t i = 0; i < rows.size(); ++i) {
            auto &row = rows[i];
            row.control->bounds = i < count ? row.bounds : hidden;
            row.caption.reset();
            row.control->caption.clear();
            if (i >= count) continue;
            const auto &name = names[matches[offset + i]];
            const auto &stock = lastQuotes[i];
            row.caption = stock ? label("quote", row.bounds, {{"name", name}, {"price", std::int64_t(stock->prices[stock->month])},
                                {"change", std::int64_t(monthlyChange(*stock))}}) : label("unknown", row.bounds, {{"name", name}});
            row.control->caption = row.caption->text;
        }
        if (selected) {
            const auto &stock = selected->stock;
            detail.push_back(label("detail", {46, 111, 406, 26}, {{"name", names[selected->company]}}, RemoteTextStyle::Subtitle));
            if (stock) for (std::size_t i = 0; i < stock->prices.size(); ++i) {
                const auto month = (stock->month + stock->prices.size() - i) % stock->prices.size();
                const auto year = selected->year - (month > stock->month);
                const auto monthName = formatGameMonth(shared.content->catalogs(), shared.locale, int(month + 1));
                const SDL_Rect bounds{46 + 196 * int(i / 6), 152 + 28 * int(i % 6), 188, 26};
                detail.push_back(label("history", bounds, {{"month", monthName.message.text}, {"year", std::int64_t(year)},
                    {"price", std::int64_t(stock->prices[month])}}));
                monthLabels[i]->bounds = bounds;
                monthLabels[i]->caption = detail.back().text;
            } else detail.push_back(label("no-history", {46, 152, 406, 42}));
        } else if (count == 0) detail.push_back(label("no-results", {46, 137, 406, 42}));
        dirty = false;
    }
    void present() {
        heading = label("title", {46, 67, 406, 26}, {}, RemoteTextStyle::Title);
        search = controls.add(filterField, {46, 103, 248, 22});
        buttons.makeEditable(search->id());
        constexpr std::array ids{applyFilter, "stock_market_prev", "stock_market_next", "stock_market_back"};
        constexpr std::array labels{"filter", "prev", "next", "back"};
        constexpr std::array<SDL_Rect, 4> boxes{{{315, 103, 136, 22}, {46, 429, 92, 22}, {150, 429, 92, 22}, {358, 429, 93, 22}}};
        for (std::size_t i = 0; i < boxes.size(); ++i) {
            auto button = controls.add(ids[i], boxes[i]);
            actions.push_back(label(labels[i], boxes[i], {}, RemoteTextStyle::Button));
            button->caption = actions.back().text;
            button->on(PointerAction::Up, [weak = self, i](Button &) {
                if (const auto s = weak.lock(); s && s->interactive()) {
                    if (i == 0) s->filter();
                    else if (i == 1 || i == 2) s->movePage(i == 2);
                    else if (s->selected) { s->selected.reset(); s->dirty = true; }
                    else s->returning = true;
                }
            });
            actionButtons.push_back(std::move(button));
        }
        for (std::size_t i = 0; i < pageSize; ++i) {
            const SDL_Rect bounds{46, 132 + 20 * int(i), 405, 19};
            auto button = controls.add("stock_market_row " + std::to_string(i), bounds);
            button->on(PointerAction::Up, [weak = self, i](Button &) {
                if (const auto s = weak.lock(); s && s->interactive() && !s->selected && s->offset + i < s->matches.size()) {
                    const auto company = s->matches[s->offset + i];
                    s->selected = History{company, GameDate(s->session.state()->date).fields().year, s->quote(company)};
                    s->dirty = true;
                }
            });
            rows.push_back({std::move(button), bounds, {}});
        }
        for (std::size_t i = 0; i < monthLabels.size(); ++i)
            monthLabels[i] = controls.add("stock_market_month " + std::to_string(i + 1), hidden);
        input = std::make_unique<LoginInput>(*SDL_GetRenderWindow(&renderer), renderer, shared.data, shared.assets->fonts,
            buttons, controls.messages(), shared.content->catalogs(), shared.assets->theme, shared.locale, false,
            InputConfiguration{{{filterField, InputFieldStyle::BoxedText}}, applyFilter});
        filter();
        refresh();
    }
    void draw() {
        painter.draw(heading);
        for (const auto &line : detail) painter.draw(line);
        for (const auto &row : rows) if (row.caption) {
            backgrounds.button(row.bounds, buttons.state(row.control));
            painter.draw(*row.caption);
        }
        for (std::size_t i = 0; i < actions.size(); ++i) if (actionButtons[i]->bounds.w) {
            backgrounds.button(actions[i].bounds, buttons.state(actionButtons[i]));
            painter.draw(actions[i]);
        }
        if (!selected) input->draw(std::time(nullptr));
    }
};

StockMarketPage::StockMarketPage(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game)
    : _state(std::make_shared<State>(r, s, b, m, game)) {
    _state->self = _state;
    ButtonManager::Replacement replacement(b, std::span<const std::shared_ptr<Button>>{});
    _state->present();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
StockMarketPage::~StockMarketPage() = default;
void StockMarketPage::start() noexcept { _state->started = true; }
void StockMarketPage::event(const SDL_Event &event) {
    auto &s = *_state;
    if (s.interactive() && !s.selected) s.input->event(event);
    else s.buttons.event(s.renderer, event);
}
void StockMarketPage::update() {
    auto &s = *_state;
    if (!s.interactive()) return;
    try {
        s.refresh();
    } catch (...) { s.failed = true; s.error = "Stock market display failed"; }
}
void StockMarketPage::draw() { if (!_state->failed && _state->current()) _state->draw(); }
bool StockMarketPage::animating() const { return !_state->selected && _state->input->animating(); }
bool StockMarketPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> StockMarketPage::takeError() { return std::exchange(_state->error, {}); }
const std::vector<std::shared_ptr<Button>> &StockMarketPage::registrations() const { return _state->controls.registrations(); }
} // namespace HackerElite
