// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/hardware_market_page.h"
#include "app/view_list.h"
#include "content/view_action.h"
#include "game/player_financial.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <utility>

namespace HackerElite {
namespace {
std::string outcomeName(HardwarePurchaseOutcome outcome) {
    switch (outcome) {
    case HardwarePurchaseOutcome::Ordered: return "ordered";
    case HardwarePurchaseOutcome::Credits: return "credits";
    case HardwarePurchaseOutcome::Capacity: return "capacity";
    case HardwarePurchaseOutcome::Denied: return "denied";
    case HardwarePurchaseOutcome::SecuritySlot: return "security-slot";
    case HardwarePurchaseOutcome::DriverSpace: return "driver-space";
    }
    throw std::logic_error("Unknown hardware order result");
}
}

struct HardwareMarketPage::State : std::enable_shared_from_this<State> {
    struct Sales {
        ViewList view;
        std::string category;
        std::vector<HardwareOrder> offers;
        int selected = 0;
        std::int32_t balance = 0;
        std::optional<SessionFinancialWorld> financial{};

        Sales(State &owner, const std::string &name)
            : view(owner.renderer, owner.source, owner.buttons, owner.messages, std::string(target),
                   [weak = owner.weak_from_this()](const auto &action, int index) {
                       if (auto page = weak.lock()) page->dispatch(action, index);
                   }, owner.hover()),
              category(name), offers(hardwareOffers(owner.rules)) {
            const auto kind = parseHardwareKind(category);
            std::erase_if(offers, [&](const auto &offer) { return offer.kind != kind; });
        }
    };

    SDL_Renderer &renderer;
    ViewSource source;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    const ContentSet &rules;
    std::function<void(SessionHardwarePurchase &)> publish;
    const std::uint64_t revision, access;
    RemotePrincipal principal;
    std::vector<std::string> route;
    std::unique_ptr<ViewCanvas> selector;
    std::shared_ptr<Sales> sales;
    std::optional<std::string> error;
    std::string page;
    std::uint32_t now;
    bool started = false, returning = false;

    State(SDL_Renderer &r, ViewSource s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, const ContentSet &simulation, std::function<void(SessionHardwarePurchase &)> publication)
        : renderer(r), source(s), buttons(b), messages(m), session(game), rules(simulation), publish(std::move(publication)),
          revision(game.revision()), access(game.remoteAccessEpoch()), now(time) {
        if (!publish || !game.hasHardwareMarketAccess(rules) || !game.usesGameplay(source.content) || !game.remotePrincipal())
            throw std::logic_error("Hardware market requires current Internal Services access");
        principal = *game.remotePrincipal();
        route = game.state()->route;
    }

    const auto &controls() const {
        return sales ? sales->view.registrations() : selector->registrations();
    }

    bool current() const {
        const auto *state = session.state();
        const auto *active = session.remotePrincipal();
        return started && !returning && state && state->bootComplete && session.revision() == revision && state->connected &&
               state->route == route && session.remoteAccessEpoch() == access && active && *active == principal &&
               std::ranges::all_of(controls(), [&](const auto &button) { return buttons.contains(button); });
    }

    std::string initial() const {
        auto state = source.content.invokeView(target, "open", {}, {});
        if (state.empty() || state.size() > 256) throw std::runtime_error("Invalid hardware view state");
        return state;
    }

    Button::Callback hover() {
        return [weak = weak_from_this()](Button &button) {
            if (auto owner = weak.lock(); owner && owner->current()) {
                auto active = owner->buttons.get(button.id());
                if (active.get() == &button) owner->buttons.hover(active, owner->now);
            }
        };
    }

    void open() {
        page = initial();
        selector = std::make_unique<ViewCanvas>(renderer, source, buttons, messages, std::string(target), now,
            [weak = weak_from_this(), move = hover()](const auto &button, std::string action) {
                button->on(PointerAction::Up, [weak, action = std::move(action)](Button &b) {
                    if (auto owner = weak.lock(); owner && owner->buttons.get(b.id()).get() == &b)
                        owner->dispatch(action, 0);
                });
                button->on(PointerAction::Move, move);
            });
        const std::array<ScriptValue, 10> args{page, route.back(), true, std::int64_t{0}, false, false,
                                             std::string{}, std::int64_t{0}, std::int64_t{0}, std::string{}};
        if (source.content.invokeView(target, "compose", args, selector->bindings()) != "selector")
            throw std::runtime_error("Expected a hardware selector");
        selector->draw(true);
        selector->draw();
    }

    void compose(Sales &list, std::string state, int selected, bool changed = false, SessionHardwarePurchase *order = nullptr) {
        const auto &world = order ? order->state() : *session.state();
        auto financial = world.financial;
        const auto balance = financial ? playerBalance(rules, world) : world.account.balance;
        const auto account = world.account.balance;
        const auto amount = selected ? list.offers.at(selected - 1).amount : 0;
        ViewList::Model model{
            int(list.offers.size()), selected != 0, changed, [=](int index) { return index == selected; },
            [](int, std::string_view) -> std::optional<CatalogSelection> { throw std::runtime_error("Expected numeric cell"); },
            [&](int index, std::string_view field) {
                const auto &offer = list.offers.at(index - 1);
                if (field == "amount") return static_cast<int>(offer.amount);
                if (field == "price") return offer.price;
                throw std::runtime_error("Unknown hardware offer field");
            },
            {list.category, std::int64_t(amount), std::int64_t(balance), order ? outcomeName(order->outcome()) : ""}};
        if (order) model.accept = [&] { publish(*order); };
        list.view.compose(state, route.back(), model, now);
        list.financial = std::move(financial);
        list.balance = account;
        list.selected = selected;
        page = std::move(state);
    }

    void browse(const std::string &category) {
        ButtonManager::Replacement replacement(buttons, controls());
        auto state = initial();
        if (category.empty()) {
            if (!sales) throw std::runtime_error("Already on the selector");
            replacement.attach(selector->registrations());
            selector->draw();
            sales.reset();
            page = std::move(state);
        } else {
            auto next = std::make_shared<Sales>(*this, category);
            compose(*next, std::move(state), 0);
            sales = std::move(next);
        }
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }

    bool dispatch(const std::string &action, int value) {
        if (!current() || messages.visible()) return false;
        try {
            const std::array<ScriptValue, 7> args{page, action, bool(session.state()->speed), std::int64_t(value),
                std::int64_t(sales ? sales->offers.size() : 0), std::int64_t(sales ? sales->selected : 0),
                sales ? sales->category : ""};
            auto [next, command] = handleView(source.content, target, args);
            if (next.empty()) return false;
            if (!command) {
                if (next != page && sales) compose(*sales, std::move(next), sales->selected);
                else page = std::move(next);
            } else if (command->name == "close" && command->argument.empty()) {
                returning = true;
            } else if (command->name == "browse") {
                browse(command->argument);
            } else if (sales && command->name == "inspect") {
                int index = 0;
                const auto &id = command->argument;
                const auto parsed = std::from_chars(id.data(), id.data() + id.size(), index);
                if (parsed.ec != std::errc{} || parsed.ptr != id.data() + id.size() || !sales->view.visible(index))
                    throw std::runtime_error("Expected a visible hardware offer");
                compose(*sales, page, index, true);
            } else if (sales && sales->selected && command->name == "purchase" && command->argument.empty() && !error) {
                const auto &offer = sales->offers.at(sales->selected - 1);
                auto order = session.prepareHardwarePurchase(offer.kind, offer.amount, rules);
                compose(*sales, page, sales->selected, false, &order);
            } else {
                throw std::runtime_error("Invalid hardware view command");
            }
        } catch (const std::exception &why) {
            error = why.what();
        }
        return true;
    }
};

HardwareMarketPage::HardwareMarketPage(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons,
        MessageBox &messages, GameSession &session, std::uint32_t now, const ContentSet &rules,
        std::function<void(SessionHardwarePurchase &)> publish)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now, rules, std::move(publish))) {
    _state->open();
}
void HardwareMarketPage::start() noexcept { _state->started = true; }
bool HardwareMarketPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.current() || s.messages.visible()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat && event.key.key == SDLK_ESCAPE &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer)))
        return s.dispatch("escape", 0);
    if (auto sales = s.sales) sales->view.event(event);
    return false;
}
void HardwareMarketPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.current()) return;
    try {
        if (!s.sales) return s.selector->update(now);
        s.sales->view.update(now);
        const auto &world = *s.session.state();
        if (s.sales->balance != world.account.balance || s.sales->financial != world.financial)
            s.compose(*s.sales, s.page, s.sales->selected);
    } catch (const std::exception &why) {
        s.error = why.what();
    }
}
void HardwareMarketPage::draw() {
    if (!_state->current()) return;
    if (_state->sales) _state->sales->view.draw();
    else _state->selector->draw();
}
bool HardwareMarketPage::animating() const {
    return _state->sales ? _state->sales->view.animating() : _state->selector->animating(_state->now);
}
bool HardwareMarketPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> HardwareMarketPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> HardwareMarketPage::registrations() const { return _state->controls(); }
} // namespace HackerElite
