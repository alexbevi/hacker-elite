// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/bank_payment.h"
#include <algorithm>
#include <charconv>

namespace HackerElite {
namespace {
struct Presentation {
    std::string phase;
    std::int32_t paid, principal;
    std::uint32_t start;
};

class Payment {
public:
    const ContentSet &content;
    GameSession &session;
    std::string operation;
    std::string phase = "edit";
    std::shared_ptr<std::atomic_bool> cancellation = std::make_shared<std::atomic_bool>(false);
    RemoteBankAccount customer;
    RemotePrincipal principal;
    std::vector<std::string> route;
    std::uint64_t revision, access;
    std::optional<LoanOperation> loan;
    unsigned loanRating = 0;
    std::int64_t available = 0;
    Payment(const ContentSet &content, GameSession &g, std::optional<LoanOperation> loan, std::string_view operation)
        : content(content), session(g), operation(operation), revision(g.revision()), loan(loan) {
        const auto snapshot = loan ? g.remoteLoanAccount(content, *loan) : g.remoteBankTransferSource();
        const auto *identity = g.remotePrincipal();
        if (!g.usesGameplay(content) || !snapshot || !identity)
            throw std::logic_error("Transfer form requires a canonical customer grant");
        customer = *snapshot;
        principal = *identity;
        route = g.state()->route;
        access = g.remoteAccessEpoch();
        loanRating = g.state()->creditRating;
        if (loan == LoanOperation::Borrow)
            available = g.availableLoanCredit(customer, content, cancellation);
    }
    ~Payment() { cancellation->store(true); }

    std::string mode() const {
        if (!loan) return "transfer";
        return *loan == LoanOperation::Borrow ? "borrowing" : "repayment";
    }
    bool scope() const {
        const auto *world = session.state();
        const auto *identity = session.remotePrincipal();
        return !cancellation->load() && world && world->bootComplete && world->connected &&
            world->route == route && session.revision() == revision && session.remoteAccessEpoch() == access &&
            identity && *identity == principal && session.usesGameplay(content);
    }
    BankTransferSubmission truncate(ViewForm &frame) {
        std::vector<InputFieldReplacement> captions;
        const auto prefix = [&](const std::string &role, std::size_t limit) {
            const auto &field = frame.field(role);
            const auto &value = field->caption;
            auto end = std::min(limit, value.size());
            // Preserve the exact protocol bytes even when the display must omit a partial character.
            while (end && end < value.size() && (static_cast<unsigned char>(value[end]) & 0xc0) == 0x80) --end;
            captions.push_back({field->id(), value.substr(0, end)});
            return value.substr(0, limit);
        };
        BankTransferSubmission request{{customer.reference.bank, prefix("source", 15)},
                                       {prefix("destination-bank", 23), prefix("destination-account", 15)}};
        prefix("amount", 15);
        auto display = frame.input()->prepareReplacements(captions);
        if (!display->current()) throw std::logic_error("Transfer fields changed during truncation");
        display->publish();
        return request;
    }

    ViewForm::Model model(const Presentation &stage) const {
        ViewForm::Model model{std::string(operation), customer.reference.bank,
            {mode(), stage.phase, customer.company, std::int64_t(customer.balance),
             std::int64_t(stage.principal), available, std::int64_t(stage.paid)}, {}, stage.start};
        if (stage.phase == "edit") {
            if (loan) model.editors = {{"amount"}};
            else model.editors = {{"source", false, std::to_string(customer.reference.number)},
                                  {"destination-bank"}, {"destination-account"}, {"amount"}};
        }
        return model;
    }

    void publish(DialogForm &dialog, SessionBankTransfer &change, Presentation result) {
        dialog.replace(model(result), [&] { session.commitBankTransfer(change, content); });
        phase = std::move(result.phase);
    }

    void submitLoan(DialogForm &dialog, std::int32_t amount, std::uint32_t now) {
        auto &frame = dialog.form();
        const auto account = session.remoteLoanAccount(content, *loan);
        if (!account || *account != customer || session.state()->creditRating != loanRating)
            return frame.show("stale", now);
        const bool borrow = *loan == LoanOperation::Borrow;
        auto payment = borrow ? session.prepareLoanBorrowing(customer, amount, content, cancellation)
                              : session.prepareLoanRepayment(customer, amount, content, cancellation);
        const auto success = borrow ? SessionBankTransferOutcome::Borrowed : SessionBankTransferOutcome::Repaid;
        if (payment.outcome() != success) return frame.show("declined", now);
        publish(dialog, payment, {"success", amount, payment.state()->account.loan, now});
    }

    void submit(DialogForm &dialog, const BankTransferSubmission &submission, std::uint32_t now) {
        auto &frame = dialog.form();
        using enum SessionBankTransferOutcome;
        auto change = session.prepareBankTransfer(submission, content, cancellation);
        const auto outcome = change.outcome();
        if (outcome == Transferred || outcome == Refused) {
            publish(dialog, change, {outcome == Transferred ? "success" : "failure", 0, customer.loan, now});
            return;
        }
        session.commitBankTransfer(change, content);
        if (outcome == ProxyDenied) return frame.show("proxy", now);
        frame.show(outcome == Unsupported ? "unsupported" : "access", now);
    }

    std::vector<ScriptValue> input(const ViewForm &frame) const {
        return {session.state()->speed > 0, mode(), phase,
                frame.input() ? frame.field("amount")->caption : std::string{},
                frame.input() && !loan ? frame.field("destination-account")->caption : std::string{},
                frame.placeholder()};
    }

    void apply(DialogForm &dialog, const ViewCommand &command, std::uint32_t now) {
        auto &frame = dialog.form();
        const auto &[name, argument] = command;
        if (name == "menu" && (argument.empty() || argument == "bank.customer-menu")) {
            dialog.close(argument);
            return;
        }
        if (!frame.input()) throw std::runtime_error("Payment already completed");
        if (loan && !session.state()->speed) return;
        if (name != "submit" && name != "invalid" && (loan || name != "placeholder"))
            throw std::runtime_error("Invalid payment action");
        BankTransferSubmission submission;
        if (!loan) submission = truncate(frame);
        if (name == "placeholder") return;
        if (name == "invalid") return frame.show("invalid", now);
        const auto end = argument.data() + argument.size();
        const auto parsed = std::from_chars(argument.data(), end, submission.amount);
        if (parsed.ec != std::errc{} || parsed.ptr != end || (loan && submission.amount <= 0))
            throw std::runtime_error("Invalid payment amount");
        if (loan) submitLoan(dialog, submission.amount, now);
        else submit(dialog, submission, now);
    }
};

} // namespace

std::unique_ptr<DialogForm> prepareBankPayment(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
    MessageBox &messages, GameSession &session, std::uint32_t now, std::optional<LoanOperation> loan,
    const ContentSet *views, std::string_view operation) {
    if (operation != bankPaymentOperation && (!loan || operation != bankLoanOperation(*loan)))
        throw std::runtime_error("Invalid bank payment destination");
    auto payment = std::make_shared<Payment>(*shared.content, session, loan, operation);
    DialogForm::Source source{
        [payment] { return payment->scope(); },
        [payment](const ViewForm &form) { return payment->input(form); },
        [payment](DialogForm &dialog, const ViewCommand &command, std::uint32_t time) { payment->apply(dialog, command, time); },
    };
    return std::make_unique<DialogForm>(renderer, shared, buttons, messages, views ? *views : *shared.content,
        payment->model({"edit", 0, payment->customer.loan, now}), std::move(source));
}
} // namespace HackerElite
