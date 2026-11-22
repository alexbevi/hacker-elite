// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/stock_registration_page.h"
#include "ui/button_background.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <ctime>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::array ids{"stock_registration_name", "stock_registration_password", "stock_registration_confirm"};
constexpr auto submit = "stock_registration_submit";
constexpr auto cancel = "stock_registration_cancel";
constexpr auto continueButton = "stock_registration_continue";
} // namespace

struct StockRegistrationPage::State {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    GameSession &session;
    PublicServerControls controls;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::unique_ptr<LoginInput> input;
    std::array<std::shared_ptr<Button>, ids.size()> fields;
    std::vector<RemoteText> captions;
    std::vector<std::pair<std::shared_ptr<Button>, RemoteText>> actions;
    std::vector<std::string> route;
    std::uint64_t revision, epoch = 0;
    bool confirmed, started = false;
    std::optional<Request> request;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game, bool confirmation)
        : renderer(r), shared(s), buttons(b), session(game),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          painter(r, s.assets->fonts, s.assets->theme), backgrounds(r, s.assets->theme),
          route(game.state()->route), revision(game.revision()), confirmed(confirmation) {}
    bool current() const {
        const auto *state = session.state();
        return started && state && state->connected && state->route == route && session.revision() == revision &&
            session.remoteAccessEpoch() == epoch &&
            std::ranges::all_of(controls.registrations(), [&](const auto &button) { return buttons.contains(button); });
    }
    bool interactive() { return current() && !controls.messages().visible(); }
    CatalogSelection lookup(std::string_view key) const {
        return shared.content->catalogs().lookup(shared.locale,
            "org.hackerelite.base:stock-market.registration." + std::string(key));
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
        if (!input->replace(ids.front(), lookup("initial-name").message.text))
            throw std::runtime_error("Market registration could not prepare its initial name");
    }
};

StockRegistrationPage::StockRegistrationPage(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b,
        MessageBox &m, GameSession &game, bool confirmation)
    : _state(std::make_shared<State>(r, s, b, m, game, confirmation)) {
    ButtonManager::Replacement replacement(b, std::span<const std::shared_ptr<Button>>{});
    _state->present(_state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
StockRegistrationPage::~StockRegistrationPage() = default;
void StockRegistrationPage::start() {
    _state->epoch = _state->session.remoteAccessEpoch();
    _state->started = true;
}
void StockRegistrationPage::event(const SDL_Event &event) {
    auto &page = *_state;
    if (page.interactive() && page.input) page.input->event(event);
    else if (page.interactive() && page.confirmed && event.type == SDL_EVENT_KEY_DOWN &&
             event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&page.renderer)) &&
             (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER))
        page.request = Request::Continue;
    else page.buttons.event(page.renderer, event);
}
void StockRegistrationPage::draw() {
    auto &page = *_state;
    if (page.started && !page.current()) return;
    for (const auto &caption : page.captions) page.painter.draw(caption);
    for (const auto &[button, caption] : page.actions) {
        page.backgrounds.button(caption.bounds, page.buttons.state(button));
        page.painter.draw(caption);
    }
    if (page.input) page.input->draw(std::time(nullptr));
}
bool StockRegistrationPage::current() const { return _state->current(); }
bool StockRegistrationPage::animating() const { return _state->input && _state->input->animating(); }
bool StockRegistrationPage::confirmation() const { return _state->confirmed; }
std::optional<StockRegistrationPage::Request> StockRegistrationPage::takeRequest() { return std::exchange(_state->request, {}); }
std::array<std::string, 3> StockRegistrationPage::fields() const {
    return {_state->fields[0]->caption, _state->fields[1]->caption, _state->fields[2]->caption};
}
const std::vector<std::shared_ptr<Button>> &StockRegistrationPage::registrations() const { return _state->controls.registrations(); }
} // namespace HackerElite
