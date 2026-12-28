// SPDX-License-Identifier: GPL-3.0-or-later
#include "contact_record_fixture.h"
#include "game/mission_board.h"
#include "debug/log.h"
#include "game/game_session.h"
#include "game/mission_contact_facts.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <fstream>
#include <iostream>
#include <map>
#include <algorithm>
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
    {
        auto seed = state;
        auto native = seed.missions.front();
        native.id = static_cast<std::uint32_t>(seed.missionBoard->nextMissionId++);
        seed.missionBoard->offers.push_back({native, seed.date, native.description, 0, 0});
        require(prepareMissionContributions(content, seed).sameWorld(seed),
                "An empty contributor selection changed the world");

        const auto forward = ContentSet::load({base, root / "survey-a", root / "survey-b"}, &data);
        const auto reversed = ContentSet::load({base, root / "survey-b", root / "survey-a"}, &data);
        const auto added = prepareMissionContributions(forward, seed);
        require(prepareMissionContributions(reversed, seed).sameWorld(added),
                "Mission contribution order depended on pack order");
        const auto &offers = added.missionBoard->offers;
        require(offers.size() == 3 && offers[0] == seed.missionBoard->offers[0] &&
                    offers[1].mission.id == native.id + 1 && offers[2].mission.id == native.id + 2 &&
                    offers[1].mission.definition == "org.example.survey-a:relay" &&
                    offers[2].mission.definition == "org.example.survey-b:relay" &&
                    offers[1].mission.data == "survey-a.dat" &&
                    formatSessionText(forward, "en", offers[1].mission.details) ==
                        "Send survey-a.dat to internal@Uplink.net.",
                "File offers lost their identity, order or briefing");
        auto projection = added;
        projection.missionBoard = seed.missionBoard;
        require(projection.sameWorld(seed), "Appending offers changed other world facts");
        const auto restored = decodeSessionRecord(encodeSessionRecord(added, forward), added.profile, forward);
        require(prepareMissionBoard(forward, restored).sameWorld(added) &&
                    prepareMissionContactFacts(forward, restored).sameWorld(added),
                "Preparing the saved board or Contact facts changed authored offers");

        const auto broken = ContentSet::load({base, root / "survey-a", root / "invalid-survey"}, &data);
        const auto before = encodeSessionRecord(seed, content);
        rejects([&] { prepareMissionContributions(broken, seed); });
        require(encodeSessionRecord(seed, content) == before, "A failed contributor published an earlier offer");

        const auto selector = [&](std::string_view name) {
            return ContentSet::load({base, root / "survey-a", root / "survey-b", root / "invalid-survey", root / name},
                                    &data);
        };
        for (const auto &[name, reason] : {std::pair{"selector-duplicate", "Duplicate mission contribution selection"},
                                           std::pair{"selector-unknown", "Mission-board argument is out of range"},
                                           std::pair{"selector-failed", "Selection failed"}}) {
            const auto invalid = selector(name);
            rejects([&] { prepareMissionContributions(invalid, seed); }, reason);
            require(encodeSessionRecord(seed, content) == before, "A failed selector changed the board");
        }

        const auto curated = selector("selector-curated");
        const auto curatedHome = root / "curated-profiles";
        fs::create_directory(curatedHome);
        auto checkpoint = profile;
        checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
        const OnboardingProfiles curatedProfiles(curatedHome);
        require(curatedProfiles.create(checkpoint).succeeded() && curatedProfiles.complete(checkpoint).succeeded(),
                "Cannot create curated board profile");
        const SessionStorage curatedStorage(curatedHome);
        auto opening = prepareSession(curatedStorage, curated, profile, [&](ScriptCancellation) {
            auto value = seed;
            value.generation = 0;
            return value;
        });
        const auto &curatedOffers = opening.state()->missionBoard->offers;
        require(curatedOffers.size() == 3 && curatedOffers.front() == seed.missionBoard->offers.front() &&
                    curatedOffers[1].mission.id == native.id + 1 && curatedOffers[2].mission.id == native.id + 2 &&
                    curatedOffers[1].mission.definition == "org.example.survey-b:relay" &&
                    curatedOffers[2].mission.definition == "org.example.survey-a:relay",
                "The opening did not apply the selected definitions and order");
        GameSession curatedSession;
        curatedSession.publish(opening, curated);
        const auto curatedBoard = curatedSession.state()->missionBoard;
        const auto beforeReopen = files(curatedHome);
        const auto brokenSelector = selector("selector-restore");
        const auto reopened = prepareSession(curatedStorage, brokenSelector, profile, {});
        require(reopened.state()->missionBoard == curatedBoard && files(curatedHome) == beforeReopen,
                "Reopening changed saved offer identities or ran selection");

        auto full = seed;
        while (full.missionBoard->offers.size() < 255) {
            auto next = full.missionBoard->offers.front();
            next.mission.id = static_cast<std::uint32_t>(full.missionBoard->nextMissionId++);
            full.missionBoard->offers.push_back(std::move(next));
        }
        const auto beforeFull = encodeSessionRecord(full, content);
        rejects([&] { prepareMissionContributions(forward, full); });
        require(encodeSessionRecord(full, content) == beforeFull, "A full board retained a partial contribution");
    }

    state.bootComplete = true;
    const auto initial = encodeSessionRecord(state, content);
    MissionBoardRule native(content);
    rejects([&] { native.visible(1, -1); });
    require(native.checkActive(), "Invalid caller input retired a valid rule");
    MissionBoardRule replacement(custom);
    SessionMissionOffer offered{state.missions[0], state.date, state.missions[0].details, 10, 2};
    offered.mission.payment = 101;
    Debug::configure({3,std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Mission)});
    require(native.admit(1, offered).outcome == MissionAdmissionOutcome::InsufficientRating &&
                native.admit(2, offered).outcome == MissionAdmissionOutcome::Accepted &&
                replacement.admit(1, offered).outcome == MissionAdmissionOutcome::Accepted,
            "Admission reused viewing rank or ignored selected replacement");
    offered.acceptRating = -1;
    require(native.admit(10, offered).outcome == MissionAdmissionOutcome::ContactRequired,
            "Contact-only offer was auto-accepted");
    offered.acceptRating = 2;
    offered.mission.type = 6;
    offered.mission.traceHacker = "PLAYER";
    require(native.admit(10, offered).outcome == MissionAdmissionOutcome::Denied,
            "Player-target trace mission was admitted");
    offered.mission = state.missions[0];
    for (const auto name : {"admit-error", "admit-unknown", "admit-denied-pay", "admit-double-pay"}) {
        const auto selected = variant(name);
        MissionBoardRule rule(selected);
        rejects([&] { rule.admit(2, offered); });
        require(!rule.checkActive(), "Invalid admission provider stayed active");
        rejects([&] { rule.admit(2, offered); });
    }
    auto absent = state;
    absent.missionBoard.reset();
    const auto missing = encodeSessionRecord(absent, content);
    const auto deletionContent = variant("deletion");
    const auto deletionBoard = prepareMissionBoard(deletionContent, absent);
    require(deletionBoard.missionBoard->offers.size() == 2 &&
                deletionBoard.missionBoard->offers.front().mission.type == 2 &&
                decodeSessionRecord(encodeSessionRecord(deletionBoard, deletionContent),
                    deletionBoard.profile, deletionContent).missionBoard == deletionBoard.missionBoard,
            "Lua-authored deletion offers were rejected or changed during storage");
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
                !formatSessionText(custom, "fr", board.offers[0].publicDetails).empty(),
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
                            "bad-field", "bad-reference", "init-error", "bad-signature", "no-feature", "old-feature", "retired-v3"}) {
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
    legacy["version"] = 8; Test::stripContactFacts(legacy);
    for (auto &submission : legacy["state"]["mail"]["pending"]) submission.erase("after_incoming");
    legacy["state"].erase("population");
    legacy["state"].erase("social_security");
    legacy["state"].erase("initialized_world");
    legacy["state"].erase("criminal");
    legacy["state"].erase("high_security_hacks");
    legacy["state"].erase("financial");
    legacy["state"].erase("loan_interest_next");
    legacy["state"].erase("company_world");
    legacy["state"].erase("world_schedule");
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

    const auto admissionsHome = root / "admissions";
    fs::create_directory(admissionsHome);
    const OnboardingProfiles admissionProfiles(admissionsHome);
    auto admissionProfile = profile;
    admissionProfile.stage = OnboardingProfile::Stage::GatewaySelected;
    require(admissionProfiles.create(admissionProfile).succeeded() && admissionProfiles.complete(admissionProfile).succeeded(),
            "Cannot create admission checkpoint");
    const SessionStorage admissionsStorage(admissionsHome);
    auto fixture = state;
    fixture.generation = 0;
    auto offer = SessionMissionOffer{fixture.missions[0], fixture.date, fixture.missions[0].details, 10, 2};
    offer.mission.id = 2;
    offer.mission.payment = 101;
    offer.mission.paymentStatus = 1;
    offer.mission.links = {"128.185.0.4", "458.615.48.651"};
    offer.mission.codes = {{"128.185.0.4", "NAME:'review', CODE:'new-code'"}};
    fixture.codes.push_back({"128.185.0.4", "NAME:'review', CODE:'old-code'"});
    fixture.missionBoard->offers = {offer};
    fixture.missionBoard->nextMissionId = 3;
    fixture.uplinkRating = 2;
    std::erase(fixture.links, "128.185.0.4");
    for (auto &host : fixture.hosts)
        if (host.address == "128.185.0.4") host.display = 0;
        else if (host.address == "458.615.48.651") host.targetable = false;
    admissionsStorage.save(fixture, content);
    GameSession admissions;
    auto admissionOpening = prepareSession(admissionsStorage, content, profile, {});
    admissions.publish(admissionOpening, content);
    auto connection = admissions.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
    admissions.commitConnection(connection);
    auto authentication = admissions.prepareAuthentication(profile.registration.name, profile.registration.password);
    require(authentication.has_value(), "Admission fixture authentication failed");
    admissions.commitAuthentication(*authentication);
    const auto baseline = *admissions.state();
    const auto beforeAdmission = encodeSessionRecord(baseline, content);
    const auto diskBefore = files(admissionsHome);
    {
        auto dropped = admissions.prepareMissionAdmission(2, content);
        require(dropped.outcome() == MissionAdmissionOutcome::Accepted &&
                    encodeSessionRecord(*admissions.state(), content) == beforeAdmission,
                "Preparation published an admission");
    }
    require(files(admissionsHome) == diskBefore, "Dropped admission wrote storage");
    auto admission = admissions.prepareMissionAdmission(2, content);
    auto duplicate = admissions.prepareMissionAdmission(2, content);
    admissions.state()->generation++;
    admissions.commitMissionAdmission(admission);
    const auto &accepted = *admissions.state();
    require(accepted.missions.size() == baseline.missions.size() + 1 && accepted.missions.back() == offer.mission &&
                accepted.missionBoard->offers.empty() && accepted.missionBoard->nextMissionId == 3 &&
                accepted.account.balance == baseline.account.balance + 50 &&
                accepted.account.logs.size() == baseline.account.logs.size() + 1 &&
                accepted.links.front() == "128.185.0.4" &&
                std::ranges::count(accepted.links, "458.615.48.651") == 1 &&
                accepted.findHost("128.185.0.4")->display == 1 &&
                std::ranges::find(accepted.codes,offer.mission.codes.front()) != accepted.codes.end() &&
                std::ranges::none_of(accepted.codes,[](const auto &code) { return code.value == "NAME:'review', CODE:'old-code'"; }),
            "Admission lost identity/status, grants, deduplication or upfront payment");
    const auto acceptedBytes = encodeSessionRecord(accepted, content);
    rejects([&] { admissions.commitMissionAdmission(admission); });
    rejects([&] { admissions.commitMissionAdmission(duplicate); });
    rejects([&] { admissions.prepareMissionAdmission(2, content); });
    require(encodeSessionRecord(*admissions.state(), content) == acceptedBytes && files(admissionsHome) == diskBefore,
            "Repeated admission paid twice or wrote storage");
    require(encodeSessionRecord(decodeSessionRecord(acceptedBytes, profile, content), content) == acceptedBytes,
            "Admitted identity/terms/grants did not survive record reload");
    for (const auto kind : {1u, 2u}) {
        for (const auto status : {1, 2}) {
            *admissions.state() = baseline;
            admissions.state()->missionBoard->offers[0].mission.type = kind;
            if (kind == 2)
                std::ranges::find(admissions.state()->hosts, offer.mission.target, &SessionHost::address)->files.emplace();
            admissions.state()->missionBoard->offers[0].mission.paymentStatus = status;
            auto paid = admissions.prepareMissionAdmission(2, content);
            admissions.commitMissionAdmission(paid);
            auto submitted = *admissions.state();
            require(submitted.missions.back().type == kind && submitted.missions.back().paymentStatus == status,
                    "Admission changed the objective type or upfront-payment status");
            const auto description = formatSessionText(content, "en", offer.mission.description);
            SessionDraft claim{"internal@Uplink.net", "Claim", description,
                               FileData{offer.mission.data, 1, 1, 0, 0, 1.f, 0}, {{2, description}}};
            const auto queueId = submitted.mail->nextQueueId++;
            submitted.mail->pending.push_back({queueId, submitted.date, "PLAYER", "internal@Uplink.net", claim});
            SessionMail mail(content);
            auto completed = mail.prepare(submitted);
            require(completed.completed == 1 && completed.state.missions == baseline.missions &&
                        completed.state.account.balance == baseline.account.balance + (status == 1 ? 100 : 101) &&
                        completed.state.account.logs.size() == baseline.account.logs.size() + (status == 1 ? 2 : 1),
                    "Completion repaid full-upfront terms or lost native odd half-payment behavior");
            const auto repeated = mail.prepare(completed.state);
            require(repeated.completed == 0 && repeated.state.account == completed.state.account,
                    "Completed upfront-paid mission paid again");
        }
    }
    {
        *admissions.state() = baseline;
        while (admissions.state()->account.logs.size() < SessionAccountLogBank::maxSlots)
            admissions.state()->account.logs.append({baseline.date, "unknown", profile.registration.name, 1, 0,
                {std::string(missionBoardTarget), "hacker-elite:mail.payment.description", {}}});
        const auto before = encodeSessionRecord(*admissions.state(), content);
        rejects([&] { admissions.prepareMissionAdmission(2, content); });
        require(encodeSessionRecord(*admissions.state(), content) == before, "Full account log partially admitted mission");
    }
    for (const auto edit : {0, 1, 2, 3, 4}) {
        *admissions.state() = baseline;
        auto stale = admissions.prepareMissionAdmission(2, content);
        if (edit == 0) ++admissions.state()->date;
        if (edit == 1) admissions.state()->missionBoard->offers[0].mission.payment++;
        if (edit == 2) admissions.state()->draft.body = "changed during admission preflight";
        if (edit == 3) admissions.state()->profile.identity->releases.begin()->second = "9.8.7";
        if (edit == 4) {
            auto disconnect = admissions.prepareConnection({"127.0.0.1"}, false, content);
            admissions.commitConnection(disconnect);
        }
        const auto current = encodeSessionRecord(*admissions.state(), content);
        rejects([&] { admissions.commitMissionAdmission(stale); });
        require(encodeSessionRecord(*admissions.state(), content) == current, "Stale admission changed world");
    }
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
