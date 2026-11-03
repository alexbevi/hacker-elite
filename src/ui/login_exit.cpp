// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_exit.h"

namespace HackerElite {
namespace { constexpr auto exitBehavior = "org.hackerelite.base:login.exit"; }

struct LoginExit::State {
    struct Effect {
        bool close;
        std::optional<std::pair<CatalogSelection, CatalogSelection>> message;
    };
    const ContentSet *content;
    std::string locale;
    MessageBox *messages;
    ScriptCancellation cancellation;
    CatalogSelection failureTitle, failureBody;
    std::unique_ptr<BehaviorInstance> instance;
    std::optional<Effect> staged;
    bool invoking = false, cancelled = false, close = false;
    std::string error{};

    void request(Effect effect) {
        if (!invoking || cancelled) throw std::runtime_error("login-exit-v1 requests require an active activate call");
        if (staged) throw std::runtime_error("login-exit-v1 accepts at most one request per activate");
        staged = std::move(effect);
    }
    void activate() {
        if (cancelled || !error.empty()) return;
        if (close) throw std::logic_error("Exit has already been requested");
        if (invoking) throw std::logic_error("Exit activation is already running");
        staged.reset(); invoking = true;
        struct Invocation {
            State *state;
            explicit Invocation(State &value) : state(&value) {}
            Invocation(const Invocation &) = delete;
            Invocation &operator=(const Invocation &) = delete;
            ~Invocation() { state->invoking = false; state->staged.reset(); }
        } invocation(*this);
        try {
            instance->invoke("activate", {}, cancellation);
            if (cancelled || (cancellation && cancellation->load()) || !staged) return;
            if (staged->close) close = true;
            else if (!messages->show(staged->message->first, staged->message->second,
                                    static_cast<std::uint32_t>(SDL_GetTicks())))
                throw std::runtime_error("Exit message box is already visible");
        } catch (const std::exception &failure) {
            instance->cancel();
            if (cancelled || (cancellation && cancellation->load())) { cancelled = true; return; }
            error = failure.what();
            messages->show(failureTitle, failureBody, static_cast<std::uint32_t>(SDL_GetTicks()));
        }
    }
};

LoginExit::LoginExit(const ContentSet &content, std::string locale, ButtonManager &buttons, MessageBox &messages,
                     ScriptCancellation cancellation) {
    const auto icon = buttons.get("exitgame"), label = buttons.get("exitgame_text");
    if (!icon || !label) throw std::invalid_argument("Exit requires registered icon and label controls");
    const auto selected = content.behavior(exitBehavior);
    const auto operation = selected.declaration.exports.find("activate");
    if (!selected.requirements.contains("login-exit-v1") || selected.declaration.exports.size() != 1
        || operation == selected.declaration.exports.end() || !operation->second.arguments.empty()
        || operation->second.result != ScriptKind::Nil)
        throw std::runtime_error("Login exit provider '" + selected.provider + "' requires login-exit-v1 and exactly activate() -> nil");
    auto title = content.catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title");
    auto body = content.catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body");
    _state = std::make_shared<State>(State{&content, std::move(locale), &messages, std::move(cancellation),
                                         std::move(title), std::move(body), {}, {}});
    const std::weak_ptr<State> weak = _state;
    std::vector<ScriptHostFunction> host{
        {"request_close", {}, ScriptKind::Nil, [weak](std::span<const ScriptValue>) -> ScriptValue {
            const auto state = weak.lock();
            if (!state) throw std::runtime_error("Exit owner is no longer active");
            state->request({true, {}}); return {};
        }},
        {"show_message", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [weak](std::span<const ScriptValue> arguments) -> ScriptValue {
                const auto state = weak.lock();
                if (!state) throw std::runtime_error("Exit owner is no longer active");
                auto title = state->content->lookup(exitBehavior, state->locale, std::get<std::string>(arguments[0]));
                auto body = state->content->lookup(exitBehavior, state->locale, std::get<std::string>(arguments[1]));
                state->request({false, std::pair{std::move(title), std::move(body)}}); return {};
            }}
    };
    _state->instance = content.activate(exitBehavior, std::move(host), _state->cancellation);
    const auto callback = [weak](Button &) { if (const auto state = weak.lock()) state->activate(); };
    icon->on(PointerAction::Up, callback);
    label->on(PointerAction::Up, callback);
}
LoginExit::~LoginExit() { cancel(); }
void LoginExit::cancel() {
    _state->cancelled = true; _state->close = false;
    if (_state->instance) _state->instance->cancel();
}
bool LoginExit::closeRequested() const { return _state->close; }
bool LoginExit::failed() const { return !_state->error.empty(); }
const std::string &LoginExit::lastError() const { return _state->error; }
const std::string &LoginExit::provider() const { return _state->instance->provider(); }

} // namespace HackerElite
