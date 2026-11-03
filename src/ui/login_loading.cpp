// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_loading.h"

#include <array>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:login.load-feedback";
using LoadMessage = std::pair<CatalogSelection, CatalogSelection>;
}

struct LoginLoading::State {
    const ContentSet *content;
    std::string locale;
    ButtonManager *buttons;
    MessageBox *messages;
    const OnboardingProfiles *profiles;
    ScriptCancellation cancellation;
    LoadMessage failure;
    std::unique_ptr<BehaviorInstance> instance;
    std::weak_ptr<Button> ownedDialog;
    std::optional<LoadMessage> staged;
    std::optional<OnboardingReadResult> result;
    std::optional<std::string> error;
    bool invoking = false, failed = false, cancelled = false;

    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    void closeOwned() {
        if (const auto title = ownedDialog.lock(); title && buttons->contains(title)) messages->close();
        ownedDialog.reset();
    }
};

LoginLoading::LoginLoading(const ContentSet &content, std::string locale, ButtonManager &buttons,
                           MessageBox &messages, const OnboardingProfiles *profiles, ScriptCancellation cancellation) {
    const auto selected = content.behavior(behavior);
    const auto operation = selected.declaration.exports.find("report");
    if (!selected.requirements.contains("login-load-feedback-v1") || selected.declaration.exports.size() != 1
        || operation == selected.declaration.exports.end()
        || operation->second.arguments != std::vector{ScriptKind::String, ScriptKind::Integer}
        || operation->second.result != ScriptKind::Nil)
        throw std::runtime_error("Load feedback provider '" + selected.provider + "', script '" + selected.declaration.script
            + "' requires login-load-feedback-v1 and report(string, integer) -> nil");
    const auto text = [&](const char *id) { return content.catalogs().lookup(locale, std::string("org.hackerelite.base:") + id); };
    LoadMessage failure{text("ui.action.failed.title"), text("ui.action.failed.body")};
    _state = std::make_shared<State>(State{&content, std::move(locale), &buttons, &messages, profiles, std::move(cancellation),
        std::move(failure), {}, {}, {}, {}, {}});
    const std::weak_ptr<State> weak = _state;
    std::vector<ScriptHostFunction> host{
        {"show_message", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [weak](std::span<const ScriptValue> args) -> ScriptValue {
                const auto state = weak.lock();
                if (!state || state->stopped() || !state->invoking)
                    throw std::runtime_error("login-load-feedback-v1 requires an active report call");
                if (state->staged) throw std::runtime_error("Load feedback accepts at most one message per report");
                auto title = state->content->lookup(behavior, state->locale, std::get<std::string>(args[0]));
                auto body = state->content->lookup(behavior, state->locale, std::get<std::string>(args[1]));
                state->staged = LoadMessage{std::move(title), std::move(body)}; return {};
            }}
    };
    _state->instance = content.activate(behavior, std::move(host), _state->cancellation);
}
LoginLoading::~LoginLoading() { cancel(); }
void LoginLoading::cancel() {
    _state->cancelled = true; _state->instance->cancel(); _state->closeOwned();
    _state->result.reset(); _state->error.reset();
}
void LoginLoading::load(std::string_view name, std::uint32_t now) {
    auto &state = *_state;
    if (state.stopped() || state.failed) return;
    if (state.invoking) throw std::logic_error("Load feedback is already running");
    state.result.reset(); state.staged.reset();
    OnboardingProfile loaded;
    if (state.profiles) state.result = state.profiles->load(name, loaded);
    if (state.stopped()) { state.result.reset(); return; }
    const bool decoded = state.result && state.result->succeeded();
    const std::array<ScriptValue, 2> arguments{
        std::string(!state.result ? "unavailable" : decoded ? "ready" : onboardingErrorCode(state.result->error)),
        decoded ? static_cast<std::int64_t>(loaded.stage) : std::int64_t{0}};
    state.invoking = true;
    struct Invocation {
        State *state;
        explicit Invocation(State &value) : state(&value) {}
        Invocation(const Invocation &) = delete;
        Invocation &operator=(const Invocation &) = delete;
        ~Invocation() { state->invoking = false; state->staged.reset(); }
    } invocation(state);
    try {
        state.instance->invoke("report", arguments, state.cancellation);
        if (state.stopped()) { state.result.reset(); return; }
        if (!state.staged) return;
        // Preserve an unrelated dialog. Repeated load attempts may replace only
        // this consumer's own box, without making a healthy provider fail.
        state.closeOwned();
        if (state.messages->show(state.staged->first, state.staged->second, now))
            state.ownedDialog = state.buttons->get("msgbox_title");
    } catch (const std::exception &failure) {
        state.instance->cancel();
        if (state.stopped()) { state.result.reset(); return; }
        state.failed = true; state.error = failure.what();
        state.closeOwned();
        if (state.messages->show(state.failure.first, state.failure.second, now))
            state.ownedDialog = state.buttons->get("msgbox_title");
    }
}
std::optional<OnboardingReadResult> LoginLoading::takeResult() { return std::exchange(_state->result, {}); }
std::optional<std::string> LoginLoading::takeError() { return std::exchange(_state->error, {}); }
const std::string &LoginLoading::provider() const { return _state->instance->provider(); }

} // namespace HackerElite
