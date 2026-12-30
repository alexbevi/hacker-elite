// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_rows.h"
#include "app/view_audio.h"
#include "game/player_financial.h"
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

class SoftwareOffers final : public RemoteRows {
public:
    SoftwareOffers(GameSession &game, const ViewSource &view, const std::string &target,
                   RemoteActions checkout, SoundCommandQueue &sounds)
        : session(game), source(view), target(target), checkout(std::move(checkout)), sounds(sounds) {}

    bool stopsOnError() const override { return true; }

    void arguments(std::vector<ScriptValue> &args) const override {
        args.emplace_back(std::int64_t(session.softwareCatalogue().size()));
        args.emplace_back(std::int64_t(selected.index));
        args.emplace_back(std::int64_t(selected.version));
        args.emplace_back(std::int64_t(selected.index ? product(selected.index).versions.size() : 0));
    }

    Update update() const override {
        return inputs->matches(*session.state()) ? Update::None : Update::Refresh;
    }

    void rejectRefresh(const ViewList &) override {
        inputs.emplace(*session.state());
    }

    void compose(ViewList &list, std::string &state, const std::string &address, std::uint32_t now,
                 const ViewCommand *command) override {
        const bool changed = command && command->name == "inspect";
        Selection next = selected;
        if (changed) {
            next = choice(command->argument);
            if (!list.visible(next.index) && next.index != selected.index)
                throw std::runtime_error("Offer is not visible");
            (void)version(next.index, next);
        }
        auto purchase = command && !changed ? preparePurchase(*command, state) : std::nullopt;
        const auto &world = purchase ? *purchase->state() : *session.state();
        QuoteInputs facts(world);
        const auto balance = world.financial ? playerBalance(checkout.rules, world) : world.account.balance;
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
                if (inserted) price->second = session.softwarePrice(offer, item, world, checkout.rules, balance);
                if (index == next.index) next.price = price->second;
                return price->second;
            },
            {std::int64_t(balance), std::string(outcome)}};
        if (!inputs) model.bindings.push_back(ViewAudio::cache(sounds));
        if (purchase) model.bindings.push_back(ViewAudio::play(sounds));
        model.accept = [&] {
            sounds.preparePublication();
            if (purchase) checkout.software(*purchase);
        };
        list.compose(state, address, model, now);
        inputs = std::move(facts);
        selected = next;
        sounds.publish();
    }

private:
    GameSession &session;
    const ViewSource &source;
    const std::string &target;
    RemoteActions checkout;
    SoundCommandQueue &sounds;
    std::optional<QuoteInputs> inputs;
    Selection selected;

    const SoftwareProduct &product(int index) const { return session.softwareCatalogue().at(index - 1); }
    const SoftwareVersion &version(int index, const Selection &selection) const {
        return product(index).versions.at(index == selection.index ? selection.version - 1 : 0);
    }

    std::optional<SessionSoftwarePurchase> preparePurchase(const ViewCommand &command, std::string &state) const {
        if (command.name != "purchase" || !command.argument.empty())
            throw std::runtime_error("Unknown market command");
        if (!selected.index) throw std::runtime_error("Purchase requires a selected offer");
        const auto &offer = product(selected.index);
        const auto &item = version(selected.index, selected);
        if (session.softwarePrice(offer, item, *session.state(), checkout.rules) == selected.price)
            return session.prepareSoftwarePurchase(offer.id, item.version, checkout.rules);

        std::vector<ScriptValue> args{state, std::string("requote"), bool(session.state()->speed), std::int64_t(0)};
        arguments(args);
        auto refresh = handleView(source.content, target, args);
        if (refresh.command || refresh.state.empty()) throw std::runtime_error("Invalid price refresh");
        state = std::move(refresh.state);
        return {};
    }
};
} // namespace

std::unique_ptr<RemoteRows> RemoteRows::softwareOffers(GameSession &session, const ViewSource &view,
                                                       const std::string &target, RemoteActions checkout,
                                                       SoundCommandQueue &sounds) {
    return std::make_unique<SoftwareOffers>(session, view, target, std::move(checkout), sounds);
}
} // namespace HackerElite
