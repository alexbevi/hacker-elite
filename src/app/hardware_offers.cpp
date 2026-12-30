// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_rows.h"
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

class HardwareOffers final : public RemoteRows {
public:
    HardwareOffers(GameSession &game, RemoteActions purchases, std::string name = {})
        : session(game), checkout(std::move(purchases)), category(std::move(name)) {
        if (selector()) return;
        const auto kind = parseHardwareKind(category);
        offers = hardwareOffers(checkout.rules);
        std::erase_if(offers, [&](const auto &offer) { return offer.kind != kind; });
    }

    bool selector() const override { return category.empty(); }

    std::unique_ptr<RemoteRows> browse(const std::string &name) const override {
        if (selector() && name.empty()) throw std::runtime_error("Already on the selector");
        return std::make_unique<HardwareOffers>(session, checkout, name);
    }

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
            const auto &id = command->argument;
            const auto parsed = std::from_chars(id.data(), id.data() + id.size(), choice);
            if (parsed.ec != std::errc{} || parsed.ptr != id.data() + id.size() || !list.visible(choice))
                throw std::runtime_error("Expected a visible hardware offer");
        } else if (command && selected && command->name == "purchase" && command->argument.empty()) {
            const auto &offer = offers.at(selected - 1);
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
    RemoteActions checkout;
    std::string category;
    std::vector<HardwareOrder> offers;
    int selected = 0;
    std::int32_t account = 0;
    std::optional<SessionFinancialWorld> financial;
};
} // namespace

std::unique_ptr<RemoteRows> RemoteRows::hardwareRows(GameSession &session, RemoteActions checkout) {
    return std::make_unique<HardwareOffers>(session, std::move(checkout));
}
} // namespace HackerElite
