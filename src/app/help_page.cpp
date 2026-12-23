// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/help_page.h"
#include "app/view_canvas.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view target = "hacker-elite:help";

HelpPage::Kind pageKind(const std::string &role) {
    if (role == "root") return HelpPage::Kind::Root;
    if (role == "menu") return HelpPage::Kind::Menu;
    if (role == "document") return HelpPage::Kind::Document;
    throw std::runtime_error("Unknown Help page role '" + role + "'");
}
} // namespace
struct HelpPage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    std::weak_ptr<State> self;
    std::unique_ptr<ViewCanvas> frame;
    std::string page;
    Kind kind = Kind::Root;
    std::vector<std::string> route;
    RemotePrincipal principal;
    AgentRegistration registration;
    std::uint64_t revision, access, generation = 0;
    std::uint32_t now;
    std::optional<std::string> error;
    std::optional<PreparedSessionCommand> mailRequest;
    std::uint64_t mailFrame = 0;
    bool started = false, returning = false;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time)
        : renderer(&r), shared(&s), session(&game), buttons(&b), messages(&m),
          revision(game.revision()), access(game.remoteAccessEpoch()), now(time) {
        const auto *state = game.state();
        if (!state || !state->bootComplete || !game.usesGameplay(*s.content) || !state->connected ||
            state->route.size() < 2 || !state->isInternalServices(state->route.back()) ||
            !game.permitsRemote(RemoteOperation::ReadHelp))
            throw std::logic_error("Help requires current Internal Services access");
        const auto *active = game.remotePrincipal();
        if (!active) throw std::logic_error("Help access was cancelled");
        principal = *active;
        route = state->route;
        registration = state->profile.registration;
    }
    bool scope() const {
        const auto *state = session->state();
        const auto *active = session->remotePrincipal();
        return state && state->bootComplete && state->connected && session->revision() == revision &&
               session->remoteAccessEpoch() == access && state->route == route &&
               state->profile.registration == registration && active && *active == principal;
    }
    bool current() const {
        return scope() && frame && std::ranges::all_of(frame->registrations(), [&](const auto &b) {
                   return buttons->contains(b);
               });
    }
    bool interactive() const { return started && current() && !messages->visible(); }
    void action(const std::shared_ptr<Button> &b, std::uint64_t token, Button::Callback callback) {
        b->on(PointerAction::Up, std::move(callback));
        b->on(PointerAction::Down, [weak = self, token](Button &button) {
            if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                s->buttons->press(s->buttons->get(button.id()));
        });
        b->on(PointerAction::Move, [weak = self, token](Button &button) {
            if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                s->buttons->hover(s->buttons->get(button.id()), s->now);
        });
    }
    void prepare(std::string nextPage) {
        if (!scope() || !session->permitsRemote(RemoteOperation::ReadHelp))
            throw std::logic_error("Help access is stale");
        if (nextPage.empty() || nextPage.size() > 256) throw std::runtime_error("Invalid Help page state");
        if (generation == UINT64_MAX) throw std::runtime_error("Help view generation exhausted");
        const auto token = generation + 1;
        auto removed = frame ? frame->registrations() : std::vector<std::shared_ptr<Button>>{};
        ButtonManager::Replacement replacement(*buttons, removed);
        auto next = std::make_unique<ViewCanvas>(*renderer, *shared, *buttons, *messages, std::string(target), now,
            [this, token](const std::shared_ptr<Button> &button, std::string event) {
                action(button, token, [weak = self, token, event = std::move(event)](Button &) {
                    if (auto owner = weak.lock()) owner->dispatch(event, token);
                });
            });
        auto host = next->bindings();
        using enum ScriptKind;
        host.push_back({"allowed", {String, String}, Boolean, [this, queried = false](std::span<const ScriptValue> args) mutable {
            if (std::exchange(queried, true)) throw std::runtime_error("Only one document query is allowed per page");
            if (std::get<std::string>(args[0]) != "document.mail")
                throw std::runtime_error("Unknown Help command");
            return session->canMailDocument(std::get<std::string>(args[1]));
        }});
        const std::array<ScriptValue, 2> args{nextPage, route.back()};
        const auto role = pageKind(shared->content->invokeView(target, "compose", args, std::move(host)));
        if (next->registrations().empty()) throw std::runtime_error("Empty Help page");
        next->draw(true);
        next->draw();
        frame = std::move(next);
        page = std::move(nextPage);
        kind = role;
        mailRequest.reset();
        generation = token;
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }

    bool dispatch(const std::string &event, std::uint64_t token) {
        if (token != generation || !interactive()) return false;
        try {
            struct Command {
                std::string name, argument;
            };
            std::optional<Command> command;
            using enum ScriptKind;
            const ScriptHostFunction submit{"command", {String, String}, Nil,
                [&](std::span<const ScriptValue> args) -> ScriptValue {
                    if (command) throw std::runtime_error("Only one Help command is allowed per action");
                    command.emplace(std::get<std::string>(args[0]), std::get<std::string>(args[1]));
                    return {};
                }};
            const std::array<ScriptValue, 3> args{page, event, bool(session->state()->speed)};
            auto next = shared->content->invokeView(target, "handle", args, {submit});
            if (command) {
                if (next != page) throw std::runtime_error("A Help command cannot change pages");
                mailRequest.reset();
                if (command->name == "close" && command->argument.empty()) {
                    returning = true;
                } else if (command->name == "document.mail") {
                    mailRequest.emplace(prepareSessionCommand(*session, RequestSessionDocument{command->argument}));
                    mailFrame = token;
                } else {
                    throw std::runtime_error("Unknown Help command");
                }
            } else if (next.empty()) {
                return false;
            } else if (next != page) {
                prepare(std::move(next));
            }
        } catch (const std::exception &why) {
            error = why.what();
        }
        return true;
    }
};
HelpPage::HelpPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
                   GameSession &session, std::uint32_t now)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now)) {
    _state->self = _state;
    _state->prepare(shared.content->invokeView(target, "open", {}, {}));
}
HelpPage::~HelpPage() = default;
void HelpPage::start() noexcept { _state->started = true; }
bool HelpPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.interactive() || event.type != SDL_EVENT_KEY_DOWN ||
        event.key.windowID != SDL_GetWindowID(SDL_GetRenderWindow(s.renderer)))
        return false;
    if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) return s.dispatch("return", s.generation);
    if (event.key.key == SDLK_ESCAPE) return s.dispatch("escape", s.generation);
    return false;
}
void HelpPage::update(std::uint32_t now) {
    _state->now = now;
    if (!_state->started || !_state->current()) return;
    try {
        _state->frame->update(now);
    } catch (const std::exception &why) {
        _state->error = why.what();
    }
}
void HelpPage::draw() {
    if (_state->current()) _state->frame->draw();
}
bool HelpPage::animating() const {
    return _state->current() && _state->frame->animating(_state->now);
}
HelpPage::Kind HelpPage::kind() const { return _state->kind; }
bool HelpPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<PreparedSessionCommand> HelpPage::takeMailRequest() {
    if (!_state->interactive() || _state->mailFrame != _state->generation) {
        _state->mailRequest.reset();
        return {};
    }
    auto request = std::move(_state->mailRequest);
    _state->mailRequest.reset();
    return request;
}
std::optional<std::string> HelpPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> HelpPage::registrations() const {
    return _state->frame ? _state->frame->registrations() : std::vector<std::shared_ptr<Button>>{};
}
} // namespace HackerElite
