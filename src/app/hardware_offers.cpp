// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_rows.h"
#include "game/player_financial.h"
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

int offerIndex(std::string_view value) {
    int index = 0;
    const auto end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, index);
    if (parsed.ec != std::errc{} || parsed.ptr != end || index < 1)
        throw std::runtime_error("Invalid hardware offer index");
    return index;
}

class HardwareOffers final : public RemoteRows {
public:
    HardwareOffers(GameSession &game, const ContentSet &views, RemoteActions purchases, std::string name = {})
        : session(game), viewContent(views), checkout(std::move(purchases)), category(std::move(name)) {
        if (selector()) return;
        const auto kind = parseHardwareKind(category);
        const auto catalogue = hardwareOffers(checkout.rules);
        std::vector<bool> included(catalogue.size());
        const auto index = [&](const ScriptValue &value) {
            const auto row = std::get<std::int64_t>(value);
            if (row < 1 || std::uint64_t(row) > catalogue.size())
                throw std::runtime_error("Hardware offer row is outside the catalogue");
            return static_cast<std::size_t>(row - 1);
        };
        const std::array<ScriptValue, 2> facts{category, std::int64_t(catalogue.size())};
        using enum ScriptKind;
        auto policy = viewContent.activateView("hacker-elite:hardware-market-rows", {
            {"offer_category", {Integer}, String, [&](auto args) {
                return std::string(hardwareKindName(catalogue[index(args[0])].kind));
            }},
            {"include_offer", {Integer}, Nil, [&](auto args) -> ScriptValue {
                const auto row = index(args[0]);
                if (included[row] || catalogue[row].kind != kind)
                    throw std::runtime_error("Duplicate hardware offer or offer from another category");
                included[row] = true;
                offers.push_back(catalogue[row]);
                return {};
            }},
        });
        if (policy->invoke("select", facts) != ScriptValue{"rows"})
            throw std::runtime_error("Invalid hardware offer selection");
    }

    bool selector() const override { return category.empty(); }

    std::unique_ptr<RemoteRows> browse(const std::string &name) const override {
        if (selector() && name.empty()) throw std::runtime_error("Already on the selector");
        return std::make_unique<HardwareOffers>(session, viewContent, checkout, name);
    }

    std::string_view stateTransitionCommand() const override { return "inspect"; }

    void arguments(std::vector<ScriptValue> &args) const override {
        args.emplace_back(std::int64_t(offers.size()));
        args.emplace_back(std::int64_t(selected));
        args.emplace_back(category);
    }

    Update update() const override {
        const auto &world = *session.state();
        if (!selector() && (account != world.account.balance || financial != world.financial))
            return Update::Refresh;
        return Update::None;
    }

    void rejectRefresh(const ViewList &) override {
        const auto &world = *session.state();
        financial = world.financial;
        account = world.account.balance;
    }

    void compose(ViewList &list, std::string &state, const std::string &address, std::uint32_t now,
                 const ViewCommand *command) override {
        if (selector()) {
            if (command) throw std::runtime_error("Expected a hardware category");
            if (!list.registrations().empty()) return;
            const std::array<ScriptValue, 10> args{state, address, true, std::int64_t{0}, false, false,
                                                   category, std::int64_t{0}, std::int64_t{0}, std::string{}};
            if (list.composeCanvas(args, now) != "selector") throw std::runtime_error("Expected a hardware selector");
            return;
        }

        int choice = selected;
        const bool inspecting = command && command->name == "inspect";
        std::optional<SessionHardwarePurchase> order;
        if (inspecting) {
            choice = offerIndex(command->argument);
            if (!list.visible(choice)) throw std::runtime_error("Expected a visible hardware offer");
        } else if (command && command->name == "purchase") {
            if (!command->argument.empty()) choice = offerIndex(command->argument);
            if (!choice || (choice != selected && !list.visible(choice)))
                throw std::runtime_error("Purchase requires a visible or selected hardware offer");
            const auto &offer = offers.at(choice - 1);
            order.emplace(session.prepareHardwarePurchase(offer.kind, offer.amount, checkout.rules));
        } else if (command) {
            throw std::runtime_error("Invalid hardware view command");
        }

        const auto &world = order ? order->state() : *session.state();
        auto nextFinancial = world.financial;
        const auto nextAccount = world.account.balance;
        const auto balance = nextFinancial ? playerBalance(checkout.rules, world) : nextAccount;
        const auto amount = choice ? offers.at(choice - 1).amount : 0;
        ViewList::Model model{
            int(offers.size()), choice != 0, inspecting, [=](int index) { return index == choice; },
            [](int, std::string_view) -> std::optional<CatalogSelection> { throw std::runtime_error("Expected numeric cell"); },
            [&](int index, std::string_view field) {
                const auto &offer = offers.at(index - 1);
                if (field == "amount") return static_cast<int>(offer.amount);
                if (field == "price") return offer.price;
                throw std::runtime_error("Unknown hardware offer field");
            },
            {category, std::int64_t(amount), std::int64_t(balance), order ? outcomeName(order->outcome()) : ""}};
        if (order) model.accept = [&] { checkout.hardware(*order); };
        list.compose(state, address, model, now);
        financial = std::move(nextFinancial);
        account = nextAccount;
        selected = choice;
    }

private:
    GameSession &session;
    const ContentSet &viewContent;
    RemoteActions checkout;
    std::string category;
    std::vector<HardwareOrder> offers;
    int selected = 0;
    std::int32_t account = 0;
    std::optional<SessionFinancialWorld> financial;
};
} // namespace

std::unique_ptr<RemoteRows> RemoteRows::hardwareRows(GameSession &session, const ContentSet &views,
                                                     RemoteActions checkout) {
    return std::make_unique<HardwareOffers>(session, views, std::move(checkout));
}
} // namespace HackerElite
