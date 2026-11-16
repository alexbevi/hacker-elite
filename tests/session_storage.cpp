// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_storage.h"
#include "game/session_creation.h"
#include "content/content_set.h"
#include "financial_world_fixture.h"
#include <fstream>
#include <iostream>
#if defined(__unix__) || defined(__APPLE__)
#include <csignal>
#include <sys/resource.h>
#endif

using namespace HackerElite;
namespace {
namespace fs = std::filesystem;
void require(bool value, const char *message) { if (!value) throw std::runtime_error(message); }
template<class F> void rejects(F operation, SessionStorageCode expected) {
    try { operation(); }
    catch (const SessionStorageError &error) {
        require(error.code() == expected && !error.cleanup, "Wrong storage failure/cleanup result"); return;
    }
    throw std::runtime_error("Expected session storage rejection");
}
std::vector<char> bytes(const fs::path &path) {
    std::ifstream input(path, std::ios::binary);
    require(bool(input), "Cannot read test slot");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}
#if defined(__unix__) || defined(__APPLE__)
struct FileLimit {
    struct rlimit previous{};
    using Handler = void (*)(int);
    Handler handler;
    FileLimit() {
        require(getrlimit(RLIMIT_FSIZE, &previous) == 0, "Cannot read file-size limit");
        handler = std::signal(SIGXFSZ, SIG_IGN);
        require(handler != SIG_ERR, "Cannot suppress file-size signal");
        auto limited = previous; limited.rlim_cur = 1024;
        if (setrlimit(RLIMIT_FSIZE, &limited) != 0) {
            std::signal(SIGXFSZ, handler); throw std::runtime_error("Cannot set file-size limit");
        }
    }
    FileLimit(const FileLimit &) = delete;
    FileLimit &operator=(const FileLimit &) = delete;
    ~FileLimit() { setrlimit(RLIMIT_FSIZE, &previous); std::signal(SIGXFSZ, handler); }
};
#endif
void run(const ContentSet &content, const fs::path &root) {
    OnboardingProfile profile;
    require(OnboardingProfiles(root).load("Agent", profile).succeeded(), "Cannot load connected fixture");
    const SessionStorage storage(root);
    require(!storage.load(profile, content), "Absent slots created a session");
    auto state = createSession(content, profile, Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    state.socialSecurity.emplace();
    state.initializedWorld.emplace();
    Test::addFinancialWorld(state);
    const auto financial = state.financial;
    const auto random = state.randomSeed, date = state.date;
#if defined(__unix__) || defined(__APPLE__)
    {
        FileLimit limit;
        rejects([&] { storage.save(state, content); }, SessionStorageCode::Io);
    }
    require(state.generation == 0 && state.randomSeed == random && state.date == date &&
        state.socialSecurity && !state.socialSecurity->host && state.initializedWorld &&
        state.initializedWorld->roles.at(InitializedComputerRole::PlayerBank) == state.account.bank
        && state.financial == financial && !storage.load(profile, content), "Failed first save changed or published the candidate");
#endif
    auto first = storage.save(state, content);
    require(state.generation == 1 && first.slot == 0 && !first.cleanup, "Initial generation was not published");
    const auto firstBytes = bytes(root / "Agent.state0");
    auto stale = state;
    state.account.balance = 4567; state.bootComplete = true; state.draft.body = "Pending Unicode draft 👩🏽‍💻";
    state.financial->people[0].creditRating = -13;
    auto second = storage.save(state, content);
    require(state.generation == 2 && second.slot == 1 && bytes(root / "Agent.state0") == firstBytes, "Save changed the selected slot");
    const auto secondBytes = bytes(root / "Agent.state1");
    rejects([&] { storage.save(stale, content); }, SessionStorageCode::Stale);
    require(stale.generation == 1 && bytes(root / "Agent.state1") == secondBytes, "Stale save changed caller/disk state");
    auto restored = storage.load(profile, content);
    require(restored && restored->slot == 1 && !restored->recovered && restored->state.account.balance == 4567
        && restored->state.bootComplete && restored->state.draft.body == state.draft.body &&
        restored->state.socialSecurity == state.socialSecurity && restored->state.initializedWorld == state.initializedWorld &&
        restored->state.financial == state.financial &&
        restored->state.financialAccount({state.account.bank, std::int32_t(state.account.number)})->balance == 4567,
        "Restart lost saved changes");
    state.draft.body += " retained across failure";
#if defined(__unix__) || defined(__APPLE__)
    const auto pending = encodeSessionRecord(state, content);
    {
        FileLimit limit;
        rejects([&] { storage.save(state, content); }, SessionStorageCode::Io);
    }
    require(encodeSessionRecord(state, content) == pending && bytes(root / "Agent.state0") == firstBytes
        && bytes(root / "Agent.state1") == secondBytes, "Partial write changed caller or published slots");
#endif
    auto retry = storage.save(state, content);
    require(state.generation == 3 && retry.slot == 0 && !retry.cleanup && bytes(root / "Agent.state1") == secondBytes,
        "Retry lost the prior generation");
    const auto backup = root / "inactive.backup";
    fs::rename(root / "Agent.state1", backup); fs::create_directory(root / "Agent.state1");
    const auto before = encodeSessionRecord(state, content);
    rejects([&] { storage.save(state, content); }, SessionStorageCode::NotRegular);
    require(encodeSessionRecord(state, content) == before, "Bad destination changed caller state");
    fs::remove(root / "Agent.state1"); fs::rename(backup, root / "Agent.state1");
    auto final = storage.save(state, content);
    require(state.generation == 4 && final.slot == 1 && state.randomSeed == random && state.date == date,
        "Storage retry regenerated session randomness/date");
    restored = storage.load(profile, content);
    require(restored && restored->state.messages.size() == 1 && restored->state.missions.size() == 1
        && restored->state.draft.body == state.draft.body, "Retry redelivered or lost content");
    for (const auto &entry : fs::directory_iterator(root))
        require(!entry.path().filename().string().starts_with(".he-session-"), "Owned staging directory leaked");
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4) return 2;
        const IcuData data{std::filesystem::path(argv[1])};
        const auto content = ContentSet::load({std::filesystem::path(argv[2])}, &data);
        run(content, std::filesystem::path(argv[3])); return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
