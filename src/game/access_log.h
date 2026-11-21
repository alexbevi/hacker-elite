// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace HackerElite {
struct AccessLog {
    std::uint32_t date = 0;
    std::string source, owner;
    std::int32_t type = 0, suspicious = 0;
    // A null native data pointer differs from an allocated empty string.
    std::array<std::optional<std::string>, 3> data{};
    void validate() const;
    bool operator==(const AccessLog &) const = default;
};
struct AccessLogPair {
    std::optional<AccessLog> visible, original;
    bool operator==(const AccessLogPair &) const = default;
};
class AccessLogBank {
  public:
    static constexpr std::size_t maxSlots = 4096, maxDataBytes = 32768;
    static AccessLogBank restore(std::vector<AccessLogPair> logs);
    const auto &entries() const { return _logs; }
    // Appends at the array extent and owns an independent original copy.
    void append(AccessLog log);
    // Edits of newly captured metadata keep the independent copies equal.
    void setData(std::size_t slot, std::size_t field, std::string value);
    void setSuspicious(std::size_t slot, std::int32_t value);
    // Drop invisible slots and expired visible/original pairs, preserving survivor order.
    bool compactBefore(std::int64_t cutoff);
    void validate() const;
    bool operator==(const AccessLogBank &) const = default;

  private:
    std::vector<AccessLogPair> _logs;
};
} // namespace HackerElite
