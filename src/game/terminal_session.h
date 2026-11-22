// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_storage.h"

namespace HackerElite {
// An owned report snapshot, with no clock, world rules or active GameSession.
class TerminalSessionOpening {
  public:
    const SessionObituary &obituary() const { return _obituary; }
    bool recovered() const { return _stored.recovered; }
    std::uint32_t generation() const { return _generation; }
    // Recheck after preparing the destination, before replacing the active view.
    void verifyCurrent(const ContentSet &content) const;

  private:
    friend class GameSession;
    friend std::optional<TerminalSessionOpening> prepareTerminalSession(const SessionStorage &, const ContentSet &,
                                                                        const OnboardingProfile &, StoredSession);
    TerminalSessionOpening(SessionStorage storage, OnboardingProfile profile, SessionObituary obituary,
                           StoredSession stored, std::string fingerprint);
    SessionStorage _storage;
    OnboardingProfile _profile;
    SessionObituary _obituary;
    std::uint32_t _generation;
    StoredSession _stored;
    std::string _fingerprint;
};
// Pure storage/capture. Nonterminal or absent records return no terminal opening.
std::optional<TerminalSessionOpening> prepareTerminalSession(const SessionStorage &storage, const ContentSet &content,
                                                             const OnboardingProfile &profile);
std::optional<TerminalSessionOpening> prepareTerminalSession(const SessionStorage &storage, const ContentSet &content,
    const OnboardingProfile &profile, StoredSession stored);
} // namespace HackerElite
