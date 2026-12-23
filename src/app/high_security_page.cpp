// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/high_security_page.h"
#include "app/view_list.h"
#include "content/view_action.h"
#include "game/high_security.h"
#include "ui/button_background.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect gridBounds{50, 130, 380, 250};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
} // namespace
struct HighSecurityPage::State : CypherTargetPresentation {
    struct PreparedCells final : DecypherCells {
        std::weak_ptr<State> owner;
        CypherGrid::Locks locks;
        PreparedCells(std::weak_ptr<State> value, CypherGrid::Locks pending)
            : owner(std::move(value)), locks(std::move(pending)) {}
        bool current() const noexcept override {
            const auto s = owner.lock();
            return s && s->active() && locks.current();
        }
        void publish() noexcept override {
            const auto s = owner.lock();
            s->grid->commit(locks);
        }
    };
    struct Grid final : DecypherGrid {
        std::weak_ptr<State> owner;
        explicit Grid(std::weak_ptr<State> value) : owner(std::move(value)) {}
        bool active() const noexcept override {
            const auto s = owner.lock();
            return s && s->grid && s->active();
        }
        unsigned unlocked() const noexcept override {
            const auto s = owner.lock();
            return s && s->grid ? s->grid->unlocked() : CypherGrid::cellCount;
        }
        DecypherPosition anchor() const override {
            const auto s = owner.lock();
            if (!s || !s->active()) throw std::logic_error("Retired Decypher grid");
            const auto &b = s->buttons.get("cypherscreen_cypher")->bounds;
            const auto x = std::int64_t(b.x) + b.w - 300, y = std::int64_t(b.y) + b.h;
            if (x < INT32_MIN || x > INT32_MAX || y < INT32_MIN || y > INT32_MAX)
                throw std::runtime_error("Cypher anchor is out of range");
            return {int(x), int(y)};
        }
        std::unique_ptr<DecypherCells> prepareLocks(unsigned locked) override {
            const auto s = owner.lock();
            if (!s || !s->active() || !s->grid) throw std::logic_error("Retired Decypher grid");
            return std::make_unique<PreparedCells>(owner, s->grid->prepareLocks(locked));
        }
    };
    struct Source final : HighSecurityPresentation {
        std::weak_ptr<State> owner;
        explicit Source(std::weak_ptr<State> value) : owner(std::move(value)) {}
        bool active() const noexcept override {
            const auto s = owner.lock();
            return s && s->active();
        }
    };
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    const ContentSet &content;
    GameSession &session;
    ButtonManager &buttons;
    PublicServerControls controls;
    RemoteTextPainter painter;
    TextRenderer digits;
    ButtonBackgrounds backgrounds;
    std::weak_ptr<State> self;
    std::shared_ptr<HighSecurityPresentation> source;
    std::shared_ptr<DecypherGrid> taskGrid;
    std::vector<std::string> route;
    std::uint64_t revision;
    std::optional<std::uint64_t> accessEpoch;
    std::optional<std::uint64_t> lanConnection;
    Kind kind;
    std::uint32_t now;
    bool started = false, reference;
    enum class Family { Criminal, Bank, Mainframe, LanMainServer, LanAuthentication };
    std::optional<std::uint32_t> lanNode;
    Family family = Family::Criminal;
    std::string company;
    std::string computer;
    std::vector<RemoteText> text;
    std::array<std::unique_ptr<ImageTexture>, 3> textures;
    std::vector<SessionSecurityChallenge> challenges;
    std::unique_ptr<ViewList> view;
    std::string page;
    std::optional<std::string> error;
    std::unique_ptr<CypherGrid> grid;
    CypherGrid::Clock clock;
    std::optional<CypherTarget> target;
    std::optional<Request> request;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &g,
          const SessionState &snapshot, Kind mode, std::uint32_t time, std::uint32_t seed,
          CypherGrid::Clock timer, const ContentSet *views)
        : renderer(r), shared(s), content(views ? *views : *s.content), session(g), buttons(b),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          painter(r, s.assets->fonts, s.assets->theme), digits(r, s.assets->fonts.cascade(FontRole::Medium)),
          backgrounds(r, s.assets->theme), route(snapshot.route), revision(g.revision()), kind(mode),
          now(time), reference(!s.localized && s.locale == "en"), clock(std::move(timer)) {
        const auto *facts = route.empty() ? nullptr : snapshot.computerAt(route.back());
        const auto *authentication = g.lanAuthenticationPage();
        const auto *mainServer = g.lanMainServerPage();
        const bool administration = kind == Kind::AdministrationCypher;
        if (hasBankAdministration(snapshot, route.empty()?"":route.back())) family = Family::Bank;
        else if (g.state() && g.state()->route == route && (mainServer || authentication)) {
            family = authentication ? Family::LanAuthentication : Family::LanMainServer;
            lanNode = (authentication ? authentication : mainServer)->id;
        }
        else if (facts && facts->security.type == 4 && facts->highSecurity) family = Family::Mainframe;
        if (!snapshot.connected || route.size() < 2 || !facts)
            throw std::logic_error("Cypher page requires its configured connection");
        const auto *requirements = g.highSecurityRequirements(snapshot);
        if (administration) {
            if (!snapshot.initializedWorld || snapshot.initializedWorld->role(route.back()) != InitializedComputerRole::UplinkInternal ||
                !facts->cypherDifficulty || facts->highSecurity || !g.remotePrincipal())
                throw std::logic_error("Administration cypher requires its authenticated Uplink computer");
            accessEpoch = g.remoteAccessEpoch();
        } else if (!requirements || (family == Family::Criminal && (!snapshot.criminal || snapshot.criminal->host != route.back())))
            throw std::logic_error("High-security page requires its configured connection");
        computer = facts->name;
        company = facts->company;
        if (requirements) challenges = *requirements;
        if (family == Family::Criminal && kind == Kind::Parent && std::ranges::any_of(challenges, [](const auto &value) {
                return value.kind == SecurityChallengeKind::Voice;
            }))
            throw std::logic_error("Voice challenge navigation is unavailable");
        if (kind != Kind::Parent) {
            if (!g.cypherDifficulty() || (!administration && std::ranges::none_of(challenges, [](const auto &v) {
                    return v.kind == SecurityChallengeKind::Cypher;
                })))
                throw std::logic_error("Cypher page requires a configured cypher child");
            grid = std::make_unique<CypherGrid>(seed);
        }
        if (!clock)
            clock = [] { return static_cast<double>(SDL_GetTicksNS()) / 1000000.; };
    }
    const auto &registrations() const {
        return view ? view->registrations() : controls.registrations();
    }
    bool registered() const {
        return std::ranges::all_of(registrations(),
                                   [&](const auto &b) { return buttons.contains(b); });
    }
    bool attached() const {
        const auto *s = session.state();
        return s && s->bootComplete && s->connected && s->route == route && session.revision() == revision;
    }
    bool retainedOnLan() const {
        const auto *node = session.currentLanNode();
        return lanConnection && session.lanConnectionEpoch() == lanConnection &&
            node && node->kind == LanNodeKind::FileServer && attached();
    }
    bool current() const {
        const bool authentication = family == Family::LanAuthentication;
        const auto *node = authentication ? session.lanAuthenticationPage() : lanNode ? session.lanMainServerPage() : nullptr;
        const bool retained = lanNode && lanConnection &&
            session.lanConnectionEpoch() == lanConnection && session.retainsLanPage(*lanNode);
        return attached() &&
            (!accessEpoch || session.remoteAccessEpoch() == *accessEpoch || retained) &&
            (!lanNode || (node && node->id == *lanNode));
    }
    bool active() const noexcept override { return started && registered() && current(); }
    unsigned unlocked() const noexcept override { return grid ? grid->unlocked() : CypherGrid::cellCount; }
    CatalogSelection lookup(std::string_view key) const {
        const auto prefix = kind == Kind::AdministrationCypher ? "hacker-elite:remote.internal." :
            family == Family::Mainframe ? "hacker-elite:remote.mainframe." :
            family == Family::Bank ? "hacker-elite:remote.bank.":"hacker-elite:remote.criminal.";
        if (family == Family::LanAuthentication && (key == "high-security.title" || key == "title"))
            return shared.content->catalogs().lookup(shared.locale, "hacker-elite:remote.lan-authentication.title");
        if (family == Family::LanMainServer) {
            if (key == "high-security.title" || key == "high-security.voice")
                return shared.content->catalogs().lookup(shared.locale, "hacker-elite:remote.lan-main-server." + std::string(key));
            return shared.content->catalogs().lookup(shared.locale, "hacker-elite:remote.mainframe." + std::string(key));
        }
        return shared.content->catalogs().lookup(shared.locale, std::string(prefix) + std::string(key));
    }
    RemoteText prepare(std::string_view key, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(shared.data, shared.assets->fonts, lookup(key), style, bounds, reference);
    }
    std::shared_ptr<Button> label(std::string id, RemoteText value) {
        auto b = controls.add(std::move(id), value.bounds);
        b->caption = value.text;
        for (const auto action : {PointerAction::Up, PointerAction::Down, PointerAction::Move})
            b->on(action, {});
        text.push_back(std::move(value));
        return b;
    }
    void action(const std::shared_ptr<Button> &b, Request value) {
        b->on(PointerAction::Up, [weak = self, value](Button &) {
            if (const auto s = weak.lock(); s && s->active() && !s->controls.messages().visible())
                s->request = value;
        });
        b->on(PointerAction::Down, [weak = self](Button &b) {
            if (const auto s = weak.lock(); s && s->active())
                s->buttons.press(s->buttons.get(b.id()));
        });
        b->on(PointerAction::Move, [weak = self](Button &b) {
            if (const auto s = weak.lock(); s && s->active())
                s->buttons.hover(s->buttons.get(b.id()), s->now);
        });
    }
    void texture(unsigned i, const char *name) {
        textures[i] = std::make_unique<ImageTexture>(
            renderer, decodeTiff(shared.resources->read(std::string("graphics/") + name), name));
    }
    std::string site() const {
        switch (family) {
        case Family::Criminal: return "criminal";
        case Family::Bank: return "bank";
        case Family::Mainframe: return "mainframe";
        case Family::LanMainServer: return "lan-main-server";
        case Family::LanAuthentication: return "lan-authentication";
        }
        throw std::logic_error("Invalid challenge site");
    }
    void select(const std::string &action) {
        if (!active() || request || controls.messages().visible()) return;
        try {
            const std::array<ScriptValue, 3> args{page, action, session.state()->speed > 0};
            const auto [next, command] = handleView(content, HighSecurityPage::target, args);
            if (!command) {
                if (!next.empty() && next != page) throw std::runtime_error("Unexpected challenge state");
                return;
            }
            if (command->name == "proceed" && command->argument.empty()) {
                request = Request::Proceed;
                return;
            }
            const auto child = std::ranges::find_if(challenges, [&](const auto &row) {
                return securityChallengeName(row.kind) == command->argument;
            });
            if (command->name != "challenge" || child == challenges.end())
                throw std::runtime_error("Unavailable security challenge");
            switch (child->kind) {
            case SecurityChallengeKind::Password: request = Request::Password; break;
            case SecurityChallengeKind::Voice: request = Request::Voice; break;
            case SecurityChallengeKind::Cypher: request = Request::Cypher; break;
            }
        } catch (const std::exception &failure) {
            error = failure.what();
        }
    }
    void buildParent() {
        page = content.invokeView(HighSecurityPage::target, "open", {}, {});
        if (page.empty() || page.size() > 256) throw std::runtime_error("Invalid challenge view state");
        view = std::make_unique<ViewList>(renderer, ViewSource(shared, content), buttons, controls.messages(),
            std::string(HighSecurityPage::target), [weak = self](const std::string &action, int) {
                if (auto owner = weak.lock()) owner->select(action);
            }, [weak = self](Button &button) {
                if (auto owner = weak.lock(); owner && owner->active())
                    owner->buttons.hover(owner->buttons.get(button.id()), owner->now);
            });
        ViewList::Model model{int(challenges.size()), false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = {site(), family == Family::Criminal ? computer : company};
        for (const auto &row : challenges) {
            model.extra.emplace_back(std::string(securityChallengeName(row.kind)));
            model.extra.emplace_back(highSecuritySatisfied(*shared.content, row.kind, row.security));
        }
        view->compose(page, route.back(), model, now);
    }
    void build() {
        if (kind == Kind::Parent) return buildParent();
        const auto title = (family == Family::LanMainServer || family == Family::LanAuthentication)
            ? lookup("high-security.title") :
            family == Family::Mainframe ? shared.content->catalogs().format(shared.locale,"hacker-elite:remote.company.title",{{"company",company}}) :
            family == Family::Bank?shared.content->catalogs().format(shared.locale,"hacker-elite:public-service.bank.title",{{"company",company}}):
            kind == Kind::AdministrationCypher ? lookup("title") :
            shared.content->catalogs().format(shared.locale, "hacker-elite:remote.criminal.title", {{"computer", computer}});
        label("cypherscreen_maintitle", prepareRemoteText(shared.data, shared.assets->fonts, title,
                                                     RemoteTextStyle::Title, {80, 60, 350, 25}, reference));
        label("cypherscreen_subtitle", prepare("cypher.subtitle", RemoteTextStyle::Subtitle, {80, 80, 350, 20}));
        action(controls.add("cypherscreen_cypher", gridBounds), Request::Target);
        auto proceed = label("cypherscreen_proceed", prepare("proceed", RemoteTextStyle::Button, {350, 380, 80, 15}));
        proceed->tooltip = lookup("proceed.tooltip").message.text;
        buttons.validateTooltip(proceed->tooltip);
        action(proceed, Request::Proceed);
        if (text.back().legacy) {
            texture(0, "proceed.tif");
            texture(1, "proceed_h.tif");
            texture(2, "proceed_c.tif");
        }
    }
};
HighSecurityPage::HighSecurityPage(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                   ButtonManager &buttons, MessageBox &messages, GameSession &session,
                                   const SessionState &snapshot, Kind kind, std::uint32_t now,
                                   std::uint32_t uiSeed, CypherGrid::Clock clock, const ContentSet *views)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, snapshot, kind, now,
                                     uiSeed, std::move(clock), views)) {
    _state->self = _state;
    _state->source = std::make_shared<State::Source>(_state);
    if (kind != Kind::Parent) _state->taskGrid = std::make_shared<State::Grid>(_state);
    ButtonManager::Replacement replacement(buttons, {});
    _state->build();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
HighSecurityPage::~HighSecurityPage() {
    _state->started = false;
    _state->target.reset();
    _state->controls.cancel();
}
void HighSecurityPage::start() noexcept {
    if(_state->family != State::Family::Criminal)_state->accessEpoch=_state->session.remoteAccessEpoch();
    if (_state->lanNode) _state->lanConnection = _state->session.lanConnectionEpoch();
    _state->started = true;
}
HighSecurityPage::Kind HighSecurityPage::kind() const { return _state->kind; }
bool HighSecurityPage::animating() const { return _state->active() && (_state->grid || _state->view->animating()); }
void HighSecurityPage::update(std::uint32_t now) {
    _state->now = now;
    if (!_state->active()) return;
    if (_state->view) _state->view->update(now);
    else _state->grid->update(_state->clock);
}
std::optional<HighSecurityPage::Request> HighSecurityPage::takeRequest() {
    const auto value = std::exchange(_state->request, {});
    return _state->active() ? value : std::nullopt;
}
std::shared_ptr<HighSecurityPresentation> HighSecurityPage::presentation() const { return _state->source; }
std::shared_ptr<DecypherGrid> HighSecurityPage::decypherGrid() const { return _state->taskGrid; }
std::optional<SessionAuthentication> HighSecurityPage::authenticateCypher() {
    if (!_state->active() || !_state->grid)
        throw std::logic_error("Cypher authentication requires its current page");
    _state->target.emplace(_state->session.openCypherTarget(_state));
    return _state->session.prepareCypherAuthentication(*_state->target);
}
void HighSecurityPage::lockCypher(unsigned count) {
    if (!_state->active() || !_state->grid || count > CypherGrid::cellCount)
        throw std::logic_error("Cypher locking requires its current page and bounded count");
    if (_state->grid->unlocked() > CypherGrid::cellCount - count) {
        auto locks = _state->grid->prepareLocks(count);
        _state->grid->commit(locks);
    }
}
unsigned HighSecurityPage::unlocked() const { return _state->unlocked(); }
std::optional<std::string> HighSecurityPage::takeError() {
    return std::exchange(_state->error, {});
}
void HighSecurityPage::reload(const ContentSet &content, std::uint32_t now) {
    replaceParent(content, now, nullptr);
}
void HighSecurityPage::publishDenial(SessionHighSecurityChange &change, std::uint32_t now) {
    replaceParent(_state->content, now, &change);
}
void HighSecurityPage::replaceParent(const ContentSet &content, std::uint32_t now, SessionHighSecurityChange *change) {
    auto &s = *_state;
    if (!s.view || !s.active() || s.controls.messages().visible() || (change && change->authentication()))
        throw std::logic_error("Challenge refresh requires its current parent");
    const auto &snapshot = change ? change->state() : *s.session.state();
    const auto *requirements = s.session.highSecurityRequirements(snapshot);
    if (snapshot.route != s.route || !requirements || !std::ranges::equal(s.challenges, *requirements, {},
            &SessionSecurityChallenge::kind, &SessionSecurityChallenge::kind))
        throw std::logic_error("High-security requirement identity changed");
    if (change && *requirements == s.challenges) {
        s.session.commitHighSecurity(*change);
        return;
    }

    const auto &previous = s.registrations();
    ButtonManager::Replacement replacement(s.buttons, previous);
    HighSecurityPage next(s.renderer, s.shared, s.buttons, s.controls.messages(), s.session, snapshot,
                          Kind::Parent, now, 0, {}, &content);
    if (change) {
        ButtonManager::Replacement source(s.buttons, next._state->registrations());
        source.attach(previous);
        s.session.commitHighSecurity(*change);
    }
    _state.swap(next._state);
    start();
    replacement.commit();
}
std::vector<std::shared_ptr<Button>> HighSecurityPage::registrations() const {
    return _state->registrations();
}
void HighSecurityPage::draw() {
    auto &s = *_state;
    if (!s.registered() || (s.started && !s.current() && !s.retainedOnLan()))
        return;
    if (s.view) return s.view->draw();
    const bool clipped = SDL_RenderClipEnabled(&s.renderer);
    SDL_Rect old{};
    check(SDL_GetRenderClipRect(&s.renderer, &old));
    struct Restore {
        SDL_Renderer &r;
        bool clipped;
        SDL_Rect old;
        ~Restore() { SDL_SetRenderClipRect(&r, clipped ? &old : nullptr); }
    } restore{s.renderer, clipped, old};
    s.painter.draw(s.text[0]);
    s.painter.draw(s.text[1]);
    if (s.grid) {
        check(SDL_SetRenderClipRect(&s.renderer, &gridBounds));
        check(SDL_SetRenderDrawColor(&s.renderer, 0, 0, 0, 255));
        const SDL_FRect background{50, 130, 380, 250};
        check(SDL_RenderFillRect(&s.renderer, &background));
        for (unsigned c = 0; c < CypherGrid::columns; ++c)
            for (unsigned r = 0; r < CypherGrid::rows; ++r) {
                const auto &cell = s.grid->cells()[c * CypherGrid::rows + r];
                const float ratio = static_cast<float>(c) / 30.f;
                const int x = 50 + static_cast<int>(380. * ratio), y = 142 + static_cast<int>(r * 250 / 14);
                if (cell.locked) {
                    const auto shade = static_cast<std::uint8_t>(
                        std::clamp((cell.digit - '0') / 10. + .2, 0., 1.) * 255. + .5);
                    check(SDL_SetRenderDrawColor(&s.renderer, shade, shade, shade, 255));
                    const SDL_FRect quad{float(x), float(y - 10), 13, 18};
                    check(SDL_RenderFillRect(&s.renderer, &quad));
                }
                const char digit = cell.digit;
                s.digits.drawLegacy(std::string_view(&digit, 1), x, y,
                                    cell.locked ? Rgb{255, 255, 255} : Rgb{153, 153, 153});
            }
        if (s.buttons.state(s.buttons.get("cypherscreen_cypher")) != ButtonState::Normal) {
            check(SDL_SetRenderDrawColor(&s.renderer, 255, 255, 255, 255));
            check(SDL_RenderRect(&s.renderer, &background));
        }
    }
    const auto &part = s.text.back();
    const auto b = s.buttons.get("cypherscreen_proceed");
    check(SDL_SetRenderClipRect(&s.renderer, &b->bounds));
    if (part.legacy)
        s.textures[static_cast<unsigned>(s.buttons.state(b))]->draw(b->bounds.x, b->bounds.y,
                                                                        ImageDrawMode::Opaque);
    else {
        s.backgrounds.button(b->bounds, s.buttons.state(b));
        s.painter.draw(part);
    }
}
} // namespace HackerElite
