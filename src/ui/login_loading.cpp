// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_loading.h"
#include "ui/profile_feedback.h"
#include "profiles/onboarding_identity.h"
#include "debug/error_report.h"

#include <utility>

namespace HackerElite {

LoginLoading::LoginLoading(const ContentSet &content, std::string locale, ButtonManager &buttons,
                           MessageBox &messages, const OnboardingProfiles *profiles)
    : _content(content), _locale(std::move(locale)), _buttons(buttons), _messages(messages), _profiles(profiles),
      _failureTitle(content.catalogs().lookup(_locale, "hacker-elite:ui.action.failed.title")),
      _failureBody(content.catalogs().lookup(_locale, "hacker-elite:ui.action.failed.body")) {}

LoginLoading::~LoginLoading() { cancel(); }

void LoginLoading::closeOwned() {
    if (_buttons.contains(_ownedDialog.lock())) _messages.close();
    _ownedDialog.reset();
}

void LoginLoading::cancel() {
    _cancelled = true;
    closeOwned();
    _result.reset();
    _error.reset();
    _pending.reset();
}

void LoginLoading::reject(const std::exception &failure, std::uint32_t now, std::string_view reference) {
    _cancelled = true;
    _error = failure.what();
    _pending.reset();
    closeOwned();
    if (_messages.showDiagnostic(_failureTitle, _failureBody, reference, now))
        _ownedDialog = _buttons.get("msgbox_title");
}

void LoginLoading::load(std::string_view name, std::uint32_t now) {
    if (_cancelled) return;
    _result.reset();
    _pending.reset();
    try {
        if (!_profiles) return reportRestoreFailure("unavailable", now);
        OnboardingProfile loaded;
        _result = _profiles->load(name, loaded);
        if (!_result->succeeded()) {
            const auto reason = onboardingErrorCode(_result->error);
            const auto detail = _result->system ? "system=" + std::to_string(_result->system.value()) : std::string{};
            Debug::ErrorReport report(Debug::Component::SaveLoad, std::string("profile-load.") + reason, detail);
            report.frames.emplace_back("read profile checkpoint");
            report.frames.emplace_back("Load agent");
            report.log();
            return reportRestoreFailure(reason, now, Debug::errorReferenceText(report.reference));
        }
        if (!loaded.identity) return reportRestoreFailure("legacy_profile", now);
        if (!supportedStateSchemas(*loaded.identity)) return reportRestoreFailure("unsupported_state", now);
        if (loaded.stage != OnboardingProfile::Stage::GatewaySelected && loaded.stage != OnboardingProfile::Stage::GatewayConnected)
            throw std::logic_error("Unknown standalone stage");
        closeOwned();
        if (!_messages.visible()) _pending = std::move(loaded);
    } catch (const std::exception &failure) {
        reject(failure, now);
    }
}

void LoginLoading::reportRestoreFailure(std::string_view reason, std::uint32_t now, std::string_view reference) {
    if (_cancelled) return;
    _pending.reset();
    try {
        const auto [title, body] = profileFeedback(_content, _locale, "login", reason);
        closeOwned();
        if (_messages.showDiagnostic(title, body, reference, now))
            _ownedDialog = _buttons.get("msgbox_title");
    } catch (const std::exception &failure) {
        reject(failure, now, reference);
    }
}

std::optional<OnboardingReadResult> LoginLoading::takeResult() { return std::exchange(_result, {}); }
std::optional<OnboardingProfile> LoginLoading::takeRestoreRequest() { return std::exchange(_pending, {}); }
std::optional<std::string> LoginLoading::takeError() { return std::exchange(_error, {}); }
} // namespace HackerElite
