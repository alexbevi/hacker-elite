// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_log_target.h"
#include "game/game_session.h"
#include "game/task_target_rule.h"
#include "debug/log.h"
#include <algorithm>

namespace HackerElite {
std::string_view logTargetAddress(const LogBankReference &reference) {
    if (const auto *computer=std::get_if<ComputerLogReference>(&reference)) return computer->address;
    return std::get<FinancialAccountReference>(reference).bank;
}
const AccessLogBank *findLogBank(const SessionState &state, const LogBankReference &reference) {
    if (const auto *computer=std::get_if<ComputerLogReference>(&reference)) {
        const auto *owner=state.findComputer(computer->address);
        return owner && owner->logs ? &*owner->logs : nullptr;
    }
    const auto &account=std::get<FinancialAccountReference>(reference);
    const auto *bank=state.findFinancialBank(account.bank);
    const auto *entry=bank ? bank->find(account.number) : nullptr;
    const auto *owned=entry ? std::get_if<OwnedFinancialAccount>(&entry->value) : nullptr;
    return owned ? &owned->logs : nullptr;
}
AccessLogBank *findLogBank(SessionState &state, const LogBankReference &reference) {
    if (const auto *computer=std::get_if<ComputerLogReference>(&reference)) {
        if (!state.companyWorld) return nullptr;
        const auto owner=std::ranges::find(state.companyWorld->computers,computer->address,&SessionComputer::address);
        return owner!=state.companyWorld->computers.end() && owner->logs ? &*owner->logs : nullptr;
    }
    const auto &account=std::get<FinancialAccountReference>(reference);
    if (!state.financial) return nullptr;
    const auto bank=std::ranges::find(state.financial->banks,account.bank,&SessionFinancialBank::host);
    return bank!=state.financial->banks.end() ? bank->accounts.ownedLogs(account.number) : nullptr;
}
namespace {
bool currentLogBank(const SessionState &state, const LogBankReference &reference) {
    const auto *account=std::get_if<FinancialAccountReference>(&reference);
    if (!account || account->bank!=state.account.bank || account->number!=std::int64_t(state.account.number)) return false;
    const auto *bank=state.findFinancialBank(account->bank);
    const auto *entry=bank ? bank->find(account->number) : nullptr;
    return entry && std::holds_alternative<CurrentFinancialAccount>(entry->value);
}
}
const SessionAccountLogBank *findAccountLogBank(const SessionState &state, const LogBankReference &reference) {
    const auto *account=std::get_if<FinancialAccountReference>(&reference);
    if (!account) return nullptr;
    if (currentLogBank(state,reference)) return &state.account.logs;
    const auto *bank=state.findFinancialBank(account->bank);
    const auto *entry=bank ? bank->find(account->number) : nullptr;
    const auto *player=entry ? std::get_if<PlayerFinancialAccount>(&entry->value) : nullptr;
    return player ? &player->logs : nullptr;
}
SessionAccountLogBank *findAccountLogBank(SessionState &state, const LogBankReference &reference) {
    const auto *account=std::get_if<FinancialAccountReference>(&reference);
    if (!account) return nullptr;
    if (currentLogBank(state,reference)) return &state.account.logs;
    if (!state.financial) return nullptr;
    const auto bank=std::ranges::find(state.financial->banks,account->bank,&SessionFinancialBank::host);
    return bank!=state.financial->banks.end() ? bank->accounts.playerLogs(account->number) : nullptr;
}
std::optional<AccessLogBank> captureLogBank(const SessionState &state, const LogBankReference &reference) {
    if (const auto *raw=findLogBank(state,reference)) return *raw;
    if (const auto *account=findAccountLogBank(state,reference)) return account->editingEvidence();
    return {};
}
void applyLogDeletion(SessionState &state, const LogBankReference &reference,
    const LogDeletionResult &result, const ContentSet &content) {
    if (auto *raw=findLogBank(state,reference)) *raw=result.bank;
    else if (auto *account=findAccountLogBank(state,reference))
        *account=account->applyDeletion(result,[&](const auto &text) { return formatSessionText(content,"en",text); });
    else throw std::logic_error("Log deletion source is unavailable");
}
void applyLogRecovery(SessionState &state, const LogBankReference &reference, const LogRecoveryResult &result) {
    if (auto *raw=findLogBank(state,reference)) *raw=result.bank;
    else if (auto *account=findAccountLogBank(state,reference)) *account=account->applyRecovery(result);
    else throw std::logic_error("Log recovery source is unavailable");
}
struct SessionLogTarget::Data {
    GameSession *session;
    std::shared_ptr<TaskRegistry> tasks;
    std::shared_ptr<SessionSecurity> security;
    std::uint64_t revision, access, epoch;
    SessionState before;
    LogBankReference reference;
    LogSelection selection;
    std::optional<RemotePrincipal> principal;
    std::optional<std::uint32_t> retainedLanOwner;
    TaskHandle selected;
    LogTargetOutcome outcome=LogTargetOutcome::NoTarget;
    std::unique_ptr<LogToolTargetCommit> task;
    std::optional<SessionSecurityChange> trace;
    std::string provider;
};
SessionLogTarget::SessionLogTarget(std::unique_ptr<Data> data):_data(std::move(data)) {}
SessionLogTarget::SessionLogTarget(SessionLogTarget &&) noexcept=default;
SessionLogTarget &SessionLogTarget::operator=(SessionLogTarget &&) noexcept=default;
SessionLogTarget::~SessionLogTarget()=default;
LogTargetOutcome SessionLogTarget::outcome() const {
    if (!_data) throw std::logic_error("Consumed log target preparation");
    return _data->outcome;
}
const SessionState *SessionLogTarget::stateAfter() const {
    if (!_data) throw std::logic_error("Consumed log target preparation");
    return _data->trace ? &_data->trace->state() : nullptr;
}
bool GameSession::canTargetRetainedLanLogRow(std::uint32_t owner) {
    return retainsLanPage(owner) && (lanMainServerPage() || lanLogServerPage()) && !remotePrincipal();
}
SessionLogTarget GameSession::prepareRemoteLogTarget(const LogBankReference &reference, LogSelection selection,
                                                     std::optional<std::uint32_t> retainedLanOwner) {
    if (!_state || !_state->bootComplete || !_state->connected || _state->route.size()<2 || !security() ||
        !_tasks || !_tasks->active())
        throw std::logic_error("Log targeting requires current remote authority");
    const auto *principal = remotePrincipal();
    if (retainedLanOwner ? !std::holds_alternative<ComputerLogReference>(reference) ||
        !canTargetRetainedLanLogRow(*retainedLanOwner) : !principal)
        throw std::logic_error("Log targeting requires current remote authority");
    if (logTargetAddress(reference) != _state->computerAddressAt(_state->route.back())) throw std::logic_error("Log target belongs to another computer");
    if (const auto *computer=std::get_if<ComputerLogReference>(&reference)) {
        if (!retainedLanOwner) {
            const auto snapshot=remoteComputerLogs();
            if (!snapshot || snapshot->address!=computer->address) throw std::logic_error("Computer log read authority is unavailable");
        }
    } else {
        const auto snapshot=remoteBankStatement();
        if (!snapshot || snapshot->reference!=std::get<FinancialAccountReference>(reference))
            throw std::logic_error("Statement target does not match its authenticated account");
    }
    auto d=std::make_unique<SessionLogTarget::Data>(SessionLogTarget::Data{this,_tasks,_security,_revision,_accessEpoch,
        _security->_epoch,*_state,reference,selection,principal ? std::optional(*principal) : std::nullopt,
        retainedLanOwner,_tasks->selected(),LogTargetOutcome::NoTarget,{},{},{}});
    d->provider=_security->_content->behavior("hacker-elite:world.security").provider;
    const auto *computer=securityComputer();
    if (!computer) throw std::logic_error("Selected security rule does not describe the log target");
    if (!_security->_rule.logTargetAllowed(*computer)) {
        d->outcome = LogTargetOutcome::ProxyDenied;
        return SessionLogTarget(std::move(d));
    }
    if (!d->selected) return SessionLogTarget(std::move(d));

    const auto entry = d->tasks->find(d->selected);
    if (!entry) throw std::logic_error("Log target task is unavailable");
    const auto editable = findLogBank(std::as_const(*_state), reference) ||
                          findAccountLogBank(std::as_const(*_state), reference);
    const std::array<ScriptValue, 3> args{
        std::string(entry->task->targetKind()), std::holds_alternative<FinancialAccountReference>(reference), editable};
    const auto response = selectTaskTargetResponse(*_security->_content, _security->_cancellation,
                                                    "hacker-elite:tasks.log-target", "log-target-task-v1", args);
    using enum TaskTargetResponse;
    if (response == Keep) return SessionLogTarget(std::move(d));
    if (response == Complete) {
        d->outcome = LogTargetOutcome::Ignored;
        return SessionLogTarget(std::move(d));
    }
    if (response == Reject) throw std::runtime_error("Selected task does not support log targeting");

    const auto binding = entry->task->logTargetBinding();
    if (!binding.prepare) throw std::runtime_error("Invalid log target task response");
    if (!editable) {
        d->outcome = LogTargetOutcome::UnsupportedBank;
        return SessionLogTarget(std::move(d));
    }

    const char *stage = "tool-preparation";
    try {
        d->task = (this->*binding.prepare)(d->selected, reference, selection);
        d->outcome = binding.outcome;
        if (response == DeliverAndTrace && d->task->admitted()) {
            stage = "security-preparation";
            d->trace.emplace(prepareSecurity(SecurityEvent::LogTarget));
        }
    } catch (...) {
        const auto address = logTargetAddress(reference);
        HE_DEBUG(1, Debug::Component::Tracing, "Log targeting failed target=%.*s slot=%d stage=%s",
                 int(address.size()), address.data(), selection.slot, stage);
        try {
            if (_tasks->active() && _tasks->record(d->selected))
                _tasks->remove(d->selected, TaskRetirement::Failed);
            else if (_tasks->record(d->selected))
                _tasks->cancel();
        } catch (...) {
            _tasks->cancel();
        }
        throw;
    }
    return SessionLogTarget(std::move(d));
}
void GameSession::commitLogTarget(SessionLogTarget &target) {
    if (!target._data) throw std::logic_error("Consumed log target preparation");
    const auto &d=*target._data;
    const auto *principal=remotePrincipal();
    const bool authorized = d.retainedLanOwner ? canTargetRetainedLanLogRow(*d.retainedLanOwner) :
        principal && d.principal && *principal == *d.principal;
    if (d.session!=this || !_state || _revision!=d.revision || _accessEpoch!=d.access || _tasks!=d.tasks ||
        !_tasks->active() || _tasks->selected()!=d.selected || (d.selected && !_tasks->record(d.selected)) ||
        _security!=d.security || !security() || _security->_epoch!=d.epoch || !authorized ||
        !_state->sameWorld(d.before)) {
        HE_DEBUG(1,Debug::Component::Tracing,"Log targeting rejected slot=%d reason=stale-preparation provider=%s",
            d.selection.slot,d.provider.c_str());
        target._data.reset(); throw std::logic_error("Log target preparation is stale or inactive");
    }
    try {
        const auto publish=[&] { if (d.trace) commitSecurity(*target._data->trace); };
        if (d.task) d.task->commit(publish);
        else if (d.outcome==LogTargetOutcome::Ignored) _tasks->completeTarget(d.selected);
        const auto address=logTargetAddress(d.reference);
        if (d.outcome==LogTargetOutcome::ProxyDenied || d.outcome==LogTargetOutcome::UnsupportedBank)
            HE_DEBUG(1,Debug::Component::Tracing,"Log targeting rejected target=%.*s slot=%d reason=%s provider=%s",
                int(address.size()),address.data(),d.selection.slot,
                d.outcome==LogTargetOutcome::ProxyDenied ? "proxy" : "unavailable-log-bank",d.provider.c_str());
        else if (!d.task)
            HE_DEBUG(2,Debug::Component::Tracing,"Log targeting ignored target=%.*s slot=%d reason=%s",
                int(address.size()),address.data(),d.selection.slot,d.outcome == LogTargetOutcome::Ignored ? "selection-completed" :
                    d.selected ? "selection-kept" : "no-selected-tool");
    } catch (...) { target._data.reset(); throw; }
    target._data.reset();
}
} // namespace HackerElite
