// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_actions.h"
#include "i18n/text_buffer.h"

#include <variant>

namespace HackerElite {
namespace {
constexpr std::array destinations{LoginDestination::Load, LoginDestination::NewUser, LoginDestination::Options};
constexpr std::array<const char *, 3> targets{"org.hackerelite.base:login.proceed", "org.hackerelite.base:login.new-user", "org.hackerelite.base:login.options"};
constexpr std::array<const char *, 3> controls{"userid_proceed", "newgame", "options"};
constexpr std::array<const char *, 3> requests{"request_load", "request_new_user", "request_options"};
constexpr std::array<const char *, 3> unavailable{"ui.action.load-unavailable.body", "ui.action.new-user-unavailable.body", "ui.action.options-unavailable.body"};
using ActionMessage = std::pair<CatalogSelection, CatalogSelection>;
using Effect = std::variant<LoginRequest, ActionMessage>;
}

struct LoginActions::State {
    struct Action {
        std::unique_ptr<BehaviorInstance> instance;
        std::optional<Effect> staged;
        bool invoking = false, failed = false;
    };
    IcuData data;
    const ContentSet *content;
    std::string locale;
    ButtonManager *buttons;
    MessageBox *messages;
    ScriptCancellation cancellation;
    ActionMessage failure;
    CatalogSelection unavailableTitle;
    std::array<CatalogSelection, 3> unavailableBody;
    std::array<Action, 3> actions;
    std::optional<LoginRequest> pending;
    std::optional<LoginActionError> error;
    bool cancelled = false;

    void stage(std::size_t index, Effect effect) {
        auto &action = actions[index];
        if (cancelled || !action.invoking) throw std::runtime_error("login-navigation-v1 requires an active activate call");
        if (action.staged) throw std::runtime_error("login-navigation-v1 accepts at most one request per activate");
        action.staged = std::move(effect);
    }
    void activate(std::size_t index) {
        auto &action = actions[index];
        if (cancelled || action.failed) return;
        if (action.invoking) throw std::logic_error("Login action is already running");
        action.staged.reset(); action.invoking = true;
        struct Invocation {
            Action *action;
            explicit Invocation(Action &value) : action(&value) {}
            Invocation(const Invocation &) = delete;
            Invocation &operator=(const Invocation &) = delete;
            ~Invocation() { action->invoking = false; action->staged.reset(); }
        } invocation(action);
        try {
            if (index == 0) {
                const auto name = buttons->get("userid_name");
                if (!name) throw std::runtime_error("Proceed requires the Name control");
                const TextBuffer valid(data, name->caption);
                const std::array<ScriptValue, 1> arguments{name->caption};
                action.instance->invoke("activate", arguments, cancellation);
            } else action.instance->invoke("activate", {}, cancellation);
            if (cancelled || (cancellation && cancellation->load()) || !action.staged) return;
            if (auto *request = std::get_if<LoginRequest>(&*action.staged)) {
                if (request->destination == LoginDestination::NewUser)
                    buttons->requestTooltip(" ", static_cast<std::uint32_t>(SDL_GetTicks()));
                pending = std::move(*request);
            } else {
                const auto &message = std::get<ActionMessage>(*action.staged);
                if (!messages->show(message.first, message.second, static_cast<std::uint32_t>(SDL_GetTicks())))
                    throw std::runtime_error("Login action message box is already visible");
            }
        } catch (const std::exception &failureValue) {
            action.instance->cancel();
            if (cancelled || (cancellation && cancellation->load())) return;
            action.failed = true; error = LoginActionError{action.instance->provider(), failureValue.what()};
            messages->show(failure.first, failure.second, static_cast<std::uint32_t>(SDL_GetTicks()));
        }
    }
};

LoginActions::LoginActions(const IcuData &data, const ContentSet &content, std::string locale,
                           ButtonManager &buttons, MessageBox &messages, ScriptCancellation cancellation) {
    for (const auto control : {"userid_name", "userid_proceed", "newgame", "newgame_text", "options", "options_text"})
        if (!buttons.get(control)) throw std::invalid_argument("Login actions require registered controls");
    const auto text = [&](const char *id) { return content.catalogs().lookup(locale, std::string("org.hackerelite.base:") + id); };
    _state = std::make_shared<State>(State{data, &content, locale, &buttons, &messages, std::move(cancellation),
        {text("ui.action.failed.title"), text("ui.action.failed.body")}, text("ui.action.unavailable.title"),
        {text(unavailable[0]), text(unavailable[1]), text(unavailable[2])}, {}, {}, {}});
    const std::weak_ptr<State> weak = _state;
    for (std::size_t i = 0; i < targets.size(); ++i) {
        const auto selected = content.behavior(targets[i]);
        const auto operation = selected.declaration.exports.find("activate");
        const std::vector<ScriptKind> arguments = i == 0 ? std::vector{ScriptKind::String} : std::vector<ScriptKind>{};
        if (!selected.requirements.contains("login-navigation-v1") || selected.declaration.exports.size() != 1
            || operation == selected.declaration.exports.end() || operation->second.arguments != arguments
            || operation->second.result != ScriptKind::Nil)
            throw std::runtime_error("Login navigation provider '" + selected.provider + "' requires login-navigation-v1 and compatible activate");
        std::vector<ScriptHostFunction> host{
            {requests[i], arguments, ScriptKind::Nil, [weak, i](std::span<const ScriptValue> args) -> ScriptValue {
                const auto state = weak.lock();
                if (!state) throw std::runtime_error("Login action owner is no longer active");
                std::string name;
                if (i == 0) { name = std::get<std::string>(args[0]); const TextBuffer valid(state->data, name); }
                state->stage(i, LoginRequest{destinations[i], std::move(name)}); return {};
            }},
            {"show_message", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
                [weak, i](std::span<const ScriptValue> args) -> ScriptValue {
                    const auto state = weak.lock();
                    if (!state) throw std::runtime_error("Login action owner is no longer active");
                    auto title = state->content->lookup(targets[i], state->locale, std::get<std::string>(args[0]));
                    auto body = state->content->lookup(targets[i], state->locale, std::get<std::string>(args[1]));
                    state->stage(i, ActionMessage{std::move(title), std::move(body)}); return {};
                }}
        };
        _state->actions[i].instance = content.activate(targets[i], std::move(host), _state->cancellation);
    }
    // Publish bindings only after every selected module has initialized successfully.
    for (std::size_t i = 0; i < controls.size(); ++i) {
        const auto callback = [weak, i](Button &) { if (const auto state = weak.lock()) state->activate(i); };
        buttons.get(controls[i])->on(PointerAction::Up, callback);
        if (i) buttons.get(std::string(controls[i]) + "_text")->on(PointerAction::Up, callback);
    }
}
LoginActions::~LoginActions() { cancel(); }
void LoginActions::cancel() {
    _state->cancelled = true; _state->pending.reset(); _state->error.reset();
    for (auto &action : _state->actions) if (action.instance) action.instance->cancel();
}
std::optional<LoginRequest> LoginActions::takeRequest() { return std::exchange(_state->pending, {}); }
std::optional<LoginActionError> LoginActions::takeError() { return std::exchange(_state->error, {}); }
void LoginActions::reportUnavailable(const LoginRequest &request, std::uint32_t now) {
    if (_state->cancelled) return;
    for (std::size_t i = 0; i < destinations.size(); ++i) if (destinations[i] == request.destination) {
        _state->messages->show(_state->unavailableTitle, _state->unavailableBody[i], now); return;
    }
    throw std::invalid_argument("Unknown login destination");
}

} // namespace HackerElite
