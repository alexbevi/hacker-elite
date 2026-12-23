// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_view.h"
#include "app/remote_rows.h"
#include "app/remote_computer.h"
#include "content/view_action.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view entry = "hacker-elite:entry";

bool hasOperatorMenu(RemoteComputerKind kind) {
    return kind == RemoteComputerKind::CompanyInternal || kind == RemoteComputerKind::StockMarket;
}
} // namespace
struct RemoteView::State final : RemotePanels {
    SDL_Renderer *renderer;
    ViewSource shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    std::weak_ptr<State> self;
    std::shared_ptr<ViewList> frame, rootFrame;
    SoundCommandQueue sounds;
    std::optional<RemoteSnapshot> snapshot;
    std::string page;
    RemoteRoute destination;
    std::optional<RemoteMenu> parent;
    std::optional<RemoteOperation> selection;
    std::map<RemoteOperation, bool> permissions;
    std::optional<RemoteComputerKind> menuSite;
    std::size_t reports = 0;
    RemoteBranch branch;
    std::string target;
    std::unique_ptr<RemoteRows> rows;
    TutorialRemotePage observation = TutorialRemotePage::Other;
    std::vector<std::string> route;
    std::optional<RemotePrincipal> principal;
    struct LanMenu {
        std::uint32_t owner;
        std::uint64_t connection;
    };
    std::optional<LanMenu> lan;
    AgentRegistration registration;
    std::uint64_t revision, access, generation = 0, serial = 0;
    std::uint32_t now;
    std::optional<std::string> error;
    std::optional<PreparedSessionCommand> request;
    std::uint64_t requestFrame = 0;
    bool started = false, returning = false, failed = false;
    State(SDL_Renderer &r, ViewSource s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, RemoteRoute dest, ViewRoute view, const State *previous,
          std::optional<RemoteActions> purchases, RemoteBranch child, const SessionAuthentication *login)
        : renderer(&r), shared(s), session(&game), buttons(&b), messages(&m), destination(dest),
          branch(std::move(child)), target(view.target), revision(game.revision()), access(game.remoteAccessEpoch()), now(time) {
        const auto *operation = std::get_if<RemoteOperation>(&destination);
        const bool devices = branch.open && operation && *operation == RemoteOperation::AdministerHost;
        const auto *state = game.state();
        if (!state || !state->bootComplete || !game.usesGameplay(s.content) || !state->connected ||
            state->route.size() < 2 || (operation && !devices && !state->isInternalServices(state->route.back())) ||
            (operation && !game.permitsRemote(*operation)))
            throw std::logic_error(devices ? "Security requires current administrator access" :
                                             "Remote view requires current Internal Services access");

        if (devices) {
            if (view.parent == "administration") parent = RemoteMenu::Administration;
            else if (view.parent == "main") parent = RemoteMenu::Main;
            else throw std::runtime_error("Expected a parent menu");
        } else if (!view.parent.empty()) {
            throw std::runtime_error("Unexpected parent menu");
        } else if (!branch.open && destination != RemoteRoute{RemoteMenu::Main}) {
            parent = RemoteMenu::Main;
        }
        const auto *active = login ? &login->principal() : game.remotePrincipal();
        if (active) principal = *active;
        if (const auto *node = game.lanMainServerPage(); !operation && node)
            lan = LanMenu{node->id, game.lanConnectionEpoch().value()};
        if (!principal && !retained())
            throw std::logic_error("Remote access was cancelled");
        route = state->route;
        registration = state->profile.registration;
        const bool wantsSnapshot = !view.snapshot.empty();
        if (previous) {
            if (previous->session != session || previous->destination != destination ||
                previous->principal != principal || !previous->scope())
                throw std::logic_error("Cannot reload a stale view");
            if (previous->snapshot.has_value() != wantsSnapshot)
                throw std::runtime_error("Cannot change a snapshot during reload");
        }
        if (!operation) {
            menuSite = connectedRemoteComputerKind(game, *state);
            const auto menu = std::get<RemoteMenu>(destination);
            if (!menuSite || branch.name.empty() || branch.name != menuRoute(*menuSite, menu))
                throw std::logic_error("Menu does not match the current computer");
            if (hasOperatorMenu(*menuSite) && menu == RemoteMenu::Administration &&
                !game.permitsRemote(RemoteOperation::AdministerHost))
                throw std::logic_error("Administration requires current administrator access");
            if (view.collection != "operations" || branch.open) throw std::runtime_error("Expected a service menu");
            return;
        }
        if (branch.open) {
            rows = branch.open(shared, view);
            return;
        }
        if (wantsSnapshot)
            snapshot.emplace(view.snapshot, *operation, game, previous ? &previous->snapshot.value() : nullptr);
        if (!view.collection.empty())
            rows = RemoteRows::open(view.collection, *operation, game, shared, target, *this, std::move(purchases), sounds);
    }

    void failure(const std::exception &why) {
        error = why.what();
        failed = world() || (rows && rows->stopsOnError());
        sounds.discardStaged();
    }
    WorldRows *world() const { return rows ? rows->world() : nullptr; }

    bool enabled(RemoteOperation operation) const {
        const auto found = permissions.find(operation);
        return found != permissions.end() && found->second;
    }
    bool retained() const {
        return lan && session->retainsLanPage(lan->owner) && !session->remoteIdentity();
    }
    bool scope() const {
        const auto *state = session->state();
        if (!state || !state->bootComplete || !state->connected || (rows && !rows->available()) ||
            session->revision() != revision || state->route != route || state->profile.registration != registration)
            return false;
        if (lan) {
            const auto *node = session->lanMainServerPage();
            if (!node || node->id != lan->owner || session->lanConnectionEpoch() != lan->connection) return false;
            if (retained()) return true;
        }
        const auto *active = session->remotePrincipal();
        return session->remoteAccessEpoch() == access && active && *active == principal;
    }
    bool current() const {
        return scope() && frame && std::ranges::all_of(frame->registrations(), [&](const auto &b) {
                   return buttons->contains(b);
               });
    }
    bool interactive() const { return started && !returning && current() && !messages->visible(); }
    Button::Callback hover(std::uint64_t token) {
        return [weak = self, token](Button &button) {
            if (auto s = weak.lock(); s && token == s->generation && s->interactive()) {
                auto active = s->buttons->get(button.id());
                if (active.get() == &button) s->buttons->hover(active, s->now);
            }
        };
    }
    void action(const std::shared_ptr<Button> &b, std::uint64_t token, Button::Callback callback) {
        b->on(PointerAction::Up, std::move(callback));
        b->on(PointerAction::Down, [weak = self, token](Button &button) {
            if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                s->buttons->press(s->buttons->get(button.id()));
        });
        b->on(PointerAction::Move, hover(token));
    }
    TutorialRemotePage observe(const std::string &role) const {
        const std::array<ScriptValue, 2> args{std::string(routeName(destination, branch.name)), role};
        return tutorialRemotePage(shared.content.invokeView(entry, "compose", args, {}));
    }

    std::string initial() const {
        auto state = shared.content.invokeView(target, "open", {}, {});
        if (state.empty() || state.size() > 256) throw std::runtime_error("Invalid remote view state");
        return state;
    }

    std::uint64_t nextToken() {
        if (serial == UINT64_MAX) throw std::runtime_error("Remote view generation exhausted");
        return ++serial;
    }

    std::shared_ptr<ViewList> makeList(std::uint64_t token, bool trackHover) {
        return std::make_shared<ViewList>(*renderer, shared, *buttons, *messages, target,
            [weak = self, token](const std::string &event, int value) {
                if (auto owner = weak.lock()) owner->dispatch({"action", event}, token, value);
            }, trackHover ? hover(token) : Button::Callback{});
    }

    using Interaction = ButtonManager::Replacement::Interaction;

    void replacePanel(const std::string &role, bool restore, Interaction interaction, const Render &render) {
        const auto tag = observe(role);
        ButtonManager::Replacement replacement(*buttons, frame->registrations());
        const auto token = restore ? 0 : nextToken();
        auto next = restore ? rootFrame : makeList(token, true);
        if (restore) replacement.attach(next->registrations());
        render(*next);
        frame = std::move(next);
        generation = token;
        observation = tag;
        replacement.commit(interaction);
    }

    ViewList &show(Panel panel, const Render &render) override {
        const bool restore = panel == Panel::List;
        if (restore == (frame == rootFrame)) throw std::logic_error("Invalid form transition");
        replacePanel(restore ? "list" : "form", restore, Interaction::Reset, render);
        return *frame;
    }

    void browse(const std::string &category) {
        auto next = rows->browse(category);
        auto state = initial();
        const bool restore = next->selector();
        replacePanel(restore ? "selector" : "list", restore, Interaction::Retain, [&](ViewList &list) {
            if (!restore) next->compose(list, state, route.back(), now, nullptr);
            list.draw();
        });
        rows = std::move(next);
        page = std::move(state);
    }

    void prepareMenu(const SessionState &world, const SessionAuthentication *login,
                     const std::function<void()> &publish = {}) {
        const bool admin = std::get<RemoteMenu>(destination) == RemoteMenu::Administration;
        const bool operatorMenu = hasOperatorMenu(*menuSite);
        const auto count = !admin && *menuSite == RemoteComputerKind::Uplink ? world.campaignVersionReportEntries() : 0;
        auto state = initial();
        const auto tag = observe("form");
        const auto token = nextToken();
        ButtonManager::Replacement replacement(*buttons, frame ? frame->registrations() : std::vector<std::shared_ptr<Button>>{});
        auto next = makeList(token, true);
        std::map<RemoteOperation, bool> allowed;
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = {remoteSiteName(*menuSite), admin,
                       remoteTitleArgument(*menuSite, world, route.back()), std::int64_t(count)};
        model.bindings.push_back({"permitted", {ScriptKind::String}, ScriptKind::Boolean, [&](auto args) {
            const auto op = remoteOperation(std::get<std::string>(args[0]));
            if (!principal || !op || (*op == RemoteOperation::ReadCampaignVersions && !count)) return false;
            if (lan && *op != RemoteOperation::ListFiles && *op != RemoteOperation::ReadLogs &&
                *op != RemoteOperation::OpenConsole)
                return false;
            if (operatorMenu && !admin && (*op == RemoteOperation::ReadLogs || *op == RemoteOperation::OpenConsole))
                return false;
            auto [item, fresh] = allowed.try_emplace(*op);
            if (fresh) item->second = login ? session->permitsRemote(*login, *op) : session->permitsRemote(*op);
            return item->second;
        }});
        next->compose(state, route.back(), model, now);
        next->draw();
        if (publish) publish();
        page = std::move(state);
        frame = std::move(next);
        permissions = std::move(allowed);
        reports = count;
        generation = token;
        observation = tag;
        selection.reset();
        replacement.commit();
    }

    void prepare(std::string nextPage, const ViewCommand *command = nullptr) {
        const auto *operation = std::get_if<RemoteOperation>(&destination);
        if (!operation || !scope() || !session->permitsRemote(*operation))
            throw std::logic_error("Remote access is stale");
        if (rows && command && command->name == "browse") return browse(command->argument);
        if (rows || snapshot) {
            if (!frame) {
                if (snapshot || branch.open) observation = observe("form");
                else observation = observe(rows->selector() ? "selector" : "list");
                frame = makeList(0, snapshot || rows->tracksHover());
                rootFrame = frame;
            }
            if (snapshot) frame->compose(nextPage, route.back(), snapshot->model(shared), now);
            else rows->compose(*frame, nextPage, route.back(), now, command);
            page = std::move(nextPage);
            return;
        }

        const auto token = nextToken();
        auto removed = frame ? frame->registrations() : std::vector<std::shared_ptr<Button>>{};
        ButtonManager::Replacement replacement(*buttons, removed);
        auto next = std::make_shared<ViewList>(*renderer, shared, *buttons, *messages, target, now,
            [this, token](const std::shared_ptr<Button> &button, std::string event) {
                action(button, token, [weak = self, token, event = std::move(event)](Button &) {
                    if (auto owner = weak.lock()) owner->dispatch({"action", event}, token);
                });
            });
        using enum ScriptKind;
        const std::array<ScriptValue, 2> context{nextPage, route.back()};
        auto role = next->composeCanvas(context, now, ScriptHostFunction{"allowed", {String, String}, Boolean,
            [this, queried = false](std::span<const ScriptValue> args) mutable {
                if (std::exchange(queried, true)) throw std::runtime_error("Only one command query is allowed per view");
                return remoteCommandAllowed(*session, std::get<std::string>(args[0]), std::get<std::string>(args[1]));
            }});
        const auto tag = observe(role);
        next->draw();
        frame = std::move(next);
        page = std::move(nextPage);
        observation = tag;
        request.reset();
        generation = token;
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }

    bool dispatch(const Engine::Input &input, std::uint64_t token, int value = 0, bool repeated = false) {
        if (token != generation || !interactive()) return false;
        const bool refresh = rows && input.kind == "action" && input.key == "refresh";
        try {
            const std::array<ScriptValue, 6> context{std::string(routeName(destination, branch.name)), input.kind,
                                                     input.key, input.x, input.y, repeated};
            const auto event = shared.content.invokeView(entry, "handle", context, {});
            if (event.empty()) return false;
            std::vector<ScriptValue> args{page, event, bool(session->state()->speed)};
            if (rows) {
                if (!branch.open) args.emplace_back(std::int64_t(value));
                rows->arguments(args);
            }
            auto [next, command] = handleView(shared.content, target, args);
            if (command) {
                request.reset();
                if (parent && command->name == "close" && command->argument.empty()) {
                    returning = true;
                } else if (std::holds_alternative<RemoteMenu>(destination)) {
                    const auto op = remoteOperation(command->argument);
                    if (command->name != "select" || !op || !enabled(*op))
                        throw std::runtime_error("Unavailable menu operation");
                    selection = op;
                } else if (failed || (error && command->name == "purchase")) {
                    return false;
                } else if (rows) {
                    prepare(page, &*command);
                } else if (snapshot) {
                    throw std::runtime_error("Unknown data view command");
                } else {
                    request.emplace(prepareRemoteCommand(*session, command->name, std::move(command->argument)));
                    requestFrame = token;
                }
            } else if (failed || next.empty()) {
                return false;
            } else if (next != page || refresh) {
                if (std::holds_alternative<RemoteMenu>(destination) || snapshot || branch.open)
                    throw std::runtime_error("Unexpected form transition");
                prepare(std::move(next));
            }
        } catch (const std::exception &why) {
            failure(why);
            if (refresh) return false;
        }
        return true;
    }
};
std::string_view RemoteView::menuRoute(RemoteComputerKind kind, RemoteMenu menu) {
    const bool main = menu == RemoteMenu::Main;
    switch (kind) {
    case RemoteComputerKind::Uplink: return main ? "internal.menu" : "internal.admin";
    case RemoteComputerKind::CompanyInternal: return main ? "company.menu" : "company.admin";
    case RemoteComputerKind::StockMarket: return main ? "stock-market.menu" : "stock-market.admin";
    case RemoteComputerKind::TestMachine:
        if (main) return "test.menu";
        break;
    case RemoteComputerKind::LanMainServer:
        if (main) return "lan-main-server.menu";
        break;
    case RemoteComputerKind::Mainframe:
        if (main) return "mainframe.menu";
        break;
    case RemoteComputerKind::Criminal:
        if (main) return "criminal.menu";
        break;
    case RemoteComputerKind::Academic:
        if (main) return "academic.menu";
        break;
    case RemoteComputerKind::SocialSecurity:
        if (main) return "social-security.menu";
        break;
    default: throw std::logic_error("Computer has no service menu route");
    }
    throw std::logic_error("Computer has no administrator menu");
}
std::string_view RemoteView::routeName(RemoteRoute destination, std::string_view branch) {
    return branch.empty() ? remoteOperationName(std::get<RemoteOperation>(destination)) : branch;
}
ViewRoute RemoteView::lookup(const ContentSet &content, RemoteRoute destination, std::string_view branch) {
    return lookupView(content, entry, routeName(destination, branch));
}

RemoteView::RemoteView(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons, MessageBox &messages,
                       GameSession &session, std::uint32_t now, RemoteRoute destination, ViewRoute route,
                       const RemoteView *previous, std::optional<RemoteActions> checkout, RemoteBranch branch,
                       const SessionAuthentication *login)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now, destination, std::move(route),
                                     previous ? previous->_state.get() : nullptr, std::move(checkout), std::move(branch), login)) {
    _state->self = _state;
    if (std::holds_alternative<RemoteMenu>(destination)) {
        _state->prepareMenu(*session.state(), login);
        return;
    }
    ButtonManager::Replacement replacement(buttons, {});
    _state->prepare(_state->initial());
    if (_state->rows || _state->snapshot) _state->frame->draw();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
RemoteView::~RemoteView() = default;
void RemoteView::commitEntry() {
    if (_state->snapshot) _state->snapshot->commit(*_state->session);
}
void RemoteView::publishWorld(const SessionState &preview, const std::function<void()> &publish) {
    auto &s = *_state;
    if (s.menuSite == RemoteComputerKind::Uplink && s.destination == RemoteRoute{RemoteMenu::Main} &&
        s.reports != preview.campaignVersionReportEntries()) {
        if (!s.current()) throw std::logic_error("Cannot refresh a stale menu");
        return s.prepareMenu(preview, nullptr, publish);
    }
    auto *world = s.world();
    if (!world) return publish();
    if (!s.current() || s.failed) throw std::logic_error("Cannot publish through a stale view");
    world->publishWorld(*s.frame, s.page, s.route.back(), s.now, preview, publish);
}
const RemoteBranch &RemoteView::branch() const { return _state->branch; }
std::optional<RemoteTransition> RemoteView::takeTransition() {
    auto &s = *_state;
    if (!s.rows) return {};
    auto next = s.rows->takeTransition();
    if (s.failed || !s.interactive()) return {};
    return next;
}
void RemoteView::start() noexcept {
    if (std::holds_alternative<RemoteMenu>(_state->destination)) _state->access = _state->session->remoteAccessEpoch();
    _state->started = true;
}
bool RemoteView::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.interactive()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(s.renderer)))
        return s.dispatch({"key", SDL_GetKeyName(event.key.key)}, s.generation, 0, event.key.repeat);
    if (s.world() && (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) &&
        event.button.button == SDL_BUTTON_LEFT)
        s.world()->pointer(event.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
    auto frame = s.frame;
    frame->event(event);
    return false;
}
void RemoteView::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || !s.current() || s.failed || (s.rows && s.rows->suspended())) return;
    try {
        if (s.frame->queued() && !s.frame->animating()) return s.prepare(s.page);
        s.frame->update(now);
        if (!s.rows) return;
        switch (s.rows->update()) {
        case RemoteRows::Update::None:
            break;
        case RemoteRows::Update::Refresh:
            if (!s.messages->visible() && !s.dispatch({"action", "refresh"}, s.generation))
                s.rows->rejectRefresh(*s.frame);
            break;
        case RemoteRows::Update::Redraw:
            s.prepare(s.page);
            break;
        }
    } catch (const std::exception &why) {
        if (s.rows) s.rows->rejectUpdate();
        s.failure(why);
        if (s.frame->queued()) s.failed = true;
    }
}
void RemoteView::draw() {
    if (_state->current()) _state->frame->draw();
}
bool RemoteView::animating() const {
    if (_state->rows && _state->rows->suspended()) return false;
    return !_state->failed && _state->current() && (_state->frame->animating() || _state->frame->queued());
}
const RemoteRoute &RemoteView::destination() const { return _state->destination; }
std::optional<RemoteOperation> RemoteView::takeSelection() {
    auto selection = std::exchange(_state->selection, {});
    return selection && _state->interactive() ? selection : std::nullopt;
}
std::optional<RetainedLanMenuChoice> RemoteView::retainedChoice(RemoteOperation operation) const {
    const auto &s = *_state;
    if (!s.retained() || !s.interactive() || !s.enabled(operation)) return {};
    return RetainedLanMenuChoice(*s.session, operation, s.lan->owner, s.lan->connection);
}
TutorialRemotePage RemoteView::observation() const { return _state->observation; }
bool RemoteView::stopsOnError() const { return _state->rows && _state->rows->stopsOnError(); }
std::vector<SoundCommand> RemoteView::takeSoundCommands() { return _state->sounds.take(); }
RemoteMenu RemoteView::parentMenu() const { return _state->parent.value(); }
bool RemoteView::takeMenuRequest() { return std::exchange(_state->returning, false) && _state->current(); }
std::optional<PreparedSessionCommand> RemoteView::takeCommand() {
    if (!_state->interactive() || _state->requestFrame != _state->generation) {
        _state->request.reset();
        return {};
    }
    auto request = std::move(_state->request);
    _state->request.reset();
    return request;
}
std::optional<std::string> RemoteView::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> RemoteView::registrations() const {
    return _state->frame ? _state->frame->registrations() : std::vector<std::shared_ptr<Button>>{};
}
} // namespace HackerElite
