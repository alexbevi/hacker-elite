// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/password_breaker.h"

namespace HackerElite {
class GameSession;
struct PasswordTargetState;
struct PasswordTaskSnapshot {
    bool targeted = false;
    PasswordBreakerProgress progress;
    // Captured game data for whole-grapheme projection. Neither secret nor raw
    // guess is a prepared caption, a diagnostic or persisted task state.
    std::string secret;
};
enum class PasswordPresentationPhase { Work, Target, Attach };
struct PasswordTaskChange {
    PasswordTaskSnapshot snapshot;
    PasswordBreakerStatus status;
    unsigned lockedEvents = 0;
    PasswordPresentationPhase phase = PasswordPresentationPhase::Work;
};
class PasswordPresentationCommit {
  public:
    virtual ~PasswordPresentationCommit() = default;
    virtual void publish() noexcept = 0;
};
// C++ presentations own controls, text, timing and audio. Preparation may fail;
// the returned command must own its inputs and publish without allocation/failure.
class PasswordTaskPresentation {
  public:
    virtual ~PasswordTaskPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<PasswordPresentationCommit> prepare(const PasswordTaskChange &change) = 0;
};
class PasswordTargetPresentation {
  public:
    virtual ~PasswordTargetPresentation() = default;
    // Validate the original form/control registrations, not a reused widget ID.
    virtual bool active() const noexcept = 0;
    // Values borrow only this call. Name is supplied for native empty-name
    // fallback; code is supplied only on completion. Completion does not log in.
    virtual std::unique_ptr<PasswordPresentationCommit> prepare(std::optional<std::string_view> name,
                                                                std::optional<std::string_view> code) = 0;
};
// A C++ UserID form owns one token. Closing or replacing it invalidates targets
// even while a work callback retains its internal state during preflight.
class UserIdPasswordTarget {
  public:
    UserIdPasswordTarget(const UserIdPasswordTarget &) = delete;
    UserIdPasswordTarget &operator=(const UserIdPasswordTarget &) = delete;
    UserIdPasswordTarget(UserIdPasswordTarget &&) noexcept = default;
    UserIdPasswordTarget &operator=(UserIdPasswordTarget &&other) noexcept;
    ~UserIdPasswordTarget();
    void close() noexcept;

  private:
    friend class GameSession;
    explicit UserIdPasswordTarget(std::shared_ptr<PasswordTargetState> state) : _state(std::move(state)) {}
    std::shared_ptr<PasswordTargetState> _state;
};
} // namespace HackerElite
