// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/stock_market_page.h"
#include "app/view_arguments.h"
#include "app/view_form.h"
#include "game/game_date.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <utility>

namespace HackerElite {
namespace {
int quoteIndex(std::string_view argument) {
    int index = 0;
    const auto *end = argument.data() + argument.size();
    const auto parsed = std::from_chars(argument.data(), end, index);
    if (parsed.ec != std::errc{} || parsed.ptr != end || index < 0)
        throw std::runtime_error("Invalid quote index");
    return index;
}
}

struct StockMarketPage::State {
    struct Company {
        std::string identity, name;
        int type;
    };
    struct History {
        std::size_t company;
        int year;
        std::optional<CompanyStockHistory> stock;
    };
    struct Location {
        std::string filter, draft;
        int offset = 0;
        std::optional<History> selected;
    };
    struct Quote {
        std::optional<CompanyStockHistory> stock;
        StockHolding holding;
        bool operator==(const Quote &) const = default;
    };
    struct Display {
        Location location;
        std::vector<std::size_t> matches;
        std::map<int, Quote> visible;
        std::unique_ptr<ViewForm> form;
    };
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    TradePublisher publishTrade;
    std::vector<Company> companies;
    std::vector<std::string> route;
    std::uint64_t revision, epoch;
    RemotePrincipal principal;
    bool trading = false, started = false, returning = false;
    std::optional<std::string> error;
    std::optional<ViewForm::Event> pending;
    Display display;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          TradePublisher publisher)
        : renderer(r), shared(s), buttons(b), messages(m), session(game), publishTrade(std::move(publisher)),
          revision(game.revision()), epoch(game.remoteAccessEpoch()) {
        const auto *world = game.state();
        const auto *identity = game.remotePrincipal();
        if (!world || !world->connected || world->route.size() < 2 || !world->companyWorld ||
            !world->initializedWorld || world->initializedWorld->role(world->route.back()) != InitializedComputerRole::StockMarket ||
            !identity || !game.usesGameplay(*s.content) || !game.permitsRemote(RemoteOperation::BrowseStocks))
            throw std::logic_error("Stock quotes require the authenticated stock market");
        route = world->route;
        principal = *identity;
        trading = game.canTradeStocks();
        const auto &source = world->companyWorld->companies;
        companies.reserve(source.size());
        for (const auto &company : source) {
            companies.push_back({company.name, std::string(company.nativeName()), company.type});
        }
    }
    bool current() const {
        const auto *world = session.state();
        const auto *identity = session.remotePrincipal();
        return world && world->companyWorld && world->bootComplete && world->connected && world->route == route &&
            session.revision() == revision && session.remoteAccessEpoch() == epoch && identity && *identity == principal &&
            std::ranges::all_of(display.form->registrations(), [&](const auto &button) { return buttons.contains(button); });
    }
    bool interactive() const { return started && !returning && current() && !messages.visible(); }

    Quote quote(const SessionState &world, std::size_t index) const {
        const auto &key = companies.at(index).identity;
        const auto &rows = world.companyWorld->companies;
        const auto company = std::ranges::find(rows, key, &SessionCompany::name);
        Quote result;
        if (company != rows.end()) result.stock = company->stock;
        if (trading) {
            const auto entry = world.stockHoldings.find(key);
            if (entry != world.stockHoldings.end()) result.holding = entry->second;
        }
        return result;
    }

    std::vector<std::size_t> selectMatches(const ContentSet &content, const std::string &filter,
                                           int first, int last) const {
        using enum ScriptKind;
        std::vector<std::size_t> matches;
        std::vector<bool> included(companies.size());
        const auto index = [&](const ScriptValue &value) {
            return ViewArguments::number(value, 1, static_cast<int>(companies.size())) - 1;
        };
        const auto projection = content.activateView("hacker-elite:stock-quote-selection", {
            {"name_compare", {Integer, Integer}, Integer, [&](auto args) -> ScriptValue {
                return std::int64_t(companies[index(args[0])].name.compare(companies[index(args[1])].name));
            }},
            {"name", {Integer}, String, [&](auto args) -> ScriptValue {
                return companies[index(args[0])].name;
            }},
            {"company_type", {Integer}, Integer, [&](auto args) -> ScriptValue {
                return std::int64_t(companies[index(args[0])].type);
            }},
            {"include", {Integer}, Nil, [&](auto args) -> ScriptValue {
                const auto i = index(args[0]);
                const auto type = companies[i].type;
                if (included[i] || type < first || type > last)
                    throw std::runtime_error("Invalid stock quote selection");
                included[i] = true;
                matches.push_back(i);
                return {};
            }},
        }, {.instructions = 500000, .hostCalls = 16384});
        const std::array<ScriptValue, 4> args{std::int64_t(companies.size()), std::int64_t(first),
                                               std::int64_t(last), filter};
        if (!std::holds_alternative<std::monostate>(projection->invoke("select", args)))
            throw std::runtime_error("Stock quote selection must return nil");
        return matches;
    }

    std::vector<ScriptHostFunction> bindings(Display &next, const SessionState &world, const ContentSet &content) const {
        using enum ScriptKind;
        using namespace ViewArguments;
        const auto read = [&](int index) -> const Quote & {
            if (!next.visible.contains(index))
                next.visible.emplace(index, quote(world, next.matches.at(index)));
            return next.visible.at(index);
        };
        return {
            {"search", {Integer, Integer}, Integer, [&, searched = false](auto args) mutable -> ScriptValue {
                if (next.location.selected || searched) throw std::runtime_error("Unexpected quote search");
                searched = true;
                const auto first = number(args[0], 1, 3), last = number(args[1], first, 3);
                next.matches = selectMatches(content, next.location.filter, first, last);
                return std::int64_t(next.matches.size());
            }},
            {"company", {Integer}, String, [&, read](auto args) -> ScriptValue {
                const auto index = number(args[0], 0, int(next.matches.size()) - 1);
                read(index);
                return companies[next.matches[index]].name;
            }},
            {"fact", {Integer, String}, Integer, [&, read](auto args) -> ScriptValue {
                const auto &row = read(number(args[0], 0, int(next.matches.size()) - 1));
                const auto &field = string(args[1]);
                if (field == "month") return std::int64_t(row.stock ? row.stock->month : -1);
                if (field == "price" && row.stock) return std::int64_t(row.stock->prices.at(row.stock->month));
                if (field == "paid" && trading) return std::int64_t(row.holding.paid);
                if (field == "shares" && trading) return std::int64_t(row.holding.shares);
                throw std::runtime_error("Unavailable quote field");
            }},
            {"price", {Integer, Integer}, Integer, [&, read](auto args) -> ScriptValue {
                const auto &row = read(number(args[0], 0, int(next.matches.size()) - 1));
                const auto &stock = next.location.selected ? next.location.selected->stock : row.stock;
                return std::int64_t(stock.value().prices.at(number(args[1], 0, 11)));
            }}
        };
    }

    Location location() const {
        auto result = display.location;
        if (!result.selected) result.draft = display.form->field("filter")->caption;
        return result;
    }

    void present(const ContentSet &content, Location where, std::uint32_t now,
                 std::optional<int> offset = {}, SessionStockTrade *trade = nullptr) {
        const bool focused = display.form && display.form->input() && buttons.highlighted() == display.form->field("filter");
        std::span<const std::shared_ptr<Button>> previous;
        if (display.form) previous = display.form->registrations();
        ButtonManager::Replacement replacement(buttons, previous);
        Display next;
        next.location = std::move(where);
        if (offset) next.location.offset = *offset;
        const auto &selected = next.location.selected;
        ViewForm::Model model{std::string(operation), route.back(), {bool(selected), std::int64_t(next.location.offset), trading}, {}, now};
        if (selected) {
            next.matches.push_back(selected->company);
            model.extra.emplace_back(std::int64_t(selected->year));
            model.extra.emplace_back(std::int64_t(selected->stock ? selected->stock->month : -1));
        } else model.editors = {{"filter", false, next.location.draft}};
        const auto &world = trade ? trade->state() : *session.state();
        next.form = std::make_unique<ViewForm>(renderer, shared, content, buttons, messages, std::move(model),
            [this](ViewForm::Event event) {
                if (interactive() && !pending) pending = std::move(event);
            }, bindings(next, world, content));
        if (offset && *offset > 0 && std::size_t(*offset) >= next.matches.size())
            throw std::runtime_error("Quote page offset is outside the filtered list");
        const auto restore = focused && !selected ? next.form->field("filter") : nullptr;
        if (trade) publishTrade(*trade);
        display = std::move(next);
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
        if (restore) buttons.highlight(restore);
    }

    void activate(const ViewForm::Event &event, std::uint32_t now) {
        auto next = location();
        const auto &content = display.form->content();
        const auto command = display.form->handle(event, {bool(next.selected), std::int64_t(next.offset),
            std::int64_t(display.matches.size()), trading}).command;
        if (!command) return;
        const auto &[name, argument] = *command;
        std::optional<int> offset;
        if (!next.selected && (name == "page" || name == "inspect")) {
            const auto index = quoteIndex(argument);
            if (std::size_t(index) >= display.matches.size())
                throw std::runtime_error("Invalid quote index");
            if (name == "page") offset = index;
            else {
                const auto company = display.matches.at(index);
                if (!display.visible.contains(index)) throw std::runtime_error("Quote was not displayed");
                const auto &world = *session.state();
                next.selected = History{company, GameDate(world.date).fields().year, quote(world, company).stock};
            }
        } else if (!next.selected && name == "filter") {
            next.filter = next.draft;
            offset = argument.empty() ? 0 : quoteIndex(argument);
        } else if (next.selected && name == "list") {
            next.selected.reset();
            if (!argument.empty()) offset = quoteIndex(argument);
        } else if (!argument.empty()) {
            throw std::runtime_error("Unexpected quote argument");
        } else if (name == "menu") {
            returning = true;
            return;
        } else if (next.selected && trading && (name == "buy" || name == "sell")) {
            const auto side = name == "buy" ? StockTradeSide::Buy : StockTradeSide::Sell;
            auto trade = session.prepareStockTrade(companies[next.selected->company].identity, side, *shared.content);
            if (trade) present(content, std::move(next), now, {}, &*trade);
            return;
        } else throw std::runtime_error("Invalid quote action");
        present(content, std::move(next), now, offset);
    }
};

StockMarketPage::StockMarketPage(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m,
        GameSession &game, TradePublisher publishTrade, std::uint32_t now, const ContentSet *views)
    : _state(std::make_unique<State>(r, s, b, m, game, std::move(publishTrade))) {
    _state->present(views ? *views : *s.content, {}, now);
}
StockMarketPage::~StockMarketPage() = default;
void StockMarketPage::start() noexcept { _state->started = true; }
void StockMarketPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    if (s.interactive()) s.display.form->event(event);
    else s.buttons.event(s.renderer, event);
    if (s.pending) update(now);
}
void StockMarketPage::update(std::uint32_t now) {
    auto &s = *_state;
    if (!s.interactive()) return;
    try {
        if (auto action = std::exchange(s.pending, {})) s.activate(*action, now);
        if (s.returning) return;
        auto &page = s.display;
        if (std::ranges::any_of(page.visible, [&](const auto &row) {
            return s.quote(*s.session.state(), page.matches.at(row.first)) != row.second;
        })) s.present(page.form->content(), s.location(), now);
        page.form->update(now);
    } catch (const std::exception &failure) { s.error = failure.what(); }
}
void StockMarketPage::reload(const ContentSet &content, std::uint32_t now) {
    if (!_state->interactive() || _state->pending) throw std::logic_error("Stock market is unavailable");
    _state->present(content, _state->location(), now);
}
void StockMarketPage::draw() { if (_state->current()) _state->display.form->draw(); }
bool StockMarketPage::animating() const { return _state->display.form->animating(); }
TutorialRemotePage StockMarketPage::observation() const { return _state->display.form->observation(); }
bool StockMarketPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> StockMarketPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> StockMarketPage::registrations() const { return _state->display.form->registrations(); }
} // namespace HackerElite
