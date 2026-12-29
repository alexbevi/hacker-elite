// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/high_security_page.h"
#include "app/view_list.h"
#include "game/high_security.h"
#include "ui/text_renderer.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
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
            const auto b = s->view->surfaceBounds();
            return {b.x + b.w - 300, b.y + b.h};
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
    std::optional<GameEntry::Form> form;
    GameSession &session;
    ButtonManager &buttons;
    MessageBox &messages;
    TextRenderer digits;
    std::weak_ptr<State> self;
    std::shared_ptr<HighSecurityPresentation> source;
    std::shared_ptr<DecypherGrid> taskGrid;
    std::vector<std::string> route;
    std::uint64_t revision;
    std::optional<std::uint64_t> accessEpoch;
    std::optional<std::uint64_t> lanConnection;
    Kind kind;
    std::uint32_t now;
    bool started = false;
    enum class Family { Criminal, Bank, Mainframe, LanMainServer, LanAuthentication };
    std::optional<std::uint32_t> lanNode;
    Family family = Family::Criminal;
    std::string displayName;
    std::vector<SessionSecurityChallenge> challenges;
    std::unique_ptr<ViewList> view;
    std::optional<std::string> error;
    std::shared_ptr<CypherGrid> grid;
    CypherGrid::Clock clock;
    std::optional<CypherTarget> target;
    std::optional<Request> request;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &g,
          const SessionState &snapshot, Kind mode, std::uint32_t time, std::uint32_t seed,
          CypherGrid::Clock timer, const GameEntry::SelectView &select, FormRoute formRoute,
          std::shared_ptr<CypherGrid> retained = {})
        : renderer(r), shared(s), session(g), buttons(b), messages(m),
          digits(r, s.assets->fonts.cascade(FontRole::Medium)), route(snapshot.route), revision(g.revision()),
          kind(mode), now(time), grid(std::move(retained)), clock(std::move(timer)) {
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
        displayName = family == Family::Criminal ? facts->name : facts->company;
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
            if (!grid) grid = std::make_shared<CypherGrid>(seed);
        }
        const auto operation = formOperation(formRoute);
        form.emplace(*shared.content, select, operation, grid ? "" : "challenges", grid ? "Cypher" : "Challenge list");
        if (!clock)
            clock = [] { return static_cast<double>(SDL_GetTicksNS()) / 1000000.; };
    }
    const auto &registrations() const {
        return view->registrations();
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
    std::string_view site() const {
        if (kind == Kind::AdministrationCypher) return "internal";
        switch (family) {
        case Family::Criminal: return "criminal";
        case Family::Bank: return "bank";
        case Family::Mainframe: return "mainframe";
        case Family::LanMainServer: return "lan-main-server";
        case Family::LanAuthentication: return "lan-authentication";
        }
        throw std::logic_error("Invalid challenge site");
    }
    std::string formOperation(const FormRoute &formRoute) const {
        if (const auto *operation = std::get_if<std::string_view>(&formRoute)) {
            if (!operation->empty())
                return std::string(*operation);
            if (!grid)
                throw std::logic_error("Challenge list requires a view operation");
            return std::string(site()) + ".cypher";
        }

        if (kind != Kind::Parent)
            throw std::logic_error("Challenge list selection requires a parent page");
        std::string_view reason;
        std::string_view policy;
        if (const auto *entry = std::get_if<ChallengeEntry>(&formRoute)) {
            policy = "hacker-elite:high-security-entry";
            switch (*entry) {
            case ChallengeEntry::Connection: reason = "connection"; break;
            case ChallengeEntry::Review: reason = "review"; break;
            case ChallengeEntry::SecurityReset: reason = "security-reset"; break;
            }
        } else {
            policy = "hacker-elite:authentication-return";
            reason = std::get<AuthenticationReturn>(formRoute).method;
        }
        const std::array<ScriptValue, 2> args{std::string(site()), std::string(reason)};
        auto operation = shared.content->invokeView(policy, "handle", args, {});
        if (operation.empty() || operation.size() > 128)
            throw std::runtime_error("Invalid challenge list view operation");
        return operation;
    }
    void select(const std::string &action) {
        if (!active() || request || messages.visible()) return;
        try {
            const auto command = form->dispatch({"action", action}, session.state()->speed > 0).command;
            if (!command) return;
            if (command->name == "proceed" && command->argument.empty()) {
                request = Request::Proceed;
                return;
            }
            if (grid) {
                if (command->name != "target" || !command->argument.empty())
                    throw std::runtime_error("Invalid cypher command");
                request = Request::Target;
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
    void build() {
        view = std::make_unique<ViewList>(renderer, ViewSource(shared, form->content), buttons, messages,
            form->target, [weak = self](const std::string &action, int) {
                if (auto owner = weak.lock()) owner->select(action);
            }, [weak = self](Button &button) {
                if (auto owner = weak.lock(); owner && owner->active())
                    owner->buttons.hover(owner->buttons.get(button.id()), owner->now);
            });
        ViewList::Model model{grid ? 0 : int(challenges.size()), false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = {std::string(site()), displayName};
        if (grid) {
            model.surface = [this](SDL_Rect bounds, ButtonState state) { drawGrid(bounds, state); };
        } else {
            for (const auto &row : challenges) {
                model.extra.emplace_back(std::string(securityChallengeName(row.kind)));
                model.extra.emplace_back(highSecuritySatisfied(*shared.content, row.kind, row.security));
            }
        }
        view->compose(form->page, route.back(), model, now);
    }
    void drawGrid(SDL_Rect bounds, ButtonState state) {
        check(SDL_SetRenderDrawColor(&renderer, 0, 0, 0, 255));
        const SDL_FRect background{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
        check(SDL_RenderFillRect(&renderer, &background));
        for (unsigned c = 0; c < CypherGrid::columns; ++c) {
            const float ratio = static_cast<float>(c) / CypherGrid::columns;
            const int x = bounds.x + static_cast<int>(double(bounds.w) * ratio);
            for (unsigned r = 0; r < CypherGrid::rows; ++r) {
                const auto &cell = grid->cells()[c * CypherGrid::rows + r];
                const int y = bounds.y + 12 + static_cast<int>(r * bounds.h / CypherGrid::rows);
                if (cell.locked) {
                    const auto shade = static_cast<std::uint8_t>(
                        std::clamp((cell.digit - '0') / 10. + .2, 0., 1.) * 255. + .5);
                    check(SDL_SetRenderDrawColor(&renderer, shade, shade, shade, 255));
                    const SDL_FRect quad{float(x), float(y - 10), 13, 18};
                    check(SDL_RenderFillRect(&renderer, &quad));
                }
                digits.drawLegacy(std::string_view(&cell.digit, 1), x, y,
                                  cell.locked ? Rgb{255, 255, 255} : Rgb{153, 153, 153});
            }
        }
        if (state != ButtonState::Normal) {
            check(SDL_SetRenderDrawColor(&renderer, 255, 255, 255, 255));
            check(SDL_RenderRect(&renderer, &background));
        }
    }
};
HighSecurityPage::HighSecurityPage(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                   ButtonManager &buttons, MessageBox &messages, GameSession &session,
                                   const SessionState &snapshot, Kind kind, std::uint32_t now,
                                   std::uint32_t uiSeed, CypherGrid::Clock clock,
                                   const GameEntry::SelectView &select, FormRoute formRoute)
    : HighSecurityPage(std::make_shared<State>(renderer, shared, buttons, messages, session, snapshot, kind,
                                               now, uiSeed, std::move(clock), select, formRoute)) {}
HighSecurityPage::HighSecurityPage(std::shared_ptr<State> state) : _state(std::move(state)) {
    _state->self = _state;
    _state->source = std::make_shared<State::Source>(_state);
    if (_state->grid) _state->taskGrid = std::make_shared<State::Grid>(_state);
    ButtonManager::Replacement replacement(_state->buttons, {});
    _state->build();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
HighSecurityPage::~HighSecurityPage() {
    _state->started = false;
    _state->target.reset();
}
void HighSecurityPage::start() noexcept {
    if (_state->family != State::Family::Criminal) _state->accessEpoch = _state->session.remoteAccessEpoch();
    if (_state->lanNode) _state->lanConnection = _state->session.lanConnectionEpoch();
    _state->started = true;
}
HighSecurityPage::Kind HighSecurityPage::kind() const { return _state->kind; }
std::string_view HighSecurityPage::routeName() const { return _state->form->operation; }
std::string_view HighSecurityPage::siteKey() const { return _state->site(); }
bool HighSecurityPage::offersChallenge(SecurityChallengeKind challenge) const {
    return _state->kind == Kind::Parent &&
           std::ranges::find(_state->challenges, challenge, &SessionSecurityChallenge::kind) != _state->challenges.end();
}
TutorialRemotePage HighSecurityPage::observation() const { return _state->form->observation; }
bool HighSecurityPage::animating() const { return _state->active() && (_state->grid || _state->view->animating()); }
void HighSecurityPage::update(std::uint32_t now) {
    _state->now = now;
    if (!_state->active()) return;
    _state->view->update(now);
    if (_state->grid) _state->grid->update(_state->clock);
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
    replaceView(content, now, nullptr);
}
void HighSecurityPage::publishDenial(SessionHighSecurityChange &change, std::uint32_t now) {
    replaceView(_state->form->content, now, &change);
}
void HighSecurityPage::replaceView(const ContentSet &content, std::uint32_t now, SessionHighSecurityChange *change) {
    auto &s = *_state;
    if (!s.active() || s.messages.visible() || (change && (s.grid || change->authentication())))
        throw std::logic_error("Security refresh requires the current view");
    const auto &snapshot = change ? change->state() : *s.session.state();
    if (s.kind != Kind::AdministrationCypher) {
        const auto *requirements = s.session.highSecurityRequirements(snapshot);
        if (snapshot.route != s.route || !requirements || !std::ranges::equal(s.challenges, *requirements, {},
                &SessionSecurityChallenge::kind, &SessionSecurityChallenge::kind))
            throw std::logic_error("High-security requirement identity changed");
        if (change && *requirements == s.challenges) {
            s.session.commitHighSecurity(*change);
            return;
        }
    }

    const auto &previous = s.registrations();
    ButtonManager::Replacement replacement(s.buttons, previous);
    HighSecurityPage next(std::make_shared<State>(s.renderer, s.shared, s.buttons, s.messages, s.session,
                                                  snapshot, s.kind, now, 0, s.clock,
                                                  [&content](std::string_view) { return &content; }, s.form->operation, s.grid));
    if (change) {
        ButtonManager::Replacement source(s.buttons, next._state->registrations());
        source.attach(previous);
        s.session.commitHighSecurity(*change);
    }
    _state.swap(next._state);
    start();
    using Placement = ButtonManager::Replacement::Placement;
    replacement.commit(ButtonManager::Replacement::Interaction::Reset,
                       change ? Placement::Front : Placement::PreviousLayer);
}
std::vector<std::shared_ptr<Button>> HighSecurityPage::registrations() const {
    return _state->registrations();
}
void HighSecurityPage::draw() {
    auto &s = *_state;
    if (!s.registered() || (s.started && !s.current() && !s.retainedOnLan()))
        return;
    s.view->draw();
}
} // namespace HackerElite
