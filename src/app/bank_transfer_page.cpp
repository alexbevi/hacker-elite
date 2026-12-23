// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/bank_transfer_page.h"
#include "app/view_form.h"
#include <algorithm>
#include <charconv>

namespace HackerElite {
namespace {
struct Presentation {
    std::string phase;
    std::int32_t paid, principal;
    std::uint32_t start;
};

} // namespace

struct BankTransferPage::State {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    std::unique_ptr<ViewForm> frame;
    std::string phase = "edit";
    std::shared_ptr<std::atomic_bool> cancellation = std::make_shared<std::atomic_bool>(false);
    RemoteBankAccount customer;
    RemotePrincipal principal;
    std::vector<std::string> route;
    std::uint64_t revision, access;
    std::optional<ViewCommand> request;
    std::optional<std::string> error;
    std::optional<LoanOperation> loan;
    unsigned loanRating = 0;
    std::int64_t available = 0;
    bool started = false, returning = false;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &g,
          std::optional<LoanOperation> operation)
        : renderer(r), shared(s), buttons(b), messages(m), session(g), revision(g.revision()), loan(operation) {
        const auto snapshot = loan ? g.remoteLoanAccount(*s.content, *loan) : g.remoteBankTransferSource();
        const auto *identity = g.remotePrincipal();
        if (!g.usesGameplay(*s.content) || !snapshot || !identity)
            throw std::logic_error("Transfer form requires a canonical customer grant");
        customer = *snapshot;
        principal = *identity;
        route = g.state()->route;
        access = g.remoteAccessEpoch();
        loanRating = g.state()->creditRating;
        if (loan == LoanOperation::Borrow)
            available = g.availableLoanCredit(customer, *s.content, cancellation);
    }
    ~State() { cancellation->store(true); }

    std::string mode() const {
        if (!loan) return "transfer";
        return *loan == LoanOperation::Borrow ? "borrowing" : "repayment";
    }
    bool scope() const {
        const auto *world = session.state();
        const auto *identity = session.remotePrincipal();
        return !cancellation->load() && world && world->bootComplete && world->connected &&
            world->route == route && session.revision() == revision && session.remoteAccessEpoch() == access &&
            identity && *identity == principal && session.usesGameplay(*shared.content);
    }
    bool current() const {
        return scope() && frame && std::ranges::all_of(frame->registrations(),
            [&](const auto &button) { return buttons.contains(button); });
    }
    bool interactive() const {
        return started && current() && !returning && !messages.visible() && !request;
    }

    BankTransferSubmission truncate() {
        std::vector<InputFieldReplacement> captions;
        const auto prefix = [&](const std::string &role, std::size_t limit) {
            const auto &field = frame->field(role);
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
        auto display = frame->input()->prepareReplacements(captions);
        if (!display->current()) throw std::logic_error("Transfer fields changed during truncation");
        display->publish();
        return request;
    }

    std::unique_ptr<ViewForm> prepare(const ContentSet &content, const Presentation &stage) {
        ViewForm::Model model{ViewForm::Route{operation}, customer.reference.bank,
            {mode(), stage.phase, customer.company, std::int64_t(customer.balance),
             std::int64_t(stage.principal), available, std::int64_t(stage.paid)}, {}, stage.start};
        if (stage.phase == "edit") {
            if (loan) model.editors = {{"amount"}};
            else model.editors = {{"source", false, std::to_string(customer.reference.number)},
                                  {"destination-bank"}, {"destination-account"}, {"amount"}};
        }
        auto next = std::make_unique<ViewForm>(renderer, shared, content, buttons, messages, std::move(model),
            [this](const std::string &action) { activate({"action", action}); });
        if (!scope()) throw std::logic_error("Payment form retired during presentation preflight");
        return next;
    }

    void publish(SessionBankTransfer &change, Presentation result) {
        ButtonManager::Replacement replacement(buttons, frame->registrations());
        auto next = prepare(frame->content(), result);
        session.commitBankTransfer(change, *shared.content);
        phase = std::move(result.phase);
        frame = std::move(next);
        replacement.commit();
    }

    void submitLoan(std::int32_t amount, std::uint32_t now) {
        const auto account = session.remoteLoanAccount(*shared.content, *loan);
        if (!account || *account != customer || session.state()->creditRating != loanRating)
            return frame->show("stale", now);
        const bool borrow = *loan == LoanOperation::Borrow;
        auto payment = borrow ? session.prepareLoanBorrowing(customer, amount, *shared.content, cancellation)
                              : session.prepareLoanRepayment(customer, amount, *shared.content, cancellation);
        const auto success = borrow ? SessionBankTransferOutcome::Borrowed : SessionBankTransferOutcome::Repaid;
        if (payment.outcome() != success) return frame->show("declined", now);
        publish(payment, {"success", amount, payment.state()->account.loan, now});
    }

    void submit(const BankTransferSubmission &submission, std::uint32_t now) {
        using enum SessionBankTransferOutcome;
        auto change = session.prepareBankTransfer(submission, *shared.content, cancellation);
        const auto outcome = change.outcome();
        if (outcome == Transferred || outcome == Refused) {
            publish(change, {outcome == Transferred ? "success" : "failure", 0, customer.loan, now});
            return;
        }
        session.commitBankTransfer(change, *shared.content);
        if (outcome == ProxyDenied) return frame->show("proxy", now);
        frame->show(outcome == Unsupported ? "unsupported" : "access", now);
    }

    bool activate(const Engine::Input &input, bool repeated = false) {
        if (!interactive()) return false;
        try {
            const auto action = GameEntry::handle(frame->content(), operation, input, repeated);
            if (action.empty()) return false;
            resolve(action);
        } catch (const std::exception &failure) {
            error = failure.what();
        }
        return true;
    }

    void resolve(const std::string &action) {
        const auto command = frame->handle(action, {session.state()->speed > 0, mode(), phase,
            frame->input() ? frame->field("amount")->caption : std::string{},
            frame->input() && !loan ? frame->field("destination-account")->caption : std::string{}, frame->placeholder()});
        if (!command) return;
        if (command->name == "focus" && frame->input())
            return buttons.highlight(frame->field(command->argument));
        request = *command;
    }

    void apply(const ViewCommand &command, std::uint32_t now) {
        const auto &[name, argument] = command;
        if (name == "menu" && argument.empty()) {
            returning = true;
            return;
        }
        if (!frame->input()) throw std::runtime_error("Payment already completed");
        if (loan && !session.state()->speed) return;
        if (name != "submit" && name != "invalid" && (loan || name != "placeholder"))
            throw std::runtime_error("Invalid payment action");
        BankTransferSubmission submission;
        if (!loan) submission = truncate();
        if (name == "placeholder") return;
        if (name == "invalid") return frame->show("invalid", now);
        const auto end = argument.data() + argument.size();
        const auto parsed = std::from_chars(argument.data(), end, submission.amount);
        if (parsed.ec != std::errc{} || parsed.ptr != end || (loan && submission.amount <= 0))
            throw std::runtime_error("Invalid payment amount");
        if (loan) submitLoan(submission.amount, now);
        else submit(submission, now);
    }
};

BankTransferPage::BankTransferPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                   MessageBox &messages, GameSession &session, std::uint32_t now,
                                   std::optional<LoanOperation> loan, const ContentSet *views)
    : _state(std::make_unique<State>(renderer, shared, buttons, messages, session, loan)) {
    ButtonManager::Replacement replacement(buttons, {});
    _state->frame = _state->prepare(views ? *views : *shared.content, {"edit", 0, _state->customer.loan, now});
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
BankTransferPage::~BankTransferPage() = default;
void BankTransferPage::start() noexcept { _state->started = true; }
TutorialRemotePage BankTransferPage::observation() const { return _state->frame->observation(); }

void BankTransferPage::reload(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.interactive()) throw std::logic_error("Payment page is unavailable");
    s.frame->reload(content, now);
}

bool BankTransferPage::event(const SDL_Event &event, std::uint32_t) {
    auto &s = *_state;
    if (!s.started || !s.current() || s.returning) return false;
    if (s.request) return true;
    if (s.frame->input() && s.frame->input()->event(event)) return true;
    return event.type == SDL_EVENT_KEY_DOWN &&
           event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer)) &&
           s.activate({"key", SDL_GetKeyName(event.key.key)}, event.key.repeat);
}

void BankTransferPage::update(std::uint32_t now) {
    auto &s = *_state;
    if (!s.started || !s.current()) return;
    try {
        if (auto command = std::exchange(s.request, {})) s.apply(*command, now);
        s.frame->update(now);
    } catch (const std::exception &why) {
        s.error = why.what();
    }
}
void BankTransferPage::draw() {
    if (_state->current()) _state->frame->draw();
}
bool BankTransferPage::animating() const { return _state->frame->animating(); }
bool BankTransferPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> BankTransferPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> BankTransferPage::registrations() const {
    return _state->frame->registrations();
}
} // namespace HackerElite
