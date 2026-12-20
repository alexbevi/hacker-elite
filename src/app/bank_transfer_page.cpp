// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/bank_transfer_page.h"
#include "app/bank_transfer_form.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <array>
#include <ctime>
#include <charconv>

namespace HackerElite {
namespace {
constexpr std::string_view transferPrefix = "org.hackerelite.base:desktop.bank.transfer.";
constexpr std::string_view repaymentPrefix = "org.hackerelite.base:desktop.bank.repayment.";
constexpr auto repaymentAmount = "loan-repayment-amount";
constexpr std::array fieldIds{"s_accno_value -1 -1", "t_ip_value 0 0", "t_accno_value 0 0", "amount_value 0 0"};
constexpr std::array fieldKeys{"source", "destination-bank", "destination-account", "amount"};
constexpr std::array fieldY{150, 200, 230, 280};
enum class Action { Transfer, Menu };
struct Label { std::shared_ptr<Button> control; RemoteText text; bool background; };
struct Frame {
    PublicServerControls controls;
    std::vector<Label> labels;
    std::unique_ptr<LoginInput> input;
    std::unique_ptr<CaptionReveal> reveal;
    std::optional<CatalogSelection> body;
    Frame(const CatalogLoginData &s, ButtonManager &b, MessageBox &m)
        : controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}) {}
};
} // namespace
struct BankTransferPage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::unique_ptr<Frame> frame;
    std::weak_ptr<State> self;
    std::shared_ptr<std::atomic_bool> cancellation = std::make_shared<std::atomic_bool>(false);
    RemoteBankAccount customer;
    RemotePrincipal principal;
    std::vector<std::string> route;
    std::uint64_t revision, access;
    std::uint32_t now;
    std::optional<Action> request;
    std::optional<std::string> error;
    bool repayment, started = false, returning = false;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &g, std::uint32_t time, bool payLoan)
        : renderer(&r), shared(&s), buttons(&b), messages(&m), session(&g),
          painter(r, s.assets->fonts, s.assets->theme), backgrounds(r, s.assets->theme),
          revision(g.revision()), access(g.remoteAccessEpoch()), now(time), repayment(payLoan) {
        const auto snapshot = repayment ? g.remoteLoanRepaymentAccount(*s.content) : g.remoteBankTransferSource();
        const auto *identity = g.remotePrincipal();
        if (!g.usesGameplay(*s.content) || !snapshot || !identity)
            throw std::logic_error("Transfer form requires a canonical customer grant");
        customer = *snapshot; principal = *identity; route = g.state()->route;
        access = g.remoteAccessEpoch();
    }
    ~State() { cancellation->store(true); }
    bool reference() const { return !shared->localized && shared->locale == "en"; }
    bool scope() const {
        const auto *world = session->state(); const auto *identity = session->remotePrincipal();
        return !cancellation->load() && world && world->bootComplete && world->connected &&
            world->route == route && session->revision() == revision && session->remoteAccessEpoch() == access &&
            identity && *identity == principal && session->usesGameplay(*shared->content);
    }
    bool current() const {
        return scope() && frame && std::ranges::all_of(frame->controls.registrations(),
            [&](const auto &button) { return buttons->contains(button); });
    }
    bool interactive() const {
        return started && current() && !returning && !messages->visible() &&
               (!repayment || session->state()->speed);
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = std::string(repayment ? repaymentPrefix : transferPrefix) + std::string(key);
        return arguments.empty() ? shared->content->catalogs().lookup(shared->locale, id)
                                : shared->content->catalogs().format(shared->locale, id, arguments);
    }
    RemoteText text(const CatalogSelection &label, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(shared->data, shared->assets->fonts, label, style, bounds, reference());
    }
    std::shared_ptr<Button> label(Frame &f, std::string id, const CatalogSelection &value,
                                  RemoteTextStyle style, SDL_Rect bounds, bool background = false) {
        auto prepared = text(value, style, bounds);
        auto control = f.controls.add(std::move(id), bounds); control->caption = value.message.text;
        for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up}) control->on(action, {});
        f.labels.push_back({control, std::move(prepared), background});
        return control;
    }
    void action(const std::shared_ptr<Button> &control, std::optional<Action> intent) {
        control->on(PointerAction::Up, [weak=self, intent](Button &) {
            if (auto s = weak.lock(); s && s->interactive() && intent) s->request = intent;
        });
        control->on(PointerAction::Down, [weak=self](Button &b) {
            if (auto s = weak.lock(); s && s->interactive()) s->buttons->press(s->buttons->get(b.id()));
        });
        control->on(PointerAction::Move, [weak=self](Button &b) {
            if (auto s = weak.lock(); s && s->interactive()) s->buttons->hover(s->buttons->get(b.id()), s->now);
        });
    }
    void tooltip(const std::shared_ptr<Button> &control, std::string_view key) {
        control->tooltip = catalog(key).message.text; buttons->validateTooltip(control->tooltip);
    }
    void titles(Frame &f, bool result, std::string_view subtitle) {
        const auto name = result ? "messagescreen_" : "dialogscreen_";
        label(f, std::string(name) + "maintitle", catalog("title", {{"bank", customer.company}}),
              RemoteTextStyle::Title, {80, 60, 350, 25});
        label(f, std::string(name) + "subtitle", catalog(subtitle), RemoteTextStyle::Subtitle, {80, 80, 350, 20});
    }
    std::unique_ptr<LoginInput> makeInput(InputConfiguration configuration) {
        return std::make_unique<LoginInput>(*SDL_GetRenderWindow(renderer), *renderer, shared->data,
            shared->assets->fonts, *buttons, *messages, shared->content->catalogs(), shared->assets->theme,
            shared->locale, reference(), std::move(configuration));
    }
    std::unique_ptr<Frame> repaymentForm() {
        auto next = std::make_unique<Frame>(*shared, *buttons, *messages);
        label(*next, "loan-repayment-title", catalog("title"), RemoteTextStyle::Title, {105, 95, 420, 30});
        label(*next, "loan-repayment-summary",
              catalog("summary", {{"cash", std::int64_t(customer.balance)}, {"principal", std::int64_t(customer.loan)}}),
              RemoteTextStyle::Body, {105, 145, 430, 55});
        label(*next, "loan-repayment-amount-label", catalog("amount"), RemoteTextStyle::Subtitle, {105, 220, 225, 22});
        auto value = next->controls.add(repaymentAmount, {105, 250, 170, 24});
        action(value, {});
        value->on(PointerAction::Up, [weak = self, field = std::weak_ptr<Button>(value)](Button &) {
            if (auto s = weak.lock(); s && s->interactive())
                s->buttons->highlight(field.lock());
        });
        buttons->makeEditable(value->id());
        auto submit = label(*next, "loan-repayment-submit", catalog("submit"), RemoteTextStyle::Button,
                            {105, 300, 160, 24}, true);
        auto cancel = label(*next, "loan-repayment-cancel", catalog("cancel"), RemoteTextStyle::Button,
                            {280, 300, 120, 24}, true);
        action(submit, Action::Transfer);
        action(cancel, Action::Menu);
        next->input = makeInput({{{repaymentAmount, InputFieldStyle::BoxedText}}, submit->id()});
        return next;
    }
    std::unique_ptr<Frame> form() {
        auto next = std::make_unique<Frame>(*shared, *buttons, *messages); titles(*next, false, "subtitle");
        const auto placeholder = catalog("placeholder").message.text;
        InputConfiguration input{{}, {}, InputReturnAction::Newline};
        for (unsigned i = 0; i < fieldIds.size(); ++i) {
            auto heading = label(*next, "bank_transfer_label_" + std::to_string(i), catalog(std::string(fieldKeys[i]) + ".label"),
                                 RemoteTextStyle::Button, {100, fieldY[i], 100, 15}, true);
            tooltip(heading, std::string(fieldKeys[i]) + ".tooltip");
            auto value = next->controls.add(fieldIds[i], {250, fieldY[i], 200, 15});
            value->caption = i ? placeholder : std::to_string(customer.reference.number);
            if (i) { tooltip(value, "placeholder"); action(value, {}); }
            else for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up}) value->on(action, {});
            buttons->makeEditable(value->id()); input.fields.push_back({value->id(), InputFieldStyle::Text});
        }
        auto transfer = label(*next, "transfer 10 -1 " + customer.reference.bank, catalog("submit.label"),
                              RemoteTextStyle::Button, {250, 330, 80, 15}, true);
        tooltip(transfer, "submit.tooltip"); action(transfer, Action::Transfer);
        auto cancel = label(*next, "cancel 3 -1 " + customer.reference.bank, catalog("cancel.label"),
                            RemoteTextStyle::Button, {350, 330, 80, 15}, true);
        tooltip(cancel, "cancel.tooltip"); action(cancel, Action::Menu);
        next->input = makeInput(std::move(input));
        return next;
    }
    std::unique_ptr<Frame> result(bool success) {
        auto next = std::make_unique<Frame>(*shared, *buttons, *messages);
        titles(*next, true, success ? "success.subtitle" : "failure.subtitle");
        next->body = catalog(success ? "success.body" : "failure.body");
        (void)text(*next->body, RemoteTextStyle::Body, {50, 120, 400, 245});
        auto empty = *next->body; empty.message.text.clear();
        label(*next, "messagescreen_message", empty, RemoteTextStyle::Body, {50, 120, 400, 245});
        next->reveal = std::make_unique<CaptionReveal>(shared->data);
        next->reveal->start(next->body->message.text, now, 2000);
        const auto caption = catalog("ok");
        const auto width = std::min(400, int(caption.message.text.size()) * 10 + 20);
        auto ok = label(*next, "messagescreen_click 3 " + customer.reference.bank, caption,
                        RemoteTextStyle::Button, {320 - width / 2, 370, width, 20}, true);
        tooltip(ok, "ok"); action(ok, Action::Menu);
        return next;
    }
    void render(Frame &value) {
        struct Restore {
            SDL_Renderer *renderer; bool clipped; SDL_Rect clip; Uint8 r, g, b, a; SDL_BlendMode blend;
            ~Restore() { SDL_SetRenderClipRect(renderer, clipped ? &clip : nullptr);
                SDL_SetRenderDrawColor(renderer, r, g, b, a); SDL_SetRenderDrawBlendMode(renderer, blend); }
        } restore{renderer, SDL_RenderClipEnabled(renderer), {}, {}, {}, {}, {}, {}};
        if (!SDL_GetRenderClipRect(renderer, &restore.clip) ||
            !SDL_GetRenderDrawColor(renderer, &restore.r, &restore.g, &restore.b, &restore.a) ||
            !SDL_GetRenderDrawBlendMode(renderer, &restore.blend)) throw std::runtime_error(SDL_GetError());
        for (const auto &item : value.labels) {
            if (!SDL_SetRenderClipRect(renderer, nullptr)) throw std::runtime_error(SDL_GetError());
            if (item.background) backgrounds.button(item.control->bounds, buttons->state(item.control));
            painter.draw(item.text);
        }
        if (!SDL_SetRenderClipRect(renderer, nullptr)) throw std::runtime_error(SDL_GetError());
        if (value.input) value.input->draw(std::time(nullptr));
    }
    void submitRepayment() {
        const auto &amountText = buttons->get(repaymentAmount)->caption;
        std::int32_t amount = 0;
        const auto end = amountText.data() + amountText.size();
        const auto parsed = std::from_chars(amountText.data(), end, amount);
        if (parsed.ec != std::errc{} || parsed.ptr != end || amount <= 0) {
            frame->controls.showError(catalog("title"), catalog("invalid"), now);
            return;
        }
        const auto currentAccount = session->remoteLoanRepaymentAccount(*shared->content);
        if (!currentAccount || *currentAccount != customer) {
            frame->controls.showError(catalog("title"), catalog("stale"), now);
            return;
        }
        auto payment = session->prepareLoanRepayment(customer, amount, *shared->content, cancellation);
        if (payment.outcome() != SessionBankTransferOutcome::Repaid) {
            frame->controls.showError(catalog("title"), catalog("declined"), now);
            return;
        }
        ButtonManager::Replacement replacement(*buttons, frame->controls.registrations());
        auto next = std::make_unique<Frame>(*shared, *buttons, *messages);
        label(*next, "loan-repayment-title", catalog("title"), RemoteTextStyle::Title, {105, 95, 420, 30});
        label(*next, "loan-repayment-result", catalog("paid", {{"amount", std::int64_t(amount)},
              {"principal", std::int64_t(payment.state()->account.loan)}}), RemoteTextStyle::Body, {105, 145, 430, 55});
        auto done = label(*next, "loan-repayment-done", catalog("done"), RemoteTextStyle::Button,
                          {105, 230, 160, 24}, true);
        action(done, Action::Menu);
        render(*next);
        if (!scope()) throw std::logic_error("Repayment form retired during presentation preflight");
        session->commitBankTransfer(payment, *shared->content);
        frame = std::move(next);
        replacement.commit();
    }
    void submit() {
        BankTransferForm values{buttons->get(fieldIds[0])->caption, buttons->get(fieldIds[1])->caption,
                                buttons->get(fieldIds[2])->caption, buttons->get(fieldIds[3])->caption};
        constexpr std::array limits{15U, 23U, 15U, 15U};
        std::array<InputFieldReplacement, 4> captions;
        for (unsigned i = 0; i < fieldIds.size(); ++i) {
            const auto &value = buttons->get(fieldIds[i])->caption;
            auto end = std::min<std::size_t>(limits[i], value.size());
            // Native truncates the caption bytes in place. Keep displayed UTF-8
            // complete while the parser observes the exact protocol prefix.
            while (end && end < value.size() && (static_cast<unsigned char>(value[end]) & 0xc0) == 0x80) --end;
            captions[i] = {fieldIds[i], value.substr(0, end)};
        }
        auto display = frame->input->prepareReplacements(captions);
        if (!display->current() || !scope()) throw std::logic_error("Transfer fields changed during truncation");
        display->publish();
        const auto parsed = parseBankTransferForm(customer.reference.bank, values, catalog("placeholder").message.text);
        if (parsed.outcome == BankTransferFormOutcome::Placeholder) return;
        if (parsed.outcome == BankTransferFormOutcome::InvalidAmount) {
            frame->controls.showError(catalog("error.title"), catalog("invalid-amount.body"), now); return;
        }
        auto change = session->prepareBankTransfer(parsed.request, *shared->content, cancellation);
        const auto outcome = change.outcome();
        if (outcome == SessionBankTransferOutcome::Transferred || outcome == SessionBankTransferOutcome::Refused) {
            ButtonManager::Replacement replacement(*buttons, frame->controls.registrations());
            auto next = result(outcome == SessionBankTransferOutcome::Transferred);
            render(*next);
            if (!scope()) throw std::logic_error("Transfer form retired during presentation preflight");
            session->commitBankTransfer(change, *shared->content);
            frame = std::move(next); replacement.commit();
        } else {
            session->commitBankTransfer(change, *shared->content);
            frame->controls.showError(catalog("error.title"), catalog(outcome == SessionBankTransferOutcome::ProxyDenied
                ? "proxy.body" : outcome == SessionBankTransferOutcome::Unsupported ? "unsupported.body" : "access.body"), now);
        }
    }
};
BankTransferPage::BankTransferPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                 MessageBox &messages, GameSession &session, std::uint32_t now, bool repayment)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now, repayment)) {
    auto &s = *_state; s.self = _state;
    ButtonManager::Replacement replacement(buttons, {});
    s.frame = repayment ? s.repaymentForm() : s.form(); s.render(*s.frame); replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
BankTransferPage::~BankTransferPage() = default;
void BankTransferPage::start() noexcept { _state->started = true; }
bool BankTransferPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state; s.now = now; if (!s.started || !s.current() || s.returning) return false;
    if (s.frame->input && s.frame->input->event(event)) return true;
    if (!s.interactive()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(s.renderer))) {
        if (!s.frame->input && (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)) {
            s.request = Action::Menu; return true;
        }
        if (event.key.key == SDLK_ESCAPE || event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) return true;
    }
    return false;
}
void BankTransferPage::update(std::uint32_t now) {
    auto &s = *_state; s.now = now; if (!s.started || !s.current()) return;
    try {
        if (const auto action = std::exchange(s.request, {})) {
            if (*action == Action::Menu) s.returning = true;
            else if (s.frame->input) {
                if (!s.repayment) s.submit();
                else if (s.interactive()) s.submitRepayment();
            }
        }
        if (s.frame->reveal && s.frame->reveal->active()) {
            s.frame->reveal->update(now); auto value = *s.frame->body; value.message.text = s.frame->reveal->text();
            auto prepared = s.text(value, RemoteTextStyle::Body, {50, 120, 400, 245});
            s.buttons->get("messagescreen_message")->caption = value.message.text;
            s.frame->labels[2].text = std::move(prepared);
        }
    } catch (const std::exception &why) { s.error = why.what(); }
}
void BankTransferPage::draw() { auto &s = *_state; if (s.current()) s.render(*s.frame); }
bool BankTransferPage::animating() const { return _state->frame->reveal && _state->frame->reveal->active(); }
bool BankTransferPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> BankTransferPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> BankTransferPage::registrations() const { return _state->frame->controls.registrations(); }
} // namespace HackerElite
