// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/finance_pane.h"
#include "app/view_audio.h"
#include "game/player_financial.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
int selectedRow(const SessionState &model, const std::vector<FinancialAccountReference> &accounts) {
    const auto it = std::ranges::find_if(accounts, [&](const auto &ref) {
        return ref.bank == model.account.bank && ref.number == model.account.number;
    });
    return it == accounts.end() ? 0 : int(it - accounts.begin()) + 1;
}
} // namespace

FinancePane::FinancePane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                         ButtonManager &buttons, MessageBox &messages, const GameSession &session,
                         std::uint32_t now, std::string_view route, ScriptCancellation cancellation,
                         std::shared_ptr<const ContentSet> retainedContent)
    : _session(session), _buttons(buttons), _messages(messages), _cancellation(std::move(cancellation)),
      _revision(session.revision()), _now(now),
      _retainedContent(std::move(retainedContent)),
      _form(std::make_shared<GameEntry::Form>(content, route, GameEntry::Form::Direct::Desktop, snapshot)),
      _view(renderer, ViewSource(shared, _form->content), buttons, messages, _form->target,
            [this, form = std::weak_ptr(_form)](const auto &action, int row) {
                if (form.lock()) activate(action, row);
            }) {
    if (!session.state()) throw std::runtime_error("Finance requires a live session");
    _agent = session.state()->profile.registration.name;
    if (!live()) throw std::runtime_error("Finance requires a booted session");
    compose(*session.state(), true, false);
}

std::unique_ptr<FinancePane> FinancePane::prepareReload(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                                        const ContentSet &content, std::uint32_t now) const {
    if (!live()) throw std::runtime_error("Finance reload is inactive");
    auto next = std::make_unique<FinancePane>(renderer, shared, content, _buttons, _messages, _session, now,
                                              _form->operation, _cancellation);
    if (!_balances.empty()) next->compose(*_session.state(), false, false);
    return next;
}

bool FinancePane::live() const {
    const auto *state = _session.state();
    return !(_cancellation && _cancellation->load()) && state && state->bootComplete &&
           _session.revision() == _revision && state->profile.registration.name == _agent;
}

bool FinancePane::registered() const {
    return std::ranges::all_of(_view.registrations(), [this](const auto &b) { return _buttons.contains(b); });
}

void FinancePane::checkControls() const {
    if (!registered()) throw std::runtime_error("Finance registrations changed");
}

void FinancePane::compose(const SessionState &model, bool initial, bool preview) {
    using enum ScriptKind;
    const bool linked = model.financial && model.financial->playerAccounts;
    std::vector<FinancialAccountReference> accounts;
    if (linked) accounts = *model.financial->playerAccounts;
    else accounts.push_back({model.account.bank, model.account.number});

    std::vector<std::int32_t> balances;
    std::optional<std::uint32_t> delay;
    ViewList::Model view{int(accounts.size()), false, false, {}, {}};
    view.layout = ViewList::Layout::Form;
    view.grid = true;
    view.preview = preview;
    view.selectedRow = selectedRow(model, accounts);
    view.extra = {std::int64_t(_now), std::int64_t(_balances.size())};
    if (initial) view.bindings.push_back(ViewAudio::cue("close_sound", _closeSound));
    view.bindings.push_back({"refresh_after", {Integer}, Nil, [&](auto args) -> ScriptValue {
        if (delay) throw std::runtime_error("Duplicate refresh request");
        delay = ViewArguments::number(args[0], 0, INT32_MAX);
        return {};
    }});
    if (!initial) {
        const auto total = linked ? playerBalance(_form->content, model, _cancellation) : model.account.balance;
        for (const auto &ref : accounts) {
            if (!linked) {
                balances.push_back(model.account.balance);
                continue;
            }
            const auto summary = model.financialAccount(ref);
            if (!summary) throw std::runtime_error("Finance account is missing");
            balances.push_back(summary->balance);
        }
        view.number = [&, total](int index, std::string_view field) -> std::int64_t {
            if (!index && field == "total") return total;
            if (index && field == "number") return accounts.at(index - 1).number;
            if (index && field == "balance") return balances.at(index - 1);
            if (index && field == "previous") return _balances.at(index - 1);
            throw std::runtime_error("Unknown Finance value");
        };
        view.bindings.push_back({"bank", {Integer}, String, [&](auto args) {
            return accounts.at(ViewArguments::number(args[0], 1, view.count) - 1).bank;
        }});
    }
    view.accept = [this] {
        if (!live()) throw std::runtime_error("Finance preparation was cancelled");
    };
    _view.compose(_form->page, "", view, _now);
    if (preview) return;
    _accounts.swap(accounts);
    _balances.swap(balances);
    _delay = delay;
    _start = _now;
}

void FinancePane::preflight(const SessionState &model) {
    if (!live() || _failed) throw std::runtime_error("Finance view is inactive");
    checkControls();
    compose(model, false, true);
}

void FinancePane::failure(const std::exception &why) {
    _failed = true;
    _request.reset();
    _error = why.what();
    _view.showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", _now);
}

void FinancePane::activate(const std::string &action, int row) {
    if (!live() || _failed || _request || _messages.visible()) return;
    try {
        checkControls();
        const bool current = row && selectedRow(*_session.state(), _accounts) == row;
        const std::array<ScriptValue, 4> args{_form->page, action, current, std::int64_t(row)};
        const auto command = _form->submit(args).command;
        if (!command) return;
        if (!command->argument.empty()) throw std::runtime_error("Unexpected Finance argument");
        if (command->name == "close") _request = Close{};
        else if (row && (command->name == "select" || command->name == "dial")) {
            using enum FinanceAccountAction::Kind;
            _request = FinanceAccountAction{command->name == "select" ? Select : Dial, _accounts.at(row - 1)};
        } else throw std::runtime_error("Invalid Finance command");
    } catch (const std::exception &why) {
        failure(why);
    }
}

void FinancePane::update(std::uint32_t now) {
    _now = now;
    if (!live() || _failed) return;
    try {
        checkControls();
        _view.update(now);
        if (_delay && now - _start >= *_delay) compose(*_session.state(), false, false);
    } catch (const std::exception &why) {
        failure(why);
    }
}

void FinancePane::draw() {
    if (live() && registered())
        _view.draw(selectedRow(*_session.state(), _accounts));
}

std::optional<LocalPane::Command> FinancePane::takeCommand() {
    return live() ? std::exchange(_request, {}) : std::nullopt;
}
} // namespace HackerElite
