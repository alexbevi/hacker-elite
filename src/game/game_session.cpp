/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include <stdexcept>

namespace HackerElite {
namespace {
void checkCancellation(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load()) throw std::runtime_error("Session opening cancelled");
}
void disconnect(SessionState &state) {
    state.connected = false;
    state.route = {"127.0.0.1"};
}
}
SessionOpening::SessionOpening(SessionStorage storage, std::unique_ptr<SessionState> state,
                               SessionOrigin origin, std::vector<std::uint8_t> original, std::unique_ptr<SessionClock> clock,
                               std::unique_ptr<SessionAutosave> autosave, std::unique_ptr<BankLoanTerms> loanTerms, std::unique_ptr<WorldLinkPolicy> linkPolicy)
    : _storage(std::move(storage)), _state(std::move(state)), _origin(origin), _original(std::move(original)),
      _clock(std::move(clock)), _autosave(std::move(autosave)), _loanTerms(std::move(loanTerms)), _linkPolicy(std::move(linkPolicy)) {}
SessionOpening prepareSession(const SessionStorage &storage, const ContentSet &content,
    const OnboardingProfile &profile, const NewSessionFactory &makeNew, ScriptCancellation cancellation) {
    checkCancellation(cancellation);
    auto stored = storage.load(profile, content);
    checkCancellation(cancellation);
    auto state = std::make_unique<SessionState>();
    auto origin = SessionOrigin::Restored;
    std::vector<std::uint8_t> original;
    if (stored) {
        *state = std::move(stored->state);
        original = encodeSessionRecord(*state, content);
    } else {
        if (!makeNew) throw std::logic_error("New session preparation requires a factory");
        *state = makeNew(cancellation);
        const auto &created = state->profile;
        if (state->generation != 0 || state->bootComplete || created.registration != profile.registration
            || created.gateway != profile.gateway || created.stage != profile.stage)
            throw std::runtime_error("New session factory returned a different checkpoint or existing state");
        origin = SessionOrigin::Created;
    }
    disconnect(*state);
    state->validate(content);
    auto clock = std::make_unique<SessionClock>(content, cancellation);
    auto autosave = std::make_unique<SessionAutosave>(cancellation);
    auto loanTerms = std::make_unique<BankLoanTerms>(content, cancellation);
    auto linkPolicy = std::make_unique<WorldLinkPolicy>(content, cancellation);
    checkCancellation(cancellation);
    return SessionOpening(storage, std::move(state), origin, std::move(original), std::move(clock), std::move(autosave), std::move(loanTerms), std::move(linkPolicy));
}
SessionOpenResult GameSession::publish(SessionOpening &opening, const ContentSet &content, ScriptCancellation cancellation) {
    checkCancellation(cancellation);
    if (!opening._state) throw std::logic_error("Session preparation was already consumed");
    opening._state->validate(content);
    SessionOpenResult result{opening._origin, false, {}};
    if (opening._origin == SessionOrigin::Restored) {
        const auto current = opening._storage.load(opening._state->profile, content);
        if (!current || encodeSessionRecord(current->state, content) != opening._original)
            throw SessionStorageError(SessionStorageCode::Stale);
        result.recovered = current->recovered;
        checkCancellation(cancellation);
    } else {
        checkCancellation(cancellation);
        result.cleanup = opening._storage.save(*opening._state, content).cleanup;
    }
    // State allocation and destination preparation precede storage. Ownership
    // transfer cannot fail after a successful first save.
    _state = std::move(opening._state);
    _clock = std::move(opening._clock);
    _autosave = std::move(opening._autosave);
    _loanTerms = std::move(opening._loanTerms);
    _linkPolicy = std::move(opening._linkPolicy);
    ++_revision;
    return result;
}
void GameSession::updateClock(std::uint32_t now) {
    if (_state && _state->bootComplete && _clock) _clock->update(_state->date, _state->speed, now);
}
std::int32_t GameSession::bankLoanRate(std::int32_t loan) {
    if (!_state || !_loanTerms) throw std::logic_error("Loan terms require an active session");
    return _loanTerms->annualRate(loan);
}
std::optional<SessionLinkRemoval> GameSession::prepareLinkRemoval(std::size_t index, std::string_view address) {
    if (!_state || !_state->bootComplete || !_linkPolicy || index >= _state->links.size() ||
        _state->links[index] != address || !_state->findHost(address))
        throw std::runtime_error("Link removal requires a current saved host");
    if (!_linkPolicy->canRemove(address))
        return {};
    auto original = _state->links;
    auto remaining = original;
    remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(index));
    return SessionLinkRemoval(this, _revision, index, std::move(original), std::move(remaining));
}
void GameSession::commitLinkRemoval(SessionLinkRemoval &removal) {
    if (removal._owner != this || !_state || !_state->bootComplete || removal._revision != _revision ||
        !_linkPolicy || !_linkPolicy->checkActive() || _state->links != removal._original ||
        !_state->findHost(removal._original[removal._index])) {
        removal._owner = nullptr;
        throw std::runtime_error("Link removal preparation is no longer current");
    }
    _state->links.swap(removal._remaining);
    removal._owner = nullptr;
}
SessionCompletion GameSession::prepareCompletion(const ContentSet &content) const {
    if (!_state || _state->bootComplete)
        throw std::logic_error("Boot completion requires an unfinished live session");
    auto candidate = std::make_unique<SessionState>(*_state);
    candidate->bootComplete = true;
    candidate->validate(content);
    return SessionCompletion(std::move(candidate), encodeSessionRecord(*_state, content), _revision);
}
SessionPublication GameSession::complete(SessionCompletion &completion, const SessionStorage &storage,
                                          const ContentSet &content, ScriptCancellation cancellation) {
    checkCancellation(cancellation);
    if (!completion._state || !_state || _revision != completion._revision)
        throw SessionStorageError(SessionStorageCode::Stale);
    // Local saves advance transport generation while the prepared destination waits.
    auto current = *_state;
    current.generation = completion._originalGeneration;
    if (encodeSessionRecord(current, content) != completion._original)
        throw SessionStorageError(SessionStorageCode::Stale);
    completion._state->generation = _state->generation;
    const auto result = storage.save(*completion._state, content);
    _state = std::move(completion._state);
    ++_revision;
    return result;
}
SessionPublication GameSession::save(const SessionStorage &storage, const ContentSet &content) {
    if (!_state) throw std::logic_error("Save requires an active session");
    return storage.save(*_state, content);
}
SessionPublication GameSession::logoff(const SessionStorage &storage, const ContentSet &content,
                                        ScriptCancellation cancellation) {
    checkCancellation(cancellation);
    if (!_state || !_state->bootComplete)
        throw std::logic_error("Logoff requires a completed live session");
    auto candidate = *_state;
    disconnect(candidate);
    const auto result = storage.save(candidate, content);
    reset();
    return result;
}
} // namespace HackerElite
