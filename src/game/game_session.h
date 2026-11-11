// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_storage.h"
#include "game/bank_loan_terms.h"
#include "game/world_link_policy.h"
#include "game/session_clock.h"
#include "game/session_autosave.h"
#include "game/task_registry.h"
#include "game/tutorial_progression.h"
#include "scripts/program.h"
#include <functional>
#include <utility>

namespace HackerElite {
enum class SessionOrigin { Created, Restored };
struct SessionOpenResult {
    SessionOrigin origin;
    bool recovered;
    std::error_code cleanup;
};
using NewSessionFactory = std::function<SessionState(ScriptCancellation)>;
class SessionOpening {
public:
    SessionOpening(const SessionOpening &) = delete;
    SessionOpening &operator=(const SessionOpening &) = delete;
    SessionOpening(SessionOpening &&) noexcept = default;
    SessionOpening &operator=(SessionOpening &&) noexcept = default;
    // Borrowed until this preparation is published, moved or destroyed. Null
    // after consumption; destination preparation can inspect it without writes.
    const SessionState *state() const { return _state.get(); }
private:
    friend class GameSession;
    friend SessionOpening prepareSession(const SessionStorage &, const ContentSet &,
        const OnboardingProfile &, const NewSessionFactory &, ScriptCancellation);
    SessionOpening(SessionStorage storage, std::unique_ptr<SessionState> state,
                   SessionOrigin origin, std::vector<std::uint8_t> original, std::string gameplayFingerprint,
                   std::unique_ptr<SessionClock> clock, std::unique_ptr<SessionAutosave> autosave,
                   std::unique_ptr<BankLoanTerms> loanTerms, std::unique_ptr<WorldLinkPolicy> linkPolicy,
                   std::shared_ptr<TaskRegistry> tasks);
    SessionStorage _storage;
    std::unique_ptr<SessionState> _state;
    SessionOrigin _origin;
    std::vector<std::uint8_t> _original;
    std::string _gameplayFingerprint;
    std::unique_ptr<SessionClock> _clock;
    std::unique_ptr<SessionAutosave> _autosave;
    std::unique_ptr<BankLoanTerms> _loanTerms;
    std::unique_ptr<WorldLinkPolicy> _linkPolicy;
    std::shared_ptr<TaskRegistry> _tasks;
};
// Read before considering creation. The synchronous factory is called only for
// absent slots and is not retained. Preparation never saves or changes live state.
SessionOpening prepareSession(const SessionStorage &storage, const ContentSet &content,
    const OnboardingProfile &profile, const NewSessionFactory &makeNew, ScriptCancellation cancellation = {});
class SessionCompletion {
public:
    SessionCompletion(const SessionCompletion &) = delete;
    SessionCompletion &operator=(const SessionCompletion &) = delete;
    SessionCompletion(SessionCompletion &&) noexcept = default;
    SessionCompletion &operator=(SessionCompletion &&) noexcept = default;
    // Borrowed until completion, move or destruction; null after successful transfer.
    const SessionState *state() const { return _state.get(); }
private:
    friend class GameSession;
    SessionCompletion(std::unique_ptr<SessionState> state, std::vector<std::uint8_t> original, std::uint64_t revision)
        : _originalGeneration(state->generation), _state(std::move(state)), _original(std::move(original)),
          _revision(revision) {}
    std::uint32_t _originalGeneration;
    std::unique_ptr<SessionState> _state;
    std::vector<std::uint8_t> _original;
    std::uint64_t _revision;
};
class GameSession;
// One prepared removal. The borrowed session outlives it; moves consume the old
// handle. No live state changes until commit, and commit never reevaluates Lua.
class SessionLinkRemoval {
public:
    SessionLinkRemoval(const SessionLinkRemoval &) = delete;
    SessionLinkRemoval &operator=(const SessionLinkRemoval &) = delete;
    SessionLinkRemoval(SessionLinkRemoval &&other) noexcept
        : _owner(std::exchange(other._owner, nullptr)), _revision(other._revision), _index(other._index),
          _original(std::move(other._original)), _remaining(std::move(other._remaining)) {}
    const std::vector<std::string> &links() const { return _remaining; }

private:
    friend class GameSession;
    SessionLinkRemoval(const GameSession *owner, std::uint64_t revision, std::size_t index,
                       std::vector<std::string> original, std::vector<std::string> remaining)
        : _owner(owner), _revision(revision), _index(index), _original(std::move(original)), _remaining(std::move(remaining)) {}
    const GameSession *_owner;
    std::uint64_t _revision;
    std::size_t _index;
    std::vector<std::string> _original, _remaining;
};
class GameSession {
public:
    GameSession() = default;
    ~GameSession();
    GameSession(const GameSession &) = delete;
    GameSession &operator=(const GameSession &) = delete;
    GameSession(GameSession &&) = delete;
    GameSession &operator=(GameSession &&) = delete;
    // Borrowed until reset/publication. Views should borrow this owner rather
    // than retain a state pointer across a handoff.
    SessionState *state() { return _state.get(); }
    const SessionState *state() const { return _state.get(); }
    // Transient ownership revision; RNG/save generations may change within a session.
    std::uint64_t revision() const noexcept { return _revision; }
    bool usesGameplay(const ContentSet &content) const { return _state && _gameplayFingerprint == content.sha256(); }
    void reset();
    void startAutosave(std::uint32_t now) noexcept { if (_autosave) _autosave->start(now); }
    bool autosaveRunning() const { return _state && _autosave && _autosave->running(); }
    bool autosaveDue(std::uint32_t now) { return _state && _autosave && _autosave->due(now); }
    void autosaveAttempted(std::uint32_t now) noexcept { if (_autosave) _autosave->attempted(now); }
    // In-session save advances generation only; live views retain their revision.
    SessionPublication save(const SessionStorage &storage, const ContentSet &content);
    // Before interface updates; boot-incomplete state never invokes the rule.
    // Provider failure throws once and freezes this clock until reset/publication.
    void updateClock(std::uint32_t now);
    // Borrowed until reset/publication; callbacks should resolve current handles
    // through this session instead of retaining a registry pointer.
    TaskRegistry *tasks() { return _tasks.get(); }
    const TaskRegistry *tasks() const { return _tasks.get(); }
    // Script43's direct path has no installed-file check. The software launcher
    // uses the separate live title/version admission below.
    // Selected content outlives the Tutorial contexts launched here.
    TaskHandle startTutorial(const ContentSet &content, std::string locale);
    std::optional<TaskHandle> runInstalledSoftware(std::string_view title, float version,
                                                 const ContentSet &content, std::string locale);
    // Borrowed until the next task operation/update or session replacement.
    const TutorialSnapshot *tutorial(TaskHandle handle) const;
    // UI intents only. Tick is reserved for shared CPU dispatch.
    void tutorialEvent(TaskHandle handle, TutorialEvent event, TutorialObservation observation = {});
    void updateTasks(const TaskClock &clock, TutorialObservation observation = {});
    // Shared game-rule evaluation, independent of any account page.
    std::int32_t bankLoanRate(std::int32_t loan);
    // Null means denied. Unknown/stale saved identity rejects before rule execution.
    std::optional<SessionLinkRemoval> prepareLinkRemoval(std::size_t index, std::string_view address);
    // Recheck owner/revision/full saved list before one no-throw swap. Stale,
    // consumed or cancelled preparations cannot change live links.
    void commitLinkRemoval(SessionLinkRemoval &removal);
    // Recheck restored state or save the prepared new state before replacing
    // live ownership. Failure retains both old live state and the preparation.
    // Cancellation is checked before commit; successful storage is not cancelled.
    SessionOpenResult publish(SessionOpening &opening, const ContentSet &content, ScriptCancellation cancellation = {});
    // Destination preparation sees a completed copy; the active boot stays unchanged.
    SessionCompletion prepareCompletion(const ContentSet &content) const;
    // Save before transferring ownership. Failure retains both values for explicit retry.
    SessionPublication complete(SessionCompletion &completion, const SessionStorage &storage,
                                const ContentSet &content, ScriptCancellation cancellation = {});
    // Caller preflights login first. Save a disconnected copy, then retire the session.
    SessionPublication logoff(const SessionStorage &storage, const ContentSet &content,
                              ScriptCancellation cancellation = {});
private:
    std::unique_ptr<SessionState> _state;
    std::string _gameplayFingerprint;
    std::unique_ptr<SessionClock> _clock;
    std::unique_ptr<SessionAutosave> _autosave;
    std::unique_ptr<BankLoanTerms> _loanTerms;
    std::unique_ptr<WorldLinkPolicy> _linkPolicy;
    TutorialObservation _taskObservation;
    // An active update retains this owner if a task callback resets the session.
    // Payloads borrow this GameSession, which must outlive the update call.
    std::shared_ptr<TaskRegistry> _tasks;
    std::uint64_t _revision = 0;
};
}
