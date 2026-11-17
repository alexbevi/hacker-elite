// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_storage.h"

namespace HackerElite {
// An owned report snapshot, with no clock, world rules or active GameSession.
class TerminalSessionOpening {
  public:
    const SessionObituary &obituary() const { return _obituary; }
    bool recovered() const { return _recovered; }
    // Recheck after preparing the destination, before replacing the active view.
    void verifyCurrent(const ContentSet &content) const;

  private:
    friend std::optional<TerminalSessionOpening> prepareTerminalSession(const SessionStorage &, const ContentSet &,
                                                                        const OnboardingProfile &);
    TerminalSessionOpening(SessionStorage storage, OnboardingProfile profile, SessionObituary obituary,
                           std::vector<std::uint8_t> record, std::string fingerprint, bool recovered);
    SessionStorage _storage;
    OnboardingProfile _profile;
    SessionObituary _obituary;
    std::vector<std::uint8_t> _record;
    std::string _fingerprint;
    bool _recovered;
};
// Pure storage/capture. Nonterminal or absent records return no terminal opening.
std::optional<TerminalSessionOpening> prepareTerminalSession(const SessionStorage &storage, const ContentSet &content,
                                                             const OnboardingProfile &profile);
} // namespace HackerElite
