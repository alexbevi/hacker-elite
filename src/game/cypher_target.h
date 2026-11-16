// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <memory>
#include <utility>

namespace HackerElite {
class GameSession;
struct CypherTargetState;
class CypherTargetPresentation {
  public:
    virtual ~CypherTargetPresentation() = default;
    // Check the owning page's registrations, not a reused control identity.
    virtual bool active() const noexcept = 0;
    virtual unsigned unlocked() const noexcept = 0;
};
// Owned by one C++ cypher page. Closing it retires pending authentication even
// when a prepared command still retains the internal scope.
class CypherTarget {
  public:
    CypherTarget(const CypherTarget &) = delete;
    CypherTarget &operator=(const CypherTarget &) = delete;
    CypherTarget(CypherTarget &&) noexcept = default;
    CypherTarget &operator=(CypherTarget &&other) noexcept;
    ~CypherTarget();
    void close() noexcept;

  private:
    friend class GameSession;
    explicit CypherTarget(std::shared_ptr<CypherTargetState> state) : _state(std::move(state)) {}
    std::shared_ptr<CypherTargetState> _state;
};
} // namespace HackerElite
