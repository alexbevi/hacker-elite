// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/high_security_page.h"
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
    std::vector<std::shared_ptr<Button>> rows, statuses;
    std::array<std::unique_ptr<ImageTexture>, 5> textures;
    HighSecurityStatus status;
    std::unique_ptr<CypherGrid> grid;
    CypherGrid::Clock clock;
    std::optional<CypherTarget> target;
    std::optional<Request> request;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &g,
          const SessionState &snapshot, Kind mode, std::uint32_t time, std::uint32_t seed,
          CypherGrid::Clock timer)
        : renderer(r), shared(s), session(g), buttons(b),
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
        if (requirements) status.requirements = *requirements;
        if (family == Family::Criminal && kind == Kind::Parent && std::ranges::any_of(status.requirements, [](const auto &value) {
                return value.kind == SecurityChallengeKind::Voice;
            }))
            throw std::logic_error("Voice challenge navigation is unavailable");
        if (kind != Kind::Parent) {
            if (!g.cypherDifficulty() || (!administration && std::ranges::none_of(status.requirements, [](const auto &v) {
                    return v.kind == SecurityChallengeKind::Cypher;
                })))
                throw std::logic_error("Cypher page requires a configured cypher child");
            grid = std::make_unique<CypherGrid>(seed);
        }
        if (!clock)
            clock = [] { return static_cast<double>(SDL_GetTicksNS()) / 1000000.; };
    }
    bool registered() const {
        return std::ranges::all_of(controls.registrations(),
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
        const auto prefix = kind == Kind::AdministrationCypher ? "org.hackerelite.base:remote.internal." :
            family == Family::Mainframe ? "org.hackerelite.base:remote.mainframe." :
            family == Family::Bank ? "org.hackerelite.base:remote.bank.":"org.hackerelite.base:remote.criminal.";
        if (family == Family::LanAuthentication && (key == "high-security.title" || key == "title"))
            return shared.content->catalogs().lookup(shared.locale, "org.hackerelite.base:remote.lan-authentication.title");
        if (family == Family::LanMainServer) {
            if (key == "high-security.title" || key == "high-security.voice")
                return shared.content->catalogs().lookup(shared.locale, "org.hackerelite.base:remote.lan-main-server." + std::string(key));
            return shared.content->catalogs().lookup(shared.locale, "org.hackerelite.base:remote.mainframe." + std::string(key));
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
    HighSecurityStatus prepareStatus(const SessionState &snapshot) const {
        const auto *requirements = session.highSecurityRequirements(snapshot);
        if (kind != Kind::Parent || snapshot.route != route || !requirements ||
            requirements->size() != status.requirements.size())
            throw std::logic_error("Status preparation requires the current parent requirements");
        HighSecurityStatus result;
        result.requirements = *requirements;
        for (unsigned i = 0; i < result.requirements.size(); ++i) {
            const auto &r = result.requirements[i];
            if (r.kind != status.requirements[i].kind)
                throw std::logic_error("High-security requirement identity changed");
            const bool satisfied = highSecuritySatisfied(*shared.content, r.kind, r.security);
            auto caption = prepare(satisfied ? "high-security.granted" : "high-security.denied",
                                   RemoteTextStyle::Button, {335, 140 + int(i) * 40, 100, 20});
            result.satisfied.push_back(satisfied);
            result.buttonCaptions.push_back(caption.text);
            result.captions.push_back(std::move(caption));
        }
        return result;
    }
    void build(const SessionState &snapshot) {
        const std::string stem = kind == Kind::Parent ? "highsecurity" : "cypherscreen";
        const auto title = (family == Family::LanMainServer || family == Family::LanAuthentication)
            ? lookup("high-security.title") :
            family == Family::Mainframe ? shared.content->catalogs().format(shared.locale,"org.hackerelite.base:remote.company.title",{{"company",company}}) :
            family == Family::Bank?shared.content->catalogs().format(shared.locale,"org.hackerelite.base:public-service.bank.title",{{"company",company}}):
            kind == Kind::AdministrationCypher ? lookup("title") :
            shared.content->catalogs().format(shared.locale, "org.hackerelite.base:remote.criminal.title", {{"computer", computer}});
        label(stem + "_maintitle", prepareRemoteText(shared.data, shared.assets->fonts, title,
                                                     RemoteTextStyle::Title, {80, 60, 350, 25}, reference));
        label(stem + "_subtitle", prepare(kind == Kind::Parent ? "high-security.subtitle" : "cypher.subtitle",
                                          RemoteTextStyle::Subtitle, {80, 80, 350, 20}));
        if (kind == Kind::Parent) {
            status = prepareStatus(snapshot);
            if (prepare("high-security.denied", RemoteTextStyle::Button, {335, 140, 100, 20}).legacy)
                texture(0, "accessdenied.tif");
            if (prepare("high-security.granted", RemoteTextStyle::Button, {335, 140, 100, 20}).legacy)
                texture(1, "accessgranted.tif");
            for (unsigned i = 0; i < status.requirements.size(); ++i) {
                const int y = 140 + int(i) * 40;
                auto row = label("highsecurity_systemtitle " + std::to_string(i),
                                 prepare(status.requirements[i].kind == SecurityChallengeKind::Password
                                             ? "high-security.password"
                                             : status.requirements[i].kind == SecurityChallengeKind::Voice?"high-security.voice":"high-security.cypher",
                                         status.satisfied[i] ? RemoteTextStyle::DimmedMenuOption
                                                             : RemoteTextStyle::MenuOption,
                                         {40, y - 2, 290, 25}));
                row->bounds = {30, y, 300, 25};
                auto indicator =
                    controls.add("highsecurity_systemstatus " + std::to_string(i), {335, y, 100, 20});
                indicator->caption = status.buttonCaptions[i];
                row->tooltip = indicator->tooltip = lookup("high-security.system.tooltip").message.text;
                buttons.validateTooltip(row->tooltip);
                const auto request = status.requirements[i].kind == SecurityChallengeKind::Password
                                         ? Request::Password
                                         : status.requirements[i].kind == SecurityChallengeKind::Voice?Request::Voice:Request::Cypher;
                action(row, request);
                action(indicator, request);
                rows.push_back(row);
                statuses.push_back(indicator);
            }
        } else {
            auto b = controls.add("cypherscreen_cypher", gridBounds);
            action(b, Request::Target);
        }
        auto proceed = label(stem + "_proceed", prepare("proceed", RemoteTextStyle::Button,
                                                        kind == Kind::Parent ? SDL_Rect{335, 350, 80, 15}
                                                                             : SDL_Rect{350, 380, 80, 15}));
        proceed->tooltip = lookup("proceed.tooltip").message.text;
        buttons.validateTooltip(proceed->tooltip);
        action(proceed, Request::Proceed);
        if (text.back().legacy) {
            texture(2, "proceed.tif");
            texture(3, "proceed_h.tif");
            texture(4, "proceed_c.tif");
        }
    }
};
HighSecurityPage::HighSecurityPage(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                   ButtonManager &buttons, MessageBox &messages, GameSession &session,
                                   const SessionState &snapshot, Kind kind, std::uint32_t now,
                                   std::uint32_t uiSeed, CypherGrid::Clock clock)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, snapshot, kind, now,
                                     uiSeed, std::move(clock))) {
    _state->self = _state;
    _state->source = std::make_shared<State::Source>(_state);
    if (kind != Kind::Parent) _state->taskGrid = std::make_shared<State::Grid>(_state);
    ButtonManager::Replacement replacement(buttons, {});
    _state->build(snapshot);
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
bool HighSecurityPage::animating() const { return _state->active() && bool(_state->grid); }
void HighSecurityPage::update(std::uint32_t now) {
    _state->now = now;
    if (_state->active() && _state->grid)
        _state->grid->update(_state->clock);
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
HighSecurityStatus HighSecurityPage::prepareStatus(const SessionState &snapshot) const {
    return _state->prepareStatus(snapshot);
}
void HighSecurityPage::publishStatus(HighSecurityStatus status) noexcept {
    _state->status = std::move(status);
    for (unsigned i = 0; i < _state->statuses.size(); ++i) {
        _state->statuses[i]->caption.swap(_state->status.buttonCaptions[i]);
        _state->text[2 + i].style =
            _state->status.satisfied[i] ? RemoteTextStyle::DimmedMenuOption : RemoteTextStyle::MenuOption;
    }
}
const std::vector<std::shared_ptr<Button>> &HighSecurityPage::registrations() const {
    return _state->controls.registrations();
}
void HighSecurityPage::draw() {
    auto &s = *_state;
    if (!s.registered() || (s.started && !s.current() && !s.retainedOnLan()))
        return;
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
    } else {
        for (unsigned i = 0; i < s.rows.size(); ++i) {
            const auto &part = s.text[2 + i];
            const auto rect = s.rows[i]->bounds;
            check(SDL_SetRenderClipRect(&s.renderer, &rect));
            check(SDL_SetRenderDrawColor(&s.renderer, 0, 0, s.status.satisfied[i] ? 77 : 179, 255));
            if (!s.status.satisfied[i])
                check(SDL_SetRenderDrawColor(&s.renderer, 51, 51, 179, 255));
            const SDL_FRect first{float(rect.x), float(rect.y + 9), float(rect.w), 2},
                second{float(rect.x), float(rect.y + 14), float(rect.w), 2};
            check(SDL_RenderFillRect(&s.renderer, &first));
            check(SDL_RenderFillRect(&s.renderer, &second));
            s.painter.draw(part);
            const auto &caption = s.status.captions[i];
            check(SDL_SetRenderClipRect(&s.renderer, &caption.bounds));
            if (caption.legacy)
                s.textures[s.status.satisfied[i] ? 1 : 0]->draw(caption.bounds.x, caption.bounds.y,
                                                                ImageDrawMode::Opaque);
            else
                s.painter.draw(caption);
        }
    }
    const auto &part = s.text.back();
    const auto b = s.buttons.get(s.grid ? "cypherscreen_proceed" : "highsecurity_proceed");
    check(SDL_SetRenderClipRect(&s.renderer, &b->bounds));
    if (part.legacy)
        s.textures[2 + static_cast<unsigned>(s.buttons.state(b))]->draw(b->bounds.x, b->bounds.y,
                                                                        ImageDrawMode::Opaque);
    else {
        s.backgrounds.button(b->bounds, s.buttons.state(b));
        s.painter.draw(part);
    }
}
} // namespace HackerElite
