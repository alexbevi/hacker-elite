// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_loading.h"
#include "debug/error_report.h"

#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
using LoadMessage = std::pair<CatalogSelection, CatalogSelection>;
const char *failureBody(OnboardingError error) {
    switch (error) {
    case OnboardingError::InvalidName: return "org.hackerelite.base:ui.load.invalid-name.body";
    case OnboardingError::Io:
    case OnboardingError::NotRegular: return "org.hackerelite.base:ui.load.read-failed.body";
    case OnboardingError::UnsupportedFormat: return "org.hackerelite.base:ui.load.unsupported.body";
    case OnboardingError::Version: return "org.hackerelite.base:ui.load.version.body";
    case OnboardingError::EncodedSizeLimit:
    case OnboardingError::InvalidCompression:
    case OnboardingError::InvalidSize:
    case OnboardingError::Checksum:
    case OnboardingError::InvalidFields:
    case OnboardingError::NameMismatch:
    case OnboardingError::CompletionMismatch: return "org.hackerelite.base:ui.load.corrupt.body";
    case OnboardingError::None: break;
    }
    throw std::logic_error("Unknown profile load failure");
}
} // namespace

struct LoginLoading::State {
    const CatalogSet *catalogs;
    std::string locale;
    ButtonManager *buttons;
    MessageBox *messages;
    const OnboardingProfiles *profiles;
    LoadMessage failure;
    std::weak_ptr<Button> ownedDialog;
    std::optional<OnboardingProfile> pending;
    std::optional<OnboardingReadResult> result;
    std::optional<std::string> error;
    bool failed = false, cancelled = false;

    void closeOwned() {
        if (const auto title = ownedDialog.lock(); title && buttons->contains(title)) messages->close();
        ownedDialog.reset();
    }
    void show(std::string_view bodyId, std::uint32_t now, std::string_view reference = {}) {
        const auto title = catalogs->lookup(locale, "org.hackerelite.base:ui.load.title");
        const auto body = catalogs->lookup(locale, bodyId);
        closeOwned();
        const bool opened = reference.empty() ? messages->showError(title, body, now)
                                              : messages->showDiagnostic(title, body, reference, now);
        if (opened) ownedDialog = buttons->get("msgbox_title");
    }
};

LoginLoading::LoginLoading(const CatalogSet &catalogs, std::string locale,
                           ButtonManager &buttons, MessageBox &messages, const OnboardingProfiles *profiles) {
    LoadMessage failure{catalogs.lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                        catalogs.lookup(locale, "org.hackerelite.base:ui.action.failed.body")};
    _state = std::make_unique<State>(State{&catalogs, std::move(locale),
                                          &buttons, &messages, profiles, std::move(failure), {}, {}, {}, {}});
}
LoginLoading::~LoginLoading() { cancel(); }
void LoginLoading::cancel() {
    _state->cancelled = true;
    _state->closeOwned();
    _state->result.reset();
    _state->error.reset();
    _state->pending.reset();
}
void LoginLoading::load(std::string_view name, std::uint32_t now) {
    auto &state = *_state;
    if (state.cancelled || state.failed) return;
    state.result.reset();
    state.pending.reset();
    try {
        OnboardingProfile loaded;
        if (state.profiles) state.result = state.profiles->load(name, loaded);
        const char *body = "org.hackerelite.base:ui.load.unavailable.body";
        if (state.result && !state.result->succeeded()) {
            const auto &result = *state.result;
            const auto detail = result.system ? "system=" + std::to_string(result.system.value()) : std::string{};
            Debug::ErrorReport report(Debug::Component::SaveLoad,
                                      std::string("profile-load.") + onboardingErrorCode(result.error), detail);
            report.frames.emplace_back("read profile checkpoint");
            report.frames.emplace_back("Load agent");
            report.log();
            state.show(failureBody(result.error), now, Debug::errorReferenceText(report.reference));
            return;
        }
        else if (state.result) {
            if (!loaded.identity)
                body = "org.hackerelite.base:ui.load.legacy-import.body";
            else if (!loaded.identity->stateSchemas.empty())
                body = "org.hackerelite.base:ui.load.state-unavailable.body";
            else {
                if (loaded.stage != OnboardingProfile::Stage::GatewaySelected && loaded.stage != OnboardingProfile::Stage::GatewayConnected)
                    throw std::logic_error("Unknown standalone stage");
                state.closeOwned();
                // An unrelated modal prevents destination publication.
                if (!state.messages->visible()) state.pending = std::move(loaded);
                return;
            }
        }
        state.show(body, now);
    } catch (const std::exception &failure) {
        state.failed = true;
        state.error = failure.what();
        state.closeOwned();
        if (state.messages->showError(state.failure.first, state.failure.second, now))
            state.ownedDialog = state.buttons->get("msgbox_title");
    }
}
std::optional<OnboardingReadResult> LoginLoading::takeResult() { return std::exchange(_state->result, {}); }
std::optional<OnboardingProfile> LoginLoading::takeRestoreRequest() {
    if (_state->cancelled || _state->failed) { _state->pending.reset(); return {}; }
    return std::exchange(_state->pending, {});
}
void LoginLoading::reportRestoreFailure(std::string_view messageId, std::uint32_t now, std::string_view reference) {
    if (!_state->cancelled) _state->show(messageId, now, reference);
}
std::optional<std::string> LoginLoading::takeError() { return std::exchange(_state->error, {}); }

} // namespace HackerElite
