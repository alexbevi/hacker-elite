// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/software_market_page.h"
#include "app/view_arguments.h"
#include "app/view_list.h"
#include "audio/resource_key.h"
#include "content/view_action.h"
#include "game/player_financial.h"
#include <algorithm>
#include <charconv>

namespace HackerElite {
namespace {
struct Selection {
    int index = 0, version = 0;
    std::optional<int> price;
};

Selection choice(std::string_view argument) {
    Selection result;
    const auto end = argument.data() + argument.size();
    const auto index = std::from_chars(argument.data(), end, result.index);
    if (index.ec != std::errc{} || index.ptr == end || *index.ptr != ':')
        throw std::runtime_error("Expected offer and version indices");
    const auto version = std::from_chars(index.ptr + 1, end, result.version);
    if (version.ec != std::errc{} || version.ptr != end || result.index < 1 || result.version < 1)
        throw std::runtime_error("Invalid offer or version index");
    return result;
}

struct QuoteInputs {
    int balance;
    std::vector<std::int32_t> memory;
    std::vector<std::string> upgrades;
    std::optional<SessionFinancialWorld> financial;

    explicit QuoteInputs(const SessionState &state)
        : balance(state.account.balance), memory(state.gateway.files.memory()), upgrades(state.gateway.upgrades),
          financial(state.financial) {}

    bool matches(const SessionState &state) const {
        return balance == state.account.balance && financial == state.financial &&
               upgrades == state.gateway.upgrades && memory == state.gateway.files.memory();
    }
};

std::string sample(const ScriptValue &value) {
    const auto &name = ViewArguments::string(value);
    if (!name.ends_with(".wav")) throw std::runtime_error("Expected a WAV sample");
    return Detail::audioResourceKey("sounds/" + name);
}
} // namespace

struct SoftwareMarketPage::State {
    ViewSource source;
    const ContentSet &rules;
    GameSession &session;
    ButtonManager &buttons;
    MessageBox &messages;
    SDL_Renderer &renderer;
    std::unique_ptr<ViewList> view;
    std::vector<std::string> route;
    RemotePrincipal principal;
    std::uint64_t revision, access;
    std::uint32_t now;
    SoundCommandQueue sounds;
    std::function<void(SessionSoftwarePurchase &)> publishPurchase;
    std::optional<std::string> error;
    std::optional<QuoteInputs> inputs;
    std::string page;
    Selection selected;
    bool started = false, failed = false, returning = false;

    State(SDL_Renderer &r, ViewSource s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, const ContentSet &simulation, std::function<void(SessionSoftwarePurchase &)> publication)
        : source(s), rules(simulation), session(game), buttons(b), messages(m), renderer(r),
          revision(game.revision()), access(game.remoteAccessEpoch()), now(time), publishPurchase(std::move(publication)) {
        const auto *state = game.state();
        if (!publishPurchase || !state || !state->bootComplete || !game.usesGameplay(s.content) ||
            !game.usesGameplay(rules) || !state->connected || state->route.size() < 2 ||
            !state->isInternalServices(state->route.back()) || !game.permitsRemote(RemoteOperation::PurchaseSoftware) ||
            !game.remotePrincipal())
            throw std::logic_error("Software market requires current Internal Services access");
        route = state->route;
        principal = *game.remotePrincipal();
    }
    bool current() const {
        const auto *state = session.state();
        const auto *active = session.remotePrincipal();
        return started && state && state->bootComplete && session.revision() == revision && state->connected &&
               state->route == route && session.remoteAccessEpoch() == access && active && *active == principal &&
               std::ranges::all_of(view->registrations(), [&](const auto &b) { return buttons.contains(b); });
    }
    void failure(const std::exception &why) {
        error = why.what();
        failed = true;
        sounds.discardStaged();
    }
    const SoftwareProduct &product(int index) const { return session.softwareCatalogue().at(index - 1); }
    const SoftwareVersion &version(int index, const Selection &selection) const {
        return product(index).versions.at(index == selection.index ? selection.version - 1 : 0);
    }
    void compose(std::string state, Selection next, bool changed = false, SessionSoftwarePurchase *purchase = nullptr) {
        if (state.empty() || state.size() > 256) throw std::runtime_error("Invalid market view state");
        const auto &world = purchase ? *purchase->state() : *session.state();
        QuoteInputs facts(world);
        const auto balance = world.financial ? playerBalance(rules, world) : world.account.balance;
        const auto outcome = purchase ? softwarePurchaseNames.at(static_cast<unsigned>(purchase->outcome())) : "";
        std::map<int, int> prices;
        ViewList::Model model{
            int(session.softwareCatalogue().size()), next.index != 0, changed,
            [&](int index) { return index == next.index; },
            [&](int index, std::string_view field) {
                if (!index) index = next.index;
                if (!index) throw std::runtime_error("No selected offer");
                const auto &offer = product(index);
                if (field == "name") return source.content.lookup(softwareMarketTarget, source.locale, offer.name);
                if (field == "description")
                    return source.content.lookup(softwareMarketTarget, source.locale, version(index, next).description);
                throw std::runtime_error("Unknown offer text field");
            },
            [&](int index, std::string_view field) {
                const auto &offer = product(index);
                const auto &item = version(index, next);
                if (field == "version") return item.version;
                if (field == "size") return offer.upgrade.empty() ? item.size : 0;
                if (field != "cost") throw std::runtime_error("Unknown offer number field");
                auto [price, inserted] = prices.try_emplace(index);
                if (inserted) price->second = session.softwarePrice(offer, item, world, rules, balance);
                if (index == next.index) next.price = price->second;
                return price->second;
            },
            {std::int64_t(balance), std::string(outcome)}};
        using enum ScriptKind;
        if (!started) {
            model.bindings.push_back({"cache", {String}, Nil, [this](auto args) -> ScriptValue {
                sounds.stage(CacheSound{sample(args[0])});
                return {};
            }});
        }
        if (purchase) {
            model.bindings.push_back({"play", {String, Integer}, Nil, [this](auto args) -> ScriptValue {
                sounds.stage(PlaySound{sample(args[0]), ViewArguments::number(args[1], 0, 100) / 100.f});
                return {};
            }});
        }
        model.accept = [&] {
            sounds.preparePublication();
            if (purchase) publishPurchase(*purchase);
        };
        view->compose(state, route.back(), model, now);
        inputs = std::move(facts);
        page = std::move(state);
        selected = next;
        sounds.publish();
    }
    ViewAction handle(const std::string &action, int value) const {
        const std::array<ScriptValue, 8> args{
            page, action, bool(session.state()->speed), std::int64_t(value), std::int64_t(session.softwareCatalogue().size()),
            std::int64_t(selected.index), std::int64_t(selected.version),
            std::int64_t(selected.index ? product(selected.index).versions.size() : 0)};
        return handleView(source.content, target, args);
    }
    void purchase() {
        if (!selected.index) throw std::runtime_error("Purchase requires a selected offer");
        const auto &offer = product(selected.index);
        const auto &item = version(selected.index, selected);
        if (session.softwarePrice(offer, item, *session.state(), rules) != selected.price) {
            auto refresh = handle("requote", 0);
            if (refresh.command) throw std::runtime_error("Cannot issue a command during a price refresh");
            compose(std::move(refresh.state), selected);
            return;
        }
        auto pending = session.prepareSoftwarePurchase(offer.id, item.version, rules);
        compose(page, selected, false, &pending);
    }
    bool dispatch(const std::string &action, int value) {
        if (!current() || messages.visible()) return false;
        try {
            auto [next, command] = handle(action, value);
            if (command && command->name == "close" && command->argument.empty()) {
                returning = true;
            } else if (failed || next.empty()) {
                return false;
            } else if (!command) {
                if (next != page) compose(std::move(next), selected);
            } else if (command->name == "inspect") {
                auto request = choice(command->argument);
                if (!view->visible(request.index) && request.index != selected.index)
                    throw std::runtime_error("Offer is not visible");
                (void)version(request.index, request);
                compose(page, request, true);
            } else if (command->name == "purchase" && command->argument.empty()) {
                purchase();
            } else {
                throw std::runtime_error("Unknown market command");
            }
        } catch (const std::exception &why) {
            failure(why);
        }
        return true;
    }
};

SoftwareMarketPage::SoftwareMarketPage(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons,
                                       MessageBox &messages, GameSession &session, std::uint32_t now, const ContentSet &rules,
                                       std::function<void(SessionSoftwarePurchase &)> publishPurchase)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now, rules, std::move(publishPurchase))) {
    ButtonManager::Replacement replacement(buttons, {});
    _state->view = std::make_unique<ViewList>(renderer, shared, buttons, messages, std::string(target),
        [weak = std::weak_ptr(_state)](const std::string &event, int value) {
            if (auto owner = weak.lock()) owner->dispatch(event, value);
        });
    _state->compose(shared.content.invokeView(target, "open", {}, {}), {});
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
SoftwareMarketPage::~SoftwareMarketPage() = default;
void SoftwareMarketPage::start() noexcept { _state->started = true; }
bool SoftwareMarketPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.current() || s.messages.visible()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer))) {
        if (event.key.key == SDLK_ESCAPE) return s.dispatch("escape", 0);
        if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) return s.dispatch("return", 0);
    }
    s.view->event(event);
    return false;
}
void SoftwareMarketPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.current() || s.failed) return;
    try {
        s.view->update(now);
        if (!s.inputs->matches(*s.session.state())) s.compose(s.page, s.selected);
    } catch (const std::exception &why) {
        s.failure(why);
    }
}
void SoftwareMarketPage::draw() {
    if (_state->current()) _state->view->draw();
}
bool SoftwareMarketPage::animating() const { return !_state->failed && _state->view->animating(); }
bool SoftwareMarketPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> SoftwareMarketPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<SoundCommand> SoftwareMarketPage::takeSoundCommands() { return _state->sounds.take(); }
std::vector<std::shared_ptr<Button>> SoftwareMarketPage::registrations() const { return _state->view->registrations(); }
} // namespace HackerElite
