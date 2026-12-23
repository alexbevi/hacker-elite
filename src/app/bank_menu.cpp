// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/bank_menu.h"
#include "app/view_list.h"
#include "content/view_action.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
struct BankMenu::State {
    BankMenu &menu;
    const ContentSet &content;
    std::string page;
    std::unique_ptr<ViewList> view;
    std::optional<BankAction> request;
    std::optional<std::string> error;
    bool started = false, failed = false;

    State(BankMenu &menu, const ContentSet &content)
        : menu(menu), content(content), page(content.invokeView(target, "open", {}, {})) {
        if (page.empty() || page.size() > 256) throw std::runtime_error("Invalid bank menu state");
    }
    bool current() const {
        return !menu._access.current || menu._access.current();
    }
    bool registered() const {
        return std::ranges::all_of(view->registrations(), [&](const auto &button) { return menu._buttons.contains(button); });
    }
    bool live() const { return started && !failed && current() && registered(); }
    BankAction resolve(const ViewCommand &command) const {
        const auto &access = menu._access;
        if (command.argument.empty() && access.manageAccount) {
            if (command.name == "unavailable") return BankAction::Unavailable;
            if (command.name == "account" && access.readAccount) return BankAction::Account;
            if (access.current) {
                if (command.name == "statement" && access.readStatement) return BankAction::Statement;
                if (command.name == "transfer") return BankAction::Transfer;
                if (command.name == "done") return BankAction::Leave;
            }
        }
        throw std::runtime_error("Invalid bank menu destination");
    }
    void activate(const std::string &action) {
        if (!live() || menu._messages.visible() || request) return;
        try {
            const auto &access = menu._access;
            const std::array<ScriptValue, 6> args{page, action, bool(access.current), access.manageAccount,
                                                 access.readAccount, access.readStatement};
            const auto [next, command] = handleView(content, target, args);
            if (command) request = resolve(*command);
            else if (!next.empty() && next != page) throw std::runtime_error("Unexpected bank menu state");
        } catch (const std::exception &failure) {
            error = failure.what();
        }
    }
};

BankMenu::BankMenu(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
                   const SessionHost &bank, std::uint32_t now, BankMenuAccess access, const ContentSet *views)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages), _address(bank.address),
      _owner(bank.owner), _start(now), _access(std::move(access)) {
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    _state = prepare(views ? *views : *shared.content, now);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

std::shared_ptr<BankMenu::State> BankMenu::prepare(const ContentSet &content, std::uint32_t now) {
    auto next = std::make_shared<State>(*this, content);
    next->view = std::make_unique<ViewList>(_renderer, ViewSource(_shared, content), _buttons, _messages,
        std::string(target), [weak = std::weak_ptr(next)](const std::string &action, int) {
            if (auto state = weak.lock()) state->activate(action);
        });
    ViewList::Model form{0, false, false, {}, {}};
    form.layout = ViewList::Layout::Form;
    form.extra = {formatSessionText(content, _shared.locale, _owner), bool(_access.current), _access.manageAccount,
                  _access.readAccount, _access.readStatement};
    next->view->compose(next->page, _address, form, _start);
    next->view->update(now);
    next->view->draw();
    return next;
}

void BankMenu::start() noexcept { _state->started = true; }
void BankMenu::reload(const ContentSet &content, std::uint32_t now) {
    if (!_state->live() || _messages.visible() || _state->request)
        throw std::logic_error("Bank menu is unavailable");
    ButtonManager::Replacement replacement(_buttons, registrations());
    _state = prepare(content, now);
    start();
    replacement.commit();
}

void BankMenu::update(std::uint32_t now) {
    auto &s = *_state;
    if (!s.started || s.failed || !s.current()) return;
    if (!s.registered()) {
        s.failed = true;
        s.request.reset();
        s.error = "Bank registrations changed";
    } else {
        s.view->update(now);
    }
}
void BankMenu::draw() {
    if (_state->live()) _state->view->draw();
}
bool BankMenu::animating() const { return _state->live() && _state->view->animating(); }
std::optional<BankAction> BankMenu::takeRequest() {
    return _state->live() ? std::exchange(_state->request, {}) : std::nullopt;
}
std::optional<std::string> BankMenu::takeError(std::uint32_t now) {
    if (_state->error) {
        const auto &catalogs = _shared.content->catalogs();
        showMessage(catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.title"),
                    catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.body"), now);
    }
    return std::exchange(_state->error, {});
}
std::vector<std::shared_ptr<Button>> BankMenu::registrations() const { return _state->view->registrations(); }
void BankMenu::showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
    _state->view->showError(title, body, now);
}
} // namespace HackerElite
