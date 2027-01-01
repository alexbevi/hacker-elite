// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_rows.h"
#include "app/view_arguments.h"
#include "content/view_action.h"
#include "game/gateway_catalogue.h"
#include "game/player_financial.h"
#include "i18n/utf8.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <limits>
#include <utility>

namespace HackerElite {
namespace {
// Native scrolling survives session replacement, but never enters a save.
int baseOffset = 0;

std::string outcomeName(GatewayPurchaseOutcome outcome) {
    switch (outcome) {
    case GatewayPurchaseOutcome::Ordered: return "ordered";
    case GatewayPurchaseOutcome::Credits: return "credits";
    case GatewayPurchaseOutcome::QuoteChanged: return "quote";
    case GatewayPurchaseOutcome::Denied: return "denied";
    case GatewayPurchaseOutcome::Pending: return "pending";
    }
    throw std::logic_error("Unknown gateway exchange outcome");
}
int offerIndex(std::string_view value) {
    int index = 0;
    const auto end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, index);
    if (parsed.ec != std::errc{} || parsed.ptr != end)
        throw std::runtime_error("Expected a gateway offer index");
    return index;
}

bool hasPendingOrder(const SessionState &world) {
    return world.worldSchedule && std::ranges::any_of(world.worldSchedule->events, isGatewayExchangeEvent);
}

CatalogSelection authored(const std::string &bytes) {
    return {{legacyResourceText(bytes), "en", false}, {}, {}};
}

class GatewayOffers final : public RemoteRows {
    struct Entry {
        CatalogSelection name, description;
    };
    struct TradeIn {
        std::string name;
        std::optional<GatewayDefinition> snapshot;

        explicit TradeIn(const SessionGateway &gateway) : name(gateway.definition), snapshot(gateway.snapshot) {}

        bool matches(const SessionGateway &gateway) const {
            return name == gateway.definition && snapshot == gateway.snapshot;
        }
    };
    struct Page {
        const std::string &state, &address;
        std::uint32_t now;
    };

public:
    GatewayOffers(GameSession &game, ViewSource &source, const std::string &view,
                  RemotePanels &forms, RemoteActions purchases)
        : session(game), checkout(std::move(purchases)), panels(forms), source(source), target(view),
          catalogue(checkout.rules, checkout.gateways) {
        const auto &world = *game.state();
        const auto current = catalogue.find(world.gateway.definition);
        if (!world.gateway.snapshot &&
            (!current || catalogue.definition(*current).cpus.empty() || catalogue.definition(*current).memory.empty()))
            throw std::runtime_error("Current gateway definition is missing or unusable");
        const auto caption = [&](const std::string &id, const std::string &bytes) {
            if (id.empty()) return authored(bytes);
            return source.content.lookup(gatewayCatalogueTarget, source.locale, id);
        };
        for (const auto &offer : catalogue.offers()) {
            const auto &model = catalogue.definition(offer.definitionIndex);
            entries.push_back({caption(offer.name, model.name), caption(offer.description, model.description)});
            const auto measured = [](const CatalogSelection &text) {
                return (!text.provider.empty() && text.provider != "hacker-elite") || text.message.locale != "en" ||
                       std::ranges::any_of(text.message.text, [](unsigned char c) { return c >= 128; });
            };
            source.localized = source.localized || measured(entries.back().name) || measured(entries.back().description);
        }
    }

    bool tracksHover() const override { return true; }
    bool suspended() const override { return paused; }
    void rejectUpdate() override { paused = true; }

    void arguments(std::vector<ScriptValue> &args) const override {
        const auto &world = *session.state();
        args.emplace_back(std::int64_t(entries.size()));
        args.emplace_back(std::int64_t(selected));
        args.emplace_back(std::int64_t(offset));
        args.emplace_back(std::int64_t(selected ? quotes.at(selected - 1) : 0));
        args.emplace_back(std::int64_t(balance(world)));
        args.emplace_back(panel);
        args.emplace_back(hasPendingOrder(world));
    }

    Update update() const override {
        const auto &world = *session.state();
        const auto &observed = deferredTradeIn ? deferredTradeIn : tradeIn;
        if (panel.empty() && (account != world.account.balance || financial != world.financial ||
                              !observed || !observed->matches(world.gateway)))
            return Update::Refresh;
        return Update::None;
    }

    void rejectRefresh(const ViewList &) override {
        const auto &world = *session.state();
        deferredTradeIn.emplace(world.gateway);
        financial = world.financial;
        account = world.account.balance;
    }

    void compose(ViewList &list, std::string &state, const std::string &address, std::uint32_t now,
                 const ViewCommand *command) override {
        if (!catalogue.checkActive() || !session.hasGatewayExchangeAccess(checkout.rules))
            throw std::runtime_error("Gateway catalogue permission was denied");
        const Page page{state, address, now};
        if (!panel.empty()) {
            if (!command || !command->argument.empty()) throw std::runtime_error("Invalid confirmation action");
            const bool proceed = command->name == "purchase" && panel == "review";
            if (!proceed && command->name != "cancel") throw std::runtime_error("Invalid confirmation command");
            return finish(page, proceed);
        }

        if (!command) {
            const bool initial = list.registrations().empty();
            const int previous = offset;
            const int index = tradeIn ? selected : initialSelection(page);
            render(list, page, index, initial, "");
            selected = index;
            if (!initial && offset != previous) baseOffset = offset;
        } else if (command->name == "inspect") {
            int index = offerIndex(command->argument);
            if (!list.slot(index)) throw std::runtime_error("Expected a visible gateway slot");
            if (index > int(entries.size())) index = 0;
            render(list, page, index, true, "");
            selected = index;
        } else if ((command->name == "review" || command->name == "show-pending") &&
                   selected && command->argument.empty()) {
            review(page, command->name == "show-pending");
        } else {
            throw std::runtime_error("Invalid gateway view command");
        }
    }

private:
    GameSession &session;
    RemoteActions checkout;
    RemotePanels &panels;
    const ViewSource &source;
    std::string target;
    GatewayCatalogue catalogue;
    std::vector<Entry> entries;
    std::vector<int> quotes;
    std::optional<TradeIn> tradeIn, deferredTradeIn;
    std::optional<SessionFinancialWorld> financial;
    int account = 0, selected = 0, offset = 0;
    std::string panel;
    int acceptedQuote = 0;
    bool paused = false;

    int initialSelection(const Page &page) const {
        const auto &world = *session.state();
        const auto &offers = catalogue.offers();
        const auto installed = std::ranges::find_if(offers, [&](const auto &offer) {
            return catalogue.definition(offer.definitionIndex).name == world.gateway.definition;
        });
        const auto row = installed == offers.end() ? 0 : std::int64_t(installed - offers.begin() + 1);
        std::vector<ScriptValue> args{page.state, std::string("catalogue-opening"), world.speed > 0, row};
        arguments(args);
        const auto [state, command] = handleView(source.content, target, args);
        if (!state.empty() && state != page.state)
            throw std::runtime_error("Unexpected gateway catalogue opening state");
        if (!command) return 0;
        if (command->name != "select-initial") throw std::runtime_error("Invalid gateway catalogue opening command");
        const int index = offerIndex(command->argument);
        if (index < 0 || index > std::ssize(entries))
            throw std::runtime_error("Initial gateway offer is outside the catalogue");
        return index;
    }

    int balance(const SessionState &world) const {
        return world.financial && world.financial->playerAccounts ? playerBalance(checkout.rules, world) : world.account.balance;
    }
    const GatewayDefinition &definition(int index) const {
        return catalogue.definition(catalogue.offers().at(index - 1).definitionIndex);
    }
    int quote(int index, const SessionState &world) {
        return catalogue.quote(index - 1, world.gateway.definition, world.gateway.snapshot ? &*world.gateway.snapshot : nullptr);
    }
    using Notice = std::optional<std::pair<CatalogSelection, CatalogSelection>>;
    Notice render(ViewList &dest, const Page &page, int index, bool changed, const std::string &mode,
                  SessionGatewayPurchase *order = nullptr) {
        const auto &world = order ? order->state() : *session.state();
        std::optional<TradeIn> next;
        std::vector<int> updated;
        if (!tradeIn || !tradeIn->matches(world.gateway)) {
            next.emplace(world.gateway);
            for (int i = 1; i <= int(entries.size()); ++i) updated.push_back(quote(i, world));
        }
        const auto &prices = next ? updated : quotes;
        const auto pending = pendingGatewayExchange(world);
        const auto outcome = order ? outcomeName(order->outcome()) : "";
        ViewList::Model model{
            int(entries.size()), index != 0, changed, [=](int row) { return row == index; },
            [&](int row, std::string_view field) -> std::optional<CatalogSelection> {
                if (!row && field == "pending" && pending) return authored(pending->definition);
                const auto &entry = entries.at((row ? row : index) - 1);
                if (field == "name") return entry.name;
                if (field == "description") return entry.description;
                throw std::runtime_error("Unknown gateway text field");
            },
            [&](int row, std::string_view field) -> int {
                const int i = row ? row : index;
                if (field == "quote") return prices.at(i - 1);
                const auto &gateway = definition(i);
                if (field == "cpus") return int(gateway.cpus.size());
                if (field == "memory") return int(gateway.memory.size());
                if (field == "security") return int(gateway.security.size());
                if (field == "bandwidth") return gateway.bandwidth;
                throw std::runtime_error("Unknown gateway numeric field");
            },
            {mode, std::int64_t(baseOffset), std::int64_t(balance(world)), outcome, std::int64_t(index)}};
        model.layout = mode.empty() ? ViewList::Layout::Sheet : ViewList::Layout::Form;
        using enum ScriptKind;
        std::unique_ptr<ScriptProgram> artwork;
        const auto pictureDefinition = [this](std::span<const ScriptValue> args) -> const GatewayDefinition & {
            const auto &list = ViewArguments::string(args[0]);
            const auto row = ViewArguments::number(args[1], 1, std::numeric_limits<int>::max());
            if (list == "source") return catalogue.definition(row - 1);
            if (list == "offer") return definition(row);
            throw std::runtime_error("Unknown gateway artwork list");
        };
        model.image = [&](std::string_view field) {
            if (!artwork) {
                artwork = source.content.activateView("hacker-elite:gateway-thumbnail-artwork", {
                    {"image_index", {String, Integer}, Integer, [pictureDefinition](auto args) {
                        return std::int64_t(pictureDefinition(args).imageIndex);
                    }},
                    {"artwork_stem", {String, Integer}, String, [pictureDefinition](auto args) {
                        return pictureDefinition(args).artworkStem;
                    }},
                });
            }
            const std::array<ScriptValue, 2> args{std::string(field), std::int64_t(index)};
            const auto stem = artwork->invoke("select", args);
            return GatewayDefinition::artworkPath(ViewArguments::string(stem));
        };
        Notice notice;
        model.bindings.push_back({"alert", {String, String}, Nil, [&](auto args) -> ScriptValue {
            if (notice || !order || outcome == "ordered") throw std::runtime_error("Unexpected exchange alert");
            const auto text = [&](const auto &arg) {
                return source.content.viewText(target, source.locale, ViewArguments::string(arg));
            };
            notice.emplace(text(args[0]), text(args[1]));
            return {};
        }});
        if (order && order->outcome() == GatewayPurchaseOutcome::Ordered)
            model.accept = [&] { checkout.gateway(*order); };
        auto snapshot = world.financial;
        const auto funds = world.account.balance;
        dest.compose(page.state, page.address, model, page.now);
        paused = false;
        if (mode.empty()) {
            if (next) {
                tradeIn = std::move(next);
                quotes.swap(updated);
            }
            offset = dest.offset();
            deferredTradeIn.reset();
            financial = std::move(snapshot);
            account = funds;
        }
        return notice;
    }

    void showConfirmation(const Page &page, std::string mode) {
        panels.show(RemotePanels::Panel::Form, [&](ViewList &form) {
            render(form, page, selected, false, mode);
        });
        panel = std::move(mode);
    }

    void review(const Page &page, bool showPending) {
        const auto &world = *session.state();
        const auto price = quote(selected, world);
        if (price != quotes.at(selected - 1) || price > balance(world))
            throw std::runtime_error("Gateway quote is no longer available");
        if (showPending != hasPendingOrder(world))
            throw std::runtime_error("Gateway confirmation does not match the queued order");
        showConfirmation(page, showPending ? "pending" : "review");
        acceptedQuote = price;
    }

    bool wantsPendingConfirmation(const Page &page, const SessionGatewayPurchase &candidate) const {
        if (candidate.outcome() != GatewayPurchaseOutcome::Pending || !hasPendingOrder(candidate.state()))
            return false;
        std::vector<ScriptValue> args{page.state, std::string("purchase-pending"),
                                      session.state()->speed > 0, std::int64_t{0}};
        arguments(args);
        const auto [state, command] = handleView(source.content, target, args);
        if ((!state.empty() && state != page.state) ||
            (command && (command->name != "show-pending" || !command->argument.empty())))
            throw std::runtime_error("Invalid pending gateway purchase action");
        return command.has_value();
    }

    void finish(const Page &page, bool proceed) {
        std::optional<SessionGatewayPurchase> candidate;
        if (proceed)
            candidate.emplace(session.prepareGatewayPurchase(definition(selected).name, acceptedQuote, checkout.rules));
        if (candidate && wantsPendingConfirmation(page, *candidate)) {
            showConfirmation(page, "pending");
            return;
        }
        Notice notice;
        auto &sheet = panels.show(RemotePanels::Panel::List, [&](ViewList &list) {
            notice = render(list, page, selected, false, "", candidate ? &*candidate : nullptr);
        });
        panel.clear();
        if (notice) sheet.showError(notice->first, notice->second, page.now);
    }
};
} // namespace

std::unique_ptr<RemoteRows> RemoteRows::gatewayOffers(GameSession &session, ViewSource &view, const std::string &target,
                                                      RemotePanels &panels, RemoteActions checkout) {
    if (checkout.gateways.entries().empty()) checkout.gateways.load(view.resources);
    return std::make_unique<GatewayOffers>(session, view, target, panels, std::move(checkout));
}
} // namespace HackerElite
