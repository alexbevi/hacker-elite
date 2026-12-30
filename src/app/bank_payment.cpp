// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/bank_payment.h"
#include "app/view_arguments.h"
#include "game/session_command.h"
#include <algorithm>
#include <charconv>

namespace HackerElite {
namespace {
struct Presentation {
    std::string phase;
    std::int32_t paid, principal;
    std::uint32_t start;
    std::string outcome{};
};

std::string_view outcomeName(SessionBankTransferOutcome outcome) {
    using enum SessionBankTransferOutcome;
    switch (outcome) {
    case Transferred: return "transferred";
    case Refused: return "refused";
    case Unsupported: return "unsupported";
    case AccessDenied: return "access-denied";
    case ProxyDenied: return "proxy-denied";
    case Repaid: return "repaid";
    case Borrowed: return "borrowed";
    }
    throw std::logic_error("Unknown bank payment outcome");
}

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
    static constexpr std::array limits{
        std::pair{"source", 15u}, std::pair{"destination-bank", 23u},
        std::pair{"destination-account", 15u}, std::pair{"amount", 15u},
    };

    BankTransferSubmission transferFields(const ViewForm &frame, std::int32_t amount) const {
        const auto prefix = [&](const auto &field) {
            return frame.field(field.first)->caption.substr(0, field.second);
        };
        return {{customer.reference.bank, prefix(limits[0])}, {prefix(limits[1]), prefix(limits[2])}, amount};
    }

    void clipTransferEditors(ViewForm &frame) const {
        std::vector<InputFieldReplacement> captions;
        for (const auto &[role, limit] : limits) {
            const auto &field = frame.field(role);
            const auto &value = field->caption;
            auto end = std::min<std::size_t>(limit, value.size());
            // Display a complete UTF-8 prefix. The command keeps the exact protocol bytes.
            while (end && end < value.size() && (static_cast<unsigned char>(value[end]) & 0xc0) == 0x80) --end;
            captions.push_back({field->id(), value.substr(0, end)});
        }
        auto display = frame.input()->prepareReplacements(captions);
        if (!display->current()) throw std::logic_error("Transfer fields changed during truncation");
        display->publish();
    }

    ViewForm::Model model(const Presentation &stage) const {
        ViewForm::Model model{std::string(operation), customer.reference.bank,
            {mode(), stage.phase, customer.company, std::int64_t(customer.balance),
             std::int64_t(stage.principal), available, std::int64_t(stage.paid), stage.outcome}, {}, stage.start};
        if (stage.phase == "edit") {
            if (loan) model.editors = {{"amount"}};
            else model.editors = {{"source", false, std::to_string(customer.reference.number)},
                                  {"destination-bank"}, {"destination-account"}, {"amount"}};
        }
        return model;
    }

    void present(DialogForm &dialog, std::string_view outcome, std::int32_t amount, std::uint32_t now,
                 PreparedSessionCommand *change = nullptr) {
        const auto *preview = change ? change->bank()->state() : nullptr;
        const auto principalAfter = loan && preview ? preview->account.loan : customer.loan;
        const std::array<ScriptValue, 6> facts{
            std::string("feedback"), mode(), std::string(outcome), std::int64_t(amount),
            std::int64_t(principalAfter), preview != nullptr,
        };
        auto choice = handleView(dialog.form().content(), "hacker-elite:bank-payment-feedback", facts).command;
        if (!choice) throw std::runtime_error("Missing bank payment presentation");

        const auto publish = [&] { if (change) change->commit(session); };
        if (choice->name == "feedback" && !choice->argument.empty()) {
            dialog.showFeedback(choice->argument, now, publish);
        } else if (choice->name == "result" && change &&
                   (choice->argument == "success" || choice->argument == "failure")) {
            dialog.replace(model({choice->argument, loan ? amount : 0, principalAfter, now, std::string(outcome)}), publish);
            phase = std::move(choice->argument);
        } else {
            throw std::runtime_error("Invalid bank payment presentation");
        }
    }

    void submitLoan(DialogForm &dialog, std::int32_t amount, std::uint32_t now) {
        if (!session.state()->speed) return;
        const auto account = session.remoteLoanAccount(content, *loan);
        if (!account || *account != customer || session.state()->creditRating != loanRating)
            return present(dialog, "stale-quote", amount, now);
        auto change = prepareSessionCommand(session, SubmitSessionLoan{*loan, customer, loanRating, amount, content, cancellation});
        present(dialog, outcomeName(change.bank()->outcome()), amount, now, &change);
    }

    void submitTransfer(DialogForm &dialog, BankTransferSubmission submission, std::uint32_t now) {
        clipTransferEditors(dialog.form());
        const auto amount = submission.amount;
        auto change = prepareSessionCommand(session, SubmitSessionTransfer{std::move(submission), content, cancellation});
        present(dialog, outcomeName(change.bank()->outcome()), amount, now, &change);
    }

    std::vector<ScriptValue> input(const ViewForm &frame) const {
        const bool transfer = frame.input() && !loan;
        return {session.state()->speed > 0, mode(), phase,
                frame.input() ? frame.field("amount")->caption : std::string{},
                transfer ? frame.field("destination-account")->caption : std::string{}, frame.placeholder(),
                transfer ? frame.field("source")->caption : std::string{},
                transfer ? frame.field("destination-bank")->caption : std::string{}};
    }

    std::vector<ScriptHostFunction> actions(const ViewForm &frame, DialogForm::Action &staged) {
        using enum ScriptKind;
        if (!frame.input()) return {};
        if (loan) return {{"submit_loan", {Integer}, Nil, [this, &staged](auto args) -> ScriptValue {
            if (staged) throw std::runtime_error("Only one payment is allowed per action");
            const auto amount = ViewArguments::number(args[0], 1, INT32_MAX);
            staged = [this, amount](DialogForm &dialog, std::uint32_t now) {
                submitLoan(dialog, amount, now);
            };
            return {};
        }}};
        return {{"submit_transfer", {String, String, String, Integer}, Nil, [this, &frame, &staged](auto args) -> ScriptValue {
            if (staged) throw std::runtime_error("Only one payment is allowed per action");
            const auto amount = ViewArguments::number(args[3], INT32_MIN, INT32_MAX);
            BankTransferSubmission submission{
                {customer.reference.bank, ViewArguments::string(args[0])},
                {ViewArguments::string(args[1]), ViewArguments::string(args[2])}, amount};
            if (submission != transferFields(frame, amount))
                throw std::runtime_error("Transfer request does not match the current form keys");
            staged = [this, submission = std::move(submission)](DialogForm &dialog, std::uint32_t now) mutable {
                submitTransfer(dialog, std::move(submission), now);
            };
            return {};
        }}};
    }

    DialogForm::Action legacy(const ViewForm &frame, const ViewCommand &command) {
        const auto &[name, argument] = command;
        if (name == "menu" && (argument.empty() || argument == "bank.customer-menu"))
            return [argument](DialogForm &dialog, std::uint32_t) { dialog.close(argument); };
        if (!frame.input()) throw std::runtime_error("Payment already completed");
        if (name == "invalid" || (name == "placeholder" && !loan)) {
            return [this, invalid = name == "invalid"](DialogForm &dialog, std::uint32_t now) {
                if (loan && !session.state()->speed) return;
                if (!loan) clipTransferEditors(dialog.form());
                if (invalid) present(dialog, "invalid-amount", 0, now);
            };
        }
        if (name != "submit") throw std::runtime_error("Invalid payment action");
        return [this, argument](DialogForm &dialog, std::uint32_t now) {
            if (loan && !session.state()->speed) return;
            std::int32_t amount = 0;
            const auto end = argument.data() + argument.size();
            const auto parsed = std::from_chars(argument.data(), end, amount);
            if (parsed.ec != std::errc{} || parsed.ptr != end || (loan && amount <= 0)) {
                if (!loan) clipTransferEditors(dialog.form());
                throw std::runtime_error("Invalid payment amount");
            }
            if (loan) submitLoan(dialog, amount, now);
            else submitTransfer(dialog, transferFields(dialog.form(), amount), now);
        };
    }
};

} // namespace

std::unique_ptr<DialogForm> prepareBankPayment(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
    MessageBox &messages, GameSession &session, std::uint32_t now, std::optional<LoanOperation> loan,
    const ContentSet *views, std::string_view operation) {
    const auto &content = views ? *views : *shared.content;
    const bool registered = loan ? operation == bankLoanOperation(*loan) || operation == bankPaymentOperation
        : operation == bankPaymentOperation || GameEntry::lookup(content, operation).adapter == bankPaymentOperation;
    if (!registered) throw std::runtime_error("Invalid bank payment destination");
    auto payment = std::make_shared<Payment>(*shared.content, session, loan, operation);
    DialogForm::Source source{
        [payment] { return payment->scope(); },
        [payment](const ViewForm &form) { return payment->input(form); },
        [payment](const ViewForm &form, DialogForm::Action &stage) { return payment->actions(form, stage); },
        [payment](const ViewForm &form, const ViewCommand &command) { return payment->legacy(form, command); },
    };
    return std::make_unique<DialogForm>(renderer, shared, buttons, messages, content,
        payment->model({"edit", 0, payment->customer.loan, now}), std::move(source));
}
} // namespace HackerElite
