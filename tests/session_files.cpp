// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_files.h"
#include "content/content_set.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>

using namespace HackerElite;
namespace {
constexpr auto testAddress = "128.185.0.4";
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected file initialization rejection");
}
std::optional<FileBank> &files(SessionState &state) {
    return std::ranges::find(state.hosts, testAddress, &SessionHost::address)->files;
}
void run(const std::filesystem::path &root, const IcuData &data, const std::filesystem::path &base) {
    const auto content = ContentSet::load({base}, &data);
    const auto load = [&](const char *name) { return ContentSet::load({base, root / name}, &data); };
    OnboardingProfile profile{{"Agent", "remote-private-key"},
                              {3, true},
                              OnboardingProfile::Stage::GatewayConnected,
                              captureOnboardingIdentity(content)};
    const Image mask{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)};
    auto state = createSession(content, profile, mask, SessionRandom(12345));
    state.generation = 1;
    require(state.remoteFilesInitialized && files(state) && files(state)->memory().size() == 20,
            "Default initialization omitted the remote bank");
    const std::array expected{FileData{"Uplink test data", 1, 6, 0, 0, 1, 0}, FileData{"Random file", 1, 3, 4, 1, 1, 0},
                              FileData{"Sample program", 2, 2, 0, 0, 1, 0}};
    require(files(state)->entries().size() == 3 && !files(state)->formatted(), "Default file count/history differs");
    const std::array starts{0, 6, 9};
    for (std::size_t i = 0; i < expected.size(); ++i)
        require(files(state)->at(i)->data == expected[i] && files(state)->memoryIndex(i) == starts[i],
                "Default metadata or native automatic file order differs");
    auto old = state;
    old.remoteFilesInitialized = false;
    files(old).reset();
    const auto oldBytes = encodeSessionRecord(old, content);
    const auto upgraded = prepareRemoteFiles(load("world"), old);
    require(encodeSessionRecord(upgraded, content) == encodeSessionRecord(state, content),
            "File upgrade reran initialization/delivery, changed RNG or unrelated fields");
    require(encodeSessionRecord(old, content) == oldBytes, "Upgrade mutated its input");

    auto missingHost = old;
    std::erase_if(missingHost.hosts, [](const auto &host) { return host.address == testAddress; });
    std::erase(missingHost.links, testAddress);
    for (auto &mission : missingHost.missions)
        std::erase(mission.links, testAddress);
    auto missingExpected = missingHost;
    missingExpected.remoteFilesInitialized = true;
    require(encodeSessionRecord(prepareRemoteFiles(content, missingHost), content) ==
                encodeSessionRecord(missingExpected, content),
            "File upgrade added a missing host or rejected a valid older custom world");

    auto edited = state;
    files(edited)->erase(files(edited)->at(0)->id);
    edited.remoteFilesInitialized = false;
    auto preserved = prepareRemoteFiles(content, edited);
    edited.remoteFilesInitialized = true;
    require(encodeSessionRecord(preserved, content) == encodeSessionRecord(edited, content),
            "Upgrade overwrote an existing bank or refilled a deleted file");
    files(preserved)->format();
    auto pendingEmpty = preserved;
    pendingEmpty.remoteFilesInitialized = false;
    require(encodeSessionRecord(prepareRemoteFiles(content, pendingEmpty), content) ==
                encodeSessionRecord(preserved, content),
            "A pending upgrade refilled an existing empty bank");
    const auto emptyBytes = encodeSessionRecord(preserved, content);
    auto restored = decodeSessionRecord(emptyBytes, profile, content);
    require(encodeSessionRecord(prepareRemoteFiles(load("error"), restored), content) == emptyBytes,
            "Reload repopulated an initialized empty bank or activated its initializer");

    const auto custom = load("custom");
    auto changed = createSession(custom, profile, mask, SessionRandom(12345));
    require(files(changed)->memory().size() == 12 && files(changed)->at(1)->data.encrypted == 7 &&
                files(changed)->at(1)->data.version == 2.5f,
            "Custom provider did not own remote definitions");
    for (const auto name : {"empty", "none"}) {
        auto selected = createSession(load(name), profile, mask, SessionRandom(12345));
        selected.generation = 1;
        require(selected.remoteFilesInitialized &&
                    (std::string_view(name) == "none" ? !files(selected)
                                                      : files(selected) && files(selected)->memory().empty()),
                "Custom empty/absent choice was ignored");
        const auto bytes = encodeSessionRecord(selected, content);
        const auto value = decodeSessionRecord(bytes, profile, content);
        require(encodeSessionRecord(prepareRemoteFiles(content, value), content) == bytes,
                "Base content refilled a custom empty/absent bank on restore");
    }
    for (const auto name : {"error", "unknown", "gateway", "capacity", "overlap", "rng"}) {
        rejects([&] { prepareRemoteFiles(load(name), old); });
        require(encodeSessionRecord(old, content) == oldBytes, "Provider failure published a partial upgrade");
    }
    auto existing = state;
    existing.remoteFilesInitialized = false;
    rejects([&] { prepareRemoteFiles(load("existing"), existing); });
    existing.remoteFilesInitialized = true;
    require(encodeSessionRecord(existing, content) == encodeSessionRecord(state, content),
            "A file host changed a bank owned before this invocation");
    const auto profileRoot = root / "profiles";
    std::filesystem::create_directory(profileRoot);
    auto checkpoint = profile;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(profileRoot);
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Cannot create remote-bank profile fixture");
    const SessionStorage storage(profileRoot);
    auto pending = old;
    pending.generation = 0;
    storage.save(pending, content);
    const auto failing = load("error");
    GameSession live;
    auto opening = prepareSession(storage, content, profile, {});
    require(opening.state()->remoteFilesInitialized && !storage.load(profile, content)->state.remoteFilesInitialized,
            "Preparation wrote its upgrade or did not prepare file state");
    live.publish(opening, content);
    const auto *active = live.state();
    rejects([&] { prepareSession(storage, failing, profile, {}); });
    require(live.state() == active && live.state()->generation == 1 &&
                !storage.load(profile, content)->state.remoteFilesInitialized,
            "Failed upgrade replaced live owners or wrote a stored candidate");
    live.save(storage, content);
    require(live.state()->generation == 2 && storage.load(profile, content)->state.remoteFilesInitialized,
            "Normal save did not persist the prepared upgrade once");
    files(*live.state())->erase(files(*live.state())->at(0)->id);
    live.save(storage, content);
    auto reopening = prepareSession(storage, failing, profile, {});
    GameSession replay;
    replay.publish(reopening, failing);
    require(replay.state()->generation == 3 && !files(*replay.state())->at(0),
            "Saved deletion was refilled or required the initializer on restart");

    auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { prepareRemoteFiles(content, old, cancelled); });
    require(encodeSessionRecord(old, content) == oldBytes, "Cancelled initialization changed state");
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4) return 2;
        const IcuData data{std::filesystem::path(argv[2])};
        run(std::filesystem::path(argv[1]), data, std::filesystem::path(argv[3]));
        std::cout << "Native/custom remote banks, one-time upgrades, saved empty state and atomic failures pass\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
