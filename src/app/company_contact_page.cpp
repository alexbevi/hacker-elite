// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/company_contact_page.h"
#include "app/public_service_page.h"
#include "ui/button_background.h"
#include "ui/image_texture.h"
#include "ui/remote_text.h"
#include <algorithm>

namespace HackerElite {
namespace {
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
std::string emailName(std::string value) {
    for (auto &c : value) if (c == ' ' || c == '.' || c == '\'') c = '_';
    return value;
}
}
struct CompanyContactPage::State {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    const GameSession &session;
    PublicServerControls controls;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::weak_ptr<State> self;
    std::vector<std::string> route;
    CompanyContacts contacts;
    AddButtons adds{};
    std::uint64_t revision, access = 0;
    std::uint32_t now;
    bool started = false, reference, returnsToMenu = false;
    std::vector<RemoteText> text;
    std::array<std::unique_ptr<ImageTexture>, 3> images;
    std::array<std::shared_ptr<Button>, 2> addControls;
    std::shared_ptr<Button> back;
    std::optional<Request> request;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, const GameSession &game,
          const SessionState &snapshot, std::uint32_t time, std::optional<AddButtons> retained)
        : renderer(r), shared(s), buttons(b), session(game),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          painter(r, s.assets->fonts, s.assets->theme), backgrounds(r, s.assets->theme), route(snapshot.route),
          contacts(companyContacts(snapshot, route.empty() ? "" : route.back())), revision(game.revision()),
          now(time), reference(!s.localized && s.locale == "en") {
        const auto kind=publicServiceKind(snapshot,route.empty()?"":route.back());
        if (!snapshot.connected || route.size() < 2 ||
            (kind!=PublicServiceKind::Bank && kind!=PublicServiceKind::Company))
            throw std::logic_error("Company contact page requires a prepared company or bank destination");
        returnsToMenu=kind==PublicServiceKind::Bank;
        for (unsigned i = 0; i < 2; ++i)
            adds.visible[i] = contacts.people[i].phone &&
                std::ranges::find(snapshot.links, *contacts.people[i].phone) == snapshot.links.end();
        if (retained) adds = *retained;
    }
    bool registered() const {
        return std::ranges::all_of(controls.registrations(), [&](const auto &b) { return buttons.contains(b); });
    }
    bool valid() const {
        const auto *s = session.state();
        return s && s->bootComplete && !s->obituary && s->connected && s->route == route &&
            session.revision() == revision && session.remoteAccessEpoch() == access;
    }
    bool live() const { return started && registered() && valid(); }
    CatalogSelection lookup(std::string_view key) const {
        return shared.content->catalogs().lookup(shared.locale, "org.hackerelite.base:remote.company-contact." + std::string(key));
    }
    CatalogSelection value(std::string_view key, std::string input) const {
        return shared.content->catalogs().format(shared.locale, "org.hackerelite.base:remote.company-contact." + std::string(key), {{"value", std::move(input)}});
    }
    std::shared_ptr<Button> label(std::string id, CatalogSelection selected, RemoteTextStyle style, SDL_Rect bounds) {
        auto prepared = prepareRemoteText(shared.data, shared.assets->fonts, selected, style, bounds, reference);
        auto button = controls.add(std::move(id), bounds); button->caption = prepared.text;
        text.push_back(std::move(prepared)); return button;
    }
    void action(const std::shared_ptr<Button> &button, Request intent) {
        button->on(PointerAction::Up, [weak = self, intent](Button &) {
            if (const auto s = weak.lock(); s && s->live() && !s->controls.messages().visible()) s->request = intent;
        });
        button->on(PointerAction::Down, [weak = self](Button &b) {
            if (const auto s = weak.lock(); s && s->live()) s->buttons.press(s->buttons.get(b.id()));
        });
        button->on(PointerAction::Move, [weak = self](Button &b) {
            if (const auto s = weak.lock(); s && s->live()) s->buttons.hover(s->buttons.get(b.id()), s->now);
        });
    }
    void present() {
        label("companyscreen_maintitle", value("title", contacts.company), RemoteTextStyle::Title, {80, 60, 350, 25});
        label("companyscreen_subtitle", lookup("subtitle"), RemoteTextStyle::Subtitle, {80, 80, 350, 20});
        label("companyscreen_contactdetails", lookup("heading"), RemoteTextStyle::Title, {40, 120, 300, 25});
        const bool listed = contacts.people[0].phone && contacts.people[1].phone;
        for (unsigned i = 0; i < 2; ++i) {
            const int x = i ? 300 : 50;
            const std::string id = i ? "companyscreen_admin" : "companyscreen_md";
            const auto &person = contacts.people[i];
            label(id + "title", lookup(i ? "administrator" : "director"), RemoteTextStyle::ClippedBody, {x, 150, 150, 15});
            label(id, person.name ? value("value", *person.name) : lookup("unlisted"), RemoteTextStyle::ClippedBody, {x, 170, 150, 15});
            label(id + "email", listed ? value("email", emailName(*person.name) + "@" + emailName(contacts.company) + ".net") : lookup("unlisted"),
                RemoteTextStyle::ClippedBody, {x, 190, 250, 15});
            label(id + "tel", listed ? value("phone", *person.phone) : lookup("unlisted"), RemoteTextStyle::ClippedBody, {x, 210, 150, 15});
            if (adds.visible[i]) {
                auto button = controls.add(id + "add", {x - 15, 211, 13, 13});
                button->tooltip = lookup("add.tooltip").message.text; buttons.validateTooltip(button->tooltip);
                action(button, i ? Request::AdministratorPhone : Request::DirectorPhone); addControls[i] = std::move(button);
            }
        }
        if (adds.visible[0] || adds.visible[1]) {
            const std::array paths{"add.tif", "add_h.tif", "add_c.tif"};
            for (unsigned i = 0; i < paths.size(); ++i)
                images[i] = std::make_unique<ImageTexture>(renderer, decodeTiff(shared.resources->read("graphics/" + std::string(paths[i])), paths[i]));
        }
        if (returnsToMenu) {
            back = label("companyscreen_back", lookup("back.label"), RemoteTextStyle::Button, {300, 250, 60, 15});
            back->tooltip = lookup("back.tooltip").message.text; buttons.validateTooltip(back->tooltip); action(back, Request::Back);
        }
    }
};
CompanyContactPage::CompanyContactPage(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m,
    const GameSession &game, const SessionState &snapshot, std::uint32_t now, std::optional<AddButtons> retained)
    : _state(std::make_shared<State>(r, s, b, m, game, snapshot, now, retained)) {
    _state->self = _state;
    ButtonManager::Replacement replacement(b, std::span<const std::shared_ptr<Button>>{});
    _state->present(); replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
CompanyContactPage::~CompanyContactPage() { _state->started = false; }
void CompanyContactPage::start() noexcept { _state->access = _state->session.remoteAccessEpoch(); _state->started = true; }
bool CompanyContactPage::current() const { return _state->live(); }
bool CompanyContactPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state; s.now = now;
    if (!s.live() || !s.back || s.controls.messages().visible() || event.type != SDL_EVENT_KEY_DOWN ||
        event.key.windowID != SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer)) || event.key.key != SDLK_ESCAPE) return false;
    s.request = Request::Back; return true;
}
void CompanyContactPage::update(std::uint32_t now) { _state->now = now; }
std::optional<CompanyContactPage::Request> CompanyContactPage::takeRequest() {
    auto result = std::exchange(_state->request, {}); return _state->live() ? result : std::nullopt;
}
const CompanyContacts &CompanyContactPage::contacts() const { return _state->contacts; }
CompanyContactPage::AddButtons CompanyContactPage::afterAdding(CompanyContactRole role) const {
    auto result = _state->adds; result.visible.at(static_cast<unsigned>(role)) = false; return result;
}
const std::vector<std::shared_ptr<Button>> &CompanyContactPage::registrations() const { return _state->controls.registrations(); }
void CompanyContactPage::showError(std::uint32_t now) {
    _state->controls.showError(_state->shared.content->catalogs().lookup(_state->shared.locale, "org.hackerelite.base:ui.action.failed.title"),
        _state->shared.content->catalogs().lookup(_state->shared.locale, "org.hackerelite.base:ui.action.failed.body"), now);
}
void CompanyContactPage::draw() {
    auto &s = *_state; if (!s.registered() || (s.started && !s.valid())) return;
    const bool clipped = SDL_RenderClipEnabled(&s.renderer); SDL_Rect old{}; check(SDL_GetRenderClipRect(&s.renderer, &old));
    struct Restore { SDL_Renderer &r; bool clipped; SDL_Rect old; ~Restore() { SDL_SetRenderClipRect(&r, clipped ? &old : nullptr); } } restore{s.renderer, clipped, old};
    for (std::size_t i = 0; i < s.text.size()-(s.back?1U:0U); ++i) s.painter.draw(s.text[i]);
    for (const auto &button : s.addControls) if (button) {
        check(SDL_SetRenderClipRect(&s.renderer, &button->bounds));
        s.images[static_cast<unsigned>(s.buttons.state(button))]->draw(button->bounds.x, button->bounds.y, ImageDrawMode::Opaque);
    }
    if (s.back) {
        check(SDL_SetRenderClipRect(&s.renderer, &s.back->bounds));
        s.backgrounds.button(s.back->bounds, s.buttons.state(s.back)); s.painter.draw(s.text.back());
    }
}
} // namespace HackerElite
