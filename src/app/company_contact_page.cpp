// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/company_contact_page.h"
#include "app/public_service_page.h"
#include "app/view_list.h"
#include <algorithm>

namespace HackerElite {
struct CompanyContactPage::State {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    MessageBox &messages;
    const GameSession &session;
    std::vector<std::string> route;
    CompanyContacts contacts;
    AddButtons adds{};
    std::uint64_t revision, access = 0;
    bool started = false;
    bool bank;
    GameEntry::Form form;
    std::unique_ptr<ViewList> view;
    std::optional<Request> request;
    std::optional<std::string> error;

    static bool isBank(const SessionState &snapshot, const std::string &address) {
        const auto kind = publicServiceKind(snapshot, address);
        if (!snapshot.connected || snapshot.route.size() < 2 ||
            (kind != PublicServiceKind::Bank && kind != PublicServiceKind::Company))
            throw std::logic_error("Company contacts require a connected company or bank");
        return kind == PublicServiceKind::Bank;
    }

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, const GameSession &game,
          const SessionState &snapshot, std::string_view operation, const GameEntry::SelectView &select)
        : renderer(r), shared(s), buttons(b), messages(m), session(game), route(snapshot.route),
          contacts(companyContacts(snapshot, route.empty() ? "" : route.back())), revision(game.revision()),
          bank(isBank(snapshot, contacts.address)),
          form(*s.content, select, operation, "", "Company contacts") {}

    bool registered() const {
        return std::ranges::all_of(view->registrations(), [&](const auto &b) { return buttons.contains(b); });
    }
    bool valid() const {
        const auto *s = session.state();
        return s && s->bootComplete && !s->obituary && s->connected && s->route == route &&
            session.revision() == revision && session.remoteAccessEpoch() == access;
    }
    bool live() const { return started && registered() && valid(); }

    bool dispatch(const Engine::Input &input, bool repeated = false) {
        if (!live() || messages.visible() || request) return false;
        try {
            const auto [next, command] = form.dispatch(input, bank, repeated);
            if (!command) return !next.empty();
            if (bank && command->name == "back" && command->argument.empty()) {
                request.emplace();
                return true;
            }
            using enum CompanyContactRole;
            if (command->name != "add" || (command->argument != "director" && command->argument != "administrator"))
                throw std::runtime_error("Unknown contact command");
            const auto role = command->argument == "director" ? ManagingDirector : Administrator;
            if (!adds.visible.at(static_cast<unsigned>(role))) throw std::runtime_error("Unavailable contact");
            request = Request{role};
        } catch (const std::exception &why) {
            error = why.what();
        }
        return true;
    }
};

CompanyContactPage::CompanyContactPage(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m,
    const GameSession &game, const SessionState &snapshot, std::uint32_t now, std::optional<AddButtons> retained,
    std::string_view operation, const GameEntry::SelectView &select)
    : _state(std::make_shared<State>(r, s, b, m, game, snapshot, operation, select)) {
    auto &state = *_state;
    ViewList::Model form{0, false, false, {}, {}};
    form.layout = ViewList::Layout::Form;
    form.extra = {state.contacts.company, state.bank};
    for (unsigned i = 0; i < state.contacts.people.size(); ++i) {
        const auto &person = state.contacts.people[i];
        const bool available = retained ? retained->visible[i] :
            person.phone && std::ranges::find(snapshot.links, *person.phone) == snapshot.links.end();
        state.adds.visible[i] = available;
        form.extra.push_back(person.name ? ScriptValue(*person.name) : ScriptValue{});
        form.extra.push_back(person.phone ? ScriptValue(*person.phone) : ScriptValue{});
        form.extra.push_back(available);
    }
    ButtonManager::Replacement replacement(b, {});
    state.view = std::make_unique<ViewList>(r, ViewSource(s, state.form.content), b, m, state.form.target,
        [weak = std::weak_ptr<State>(_state)](const std::string &action, int) {
            if (auto owner = weak.lock()) owner->dispatch({"action", action});
        });
    state.view->compose(state.form.page, state.contacts.address, form, now);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
CompanyContactPage::~CompanyContactPage() = default;
void CompanyContactPage::start() noexcept {
    _state->access = _state->session.remoteAccessEpoch();
    _state->started = true;
}
bool CompanyContactPage::current() const { return _state->live(); }
std::string_view CompanyContactPage::routeName() const { return _state->form.operation; }
TutorialRemotePage CompanyContactPage::observation() const { return _state->form.observation; }
void CompanyContactPage::reload(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.live() || s.messages.visible() || s.request) throw std::logic_error("Contact page is unavailable");
    ButtonManager::Replacement replacement(s.buttons, registrations());
    CompanyContactPage next(s.renderer, s.shared, s.buttons, s.messages, s.session, *s.session.state(), now, s.adds, s.form.operation,
                            [&content](std::string_view) { return &content; });
    if (next.contacts() != contacts()) throw std::runtime_error("Company contacts changed");
    next.draw();
    next.start();
    _state.swap(next._state);
    replacement.commit();
}
bool CompanyContactPage::event(const SDL_Event &event, std::uint32_t) {
    return event.type == SDL_EVENT_KEY_DOWN &&
           event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&_state->renderer)) &&
           _state->dispatch({"key", SDL_GetKeyName(event.key.key)}, event.key.repeat);
}
void CompanyContactPage::update(std::uint32_t now) { _state->view->update(now); }
bool CompanyContactPage::animating() const { return current() && _state->view->animating(); }
std::optional<std::string> CompanyContactPage::takeError() { return std::exchange(_state->error, {}); }
std::optional<CompanyContactPage::Request> CompanyContactPage::takeRequest() {
    auto result = std::exchange(_state->request, {});
    return current() ? result : std::nullopt;
}
const CompanyContacts &CompanyContactPage::contacts() const { return _state->contacts; }
CompanyContactPage::AddButtons CompanyContactPage::afterAdding(CompanyContactRole role) const {
    auto result = _state->adds;
    result.visible.at(static_cast<unsigned>(role)) = false;
    return result;
}
std::vector<std::shared_ptr<Button>> CompanyContactPage::registrations() const {
    return _state->view->registrations();
}
void CompanyContactPage::showError(std::uint32_t now) {
    _state->view->showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", now);
}
void CompanyContactPage::draw() {
    if (_state->registered() && (!_state->started || _state->valid())) _state->view->draw();
}
} // namespace HackerElite
