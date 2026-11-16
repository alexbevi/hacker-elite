// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include <algorithm>
#include <type_traits>

namespace HackerElite {
namespace {
const SessionComputer &socialSecurityComputer(const SessionState &state) {
    if (!state.connected || state.route.size() < 2 || !state.socialSecurity || !state.socialSecurity->host ||
        state.route.back() != *state.socialSecurity->host)
        throw std::logic_error("Social-security access requires the current canonical social-security host");
    const auto *computer = state.findComputer(state.route.back());
    if (!computer) throw std::logic_error("Social-security computer is unavailable");
    return *computer;
}
bool proxyRunning(const SecurityComputer &computer) {
    return std::ranges::any_of(computer.systems, [](const auto &system) {
        return system.type == 1 && system.enabled && !system.bypassed;
    });
}
}
SocialSecurityAccess GameSession::socialSecurityEditAccess(const ContentSet &content, SocialSecurityAction action,
                                              ScriptCancellation cancellation) {
    if (!_state || !_state->bootComplete || !usesGameplay(content))
        throw std::logic_error("Social-security access requires the active session selection");
    (void)socialSecurityComputer(*_state);
    const auto *principal = remotePrincipal();
    if (!principal || !permitsRemote(RemoteOperation::ReadRecords)) return SocialSecurityAccess::AccessDenied;
    const auto *computer = securityComputer();
    if (!computer) throw std::logic_error("Record edit requires current live security");
    return socialSecurityAccess(content, action, principal->security, proxyRunning(*computer), std::move(cancellation));
}
SessionSocialSecurityEdit GameSession::prepareSocialSecurityEdit(RecordId id, const SocialSecurityFields &fields,
                                                    const ContentSet &content, ScriptCancellation cancellation) {
    if (!_state) throw std::logic_error("Social-security edit requires a live session");
    const auto &computer = socialSecurityComputer(*_state);
    const auto *record = computer.records.find(id);
    if (!record || !record->field("Name") || record->field("Password"))
        throw std::logic_error("Social-security edit requires a current data record");
    const auto outcome = socialSecurityEditAccess(content, SocialSecurityAction::Commit, cancellation);
    auto after = std::make_unique<SessionState>(*_state);
    if (outcome == SocialSecurityAccess::Allowed) {
        auto &bank = std::ranges::find(after->companyWorld->computers, computer.address, &SessionComputer::address)->records;
        bank.setField(id, "Social Security", fields.number);
        bank.setField(id, "D.O.B", fields.dateOfBirth);
        bank.setField(id, "Marital Status", fields.maritalStatus);
        bank.setField(id, "Personal Status", fields.personalStatus);
        after->validate(content);
    }
    return SessionSocialSecurityEdit(this, _revision, _accessEpoch, _security ? _security->_epoch : 0, outcome, std::move(after),
                               encodeSessionRecord(*_state, content), std::move(cancellation));
}
void GameSession::commitSocialSecurityEdit(SessionSocialSecurityEdit &edit, const ContentSet &content) {
    if (edit._owner != this || edit._outcome != SocialSecurityAccess::Allowed || !_state || !edit._after || !usesGameplay(content) ||
        edit._revision != _revision || edit._accessEpoch != _accessEpoch || !_security || edit._securityEpoch != _security->_epoch ||
        (edit._cancellation && edit._cancellation->load()) || !remotePrincipal() ||
        encodeSessionRecord(*_state, content) != edit._before)
        throw std::logic_error("Social-security edit is stale, denied, consumed or cancelled");
    const auto &computer = socialSecurityComputer(*_state);
    auto &beforeBank = std::ranges::find(_state->companyWorld->computers, computer.address, &SessionComputer::address)->records;
    auto &afterBank = std::ranges::find(edit._after->companyWorld->computers, computer.address, &SessionComputer::address)->records;
    static_assert(std::is_nothrow_swappable_v<RecordBank>);
    std::swap(beforeBank, afterBank);
    edit._owner = nullptr;
}
} // namespace HackerElite
