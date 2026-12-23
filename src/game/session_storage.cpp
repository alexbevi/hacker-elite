// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_storage.h"
#include "debug/log.h"
#include "content/content_set.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <fstream>
#include <initializer_list>
#include <random>

namespace HackerElite {
namespace {
namespace fs = std::filesystem;
constexpr std::array<std::uint8_t,8> magic{'H','E','S','E','S','S','0','1'};
constexpr std::array<std::uint8_t,8> quickMagic{'H','E','Q','S','A','V','0','1'};
constexpr std::size_t quickHeaderSize = 20;
constexpr std::uint64_t maxSavedAt = 253402300799;
[[noreturn]] void fail(SessionStorageCode code, std::error_code system = {},
                       std::source_location origin = std::source_location::current()) {
    throw SessionStorageError(code, system, {}, origin);
}
std::error_code ioError() {
    return errno ? std::error_code(errno, std::generic_category()) : std::make_error_code(std::errc::io_error);
}
fs::path filename(std::string_view name, unsigned slot) {
    const auto value = std::string(name) + ".state" + std::to_string(slot);
    return fs::path(std::u8string(value.begin(), value.end()));
}
std::string fold(std::string value) {
    for (auto &c : value) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return value;
}
void checkCheckpoint(const fs::path &root, const OnboardingProfile &expected, const ContentSet &content) {
    if (!validStandaloneOnboarding(expected) || expected.stage != OnboardingProfile::Stage::GatewayConnected)
        fail(SessionStorageCode::Checkpoint);
    OnboardingProfile current;
    const auto read = OnboardingProfiles(root).load(expected.registration.name, current);
    if (!read.succeeded()) fail(SessionStorageCode::Checkpoint, read.system);
    if (!current.identity || current.registration != expected.registration ||
        current.gateway != expected.gateway || current.stage != expected.stage)
        fail(SessionStorageCode::Checkpoint);
    if (!supportedStateSchemas(*current.identity) || !supportedStateSchemas(*expected.identity) ||
        !supportedStateSchemas(captureOnboardingIdentity(content)))
        throw SessionStorageError(SessionStorageCode::Record, {}, SessionRecordCode::UnsupportedState);
}
struct Slot {
    bool present = false;
    std::uintmax_t size = 0;
    fs::file_time_type modified{};
    std::vector<std::uint8_t> bytes;
    std::optional<SessionState> state;
    std::optional<std::uint32_t> generation;
    bool decoded = false;
    std::optional<SessionRecordCode> damage;
    bool sameFile(const Slot &other) const {
        return present == other.present && size == other.size && modified == other.modified && bytes == other.bytes;
    }
};
Slot readSlot(const fs::path &path, const OnboardingProfile &profile, const ContentSet &content, const Slot *cached = nullptr) {
    std::error_code error;
    const auto info = fs::symlink_status(path, error);
    if (info.type() == fs::file_type::not_found) return {};
    if (error) fail(SessionStorageCode::Io, error);
    if (!fs::is_regular_file(info)) fail(SessionStorageCode::NotRegular);
    const auto links = fs::hard_link_count(path, error);
    if (error) fail(SessionStorageCode::Io, error);
    if (links != 1) fail(SessionStorageCode::Aliased);
    Slot result; result.present = true;
    result.size = fs::file_size(path, error);
    if (error) fail(SessionStorageCode::Io, error);
    result.modified = fs::last_write_time(path, error);
    if (error) fail(SessionStorageCode::Io, error);
    // Oversized recognized records can recover from their peer without allocating
    // or reading their unbounded payload. Snapshot size/time plus the header.
    result.bytes.resize(static_cast<std::size_t>(result.size > maxSessionRecordBytes ? std::min<std::uintmax_t>(8, result.size) : result.size));
    errno = 0; std::ifstream input(path, std::ios::binary);
    if (!input) fail(SessionStorageCode::Io, ioError());
    errno = 0; input.read(reinterpret_cast<char *>(result.bytes.data()), static_cast<std::streamsize>(result.bytes.size()));
    if (input.gcount() != static_cast<std::streamsize>(result.bytes.size()) || input.bad()) fail(SessionStorageCode::Io, ioError());
    if (result.size <= maxSessionRecordBytes) {
        errno = 0; char extra; input.read(&extra, 1);
        if (input.gcount() || !input.eof() || input.bad()) fail(SessionStorageCode::Io, ioError());
        input.clear();
    }
    errno = 0; input.close();
    if (input.fail()) fail(SessionStorageCode::Io, ioError());
    if (cached && result.present == cached->present && result.size == cached->size && result.bytes == cached->bytes) {
        result.generation = cached->generation;
        result.damage = cached->damage;
        return result;
    }
    const bool recognized = result.bytes.size() >= magic.size() && std::equal(magic.begin(), magic.end(), result.bytes.begin());
    if (recognized && (result.size > maxSessionRecordBytes || result.size < 14)) {
        result.damage = result.size > maxSessionRecordBytes ? SessionRecordCode::SizeLimit : SessionRecordCode::InvalidFields;
        return result;
    }
    result.decoded = true;
    try {
        result.state = decodeSessionRecord(result.bytes, profile, content);
        result.generation = result.state->generation;
    }
    catch (const SessionRecordError &failure) {
        if (recognized && failure.code() == SessionRecordCode::Checksum) result.damage = failure.code();
        else throw;
    }
    return result;
}
struct Snapshot {
    std::array<Slot,2> slots;
    std::optional<unsigned> selected;
    void discardStates() {
        for (auto &slot : slots) slot.state.reset();
    }
    bool recovered() const { return slots[0].damage.has_value() || slots[1].damage.has_value(); }
    bool sameFiles(const Snapshot &other) const { return slots[0].sameFile(other.slots[0]) && slots[1].sameFile(other.slots[1]); }
};
Snapshot readSlots(const fs::path &root, const OnboardingProfile &profile, const ContentSet &content, const Snapshot *cached = nullptr) {
    const auto name = profile.registration.name;
    // Reject case aliases consistently even on a case-sensitive host. The profile
    // supplies canonical spelling; do not hide an opaque extra slot by OS lookup.
    for (const auto &entry : fs::directory_iterator(root)) {
        const auto value = entry.path().filename().u8string();
        const std::string actual(value.begin(), value.end());
        for (unsigned i = 0; i < 2; ++i) {
            const auto desired = name + ".state" + std::to_string(i);
            if (fold(actual) == fold(desired) && actual != desired) fail(SessionStorageCode::Aliased);
        }
    }
    Snapshot result;
    for (unsigned i = 0; i < 2; ++i) {
        result.slots[i] = readSlot(root / filename(name, i), profile, content, cached ? &cached->slots[i] : nullptr);
        if (result.slots[i].generation) {
            if (result.selected && *result.slots[i].generation == *result.slots[*result.selected].generation)
                fail(SessionStorageCode::Conflict);
            if (!result.selected || *result.slots[i].generation > *result.slots[*result.selected].generation) result.selected = i;
        }
    }
    if (!result.selected && result.recovered()) {
        const auto code = result.slots[0].damage ? *result.slots[0].damage : *result.slots[1].damage;
        throw SessionStorageError(SessionStorageCode::Record, {}, code);
    }
    return result;
}
struct Staging {
    fs::path directory;
    Staging() = default;
    Staging(const Staging &) = delete;
    Staging &operator=(const Staging &) = delete;
    std::error_code clear() {
        std::error_code error;
        if (!directory.empty()) fs::remove_all(directory, error);
        if (!error) directory.clear();
        return error;
    }
    ~Staging() { clear(); }
    fs::path write(const fs::path &root, std::initializer_list<std::span<const std::uint8_t>> parts) {
        std::error_code error;
        std::random_device entropy;
        static std::atomic_uint sequence{0};
        for (unsigned attempt = 0; attempt < 32 && directory.empty(); ++attempt) {
            const auto candidate = root / (".he-session-" + std::to_string(entropy()) + "-" + std::to_string(sequence.fetch_add(1)));
            if (fs::create_directory(candidate, error)) directory = candidate;
            else if (error) fail(SessionStorageCode::Io, error);
        }
        if (directory.empty()) fail(SessionStorageCode::Io, std::make_error_code(std::errc::file_exists));
        fs::permissions(directory, fs::perms::owner_all, fs::perm_options::replace, error);
        if (error) fail(SessionStorageCode::Io, error);
        const auto path = directory / "record";
        errno = 0; std::ofstream output(path, std::ios::binary);
        if (!output) fail(SessionStorageCode::Io, ioError());
        errno = 0;
        for (const auto part : parts)
            output.write(reinterpret_cast<const char *>(part.data()), static_cast<std::streamsize>(part.size()));
        output.flush();
        const bool written = !output.fail(); const auto writeError = written ? std::error_code{} : ioError();
        errno = 0; output.close();
        if (!written || output.fail()) fail(SessionStorageCode::Io, written ? ioError() : writeError);
        fs::permissions(path, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::replace, error);
        if (error) fail(SessionStorageCode::Io, error);
        return path;
    }
};

fs::path quickDirectory(const fs::path &root, const OnboardingProfile &profile, bool create = false) {
    if (!validStandaloneOnboarding(profile) || profile.stage != OnboardingProfile::Stage::GatewayConnected)
        fail(SessionStorageCode::Checkpoint);
    const auto &name = profile.registration.name;
    const auto profileName = name + ".usr";
    const fs::path checkpoint = root / fs::path(std::u8string(profileName.begin(), profileName.end()));
    std::error_code error;
    const auto stamp = fs::last_write_time(checkpoint, error);
    if (error) fail(SessionStorageCode::Checkpoint, error);
    // The immutable registration file separates a retired agent from a new one with the same name.
    const auto ticks = std::chrono::duration_cast<std::chrono::nanoseconds>(stamp.time_since_epoch()).count();
    const auto folder = name + "." + std::to_string(ticks);
    const auto saves = root / "saves";
    const auto agent = saves / fs::path(std::u8string(folder.begin(), folder.end()));
    for (const auto &path : {saves, agent}) {
        auto status = fs::symlink_status(path, error);
        if (status.type() == fs::file_type::not_found) {
            if (!create) return {};
            if (fs::create_directory(path, error))
                fs::permissions(path, fs::perms::owner_all, fs::perm_options::replace, error);
            if (error) fail(SessionStorageCode::Io, error);
            status = fs::symlink_status(path, error);
        }
        if (error) fail(SessionStorageCode::Io, error);
        if (!fs::is_directory(status)) fail(SessionStorageCode::NotRegular);
    }
    return agent;
}
fs::path quickPath(const fs::path &directory, unsigned slot) {
    if (slot >= QuicksaveSlots{}.size()) throw std::out_of_range("Invalid quicksave slot");
    return directory / (std::to_string(slot + 1) + ".quick");
}

std::uint64_t quickNumber(std::span<const std::uint8_t> bytes) {
    std::uint64_t number = 0;
    for (auto it = bytes.rbegin(); it != bytes.rend(); ++it) number = (number << 8) | *it;
    return number;
}
void appendQuickNumber(std::vector<std::uint8_t> &bytes, std::uint64_t number, unsigned width) {
    for (unsigned i = 0; i < width; ++i) {
        bytes.push_back(static_cast<std::uint8_t>(number));
        number >>= 8;
    }
}

std::optional<QuicksaveInfo> readQuickFile(const fs::path &path, std::vector<std::uint8_t> *full = nullptr) {
    std::error_code error;
    const auto status = fs::symlink_status(path, error);
    if (status.type() == fs::file_type::not_found) return {};
    if (error) fail(SessionStorageCode::Io, error);
    if (!fs::is_regular_file(status)) fail(SessionStorageCode::NotRegular);
    const auto links = fs::hard_link_count(path, error);
    if (error) fail(SessionStorageCode::Io, error);
    if (links != 1) fail(SessionStorageCode::Aliased);
    QuicksaveInfo info;
    info.size = fs::file_size(path, error);
    if (error) fail(SessionStorageCode::Io, error);
    info.modified = fs::last_write_time(path, error);
    if (error) fail(SessionStorageCode::Io, error);
    if (info.size <= quickHeaderSize || info.size > quickHeaderSize + maxSessionRecordBytes)
        return info;
    std::array<std::uint8_t, quickHeaderSize> header{};
    errno = 0;
    std::ifstream input(path, std::ios::binary);
    if (!input) fail(SessionStorageCode::Io, ioError());
    input.read(reinterpret_cast<char *>(header.data()), header.size());
    if (!input) fail(SessionStorageCode::Io, ioError());
    const auto headerBytes = std::span(header);
    const auto savedAt = quickNumber(headerBytes.subspan<12, 8>());
    if (std::ranges::equal(quickMagic, headerBytes.first<8>()) && savedAt > 0 && savedAt <= maxSavedAt) {
        info.date = static_cast<std::uint32_t>(quickNumber(headerBytes.subspan<8, 4>()));
        info.savedAt = static_cast<std::int64_t>(savedAt);
    }
    if (full && info.date) {
        full->assign(header.begin(), header.end());
        full->resize(static_cast<std::size_t>(info.size));
        input.read(reinterpret_cast<char *>(full->data() + quickHeaderSize),
                   static_cast<std::streamsize>(full->size() - quickHeaderSize));
        if (!input) fail(SessionStorageCode::Io, ioError());
        if (input.peek() != std::char_traits<char>::eof() || input.bad()) fail(SessionStorageCode::Stale);
    }
    return info;
}
}
struct SessionStorageSnapshot {
    std::filesystem::path root;
    OnboardingProfile profile;
    std::string fingerprint;
    std::shared_ptr<const void> selection;
    Snapshot files;
};
const char *sessionStorageCode(SessionStorageCode code) {
    switch (code) {
        case SessionStorageCode::Io: return "io";
        case SessionStorageCode::NotRegular: return "not-regular";
        case SessionStorageCode::Aliased: return "aliased";
        case SessionStorageCode::Checkpoint: return "checkpoint";
        case SessionStorageCode::Record: return "record";
        case SessionStorageCode::Conflict: return "conflicting-generations";
        case SessionStorageCode::Stale: return "stale-generation";
        case SessionStorageCode::GenerationLimit: return "generation-limit";
    }
    return "io";
}
SessionStorageError::SessionStorageError(SessionStorageCode code, std::error_code error,
                                         std::optional<SessionRecordCode> recordCode, std::source_location origin)
    : std::runtime_error(sessionStorageCode(code)), system(error), record(recordCode), origin(origin), _code(code) {}
SessionStorage::SessionStorage(fs::path directory) : _directory(fs::absolute(std::move(directory))) {}
std::optional<StoredSession> SessionStorage::load(const OnboardingProfile &expected, const ContentSet &content) const {
    HE_DEBUG(2, Debug::Component::SaveLoad, "Session load started");
    const char *stage = "resolve save directory";
    try {
        const auto root = fs::canonical(_directory);
        stage = "validate profile checkpoint";
        checkCheckpoint(root, expected, content);
        stage = "read save slots";
        auto snapshot = readSlots(root, expected, content);
        if (!snapshot.selected) {
            HE_DEBUG(2, Debug::Component::SaveLoad, "Session load found no record");
            return {};
        }
        auto &slot = snapshot.slots[*snapshot.selected];
        HE_DEBUG(1, Debug::Component::SaveLoad, "Session loaded slot=%u generation=%u recovered=%u",
                 *snapshot.selected, slot.state->generation, static_cast<unsigned>(snapshot.recovered()));
        StoredSession result;
        result.state = std::move(*slot.state);
        result.slot = *snapshot.selected;
        result.recovered = snapshot.recovered();
        result.record = slot.bytes;
        snapshot.discardStates();
        result._snapshot = std::make_shared<SessionStorageSnapshot>(root, expected, content.sha256(), content.selectionIdentity(), std::move(snapshot));
        return result;
    } catch (SessionStorageError &error) { error.stage = stage; throw; }
    catch (const SessionRecordError &error) {
        SessionStorageError failure(SessionStorageCode::Record, {}, error.code());
        failure.stage = stage;
        throw failure;
    }
    catch (const fs::filesystem_error &error) {
        SessionStorageError failure(SessionStorageCode::Io, error.code());
        failure.stage = stage;
        throw failure;
    }
}
bool SessionStorage::verifyCurrent(const OnboardingProfile &expected, const ContentSet &content,
                                   const StoredSession &baseline) const {
    const char *stage = "resolve save directory";
    try {
        const auto root = fs::canonical(_directory);
        stage = "validate profile checkpoint";
        checkCheckpoint(root, expected, content);
        if (baseline._quicksavePath) {
            stage = "verify quicksave";
            const auto directory = quickDirectory(root, expected);
            if (directory.empty() || quickPath(directory, baseline.slot) != *baseline._quicksavePath)
                fail(SessionStorageCode::Stale);
            std::vector<std::uint8_t> current;
            if (!readQuickFile(*baseline._quicksavePath, &current) || current != baseline.record)
                fail(SessionStorageCode::Stale);
            return false;
        }
        stage = "verify selected save slot";
        const auto &saved = baseline._snapshot;
        if (!saved || saved->root != root || saved->profile.registration != expected.registration ||
            saved->profile.gateway != expected.gateway || saved->profile.stage != expected.stage ||
            saved->fingerprint != content.sha256())
            fail(SessionStorageCode::Stale);
        const auto current = readSlots(root, expected, content, saved->selection == content.selectionIdentity() ? &saved->files : nullptr);
        if (!current.selected || current.slots[*current.selected].bytes != baseline.record)
            fail(SessionStorageCode::Stale);
        HE_DEBUG(2, Debug::Component::SaveLoad, "Session snapshot verified decoded-slots=%zu recovered=%u",
                 static_cast<std::size_t>(std::ranges::count_if(current.slots, &Slot::decoded)),
                 static_cast<unsigned>(current.recovered()));
        return current.recovered();
    } catch (SessionStorageError &error) { error.stage = stage; throw; }
    catch (const SessionRecordError &error) {
        SessionStorageError failure(SessionStorageCode::Record, {}, error.code());
        failure.stage = stage;
        throw failure;
    }
    catch (const fs::filesystem_error &error) {
        SessionStorageError failure(SessionStorageCode::Io, error.code());
        failure.stage = stage;
        throw failure;
    }
}
SessionPublication SessionStorage::save(SessionState &state, const ContentSet &content) const {
    Staging staging;
    HE_DEBUG(2, Debug::Component::SaveLoad, "Session save started generation=%u", state.generation);
    const char *stage = "resolve save directory";
    const auto finishFailure = [&](SessionStorageError &error) {
        error.stage = stage;
        error.cleanup = staging.clear();
    };
    try {
        const auto root = fs::canonical(_directory);
        stage = "validate profile checkpoint";
        checkCheckpoint(root, state.profile, content);
        stage = "read save slots";
        auto previous = readSlots(root, state.profile, content);
        stage = "check save generation";
        const auto generation = previous.selected ? previous.slots[*previous.selected].state->generation : 0;
        if (state.generation != generation) {
            SessionStorageError failure(SessionStorageCode::Stale);
            failure.expectedGeneration = state.generation;
            failure.observedGeneration = generation;
            throw failure;
        }
        if (generation == UINT32_MAX) fail(SessionStorageCode::GenerationLimit);
        previous.discardStates();

        stage = "encode session record";
        auto saved = state; ++saved.generation;
        const auto bytes = encodeSessionRecord(saved, content);
        stage = "write staging record";
        const auto temporary = staging.write(root, {bytes});
        HE_DEBUG(2, Debug::Component::SaveLoad, "Session record staged bytes=%zu", bytes.size());
        stage = "recheck profile and save slots";
        checkCheckpoint(root, state.profile, content);
        if (!previous.sameFiles(readSlots(root, state.profile, content, &previous))) fail(SessionStorageCode::Stale);
        const unsigned slot = previous.selected ? 1 - *previous.selected : 0;
        std::error_code error;
        // The selected slot is never replaced. Rechecking above detects stale
        // files, but is not a lock or an atomic compare-and-swap with other writers.
        stage = "publish save slot";
        fs::rename(temporary, root / filename(state.profile.registration.name, slot), error);
        if (error) fail(SessionStorageCode::Io, error);
        const auto cleanup = staging.clear();
        state.generation = saved.generation;
        HE_DEBUG(1, Debug::Component::SaveLoad, "Session saved slot=%u generation=%u cleanup-error=%d",
                 slot, state.generation, cleanup.value());
        return {slot, cleanup};
    } catch (SessionStorageError &error) { finishFailure(error); throw; }
    catch (const SessionRecordError &error) {
        SessionStorageError failure(SessionStorageCode::Record, {}, error.code()); finishFailure(failure); throw failure;
    } catch (const fs::filesystem_error &error) {
        SessionStorageError failure(SessionStorageCode::Io, error.code()); finishFailure(failure); throw failure;
    } catch (const std::runtime_error &) {
        SessionStorageError failure(SessionStorageCode::Io); finishFailure(failure); throw failure;
    }
}

QuicksaveSlots SessionStorage::quicksaves(const OnboardingProfile &profile) const {
    QuicksaveSlots slots{};
    const auto directory = quickDirectory(fs::canonical(_directory), profile);
    if (directory.empty()) return slots;
    for (unsigned i = 0; i < slots.size(); ++i) {
        try {
            slots[i] = readQuickFile(quickPath(directory, i));
        } catch (const SessionStorageError &) {
            slots[i].emplace();
        }
    }
    return slots;
}

StoredSession SessionStorage::loadQuicksave(unsigned slot, const QuicksaveInfo &expected,
                                           const OnboardingProfile &profile, const ContentSet &content) const {
    const auto root = fs::canonical(_directory);
    checkCheckpoint(root, profile, content);
    const auto directory = quickDirectory(root, profile);
    if (directory.empty()) fail(SessionStorageCode::Stale);
    auto path = quickPath(directory, slot);
    StoredSession result;
    if (readQuickFile(path, &result.record) != expected) fail(SessionStorageCode::Stale);
    if (result.record.empty()) fail(SessionStorageCode::Record);
    try {
        result.state = decodeSessionRecord(std::span(result.record).subspan(quickHeaderSize), profile, content);
    } catch (const SessionRecordError &error) {
        throw SessionStorageError(SessionStorageCode::Record, {}, error.code());
    }
    if (result.state.date != expected.date || !result.state.bootComplete || result.state.obituary)
        fail(SessionStorageCode::Record);
    result.slot = slot;
    result.recovered = false;
    result._quicksavePath = std::move(path);
    return result;
}

SessionPublication SessionStorage::saveQuicksave(unsigned slot, const std::optional<QuicksaveInfo> &expected,
                                                const SessionState &state, const ContentSet &content) const {
    if (!state.bootComplete || state.obituary) fail(SessionStorageCode::Record);
    const auto root = fs::canonical(_directory);
    checkCheckpoint(root, state.profile, content);
    const auto directory = quickDirectory(root, state.profile, true);
    const auto destination = quickPath(directory, slot);
    if (readQuickFile(destination) != expected) fail(SessionStorageCode::Stale);
    std::vector<std::uint8_t> header(quickMagic.begin(), quickMagic.end());
    const auto savedAt = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()).time_since_epoch().count();
    if (savedAt <= 0 || static_cast<std::uint64_t>(savedAt) > maxSavedAt) fail(SessionStorageCode::Record);
    appendQuickNumber(header, state.date, 4);
    appendQuickNumber(header, static_cast<std::uint64_t>(savedAt), 8);
    const auto record = encodeSessionRecord(state, content);
    Staging staging;
    const auto temporary = staging.write(directory, {header, record});
    checkCheckpoint(root, state.profile, content);
    if (quickDirectory(root, state.profile) != directory || readQuickFile(destination) != expected)
        fail(SessionStorageCode::Stale);
    std::error_code error;
    fs::rename(temporary, destination, error);
    if (error) fail(SessionStorageCode::Io, error);
    const auto cleanup = staging.clear();
    HE_DEBUG(1, Debug::Component::SaveLoad, "Quicksave published slot=%u game-date=%u cleanup-error=%d",
             slot + 1, state.date, cleanup.value());
    return {slot, cleanup};
}

void SessionStorage::deleteQuicksave(unsigned slot, const QuicksaveInfo &expected, const OnboardingProfile &profile,
                                    const ContentSet &content) const {
    const auto root = fs::canonical(_directory);
    checkCheckpoint(root, profile, content);
    const auto directory = quickDirectory(root, profile);
    if (directory.empty()) fail(SessionStorageCode::Stale);
    const auto path = quickPath(directory, slot);
    if (readQuickFile(path) != expected) fail(SessionStorageCode::Stale);
    std::error_code error;
    const bool removed = fs::remove(path, error);
    if (error) fail(SessionStorageCode::Io, error);
    if (!removed) fail(SessionStorageCode::Stale);
    HE_DEBUG(1, Debug::Component::SaveLoad, "Quicksave deleted slot=%u game-date=%u", slot + 1, expected.date);
}
}
