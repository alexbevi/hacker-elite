// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/bank_account.h"
#include "app/bank_payment.h"

namespace HackerElite {
namespace {
class OverviewSource {
public:
    OverviewSource(GameSession &session, const ViewSource &source, std::optional<FinancialAccountReference> remote,
                   ScriptCancellation cancellation)
        : _session(session), _locale(source.locale), _cancellation(std::move(cancellation)),
          _revision(session.revision()), _epoch(session.remoteAccessEpoch()) {
        const auto *state = session.state();
        if (!state || !state->bootComplete || (_cancellation && _cancellation->load()))
            throw std::runtime_error("Account view requires a current booted account");
        _agent = state->profile.registration.name;
        _account = remote.value_or(FinancialAccountReference{state->account.bank, state->account.number});
        const auto *host = state->findHost(_account.bank);
        if (!host) throw std::runtime_error("Missing account host");
        _bank = host->owner;
        if (remote) {
            const auto *principal = session.remotePrincipal();
            if (!principal) throw std::runtime_error("Missing bank customer");
            _principal = *principal;
            const auto repay = session.remoteLoanRepaymentAccount(source.content);
            _repay = repay && repay->reference == _account;
            const auto borrow = session.remoteLoanAccount(source.content, LoanOperation::Borrow);
            _borrow = borrow && borrow->reference == _account;
        } else {
            _owner = _agent;
        }
    }

    const SessionState *current() const {
        const auto *state = _session.state();
        if ((_cancellation && _cancellation->load()) || _session.revision() != _revision || !state ||
            !state->bootComplete || state->profile.registration.name != _agent) return nullptr;
        if (!_principal)
            return state->account.bank == _account.bank && state->account.number == _account.number ? state : nullptr;
        const auto *principal = _session.remotePrincipal();
        return state->connected && !state->route.empty() && state->route.back() == _account.bank &&
               _session.remoteAccessEpoch() == _epoch && principal && *principal == *_principal ? state : nullptr;
    }

    SnapshotForm::Snapshot capture() {
        const auto *state = current();
        if (!state) throw std::runtime_error("Account view authorization changed");
        auto balance = state->account.balance;
        auto loan = state->account.loan;
        if (_principal) {
            const auto value = _session.remoteBankAccount();
            if (!value || value->reference != _account) throw std::runtime_error("Account view authorization changed");
            if (!_owner) _owner = value->owner;
            balance = value->balance;
            loan = value->loan;
        }
        const auto rate = _session.bankLoanRate(loan);
        return [this, balance, loan, rate](const ContentSet &content) -> std::vector<ScriptValue> {
            return {formatSessionText(content, _locale, _bank), *_owner, std::int64_t(_account.number),
                    std::int64_t(balance), std::int64_t(loan), std::int64_t(rate), _repay, _borrow};
        };
    }

    std::string_view address() const { return _account.bank; }
    int speed() const { return _session.state()->speed; }
    std::vector<ScriptValue> input() const { return {speed() > 0, _repay, _borrow}; }
    void validate(const ViewCommand &command) const {
        if (command.name == "menu" && (command.argument.empty() || command.argument == "bank.customer-menu"))
            return;
        const auto matches = [&](LoanOperation operation) {
            return command.argument.empty() || command.argument == bankLoanOperation(operation);
        };
        if ((command.name == "repay" && _repay && matches(LoanOperation::Repay)) ||
            (command.name == "borrow" && _borrow && matches(LoanOperation::Borrow)))
            return;
        throw std::runtime_error("Invalid account action");
    }

private:
    GameSession &_session;
    std::string _locale;
    ScriptCancellation _cancellation;
    std::uint64_t _revision, _epoch;
    std::string _agent;
    std::optional<std::string> _owner;
    SessionText _bank;
    FinancialAccountReference _account;
    std::optional<RemotePrincipal> _principal;
    bool _repay = false, _borrow = false;
};
} // namespace

std::unique_ptr<SnapshotForm> prepareBankOverview(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
    MessageBox &messages, GameSession &session, std::uint32_t now, std::optional<FinancialAccountReference> remote,
    ScriptCancellation cancellation, const ContentSet *views, std::string_view operation) {
    const auto &content = views ? *views : source.content;
    if (operation != bankOverviewOperation && GameEntry::lookup(content, operation).adapter != bankOverviewOperation)
        throw std::runtime_error("Invalid bank overview destination");
    auto account = std::make_shared<OverviewSource>(session, source, std::move(remote), std::move(cancellation));
    ViewForm::Model model{std::string(operation), std::string(account->address()), {}, {}, now};
    SnapshotForm::Source snapshots{
        [account] { return account->current() != nullptr; },
        [account] { return account->capture(); },
        [account] { return account->input(); },
        [account](const ViewCommand &command) { account->validate(command); },
        [account] { return account->speed(); },
        "hacker-elite:bank-account-poll",
    };
    return std::make_unique<SnapshotForm>(renderer, std::move(source), buttons, messages, std::move(model),
                                          std::move(snapshots), views);
}
} // namespace HackerElite
