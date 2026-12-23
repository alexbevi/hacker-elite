// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_view.h"
#include "app/view_canvas.h"
#include "content/view_action.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view entry = "hacker-elite:entry";
} // namespace
struct RemoteView::State {
    SDL_Renderer *renderer;
    ViewSource shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    std::weak_ptr<State> self;
    std::unique_ptr<ViewCanvas> frame;
    std::string page;
    RemoteOperation operation;
    std::string target;
    TutorialRemotePage observation = TutorialRemotePage::Other;
    std::vector<std::string> route;
    RemotePrincipal principal;
    AgentRegistration registration;
    std::uint64_t revision, access, generation = 0;
    std::uint32_t now;
    std::optional<std::string> error;
    std::optional<PreparedSessionCommand> request;
    std::uint64_t requestFrame = 0;
    bool started = false, returning = false;
    State(SDL_Renderer &r, ViewSource s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, RemoteOperation op, std::string view)
        : renderer(&r), shared(s), session(&game), buttons(&b), messages(&m),
          operation(op), target(std::move(view)), revision(game.revision()), access(game.remoteAccessEpoch()), now(time) {
        const auto *state = game.state();
        if (!state || !state->bootComplete || !game.usesGameplay(s.content) || !state->connected ||
            state->route.size() < 2 || !state->isInternalServices(state->route.back()) ||
            !game.permitsRemote(operation))
            throw std::logic_error("Remote view requires current Internal Services access");
        const auto *active = game.remotePrincipal();
        if (!active) throw std::logic_error("Remote access was cancelled");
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
        if (!scope() || !session->permitsRemote(operation))
            throw std::logic_error("Remote access is stale");
        if (nextPage.empty() || nextPage.size() > 256) throw std::runtime_error("Invalid remote view state");
        if (generation == UINT64_MAX) throw std::runtime_error("Remote view generation exhausted");
        const auto token = generation + 1;
        auto removed = frame ? frame->registrations() : std::vector<std::shared_ptr<Button>>{};
        ButtonManager::Replacement replacement(*buttons, removed);
        auto next = std::make_unique<ViewCanvas>(*renderer, shared, *buttons, *messages, target, now,
            [this, token](const std::shared_ptr<Button> &button, std::string event) {
                action(button, token, [weak = self, token, event = std::move(event)](Button &) {
                    if (auto owner = weak.lock()) owner->dispatch({"action", event}, token);
                });
            });
        auto host = next->bindings();
        using enum ScriptKind;
        host.push_back({"allowed", {String, String}, Boolean, [this, queried = false](std::span<const ScriptValue> args) mutable {
            if (std::exchange(queried, true)) throw std::runtime_error("Only one command query is allowed per view");
            return remoteCommandAllowed(*session, std::get<std::string>(args[0]), std::get<std::string>(args[1]));
        }});
        const std::array<ScriptValue, 2> args{nextPage, route.back()};
        const auto role = shared.content.invokeView(target, "compose", args, std::move(host));
        const std::array<ScriptValue, 2> context{std::string(remoteOperationName(operation)), role};
        const auto tag = tutorialRemotePage(shared.content.invokeView(entry, "compose", context, {}));
        if (next->registrations().empty()) throw std::runtime_error("Empty remote view");
        next->draw(true);
        next->draw();
        frame = std::move(next);
        page = std::move(nextPage);
        observation = tag;
        request.reset();
        generation = token;
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }

    bool dispatch(const Engine::Input &input, std::uint64_t token) {
        if (token != generation || !interactive()) return false;
        try {
            const auto context = input.arguments(std::string(remoteOperationName(operation)));
            const auto event = shared.content.invokeView(entry, "handle", context, {});
            if (event.empty()) return false;
            const std::array<ScriptValue, 3> args{page, event, bool(session->state()->speed)};
            auto [next, command] = handleView(shared.content, target, args);
            if (command) {
                request.reset();
                if (command->name == "close" && command->argument.empty()) {
                    returning = true;
                } else {
                    request.emplace(prepareRemoteCommand(*session, command->name, std::move(command->argument)));
                    requestFrame = token;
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
std::string RemoteView::lookup(const ContentSet &content, RemoteOperation operation) {
    const std::array<ScriptValue, 1> args{std::string(remoteOperationName(operation))};
    return content.invokeView(entry, "open", args, {});
}

RemoteView::RemoteView(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons, MessageBox &messages,
                       GameSession &session, std::uint32_t now, RemoteOperation operation, std::string target)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now, operation, std::move(target))) {
    _state->self = _state;
    _state->prepare(shared.content.invokeView(_state->target, "open", {}, {}));
}
RemoteView::~RemoteView() = default;
void RemoteView::start() noexcept { _state->started = true; }
bool RemoteView::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.interactive() || event.type != SDL_EVENT_KEY_DOWN ||
        event.key.windowID != SDL_GetWindowID(SDL_GetRenderWindow(s.renderer)))
        return false;
    return s.dispatch({"key", SDL_GetKeyName(event.key.key)}, s.generation);
}
void RemoteView::update(std::uint32_t now) {
    _state->now = now;
    if (!_state->started || !_state->current()) return;
    try {
        _state->frame->update(now);
    } catch (const std::exception &why) {
        _state->error = why.what();
    }
}
void RemoteView::draw() {
    if (_state->current()) _state->frame->draw();
}
bool RemoteView::animating() const {
    return _state->current() && _state->frame->animating(_state->now);
}
RemoteOperation RemoteView::operation() const { return _state->operation; }
TutorialRemotePage RemoteView::observation() const { return _state->observation; }
bool RemoteView::takeMenuRequest() { return std::exchange(_state->returning, false); }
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
