// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_rows.h"
#include "app/view_arguments.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <utility>

namespace HackerElite {
namespace {
class MissionOffers final : public RemoteRows, public WorldRows {
    struct Page {
        ViewList &list;
        std::string &state;
        const std::string &address;
        std::uint32_t now;
    };

public:
    MissionOffers(GameSession &game, const ViewSource &view, std::string screen, RemoteActions actions)
        : session(game), source(view), target(std::move(screen)), rules(actions.rules), admit(std::move(actions.admit)) {}

    WorldRows *world() override { return this; }
    bool available() const override { return session.state()->missionBoard.has_value(); }
    bool tracksHover() const override { return true; }

    void pointer(bool down) override {
        held = down;
        if (held) stalePress = false;
    }

    void arguments(std::vector<ScriptValue> &args) const override {
        args.emplace_back(std::int64_t(session.state()->missionBoard->offers.size()));
        args.emplace_back(selected.has_value());
    }

    Update update() const override {
        return changed(*session.state()) ? Update::Redraw : Update::None;
    }

    void publishWorld(ViewList &list, std::string &state, const std::string &address, std::uint32_t now,
                      const SessionState &preview, const std::function<void()> &publish) override {
        if (!preview.missionBoard) throw std::logic_error("World update removed the active mission board");
        if (!changed(preview)) return publish();
        render({list, state, address, now}, preview, selected, false, {}, {}, publish);
    }

    std::optional<RemoteContact> takeContact() override {
        auto request = std::move(contact);
        contact.reset();
        if (!request || request->id != selected || !session.state() || !available() || changed(*session.state()))
            return {};
        return request;
    }

    void compose(ViewList &list, std::string &state, const std::string &address, std::uint32_t now,
                 const ViewCommand *command) override {
        const Page page{list, state, address, now};
        const auto &world = *session.state();
        if (!command || changed(world)) return render(page, world, selected, false);
        if (command->name == "inspect") {
            if (stalePress) return;
            const auto &arg = command->argument;
            const auto *end = arg.data() + arg.size();
            int index = 0;
            const auto parsed = std::from_chars(arg.data(), end, index);
            if (parsed.ec != std::errc{} || parsed.ptr != end || !list.visible(index))
                throw std::runtime_error("Invalid mission row");
            return render(page, world, bank.offers.at(index - 1).mission.id, true);
        }

        if (!selected || !command->argument.empty()) throw std::runtime_error("Expected a selected mission");
        if (command->name == "accept") {
            auto pending = session.prepareMissionAdmission(*selected, rules);
            const auto outcome = pending.outcome();
            render(page, pending.state(), selected, false, "accept", std::string(missionAdmissionName(outcome)), [&] {
                if (outcome != MissionAdmissionOutcome::Unsupported) admit(pending);
            });
        } else if (command->name == "contact") {
            auto start = session.prepareMissionContact(*selected, rules);
            const auto outcome = start.outcome();
            if (outcome == MissionContactOutcome::Eligible || outcome == MissionContactOutcome::CriminalRefusal)
                contact.emplace(*selected, std::move(start));
            else
                render(page, world, selected, false, "contact", std::string(missionContactName(outcome)));
        } else {
            throw std::runtime_error("Invalid mission board command");
        }
    }

private:
    GameSession &session;
    const ViewSource &source;
    std::string target;
    const ContentSet &rules;
    std::function<void(SessionMissionAdmission &)> admit;
    SessionMissionBoard bank;
    unsigned rank = 0;
    std::optional<std::uint32_t> selected;
    std::optional<RemoteContact> contact;
    bool selectedVisible = false, held = false, stalePress = false;

    bool changed(const SessionState &world) const {
        return rank != world.uplinkRating || bank != *world.missionBoard;
    }

    void render(const Page &page, const SessionState &world, std::optional<std::uint32_t> id, bool inspect,
                std::string operation = {}, std::string outcome = {}, std::function<void()> publish = {}) {
        auto snapshot = *world.missionBoard;
        const auto rating = world.uplinkRating;
        const auto &offers = snapshot.offers;
        const auto chosen = std::ranges::find_if(offers, [&](const auto &offer) { return offer.mission.id == id; });
        if (chosen == offers.end()) id.reset();
        const bool replaced = changed(world);
        auto next = page.state;
        if (!page.list.registrations().empty() && (replaced || operation == "accept")) {
            const std::array<ScriptValue, 6> args{page.state, std::string("refresh"), bool(world.speed),
                                                  std::int64_t{0}, std::int64_t(offers.size()), id.has_value()};
            auto refresh = handleView(source.content, target, args);
            if (refresh.state.empty() || refresh.command) throw std::runtime_error("Invalid board refresh");
            next = std::move(refresh.state);
        }

        std::map<std::uint32_t, bool> visibility;
        const auto visible = [&](const SessionMissionOffer &offer) {
            const auto key = offer.mission.id;
            auto [entry, fresh] = visibility.try_emplace(key);
            if (fresh) entry->second = session.missionOfferVisible(key, &world);
            return entry->second;
        };
        const bool readable = id && visible(*chosen);
        const bool detailsChanged = inspect || (id && readable != selectedVisible && operation.empty());
        ViewList::Model model{
            int(offers.size()), id.has_value(), detailsChanged, [&](int row) { return offers.at(row - 1).mission.id == id; },
            [&](int row, std::string_view field) -> std::optional<CatalogSelection> {
                if (row == 0 ? field != "details" || !id : field != "subject")
                    throw std::runtime_error("Invalid mission text field");
                const auto &offer = row ? offers.at(row - 1) : *chosen;
                if (!visible(offer)) return {};
                const auto &value = row ? offer.mission.description : offer.publicDetails;
                return formatSessionTextSelection(source.content, source.locale, value);
            },
            [&](int row, std::string_view field) -> std::int64_t {
                const auto &offer = offers.at(row - 1);
                if (field == "minimum") return visible(offer) ? offer.minimumRating : -1;
                if (field == "date" && visible(offer)) return offer.date;
                throw std::runtime_error("Unavailable mission field");
            },
            {std::int64_t(rating), operation, outcome}};
        std::optional<std::pair<CatalogSelection, CatalogSelection>> notice;
        using enum ScriptKind;
        model.bindings.push_back({"alert", {String, String}, Nil, [&](auto args) -> ScriptValue {
            if (notice || outcome != "unsupported") throw std::runtime_error("Unexpected mission alert");
            const auto text = [&](const auto &arg) {
                return source.content.viewText(target, source.locale, ViewArguments::string(arg));
            };
            notice.emplace(text(args[0]), text(args[1]));
            return {};
        }});
        model.resetPanel = (selected && !id) || (selectedVisible && !readable);
        model.accept = std::move(publish);
        page.list.compose(next, page.address, model, page.now);
        if (held && replaced) stalePress = true;
        bank = std::move(snapshot);
        rank = rating;
        selected = id;
        selectedVisible = readable;
        page.state = std::move(next);
        if (notice) page.list.showError(notice->first, notice->second, page.now);
    }
};
} // namespace

std::unique_ptr<RemoteRows> RemoteRows::missionOffers(GameSession &session, const ViewSource &view,
                                                      const std::string &target, RemoteActions actions) {
    return std::make_unique<MissionOffers>(session, view, target, std::move(actions));
}
} // namespace HackerElite
