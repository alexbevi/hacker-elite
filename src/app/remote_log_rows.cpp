// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_log_rows.h"
#include "app/remote_computer.h"
#include "app/view_arguments.h"
#include "ui/access_log_rows.h"
#include <algorithm>

namespace HackerElite {
RemoteLogRows::RemoteLogRows(GameSession &game, ViewSource source, RemoteOperation operation,
                             const SessionAuthentication *pending, const RetainedLanMenuChoice *choice)
    : _session(game), _source(std::move(source)) {
    if (operation == RemoteOperation::ReadBankStatement) {
        if (choice) throw std::logic_error("A retained LAN menu cannot open a bank statement");
        auto snapshot = game.remoteBankStatement();
        if (!snapshot) throw std::logic_error("Statement requires an authenticated account");
        _address = snapshot->reference.bank;
        _title = std::move(snapshot->company);
        _account = snapshot->reference;
        _site = "statement";
        _logs = std::move(snapshot->logs);
    } else {
        auto snapshot = game.remoteComputerLogs(pending, choice);
        if (!snapshot) throw std::logic_error("Logs require an authenticated computer bank");
        _address = std::move(snapshot->address);
        _title = std::move(snapshot->title);
        const auto kind = connectedRemoteComputerKind(game, *game.state());
        if (kind == RemoteComputerKind::CompanyInternal || kind == RemoteComputerKind::Mainframe)
            _title = game.state()->findComputer(_address)->company;
        if (game.lanLogServerPage()) _site = "lan-log";
        else if (game.lanMainServerPage()) _site = "lan-main";
        else if (kind == RemoteComputerKind::Uplink) _site = "uplink";
        else if (game.state()->initializedWorld &&
                 game.state()->initializedWorld->role(_address) == InitializedComputerRole::InterNic) _site = "internic";
        _logs = std::move(snapshot->logs);
    }
}

RemoteLogRows::RemoteLogRows(const RemoteLogRows &previous, ViewSource source)
    : _session(previous._session), _source(std::move(source)), _logs(previous._logs),
      _count(previous._count), _base(previous._base), _site(previous._site),
      _address(previous._address), _title(previous._title), _account(previous._account) {}

RemoteLogRows::LogData RemoteLogRows::read(bool retained) const {
    if (retained) return preview(*_session.state());
    if (_account) {
        auto snapshot = _session.remoteBankStatement();
        if (!snapshot || snapshot->reference != *_account)
            throw std::logic_error("Statement lost its captured account authority");
        return std::move(snapshot->logs);
    }
    auto snapshot = _session.remoteComputerLogs();
    if (!snapshot || snapshot->address != _address)
        throw std::logic_error("Logs lost their captured computer authority");
    return std::move(snapshot->logs);
}
RemoteLogRows::LogData RemoteLogRows::preview(const SessionState &model) const {
    if (_account) {
        const auto *bank = model.findFinancialBank(_account->bank);
        const auto *entry = bank ? bank->find(_account->number) : nullptr;
        if (!entry || !model.financialAccount(*_account))
            throw std::logic_error("World publication lost its statement account");
        if (const auto *owned = std::get_if<OwnedFinancialAccount>(&entry->value)) return owned->logs;
        if (const auto *player = std::get_if<PlayerFinancialAccount>(&entry->value)) return player->logs;
        return model.account.logs;
    }
    const auto *computer = model.findComputer(_address);
    if (!computer || !computer->logs) throw std::logic_error("World publication lost its computer logs");
    return *computer->logs;
}
std::optional<AccessLog> RemoteLogRows::row(const LogData &data, int slot) const {
    if (slot < 0) return {};
    if (const auto *bank = std::get_if<AccessLogBank>(&data))
        return slot < static_cast<int>(bank->entries().size()) ? bank->entries()[slot].visible : std::nullopt;
    const auto &entries = std::get<SessionAccountLogBank>(data).entries();
    if (slot >= static_cast<int>(entries.size()) || !entries[slot].visible) return {};
    const auto &value = *entries[slot].visible;
    if (const auto *raw = std::get_if<AccessLog>(&value)) return *raw;
    const auto &recipe = std::get<SessionAccountLog>(value);
    // The saved recipe supplies data1; the shared row adds the From wrapper.
    return AccessLog{recipe.date, recipe.source, recipe.owner, recipe.type, recipe.suspicious,
                     {formatSessionText(_source.content, _source.locale, recipe.description), {}, {}}};
}

bool RemoteLogRows::canClose(bool retained) const {
    return !lanLogServer() && (!retained || _session.lanMainServerPage());
}

void RemoteLogRows::arguments(std::vector<ScriptValue> &args, int slot, bool granted, bool retained) const {
    args.insert(args.end(), {canClose(retained), std::int64_t(slot), std::int64_t(_count), granted, _site});
}

void RemoteLogRows::compose(ViewList &view, const std::string &page, std::uint32_t now,
                            const LogData &data, int offset, int scroll, const std::function<void()> &publish) {
    const auto span = std::visit([](const auto &bank) { return accessLogSpan(bank); }, data);
    std::optional<int> anchor;
    std::map<int, std::optional<AccessLog>> visible;
    const auto entry = [&](int slot) -> const std::optional<AccessLog> & {
        if (!anchor || slot <= 0) throw std::runtime_error("Expected an anchored log row");
        if (!visible.contains(slot)) visible.emplace(slot, row(data, *anchor - slot + 1));
        return visible.at(slot);
    };
    ViewList::Model model{
        span.count(), false, false, [&](int slot) { return entry(slot).has_value(); },
        [](int, std::string_view) -> std::optional<CatalogSelection> { return {}; },
        [&](int slot, std::string_view field) { return logNumber(entry(slot).value(), field); },
        {_site, _title, std::int64_t(span.last), std::int64_t(_count), std::int64_t(_base),
         std::int64_t(offset), std::int64_t(scroll)}};
    model.layout = ViewList::Layout::Sparse;
    model.windowRelative = true;
    model.value = [&](int slot, std::string_view field, int word) {
        return logValue(entry(slot).value(), field, word);
    };
    using enum ScriptKind;
    model.bindings.push_back({"anchor", {Integer}, Nil, [&](auto args) -> ScriptValue {
        if (anchor) throw std::runtime_error("Duplicate log anchor");
        anchor = ViewArguments::number(args[0], -1, std::max(_base, span.last));
        return {};
    }});
    if (view.registrations().empty()) model.bindings.push_back(view.feedbackBinding());
    model.accept = [&] {
        if (!anchor) throw std::runtime_error("Missing log anchor");
        if (publish) publish();
    };
    view.compose(page, _address, model, now);
    _count = span.count();
    _base = *anchor;
}

void RemoteLogRows::compose(ViewList &view, const std::string &page, std::uint32_t now,
                            std::optional<int> retainedOffset) {
    const auto base = _base;
    compose(view, page, now, _logs, retainedOffset.value_or(view.offset()), -1);
    if (retainedOffset && (_base != base || view.offset() != *retainedOffset))
        throw std::runtime_error("Logs reload changed the visible position");
}

void RemoteLogRows::refresh(ViewList &view, const std::string &page, std::uint32_t now,
                            LogData data, const std::function<void()> &publish) {
    compose(view, page, now, data, view.offset(), -1, publish);
    _logs = std::move(data);
}

void RemoteLogRows::refresh(ViewList &view, const std::string &page, std::uint32_t now, bool retained) {
    auto data = read(retained);
    if (data != _logs) refresh(view, page, now, std::move(data));
}

void RemoteLogRows::publishWorld(ViewList &view, const std::string &page, std::uint32_t now,
                                 const SessionState &model, const std::function<void()> &publish) {
    auto data = preview(model);
    if (data != _logs) refresh(view, page, now, std::move(data), publish);
    else publish();
}

bool RemoteLogRows::close(const ViewCommand &command, bool retained) const {
    if (command.name != "close" || !canClose(retained)) return false;
    const std::string_view parent = _account ? "bank.customer-menu" : "logs.parent";
    if (!command.argument.empty() && command.argument != parent)
        throw std::runtime_error("Invalid Logs destination");
    return true;
}

void RemoteLogRows::pick(ViewList &view, const std::string &page, std::uint32_t now, int slot,
                         std::optional<std::uint32_t> retainedOwner) {
    const LogBankReference reference = _account ? LogBankReference(*_account)
                                                : LogBankReference(ComputerLogReference{_address});
    const auto bounds = view.slotBounds(slot);
    auto pending = _session.prepareRemoteLogTarget(reference, {_base - slot + 1, LogTargetPosition{bounds.x, bounds.y}},
                                                   retainedOwner);
    const auto outcome = pending.outcome();
    if (outcome == LogTargetOutcome::ProxyDenied || outcome == LogTargetOutcome::UnsupportedBank)
        view.showFeedback(outcome == LogTargetOutcome::ProxyDenied ? "denied" : "unsupported", now);
    const auto publish = [&] { _session.commitLogTarget(pending); };
    if (const auto *after = pending.stateAfter()) {
        auto data = preview(*after);
        if (data != _logs) return refresh(view, page, now, std::move(data), publish);
    }
    view.draw();
    publish();
}

void RemoteLogRows::apply(ViewList &view, const std::string &page, std::uint32_t now, int slot,
                          const ViewCommand &command, std::optional<std::uint32_t> retainedOwner) {
    if (!command.argument.empty()) throw std::runtime_error("Unexpected Logs argument");
    if (command.name == "scroll") compose(view, page, now, _logs, view.offset(), slot);
    else if (command.name == "target") pick(view, page, now, slot, retainedOwner);
    else throw std::runtime_error("Invalid Logs action");
}
} // namespace HackerElite
