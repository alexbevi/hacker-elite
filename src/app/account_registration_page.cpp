// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/account_registration_page.h"
#include "app/view_form.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
struct AccountRegistrationPage::State {
    SDL_Renderer &renderer;
    ButtonManager &buttons;
    MessageBox &messages;
    const GameSession &session;
    std::vector<std::string> route;
    std::uint64_t revision, epoch = 0;
    Service service;
    bool confirmed, started = false;
    std::optional<Request> request;
    std::optional<std::string> error;
    std::unique_ptr<ViewForm> form;

    State(SDL_Renderer &r, ButtonManager &b, MessageBox &m, const GameSession &game, Service kind, bool confirmation)
        : renderer(r), buttons(b), messages(m), session(game), route(game.state()->route), revision(game.revision()),
          service(kind), confirmed(confirmation) {}

    std::vector<ScriptValue> context() const {
        return {confirmed, std::string(service == Service::Bank ? "bank" : "stock")};
    }
    bool current() const {
        const auto *state = session.state();
        return started && state && state->connected && state->route == route && session.revision() == revision &&
            session.remoteAccessEpoch() == epoch &&
            std::ranges::all_of(form->registrations(), [&](const auto &button) { return buttons.contains(button); });
    }
    bool interactive() const { return current() && !messages.visible() && !request; }

    void activate(const Engine::Input &input, bool repeated = false) {
        if (!interactive()) return;
        try {
            const auto action = GameEntry::handle(form->content(), operation(service), input, repeated);
            if (action.empty()) return;
            const auto command = form->handle(action, context());
            if (!command) return;
            if (!command->argument.empty()) throw std::runtime_error("Unexpected registration argument");
            if (confirmed && command->name == "continue") request = Request::Continue;
            else if (!confirmed && command->name == "submit") request = Request::Submit;
            else if (!confirmed && command->name == "cancel") request = Request::Cancel;
            else throw std::runtime_error("Invalid registration action");
        } catch (const std::exception &failure) {
            error = failure.what();
        }
    }
};

AccountRegistrationPage::AccountRegistrationPage(SDL_Renderer &renderer, const CatalogLoginData &shared,
        ButtonManager &buttons, MessageBox &messages, const GameSession &game, Service service, bool confirmation,
        std::uint32_t now, const ContentSet *views)
    : _state(std::make_unique<State>(renderer, buttons, messages, game, service, confirmation)) {
    ButtonManager::Replacement replacement(buttons, {});
    ViewForm::Model model{ViewForm::Route{operation(service)}, _state->route.back(), _state->context(), {}, now};
    if (!confirmation) model.editors = {{"name"}, {"password", true}, {"confirm", true}};
    _state->form = std::make_unique<ViewForm>(renderer, shared, views ? *views : *shared.content, buttons, messages,
        std::move(model), [this](const std::string &action) { _state->activate({"action", action}); });
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
AccountRegistrationPage::~AccountRegistrationPage() = default;
void AccountRegistrationPage::start() {
    _state->epoch = _state->session.remoteAccessEpoch();
    _state->started = true;
}
void AccountRegistrationPage::reload(const ContentSet &content, std::uint32_t now) {
    if (!_state->interactive()) throw std::logic_error("Registration is unavailable");
    _state->form->reload(content, now);
}
void AccountRegistrationPage::event(const SDL_Event &event) {
    auto &page = *_state;
    if (page.interactive()) {
        if (auto *editor = page.form->input()) {
            editor->event(event);
            return;
        }
        if (event.type == SDL_EVENT_KEY_DOWN &&
            event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&page.renderer))) {
            page.activate({"key", SDL_GetKeyName(event.key.key)}, event.key.repeat);
            return;
        }
    }
    page.buttons.event(page.renderer, event);
}
void AccountRegistrationPage::update(std::uint32_t now) {
    if (!current()) return;
    try {
        _state->form->update(now);
    } catch (const std::exception &failure) {
        _state->error = failure.what();
    }
}
void AccountRegistrationPage::draw() {
    if (current()) _state->form->draw();
}
void AccountRegistrationPage::reject(std::uint32_t now) { _state->form->show("rejected", now); }
bool AccountRegistrationPage::current() const { return _state->current(); }
bool AccountRegistrationPage::animating() const { return current() && _state->form->animating(); }
TutorialRemotePage AccountRegistrationPage::observation() const { return _state->form->observation(); }
bool AccountRegistrationPage::confirmation() const { return _state->confirmed; }
AccountRegistrationPage::Service AccountRegistrationPage::service() const { return _state->service; }
std::optional<AccountRegistrationPage::Request> AccountRegistrationPage::takeRequest() {
    return current() ? std::exchange(_state->request, {}) : std::nullopt;
}
std::optional<std::string> AccountRegistrationPage::takeError() { return std::exchange(_state->error, {}); }
std::array<std::string, 3> AccountRegistrationPage::fields() const {
    const auto &form = *_state->form;
    return {form.field("name")->caption, form.field("password")->caption, form.field("confirm")->caption};
}
std::vector<std::shared_ptr<Button>> AccountRegistrationPage::registrations() const { return _state->form->registrations(); }
} // namespace HackerElite
