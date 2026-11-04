// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_loading.h"
#include "profiles/onboarding_identity.h"

#include <array>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:login.load-feedback";
using LoadMessage = std::pair<CatalogSelection, CatalogSelection>;
struct Restore {};
using Effect = std::variant<LoadMessage, Restore>;
} // namespace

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
    std::optional<Effect> staged;
    std::optional<OnboardingProfile> candidate, pending;
    std::optional<OnboardingReadResult> result;
    std::optional<std::string> error;
    bool invoking = false, failed = false, cancelled = false;
    bool restoring = false, eligible = false;

    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    void closeOwned() {
        if (const auto title = ownedDialog.lock(); title && buttons->contains(title))
            messages->close();
        ownedDialog.reset();
    }
};

LoginLoading::LoginLoading(const ContentSet &content, std::string locale, ButtonManager &buttons, MessageBox &messages,
                           const OnboardingProfiles *profiles, ScriptCancellation cancellation) {
    const auto selected = content.behavior(behavior);
    const auto operation = selected.declaration.exports.find("report");
    if (!selected.requirements.contains("login-load-feedback-v1") || selected.declaration.exports.size() != 1 ||
        operation == selected.declaration.exports.end() ||
        operation->second.arguments != std::vector{ScriptKind::String, ScriptKind::Integer} ||
        operation->second.result != ScriptKind::Nil)
        throw std::runtime_error("Load feedback provider '" + selected.provider + "', script '" +
                                 selected.declaration.script +
                                 "' requires login-load-feedback-v1 and report(string, integer) -> nil");
    const auto text = [&](const char *id) {
        return content.catalogs().lookup(locale, std::string("org.hackerelite.base:") + id);
    };
    LoadMessage failure{text("ui.action.failed.title"), text("ui.action.failed.body")};
    _state = std::make_shared<State>(State{&content,
                                           std::move(locale),
                                           &buttons,
                                           &messages,
                                           profiles,
                                           std::move(cancellation),
                                           std::move(failure),
                                           {},
                                           {},
                                           {},
                                           {},
                                           {},
                                           {},
                                           {}});
    _state->restoring = selected.requirements.contains("login-restore-v1");
    const std::weak_ptr<State> weak = _state;
    std::vector<ScriptHostFunction> host{
        {"show_message",
         {ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [weak](std::span<const ScriptValue> args) -> ScriptValue {
             const auto state = weak.lock();
             if (!state || state->stopped() || !state->invoking)
                 throw std::runtime_error("login-load-feedback-v1 requires an active report call");
             if (state->staged)
                 throw std::runtime_error("Load feedback accepts one message or restore per report");
             auto title = state->content->lookup(behavior, state->locale, std::get<std::string>(args[0]));
             auto body = state->content->lookup(behavior, state->locale, std::get<std::string>(args[1]));
             state->staged = LoadMessage{std::move(title), std::move(body)};
             return {};
         }}};
    if (_state->restoring)
        host.push_back({"request_restore", {}, ScriptKind::Nil, [weak](std::span<const ScriptValue>) -> ScriptValue {
                            const auto state = weak.lock();
                            if (!state || state->stopped() || !state->invoking || !state->eligible || !state->candidate)
                                throw std::runtime_error(
                                    "Restore requires a compatible standalone candidate in report");
                            if (state->staged)
                                throw std::runtime_error("Load feedback accepts one message or restore per report");
                            state->staged = Restore{};
                            return {};
                        }});
    _state->instance = content.activate(behavior, std::move(host), _state->cancellation);
}
LoginLoading::~LoginLoading() { cancel(); }
void LoginLoading::cancel() {
    _state->cancelled = true;
    _state->instance->cancel();
    _state->closeOwned();
    _state->result.reset();
    _state->error.reset();
    _state->candidate.reset();
    _state->pending.reset();
}
void LoginLoading::load(std::string_view name, std::uint32_t now) {
    auto &state = *_state;
    if (state.stopped() || state.failed)
        return;
    if (state.invoking)
        throw std::logic_error("Load feedback is already running");
    state.result.reset();
    state.staged.reset();
    state.pending.reset();
    state.candidate.reset();
    state.eligible = false;
    OnboardingProfile loaded;
    if (state.profiles)
        state.result = state.profiles->load(name, loaded);
    if (state.stopped()) {
        state.result.reset();
        return;
    }
    const bool decoded = state.result && state.result->succeeded();
    std::string status = !state.result ? "unavailable" : decoded ? "ready" : onboardingErrorCode(state.result->error);
    if (decoded && state.restoring) {
        const auto compatible = onboardingCompatibility(loaded, captureOnboardingIdentity(*state.content));
        if (compatible == OnboardingCompatibility::LegacyImportRequired)
            status = "legacy_import_required";
        else if (compatible == OnboardingCompatibility::GameplayMismatch)
            status = "gameplay_mismatch";
        else if (!loaded.identity->stateSchemas.empty())
            status = "unsupported_state";
        else {
            state.eligible = true;
            state.candidate = std::move(loaded);
        }
    }
    const std::array<ScriptValue, 2> arguments{status,
                                               decoded ? static_cast<std::int64_t>(loaded.stage) : std::int64_t{0}};
    state.invoking = true;
    struct Invocation {
        State *state;
        explicit Invocation(State &value) : state(&value) {}
        Invocation(const Invocation &) = delete;
        Invocation &operator=(const Invocation &) = delete;
        ~Invocation() {
            state->invoking = false;
            state->staged.reset();
            state->candidate.reset();
            state->eligible = false;
        }
    } invocation(state);
    try {
        state.instance->invoke("report", arguments, state.cancellation);
        if (state.stopped()) {
            state.result.reset();
            return;
        }
        if (!state.staged)
            return;
        // Preserve an unrelated dialog. Repeated load attempts may replace only
        // this consumer's own box, without making a healthy provider fail.
        state.closeOwned();
        if (std::holds_alternative<Restore>(*state.staged)) {
            if (!state.messages->visible())
                state.pending = std::move(state.candidate);
            return;
        }
        const auto &message = std::get<LoadMessage>(*state.staged);
        if (state.messages->show(message.first, message.second, now))
            state.ownedDialog = state.buttons->get("msgbox_title");
    } catch (const std::exception &failure) {
        state.instance->cancel();
        if (state.stopped()) {
            state.result.reset();
            return;
        }
        state.failed = true;
        state.error = failure.what();
        state.closeOwned();
        if (state.messages->show(state.failure.first, state.failure.second, now))
            state.ownedDialog = state.buttons->get("msgbox_title");
    }
}
std::optional<OnboardingReadResult> LoginLoading::takeResult() { return std::exchange(_state->result, {}); }
std::optional<OnboardingProfile> LoginLoading::takeRestoreRequest() {
    if (_state->stopped() || _state->failed) {
        _state->pending.reset();
        return {};
    }
    return std::exchange(_state->pending, {});
}
void LoginLoading::reportRestoreFailure(std::string_view messageId, std::uint32_t now) {
    auto &state = *_state;
    if (state.stopped())
        return;
    state.closeOwned();
    if (state.messages->show(state.content->catalogs().lookup(state.locale, "org.hackerelite.base:ui.load.title"),
                             state.content->catalogs().lookup(state.locale, messageId), now))
        state.ownedDialog = state.buttons->get("msgbox_title");
}
std::optional<std::string> LoginLoading::takeError() { return std::exchange(_state->error, {}); }
const std::string &LoginLoading::provider() const { return _state->instance->provider(); }

} // namespace HackerElite
