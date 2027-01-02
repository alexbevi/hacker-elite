// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_rows.h"
#include "app/remote_computer.h"
#include "game/game_date_text.h"
#include <algorithm>
#include <charconv>

namespace HackerElite {
RemoteSnapshot::RemoteSnapshot(std::string_view source, RemoteOperation operation, GameSession &session,
                               const ContentSet &rules, const RemoteSnapshot *previous) {
    const auto &state = *session.state();
    if (source == "record" && operation == RemoteOperation::ReadRecords) {
        if (previous) {
            _rows = std::get<HostRecordView>(previous->_rows);
        } else {
            _entry.emplace(session.prepareHostRecords(rules));
            _rows = _entry->view();
        }
    } else if (source == "rankings" && operation == RemoteOperation::ReadRankings) {
        if (previous) {
            _rows = std::get<AgentRankings>(previous->_rows);
        } else {
            _pending.emplace(session.prepareRankings());
            _rows = _pending->standings();
        }
    } else if (source == "campaign.versions" && operation == RemoteOperation::ReadCampaignVersions &&
               state.hasCampaignVersionReport()) {
        auto &versions = std::get<Versions>(_rows);
        if (previous) {
            versions = std::get<Versions>(previous->_rows);
        } else {
            for (const auto &row : state.campaignVersionReport)
                versions.push_back({row.label, state.campaignProgramVersion(row.program)});
        }
    } else {
        throw std::invalid_argument("Snapshot unavailable for this operation");
    }
}

void RemoteSnapshot::commitEntry(GameSession &session, const ContentSet &rules) {
    if (_entry) {
        session.commitHostRecords(*_entry, rules);
        _entry.reset();
    }
    if (_pending) {
        session.commitRankings(*_pending);
        _pending.reset();
    }
}

void RemoteSnapshot::arguments(std::vector<ScriptValue> &args) const {
    if (const auto *record = std::get_if<HostRecordView>(&_rows)) {
        args.emplace_back(std::int64_t(record->ordinal()));
        args.emplace_back(std::int64_t(record->count()));
    }
}

RemoteSnapshot RemoteSnapshot::browse(GameSession &session, const std::string &argument) const {
    const auto *record = std::get_if<HostRecordView>(&_rows);
    std::size_t ordinal = 0;
    const auto end = argument.data() + argument.size();
    const auto parsed = std::from_chars(argument.data(), end, ordinal);
    if (!record || parsed.ec != std::errc{} || parsed.ptr != end || ordinal >= record->count())
        throw std::runtime_error("Invalid record ordinal");
    auto next = session.remoteHostRecord(ordinal);
    if (!next) throw std::runtime_error("Host record browse authority changed");
    return RemoteSnapshot(std::move(*next));
}

void RemoteSnapshot::commitRecord(GameSession &session, const ContentSet &rules, ViewList &list, std::uint32_t now) {
    auto *record = std::get_if<HostRecordView>(&_rows);
    if (!record) throw std::runtime_error("Expected a record snapshot");
    auto change = session.prepareHostRecordCommit(*record, rules);
    if (change.outcome() != RecordEditAccess::Allowed) {
        list.showFeedback(change.outcome() == RecordEditAccess::ProxyDenied ? "proxy" : "access", now);
        return;
    }
    auto accepted = change.view();
    list.draw();
    session.commitHostRecords(change, rules);
    *record = std::move(accepted);
}

ViewList::Model RemoteSnapshot::model(const ViewSource &view, const std::string &target, ViewList &list) const {
    if (const auto *record = std::get_if<HostRecordView>(&_rows)) return recordModel(*record, view, target, list);
    const auto *versions = std::get_if<Versions>(&_rows);
    auto model = versions ? versionsModel(*versions, view) : rankingsModel(std::get<AgentRankings>(_rows));
    model.layout = ViewList::Layout::Form;
    return model;
}

ViewList::Model RemoteSnapshot::recordModel(const HostRecordView &record, const ViewSource &view,
                                            const std::string &target, ViewList &list) {
    const auto &fields = record.fields();
    ViewList::Model model{
        int(fields.size()), false, false, [](int) { return false; },
        [&](int i, std::string_view format) {
            return view.content.viewText(target, view.locale, format, {{"value", fields.at(i - 1).value}});
        },
        [&](int i, std::string_view field) {
            if (field != "lines") throw std::runtime_error("Unknown record field measure");
            return fields.at(i - 1).lines;
        }};
    model.value = [&](int i, std::string_view field, int part) {
        if (field != "key" || part) throw std::runtime_error("Unknown record field property");
        return fields.at(i - 1).key;
    };
    model.layout = ViewList::Layout::Form;
    model.extra = {record.title(), record.isCompany(), std::int64_t(record.ordinal()), std::int64_t(record.count())};
    model.bindings.push_back(list.feedbackBinding());
    return model;
}

ViewList::Model RemoteSnapshot::versionsModel(const Versions &rows, const ViewSource &view) {
    ViewList::Model model{
        int(rows.size()), false, false, [](int) { return false; },
        [&rows, &view](int i, std::string_view field) {
            if (field != "label") throw std::runtime_error("Unknown program text field");
            return formatSessionTextSelection(view.content, view.locale, rows.at(i - 1).label);
        }};
    model.decimal = [&rows](int i, std::string_view field) {
        if (field != "version") throw std::runtime_error("Unknown program decimal field");
        return rows.at(i - 1).value;
    };
    return model;
}

ViewList::Model RemoteSnapshot::rankingsModel(const AgentRankings &standings) {
    const auto row = [&standings](int i) -> const AgentRankingRow & {
        return i ? standings.leaders.at(i - 1) : standings.outsidePlayer.value();
    };
    return {
        int(standings.leaders.size()), standings.outsidePlayer.has_value(), false,
        [row](int i) { return row(i).player; },
        [row](int i, std::string_view field) -> std::optional<CatalogSelection> {
            if (field != "handle") throw std::runtime_error("Unknown Rankings text field");
            return CatalogSelection{{row(i).handle, "en", false}, {}, {}};
        },
        [row](int i, std::string_view field) {
            if (field == "rank") return row(i).rank;
            if (field == "status") return row(i).status.value_or(-1);
            throw std::runtime_error("Unknown Rankings number field");
        }};
}

namespace {
class DeviceRows final : public RemoteRows {
public:
    DeviceRows(GameSession &game, const ViewSource &source, std::string screen, RemoteComputerKind kind)
        : session(game), view(source), target(std::move(screen)), site(remoteSiteName(kind)),
          editable(view.content.providers().contains("hacker-elite:security.device-toggle")) {
        const auto *security = session.securityComputer();
        if (!security) throw std::logic_error("Current remote computer has no security description");
        securitySlots = security->systems;
        if (kind == RemoteComputerKind::Uplink) return;
        const auto &world = *session.state();
        const auto *computer = world.findComputer(world.route.back());
        if (!computer) throw std::logic_error("Missing security computer");
        name = kind == RemoteComputerKind::Criminal ? computer->name : computer->company;
    }

    bool tracksHover() const override { return true; }
    Update update() const override { return Update::None; }
    void arguments(std::vector<ScriptValue> &) const override {}
    void compose(ViewList &list, std::string &state, const std::string &address, std::uint32_t now,
                 const ViewCommand *command) override {
        if (!command) return list.compose(state, address, securityModel(securitySlots, ""), now);
        if (command->name != "toggle") throw std::runtime_error("Invalid remote view action");
        const auto &argument = command->argument;
        if (!session.state()->speed || !editable) return;
        std::size_t index = 0;
        const auto end = argument.data() + argument.size();
        const auto parsed = std::from_chars(argument.data(), end, index);
        if (parsed.ec != std::errc{} || parsed.ptr != end || !index || index > securitySlots.size())
            throw std::runtime_error("Invalid security device index");

        const auto slot = index - 1;
        auto change = session.prepareSystemToggle(slot, securitySlots[slot]);
        auto next = securitySlots;
        if (change) {
            const auto &world = change->state();
            const auto *computer = world.findComputer(world.computerAddressAt(address));
            if (!computer) throw std::logic_error("Missing security computer");
            next[slot].enabled = computer->security.systems.at(slot).enabled;
        }
        auto model = securityModel(next, change ? "changed" : "denied");
        std::optional<std::pair<CatalogSelection, CatalogSelection>> alert;
        if (change) {
            model.accept = [&] {
                session.commitSecurity(*change);
                securitySlots.swap(next);
            };
        } else {
            using enum ScriptKind;
            model.bindings.push_back({"alert", {String, String}, Nil, [&](auto args) -> ScriptValue {
                if (alert) throw std::runtime_error("Duplicate device alert");
                const auto text = [&](const auto &key) {
                    return view.content.viewText(target, view.locale, std::get<std::string>(key));
                };
                alert.emplace(text(args[0]), text(args[1]));
                return {};
            }});
        }
        list.compose(state, address, model, now);
        if (alert) list.showError(alert->first, alert->second, now);
    }

private:
    GameSession &session;
    const ViewSource &view;
    std::string target, site, name;
    bool editable;
    std::vector<SecuritySystemState> securitySlots;

    ViewList::Model securityModel(const std::vector<SecuritySystemState> &systems, std::string outcome) const {
        ViewList::Model model{int(systems.size()), false, false, {}, {},
            [&systems](int i, std::string_view field) -> std::int64_t {
                const auto &system = systems.at(i - 1);
                if (field == "type") return system.type;
                if (field == "level") return system.level;
                if (field == "enabled") return system.enabled;
                if (field == "bypassed") return system.bypassed;
                throw std::runtime_error("Unknown device field");
            }};
        model.layout = ViewList::Layout::Form;
        model.extra = {site, name, editable, std::move(outcome)};
        return model;
    }
};

class NewsRows final : public RemoteRows {
public:
    NewsRows(const GameSession &session, const ViewSource &view) : _session(session), _view(view) {}
    void arguments(std::vector<ScriptValue> &args) const override;
    Update update() const override;
    void rejectRefresh(const ViewList &list) override;
    void compose(ViewList &list, std::string &state, const std::string &address, std::uint32_t now,
                 const ViewCommand *command) override;

private:
    int count() const;
    const GameSession &_session;
    const ViewSource &_view;
    using Snapshot = std::map<int, SessionNews>;
    Snapshot _visible;
    std::optional<Snapshot> _rejected;
    std::optional<SessionNews> _selected;
    int _observedCount = -1;

    CatalogSelection caption(const SessionNewsText &value) const;
    std::optional<CatalogSelection> cell(const SessionNews &story, std::string_view field) const;
};
} // namespace

RemoteBranch RemoteBranch::devices(GameSession &session, const ContentSet &content) {
    const auto site = connectedRemoteComputerKind(content, session, *session.state());
    if (!site) throw std::logic_error("Missing security computer");
    return {remoteSiteName(*site) + ".security", [&session, &content, kind = *site](const ViewSource &view, const ViewRoute &route) {
        if (route.collection != "devices" || connectedRemoteComputerKind(content, session, *session.state()) != kind)
            throw std::runtime_error("Expected devices for the connected computer");
        if (kind == RemoteComputerKind::Criminal && route.parent != "main")
            throw std::runtime_error("Unavailable parent menu");
        return std::make_unique<DeviceRows>(session, view, route.target, kind);
    }};
}

std::unique_ptr<RemoteRows> RemoteRows::open(std::string_view collection, RemoteOperation operation, GameSession &session,
                                             ViewSource &view, const std::string &target, RemotePanels &panels,
                                             std::optional<RemoteActions> checkout, SoundCommandQueue &sounds) {
    if (collection == "news" && operation == RemoteOperation::ReadNews)
        return std::make_unique<NewsRows>(session, view);
    if (collection == "missions" && operation == RemoteOperation::ListMissions && session.state()->missionBoard &&
        checkout && checkout->admit && session.usesGameplay(checkout->rules))
        return missionOffers(session, view, target, std::move(*checkout));
    if (collection == "gateways" && operation == RemoteOperation::ExchangeGateway &&
        checkout && checkout->gateway && session.hasGatewayExchangeAccess(checkout->rules))
        return gatewayOffers(session, view, target, panels, std::move(*checkout));
    if (collection == "hardware" && operation == RemoteOperation::PurchaseHardware &&
        checkout && checkout->hardware && session.hasHardwareMarketAccess(checkout->rules))
        return hardwareRows(session, view.content, std::move(*checkout));
    if (collection == "software" && operation == RemoteOperation::PurchaseSoftware &&
        checkout && checkout->software && session.usesGameplay(checkout->rules))
        return softwareOffers(session, view, target, std::move(*checkout), sounds);
    throw std::invalid_argument("Collection unavailable for this operation");
}

void NewsRows::arguments(std::vector<ScriptValue> &args) const {
    args.emplace_back(std::int64_t(count()));
}

int NewsRows::count() const {
    const auto &news = _session.state()->news;
    return news ? static_cast<int>(news->size()) : -1;
}

RemoteRows::Update NewsRows::update() const {
    if (count() != _observedCount) return Update::Refresh;
    const auto &news = _session.state()->news;
    const auto &observed = _rejected ? *_rejected : _visible;
    const bool changed = std::ranges::any_of(observed, [&](const auto &entry) {
        return news->at(entry.first - 1) != entry.second;
    });
    return changed ? Update::Refresh : Update::None;
}

void NewsRows::rejectRefresh(const ViewList &list) {
    _observedCount = count();
    auto &observed = _rejected.emplace();
    for (int index = list.offset() + 1; index <= _observedCount && list.slot(index); ++index)
        observed.emplace(index, _session.state()->news->at(index - 1));
}

CatalogSelection NewsRows::caption(const SessionNewsText &value) const {
    if (const auto *recipe = std::get_if<SessionText>(&value))
        return formatSessionTextSelection(_view.content, _view.locale, *recipe);
    return {{std::get<std::string>(value), _view.locale, false}, {}, {}};
}

std::optional<CatalogSelection> NewsRows::cell(const SessionNews &story, std::string_view field) const {
    if (field == "date")
        return _view.content.catalogs().format(_view.locale, "hacker-elite:calendar.short",
                                               gameDateArguments(GameDate(story.date).fields()));
    if (field == "headline") return caption(story.headline);
    if (field == "details") {
        if (!story.details) return {};
        return caption(*story.details);
    }
    throw std::runtime_error("Unknown report field");
}

void NewsRows::compose(ViewList &list, std::string &state, const std::string &address, std::uint32_t now,
                       const ViewCommand *command) {
    std::optional<SessionNews> choice;
    if (command) {
        if (command->name != "select") throw std::runtime_error("Unknown news command");
        const auto &selection = command->argument;
        int index = 0;
        const auto end = selection.data() + selection.size();
        const auto result = std::from_chars(selection.data(), end, index);
        if (result.ec != std::errc{} || result.ptr != end || !_visible.contains(index))
            throw std::runtime_error("Row is not visible");
        choice = _visible.at(index);
    }

    const auto &selected = choice ? choice : _selected;
    const auto &news = _session.state()->news;
    Snapshot displayed;
    const auto readRow = [&](int index) -> const SessionNews & {
        if (index == 0) {
            if (!selected) throw std::runtime_error("No selected row");
            return *selected;
        }
        return displayed.try_emplace(index, news->at(index - 1)).first->second;
    };
    ViewList::Model model{
        count(), bool(selected), bool(choice),
        [&](int index) { return selected && *selected == news->at(index - 1); },
        [&](int index, std::string_view field) { return cell(readRow(index), field); }};
    model.rowDate = [&](int index) { return readRow(index).date; };
    list.compose(state, address, model, now);
    if (choice) _selected = std::move(choice);
    _visible = std::move(displayed);
    _observedCount = model.count;
    _rejected.reset();
}
} // namespace HackerElite
