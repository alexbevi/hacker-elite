// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_loading.h"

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
    OnboardingIdentity identity;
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
    void show(std::string_view bodyId, std::uint32_t now) {
        const auto title = catalogs->lookup(locale, "org.hackerelite.base:ui.load.title");
        const auto body = catalogs->lookup(locale, bodyId);
        closeOwned();
        if (messages->show(title, body, now)) ownedDialog = buttons->get("msgbox_title");
    }
};

LoginLoading::LoginLoading(const CatalogSet &catalogs, OnboardingIdentity identity, std::string locale,
                           ButtonManager &buttons, MessageBox &messages, const OnboardingProfiles *profiles) {
    LoadMessage failure{catalogs.lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                        catalogs.lookup(locale, "org.hackerelite.base:ui.action.failed.body")};
    _state = std::make_unique<State>(State{&catalogs, std::move(identity), std::move(locale),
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
        if (state.result && !state.result->succeeded()) body = failureBody(state.result->error);
        else if (state.result) {
            const auto compatible = onboardingCompatibility(loaded, state.identity);
            if (compatible == OnboardingCompatibility::LegacyImportRequired)
                body = "org.hackerelite.base:ui.load.legacy-import.body";
            else if (compatible == OnboardingCompatibility::GameplayMismatch)
                body = "org.hackerelite.base:ui.load.gameplay-mismatch.body";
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
        if (state.messages->show(state.failure.first, state.failure.second, now))
            state.ownedDialog = state.buttons->get("msgbox_title");
    }
}
std::optional<OnboardingReadResult> LoginLoading::takeResult() { return std::exchange(_state->result, {}); }
std::optional<OnboardingProfile> LoginLoading::takeRestoreRequest() {
    if (_state->cancelled || _state->failed) { _state->pending.reset(); return {}; }
    return std::exchange(_state->pending, {});
}
void LoginLoading::reportRestoreFailure(std::string_view messageId, std::uint32_t now) {
    if (!_state->cancelled) _state->show(messageId, now);
}
std::optional<std::string> LoginLoading::takeError() { return std::exchange(_state->error, {}); }

} // namespace HackerElite
