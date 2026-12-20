// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include <algorithm>
#include <array>
#include <type_traits>

namespace HackerElite {
namespace {
std::string_view loanTarget(LoanOperation operation) {
    return operation == LoanOperation::Borrow ? "org.hackerelite.base:bank.loan-borrowing"
                                             : "org.hackerelite.base:bank.loan-repayment";
}
void require(bool value, const char *why) {
    if (!value) throw std::logic_error(why);
}
std::unique_ptr<BehaviorInstance> activateLoanRule(const ContentSet &content, LoanOperation operation,
                                                  ScriptCancellation cancellation) {
    const bool borrowing = operation == LoanOperation::Borrow;
    const auto target = loanTarget(operation);
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto admission = exports.find(borrowing ? "available" : "allows");
    const auto credit = exports.find("credit_change");
    require(selected.requirements.contains(borrowing ? "bank-loan-borrowing-v2" : "bank-loan-repayment-v2") &&
                !selected.declaration.stateSchema && exports.size() == 2 && admission != exports.end() &&
                admission->second.arguments == std::vector(3, ScriptKind::Integer) &&
                admission->second.result == (borrowing ? ScriptKind::Integer : ScriptKind::Boolean) &&
                credit != exports.end() && credit->second.arguments == std::vector{ScriptKind::Integer} &&
                credit->second.result == ScriptKind::Integer,
            "Loan operation requires the v2 admission and credit_change contracts");
    return content.activate(target, {}, cancellation);
}
std::int32_t borrowingLimit(BehaviorInstance &rule, const RemoteBankAccount &account, unsigned creditRating,
                            ScriptCancellation cancellation) {
    const auto rating = std::int64_t(creditRating);
    const std::array<ScriptValue, 3> args{std::int64_t(account.balance), std::int64_t(account.loan), rating};
    const auto limit = std::get<std::int64_t>(rule.invoke("available", args, cancellation));
    require(limit >= 0 && (!cancellation || !cancellation->load()), "Invalid or cancelled borrowing limit");
    const auto safeLimit = std::min({limit, std::int64_t(INT32_MAX), std::int64_t(INT32_MAX) - account.balance,
                                    std::int64_t(INT32_MAX) - account.loan});
    return static_cast<std::int32_t>((safeLimit / 100) * 100);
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
    return remoteLoanAccount(content, LoanOperation::Repay);
}
std::optional<RemoteBankAccount> GameSession::remoteLoanAccount(const ContentSet &content, LoanOperation operation) {
    if (!usesGameplay(content) || !_state->bootComplete || !content.providers().contains(loanTarget(operation)) ||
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
std::int32_t GameSession::availableLoanCredit(const RemoteBankAccount &account, const ContentSet &content,
                                                ScriptCancellation cancellation) {
    const auto current = remoteLoanAccount(content, LoanOperation::Borrow);
    require(current && *current == account, "Loan account changed");
    auto rule = activateLoanRule(content, LoanOperation::Borrow, cancellation);
    return borrowingLimit(*rule, account, _state->creditRating, cancellation);
}
SessionBankTransfer GameSession::prepareLoanRepayment(const RemoteBankAccount &expected, std::int32_t amount,
                                                       const ContentSet &content, ScriptCancellation cancellation) {
    return prepareLoanChange(LoanOperation::Repay, expected, amount, content, std::move(cancellation));
}
SessionBankTransfer GameSession::prepareLoanBorrowing(const RemoteBankAccount &expected, std::int32_t amount,
                                                       const ContentSet &content, ScriptCancellation cancellation) {
    return prepareLoanChange(LoanOperation::Borrow, expected, amount, content, std::move(cancellation));
}
SessionBankTransfer GameSession::prepareLoanChange(LoanOperation operation, const RemoteBankAccount &expected,
    std::int32_t amount, const ContentSet &content, ScriptCancellation cancellation) {
    const bool borrowing = operation == LoanOperation::Borrow;
    const auto target = loanTarget(operation);
    require(_state && _state->bootComplete && usesGameplay(content), "Loan change requires the active session");
    require(!cancellation || !cancellation->load(), "Loan change cancelled");
    _state->validate(content);
    const auto current = remoteLoanAccount(content, operation);
    require(!cancellation || !cancellation->load(), "Loan change cancelled");
    auto data = captureBankTransaction(cancellation);
    if (!current || current->reference != expected.reference)
        return SessionBankTransfer(std::move(data));
    require(*current == expected, "Loan account changed");

    auto rule = activateLoanRule(content, operation, cancellation);
    const auto allows = [&] {
        if (borrowing) {
            const auto limit = borrowingLimit(*rule, *current, data->before->creditRating, cancellation);
            return amount > 0 && amount % 100 == 0 && amount <= limit;
        }
        const std::array<ScriptValue, 3> args{std::int64_t(amount), std::int64_t(current->balance),
                                             std::int64_t(current->loan)};
        return std::get<bool>(rule->invoke("allows", args, cancellation));
    };
    const bool allowed = allows();
    require(!cancellation || !cancellation->load(), "Loan change cancelled");
    data->outcome = SessionBankTransferOutcome::Refused;
    if (allowed) {
        const auto delta = borrowing ? std::int64_t(amount) : -std::int64_t(amount);
        const auto balance = current->balance + delta;
        const auto principal = current->loan + delta;
        const std::array<ScriptValue, 1> amountArgument{std::int64_t(amount)};
        const auto creditChange = std::get<std::int64_t>(rule->invoke("credit_change", amountArgument, cancellation));
        const auto ratingBefore = std::int64_t(data->before->creditRating);
        require(creditChange >= -ratingBefore && creditChange <= UINT16_MAX - ratingBefore &&
                    (!cancellation || !cancellation->load()), "Loan credit rating is out of range or cancelled");
        const auto rating = ratingBefore + creditChange;
        require(amount > 0 && (amount % 100 == 0 || (!borrowing && amount == current->loan)) &&
                    balance >= INT32_MIN && balance <= INT32_MAX &&
                    principal >= (borrowing ? INT32_MIN : 0) && principal <= INT32_MAX,
                "Loan change exceeds safe cash, principal or credit-rating bounds");
        auto after = std::make_unique<SessionState>(*data->before);
        after->account.balance = static_cast<std::int32_t>(balance);
        after->account.loan = static_cast<std::int32_t>(principal);
        after->creditRating = static_cast<unsigned>(rating);
        SessionText receipt{std::string(target), std::string(target) + ".receipt", {{"amount", std::int64_t(amount)}}};
        (void)formatSessionText(content, "en", receipt);
        after->account.logs.append({after->date, "unknown", current->owner, 1, 0, std::move(receipt)});
        after->validate(content);
        data->after = std::move(after);
        data->outcome = borrowing ? SessionBankTransferOutcome::Borrowed : SessionBankTransferOutcome::Repaid;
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
    if (data->outcome == SessionBankTransferOutcome::Repaid || data->outcome == SessionBankTransferOutcome::Borrowed) {
        const auto operation = data->outcome == SessionBankTransferOutcome::Borrowed ? LoanOperation::Borrow : LoanOperation::Repay;
        require(data->after && remoteLoanAccount(content, operation) &&
                    data->accessEpoch == _accessEpoch && data->securityEpoch == _security->_epoch &&
                    (!data->cancellation || !data->cancellation->load()), "Loan authority is inactive");
        std::swap(_state->account, data->after->account);
        _state->creditRating = data->after->creditRating;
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
