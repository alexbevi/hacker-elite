// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/terminal_session.h"
#include "content/content_set.h"

namespace HackerElite {
TerminalSessionOpening::TerminalSessionOpening(SessionStorage storage, OnboardingProfile profile,
                                               SessionObituary obituary, StoredSession stored,
                                               std::string fingerprint)
    : _storage(std::move(storage)), _profile(std::move(profile)), _obituary(std::move(obituary)),
      _generation(stored.state.generation), _stored(std::move(stored)), _fingerprint(std::move(fingerprint)) {
    _stored.state = SessionState();
}
std::optional<TerminalSessionOpening> prepareTerminalSession(const SessionStorage &storage, const ContentSet &content,
                                                             const OnboardingProfile &profile) {
    auto stored = storage.load(profile, content);
    if (!stored) return {};
    return prepareTerminalSession(storage, content, profile, std::move(*stored));
}
std::optional<TerminalSessionOpening> prepareTerminalSession(const SessionStorage &storage, const ContentSet &content,
    const OnboardingProfile &profile, StoredSession stored) {
    if (!stored.state.obituary) return {};
    auto obituary = std::move(*stored.state.obituary);
    return TerminalSessionOpening(storage, profile, std::move(obituary), std::move(stored), content.sha256());
}
void TerminalSessionOpening::verifyCurrent(const ContentSet &content) const {
    if (content.sha256() != _fingerprint)
        throw std::logic_error("Terminal report was prepared with different gameplay content");
    (void)_storage.verifyCurrent(_profile, content, _stored);
}
} // namespace HackerElite
