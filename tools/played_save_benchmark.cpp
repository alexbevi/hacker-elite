// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/sha256.h"
#include "game/company_world.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "i18n/icu_data.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <unistd.h>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

class PrivateProfile {
public:
    PrivateProfile() {
        auto name = (fs::temp_directory_path() / "he-played-save.XXXXXX").string();
        if (!mkdtemp(name.data())) throw std::runtime_error("Cannot create private profile directory");
        _directory = std::move(name);
    }

    PrivateProfile(const PrivateProfile &) = delete;
    PrivateProfile &operator=(const PrivateProfile &) = delete;

    ~PrivateProfile() {
        std::error_code error;
        fs::remove_all(_directory, error);
    }

    const fs::path &directory() const { return _directory; }

private:
    fs::path _directory;
};

void copyProfileFile(const fs::path &source, const fs::path &directory, bool required) {
    const auto status = fs::symlink_status(source);
    if (!required && status.type() == fs::file_type::not_found) return;
    if (!fs::is_regular_file(status)) throw std::runtime_error("Expected a regular profile file");
    fs::copy_file(source, directory / source.filename());
}

struct Timing {
    const char *name;
    std::vector<double> milliseconds;

    template<class Operation>
    auto measure(bool record, Operation operation) {
        const auto start = Clock::now();
        auto result = operation();
        const auto elapsed = Clock::now() - start;
        if (record) milliseconds.push_back(std::chrono::duration<double, std::milli>(elapsed).count());
        return result;
    }

    void print() {
        std::sort(milliseconds.begin(), milliseconds.end());
        const auto n = milliseconds.size();
        const double median = (milliseconds[(n - 1) / 2] + milliseconds[n / 2]) / 2;
        std::cout << name << " n=" << n << " median_ms=" << median
                  << " p95_ms=" << milliseconds[(95 * n + 99) / 100 - 1] << '\n';
    }
};

std::string digest(const std::vector<std::uint8_t> &bytes) {
    return ContentDetail::sha256({reinterpret_cast<const char *>(bytes.data()), bytes.size()});
}

void run(const fs::path &slot, ResourceVariant variant, const fs::path &retail,
         const fs::path &icu, const fs::path &pack, bool redial, const char *&stage) {
    stage = "copy profile";
    if (slot.extension() != ".state0" && slot.extension() != ".state1")
        throw std::runtime_error("Invalid save slot");
    PrivateProfile isolated;
    copyProfileFile(slot, isolated.directory(), true);
    auto sibling = slot;
    copyProfileFile(sibling.replace_extension(".usr"), isolated.directory(), true);
    copyProfileFile(sibling.replace_extension(".tmp"), isolated.directory(), false);

    stage = "initialize content and profile";
    const IcuData icuData(icu);
    const auto content = ContentSet::load({pack}, &icuData);
    Resources resources;
    resources.load(retail, variant);
    const auto reader = resources.reader();
    const SessionStorage storage(isolated.directory());
    OnboardingProfile profile;
    if (!OnboardingProfiles(isolated.directory()).load(slot.stem().string(), profile).succeeded())
        throw std::runtime_error("Cannot load profile checkpoint");
    const CompanyWorldSource source{
        [&] { return loadSessionMask(content, reader, profile.gateway.defcon); },
        [&](std::string_view key) { return reader.read(key); }
    };

    Timing restore{"restore", {}}, publish{"publish", {}}, encode{"encode", {}}, decode{"decode", {}},
        duePrepare{"due-prepare", {}}, dueCommit{"due-commit", {}};
    std::string beforeDigest, afterDigest;
    for (int iteration = 0; iteration < 21; ++iteration) {
        const bool record = iteration != 0;
        stage = "restore and publish";
        GameSession game;
        auto opening = restore.measure(record, [&] {
            return prepareSession(storage, content, profile, {}, {}, &source, reader);
        });
        if (publish.measure(record, [&] { return game.publishLogin(opening, content); }).origin != SessionOrigin::Restored)
            throw std::runtime_error("Expected a restored session");
        auto &state = *game.state();

        stage = "redial";
        if (redial && !state.connected) {
            auto connection = game.prepareConnection({state.route.at(0), state.account.bank}, true, content);
            game.commitConnection(connection);
            if (!state.connected) throw std::runtime_error("Cannot redial");
        }

        stage = "encode and decode";
        auto bytes = encode.measure(record, [&] { return encodeSessionRecord(state, content); });
        auto decoded = decode.measure(record, [&] { return decodeSessionRecord(bytes, state.profile, content); });
        if (!decoded.sameWorld(state)) throw std::runtime_error("Round trip changed the world");

        stage = "prepare due event";
        if (!state.worldSchedule || state.worldSchedule->events.empty())
            throw std::runtime_error("Expected a scheduled event");
        const auto event = state.worldSchedule->events.front();
        if (event.date == std::numeric_limits<std::uint32_t>::max())
            throw std::runtime_error("Cannot advance past event date");
        state.date = std::max(state.date, event.date + 1);
        state.worldNextUpdate = state.date - 1;
        if (iteration == 1) {
            beforeDigest = digest(encodeSessionRecord(state, content));
            std::cout << "redial=" << redial << " due-kinds";
            for (const auto &queued : state.worldSchedule->events) {
                if (queued.date >= state.date) break;
                std::cout << ' ' << worldEventKindName(queued.kind);
            }
            std::cout << '\n';
        }
        auto due = duePrepare.measure(record, [&] { return game.prepareLiveWorldUpdate(101); });
        if (!due.dispatchesWorld()) throw std::runtime_error("Expected due dispatch");

        stage = "commit due event";
        dueCommit.measure(record, [&] { game.commitSecurity(due); return 0; });
        if (!state.worldSchedule || std::ranges::any_of(state.worldSchedule->events, [&](const auto &queued) {
                return queued.sequence == event.sequence;
            }))
            throw std::runtime_error("Queue did not advance");

        if (iteration == 1) afterDigest = digest(encodeSessionRecord(state, content));
    }
    for (auto *timing : {&restore, &publish, &encode, &decode, &duePrepare, &dueCommit}) timing->print();
    std::cout << "before-due-sha256 " << beforeDigest << "\nafter-due-sha256 " << afterDigest << '\n';
}
}

int main(int argc, char **argv) {
    const std::string_view variant = argc > 2 ? argv[2] : "";
    if ((argc != 6 && argc != 7) || (variant != "macos" && variant != "windows-linux") ||
        (argc == 7 && std::string_view(argv[6]) != "--redial")) {
        std::cerr << "Usage: hacker-elite-played-save-benchmark SLOT macos|windows-linux "
                     "RESOURCE_DIRECTORY ICU_DATA_FILE PACK_DIRECTORY [--redial]\n";
        return 2;
    }
    const char *stage = "initialize";
    try {
        run(argv[1], variant == "macos" ? ResourceVariant::MacOS : ResourceVariant::WindowsLinux,
            argv[3], argv[4], argv[5], argc == 7, stage);
    } catch (const std::exception &) {
        std::cerr << "Played-save benchmark failed during " << stage << '\n';
        return 1;
    }
}
