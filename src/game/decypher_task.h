// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/cypher_target.h"
#include "game/decypher.h"
#include <optional>

namespace HackerElite {
struct DecypherPosition {
    int x, y;
    bool operator==(const DecypherPosition &) const = default;
};
enum class DecypherPhase { Idle, Work, Finished };
struct DecypherState {
    DecypherPhase phase = DecypherPhase::Idle;
    std::int32_t required = 0, completed = 0;
    bool operator==(const DecypherState &) const = default;
};
class DecypherCells {
  public:
    virtual ~DecypherCells() = default;
    virtual bool current() const noexcept = 0;
    // Called only after the coordinator rechecks current(), without intervening
    // callbacks. Publication must allocate nothing and cannot fail.
    virtual void publish() noexcept = 0;
};
class DecypherGrid : public CypherTargetPresentation {
  public:
    virtual DecypherPosition anchor() const = 0;
    virtual std::unique_ptr<DecypherCells> prepareLocks(unsigned locked) = 0;
};
struct DecypherChange {
    DecypherState before, after;
    std::optional<DecypherPosition> position;
    bool work = false, retired = false;
};
class DecypherPresentationCommit {
  public:
    virtual ~DecypherPresentationCommit() = default;
    virtual bool current() const noexcept = 0;
    virtual void publish() noexcept = 0;
};
class DecypherPresentation {
  public:
    virtual ~DecypherPresentation() = default;
    virtual bool active() const noexcept = 0;
    // Null means the current remote page is not a cypher. Resolve anew on each
    // call; retaining the original endpoint would change native retargeting.
    virtual std::shared_ptr<DecypherGrid> grid() const = 0;
    virtual std::unique_ptr<DecypherPresentationCommit> prepare(const DecypherChange &change) = 0;
};
} // namespace HackerElite
