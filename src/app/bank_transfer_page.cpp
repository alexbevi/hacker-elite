// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/bank_transfer_page.h"
#include "app/view_arguments.h"
#include "app/view_list.h"
#include "content/view_action.h"
#include "ui/login_input.h"
#include <algorithm>
#include <charconv>
#include <ctime>

namespace HackerElite {
namespace {
struct Presentation {
    std::string phase;
    std::int32_t paid, principal;
    std::uint32_t start;
};

struct Frame {
    const ContentSet &content;
    Presentation presentation;
    std::string page, placeholder;
    std::unique_ptr<ViewList> view;
    std::unique_ptr<LoginInput> input;
    std::map<std::string, std::shared_ptr<Button>> fields;
    std::map<std::string, std::pair<std::string, std::string>> feedback;

    Frame(const ContentSet &views, Presentation stage)
        : content(views), presentation(std::move(stage)), page(views.invokeView(BankTransferPage::target, "open", {}, {})) {
        if (page.empty() || page.size() > 256) throw std::runtime_error("Invalid payment view state");
    }
    void draw() {
        view->draw();
        if (input) input->draw(std::time(nullptr));
    }
    void show(const std::string &reason, std::uint32_t now) {
        const auto &[title, body] = feedback.at(reason);
        view->showError(title, body, now);
    }
    BankTransferSubmission truncate(const std::string &bank) {
        std::vector<InputFieldReplacement> captions;
        const auto prefix = [&](const std::string &role, std::size_t limit) {
            const auto &field = fields.at(role);
            const auto &value = field->caption;
            auto end = std::min(limit, value.size());
            // Preserve the exact protocol bytes even when the display must omit a partial character.
            while (end && end < value.size() && (static_cast<unsigned char>(value[end]) & 0xc0) == 0x80) --end;
            captions.push_back({field->id(), value.substr(0, end)});
            return value.substr(0, limit);
        };
        BankTransferSubmission request{{bank, prefix("source", 15)},
                                       {prefix("destination-bank", 23), prefix("destination-account", 15)}};
        prefix("amount", 15);
        auto display = input->prepareReplacements(captions);
        if (!display->current()) throw std::logic_error("Transfer fields changed during truncation");
        display->publish();
        return request;
    }
};
} // namespace

struct BankTransferPage::State {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    std::shared_ptr<Frame> frame;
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
        return scope() && frame && std::ranges::all_of(frame->view->registrations(),
            [&](const auto &button) { return buttons.contains(button); });
    }
    bool interactive() const {
        return started && current() && !returning && !messages.visible() && !request;
    }

    void editors(Frame &next, const Frame *previous, InputConfiguration config) {
        if (!next.fields.contains("amount") || next.fields.size() != (loan ? 1u : 4u) ||
            (!loan && (!next.fields.contains("source") || !next.fields.contains("destination-bank") ||
                       !next.fields.contains("destination-account"))))
            throw std::runtime_error("Missing payment field");
        const auto &controls = next.view->registrations();
        if (!config.submit.empty() && std::ranges::find(controls, buttons.get(config.submit)) == controls.end())
            throw std::runtime_error("Missing payment submit control");
        for (const auto &[role, field] : next.fields) {
            if (previous) field->caption = previous->fields.at(role)->caption;
            else if (role == "source") field->caption = std::to_string(customer.reference.number);
            else field->caption = next.placeholder;
        }
        for (const auto &field : config.fields) buttons.makeEditable(field.id);
        next.input = std::make_unique<LoginInput>(*SDL_GetRenderWindow(&renderer), renderer, shared.data,
            shared.assets->fonts, buttons, messages, next.content.catalogs(), shared.assets->theme,
            shared.locale, !next.view->localized(), std::move(config));
    }

    std::shared_ptr<Frame> prepare(const ContentSet &content, Presentation stage, std::uint32_t now,
                                   const Frame *previous = nullptr) {
        using enum ScriptKind;
        using ViewArguments::string;
        auto next = std::make_shared<Frame>(content, stage);
        next->view = std::make_unique<ViewList>(renderer, ViewSource(shared, content), buttons, messages,
            std::string(target), [this, weak = std::weak_ptr(next)](const std::string &action, int) {
                if (weak.lock()) activate(action);
            });
        ViewList::Model form{0, false, false, {}, {}};
        form.layout = ViewList::Layout::Form;
        form.extra = {mode(), stage.phase, customer.company, std::int64_t(customer.balance),
                      std::int64_t(stage.principal), available, std::int64_t(stage.paid)};
        InputConfiguration config;
        bool configured = false;
        if (stage.phase == "edit") {
            form.bindings = {
                {"editor", {String, String, String}, Nil, [&](auto args) -> ScriptValue {
                    const auto &id = string(args[1]);
                    const auto &style = string(args[2]);
                    if (!next->view->inputRegion(id) || (style != "text" && style != "boxed") ||
                        !next->fields.emplace(string(args[0]), buttons.get(id)).second)
                        throw std::runtime_error("Invalid payment editor");
                    config.fields.push_back({id, style == "text" ? InputFieldStyle::Text : InputFieldStyle::BoxedText});
                    return {};
                }},
                {"inputs", {String, String}, Nil, [&](auto args) -> ScriptValue {
                    if (configured) throw std::runtime_error("Duplicate payment input configuration");
                    configured = true;
                    if (!string(args[0]).empty())
                        next->placeholder = content.viewText(target, shared.locale, string(args[0])).message.text;
                    config.submit = string(args[1]);
                    if (config.submit.empty()) config.returnAction = InputReturnAction::Newline;
                    return {};
                }},
                {"feedback", {String, String, String}, Nil, [&](auto args) -> ScriptValue {
                    if (next->feedback.size() >= 8 ||
                        !next->feedback.try_emplace(string(args[0]), string(args[1]), string(args[2])).second)
                        throw std::runtime_error("Invalid payment feedback");
                    return {};
                }}
            };
        }
        next->view->compose(next->page, customer.reference.bank, form, stage.start);
        if (stage.phase == "edit") {
            if (!configured) throw std::runtime_error("Missing payment input configuration");
            editors(*next, previous, std::move(config));
        }
        next->view->update(now);
        next->draw();
        if (!scope()) throw std::logic_error("Payment form retired during presentation preflight");
        return next;
    }

    void publish(SessionBankTransfer &change, Presentation result) {
        ButtonManager::Replacement replacement(buttons, frame->view->registrations());
        auto next = prepare(frame->content, result, result.start);
        session.commitBankTransfer(change, *shared.content);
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

    void activate(const std::string &action) {
        if (!interactive()) return;
        try {
            resolve(action);
        } catch (const std::exception &failure) {
            error = failure.what();
        }
    }

    void resolve(const std::string &action) {
        const auto &fields = frame->fields;
        const std::array<ScriptValue, 8> args{frame->page, action, session.state()->speed > 0, mode(),
            frame->presentation.phase, frame->input ? fields.at("amount")->caption : std::string{},
            frame->input && !loan ? fields.at("destination-account")->caption : std::string{}, frame->placeholder};
        const auto [state, command] = handleView(frame->content, target, args);
        if (!command) {
            if (!state.empty() && state != frame->page) throw std::runtime_error("Unexpected payment state");
            return;
        }
        if (command->name == "focus" && frame->input)
            return buttons.highlight(fields.at(command->argument));
        request = *command;
    }

    void apply(const ViewCommand &command, std::uint32_t now) {
        const auto &[name, argument] = command;
        if (name == "menu" && argument.empty()) {
            returning = true;
            return;
        }
        if (!frame->input) throw std::runtime_error("Payment already completed");
        if (loan && !session.state()->speed) return;
        if (name != "submit" && name != "invalid" && (loan || name != "placeholder"))
            throw std::runtime_error("Invalid payment action");
        BankTransferSubmission submission;
        if (!loan) submission = frame->truncate(customer.reference.bank);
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
    _state->frame = _state->prepare(views ? *views : *shared.content, {"edit", 0, _state->customer.loan, now}, now);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
BankTransferPage::~BankTransferPage() = default;
void BankTransferPage::start() noexcept { _state->started = true; }

void BankTransferPage::reload(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.interactive()) throw std::logic_error("Payment page is unavailable");
    const auto focus = s.buttons.highlighted();
    ButtonManager::Replacement replacement(s.buttons, registrations());
    auto next = s.prepare(content, s.frame->presentation, now, s.frame.get());
    std::shared_ptr<Button> restore;
    for (const auto &[role, field] : s.frame->fields)
        if (field == focus) restore = next->fields.at(role);
    s.frame = std::move(next);
    replacement.commit();
    if (restore) s.buttons.highlight(restore);
}

bool BankTransferPage::event(const SDL_Event &event, std::uint32_t) {
    auto &s = *_state;
    if (!s.started || !s.current() || s.returning) return false;
    if (s.request) return true;
    if (s.frame->input && s.frame->input->event(event)) return true;
    if (!s.interactive() || event.type != SDL_EVENT_KEY_DOWN ||
        event.key.windowID != SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer))) return false;
    const bool enter = event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER;
    if (!s.frame->input && enter) s.activate("return");
    return enter || event.key.key == SDLK_ESCAPE;
}

void BankTransferPage::update(std::uint32_t now) {
    auto &s = *_state;
    if (!s.started || !s.current()) return;
    try {
        if (auto command = std::exchange(s.request, {})) s.apply(*command, now);
        s.frame->view->update(now);
    } catch (const std::exception &why) {
        s.error = why.what();
    }
}
void BankTransferPage::draw() {
    if (_state->current()) _state->frame->draw();
}
bool BankTransferPage::animating() const { return _state->frame->view->animating(); }
bool BankTransferPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> BankTransferPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> BankTransferPage::registrations() const {
    return _state->frame->view->registrations();
}
} // namespace HackerElite
