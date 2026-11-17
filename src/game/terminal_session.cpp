// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/terminal_session.h"
#include "content/content_set.h"

namespace HackerElite {
TerminalSessionOpening::TerminalSessionOpening(SessionStorage storage, OnboardingProfile profile,
                                               SessionObituary obituary, std::vector<std::uint8_t> record,
                                               std::string fingerprint, bool recovered)
    : _storage(std::move(storage)), _profile(std::move(profile)), _obituary(std::move(obituary)),
      _record(std::move(record)), _fingerprint(std::move(fingerprint)), _recovered(recovered) {
}
std::optional<TerminalSessionOpening> prepareTerminalSession(const SessionStorage &storage, const ContentSet &content,
                                                             const OnboardingProfile &profile) {
    auto stored = storage.load(profile, content);
    if (!stored || !stored->state.obituary)
        return {};
    return TerminalSessionOpening(storage, profile, std::move(*stored->state.obituary), std::move(stored->record),
                                  content.sha256(), stored->recovered);
}
void TerminalSessionOpening::verifyCurrent(const ContentSet &content) const {
    if (content.sha256() != _fingerprint)
        throw std::logic_error("Terminal report was prepared with different gameplay content");
    const auto stored = _storage.load(_profile, content);
    if (!stored || stored->record != _record)
        throw SessionStorageError(SessionStorageCode::Stale);
}
} // namespace HackerElite
