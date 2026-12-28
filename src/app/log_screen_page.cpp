// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/log_screen_page.h"
#include "app/remote_computer.h"
#include "app/view_arguments.h"
#include "app/view_list.h"
#include "ui/access_log_rows.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
using LogData = std::variant<AccessLogBank, SessionAccountLogBank>;
struct Display {
    GameEntry::Form form;
    std::unique_ptr<ViewList> view;

    Display(const ContentSet &source, std::string_view operation)
        : form(source, operation, "", "Logs", "list") {}
};
} // namespace
struct LogScreenPage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    const std::string selectedOperation;
    std::shared_ptr<Display> display;
    LogData logs;
    int count = -1, base = -1;
    std::string site = "computer";
    std::string address, title;
    std::optional<FinancialAccountReference> account;
    std::vector<std::string> route;
    AgentRegistration registration;
    std::optional<RemotePrincipal> principal;
    std::uint64_t revision, access;
    std::optional<std::uint64_t> lanConnection;
    std::optional<std::uint32_t> lanOwner;
    bool lanLogServer;
    std::uint32_t now;
    bool started = false, failed = false;
    std::optional<std::string> returning;
    std::optional<std::string> error;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, LogScreenSource source, const SessionAuthentication *pending,
          const RetainedLanMenuChoice *choice, std::string_view operation)
        : renderer(&r), shared(&s), session(&game), buttons(&b), messages(&m), selectedOperation(operation),
          revision(game.revision()), access(game.remoteAccessEpoch()), lanConnection(game.lanConnectionEpoch()),
          lanLogServer(source == LogScreenSource::Computer && game.lanLogServerPage()),
          now(time) {
        if (!game.usesGameplay(*s.content)) throw std::logic_error("Logs require the active content selection");
        if (source == LogScreenSource::BankStatement) {
            if (choice) throw std::logic_error("A retained LAN menu cannot open a bank statement");
            auto snapshot = game.remoteBankStatement();
            if (!snapshot) throw std::logic_error("Statement requires an authenticated account");
            address = snapshot->reference.bank;
            title = std::move(snapshot->company);
            account = snapshot->reference;
            site = "statement";
            logs = std::move(snapshot->logs);
        } else {
            const auto *owner = lanLogServer ? game.lanLogServerPage() : game.lanMainServerPage();
            if (owner) lanOwner = owner->id;
            auto snapshot = game.remoteComputerLogs(pending, choice);
            if (!snapshot) throw std::logic_error("Logs require an authenticated computer bank");
            address = std::move(snapshot->address);
            title = std::move(snapshot->title);
            const auto kind = connectedRemoteComputerKind(game, *game.state());
            if (kind == RemoteComputerKind::CompanyInternal || kind == RemoteComputerKind::Mainframe)
                title = game.state()->findComputer(address)->company;
            if (lanLogServer) site = "lan-log";
            else if (game.lanMainServerPage()) site = "lan-main";
            else if (kind == RemoteComputerKind::Uplink) site = "uplink";
            else if (game.state()->initializedWorld &&
                     game.state()->initializedWorld->role(address) == InitializedComputerRole::InterNic) site = "internic";
            logs = std::move(snapshot->logs);
        }
        const auto *active = pending ? &pending->principal() : game.remotePrincipal();
        if (active) principal = *active;
        else if (!choice) throw std::logic_error("Logs require a current authenticated principal");
        route = game.state()->route;
        registration = game.state()->profile.registration;
    }
    std::string_view operation() const {
        if (!selectedOperation.empty()) return selectedOperation;
        return remoteOperationName(account ? RemoteOperation::ReadBankStatement : RemoteOperation::ReadLogs);
    }
    bool attached() const {
        const auto *state = session->state();
        const auto owned = [&](const auto &list) {
            return std::ranges::all_of(list, [&](const auto &b) { return buttons->contains(b); });
        };
        return state && state->bootComplete && state->connected && state->route == route &&
            state->profile.registration == registration && session->revision() == revision &&
            owned(display->view->registrations());
    }
    bool current() const {
        const auto *identity = session->remotePrincipal();
        return identity && principal == *identity && session->remoteAccessEpoch() == access && attached();
    }
    bool retainedOnLan() const {
        return lanOwner && lanConnection && session->lanConnectionEpoch() == lanConnection &&
               session->retainsLanPage(*lanOwner) && !session->remoteIdentity() && attached();
    }
    bool interactive() const { return started && !failed && !messages->visible() && (current() || retainedOnLan()); }
    void failure(const std::exception &why) { if (!failed) error = why.what(); failed = true; }
    LogData read() const {
        if (retainedOnLan()) return preview(*session->state());
        if (account) {
            auto snapshot = session->remoteBankStatement();
            if (!snapshot || snapshot->reference != *account)
                throw std::logic_error("Statement lost its captured account authority");
            return std::move(snapshot->logs);
        }
        auto snapshot = session->remoteComputerLogs();
        if (!snapshot || snapshot->address != address)
            throw std::logic_error("Logs lost their captured computer authority");
        return std::move(snapshot->logs);
    }
    LogData preview(const SessionState &model) const {
        if (account) {
            const auto *bank = model.findFinancialBank(account->bank);
            const auto *entry = bank ? bank->find(account->number) : nullptr;
            if (!entry || !model.financialAccount(*account))
                throw std::logic_error("World publication lost its statement account");
            if (const auto *owned = std::get_if<OwnedFinancialAccount>(&entry->value)) return owned->logs;
            if (const auto *player = std::get_if<PlayerFinancialAccount>(&entry->value)) return player->logs;
            return model.account.logs;
        }
        const auto *computer = model.findComputer(address);
        if (!computer || !computer->logs) throw std::logic_error("World publication lost its computer logs");
        return *computer->logs;
    }
    std::optional<AccessLog> row(const ContentSet &content, const LogData &data, int slot) const {
        if (slot < 0) return {};
        if (const auto *bank = std::get_if<AccessLogBank>(&data))
            return slot < static_cast<int>(bank->entries().size()) ? bank->entries()[slot].visible : std::nullopt;
        const auto &entries = std::get<SessionAccountLogBank>(data).entries();
        if (slot >= static_cast<int>(entries.size()) || !entries[slot].visible) return {};
        const auto &value = *entries[slot].visible;
        if (const auto *raw = std::get_if<AccessLog>(&value)) return *raw;
        const auto &recipe = std::get<SessionAccountLog>(value);
        // The saved recipe supplies data1; the shared row adds the From wrapper.
        return AccessLog{recipe.date, recipe.source, recipe.owner, recipe.type, recipe.suspicious,
                         {formatSessionText(content, shared->locale, recipe.description), {}, {}}};
    }

    void compose(Display &next, const LogData &data, int scroll = -1, const std::function<void()> &publish = {}) {
        const auto span = std::visit([](const auto &bank) { return accessLogSpan(bank); }, data);
        const int offset = display ? display->view->offset() : 0;
        std::optional<int> anchor;
        std::map<int, std::optional<AccessLog>> visible;
        const auto entry = [&](int slot) -> const std::optional<AccessLog> & {
            if (!anchor || slot <= 0) throw std::runtime_error("Expected an anchored log row");
            if (!visible.contains(slot)) visible.emplace(slot, row(next.form.content, data, *anchor - slot + 1));
            return visible.at(slot);
        };
        ViewList::Model model{
            span.count(), false, false, [&](int slot) { return entry(slot).has_value(); },
            [](int, std::string_view) -> std::optional<CatalogSelection> { return {}; },
            [&](int slot, std::string_view field) { return logNumber(entry(slot).value(), field); },
            {site, title, std::int64_t(span.last), std::int64_t(count), std::int64_t(base),
             std::int64_t(offset), std::int64_t(scroll)}};
        model.layout = ViewList::Layout::Sparse;
        model.windowRelative = true;
        model.value = [&](int slot, std::string_view field, int word) {
            return logValue(entry(slot).value(), field, word);
        };
        using enum ScriptKind;
        model.bindings.push_back({"anchor", {Integer}, Nil, [&](auto args) -> ScriptValue {
            if (anchor) throw std::runtime_error("Duplicate log anchor");
            anchor = ViewArguments::number(args[0], -1, std::max(base, span.last));
            return {};
        }});
        if (next.view->registrations().empty()) model.bindings.push_back(next.view->feedbackBinding());
        model.accept = [&] {
            if (!anchor) throw std::runtime_error("Missing log anchor");
            if (publish) publish();
        };
        next.view->compose(next.form.page, address, model, now);
        if (display && display.get() != &next && (*anchor != base || next.view->offset() != offset))
            throw std::runtime_error("Logs reload changed the visible position");
        count = span.count();
        base = *anchor;
    }

    void refresh(LogData data, const std::function<void()> &publish = {}) {
        compose(*display, data, -1, publish);
        logs = std::move(data);
    }

    void present(const ContentSet &content) {
        std::span<const std::shared_ptr<Button>> previous;
        if (display) previous = display->view->registrations();
        ButtonManager::Replacement replacement(*buttons, previous);
        auto next = std::make_shared<Display>(content, operation());
        next->view = std::make_unique<ViewList>(*renderer, ViewSource(*shared, content), *buttons, *messages,
            next->form.target, [this, weak = std::weak_ptr(next)](const std::string &action, int index) {
                if (weak.lock()) activate({"action", action}, index);
            });
        compose(*next, logs);
        display = std::move(next);
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }

    void pick(int slot) {
        const LogBankReference reference = account ? LogBankReference(*account) : LogBankReference(ComputerLogReference{address});
        const auto bounds = display->view->slotBounds(slot);
        auto pending = session->prepareRemoteLogTarget(reference, {base - slot + 1, LogTargetPosition{bounds.x, bounds.y}},
                                                        current() ? std::nullopt : lanOwner);
        const auto outcome = pending.outcome();
        if (outcome == LogTargetOutcome::ProxyDenied || outcome == LogTargetOutcome::UnsupportedBank) {
            display->view->showFeedback(outcome == LogTargetOutcome::ProxyDenied ? "denied" : "unsupported", now);
        }
        const auto publish = [&] { session->commitLogTarget(pending); };
        if (const auto *after = pending.stateAfter()) {
            auto data = preview(*after);
            if (data != logs) return refresh(std::move(data), publish);
        }
        display->view->draw();
        publish();
    }

    bool activate(const Engine::Input &input, int index, bool repeated = false) {
        if (!interactive()) return false;
        try {
            const bool granted = current();
            const bool canClose = !lanLogServer && (granted || (retainedOnLan() && session->lanMainServerPage()));
            const auto [next, command] = display->form.dispatch(input, canClose, repeated,
                std::int64_t(index), std::int64_t(count), granted, site);
            if (!command) return !next.empty();
            if (command->name == "close" && canClose) {
                const std::string_view parent = account ? "bank.customer-menu" : "logs.parent";
                if (!command->argument.empty() && command->argument != parent)
                    throw std::runtime_error("Invalid Logs destination");
                returning = parent;
                return true;
            }
            if (!command->argument.empty()) throw std::runtime_error("Unexpected Logs argument");
            if (command->name == "scroll") compose(*display, logs, index);
            else if (command->name == "target") pick(index);
            else throw std::runtime_error("Invalid Logs action");
        } catch (const std::exception &why) { failure(why); }
        return true;
    }
};

LogScreenPage::LogScreenPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                           MessageBox &messages, GameSession &session, std::uint32_t now, LogScreenSource source,
                           const SessionAuthentication *pending, const RetainedLanMenuChoice *choice,
                           const GameEntry::SelectView &select, std::string_view selectedOperation)
    : _state(std::make_unique<State>(renderer, shared, buttons, messages, session, now, source, pending, choice,
                                     selectedOperation)) {
    const auto *views = select ? select(operation()) : nullptr;
    _state->present(views ? *views : *shared.content);
}
LogScreenPage::~LogScreenPage() = default;
void LogScreenPage::start() noexcept {
    _state->access = _state->session->remoteAccessEpoch();
    _state->started = true;
}
void LogScreenPage::reload(const ContentSet &content, std::uint32_t now) {
    if (!_state->interactive()) throw std::logic_error("Logs are unavailable");
    _state->now = now;
    _state->present(content);
}
bool LogScreenPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.interactive()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(s.renderer)))
        return s.activate({"key", SDL_GetKeyName(event.key.key)}, 0, event.key.repeat);
    s.display->view->event(event);
    return false;
}
void LogScreenPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || s.failed || (!s.current() && !s.retainedOnLan())) return;
    try {
        auto data = s.read();
        if (data != s.logs) s.refresh(std::move(data));
        s.display->view->update(now);
    } catch (const std::exception &why) { s.failure(why); }
}
void LogScreenPage::publishWorld(const SessionState &preview, const std::function<void()> &publish) {
    auto &s = *_state;
    if ((!s.current() && !s.retainedOnLan()) || s.failed || !preview.connected || preview.route != s.route)
        throw std::logic_error("World publication has stale Logs");
    auto data = s.preview(preview);
    if (data != s.logs) s.refresh(std::move(data), publish);
    else publish();
}
void LogScreenPage::draw() {
    auto &s = *_state;
    if (s.current() || s.retainedOnLan()) s.display->view->draw();
}
std::optional<std::string> LogScreenPage::takeReturn() { return std::exchange(_state->returning, {}); }
std::string_view LogScreenPage::operation() const { return _state->operation(); }
TutorialRemotePage LogScreenPage::observation() const { return _state->display->form.observation; }
bool LogScreenPage::isStatement() const noexcept { return _state->account.has_value(); }
std::optional<std::string> LogScreenPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> LogScreenPage::registrations() const { return _state->display->view->registrations(); }
} // namespace HackerElite
