// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/account_registration_page.h"
#include "ui/button_background.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <ctime>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::array marketFields{"stock_registration_name", "stock_registration_password", "stock_registration_confirm"};
constexpr std::array bankFields{"bank_registration_name", "bank_registration_password", "bank_registration_confirm"};
} // namespace

struct AccountRegistrationPage::State {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    const GameSession &session;
    PublicServerControls controls;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::unique_ptr<LoginInput> input;
    std::array<std::shared_ptr<Button>, marketFields.size()> fields;
    std::vector<RemoteText> captions;
    std::vector<std::pair<std::shared_ptr<Button>, RemoteText>> actions;
    std::vector<std::string> route;
    std::uint64_t revision, epoch = 0;
    Service service;
    bool confirmed, started = false;
    std::optional<Request> request;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, const GameSession &game,
          Service kind, bool confirmation)
        : renderer(r), shared(s), buttons(b), session(game),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          painter(r, s.assets->fonts, s.assets->theme), backgrounds(r, s.assets->theme),
          route(game.state()->route), revision(game.revision()), service(kind), confirmed(confirmation) {}
    bool current() const {
        const auto *state = session.state();
        return started && state && state->connected && state->route == route && session.revision() == revision &&
            session.remoteAccessEpoch() == epoch &&
            std::ranges::all_of(controls.registrations(), [&](const auto &button) { return buttons.contains(button); });
    }
    bool interactive() { return current() && !controls.messages().visible(); }
    CatalogSelection lookup(std::string_view key) const {
        const auto prefix = service == Service::Bank ? "org.hackerelite.base:bank.registration."
                                                     : "org.hackerelite.base:stock-market.registration.";
        return shared.content->catalogs().lookup(shared.locale, prefix + std::string(key));
    }
    RemoteText text(std::string_view key, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(shared.data, shared.assets->fonts, lookup(key), style, bounds, false);
    }
    void action(const std::shared_ptr<State> &self, const char *id, std::string_view key, SDL_Rect bounds, Request next) {
        auto button = controls.add(id, bounds);
        auto caption = text(key, RemoteTextStyle::Button, bounds);
        button->caption = caption.text;
        button->on(PointerAction::Up, [weak = std::weak_ptr<State>(self), next](Button &) {
            if (const auto page = weak.lock(); page && page->interactive()) page->request = next;
        });
        actions.emplace_back(std::move(button), std::move(caption));
    }
    void present(const std::shared_ptr<State> &self) {
        const bool bank = service == Service::Bank;
        const auto &ids = bank ? bankFields : marketFields;
        const auto submit = bank ? "bank_registration_submit" : "stock_registration_submit";
        const auto cancel = bank ? "bank_registration_cancel" : "stock_registration_cancel";
        const auto continueButton = bank ? "bank_registration_continue" : "stock_registration_continue";
        captions.push_back(text(confirmed ? "created" : "title", RemoteTextStyle::Title, {70, 65, 370, 30}));
        if (confirmed) {
            captions.push_back(text("confirmation", RemoteTextStyle::Body, {70, 111, 370, 90}));
            action(self, continueButton, "continue", {70, 230, 125, 24}, Request::Continue);
            return;
        }
        constexpr std::array labels{"name", "password", "repeat"};
        InputConfiguration layout{{}, submit};
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto y = 123 + static_cast<int>(i) * 48;
            captions.push_back(text(labels[i], RemoteTextStyle::Subtitle, {70, y, 145, 24}));
            fields[i] = controls.add(ids[i], {232, y, 213, 24});
            buttons.makeEditable(ids[i]);
            layout.fields.push_back({ids[i], i == 0 ? InputFieldStyle::BoxedText : InputFieldStyle::Password});
        }
        action(self, submit, "create", {70, 287, 148, 24}, Request::Submit);
        action(self, cancel, "cancel", {232, 287, 100, 24}, Request::Cancel);
        input = std::make_unique<LoginInput>(*SDL_GetRenderWindow(&renderer), renderer, shared.data, shared.assets->fonts,
            buttons, controls.messages(), shared.content->catalogs(), shared.assets->theme, shared.locale, false,
            std::move(layout));
        if (!bank && !input->replace(ids.front(), lookup("initial-name").message.text))
            throw std::runtime_error("Market registration could not prepare its initial name");
    }
};

AccountRegistrationPage::AccountRegistrationPage(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b,
        MessageBox &m, const GameSession &game, Service service, bool confirmation)
    : _state(std::make_shared<State>(r, s, b, m, game, service, confirmation)) {
    ButtonManager::Replacement replacement(b, std::span<const std::shared_ptr<Button>>{});
    _state->present(_state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
AccountRegistrationPage::~AccountRegistrationPage() = default;
void AccountRegistrationPage::start() {
    _state->epoch = _state->session.remoteAccessEpoch();
    _state->started = true;
}
void AccountRegistrationPage::event(const SDL_Event &event) {
    auto &page = *_state;
    if (page.interactive() && page.input) page.input->event(event);
    else if (page.interactive() && page.confirmed && event.type == SDL_EVENT_KEY_DOWN &&
             event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&page.renderer)) &&
             (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER))
        page.request = Request::Continue;
    else page.buttons.event(page.renderer, event);
}
void AccountRegistrationPage::draw() {
    auto &page = *_state;
    if (page.started && !page.current()) return;
    for (const auto &caption : page.captions) page.painter.draw(caption);
    for (const auto &[button, caption] : page.actions) {
        page.backgrounds.button(caption.bounds, page.buttons.state(button));
        page.painter.draw(caption);
    }
    if (page.input) page.input->draw(std::time(nullptr));
}
bool AccountRegistrationPage::current() const { return _state->current(); }
bool AccountRegistrationPage::animating() const { return _state->input && _state->input->animating(); }
bool AccountRegistrationPage::confirmation() const { return _state->confirmed; }
AccountRegistrationPage::Service AccountRegistrationPage::service() const { return _state->service; }
std::optional<AccountRegistrationPage::Request> AccountRegistrationPage::takeRequest() { return std::exchange(_state->request, {}); }
std::array<std::string, 3> AccountRegistrationPage::fields() const {
    return {_state->fields[0]->caption, _state->fields[1]->caption, _state->fields[2]->caption};
}
const std::vector<std::shared_ptr<Button>> &AccountRegistrationPage::registrations() const { return _state->controls.registrations(); }
} // namespace HackerElite
