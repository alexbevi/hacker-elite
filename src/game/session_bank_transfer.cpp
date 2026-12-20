// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include <algorithm>
#include <array>
#include <type_traits>

namespace HackerElite {
namespace {
constexpr auto repaymentTarget = "org.hackerelite.base:bank.loan-repayment";
void require(bool value, const char *why) {
    if (!value) throw std::logic_error(why);
}
} // namespace
struct SessionBankTransfer::Data {
    GameSession *owner = nullptr;
    std::uint64_t revision, accessEpoch, securityEpoch;
    std::weak_ptr<TaskRegistry> registry;
    std::shared_ptr<SessionSecurity> security;
    SessionBankTransferOutcome outcome = SessionBankTransferOutcome::AccessDenied;
    std::unique_ptr<SessionState> before, after;
    ScriptCancellation cancellation;
};
SessionBankTransfer::SessionBankTransfer(std::unique_ptr<Data> data) : _data(std::move(data)) {}
SessionBankTransfer::SessionBankTransfer(SessionBankTransfer &&) noexcept = default;
SessionBankTransfer &SessionBankTransfer::operator=(SessionBankTransfer &&) noexcept = default;
SessionBankTransfer::~SessionBankTransfer() = default;
SessionBankTransferOutcome SessionBankTransfer::outcome() const {
    require(bool(_data), "Bank transfer was moved");
    return _data->outcome;
}
const SessionState *SessionBankTransfer::state() const {
    return _data && _data->owner ? _data->after.get() : nullptr;
}
std::optional<RemoteBankAccount> GameSession::remoteBankTransferSource() {
    return readRemoteBankAccount(RemoteOperation::ManageBankAccount);
}
SessionBankTransfer GameSession::prepareBankTransfer(const BankTransferRequest &request, const ContentSet &content,
                                                    ScriptCancellation cancellation) {
    return prepareBankTransfer(BankTransferSubmission{{request.source.bank,std::to_string(request.source.number)},
        {request.destination.bank,std::to_string(request.destination.number)},request.amount},content,std::move(cancellation));
}
SessionBankTransfer GameSession::prepareBankTransfer(const BankTransferSubmission &request, const ContentSet &content,
                                                          ScriptCancellation cancellation) {
    require(_state && _state->bootComplete && usesGameplay(content) && _state->connected &&
                _state->route.size() > 1 && request.source.bank == _state->route.back(),
            "Bank transfer requires the connected source bank");
    require(!cancellation || !cancellation->load(), "Bank transfer cancelled");
    _state->validate(content);
    const auto customer = remoteBankTransferSource();
    auto data = captureBankTransaction(cancellation);
    if (customer) {
        const auto *principal = remotePrincipal();
        const auto *security = securityComputer();
        require(principal && security, "Bank transfer requires current customer authority");
        require(_state->financial && _state->financial->playerAccounts,"Player financial links are unknown");
        const auto sourceKey = request.source.bank+" "+request.source.account;
        require(sourceKey.size() <= 63,"Transfer source membership key exceeds native bounds");
        const bool sourcePlayer = std::ranges::any_of(*_state->financial->playerAccounts,[&](const auto &reference) {
            return sourceKey == reference.bank+" "+std::to_string(reference.number);
        });
        const bool proxy = std::ranges::any_of(security->systems,
            [](const auto &system) { return system.type == 1 && system.enabled && !system.bypassed; });
        const auto access = bankTransferAccess(content,
            {.security = principal->security, .sourcePlayer = sourcePlayer, .proxyRunning = proxy}, cancellation);
        if (access == BankTransferAccess::ProxyDenied) data->outcome = SessionBankTransferOutcome::ProxyDenied;
        else if (access == BankTransferAccess::Allowed) {
            auto transfer = preparePlayerBankTransfer(content, *_state, request, cancellation);
            switch (transfer.outcome) {
            case BankTransferOutcome::Transferred:
                data->outcome = SessionBankTransferOutcome::Transferred;
                data->after = std::make_unique<SessionState>(std::move(*transfer.state));
                break;
            case BankTransferOutcome::Refused:
                data->outcome = SessionBankTransferOutcome::Refused;
                if (transfer.state) data->after = std::make_unique<SessionState>(std::move(*transfer.state));
                break;
            case BankTransferOutcome::Unsupported: data->outcome = SessionBankTransferOutcome::Unsupported; break;
            }
        }
    }
    require(!cancellation || !cancellation->load(), "Bank transfer cancelled");
    return SessionBankTransfer(std::move(data));
}
std::unique_ptr<SessionBankTransfer::Data> GameSession::captureBankTransaction(ScriptCancellation cancellation) {
    auto data = std::make_unique<SessionBankTransfer::Data>();
    data->owner = this;
    data->revision = _revision;
    data->accessEpoch = _accessEpoch;
    data->security = _security;
    data->securityEpoch = _security ? _security->_epoch : 0;
    data->registry = _tasks;
    data->cancellation = cancellation;
    data->before = std::make_unique<SessionState>(*_state);
    return data;
}
std::optional<RemoteBankAccount> GameSession::remoteLoanRepaymentAccount(const ContentSet &content) {
    if (!usesGameplay(content) || !_state->bootComplete || !content.providers().contains(repaymentTarget) ||
        !permitsRemote(RemoteOperation::ReadBankAccount))
        return {};
    auto account = remoteBankTransferSource();
    if (!account || !_state->financial || !_state->financial->playerAccounts ||
        std::ranges::find(*_state->financial->playerAccounts, account->reference) ==
            _state->financial->playerAccounts->end() ||
        account->reference != FinancialAccountReference{_state->account.bank, _state->account.number})
        return {};
    const auto *bank = _state->findFinancialBank(account->reference.bank);
    const auto *entry = bank ? bank->find(account->reference.number) : nullptr;
    return entry && std::holds_alternative<CurrentFinancialAccount>(entry->value) ? account : std::nullopt;
}
SessionBankTransfer GameSession::prepareLoanRepayment(const RemoteBankAccount &expected, std::int32_t amount,
                                                       const ContentSet &content, ScriptCancellation cancellation) {
    require(_state && _state->bootComplete && usesGameplay(content), "Repayment requires the active session");
    require(!cancellation || !cancellation->load(), "Repayment cancelled");
    _state->validate(content);
    const auto current = remoteLoanRepaymentAccount(content);
    require(!cancellation || !cancellation->load(), "Repayment cancelled");
    auto data = captureBankTransaction(cancellation);
    if (!current || current->reference != expected.reference)
        return SessionBankTransfer(std::move(data));
    require(*current == expected, "Repayment account changed");

    const auto selected = content.behavior(repaymentTarget);
    const auto pay = selected.declaration.exports.find("allows");
    require(selected.requirements.contains("bank-loan-repayment-v1") && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == 1 && pay != selected.declaration.exports.end() &&
                pay->second.arguments == std::vector(3, ScriptKind::Integer) &&
                pay->second.result == ScriptKind::Boolean,
            "Invalid loan repayment contract");
    auto rule = content.activate(repaymentTarget, {}, cancellation);
    const std::array<ScriptValue, 3> args{std::int64_t(amount), std::int64_t(current->balance),
                                         std::int64_t(current->loan)};
    const bool allowed = std::get<bool>(rule->invoke("allows", args, cancellation));
    require(!cancellation || !cancellation->load(), "Repayment cancelled");
    data->outcome = SessionBankTransferOutcome::Refused;
    if (allowed) {
        require(amount > 0 && amount <= current->balance && amount <= current->loan,
                "Repayment would exceed available cash or principal");
        auto after = std::make_unique<SessionState>(*data->before);
        after->account.balance -= amount;
        after->account.loan -= amount;
        SessionText receipt{repaymentTarget, "org.hackerelite.base:bank.loan-repayment.receipt", {{"amount", std::int64_t(amount)}}};
        (void)formatSessionText(content, "en", receipt);
        after->account.logs.append({after->date, "unknown", current->owner, 1, 0, std::move(receipt)});
        after->validate(content);
        data->after = std::move(after);
        data->outcome = SessionBankTransferOutcome::Repaid;
    }
    return SessionBankTransfer(std::move(data));
}
void GameSession::commitBankTransfer(SessionBankTransfer &transfer, const ContentSet &content) {
    auto *data = transfer._data.get();
    require(data && data->owner == this && _state && usesGameplay(content) &&
                data->revision == _revision && data->accessEpoch == _accessEpoch &&
                data->registry.lock() == _tasks && _tasks && _tasks->active() &&
                data->security == _security && _security && data->securityEpoch == _security->_epoch &&
                (!data->cancellation || !data->cancellation->load()) &&
                _state->sameWorld(*data->before),
            "Bank transfer is stale, consumed or cancelled");
    static_assert(std::is_nothrow_swappable_v<SessionAccount>);
    if (data->outcome == SessionBankTransferOutcome::Repaid) {
        require(data->after && remoteLoanRepaymentAccount(content) &&
                    data->accessEpoch == _accessEpoch && data->securityEpoch == _security->_epoch &&
                    (!data->cancellation || !data->cancellation->load()), "Repayment authority is inactive");
        std::swap(_state->account, data->after->account);
    } else if (data->after) {
        require(data->outcome == SessionBankTransferOutcome::Transferred || data->outcome == SessionBankTransferOutcome::Refused,
                "Unsupported bank transfer cannot publish a candidate");
        require(data->after && data->after->financial && remotePrincipal() && securityComputer() &&
                    data->accessEpoch == _accessEpoch && data->securityEpoch == _security->_epoch,
                "Bank transfer authority is inactive");
        static_assert(std::is_nothrow_swappable_v<std::optional<SessionFinancialWorld>> &&
                      std::is_nothrow_swappable_v<std::optional<WorldSchedule>>);
        std::swap(_state->financial, data->after->financial);
        std::swap(_state->account, data->after->account);
        std::swap(_state->worldSchedule, data->after->worldSchedule);
    }
    data->owner = nullptr;
}
} // namespace HackerElite
