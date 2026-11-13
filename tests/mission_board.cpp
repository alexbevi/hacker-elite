// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_board.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <fstream>
#include <iostream>
#include <map>
#include <miniz.h>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
void require(bool value, const char *why) {
    if (!value) throw std::runtime_error(why);
}
template <class F> void rejects(F f, std::string_view expected = {}) {
    try {
        f();
    } catch (const std::exception &error) {
        require(std::string_view(error.what()).find(expected) != std::string_view::npos, "Wrong board rejection");
        return;
    }
    throw std::runtime_error("Expected mission-board rejection");
}
auto files(const fs::path &root) {
    std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>> result;
    for (const auto &entry : fs::directory_iterator(root))
        if (entry.is_regular_file())
            result[entry.path().filename()] = {Detail::readFile(entry.path(), maxSessionRecordBytes),
                                               entry.last_write_time()};
    return result;
}
std::vector<std::uint8_t> record(const Json &body) {
    const auto text = body.dump();
    std::vector<std::uint8_t> result{'H', 'E', 'S', 'E', 'S', 'S', '0', '1'};
    result.insert(result.end(), text.begin(), text.end());
    const auto crc = mz_crc32(0, result.data(), result.size());
    for (int i = 0; i < 4; ++i)
        result.push_back(static_cast<std::uint8_t>(crc >> (8 * i)));
    return result;
}
Json body(const std::vector<std::uint8_t> &bytes) { return Json::parse(bytes.begin() + 8, bytes.end() - 4); }
void write(const fs::path &path, const std::vector<std::uint8_t> &bytes) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    out.close();
    require(!out.fail(), "Cannot write legacy board fixture");
}
void run(const fs::path &root, const fs::path &dataFile, const fs::path &base, const fs::path &example) {
    IcuData data(dataFile);
    const auto content = ContentSet::load({base}, &data);
    const auto custom = ContentSet::load({base, example}, &data);
    const auto variant = [&](const char *name) { return ContentSet::load({base, root / name}, &data); };
    OnboardingProfile profile{{"Agent", "board-private-key"},
                              {3, true},
                              OnboardingProfile::Stage::GatewaySelected,
                              captureOnboardingIdentity(content)};
    const auto home = root / "profiles";
    fs::create_directory(home);
    const OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create profile");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    const Image mask{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)};
    auto state = createSession(content, profile, mask, SessionRandom(12345));
    require(state.missionBoard && state.missionBoard->offers.empty() && state.missionBoard->nextMissionId == 2 &&
                state.missions.size() == 1,
            "Default board borrowed assigned missions or omitted its declaration");
    state.generation = 1;
    state.bootComplete = true;
    const auto initial = encodeSessionRecord(state, content);
    MissionBoardRule native(content);
    require(!native.visible(1, 2) && native.visible(2, 2) && native.visible(3, 2) && native.visible(0, 0),
            "Default visibility differs from native inclusive rank comparison");
    rejects([&] { native.visible(1, -1); });
    require(native.checkActive(), "Invalid caller input retired a valid rule");
    MissionBoardRule replacement(custom);
    require(replacement.visible(1, 2) && !replacement.visible(0, 2), "Custom visibility fell back to native");
    auto absent = state;
    absent.missionBoard.reset();
    const auto missing = encodeSessionRecord(absent, content);
    auto populated = prepareMissionBoard(custom, absent);
    const auto &board = *populated.missionBoard;
    require(board.offers.size() == 2 && board.nextMissionId == 4 && board.offers[0].mission.id == 2 &&
                board.offers[1].mission.id == 3 && board.offers[0].date > board.offers[1].date &&
                board.offers[0].minimumRating == 2 && board.offers[0].acceptRating == 3 &&
                board.offers[0].mission.links == std::vector<std::string>{"128.185.0.4"} &&
                populated.randomSeed == state.randomSeed && populated.account == state.account &&
                encodeSessionRecord(absent, content) == missing,
            "Authored offer initialization changed its caller, RNG or assigned-world effects");
    require(formatSessionText(custom, "en", board.offers[0].publicDetails) !=
                    formatSessionText(custom, "en", board.offers[0].mission.details) &&
                formatSessionText(custom, "en-xa", board.offers[0].publicDetails).starts_with("⟦"),
            "Public/assigned details or localization authority were conflated");
    const auto populatedBytes = encodeSessionRecord(populated, custom);
    const auto decoded = decodeSessionRecord(populatedBytes, profile, custom);
    require(encodeSessionRecord(decoded, custom) == populatedBytes, "Offer roundtrip lost fields/order/identities");
    const auto broken = variant("init-error");
    require(encodeSessionRecord(prepareMissionBoard(broken, populated), broken) == populatedBytes &&
                encodeSessionRecord(prepareMissionBoard(custom, state), custom) == initial,
            "A known saved bank was regenerated on provider change");

    auto claimed = absent;
    claimed.draft.claims = {{40, "Retired assigned mission"}};
    auto draft = SessionDraft{"internal@Uplink.net", "Claim", "retired", {}, {{70, "Queued retired mission"}}};
    claimed.mail->pending = {{1, state.date, "PLAYER", "internal@Uplink.net", draft}};
    claimed.mail->nextQueueId = 2;
    auto reserved = prepareMissionBoard(custom, claimed);
    require(reserved.missionBoard->offers[0].mission.id == 71 && reserved.missionBoard->nextMissionId == 73,
            "Board reused an assigned/draft/queued identity");
    reserved.missionBoard->offers.clear();
    reserved.draft.claims.clear();
    reserved.mail->pending.clear();
    const auto retiredBytes = encodeSessionRecord(reserved, custom);
    require(decodeSessionRecord(retiredBytes, profile, custom).missionBoard->nextMissionId == 73,
            "Emptying a bank lost its retired identity cursor");
    auto exhausted = absent;
    exhausted.draft.claims = {{UINT32_MAX, "Last representable mission"}};
    auto emptyExhausted = prepareMissionBoard(content, exhausted);
    require(emptyExhausted.missionBoard->nextMissionId == std::uint64_t(UINT32_MAX) + 1,
            "Exhausted ID space wrapped while declaring an empty bank");
    require(decodeSessionRecord(encodeSessionRecord(emptyExhausted, content), profile, content)
                    .missionBoard->nextMissionId == std::uint64_t(UINT32_MAX) + 1,
            "Codec truncated the exhausted ID cursor");
    rejects([&] { prepareMissionBoard(custom, exhausted); });

    const auto capacity = variant("capacity");
    require(prepareMissionBoard(capacity, absent).missionBoard->offers.size() == 256,
            "Full supported bank was rejected");
    const auto overflow = variant("full");
    rejects([&] { prepareMissionBoard(overflow, absent); }, "full or its ID space");
    for (const auto name : {"no-declaration", "duplicate", "bad-host-phase", "bad-date", "bad-host", "bad-argument",
                            "bad-field", "bad-reference", "init-error", "bad-signature", "no-feature"}) {
        rejects([&] {
            const auto selected = variant(name);
            prepareMissionBoard(selected, absent);
        });
        require(encodeSessionRecord(absent, content) == missing, "Failed initialization changed the original world");
    }
    for (const auto name : {"bad-visible", "visible-host"}) {
        const auto selected = variant(name);
        MissionBoardRule rule(selected);
        rejects([&] { rule.visible(2, 2); });
        require(!rule.checkActive(), "Failed visibility provider remained active");
        rejects([&] { rule.visible(2, 2); });
    }
    auto cancellation = std::make_shared<std::atomic_bool>(false);
    MissionBoardRule cancelled(content, cancellation);
    cancellation->store(true);
    rejects([&] { prepareMissionBoard(custom, absent, cancellation); });
    require(!cancelled.checkActive(), "Cancelled board rule remained active");

    for (const auto edit : {0, 1, 2, 3, 4}) {
        auto invalid = body(populatedBytes);
        auto &value = invalid["state"]["mission_board"];
        if (edit == 0) value["offers"][0]["mission"]["id"] = 1u;
        if (edit == 1) value["next_mission_id"] = 3u;
        if (edit == 2) value["offers"][0]["minimum_rating"] = -1;
        if (edit == 3) value["offers"][0]["accept_rating"] = -2;
        if (edit == 4) value["next_mission_id"] = std::uint64_t(UINT32_MAX) + 2;
        rejects([&] { decodeSessionRecord(record(invalid), profile, custom); });
    }
    auto legacy = body(encodeSessionRecord(claimed, content));
    require(legacy["state"]["mission_board"].is_null(), "Absent mission bank became empty");
    legacy["version"] = 8;
    legacy["state"].erase("loan_interest_next");
    require(!decodeSessionRecord(record(legacy), profile, broken).missionBoard,
            "Body-8 inspection initialized an absent bank");
    legacy["version"] = 7;
    legacy["state"].erase("mission_board");
    const auto old = record(legacy);
    require(!decodeSessionRecord(old, profile, broken).missionBoard, "Codec ran selected initialization on old state");
    write(home / "Agent.state0", old);
    const auto before = files(home);
    const SessionStorage storage(home);
    require(!storage.load(profile, custom)->state.missionBoard && files(home) == before,
            "Storage inspection initialized or rewrote an absent bank");
    GameSession live;
    auto opening = prepareSession(storage, custom, profile, {});
    require(opening.state()->missionBoard->offers[0].mission.id == 71 && !live.state() && files(home) == before,
            "Session preparation did not preserve legacy claims or wrote before publication");
    live.publish(opening, custom);
    require(live.state()->missionBoard->nextMissionId == 73 && files(home) == before,
            "Restored publication rewrote the old record or lost the prepared bank");
    live.save(storage, custom);
    const auto saved = files(home);
    auto restoring = prepareSession(storage, broken, profile, {});
    live.publish(restoring, broken);
    require(live.state()->missionBoard->nextMissionId == 73 && files(home) == saved,
            "Known body-8 restore reran a broken initializer or wrote storage");
    require(encodeSessionRecord(state, content) == initial, "Board checks changed the default world");
}
} // namespace
int main(int argc, char **argv) {
    try {
        require(argc == 5, "Expected root, ICU, base and example");
        run(argv[1], argv[2], argv[3], argv[4]);
        std::cout
            << "Selected board data/visibility, missing/empty state, identity allocation and body-8 restore passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
