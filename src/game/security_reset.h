// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/record_bank.h"
#include "game/world_security.h"
#include <functional>
#include <optional>
#include <span>

namespace HackerElite {
struct SecurityResetAccount {
    RecordId id;
    std::string name;
};
struct SecurityResetComputer {
    // Read-only disconnect adapters can leave the unmodeled raw name empty.
    // Name queries/comparisons reject that unknown observation.
    std::string address, name, role;
    std::int32_t type;
    bool running, writable;
    std::vector<SecuritySystemState> systems;
    std::vector<SecurityResetAccount> accounts;
};
struct SecurityResetHop {
    std::optional<std::size_t> computer;
    std::int32_t account = -1;
};
struct SecurityPasswordChange {
    std::size_t computer;
    RecordId record;
    std::string password;
    bool operator==(const SecurityPasswordChange &) const = default;
};
struct SecurityEnableChange {
    std::size_t computer, system;
    bool operator==(const SecurityEnableChange &) const = default;
};
struct SecurityResetCandidate {
    std::vector<SecurityPasswordChange> passwords;
    std::vector<SecurityEnableChange> enabled;
    std::vector<std::size_t> lostLogins;
    std::uint32_t randomSeed;
    bool operator==(const SecurityResetCandidate &) const = default;
};
// Callbacks and captured facts are borrowed only for one synchronous query.
// Runtime callers must supply a source whose backing resources are still owned.
using SecurityResetSource = std::function<std::vector<std::uint8_t>(std::string_view)>;
class SecurityResetRule {
  public:
    explicit SecurityResetRule(const ContentSet &content, ScriptCancellation cancellation = {});
    SecurityResetRule(const SecurityResetRule &) = delete;
    SecurityResetRule &operator=(const SecurityResetRule &) = delete;
    SecurityResetCandidate sweep(std::span<const SecurityResetComputer> computers, std::uint32_t seed,
                                 const SecurityResetSource &source = {});
    SecurityResetCandidate disconnect(std::span<const SecurityResetComputer> computers,
        std::span<const SecurityResetHop> route, std::int32_t cursor, std::uint32_t seed,
        const SecurityResetSource &source = {});
    std::uint32_t nextDeadline(std::uint32_t date, bool initial = false);
    bool checkActive();

  private:
    SecurityResetCandidate prepare(bool disconnect, std::span<const SecurityResetComputer> computers,
        std::span<const SecurityResetHop> route, std::int32_t cursor, std::uint32_t seed,
        const SecurityResetSource &source);
    const ContentSet *_content;
    std::string _provider;
    ScriptCancellation _cancellation;
    bool _failed = false;
};
} // namespace HackerElite
