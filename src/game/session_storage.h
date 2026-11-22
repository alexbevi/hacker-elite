// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_record.h"
#include <array>
#include <filesystem>
#include <optional>
#include <memory>
#include <source_location>
#include <system_error>

namespace HackerElite {
enum class SessionStorageCode { Io, NotRegular, Aliased, Checkpoint, Record, Conflict, Stale, GenerationLimit };
const char *sessionStorageCode(SessionStorageCode code);
class SessionStorageError : public std::runtime_error {
public:
    explicit SessionStorageError(SessionStorageCode code, std::error_code system = {},
                                 std::optional<SessionRecordCode> record = {},
                                 std::source_location origin = std::source_location::current());
    SessionStorageCode code() const { return _code; }
    std::error_code system, cleanup;
    std::optional<SessionRecordCode> record;
    std::source_location origin;
    const char *stage = nullptr;
    std::optional<std::uint32_t> expectedGeneration, observedGeneration;
private:
    SessionStorageCode _code;
};
struct SessionStorageSnapshot;
struct QuicksaveInfo {
    std::uint32_t date = 0;
    std::int64_t savedAt = 0;
    std::uintmax_t size = 0;
    std::filesystem::file_time_type modified{};
    bool operator==(const QuicksaveInfo &) const = default;
};
using QuicksaveSlots = std::array<std::optional<QuicksaveInfo>, 5>;
struct StoredSession {
    SessionState state;
    unsigned slot;
    bool recovered;
    // Exact private selected bytes for read-only preparation/publication checks.
    std::vector<std::uint8_t> record;
    bool isQuicksave() const { return _quicksavePath.has_value(); }
private:
    friend class SessionStorage;
    std::shared_ptr<const SessionStorageSnapshot> _snapshot;
    std::optional<std::filesystem::path> _quicksavePath;
};
struct SessionPublication {
    unsigned slot;
    // Publication succeeded even when staging cleanup needs attention.
    std::error_code cleanup;
};
class SessionStorage {
public:
    // Captures an absolute explicit path; operations require an existing,
    // quiescent directory. Does not create the profile root, lock it or read HOME.
    explicit SessionStorage(std::filesystem::path directory);
    // Fresh connected-checkpoint check, then read-only slot selection. Only two
    // absent slots mean no state. Never creates a world or runs Lua.
    std::optional<StoredSession> load(const OnboardingProfile &expected, const ContentSet &content) const;
    // Only the same immutable content selection can reuse cached validation.
    // A newly loaded selection revalidates both slots through decoding.
    // Re-read both slots, decoding only changed bytes. Reject a different
    // selected record; retain normal slot validation and recovery errors.
    bool verifyCurrent(const OnboardingProfile &expected, const ContentSet &content,
                       const StoredSession &baseline) const;
    // Publish to the other slot. Advances only generation, after success.
    // Failure preserves the caller and the last selected record for retry.
    SessionPublication save(SessionState &state, const ContentSet &content) const;
    QuicksaveSlots quicksaves(const OnboardingProfile &profile) const;
    StoredSession loadQuicksave(unsigned slot, const QuicksaveInfo &expected, const OnboardingProfile &profile,
                                const ContentSet &content) const;
    SessionPublication saveQuicksave(unsigned slot, const std::optional<QuicksaveInfo> &expected,
                                    const SessionState &state, const ContentSet &content) const;
    void deleteQuicksave(unsigned slot, const QuicksaveInfo &expected, const OnboardingProfile &profile,
                         const ContentSet &content) const;
private:
    std::filesystem::path _directory;
};
}
