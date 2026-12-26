// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_storage.h"
#include "game/session_creation.h"
#include "game/player_financial.h"
#include "content/content_set.h"
#include "financial_world_fixture.h"
#include "player_financial_fixture.h"
#include "access_log_fixture.h"
#include "npc_world_fixture.h"
#include "account_change_fixture.h"
#include "fine_objective_fixture.h"
#include "actor_world_fixture.h"
#include "seizure_state_fixture.h"
#include "legal_news_state_fixture.h"
#include <chrono>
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
    Test::addPlayerFinancialAccounts(state);
    auto &playerBank = *std::ranges::find(state.financial->banks,state.account.bank,&SessionFinancialBank::host);
    playerBank.accounts.playerLogs(-17)->append({state.date,"unknown","Agent",1,0,
        {"hacker-elite:session.initialize","hacker-elite:session.mail.welcome.subject",{}}});
    Test::addNpcWorld(state);
    Test::addAccountChangeObjectives(state);
    // Retain the account-change and trace jobs alongside the fine captures.
    auto fines = state;
    Test::addFineObjectives(fines);
    auto playerFine = fines.missions.front();
    playerFine.id = state.missionBoard->nextMissionId++;
    state.missions.push_back(std::move(playerFine));
    auto offeredFine = fines.missionBoard->offers.back();
    offeredFine.mission.id = state.missionBoard->nextMissionId++;
    state.missionBoard->offers.push_back(std::move(offeredFine));
    auto npcFine = fines.npcWorld->people.front().missions.front();
    npcFine.id = state.missionBoard->nextMissionId++;
    state.npcWorld->people.front().missions.push_back(std::move(npcFine));
    Test::addActorWorld(state);
    {
        const auto home=root/"selection"; fs::create_directory(home);
        fs::copy_file(root/"Agent.tmp",home/"Agent.tmp");
        fs::copy_file(root/"Agent.usr",home/"Agent.usr");
        auto selected=state;
        auto &bank=*std::ranges::find(selected.financial->banks,Test::companyInternal,&SessionFinancialBank::host);
        auto *logs=bank.accounts.playerLogs(-17);
        logs->append({state.date,"unknown","Agent",1,0,
            {"hacker-elite:world.mail","hacker-elite:mail.payment.description",{}}});
        logs->appendRaw({state.date,"captured","Agent",7,0,{"source 17","500","Agent"}});
        selected=preparePlayerAccountSelection(content,selected,{Test::companyInternal,-17});
        SessionStorage(home).save(selected,content);
        const auto loaded=SessionStorage(home).load(profile,content);
        require(loaded && loaded->state.sameWorld(selected),"Saved selection lost signed values or ownership");
    }
    Test::addSeizureState(state);
    Test::addLegalNewsState(state);
    auto notice = state.messages.at(0);
    notice.id = 7; notice.to = state.population->people[0].name; notice.sender = "internal@Uplink.net";
    state.population->people[0].incomingMail = SessionIncomingMail{8, {notice}};
    state.population->people[0].connection = SessionActorConnection{255,INT32_MIN,{Test::companyInternal,Test::companyPublic,Test::companyInternal}};
    state.population->people[1].connection = SessionActorConnection{};
    state.actorWorld->mailboxes[0].connection = SessionActorConnection{0,INT32_MAX,{}};
    state.population->people[1].incomingMail.emplace();
    state.actorWorld->mailboxes[0].incomingMail.emplace();
    state.population->people[0].ratings={7,0,-4,INT32_MIN,0};
    state.actorWorld->mailboxes[0].ratings={INT32_MAX,{},0,INT32_MIN,INT32_MAX};
    state.progress = SessionProgress{INT32_MIN, 17, INT32_MAX};
    state.gateway.definitionValue = INT32_MIN;
    state.npcWorld->people[0].missions[1].traceReceiver = "";
    state.companyWorld->computers[0].logs = Test::accessLogBank(state.date);
    state.companyWorld->computers[1].logs.emplace();
    state.companyWorld->computers[0].passwordChallenge = SessionPasswordChallenge{"first-gate-private-marker",70};
    state.companyWorld->computers[1].passwordChallenge = SessionPasswordChallenge{"",-1};
    state.companyWorld->companies.front().administrator = "First administrator";
    state.gateway.instanceId = INT32_MIN;
    state.personNames = SessionPersonNames{"Ada\nZoë", "Smith\tJones", "Alias Alias"};
    const auto names = state.personNames;
    const auto computers = state.companyWorld;
    const auto financial = state.financial;
    const auto npc = state.npcWorld;
    const auto actors = state.actorWorld;
    const auto population = state.population;
    const auto obituary = state.obituary;
    const auto news = state.news;
    const auto schedule = state.worldSchedule;
    const auto progress = state.progress;
    const auto missions = state.missions;
    const auto board = state.missionBoard;
    const auto random = state.randomSeed;
    const auto date = state.date;
#if defined(__unix__) || defined(__APPLE__)
    {
        FileLimit limit;
        rejects([&] { storage.save(state, content); }, SessionStorageCode::Io);
    }
    require(state.generation == 0 && state.randomSeed == random && state.date == date && state.gateway.instanceId == INT32_MIN &&
        state.gateway.proximity == INT32_MIN && state.gateway.definitionValue == INT32_MIN &&
        state.obituary == obituary && state.news == news && state.worldSchedule == schedule && state.progress == progress &&
        state.socialSecurity && !state.socialSecurity->host && state.initializedWorld &&
        state.initializedWorld->roles.at(InitializedComputerRole::PlayerBank) == state.account.bank
        && state.financial == financial && state.npcWorld == npc && state.missions == missions &&
        state.missionBoard == board && state.companyWorld == computers && state.actorWorld == actors && state.population == population &&
        state.personNames == names && !storage.load(profile, content),
        "Failed first save changed or published the candidate");
#endif
    auto first = storage.save(state, content);
    require(state.generation == 1 && first.slot == 0 && !first.cleanup, "Initial generation was not published");
    const auto firstLoaded = storage.load(profile, content);
    require(firstLoaded && firstLoaded->state.sameWorld(state),
            "First saved NPC mission lost its known empty receiver");
    const auto firstBytes = bytes(root / "Agent.state0");
    auto stale = state;
    state.account.balance = 4567; state.bootComplete = true; state.draft.body = "Pending Unicode draft 👩🏽‍💻";
    state.findPerson(state.financial->people[0].person)->ratings.credit = -13;
    state.missions.front().accountChange->destinationBalance = INT32_MIN;
    state.missions.back().fine->amount = INT32_MAX;
    state.missions.back().fine->dueDate = UINT32_MAX;
    state.npcWorld->people[0].missions[1].traceReceiver = "Saved receiver é";
    state.actorWorld->mailboxes[0].status = INT32_MAX;
    auto secondNotice = notice; secondNotice.id = 3; secondNotice.date -= 1;
    state.population->people[0].incomingMail->messages.push_back(secondNotice);
    state.companyWorld->computers[0].passwordChallenge->password = "saved-gate-private-marker";
    state.companyWorld->companies.front().administrator = "Saved administrator é";
    state.gateway.instanceId = INT32_MAX;
    state.gateway.proximity = INT32_MAX;
    state.gateway.definitionValue = INT32_MAX;
    state.obituary->score = INT32_MAX;
    state.progress = SessionProgress{INT32_MAX, -9, INT32_MIN};
    state.personNames->surnames.clear();
    state.npcWorld->people[0].status = -3;
    std::ranges::reverse(state.npcWorld->people[0].missions);
    state.companyWorld->computers[0].logs->append(
        {state.date, "1.2.3.4", "PLAYER", 1, 0, {"saved edit", std::nullopt, ""}});
    auto second = storage.save(state, content);
    require(state.generation == 2 && second.slot == 1 && bytes(root / "Agent.state0") == firstBytes, "Save changed the selected slot");
    const auto secondBytes = bytes(root / "Agent.state1");
    rejects([&] { storage.save(stale, content); }, SessionStorageCode::Stale);
    require(stale.generation == 1 && bytes(root / "Agent.state1") == secondBytes, "Stale save changed caller/disk state");
    auto restored = storage.load(profile, content);
    require(restored && restored->state.sameWorld(state) && restored->slot == 1 && !restored->recovered && restored->state.account.balance == 4567
        && restored->state.bootComplete && restored->state.draft.body == state.draft.body &&
        restored->state.gateway.instanceId == state.gateway.instanceId &&
        restored->state.gateway.proximity == state.gateway.proximity && restored->state.obituary == state.obituary &&
        restored->state.gateway.definitionValue == state.gateway.definitionValue &&
        restored->state.progress == state.progress &&
        restored->state.socialSecurity == state.socialSecurity && restored->state.initializedWorld == state.initializedWorld &&
        restored->state.population == state.population && restored->state.financial == state.financial && restored->state.npcWorld == state.npcWorld && restored->state.actorWorld == state.actorWorld &&
        restored->state.missions == state.missions && restored->state.missionBoard == state.missionBoard &&
        restored->state.worldSchedule == state.worldSchedule && restored->state.companyWorld == state.companyWorld &&
        restored->state.financialAccount({state.account.bank, std::int32_t(state.account.number)})->balance == 4567,
        "Restart lost saved changes");
    state.draft.body += " retained across failure";
    state.companyWorld->computers[0].logs->append(
        {state.date, "1.2.3.4", "PLAYER", 1, 0, {"retry edit", "", std::nullopt}});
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
    require(restored && restored->state.messages.size() == 1 && restored->state.missions.size() == 2
        && restored->state.draft.body == state.draft.body, "Retry redelivered or lost content");
    for (const auto &entry : fs::directory_iterator(root))
        require(!entry.path().filename().string().starts_with(".he-session-"), "Owned staging directory leaked");
}
void legacyPack(const ContentSet &content, const fs::path &root) {
    OnboardingProfile profile;
    require(OnboardingProfiles(root).load("Agent", profile).succeeded(), "Cannot load old profile");
    const SessionStorage storage(root);
    auto loaded = storage.load(profile, content);
    require(loaded && !loaded->recovered && loaded->state.generation == 3, "Old save did not select generation 3");

    const auto stamp = fs::last_write_time(root / "Agent.usr").time_since_epoch();
    const auto ticks = std::chrono::duration_cast<std::chrono::nanoseconds>(stamp).count();
    const auto directory = root / "saves" / ("Agent." + std::to_string(ticks));
    fs::create_directories(directory);
    const auto path = directory / "1.quick";
    fs::rename(root / "1.quick", path);
    const auto before = bytes(path);
    const auto modified = fs::last_write_time(path);
    const auto slots = storage.quicksaves(profile);
    require(slots[0].has_value(), "Old quicksave missing");
    const auto quick = storage.loadQuicksave(0, *slots[0], profile, content);
    require(quick.state.sameWorld(loaded->state) && quick.state.generation == 2 &&
                bytes(path) == before && fs::last_write_time(path) == modified,
            "Old quicksave changed on disk or restored a different world");

#if defined(__unix__) || defined(__APPLE__)
    FileLimit limit;
    rejects([&] { storage.save(loaded->state, content); }, SessionStorageCode::Io);
    require(loaded->state.generation == 3, "Failed migration advanced the live generation");
#endif
}

void inspectLogs(const ContentSet &content, const fs::path &root) {
    OnboardingProfile profile;
    require(OnboardingProfiles(root).load("Agent", profile).succeeded(), "Cannot load saved log owner");
    const auto stored = SessionStorage(root).load(profile, content);
    require(stored.has_value(), "Saved log slot is absent");
    const auto &state = stored->state;
    require(state.gateway.definitionValue == INT32_MAX, "Fresh-process inspection lost gateway definition value");
    require(state.progress == SessionProgress{INT32_MAX, -9, INT32_MIN}, "Fresh-process inspection lost raw current progress");
    require(state.gateway.instanceId == INT32_MAX, "Fresh-process inspection lost gateway instance identity");
    require(state.gateway.proximity == INT32_MAX && state.obituary && state.obituary->score == INT32_MAX,
        "Fresh-process inspection lost terminal snapshot/proximity");
    require(state.personNames == SessionPersonNames{"Ada\nZoë", "", "Alias Alias"},
            "Fresh-process inspection lost naming pool order or exhausted state");
    require(state.companyWorld->companies.front().administrator == "Saved administrator é",
            "Fresh-process inspection lost the company administrator identity");
    require(state.financial->playerAccounts == std::vector<FinancialAccountReference>{
                {state.account.bank,-17},{Test::companyInternal,INT32_MAX},
                {state.account.bank,std::int32_t(state.account.number)},{Test::companyInternal,-17}} &&
            state.financialAccount({state.account.bank,-17})->balance == INT32_MIN &&
            state.financialAccount({Test::companyInternal,INT32_MAX})->balance == INT32_MAX,
            "Fresh-process inspection lost Player links or additional account values");
    auto expected = Test::accessLogBank(state.date);
    expected.append({state.date, "1.2.3.4", "PLAYER", 1, 0, {"saved edit", std::nullopt, ""}});
    expected.append({state.date, "1.2.3.4", "PLAYER", 1, 0, {"retry edit", "", std::nullopt}});
    require(state.findComputer(Test::companyPublic)->logs == expected &&
                state.findComputer(Test::companyInternal)->logs &&
                state.findComputer(Test::companyInternal)->logs->entries().empty() &&
                !state.findComputer(state.account.bank)->logs && encodeSessionRecord(state, content) == stored->record,
            "Fresh-process slot inspection lost computer logs or changed the saved world");
    require(state.findComputer(Test::companyPublic)->passwordChallenge == SessionPasswordChallenge{"saved-gate-private-marker",70} &&
                state.findComputer(Test::companyInternal)->passwordChallenge == SessionPasswordChallenge{"",-1} &&
                !state.findComputer(state.account.bank)->passwordChallenge,
            "Fresh-process inspection lost distinct password-only challenge facts");
    require(state.actorWorld && state.actorWorld->order == std::vector<SessionActorReference>{
                MailboxActor{"Fixture Company"}, PersonActor{7}, PlayerActor{}, PersonActor{9}} &&
                state.actorFacts(MailboxActor{"Fixture Company"})->localHost == Test::companyInternal &&
                state.actorFacts(MailboxActor{"Fixture Company"})->status == INT32_MAX,
            "Fresh-process inspection lost canonical actor order or mailbox facts");
    require(state.npcWorld && state.npcWorld->playerStatus == INT32_MIN && state.npcWorld->people.size() == 2 &&
                state.npcWorld->people[0].status == -3 && state.npcWorld->people[1].status == INT32_MAX &&
                state.npcWorld->people[0].missions.size() == 3 &&
                state.npcWorld->people[0].missions[0].fine &&
                state.npcWorld->people[0].missions[1].type == 6 &&
                state.npcWorld->people[0].missions[1].traceReceiver == "Saved receiver é" &&
                state.npcWorld->people[0].missions[2].type == 7 &&
                state.npcWorld->people[0].missions[2].accountChange &&
                state.missions.front().accountChange &&
                state.missions.front().accountChange->destinationBalance == INT32_MIN && state.worldSchedule &&
                state.missions.back().fine && state.missions.back().fine->amount == INT32_MAX &&
                state.missions.back().fine->dueDate == UINT32_MAX &&
                state.missions.back().fine->destination == FinancialAccountReference{Test::companyInternal,INT32_MIN} &&
                state.missions.back().fine->payer == "Captured old payer é" &&
                state.missionBoard->offers.back().mission.fine &&
                std::ranges::count_if(state.worldSchedule->events, [&](const auto &event) {
                    return worldEventKind(event) == WorldEventKind::NpcMissionAttempt &&
                           npcAttemptInvestigator(event) == state.population->people[0].name;
                }) == 2,
            "Fresh-process inspection lost NPC status, reordered queues or rebound attempt events");
    require(state.population->people[0].incomingMail &&
            state.population->people[0].incomingMail->nextMessageId == 8 &&
            state.population->people[0].incomingMail->messages.size() == 2 &&
            state.population->people[0].incomingMail->messages[0].id == 7 &&
            state.population->people[0].incomingMail->messages[1].id == 3 &&
            state.population->people[1].incomingMail == SessionIncomingMail{} &&
            state.actorWorld->mailboxes[0].incomingMail == SessionIncomingMail{},
            "Fresh-process inspection lost incoming message order or known-empty queues");
    require(state.population->people[0].connection == SessionActorConnection{255,INT32_MIN,{Test::companyInternal,Test::companyPublic,Test::companyInternal}} &&
            state.population->people[1].connection == SessionActorConnection{} &&
            state.actorWorld->mailboxes[0].connection == SessionActorConnection{0,INT32_MAX,{}},
            "Fresh-process inspection lost canonical connection facts or inferred a route");
    std::cout << "Fresh-process computer log storage inspection passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        const bool inspect = argc == 5 && fs::path(argv[4]) == "--inspect-logs";
        const bool legacy = argc == 5 && fs::path(argv[4]) == "--legacy-pack";
        if (argc != 4 && !inspect && !legacy) return 2;
        const IcuData data{std::filesystem::path(argv[1])};
        const auto content = ContentSet::load({std::filesystem::path(argv[2])}, &data);
        if (legacy) { legacyPack(content, fs::path(argv[3])); return 0; }
        if (inspect) { inspectLogs(content, fs::path(argv[3])); return 0; }
        run(content, std::filesystem::path(argv[3])); return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
