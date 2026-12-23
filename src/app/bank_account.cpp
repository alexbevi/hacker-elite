// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/bank_account.h"
#include "app/game_entry.h"
#include "app/view_arguments.h"
#include "app/view_list.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
struct BankAccountPage::Display {
    GameEntry::Form form;
    std::unique_ptr<ViewList> view;

    explicit Display(const ContentSet &content) : form(content, operation, "", "Account overview") {}
};

BankAccountPage::BankAccountPage(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
                                 GameSession &session, std::uint32_t now, std::optional<FinancialAccountReference> remote,
                                 ScriptCancellation cancellation, const ContentSet *views)
    : _renderer(renderer), _source(source), _buttons(buttons), _messages(messages), _session(session),
      _cancellation(std::move(cancellation)), _revision(session.revision()), _epoch(session.remoteAccessEpoch()),
      _lastPoll(now / 1000) {
    const auto *model = session.state();
    if (!model || !model->bootComplete || (_cancellation && _cancellation->load()))
        throw std::runtime_error("Account page requires a current booted account");
    _agent = model->profile.registration.name;
    _account = remote.value_or(FinancialAccountReference{model->account.bank, model->account.number});
    const auto *host = model->findHost(_account.bank);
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
    }
    _amounts = read();
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    _display = prepare(views ? *views : source.content, now);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

const SessionState *BankAccountPage::live() const {
    const auto *model = _session.state();
    if ((_cancellation && _cancellation->load()) || _session.revision() != _revision || !model ||
        !model->bootComplete || model->profile.registration.name != _agent) return nullptr;
    if (!_principal)
        return model->account.bank == _account.bank && model->account.number == _account.number ? model : nullptr;
    const auto *current = _session.remotePrincipal();
    return model->connected && !model->route.empty() && model->route.back() == _account.bank &&
           _session.remoteAccessEpoch() == _epoch && current && *current == *_principal ? model : nullptr;
}

bool BankAccountPage::registered() const {
    return std::ranges::all_of(_display->view->registrations(), [&](const auto &b) { return _buttons.contains(b); });
}

BankAccountPage::Amounts BankAccountPage::read() {
    const auto *model = live();
    if (!model) throw std::runtime_error("Account view authorization changed");
    if (_principal) {
        const auto value = _session.remoteBankAccount();
        if (!value || value->reference != _account) throw std::runtime_error("Account view authorization changed");
        if (!_display) _owner = value->owner;
        return {value->balance, value->loan, _session.bankLoanRate(value->loan)};
    }
    const auto &account = model->account;
    _owner = _agent;
    return {account.balance, account.loan, _session.bankLoanRate(account.loan)};
}

std::uint32_t BankAccountPage::compose(Display &display, Amounts amounts, std::uint32_t now) {
    std::uint32_t interval = 0;
    ViewList::Model form{0, false, false, {}, {}};
    form.layout = ViewList::Layout::Form;
    const auto bank = formatSessionText(display.form.content, _source.locale, _bank);
    form.extra = {bank, _owner, std::int64_t(_account.number), std::int64_t(amounts.balance),
                  std::int64_t(amounts.loan), std::int64_t(amounts.rate), _repay, _borrow};
    form.bindings.push_back({"refresh_after", {ScriptKind::Integer}, ScriptKind::Nil, [&](auto args) -> ScriptValue {
        if (interval) throw std::runtime_error("Duplicate refresh interval");
        interval = ViewArguments::number(args[0], 1, 86400);
        return {};
    }});
    form.accept = [&] {
        if (!interval || !live()) throw std::runtime_error("Account refresh missing or cancelled");
    };
    display.view->compose(display.form.page, _account.bank, form, now);
    return interval;
}

std::shared_ptr<BankAccountPage::Display> BankAccountPage::prepare(const ContentSet &content, std::uint32_t now) {
    auto next = std::make_shared<Display>(content);
    ViewSource source(_source.data, content, _source.assets, _source.resources, _source.locale, _source.localized);
    next->view = std::make_unique<ViewList>(_renderer, source, _buttons, _messages, next->form.target,
        [this, weak = std::weak_ptr(next)](const std::string &action, int) {
            if (weak.lock()) activate({"action", action});
        });
    const auto interval = compose(*next, _amounts, now);
    if (!_display) _interval = interval;
    return next;
}

void BankAccountPage::reload(const ContentSet &content, std::uint32_t now) {
    if (!live() || _failed || !registered() || _messages.visible() || _request)
        throw std::logic_error("Account view is unavailable");
    ButtonManager::Replacement replacement(_buttons, registrations());
    _display = prepare(content, now);
    replacement.commit();
}

void BankAccountPage::fail(const std::exception &failure) {
    _request.reset();
    _failed = true;
    _error = failure.what();
}

void BankAccountPage::advance(std::uint32_t now) {
    if (_failed || !live()) return;
    try {
        if (!registered()) throw std::runtime_error("Account registrations changed");
        _display->view->update(now);
        const auto seconds = now / 1000;
        if (seconds - _lastPoll < _interval) return;
        const auto amounts = read();
        _interval = compose(*_display, amounts, now);
        _amounts = amounts;
        _lastPoll = seconds;
    } catch (const std::exception &failure) {
        fail(failure);
    }
}

bool BankAccountPage::activate(const Engine::Input &input, bool repeated) {
    const auto *model = live();
    if (!model || _failed || _request || _messages.visible()) return false;
    try {
        if (!registered()) throw std::runtime_error("Account registrations changed");
        const auto [next, command] = _display->form.dispatch(input, model->speed > 0, repeated, _repay, _borrow);
        if (!command) return !next.empty();
        if (!command->argument.empty()) throw std::runtime_error("Unexpected account argument");
        if (command->name == "menu") _request = BankAction::ReturnToMenu;
        else if (command->name == "repay" && _repay) _request = BankAction::Repay;
        else if (command->name == "borrow" && _borrow) _request = BankAction::Borrow;
        else throw std::runtime_error("Invalid account action");
    } catch (const std::exception &failure) {
        fail(failure);
    }
    return true;
}

TutorialRemotePage BankAccountPage::observation() const { return _display->form.observation; }
bool BankAccountPage::event(const SDL_Event &event) {
    return event.type == SDL_EVENT_KEY_DOWN &&
           event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&_renderer)) &&
           activate({"key", SDL_GetKeyName(event.key.key)}, event.key.repeat);
}
std::optional<BankAction> BankAccountPage::takeRequest() {
    return live() ? std::exchange(_request, {}) : std::nullopt;
}
std::optional<std::string> BankAccountPage::takeError(std::uint32_t now) {
    if (_error) {
        const auto &catalogs = _source.content.catalogs();
        showMessage(catalogs.lookup(_source.locale, "hacker-elite:ui.action.failed.title"),
                    catalogs.lookup(_source.locale, "hacker-elite:ui.action.failed.body"), now);
    }
    return std::exchange(_error, {});
}
std::vector<std::shared_ptr<Button>> BankAccountPage::registrations() const { return _display->view->registrations(); }
void BankAccountPage::showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
    _display->view->showError(title, body, now);
}
void BankAccountPage::draw() {
    if (live() && registered()) _display->view->draw();
}
bool BankAccountPage::animating() const { return !_failed && live() && _display->view->animating(); }
} // namespace HackerElite
