// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/bank_account.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::array<std::string_view, 4> fields{"owner", "number", "balance", "loan"};
constexpr std::array<std::string_view, 4> valueIds{"accountscreen_accountname", "accountscreen_accountnumber",
                                                   "accountscreen_balance", "accountscreen_loan"};
constexpr SDL_Rect titleBounds{80, 60, 350, 25}, subtitleBounds{80, 80, 350, 20}, rateBounds{300, 225, 80, 15},
    closeBounds{150, 300, 100, 15}, repaymentBounds{270, 295, 175, 25}, borrowingBounds{270, 330, 175, 25};
SDL_Rect valueBounds(unsigned index) { return {190, 150 + static_cast<int>(index) * 25, index ? 100 : 200, 15}; }
SDL_Rect labelBounds(unsigned index) { return {70, 150 + static_cast<int>(index) * 25, 100, 15}; }
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct Page {
    RemoteText title, subtitle, close, rate;
    std::optional<RemoteText> repayment, borrowing;
    std::array<RemoteText, 4> labels, values;
    std::array<std::string, 4> tooltips;
    std::string closeTooltip;
};
} // namespace
struct BankAccountPage::State {
    const IcuData *data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    GameSession *session;
    PublicServerControls controls;
    std::string locale, agent, bank, owner;
    std::int64_t number;
    std::uint32_t now;
    std::uint64_t revision;
    std::uint64_t accessEpoch = 0;
    std::optional<FinancialAccountReference> remote;
    std::optional<RemotePrincipal> principal;
    bool reference, cancelled = false, failed = false, request = false;
    std::optional<LoanOperation> loan;
    ScriptCancellation cancellation;
    std::weak_ptr<State> self;
    std::unique_ptr<Page> page;
    std::optional<std::string> error;
    std::optional<std::uint32_t> lastPoll;
    enum class Call { None, Start, Advance, Activate } call = Call::None;
    State(const IcuData &d, const ContentSet &c, const FontSet &f, ButtonManager &b, MessageBox &m,
          GameSession &s, std::string language, std::uint32_t time, bool localized, ScriptCancellation token,
          std::optional<FinancialAccountReference> remoteAccount)
        : data(&d), content(&c), fonts(&f), buttons(&b), session(&s),
          controls(d, c.catalogs(), f, language, localized, {&b, &m}), locale(std::move(language)),
          agent(s.state()->profile.registration.name),
          bank(remoteAccount ? remoteAccount->bank : s.state()->account.bank), owner(agent),
          number(remoteAccount ? std::int64_t(remoteAccount->number)
                               : std::int64_t(s.state()->account.number)),
          now(time), revision(s.revision()), remote(std::move(remoteAccount)),
          reference(!localized && locale == "en"), cancellation(std::move(token)) {
        if (remote) {
            const auto value = s.remoteBankAccount();
            if (!value || value->reference != *remote || !s.remotePrincipal())
                throw std::runtime_error("Account page requires its authenticated bank account");
            owner = value->owner;
            principal = *s.remotePrincipal();
            accessEpoch = s.remoteAccessEpoch();
        }
    }
    ~State() { cancel(); }
    const SessionState *live() const {
        const auto *model = session->state();
        if (cancelled || (cancellation && cancellation->load()) || session->revision() != revision ||
            !model || !model->bootComplete || model->profile.registration.name != agent)
            return nullptr;
        if (remote) {
            const auto *current = session->remotePrincipal();
            return model->connected && !model->route.empty() && model->route.back() == bank &&
                           session->remoteAccessEpoch() == accessEpoch && current && *current == *principal
                       ? model
                       : nullptr;
        }
        return model->account.bank == bank && model->account.number == number ? model : nullptr;
    }
    void cancel() {
        cancelled = true;
        request = false;
        loan.reset();
        controls.cancel();
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = "org.hackerelite.base:desktop.bank.account." + std::string(key);
        return arguments.empty() ? content->catalogs().lookup(locale, id)
                                 : content->catalogs().format(locale, id, arguments);
    }
    RemoteText prepare(const CatalogSelection &value, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(*data, *fonts, value, style, bounds, reference);
    }
    RemoteText value(const CatalogSelection &text, SDL_Rect bounds) const {
        auto result = prepare(text, RemoteTextStyle::Text, {bounds.x + 10, bounds.y, bounds.w - 10, bounds.h});
        if (result.shaped)
            result.shaped->baseline = bounds.y + std::max(10, result.shaped->above);
        return result;
    }
    void present() {
        auto next = std::make_unique<Page>();
        next->title = prepare(catalog("title", {{"bank", formatSessionText(*content, locale, live()->findHost(bank)->owner)}}),
                              RemoteTextStyle::Title, titleBounds);
        next->subtitle = prepare(catalog("subtitle"), RemoteTextStyle::Subtitle, subtitleBounds);
        next->values[0] = value(catalog("owner", {{"owner", owner}}), valueBounds(0));
        next->values[1] = value(catalog("number", {{"number", std::int64_t(number)}}), valueBounds(1));
        for (unsigned i = 2; i < 4; ++i)
            next->values[i] = value(catalog("loading"), valueBounds(i));
        auto blank = catalog("loading");
        blank.message.text.clear();
        next->rate = value(blank, rateBounds);
        next->close = prepare(catalog("close"), RemoteTextStyle::Button, closeBounds);
        next->closeTooltip = catalog("close.tooltip").message.text;
        buttons->validateTooltip(next->closeTooltip);
        for (unsigned i = 0; i < fields.size(); ++i) {
            next->labels[i] = prepare(catalog(std::string(fields[i]) + ".label"), RemoteTextStyle::Button, labelBounds(i));
            next->tooltips[i] = catalog(std::string(fields[i]) + ".tooltip").message.text;
            buttons->validateTooltip(next->tooltips[i]);
        }
        if (remote) {
            const auto account = session->remoteLoanRepaymentAccount(*content);
            if (account && account->reference == *remote)
                next->repayment = prepare(catalog("repay"), RemoteTextStyle::Button, repaymentBounds);
            const auto borrower = session->remoteLoanAccount(*content, LoanOperation::Borrow);
            if (borrower && borrower->reference == *remote)
                next->borrowing = prepare(catalog("borrow"), RemoteTextStyle::Button, borrowingBounds);
        }
        page = std::move(next);
    }
    void poll() {
        const auto seconds = now / 1000;
        if (lastPoll && std::uint32_t(seconds - *lastPoll) <= 5)
            return;
        const auto amounts = [&] {
            if (remote) {
                const auto account = session->remoteBankAccount();
                if (!account || account->reference != *remote)
                    throw std::runtime_error("Account view authorization changed");
                return std::pair{account->balance, account->loan};
            }
            return std::pair{live()->account.balance, live()->account.loan};
        }();
        const auto rate = session->bankLoanRate(amounts.second);
        auto next = std::make_unique<Page>(*page);
        next->values[2] =
            value(catalog("balance", {{"balance", std::int64_t(amounts.first)}}), valueBounds(2));
        next->values[3] = value(catalog("loan", {{"loan", std::int64_t(amounts.second)}}), valueBounds(3));
        next->rate = value(catalog("apr", {{"rate", std::int64_t(rate)}}), rateBounds);
        std::array<std::string, 3> captions{next->values[2].text, next->values[3].text, next->rate.text};
        if (!live())
            return;
        page = std::move(next);
        if (call != Call::Start) {
            buttons->get("accountscreen_balance")->caption.swap(captions[0]);
            buttons->get("accountscreen_loan")->caption.swap(captions[1]);
            buttons->get("accountscreen_loanrate")->caption.swap(captions[2]);
        }
        lastPoll = seconds;
    }
    template <typename Operation> void invoke(Call operation, Operation prepare) {
        if (!live() || failed || (operation == Call::Activate && controls.messages().visible()))
            return;
        if (call != Call::None)
            throw std::logic_error("Account invocation is already active");
        call = operation;
        struct Invocation {
            State &owner;
            explicit Invocation(State &s) : owner(s) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() { owner.call = Call::None; }
        } invocation(*this);
        try {
            if (call != Call::Start && !std::ranges::all_of(controls.registrations(), [&](const auto &b) { return buttons->contains(b); }))
                throw std::runtime_error("Account registrations changed");
            prepare();
        } catch (const std::exception &why) {
            request = false;
            loan.reset();
            if (call == Call::Start)
                throw;
            failed = true;
            error = why.what();
            controls.showError(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                          content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now);
        }
    }
};
BankAccountPage::BankAccountPage(const IcuData &data, const ContentSet &content, std::string locale,
                                 const FontSet &fonts, ButtonManager &buttons, MessageBox &messages,
                                 GameSession &session, std::uint32_t now, bool localized,
                                 ScriptCancellation cancellation,
                                 std::optional<FinancialAccountReference> remote) {
    if (!session.state() || !session.state()->bootComplete ||
        !session.state()->findHost(remote ? remote->bank : session.state()->account.bank))
        throw std::runtime_error("Account page requires a current booted account");
    _state = std::make_shared<State>(data, content, fonts, buttons, messages, session, std::move(locale), now,
                                     localized, std::move(cancellation), std::move(remote));
    auto &s = *_state;
    s.self = _state;
    s.invoke(State::Call::Start, [&] { s.present(); s.poll(); });
    if (!s.live() || !s.page)
        throw std::runtime_error("Account preparation was cancelled");
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    const auto add = [&](std::string id, const RemoteText &text, bool passive) {
        auto control = s.controls.add(std::move(id), text.bounds);
        control->caption = text.text;
        if (passive)
            for (const auto a : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
                control->on(a, {});
        return control;
    };
    add("accountscreen_maintitle", s.page->title, true);
    add("accountscreen_subtitle", s.page->subtitle, true);
    for (unsigned i = 0; i < 4; ++i) {
        auto label = add(std::string(valueIds[i]) + "_title", s.page->labels[i], false);
        label->tooltip = s.page->tooltips[i];
        auto control = add(std::string(valueIds[i]), s.page->values[i], true);
        control->bounds = valueBounds(i);
    }
    auto rate = add("accountscreen_loanrate", s.page->rate, true);
    rate->bounds = rateBounds;
    auto close = add("accountscreen_close", s.page->close, false);
    close->tooltip = s.page->closeTooltip;
    close->on(PointerAction::Up, [weak = s.self](Button &) {
        if (auto s = weak.lock()) {
            s->invoke(State::Call::Activate, [&] { s->request = true; });
        }
    });
    const auto addLoanAction = [&](std::string id, const std::optional<RemoteText> &text, LoanOperation operation) {
        if (!text) return;
        auto control = add(std::move(id), *text, false);
        control->on(PointerAction::Up, [weak = s.self, operation](Button &) {
            if (auto s = weak.lock())
                s->invoke(State::Call::Activate, [&] { s->loan = operation; });
        });
    };
    addLoanAction("loan-repayment-open", s.page->repayment, LoanOperation::Repay);
    addLoanAction("loan-borrowing-open", s.page->borrowing, LoanOperation::Borrow);
    replacement.commit();
}
BankAccountPage::~BankAccountPage() { cancel(); }
void BankAccountPage::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void BankAccountPage::update(std::uint32_t now) {
    _state->now = now;
    _state->invoke(State::Call::Advance, [&] { _state->poll(); });
}
void BankAccountPage::escape() {
    _state->invoke(State::Call::Activate, [&] { _state->request = true; });
}
bool BankAccountPage::takeMenuRequest() { return _state->live() ? std::exchange(_state->request, false) : false; }
std::optional<LoanOperation> BankAccountPage::takeLoanRequest() {
    return _state->live() ? std::exchange(_state->loan, {}) : std::nullopt;
}
std::optional<std::string> BankAccountPage::takeError() { return std::exchange(_state->error, {}); }
const std::vector<std::shared_ptr<Button>> &BankAccountPage::registrations() const {
    return _state->controls.registrations();
}
void BankAccountPage::cancel() {
    if (_state)
        _state->cancel();
}
void BankAccountPage::showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
    _state->controls.showError(title, body, now);
}
BankAccountView::BankAccountView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme)
    : _renderer(&renderer), _text(renderer, fonts, theme), _backgrounds(renderer, theme),
      _legacy(renderer, fonts.cascade(FontRole::Small)), _foreground(theme.color("DefaultText").rgb()) {}
void BankAccountView::draw(const BankAccountPage &account) {
    const auto &s = *account._state;
    if (!s.page || !s.live())
        return;
    _text.draw(s.page->title);
    _text.draw(s.page->subtitle);
    for (unsigned i = 0; i < 4; ++i) {
        const auto &label = s.page->labels[i];
        check(SDL_SetRenderClipRect(_renderer, &label.bounds));
        _backgrounds.button(label.bounds, s.buttons->state(s.buttons->get(std::string(valueIds[i]) + "_title")));
        _text.draw(label);
    }
    const auto value = [&](const RemoteText &text) {
        if (text.legacy) {
            check(SDL_SetRenderClipRect(_renderer, &text.bounds));
            _legacy.drawLegacy(text.text, text.bounds.x, text.bounds.y + 10, _foreground);
        } else
            _text.draw(text);
    };
    for (const auto &text : s.page->values)
        value(text);
    value(s.page->rate);
    check(SDL_SetRenderClipRect(_renderer, &closeBounds));
    _backgrounds.button(closeBounds, s.buttons->state(s.buttons->get("accountscreen_close")));
    _text.draw(s.page->close);
    const auto drawLoan = [&](std::string_view id, const std::optional<RemoteText> &text) {
        if (!text) return;
        check(SDL_SetRenderClipRect(_renderer, &text->bounds));
        _backgrounds.button(text->bounds, s.buttons->state(s.buttons->get(id)));
        _text.draw(*text);
    };
    drawLoan("loan-repayment-open", s.page->repayment);
    drawLoan("loan-borrowing-open", s.page->borrowing);
}
} // namespace HackerElite
