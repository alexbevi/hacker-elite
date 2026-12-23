// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/gateway_catalogue_page.h"
#include "app/view_arguments.h"
#include "app/view_list.h"
#include "content/view_action.h"
#include "game/gateway_catalogue.h"
#include "game/player_financial.h"
#include "i18n/utf8.h"

#include <algorithm>
#include <array>
#include <charconv>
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
CatalogSelection authored(const std::string &bytes) {
    return {{legacyResourceText(bytes), "en", false}, {}, {}};
}
}

struct GatewayCataloguePage::State : std::enable_shared_from_this<State> {
    struct Entry {
        CatalogSelection name, description;
    };
    SDL_Renderer &renderer;
    ViewSource source;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    const ContentSet &rules;
    Purchase purchase;
    GatewayCatalogue catalogue;
    std::vector<Entry> entries;
    std::vector<int> quotes;
    std::string currentGateway;
    std::optional<SessionFinancialWorld> financial;
    int account = 0;
    std::vector<std::string> route;
    RemotePrincipal principal;
    AgentRegistration registration;
    const std::uint64_t revision, access;
    std::uint32_t now;
    std::unique_ptr<ViewList> sheet, confirmation;
    int selected = 0;
    std::optional<int> acceptedQuote;
    std::string page;
    std::optional<std::string> error;
    bool started = false, returning = false, suspended = false;

    State(SDL_Renderer &r, ViewSource s, ButtonManager &b, MessageBox &m, GameSession &game, std::uint32_t time,
          const ContentSet &simulation, const GatewayDefinitions &definitions, Purchase submit)
        : renderer(r), source(s), buttons(b), messages(m), session(game), rules(simulation), purchase(std::move(submit)),
          catalogue(rules, definitions), revision(game.revision()), access(game.remoteAccessEpoch()), now(time) {
        if (!purchase || !game.hasGatewayExchangeAccess(rules) || !game.usesGameplay(s.content) || !game.remotePrincipal())
            throw std::logic_error("Gateway catalogue requires current Internal Services access");
        const auto &world = *game.state();
        principal = *game.remotePrincipal();
        route = world.route;
        registration = world.profile.registration;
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
            if (!selected && model.name == world.gateway.definition) selected = int(entries.size());
            const auto measured = [](const CatalogSelection &text) {
                return (!text.provider.empty() && text.provider != "hacker-elite") || text.message.locale != "en" ||
                       std::ranges::any_of(text.message.text, [](unsigned char c) { return c >= 128; });
            };
            source.localized = source.localized || measured(entries.back().name) || measured(entries.back().description);
        }
        page = source.content.invokeView(target, "open", {}, {});
        if (page.empty() || page.size() > 256) throw std::runtime_error("Invalid gateway view state");
    }

    ViewList &view() const { return confirmation ? *confirmation : *sheet; }

    bool current() const {
        const auto *world = session.state();
        const auto *active = session.remotePrincipal();
        return started && world && world->bootComplete && world->connected && session.revision() == revision &&
               session.remoteAccessEpoch() == access && world->route == route &&
               world->profile.registration == registration && active && *active == principal &&
               std::ranges::all_of(view().registrations(), [&](const auto &button) { return buttons.contains(button); });
    }

    std::unique_ptr<ViewList> makeView() {
        return std::make_unique<ViewList>(renderer, source, buttons, messages, std::string(target),
            [weak = weak_from_this()](const auto &action, int value) {
                if (auto owner = weak.lock()) owner->dispatch(action, value);
            }, [weak = weak_from_this()](Button &button) {
                if (auto owner = weak.lock(); owner && owner->current() && !owner->messages.visible())
                    owner->buttons.hover(owner->buttons.get(button.id()), owner->now);
            });
    }

    int balance(const SessionState &world) const {
        return world.financial && world.financial->playerAccounts ? playerBalance(rules, world) : world.account.balance;
    }
    const GatewayDefinition &definition(int index) const {
        return catalogue.definition(catalogue.offers().at(index - 1).definitionIndex);
    }
    int quote(int index, const SessionState &world) {
        return catalogue.quote(index - 1, world.gateway.definition, world.gateway.snapshot ? &*world.gateway.snapshot : nullptr);
    }
    using Notice = std::optional<std::pair<CatalogSelection, CatalogSelection>>;
    Notice compose(ViewList &dest, const std::string &state, int index, bool changed, std::string mode,
                   SessionGatewayPurchase *order = nullptr) {
        const auto &world = order ? order->state() : *session.state();
        auto gatewayName = world.gateway.definition;
        const bool refresh = gatewayName != currentGateway;
        std::vector<int> updated;
        if (refresh) {
            for (int i = 1; i <= int(entries.size()); ++i) updated.push_back(quote(i, world));
        }
        const auto &prices = refresh ? updated : quotes;
        const auto *pending = pendingGatewayExchange(world);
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
            {mode, std::int64_t(baseOffset), std::int64_t(balance(world)), outcome}};
        model.layout = mode.empty() ? ViewList::Layout::Sheet : ViewList::Layout::Form;
        model.image = [&](std::string_view field) {
            if (field == "thumbnail" && index) return definition(index).thumbnailPath();
            if (field == "first") return catalogue.definition(0).thumbnailPath();
            throw std::runtime_error("Unknown gateway image");
        };
        Notice notice;
        using enum ScriptKind;
        model.bindings.push_back({"alert", {String, String}, Nil, [&](auto args) -> ScriptValue {
            if (notice || !order || outcome == "ordered") throw std::runtime_error("Unexpected exchange alert");
            const auto text = [&](const auto &arg) {
                return source.content.viewText(target, source.locale, ViewArguments::string(arg));
            };
            notice.emplace(text(args[0]), text(args[1]));
            return {};
        }});
        if (order && order->outcome() == GatewayPurchaseOutcome::Ordered)
            model.accept = [&] { purchase(*order); };
        auto snapshot = world.financial;
        const auto funds = world.account.balance;
        dest.compose(state, route.back(), model, now);
        suspended = false;
        if (mode.empty()) {
            if (refresh) {
                currentGateway.swap(gatewayName);
                quotes.swap(updated);
            }
            financial = std::move(snapshot);
            account = funds;
        }
        return notice;
    }

    void review() {
        const auto &world = *session.state();
        const auto price = quote(selected, world);
        if (price != quotes.at(selected - 1) || price > balance(world))
            throw std::runtime_error("Gateway quote is no longer available");
        const bool pending = pendingGatewayExchange(world);
        ButtonManager::Replacement replacement(buttons, sheet->registrations());
        auto next = makeView();
        compose(*next, page, selected, false, pending ? "pending" : "review");
        confirmation = std::move(next);
        if (!pending) acceptedQuote = price;
        replacement.commit();
    }

    void finish(bool proceed) {
        std::optional<SessionGatewayPurchase> candidate;
        if (proceed)
            candidate.emplace(session.prepareGatewayPurchase(definition(selected).name, acceptedQuote.value(), rules));
        ButtonManager::Replacement replacement(buttons, confirmation->registrations());
        replacement.attach(sheet->registrations());
        const auto notice = compose(*sheet, page, selected, false, "", candidate ? &*candidate : nullptr);
        confirmation.reset();
        acceptedQuote.reset();
        replacement.commit();
        if (notice) messages.showError(notice->first, notice->second, now);
        if (candidate && candidate->outcome() == GatewayPurchaseOutcome::Pending) review();
    }

    bool dispatch(const std::string &action, int value) {
        if (!current() || messages.visible() || returning) return false;
        try {
            const auto &world = *session.state();
            const std::array<ScriptValue, 10> args{page, action, world.speed > 0, std::int64_t(value),
                std::int64_t(entries.size()), std::int64_t(selected), std::int64_t(sheet->offset()),
                std::int64_t(selected ? quotes.at(selected - 1) : 0), std::int64_t(balance(world)),
                confirmation ? (acceptedQuote ? "review" : "pending") : ""};
            auto [next, command] = handleView(source.content, target, args);
            if (next.empty()) return false;
            if (command && command->name == "close" && command->argument.empty()) {
                returning = true;
                return true;
            }
            if (!catalogue.checkActive() || !session.hasGatewayExchangeAccess(rules))
                throw std::runtime_error("Gateway catalogue permission was denied");
            if (!command && next == page) return true;
            if (!command && !confirmation) {
                compose(*sheet, next, selected, false, "");
                page = std::move(next);
                baseOffset = sheet->offset();
            } else if (!command) {
                throw std::runtime_error("Unexpected confirmation state change");
            } else if (!confirmation && command->name == "inspect") {
                const auto &arg = command->argument;
                int index = 0;
                const auto end = arg.data() + arg.size();
                const auto parsed = std::from_chars(arg.data(), end, index);
                if (parsed.ec != std::errc{} || parsed.ptr != end || !sheet->slot(index))
                    throw std::runtime_error("Expected a visible gateway slot");
                if (index > int(entries.size())) index = 0;
                compose(*sheet, page, index, true, "");
                selected = index;
            } else if (!confirmation && selected && command->name == "review" && command->argument.empty()) {
                review();
            } else if (confirmation && command->argument.empty() &&
                       (command->name == "cancel" || (acceptedQuote && command->name == "purchase"))) {
                finish(command->name == "purchase");
            } else {
                throw std::runtime_error("Invalid gateway view command");
            }
        } catch (const std::exception &why) {
            error = why.what();
        }
        return true;
    }
};

GatewayCataloguePage::GatewayCataloguePage(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
        MessageBox &messages, GameSession &session, std::uint32_t now, const ContentSet &rules,
        const GatewayDefinitions &definitions, Purchase purchase)
    : _state(std::make_shared<State>(renderer, source, buttons, messages, session, now, rules, definitions, std::move(purchase))) {
    auto &s = *_state;
    s.sheet = s.makeView();
    s.compose(*s.sheet, s.page, s.selected, true, "");
}
GatewayCataloguePage::~GatewayCataloguePage() = default;
void GatewayCataloguePage::start() noexcept { _state->started = true; }
bool GatewayCataloguePage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.current() || s.messages.visible()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer))) {
        if (event.key.key == SDLK_ESCAPE) return s.dispatch("escape", 0);
        if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) return s.dispatch("return", 0);
    }
    if (!s.confirmation) s.sheet->event(event);
    return false;
}
void GatewayCataloguePage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.current() || s.suspended || !s.catalogue.checkActive()) return;
    try {
        s.view().update(now);
        const auto &world = *s.session.state();
        if (!s.confirmation && (s.account != world.account.balance || s.financial != world.financial ||
                                s.currentGateway != world.gateway.definition))
            s.compose(*s.sheet, s.page, s.selected, false, "");
    } catch (const std::exception &why) {
        s.error = why.what();
        s.suspended = true;
    }
}
void GatewayCataloguePage::draw() { if (_state->current()) _state->view().draw(); }
bool GatewayCataloguePage::animating() const { return !_state->suspended && _state->view().animating(); }
bool GatewayCataloguePage::takeMenuRequest() {
    return std::exchange(_state->returning, false) && _state->current() && !_state->messages.visible();
}
std::optional<std::string> GatewayCataloguePage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> GatewayCataloguePage::registrations() const { return _state->view().registrations(); }
} // namespace HackerElite
