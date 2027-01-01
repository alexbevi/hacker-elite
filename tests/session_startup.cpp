// SPDX-License-Identifier: GPL-3.0-or-later

#include "scheduled_event_fixture.h"
#include "game/world_population.h"
#include "app/frontend.h"
#include "app/public_service_page.h"
#include "gateway_boot_fixture.h"
#include "initial_loading_fixture.h"
#include "gateway_connection_fixture.h"
#include "session_startup_campaign_endings.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "game/session_security.h"
#include "game/terminal_session.h"
#include "game/session_mail.h"
#include "game/game_date.h"
#include "game/gateway_locations.h"
#include "game/access_codes.h"
#include "game/access_log.h"
#include "game/company_world.h"
#include "game/computer_activity.h"
#include "game/plot.h"
#include "native_name_order_fixture.h"
#include "game/initialized_computers.h"
#include "game/high_security.h"
#include "game/mission_board.h"
#include "game/mission_contact.h"
#include "game/mission_generation.h"
#include "game/npc_connection.h"
#include "game/npc_mission_dispatch.h"
#include "game/file_copier_task.h"
#include "resources/detail.h"
#include "resources/gateway_definitions.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <ranges>
#include <set>
#include <tuple>
#ifndef _WIN32
#include <csignal>
#include <sys/resource.h>
#endif

namespace {
using namespace HackerElite;
constexpr char agentDirectoryProgram[] = "Uplink_Agent_List";
using Test::StartupCampaign::campaignEvent;
using Test::StartupCampaign::isolateComputerActivity;
using Test::StartupCampaign::require;
using Test::StartupCampaign::saveCampaignBranch;
using Test::StartupCampaign::scaledCampaignDraw;
using Test::StartupCampaign::verifyArcLaunchOrdinaryNotifications;
using Test::StartupCampaign::verifyCloseWindowOrdinaryNotifications;
using Test::StartupCampaign::verifyContainmentReportOrdinaryNotifications;
using Test::StartupCampaign::verifyCounterAttackLaunchRelease;
using Test::StartupCampaign::verifyGeneratedArcEndingTie;
using Test::StartupCampaign::verifyGrandTourVictoryOrdinaryNotifications;
using Test::StartupCampaign::verifyOutbreakStopOrdinaryNotifications;
using Test::StartupCampaign::verifySignedOutbreakHandoff;
namespace fs = std::filesystem;
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
struct SdlLifetime {
    ~SdlLifetime() { SDL_Quit(); }
};
struct ChallengePage final : HighSecurityPresentation {
    ChallengePage(const GameSession &session, SecurityChallengeKind challengeKind)
        : owner(session), kind(challengeKind) {}
    bool active() const noexcept override { return true; }
    bool belongsTo(const GameSession &session) const noexcept override { return &owner == &session; }
    std::optional<SecurityChallengeKind> challenge() const noexcept override { return kind; }
    const GameSession &owner;
    const SecurityChallengeKind kind;
};
std::string utf8(const fs::path &path) {
    const auto s = path.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::vector<std::uint8_t>>;
Files snapshot(const fs::path &root) {
    Files result;
    for (const auto &entry : fs::directory_iterator(root)) {
        require(entry.is_regular_file(), "Unexpected leftover staging or slot directory");
        result[entry.path().filename()] = Detail::readFile(entry.path(), 4 * 1024 * 1024);
    }
    return result;
}

constexpr auto authoredAddress = "111.402.77.9";
void verifyComputerActivity(const ContentSet &content, const ContentSet &custom, const ContentSet &failedInfection, const ContentSet &shutdownOnly,
                            const ContentSet &declinedTransmission,
                            const ContentSet &failedTransmission, const ContentSet &outbreak,
                            const ContentSet &failedOutbreak) {
    constexpr auto active = "20.0.0.2", empty = "10.0.0.2", offline = "90.0.0.2", relay = "15.0.0.2";
    const auto fixture = [&](std::size_t capacity) {
        SessionState state;
        state.date = 100;
        state.randomSeed = 5914482;
        state.companyWorld.emplace();
        const auto add = [&](const char *address, const char *name, FileBank files, bool running) {
            state.hosts.push_back({address, {}, {}, {}, 0, true, std::move(files)});
            auto &computer = state.companyWorld->computers.emplace_back();
            computer.address = address;
            computer.name = name;
            computer.running = running;
            computer.logs.emplace();
        };
        FileBank files(capacity);
        require(files.insert({"fixture-data", 1, 1}).has_value(), "Cannot prepare background file fixture");
        add(active, "Middle", std::move(files), true);
        add(offline, "Zulu", FileBank(6), false);
        add(empty, "Alpha", FileBank(6), true);
        state.hosts.push_back({relay, {}, {}, {}, 0, false, {}});
        return state;
    };
    auto state = fixture(20);
    auto &infected = state.companyWorld->computers.front();
    infected.revelationVersion = 1.25f;
    state.plotInfections = std::vector<std::string>{active};
    state.date = 280;
    require(!prepareComputerActivity(content, state, 1).stoppedComputers(), "Unknown infection date triggered shutdown");
    infected.revelationDate = 100;
    require(!prepareComputerActivity(content, state, 1).stoppedComputers(), "Infection triggered at deadline equality");
    ++state.date;
    require(!prepareComputerActivity(custom, state, 1).stoppedComputers(), "Old activity provider acquired new policy");
    state.companyWorld->computers.back().security.type = 2;
    state.companyWorld->computers.back().revelationVersion = 0.0f;
    state.companyWorld->computers.back().revelationDate = 100;
    state.hosts[2].targetable = true;
    state.randomSeed = 1;
    state.setCampaignProgramVersion("revelation", 0.2f);
    state.worldSchedule.emplace();
    state.plotInfectionAttempts = 0;
    infected.logs->append({state.date - 1, relay, "fixture", 1, 0, {}});
    const auto beforeInfection = state;
    auto isolated = beforeInfection;
    applyComputerActivity(shutdownOnly, isolated);
    require(!isolated.findComputer(active)->running &&
                isolated.findHost(active)->files == beforeInfection.findHost(active)->files &&
                isolated.findComputer(active)->logs == beforeInfection.findComputer(active)->logs &&
                isolated.plotInfections == beforeInfection.plotInfections &&
                *isolated.findComputer(empty) == *beforeInfection.findComputer(empty) &&
                isolated.plotInfectionAttempts == beforeInfection.plotInfectionAttempts &&
                isolated.randomSeed == beforeInfection.randomSeed,
            "A shutdown-only campaign changed banks, infection tracking, transmission or RNG");
    auto earlySpread = beforeInfection;
    earlySpread.companyWorld->computers.front().revelationVersion = 0.5f;
    applyComputerActivity(shutdownOnly, earlySpread);
    require(!earlySpread.findComputer(active)->running && earlySpread.findComputer(empty)->revelationVersion == 0.5f &&
                earlySpread.findHost(active)->files == beforeInfection.findHost(active)->files &&
                earlySpread.plotInfectionAttempts == 1,
            "The engine overrode the selected below-1.0 transmission rule");
    bool rejected = false;
    try { applyComputerActivity(failedInfection, state); }
    catch (const ScriptError &) { rejected = true; }
    require(rejected && state.sameWorld(beforeInfection), "Failed activity published staged shutdown or bank changes");
    rejected = false;
    try { applyComputerActivity(failedTransmission, state); }
    catch (const ScriptError &) { rejected = true; }
    require(rejected && state.sameWorld(beforeInfection), "Failed transmission published a dated infection");
    auto declined = beforeInfection;
    applyComputerActivity(declinedTransmission, declined);
    require(!declined.findComputer(active)->running && declined.findComputer(empty)->revelationVersion == 0.0f &&
                declined.plotInfections->empty() && declined.plotInfectionAttempts == 0,
            "Selected transmission rule fell back to the built-in spread");
    auto legacyTrace = beforeInfection;
    runPlotTransmission(declinedTransmission, legacyTrace, 1.25f, {true, 1, 2}, nullptr);
    require(legacyTrace.sameWorld(beforeInfection), "Legacy transmission accepted the reached phase early");
    runPlotTransmission(declinedTransmission, legacyTrace, 1.25f, {true, 2, 2}, nullptr);
    require(legacyTrace.findComputer(empty)->revelationVersion == 1.25f,
            "Legacy transmission did not receive the reached phase");
    applyComputerActivity(content, state);
    SessionRandom draws(beforeInfection.randomSeed);
    draws.draw(1, 1);
    draws.draw(1, 1);
    constexpr auto firstNonzeroGate = 2147484; // Round 2^31 / 1000 up.
    require(draws.draw(0, INT32_MAX) >= firstNonzeroGate && draws.draw(0, INT32_MAX) >= firstNonzeroGate,
            "Infection fixture must avoid ambient insertion");
    const auto &stopped = *state.findComputer(active);
    const auto &receiver = *state.findComputer(empty);
    require(state.findHost(active)->files->entries().empty() && state.findHost(active)->files->formatted(),
            "Timed infection did not format the source bank and mark deletion pending");
    require(!stopped.running && stopped.revelationVersion == 1.25f && stopped.revelationDate == 100 &&
                *state.plotInfections == std::vector<std::string>{empty} && stopped.logs->entries().empty() &&
                receiver.running && receiver.revelationVersion == 1.25f && receiver.revelationDate == state.date &&
                state.randomSeed == draws.state() && state.plotInfectionAttempts == 1,
            "Transmission changed the singleton draw order or counted an already infected target");
    for (const bool reached : {false, true}) {
        for (const bool enabled : {true, false}) {
            auto traced = beforeInfection;
            traced.companyWorld->computers.back().security.systems.push_back({1, 1, enabled});
            runPlotTransmission(content, traced, 1.25f, {true, reached ? 2 : 1, 2}, nullptr);
            const bool eligible = !reached && !enabled;
            require(traced.findComputer(empty)->revelationVersion == (eligible ? 1.25f : 0.0f),
                    "Transmission did not respect the selected trace-resistance policy");
            require(traced.plotInfectionAttempts == (eligible ? 1u : 2u),
                    "A resisted transfer did not count as an attempt on a clean target");
            SessionRandom netDraws(beforeInfection.randomSeed);
            netDraws.draw(1, 1);
            netDraws.draw(1, 1);
            require(traced.randomSeed == netDraws.state(), "Resisted transmission changed the two target draws");
        }
    }
    auto observed = beforeInfection;
    observed.worldSchedule.emplace();
    observed.news.emplace();
    const auto beforeOutbreak = observed;
    SessionRandom outbreakDraws(observed.randomSeed);
    outbreakDraws.draw(1, 1);
    outbreakDraws.draw(1, 1);
    const auto newsType = outbreakDraws.draw(100, 999);
    runPlotTransmission(outbreak, observed, 1.25f, {}, nullptr);
    require(observed.plotInfectionAttempts == 1 && observed.randomSeed == outbreakDraws.state() &&
                observed.news->size() == 1 && observed.news->front().type == newsType &&
                observed.worldSchedule->pendingPlots == std::vector{PlotSceneEvent{observed.date + 10, 1, 7, 1}},
            "Selected outbreak callback lost an attempt, RNG draw, story or follow-up scene");
    observed = beforeOutbreak;
    observed.plotInfectionAttempts.reset();
    runPlotTransmission(outbreak, observed, 1.25f, {}, nullptr);
    require(!observed.plotInfectionAttempts && observed.news->size() == 1,
            "Selected outbreak callback invented a count for an older save");
    auto failedCandidate = beforeOutbreak;
    rejected = false;
    try { runPlotTransmission(failedOutbreak, failedCandidate, 1.25f, {}, nullptr); }
    catch (const ScriptError &) { rejected = true; }
    require(rejected && failedCandidate.plotInfectionAttempts == 1 && failedCandidate.news->size() == 1 &&
                failedCandidate.worldSchedule->events.size() == 1,
            "Outbreak failure fixture did not stage an attempt, story and scene before throwing");
    observed = beforeOutbreak;
    rejected = false;
    try { applyComputerActivity(failedOutbreak, observed); }
    catch (const ScriptError &) { rejected = true; }
    require(rejected && observed.sameWorld(beforeOutbreak),
            "Failed outbreak callback published staged state, news, queue or RNG");

    auto mixed = beforeInfection;
    auto &mainframe = mixed.companyWorld->computers[1];
    mainframe.security.type = 4;
    mainframe.running = true;
    mainframe.revelationVersion = 0.0f;
    mixed.hosts[1].targetable = true;
    // The second raw draw is even and in the upper half of the native range.
    mixed.randomSeed = 3;
    runPlotTransmission(content, mixed, 1.25f, {}, nullptr);
    require(*mixed.plotInfections == std::vector<std::string>{active, empty, offline} &&
                mixed.randomSeed == 3759935234u,
            "The mask-6 draw omitted the mainframe or reordered the two transfers");
}

void verifyLiveComputerActivity(GameSession &session, const ContentSet &content, bool custom) {
    auto &state = *session.state();
    isolateComputerActivity(state);
    if (!custom) {
        std::optional<ComputerActivity> quiet;
        for (std::uint32_t seed = 1; seed <= 128; ++seed) {
            auto activity = prepareComputerActivity(content, state, seed);
            if (!activity.requested()) {
                state.randomSeed = seed;
                quiet = std::move(activity);
                break;
            }
        }
        require(quiet.has_value(), "No quiet activity seed in the starting cohort");
        auto proposal = session.prepareLiveWorldUpdate();
        require(!proposal.preview(), "Quiet activity copied the full world");
        const auto host = std::ranges::find_if(state.hosts, [&](const SessionHost &host) {
            return state.findComputer(host.address) && host.files &&
                std::ranges::any_of(host.files->entries(), [](const auto &file) { return file.has_value(); });
        });
        require(host != state.hosts.end(), "Quiet activity fixture lacks a populated bank");
        FileBank empty;
        std::swap(*host->files, empty);
        bool rejected = false;
        try { session.commitSecurity(proposal); }
        catch (const std::logic_error &) { rejected = true; }
        std::swap(*host->files, empty);
        require(rejected, "An RNG-only sweep ignored a stale file-bank observation");
        auto retried = session.prepareLiveWorldUpdate();
        session.commitSecurity(retried);
        require(state.randomSeed == quiet->randomSeed() && state.worldNextUpdate > state.date,
                "Quiet activity lost RNG progress or the shared deadline");
        state.worldNextUpdate = state.date - 1;
    }

    std::optional<ComputerActivity> material;
    for (std::uint32_t seed = 1; seed <= 128; ++seed) {
        auto activity = prepareComputerActivity(content, state, seed);
        if (activity.changedLogs()) {
            state.randomSeed = seed;
            material = std::move(activity);
            break;
        }
    }
    require(material.has_value(), "No log-producing activity seed in the starting cohort");
    const auto before = state;
    auto expected = state;
    std::move(*material).apply(expected);
    auto proposal = session.prepareLiveWorldUpdate();
    require(proposal.preview() && proposal.dispatchesWorld() && state.sameWorld(before),
            "Material computer activity did not prepare an isolated world proposal");
    expected.worldNextUpdate = proposal.state().worldNextUpdate;
    require(proposal.state().sameWorld(expected), "Live activity proposed unexpected bank or RNG effects");
    session.commitSecurity(proposal);
    require(state.sameWorld(expected), "Live activity did not publish the proposed files, logs and RNG");
}
enum class InfectedConnectionCase { Primary, Failing, DialUp };

void verifyInfectedConnection(GameSession &session, const ContentSet &content, InfectedConnectionCase scenario) {
    auto &state = *session.state();
    isolateComputerActivity(state);
    const bool dialUp = scenario == InfectedConnectionCase::DialUp;
    const auto address = dialUp ? "012" : authoredAddress;
    auto connection = session.prepareConnection({"127.0.0.1", address}, true, content);
    require(connection.outcome() == ConnectionOutcome::Allowed, "Cannot connect to the infected fixture");
    session.commitConnection(connection);
    if (!dialUp) {
        auto trace = session.prepareSecurity(SecurityEvent::TraceRequest);
        session.commitSecurity(trace);
        require(session.security()->progress.tracing, "Infected connection fixture needs an active trace");
        state.date = std::max(state.date, session.security()->progress.deadline) + 1;
    }
    auto &target = *std::ranges::find(state.companyWorld->computers, authoredAddress, &SessionComputer::address);
    auto &host = *std::ranges::find(state.hosts, authoredAddress, &SessionHost::address);
    require(host.files && target.logs, "Infected connection fixture needs both banks");
    target.revelationVersion = 1.25f;
    target.revelationDate = state.date - 181;
    state.plotInfections = std::vector<std::string>{authoredAddress};
    state.worldNextUpdate = state.date - 1;
    state.randomSeed = 12345;
    const auto before = state;
    if (scenario == InfectedConnectionCase::Failing) {
        bool rejected = false;
        try { (void)session.prepareLiveWorldUpdate(); }
        catch (const ScriptError &) { rejected = true; }
        require(rejected && state.sameWorld(before) && session.security(),
                "Late activity failure published the already staged disconnect, plot or logs");
        return;
    }
    auto change = session.prepareLiveWorldUpdate();
    if (dialUp) {
        const auto &preview = change.state();
        require(change.outcome() == SecurityCaughtOutcome::None && preview.connected && preview.route == before.route &&
                    state.sameWorld(before), "Timed shutdown disconnected a modem alias");
        const auto *computer = preview.findComputer(authoredAddress);
        require(computer && computer->logs, "The dial-up route lost its physical computer or log bank");
        const auto &logs = computer->logs->entries();
        require(!computer->running && preview.findHost(authoredAddress)->files->formatted() &&
                    logs.size() == 1 && logs.front().visible && logs.front().visible->type == 1,
                "The modem case lost the physical shutdown or appended a disconnection log");
        const auto expected = preview;
        session.commitSecurity(change);
        require(state.sameWorld(expected) && session.security() &&
                    session.currentLanNode() && session.currentLanNode()->id == 4,
                "Publishing timed shutdown lost the live modem route");
        return;
    }
    require(change.outcome() == SecurityCaughtOutcome::Disconnect && !change.caught() && !change.state().connected &&
                state.sameWorld(before), "Infected shutdown did not precede the due physical trace hop");
    const auto &preview = change.state();
    require(!host.files->formatted() && preview.findHost(authoredAddress)->files->formatted(),
            "Timed shutdown must stage the pending deletion flag before publication");
    const auto &logs = preview.findComputer(authoredAddress)->logs->entries();
    require(logs.size() == 2 && logs.front().visible && logs.front().visible->type == 3 &&
                logs.back().visible && logs.back().visible->type == 1,
            "Shutdown log order differs from disconnect followed by ordinary access");
    SessionRandom random(before.randomSeed);
    const auto plotDraw = random.draw(0, 999999);
    random.draw(0, 999);
    require(preview.news->size() == before.news->size() + 1 && preview.news->front().type == plotDraw &&
                preview.randomSeed == random.state(), "Plot shutdown ran after the ordinary draw or lost its candidate state");
    auto expected = preview;
    session.commitSecurity(change);
    require(!state.connected && !session.security() && !state.findComputer(authoredAddress)->running &&
                state.plotInfections->empty() && state.findHost(authoredAddress)->files->entries().empty() &&
                state.sameWorld(expected),
            "Infected shutdown did not publish the offline host, empty bank and disconnected route");
    const auto saved = decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content);
    require(saved.sameWorld(state) && saved.findHost(authoredAddress)->files->formatted(),
            "Timed shutdown lost its pending deletion on reopen");
    auto recovery = session.prepareSecurityReset();
    session.commitSecurity(recovery);
    const auto &reopened = *state.findComputer(authoredAddress);
    require(reopened.running && reopened.revelationVersion == 0.0f &&
                reopened.revelationDate == before.findComputer(authoredAddress)->revelationDate &&
                !state.findHost(authoredAddress)->files->formatted() &&
                state.news->size() == before.news->size() + 2 && state.news->front().type == 999998,
            "Offline sweep did not consume pending deletion and deliver its callback without a destruction report");
}
void verifyTransmissionFallback(const ContentSet &content, const Resources::Reader &reader,
                                SessionState fixture, bool existingName) {
    isolateComputerActivity(fixture);
    auto &world = *fixture.companyWorld;
    const auto prior = std::ranges::find_if(world.computers, [&](const auto &computer) {
        return computer.security.type == 2 && fixture.findHost(computer.address)->targetable == true &&
            computer.company != "Government" && computer.company != "Uplink" && computer.company != "Sample Company" &&
            computer.name == computer.company + " Internal Services Machine";
    });
    require(prior != world.computers.end(), "Fallback fixture needs an existing company service");
    const auto owner = prior->company;
    const auto serviceName = prior->name;
    for (auto &company : world.companies)
        if (company.name != owner) company.type = 0;
    for (auto &computer : world.computers) {
        computer.running = computer.address == authoredAddress;
        if (!existingName && computer.name == serviceName)
            computer.name = owner + " Archived Service";
    }
    for (auto &host : fixture.hosts)
        if (const auto *computer = fixture.findComputer(host.address); computer && (computer->security.type & 6) != 0)
            host.targetable = false;
    auto &source = *std::ranges::find(world.computers, authoredAddress, &SessionComputer::address);
    source.revelationVersion = 1.25f;
    source.revelationDate = fixture.date - 181;
    fixture.plotInfections = std::vector<std::string>{authoredAddress};
    if (existingName) fixture.randomSeed = 20159;
    const auto storage = saveCampaignBranch(content, fixture, existingName ? "fallback-existing-name" : "fallback-unique-name");
    auto opening = prepareSession(storage, content, fixture.profile, {}, {}, nullptr, reader);
    GameSession session;
    session.publish(opening, content);
    auto &state = *session.state();
    const auto before = state;
    const CompanyWorldSource resources{[&] { return loadSessionMask(content, reader, state.profile.gateway.defcon); },
        [&](std::string_view key) { return reader.read(key); }};
    auto transmissionOnly = before;
    runPlotTransmission(content, transmissionOnly, 1.25f, {}, &resources);
    const auto scaledDraw = [](SessionRandom &draws, std::size_t bound) {
        return static_cast<std::size_t>(double(draws.draw(0, INT32_MAX)) / 0x1p31 * bound);
    };
    SessionRandom expectedDraws(transmissionOnly.randomSeed);
    require((scaledDraw(expectedDraws, 1000) == 0) == existingName,
            "Fallback fixture did not reach the expected log branch");
    std::vector<AccessLogPair> expectedLogs;
    if (existingName) {
        const auto &expanded = transmissionOnly.hosts;
        const auto order = namePreorder(expanded.size(), [&](auto i) -> std::string_view { return expanded[i].address; });
        const auto priorOrder = namePreorder(before.hosts.size(), [&](auto i) -> std::string_view { return before.hosts[i].address; });
        auto oldDraws = expectedDraws;
        const auto &address = expanded[order[scaledDraw(expectedDraws, order.size())]].address;
        const auto &oldAddress = before.hosts[priorOrder[scaledDraw(oldDraws, priorOrder.size())]].address;
        require(address != oldAddress, "Fallback seed must distinguish the expanded and old location pools");
        const AccessLog log{state.date, address, " ", 1, 0, {"Accessed File", {}, {}}};
        expectedLogs.push_back({log, log});
    }

    auto proposal = session.prepareLiveWorldUpdate();
    require(state.sameWorld(before), "Transmission fallback published an uncommitted birth");
    const auto expected = proposal.state();
    const auto &computers = expected.companyWorld->computers;
    const auto oldCount = before.companyWorld->computers.size();
    const auto births = existingName ? 2u : 1u;
    require(computers.size() == oldCount + births && expected.randomSeed == expectedDraws.state() &&
                !expected.findComputer(authoredAddress)->running && before.plotInfectionAttempts == 0 &&
                expected.plotInfectionAttempts == births && expected.plotInfections->size() == births &&
                std::ranges::all_of(computers.begin() + oldCount, computers.end(), [&](const auto &computer) {
                    return computer.company == owner && computer.name == serviceName &&
                        computer.security.type == 2 && computer.revelationDate == expected.date &&
                        computer.revelationVersion == 1.25f && expected.findHost(computer.address) &&
                        std::ranges::find(*expected.plotInfections, computer.address) != expected.plotInfections->end();
                }), "Fallback births or their ambient update order differ from the selected name lookup");
    const auto *updatedSource = expected.findComputer(authoredAddress);
    require(updatedSource->logs && updatedSource->logs->entries() == expectedLogs,
            "The stopped source did not publish the expected paired log from the expanded locations");
    session.commitSecurity(proposal);
    require(state.sameWorld(expected), "Transmission fallback publication lost a world owner or changed its effects");
    const auto record = encodeSessionRecord(state, content);
    require(decodeSessionRecord(record, state.profile, content).sameWorld(state), "Transmission birth changed on save and reopen");
}
void verifyOpeningSchedule(const SessionState &state) {
    const auto start = GameDate::fromFields({2010, 3, 24, 0, 0, 0})->seconds();
    const auto nextMonth = GameDate::fromFields({2010, 4, 1, 1, 1, 1})->seconds();
    const std::vector<WorldEvent> expected{
        {.kind = WorldEventKind::Pack, .date = start, .sequence = 1,
         .pack = PackEvent{"hacker-elite", "company-growth", "", true}},
        {.kind = WorldEventKind::Pack, .date = start, .sequence = 2,
         .pack = PackEvent{"hacker-elite", "mission-generation", "", true}},
        {.kind = WorldEventKind::Pack, .date = start, .sequence = 3,
                 .pack = PackEvent{"hacker-elite", "security-reset", "", true}},
        {.kind = WorldEventKind::Pack, .date = start, .sequence = 4,
                 .pack = PackEvent{"hacker-elite", "mission-due-check", "", true}},
        {.kind = WorldEventKind::Pack, .date = start, .sequence = 6,
         .pack = PackEvent{"hacker-elite", "npc-dispatch", "", true}},
        {.kind = WorldEventKind::Pack, .date = start, .sequence = 8,
                 .pack = PackEvent{"hacker-elite", "offer-expiry", "", true}},
        {.kind = WorldEventKind::Pack, .date = start, .sequence = 9,
         .pack = PackEvent{"hacker-elite", "loan-interest", "", true}},
        {.kind = WorldEventKind::Pack, .date = nextMonth, .sequence = 5,
                 .pack = PackEvent{"hacker-elite", "recent-hack-check", "", true}},
        {.kind = WorldEventKind::Pack, .date = nextMonth, .sequence = 7,
         .pack = PackEvent{"hacker-elite", "membership-fee", "", true}},
    };
    require(state.date == start && state.loanInterestNext == start && state.worldSchedule &&
                state.worldSchedule->missionDueEnabled == true &&
                state.plotInfectionAttempts == 0,
            "The first save lost an opening notification deadline or insertion position");
    const auto &queue = *state.worldSchedule;
    auto ordinary = queue.events;
    std::erase_if(ordinary, [](const auto &event) { return event.plotScene().has_value(); });
    require(ordinary == expected && queue.pendingPlots.empty() && campaignEvent(state, {1, 2}).sequence == 10 &&
                queue.nextSequence == 11,
            "The opening campaign deadline overtook a notification identity");
}
void verifyAgentDirectoryBank(const SessionState &state) {
    const auto &address = state.initializedWorld->roles.at(InitializedComputerRole::UplinkInternal);
    const auto *host = state.findHost(address);
    const auto *bank = host && host->files ? &*host->files : nullptr;
    require(bank && bank->memory().size() == 100 && bank->entries().size() >= 10,
            "Internal Services lacks its initial directory bank");
    const auto *executable = bank->at(0);
    require(executable && executable->data == FileData{agentDirectoryProgram, 2, 2, 0, 0, 1, 10},
            "Internal Services directory executable has the wrong metadata");
    unsigned slot = 1;
    for (const auto part : {0, 1, 2, 3, 5, 6, 7, 8, 9}) {
        const auto *fragment = bank->at(slot++);
        require(fragment && fragment->data ==
                    FileData{"Uplink_Agent_Data " + std::to_string(part) + ".dat", 1, 5, 7, 0, 1, 0},
                "Internal Services directory fragments have the wrong order, size or encryption");
    }
    require(std::ranges::none_of(bank->entries(), [](const auto &entry) {
                return entry && entry->data.title == "Uplink_Agent_Data 4.dat";
            }), "Internal Services furnished the skipped directory fragment");
}

void verifyOpeningPlot(const SessionState &state, float version, std::uint32_t first, std::uint32_t last) {
    require(state.campaignProgramVersion("revelation") == version && state.campaignProgramVersion("faith") == 0.0f &&
                state.campaignState.get(baseCampaignOwner, campaignFactionKey) == 0 && state.plotPhase == PlotScene{0, 0} &&
                state.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) == 0 &&
                state.worldSchedule && state.worldSchedule->pendingPlots.empty(),
            "Startup lost a campaign program version or runnable scene");
    const auto &plot = campaignEvent(state, {1, 2});
    require(plot.date >= first && plot.date <= last &&
                (plot.date - first) % 3600 == 0 && plot.sequence < state.worldSchedule->nextSequence,
            "Startup lost the Act 1 scene 2 date or insertion identity");
}

bool recordedCampaignVisit(const SessionState &state) {
    return state.campaignState.get(baseCampaignOwner, campaignSiteVisitedKey).value_or(0) != 0;
}
void verifyPlotSiteVisit(const fs::path &root, const ContentSet &content, const OnboardingProfile &profile,
                        const Resources::Reader &reader, std::string_view qualifyingCompany) {
    const auto path = root / ("plot-site-visit-" + std::string(qualifyingCompany));
    fs::copy(root / "active", path, fs::copy_options::recursive);
    const SessionStorage storage(path);
    auto opening = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    auto &world = *game.state();
    world.bootComplete = true;
    require(!recordedCampaignVisit(world), "An older record inferred a campaign visit");

    const auto &computers = world.companyWorld->computers;
    const auto mainframe = std::ranges::find(computers, "ARC Central Mainframe", &SessionComputer::name);
    const auto terminal = std::ranges::find(computers, "Andromeda Access Terminal", &SessionComputer::name);
    require(mainframe != computers.end() && terminal != computers.end() && terminal->company == "ARC",
            "The startup world is missing ARC's private or public endpoint");
    const auto privateArc = mainframe->address;
    const auto arc = terminal->address;
    const auto uplink = world.initializedWorld->roles.at(InitializedComputerRole::UplinkInternal);
    const auto &ignored = qualifyingCompany == "ARC" ? uplink : arc;
    const auto &qualifying = qualifyingCompany == "ARC" ? arc : uplink;

    auto outside = game.prepareConnection({"127.0.0.1", ignored}, true, content);
    require(outside.connected() && outside.state() && !recordedCampaignVisit(*outside.state()),
            "An unrelated connection staged a campaign visit");
    game.commitConnection(outside);
    require(!recordedCampaignVisit(world), "An unrelated connection recorded a campaign visit");

    auto denied = game.prepareConnection({"127.0.0.1", privateArc}, true, content);
    require(denied.outcome() == ConnectionOutcome::Private && denied.state() && !recordedCampaignVisit(*denied.state()),
            "A refused direct dial to the ARC mainframe staged a visit");
    auto inside = game.prepareConnection({"127.0.0.1", qualifying}, true, content);
    require(inside.connected(), "The startup fixture could not dial the qualifying public endpoint");
    require(inside.state() && recordedCampaignVisit(*inside.state()) && !recordedCampaignVisit(world),
            "The qualifying dial did not stage the visit on its private candidate");
    game.commitConnection(inside);
    require(recordedCampaignVisit(world) && world.connected && world.route.back() == qualifying && !game.remotePrincipal(),
            "The qualifying visit required authentication or was lost on connection commit");

    auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(disconnect);
    require(recordedCampaignVisit(world) && !world.connected, "Disconnect erased the saved campaign visit");
    game.save(storage, content);
    const auto restored = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    require(restored.state()->sameWorld(world) && recordedCampaignVisit(*restored.state()),
            "A reopened session lost the recorded campaign visit");
}

void verifyFirstSaveCampaignHandoff(const fs::path &root, const fs::path &base, const IcuData &data,
                                    const SessionState &firstSave, Resources::Reader resources) {
    const auto providers = ContentSet::load({base, root / "boot-fixtures/opening-scene"}, &data);
    const auto path = root / "campaign-first-save";
    fs::copy(root / "active", path, fs::copy_options::recursive);
    const SessionStorage storage(path);
    const auto files = snapshot(path);
    const auto initial = campaignEvent(firstSave, {1, 2});
    auto opening = prepareSession(storage, providers, firstSave.profile, {}, {}, nullptr, resources);
    GameSession game;
    game.publish(opening, providers);
    auto &world = *game.state();
    const auto phaseOne = *initial.plotScene();
    const auto event = std::ranges::find(world.worldSchedule->events, initial.sequence, &WorldEvent::sequence);
    require(event != world.worldSchedule->events.end() && event->plotScene() == phaseOne && event->date == initial.date &&
                world.worldSchedule->pendingPlots.empty() && snapshot(path) == files,
            "Enabling the campaign provider changed the first save or moved its opening event");

    world.bootComplete = true;
    world.speed = 1;
    world.date = initial.date;
    world.worldNextUpdate = world.date - 1;
    auto atDeadline = game.prepareWorldUpdate();
    game.commitSecurity(atDeadline);
    require(game.state()->plotPhase == PlotScene{0, 0} && game.state()->plotAgents.empty() &&
                std::ranges::any_of(game.state()->worldSchedule->events, [&](const auto &entry) {
                    return entry.sequence == initial.sequence;
                }), "The restored campaign ran at its exact deadline");

    game.state()->date = initial.date + 1;
    game.state()->worldNextUpdate = initial.date;
    auto ready = game.prepareWorldUpdate();
    require(game.state()->plotAgents.empty(), "Preparing the opening scene changed live campaign state");
    game.commitSecurity(ready);
    const auto &stage = *game.state();
    const auto hasStory = [&](const SessionState &candidate, std::string_view key) {
        return candidate.news && std::ranges::any_of(*candidate.news, [&](const auto &story) {
            const auto *headline = std::get_if<SessionText>(&story.headline);
            return headline && headline->key == key;
        });
    };
    const auto role = stage.plotAgents.find("relay-auditor");
    require(stage.plotPhase == phaseOne && role != stage.plotAgents.end() &&
                hasStory(stage, "org.example.opening-scene:audit-headline"),
            "The live first scene omitted its role or news");
    const auto *auditor = stage.findPerson(role->second);
    const auto *home = auditor ? stage.findComputer(auditor->localHost) : nullptr;
    require(auditor && auditor->agent && home && home->layout == ComputerLayout::PlotPersonal &&
                home->passwordChallenge == SessionPasswordChallenge{"audit-code", 59},
            "The live first scene did not prepare the generated Agent's home");
    constexpr PlotScene report{32, 1};
    const auto successor = std::ranges::find(stage.worldSchedule->events, std::optional{report}, &WorldEvent::plotScene);
    require(successor != stage.worldSchedule->events.end() && successor->date == stage.date + 600,
            "The first scene did not schedule its follow-up");
    const auto deadline = successor->date;
    game.save(storage, providers);

    auto saved = prepareSession(storage, providers, firstSave.profile, {}, {}, nullptr, resources);
    require(saved.state()->sameWorld(*game.state()), "Reopening lost the campaign scene's saved changes");
    GameSession resumed;
    resumed.publish(saved, providers);
    resumed.state()->date = deadline + 1;
    resumed.state()->worldNextUpdate = deadline;
    auto finish = resumed.prepareWorldUpdate();
    resumed.commitSecurity(finish);
    require(resumed.state()->plotPhase == report &&
                hasStory(*resumed.state(), "org.example.opening-scene:report-headline"),
            "Reopening failed to dispatch the follow-up with the saved role");
    verifyPlotSiteVisit(root, providers, firstSave.profile, resources, "Uplink");
}

void verifyArunmorExpiry(const ContentSet &content, const SessionState &world, std::uint32_t objective,
                         std::uint32_t scene, std::uint32_t bulletin, std::string_view resolution, float gain, bool offered) {
    auto candidate = decodeSessionRecord(encodeSessionRecord(world, content), world.profile, content);
    selectPlotSceneDispatch(content, *candidate.worldSchedule);
    const auto expiry = campaignEvent(candidate, {4, scene});
    auto schedule = std::move(*candidate.worldSchedule);
    candidate.worldSchedule.reset();
    std::erase_if(schedule.events, [&](const auto &event) { return event.sequence != expiry.sequence; });
    require(schedule.detachDue(expiry.date).empty(), "Arunmor expiry was due at equality");
    candidate.date = expiry.date + 1;
    const auto events = schedule.detachDue(candidate.date);
    require(events == std::vector{expiry}, "The Arunmor expiry fixture lost its scheduled event");
    const auto sequence = schedule.nextSequence;
    (void)runPlotScene(content, candidate, schedule, {4, scene}, {});
    auto expectedBoard = *world.missionBoard;
    const auto first = std::ranges::find_if(expectedBoard.offers, [=](const auto &row) {
        return row.mission.specialMission == objective;
    });
    if (first != expectedBoard.offers.end()) expectedBoard.offers.erase(first);
    require(candidate.plotPhase == PlotScene{4, scene} && candidate.missionBoard == expectedBoard &&
                candidate.account == world.account && candidate.missions == world.missions &&
                candidate.progress == world.progress && candidate.messages == world.messages,
            "Arunmor expiry changed an assignment, paid a reward or lost the expired offer");
    SessionRandom random(world.randomSeed);
    auto expectedFaith = world.campaignProgramVersion("faith");
    require(expectedFaith.has_value(), "The Arunmor expiry fixture has no Faith history");
    const auto pending = world.worldSchedule->pendingPlots;
    if (offered) {
        const auto followup = candidate.date + 3600 * scaledCampaignDraw(random, 6);
        require(candidate.campaignState.get(baseCampaignOwner, resolution) == 1 && schedule.events.size() == 1 &&
                    schedule.events.front().plotScene() == PlotScene{4, bulletin} && schedule.events.front().date == followup &&
                    schedule.events.front().sequence == sequence && schedule.pendingPlots == pending,
                "A board expiry did not record the separate resolution flag and follow-up");
        *expectedFaith += gain;
    } else {
        require(candidate.campaignState == world.campaignState && schedule.events.empty() && schedule.pendingPlots == pending,
                "A previously accepted assignment advanced Faith at board expiry");
    }
    require(candidate.campaignProgramVersion("faith") == expectedFaith && candidate.randomSeed == random.state(),
            "Arunmor expiry changed Faith or the deadline draw without a removed offer");
}

SessionState repeatArunmorOffer(const ContentSet &content, SessionState candidate, std::uint32_t objective,
                                std::uint32_t successor, std::uint32_t expiry) {
    candidate.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
    auto schedule = std::move(*candidate.worldSchedule);
    candidate.worldSchedule.reset();
    (void)schedule.detachDue(candidate.date);
    const auto sequence = schedule.nextSequence;
    for (int i = 0; i < 2; ++i)
        (void)runPlotScene(content, candidate, schedule, {4, objective}, {});
    std::vector<const SessionMissionOffer *> offers;
    for (const auto &row : candidate.missionBoard->offers)
        if (row.mission.specialMission == objective) offers.push_back(&row);
    require(offers.size() == 2 && offers[0]->date == candidate.date && offers[1]->date == candidate.date &&
                offers[0]->mission.id < offers[1]->mission.id && offers[0]->mission.codes != offers[1]->mission.codes,
            "Repeated Arunmor issue did not keep both offers ordered with separate grants");
    for (const auto scene : {successor, expiry}) {
        require(std::ranges::count_if(schedule.events, [=](const auto &event) {
                    return event.sequence >= sequence && event.plotScene() == PlotScene{4, scene};
                }) == 2, "Repeated Arunmor issue lost one of its successors");
    }
    candidate.worldSchedule = std::move(schedule);
    auto reopened = decodeSessionRecord(encodeSessionRecord(candidate, content), candidate.profile, content);
    require(reopened.sameWorld(candidate), "The repeated Arunmor issues changed on reopen");
    return reopened;
}

void verifyActSixReportOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                             const SessionState &checkpoint, PlotScene scene);

void verifyRevelationAftermath(const ContentSet &content, SessionState candidate, WorldSchedule schedule,
                                PlotScene scene, std::string_view outcome, const Resources::Reader *reader = nullptr) {
    candidate.worldSchedule = std::move(schedule);
    const auto reopen = [&](const SessionState &state) {
        return decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content);
    };
    auto saved = reopen(candidate);
    const auto verifyReport = [&](PlotScene report, std::string article, int waitDays, PlotScene successor) {
        if (reader && report.act == 6)
            verifyActSixReportOrdinaryNotifications(content, *reader, saved, report);
        selectPlotSceneDispatch(content, *saved.worldSchedule);
        const auto deadline = campaignEvent(saved, report);
        auto due = std::move(*saved.worldSchedule);
        saved.worldSchedule.reset();
        auto dispatch = due;
        std::erase_if(dispatch.events, [&](const auto &event) { return event.sequence != deadline.sequence; });
        require(dispatch.detachDue(deadline.date).empty(), "The Revelation report ran at an equal-date tick");
        saved.date = deadline.date + 1;
        require(dispatch.detachDue(saved.date) == std::vector{deadline}, "The saved Revelation report was not admitted");
        std::erase_if(due.events, [&](const auto &event) { return event.sequence == deadline.sequence; });

        auto expected = saved;
        expected.worldSchedule = due;
        expected.plotPhase = report;
        constexpr auto producer = "hacker-elite:world.plot-scene";
        expected.news->insert(expected.news->begin(), SessionNews{saved.date, 0, {}, {},
            SessionText{producer, article + "-headline", {}},
            SessionNewsText{SessionText{producer, article + "-details", {}}}});
        SessionRandom random(saved.randomSeed);
        if (waitDays > 0)
            expected.worldSchedule->insertPlotScene(saved.date + waitDays * 86400 + 3600 * scaledCampaignDraw(random, 12), successor);
        expected.randomSeed = random.state();

        (void)runPlotScene(content, saved, due, report, {});
        saved.worldSchedule = std::move(due);
        require(saved.sameWorld(expected), "The Revelation report changed its article, successor or unrelated world state");
        auto reopened = reopen(saved);
        require(reopened.sameWorld(saved), "The Revelation report or its deadline changed on reopen");
        saved = std::move(reopened);
    };
    verifyReport(scene, "hacker-elite:plot.revelation-launch." + std::string(outcome), 2, {6, 1});
    const std::string prefix = "hacker-elite:plot.revelation-investigation.";
    verifyReport({6, 1}, prefix + "statement", 7, {6, 2});
    verifyReport({6, 2}, prefix + "verdict", 4, {6, 3});
    verifyReport({6, 3}, prefix + "retrospective", 0, {});
}

void verifyArcDefeatFromLaunch(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                               const WorldEvent &deadline, const std::optional<WorldEvent> &laterDeadline) {
    auto &world = *game.state();
    auto outbreak = campaignEvent(world, {5, 5});
    unsigned outbreakTicks = 0;
    while (outbreak.date < deadline.date) {
        world.date = std::max(world.date, outbreak.date + 1);
        world.worldNextUpdate = world.date - 1;
        const auto nextSequence = world.worldSchedule->nextSequence;
        auto tick = game.prepareWorldUpdate();
        game.commitSecurity(tick);
        const auto &events = world.worldSchedule->events;
        require(world.plotPhase == PlotScene{5, 5} && !world.obituary && !world.plotVictory &&
                    campaignEvent(world, {5, 6}) == deadline && (!laterDeadline || std::ranges::find(events, *laterDeadline) != events.end()) &&
                    std::ranges::any_of(events, [&](const auto &event) {
                        return event.plotScene() == PlotScene{5, 5} && event.sequence >= nextSequence &&
                            event.date >= world.date + 60;
                    }),
                "A recurring outbreak changed a deadline or lost its successor");
        outbreak = campaignEvent(world, {5, 5});
        ++outbreakTicks;
    }
    require(outbreakTicks > 0, "The generated ARC launch did not exercise a recurring outbreak");

    world.date = deadline.date;
    world.worldNextUpdate = world.date - 1;
    auto equal = game.prepareWorldUpdate();
    game.commitSecurity(equal);
    require(!world.obituary && campaignEvent(world, {5, 6}) == deadline,
            "The generated campaign ended at the equal-date tick");

    ++world.date;
    world.worldNextUpdate = deadline.date;
    const auto before = world;
    auto ending = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The generated defeat published before the checked save");
    (void)game.completeTerminal(ending, storage, content);
    require(world.plotPhase == PlotScene{5, 6} && world.obituary &&
                world.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) == 1 &&
                world.obituary->reason.key == "hacker-elite:plot.revelation-deadline.arc-defeat" &&
                world.speed == 0 && !world.plotVictory && world.account.balance == before.account.balance &&
                world.missions == before.missions &&
                (laterDeadline ? campaignEvent(world, {5, 6}) == *laterDeadline :
                    std::ranges::none_of(world.worldSchedule->events, [](const auto &event) { return event.plotScene() == PlotScene{5, 6}; })),
            "The generated defeat lost its terminal outcome or settled the unfinished assignment");
    const auto saved = storage.load(world.profile, content);
    require(saved && saved->state.sameWorld(world), "The generated defeat report changed on reopen");
    auto terminal = prepareTerminalSession(storage, content, world.profile);
    require(terminal && terminal->obituary() == world.obituary && terminal->generation() == world.generation,
            "The generated defeat terminal opening changed its frozen report or generation");
    terminal->verifyCurrent(content);
}

void verifyPairedUnalignedAftermath(const ContentSet &content, const Resources::Reader &reader, SessionState checkpoint,
                                   const std::vector<SessionMission> &ordinary, const std::vector<SessionMission> &secondAssignments);

void verifyLaunchAtInfiltrationExpiry(const ContentSet &content, const Resources::Reader &reader, SessionState fixture) {
    constexpr PlotScene expiry{4, 15}, launch{5, 2};
    std::erase_if(fixture.missionBoard->offers, [](const auto &row) { return row.mission.specialMission == 3; });
    fixture.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
    auto queue = std::move(*fixture.worldSchedule);
    fixture.worldSchedule.reset();
    (void)runPlotScene(content, fixture, queue, {4, 3}, {});
    const auto offer = std::ranges::find_if(fixture.missionBoard->offers, [](const auto &row) { return row.mission.specialMission == 3; });
    require(offer != fixture.missionBoard->offers.end(), "The launch tie needs an Infiltration board offer");
    const auto offerId = offer->mission.id;
    std::erase_if(queue.events, [](const auto &event) { return event.plotScene().has_value(); });
    queue.pendingPlots.clear();
    fixture.worldSchedule = std::move(queue);
    isolateComputerActivity(fixture);
    fixture.campaignState.set(baseCampaignOwner, campaignFactionKey, -1);
    fixture.setCampaignProgramVersion("faith", 2.5f);
    fixture.setCampaignProgramVersion("revelation", 2.5f);
    fixture.speed = 2;
    const auto due = fixture.date;

    for (const bool expiryFirst : {true, false}) {
        auto branch = fixture;
        branch.worldSchedule->insertPlotScene(due, expiryFirst ? expiry : launch);
        branch.worldSchedule->insertPlotScene(due, expiryFirst ? launch : expiry);
        const auto storage = saveCampaignBranch(content, branch, expiryFirst ? "expiry-before-arc-launch" : "arc-launch-before-expiry");
        auto opening = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opening, content);
        auto &state = *game.state();
        require(state.sameWorld(branch), "Reopening changed the tied launch and expiry order");
        auto equal = game.prepareWorldUpdate();
        const auto &atEquality = equal.state();
        require(atEquality.worldSchedule == state.worldSchedule && atEquality.plotPhase == state.plotPhase,
                "The launch or expiry ran at deadline equality");
        game.commitSecurity(equal);

        state.date = due + 1;
        state.worldNextUpdate = due;
        const auto before = state;
        auto expected = *before.worldSchedule;
        const auto events = expected.detachDue(before.date);
        require(events.size() == 2 && events.front().plotScene() == (expiryFirst ? expiry : launch) &&
                    events.back().plotScene() == (expiryFirst ? launch : expiry), "The launch tie lost its queued order");
        SessionRandom random(prepareComputerActivity(content, before, before.randomSeed).randomSeed());
        const auto bulletin = before.date + 3600 * scaledCampaignDraw(random, 6);
        if (expiryFirst) expected.insertPlotScene(bulletin, {4, 6});
        expected.insertPlotScene(before.date + (expiryFirst ? 60 : 180), {5, 5});
        expected.insertPlotScene(before.date + 900, {5, 6});
        if (!expiryFirst) expected.insertPlotScene(bulletin, {4, 6});

        auto updated = game.prepareLiveWorldUpdate();
        require(state.sameWorld(before), "The launch tie published before commit");
        game.commitSecurity(updated);
        require(state.worldSchedule == expected && state.plotPhase == (expiryFirst ? launch : expiry) &&
                    state.randomSeed == random.state() && state.campaignProgramVersion("faith") == 4.5f &&
                    state.campaignState.get(baseCampaignOwner, "infiltration-resolved") == 1,
                "The launch tie used the wrong Faith, draw or deadline order");
        require(std::ranges::none_of(state.missionBoard->offers, [&](const auto &row) { return row.mission.id == offerId; }) &&
                    state.missions.back().specialMission == 9 && state.messages.size() == before.messages.size() + 2 &&
                    state.messages[before.messages.size()].attachment &&
                    state.messages[before.messages.size()].attachment->title == "Revelation_Tracker" &&
                    state.messages.back().attachment && state.messages.back().attachment->title == "Revelation" &&
                    state.account == before.account && state.progress == before.progress && state.speed == 1,
                "The launch tie lost the expired offer, GrandTour handoff or saved rewards");
        game.save(storage, content);
        auto reopened = prepareSession(storage, content, state.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(state), "The tied launch and expiry outcome changed on reopen");
    }
}

void verifyActFiveLaunch(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                         const Resources::Reader &reader) {
    auto &world = *game.state();
    verifyLaunchAtInfiltrationExpiry(content, reader, world);
    const auto deadline = campaignEvent(world, {5, 2});
    world.date = deadline.date;
    world.worldNextUpdate = world.date - 1;
    auto equal = game.prepareWorldUpdate();
    game.commitSecurity(equal);
    require(campaignEvent(world, {5, 2}) == deadline, "The Revelation launch ran at its equal-date tick");
    ++world.date;
    world.worldNextUpdate = deadline.date;
    const auto source = std::ranges::find(world.companyWorld->computers, "Arunmor File Server", &SessionComputer::name);
    require(source != world.companyWorld->computers.end(), "The Act 5 fixture lacks the Arunmor File Server");
    const auto server = source->address;
    const auto assignment = [](const SessionState &state, unsigned objective) -> const SessionMission & {
        const auto found = std::ranges::find(state.missions, std::optional<std::uint32_t>{objective}, &SessionMission::specialMission);
        require(found != state.missions.end(), "The Revelation launch lost its endgame assignment");
        return *found;
    };
    const auto deadlines = [](const WorldSchedule &schedule, std::uint32_t date, auto sequence, unsigned scene) {
        return std::ranges::any_of(schedule.events, [&](const auto &row) {
            return row.plotScene() == PlotScene{5, scene} && row.date == date && row.sequence == sequence;
        });
    };
    const auto run = [&](SessionState &candidate) {
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        std::erase_if(schedule.events, [&](const auto &event) { return event.sequence == deadline.sequence; });
        auto effects = runPlotScene(content, candidate, schedule, {5, 2}, {});
        require(candidate.plotPhase == PlotScene{5, 2}, "The launch did not set Act 5 scene 2");
        return std::pair{std::move(schedule), std::move(effects)};
    };
    const auto tracker = FileData{"Revelation_Tracker", 2, 3, 0, 0, 1.0f, 10};
    const auto checkArc = [&](const SessionState &state, const SessionState &before) {
        require(!state.missions.empty(), "The ARC launch did not issue an assignment");
        const auto &mission = state.missions.back();
        const auto version = *state.campaignProgramVersion("revelation");
        const auto payload = FileData{"Revelation", 2, 3, 0, 0, version, 10};
        require(mission.specialMission == 9 && mission.id >= before.missionBoard->nextMissionId,
                "The ARC launch did not append a new GrandTour assignment");
        require(mission.contact == "internal@ARC.net" && mission.difficulty == 20 && mission.payment == 50000 &&
                    mission.links.empty() && mission.codes.empty() &&
                    mission.details.arguments == MessageArguments{{"player", state.profile.registration.name}, {"contact", mission.contact}},
                "GrandTour lost its assignment terms or briefing");
        require(state.speed == 1 && state.plotInfections == before.plotInfections,
                "The ARC launch did not select normal speed or changed the active infections");
        const auto first = std::ranges::find_if(state.messages, [&](const auto &message) {
            return message.sender == mission.contact && message.attachment == tracker && message.id >= before.mail->nextMessageId;
        });
        const auto second = std::ranges::find_if(state.messages, [&](const auto &message) {
            return message.sender == mission.contact && message.attachment == payload && message.id >= before.mail->nextMessageId;
        });
        require(first != state.messages.end() && second != state.messages.end() && first + 1 == second && first->id < second->id,
                "ARC did not deliver adjacent tracker and versioned executable messages in ID order");
        require(state.messages.size() == before.messages.size() + 2 &&
                    std::equal(before.messages.begin(), before.messages.end(), state.messages.begin()),
                "ARC launch changed existing mail");
    };

    auto neutral = world;
    neutral.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
    neutral.speed = 3;
    std::vector<std::uint32_t> expired;
    for (const unsigned objective : {1, 2, 3, 6, 7, 8}) {
        SessionMission mission;
        mission.id = static_cast<std::uint32_t>(neutral.missionBoard->nextMissionId++);
        mission.specialMission = objective;
        expired.push_back(mission.id);
        neutral.progress->completedObjectives.erase(objective);
        neutral.missions.push_back(std::move(mission));
    }
    const auto [neutralQueue, neutralEffects] = run(neutral);
    SessionRandom neutralRandom(world.randomSeed);
    const auto neutralDeadline = world.date + 3600 * scaledCampaignDraw(neutralRandom, 2);
    const auto sequence = world.worldSchedule->nextSequence;
    require(neutralEffects.expiredSpecialAssignments == expired && neutral.missions == world.missions &&
                neutral.missionBoard->offers == world.missionBoard->offers && neutral.messages == world.messages &&
                neutral.account == world.account && neutral.speed == 3 && neutral.randomSeed == neutralRandom.state() &&
                std::ranges::any_of(neutralQueue.events, [&](const auto &event) {
                    return event.plotScene() == PlotScene{5, 4} && event.date == neutralDeadline && event.sequence == sequence;
                }) && neutralQueue.nextSequence == sequence + 1,
            "The neutral launch did not retire only the six active objectives before its sole successor");

    verifyRevelationAftermath(content, std::move(neutral), neutralQueue, {5, 4}, "outbreak");
    auto contained = world;
    auto containmentQueue = std::move(*contained.worldSchedule);
    std::erase_if(containmentQueue.events, [&](const auto &event) { return event.sequence == deadline.sequence; });
    containmentQueue.insertPlotScene(contained.date + 3 * 3600, {5, 3});
    verifyRevelationAftermath(content, std::move(contained), std::move(containmentQueue), {5, 3}, "contained");

    struct GatewayHandoff {
        std::vector<std::pair<int, int>> holes;
        std::optional<int> trackerOffset;
        std::optional<int> payloadOffset;
    };
    const auto capacity = static_cast<int>(world.gateway.memory);
    const std::array handoffs{
        GatewayHandoff{{}, {}, {}},
        GatewayHandoff{{{capacity - 3, 3}}, capacity - 3, {}},
        GatewayHandoff{{{capacity - 6, 6}}, capacity - 6, capacity - 3},
        GatewayHandoff{{{0, 2}, {5, 2}, {10, 2}}, {}, {}},
        GatewayHandoff{{{3, 3}, {9, 3}}, 3, 9},
    };
    for (const auto &handoff : handoffs) {
        auto arc = world;
        arc.setCampaignProgramVersion("faith", 6.75f);
        arc.setCampaignProgramVersion("revelation", 2.5f);
        arc.speed = 2;
        arc.gateway.files = FileBank(arc.gateway.memory);
        int cursor = 0;
        for (const auto &[start, length] : handoff.holes) {
            if (cursor < start)
                require(arc.gateway.files.insert({"Existing file", 0, start - cursor}, cursor).has_value(),
                        "Could not place a blocker between free runs");
            cursor = start + length;
        }
        if (cursor < capacity)
            require(arc.gateway.files.insert({"Existing file", 0, capacity - cursor}, cursor).has_value(),
                    "Could not fill the trailing space after the free runs");

        auto expected = arc.gateway.files;
        if (handoff.trackerOffset)
            require(expected.insert(tracker, *handoff.trackerOffset).has_value(), "Could not place the expected tracker");
        if (handoff.payloadOffset)
            require(expected.insert({"Revelation", 2, 3, 0, 0, 2.5f, 10}, *handoff.payloadOffset).has_value(),
                    "Could not place the expected payload");

        const auto [arcQueue, arcEffects] = run(arc);
        checkArc(arc, world);
        require(arc.gateway.files == expected && arc.gateway.memory == world.gateway.memory,
                "The ARC gateway handoff lost first-fit order or changed the bank after failed placement");
        require(arc.randomSeed == world.randomSeed && deadlines(arcQueue, world.date - 60, sequence, 5) &&
                    deadlines(arcQueue, world.date + 900, sequence + 1, 6) && arcQueue.nextSequence == sequence + 2,
                "GrandTour did not truncate the signed version-scaled delay or preserve the independent deadline");

        arc.worldSchedule = arcQueue;
        auto saved = decodeSessionRecord(encodeSessionRecord(arc, content), arc.profile, content);
        selectPlotSceneDispatch(content, *saved.worldSchedule);
        require(saved.sameWorld(arc), "The GrandTour handoff changed gateway memory, mail or deadlines on reopen");
    }

    std::vector<std::string> targets;
    for (const auto &site : world.companyWorld->computers)
        if (site.address != server && site.security.type == 2 && site.company != "Government" && site.running &&
            site.revelationVersion == 0.0f && site.logs && world.findHost(site.address)->files &&
            !world.findHost(site.address)->files->formatted() && world.findHost(site.address)->targetable == true) {
            targets.push_back(site.address);
            if (targets.size() == 3) break;
        }
    require(targets.size() == 3, "The launch fixture lacks three clean seeding targets");
    const auto &launchComputers = world.companyWorld->computers;
    const auto launchOrder = namePreorder(launchComputers.size(), [&](auto i) -> std::string_view {
        return launchComputers[i].name;
    });
    for (const auto [version, capacity] : {std::pair{1.0f, 0}, std::pair{2.5f, 0},
                                           std::pair{3.0f, 2}, std::pair{3.0f, 3}, std::pair{3.0f, 6}}) {
        auto candidate = world;
        candidate.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);
        candidate.setCampaignProgramVersion("faith", 2.0f);
        candidate.setCampaignProgramVersion("revelation", version);
        candidate.plotInfectionAttempts = 1;
        candidate.speed = 3;
        const bool immediate = version <= 1.0f;
        const auto eligible = immediate ? std::span(targets) : std::span(targets).first(1);
        for (auto &host : candidate.hosts) host.targetable = std::ranges::find(eligible, host.address) != eligible.end();
        auto delivery = std::ranges::find(candidate.hosts, server, &SessionHost::address);
        if (capacity) delivery->files = FileBank(capacity);
        require(delivery->files->insert({"Earlier upload", 1, 1}).has_value(), "Could not stage a File Server to format");
        auto expectedPrograms = *delivery->files;
        expectedPrograms.format();
        if (!capacity || capacity >= 3)
            require(expectedPrograms.insert(tracker, 0).has_value(), "Could not stage the expected CounterAttack tracker");
        if (!capacity || capacity >= 6)
            require(expectedPrograms.insert({"Faith", 2, 3, 0, 0, 2.0f, 10}, 3).has_value(),
                    "Could not stage the expected CounterAttack payload");
        std::ranges::find(candidate.companyWorld->computers, server, &SessionComputer::address)->running = false;
        const auto [queue, effects] = run(candidate);
        SessionRandom draws(world.randomSeed);
        std::string login = "tempaaaa";
        for (auto i = login.size(); i-- > 4;) login[i] = static_cast<char>('a' + scaledCampaignDraw(draws, 26));
        std::vector<std::string> pool;
        for (auto position : launchOrder)
            if (const auto &address = launchComputers[position].address;
                std::ranges::find(eligible, address) != eligible.end())
                pool.push_back(address);
        auto expectedInfections = world.plotInfections.value_or(std::vector<std::string>{});
        for (int i = 0; i < 3; ++i) {
            const auto position = static_cast<std::size_t>(double(draws.draw(0, INT32_MAX)) / 0x1p31 * pool.size());
            const auto &address = pool[position];
            if (std::ranges::find(expectedInfections, address) == expectedInfections.end())
                expectedInfections.push_back(address);
            if (immediate) pool.erase(pool.begin() + position);
        }
        const auto &mission = assignment(candidate, 4);
        const auto &programs = *candidate.findHost(server)->files;
        const auto *account = candidate.findComputer(server)->records.first("Name", login);
        require(mission.contact == "internal@Arunmor.net" && mission.payment == 50000 && mission.difficulty == 20 && !mission.contactTerms &&
                    mission.links == std::vector{server} && mission.codes == std::vector{SessionCode{server, userIdAccessCode(login, "faithinchaos")}} &&
                    mission.details.arguments == MessageArguments{{"address", server}, {"login", login},
                        {"password", "faithinchaos"}, {"contact", mission.contact}} &&
                    effects.playerGrants && account && account->field("Security") && *account->field("Security") == "3" &&
                    !candidate.findComputer(server)->running && programs == expectedPrograms && candidate.speed == 1,
                "CounterAttack lost its formatted server, equipment, login or assignment");
        for (const auto &address : eligible) {
            const auto *site = candidate.findComputer(address);
            require(site->revelationVersion == version && site->revelationDate == candidate.date && site->running != immediate &&
                        candidate.findHost(address)->files->formatted() == immediate &&
                        (!immediate || site->logs->entries().empty()),
                    "A seeded site lost the version threshold for immediate effects");
        }
        const auto stories = std::ranges::count_if(*candidate.news, [&](const auto &story) {
            if (story.type != 6 || story.date != candidate.date || std::ranges::find(eligible, story.data1) == eligible.end())
                return false;
            const auto *site = candidate.findComputer(story.data1);
            const auto &headline = std::get<SessionText>(story.headline);
            const auto *details = story.details ? std::get_if<SessionText>(&*story.details) : nullptr;
            require(headline.key == "hacker-elite:plot.launch.headline.company.first" &&
                        headline.arguments == MessageArguments{{"company", site->company}} &&
                        details && details->key == "hacker-elite:plot.launch.details.partial" &&
                        details->arguments == MessageArguments{{"company", site->company}, {"computer", site->name}},
                    "CounterAttack seed did not report damage to the named site and its neighbors");
            return true;
        });
        const auto delay = immediate ? 240u : 120u;
        require(candidate.plotInfections == expectedInfections &&
                    stories == (immediate ? 3 : 0) && candidate.plotInfectionAttempts == 1 &&
                    candidate.randomSeed == draws.state() && deadlines(queue, world.date + delay, sequence, 5) &&
                    deadlines(queue, world.date + 600, sequence + 1, 6) && queue.nextSequence == sequence + 2,
                "CounterAttack changed seeding attempts, news, draws or independent deadlines");

        if (capacity) {
            candidate.worldSchedule = queue;
            auto saved = decodeSessionRecord(encodeSessionRecord(candidate, content), candidate.profile, content);
            selectPlotSceneDispatch(content, *saved.worldSchedule);
            require(saved.sameWorld(candidate), "The capacity-limited CounterAttack grant or bank changed on reopen");
            continue;
        }

        if (!immediate) {
            for (const bool repeatLogin : {false, true}) {
                auto paired = candidate;
                paired.worldSchedule = queue;
                paired = decodeSessionRecord(encodeSessionRecord(paired, content), paired.profile, content);
                auto pairedQueue = std::move(*paired.worldSchedule);
                paired.worldSchedule.reset();
                const auto upload = std::ranges::find(paired.hosts, server, &SessionHost::address)->files->insert({"Uploaded after launch", 1, 1});
                require(upload.has_value(), "Could not stage an upload between Arunmor launches");

                paired.date += 30;
                std::string nextLogin = "tempaaaa";
                if (repeatLogin) paired.randomSeed = world.randomSeed;
                SessionRandom nextDraws(paired.randomSeed);
                for (auto i = nextLogin.size(); i-- > 4;) nextLogin[i] = static_cast<char>('a' + scaledCampaignDraw(nextDraws, 26));
                for (int i = 0; i < 3; ++i) (void)nextDraws.draw(0, 0);
                require((nextLogin == login) == repeatLogin, "The paired Arunmor fixture drew an unexpected login");
                const auto pairedEffects = runPlotScene(content, paired, pairedQueue, {5, 2}, {});
                const auto &repeat = paired.missions.back();
                const SessionCode repeatGrant{server, userIdAccessCode(nextLogin, "faithinchaos")};
                const auto &records = paired.findComputer(server)->records;
                const auto &replaced = *paired.findHost(server)->files;
                const auto loginCount = std::ranges::count_if(records.entries(), [&](const auto &row) {
                    const auto *name = row.field("Name");
                    return name && *name == nextLogin;
                });
                require(loginCount == (repeatLogin ? 2 : 1),
                        "The second Arunmor launch did not append a separate credential record");
                require(paired.missions.size() == candidate.missions.size() + 1 && assignment(paired, 4) == mission &&
                            repeat.specialMission == 4 && repeat.id != mission.id && repeat.links == mission.links &&
                            repeat.codes == std::vector{repeatGrant} &&
                            repeat.details.arguments == MessageArguments{{"address", server}, {"login", nextLogin},
                                {"password", "faithinchaos"}, {"contact", mission.contact}} &&
                            records.first("Name", login) && records.first("Name", nextLogin) &&
                            std::ranges::find(paired.codes, mission.codes.front()) != paired.codes.end() &&
                            std::ranges::find(paired.codes, repeatGrant) != paired.codes.end() && pairedEffects.playerGrants &&
                            replaced.formatted() && replaced.atMemory(0) && replaced.atMemory(0)->data == tracker &&
                            replaced.atMemory(3) && replaced.atMemory(3)->data == FileData{"Faith", 2, 3, 0, 0, 2.0f, 10} &&
                            !replaced.atMemory(6),
                        "The second Arunmor launch replaced a grant or failed to replace the server files");
                require(paired.plotInfections == candidate.plotInfections && paired.plotInfectionAttempts == 1 &&
                            paired.randomSeed == nextDraws.state() &&
                            deadlines(pairedQueue, world.date + delay, sequence, 5) &&
                            deadlines(pairedQueue, world.date + 600, sequence + 1, 6) &&
                            deadlines(pairedQueue, paired.date + delay, queue.nextSequence, 5) &&
                            deadlines(pairedQueue, paired.date + 600, queue.nextSequence + 1, 6),
                        "The second Arunmor launch changed the first deadlines or skipped its own seeding draws");
                paired.worldSchedule = std::move(pairedQueue);
                require(decodeSessionRecord(encodeSessionRecord(paired, content), paired.profile, content).sameWorld(paired),
                        "The paired Arunmor grants, files or deadlines changed after reopening");
            }
        }

        auto continued = queue;
        const auto tick = std::ranges::find(continued.events, std::optional{PlotScene{5, 5}}, &WorldEvent::plotScene);
        candidate.date = tick->date + 1;
        continued.events.erase(tick);
        const auto &target = targets.back();
        if (immediate) {
            auto site = std::ranges::find(candidate.companyWorld->computers, target, &SessionComputer::address);
            site->running = true;
        }
        for (auto &host : candidate.hosts) host.targetable = host.address == target;
        auto expected = candidate;
        if (!immediate) {
            auto site = std::ranges::find(expected.companyWorld->computers, target, &SessionComputer::address);
            site->revelationVersion = version;
            site->revelationDate = expected.date;
            expected.plotInfections->push_back(target);
        }
        const auto nextSequence = continued.nextSequence;
        (void)draws.draw(0, 0);
        expected.randomSeed = draws.state();
        expected.plotPhase = PlotScene{5, 5};
        (void)runPlotScene(content, candidate, continued, {5, 5}, {});
        require(candidate.sameWorld(expected) &&
                    deadlines(continued, candidate.date + delay, nextSequence, 5) &&
                    continued.nextSequence == nextSequence + 1 && continued.pendingPlots == queue.pendingPlots,
                "The Arunmor outbreak tick did not make one uncounted launch and queue one repeat");
    }

    const auto earlierMissions = world.missions;
    const auto launchPhase = world.plotPhase;
    const CompanyWorldSource issueSource{[&] { return loadSessionMask(content, reader, world.profile.gateway.defcon); },
        [&](std::string_view key) { return reader.read(key); }};
    WorldSchedule issuedDeadlines;
    std::vector<SessionMission> secondActFourAssignments;
    for (int round = 0; round < 2; ++round) {
        for (const auto [scene, objective] : {std::pair{7u, 6u}, std::pair{8u, 7u}, std::pair{9u, 8u}}) {
            const auto count = world.missions.size();
            (void)runPlotScene(content, world, issuedDeadlines, {4, scene}, issueSource);
            require(world.missions.size() == count + 1 && world.missions.back().specialMission == objective,
                    "The launch fixture failed to issue both Act 4 assignments");
            if (round == 1) secondActFourAssignments.push_back(world.missions.back());
        }
    }
    verifyPairedUnalignedAftermath(content, reader, world, earlierMissions, secondActFourAssignments);
    world.plotPhase = launchPhase;
    world.speed = 3;
    const auto repeatDate = deadline.date + 30;
    world.worldSchedule->insertPlotScene(repeatDate, {5, 2});
    world.gateway.files = FileBank(world.gateway.memory);
    const auto occupied = static_cast<int>(world.gateway.memory) - 9;
    require(occupied > 0 && world.gateway.files.insert({"Fixture data", 1, occupied}, 0),
            "Could not leave 9 Gq for both ARC launches");
    game.save(storage, content);
    auto staged = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(staged.state()->sameWorld(world), "The paired Act 4 assignments changed before launch");
    game.publish(staged, content);

    auto &launchWorld = *game.state();
    const auto before = launchWorld;
    auto launched = game.prepareWorldUpdate();
    require(launchWorld.sameWorld(before), "The launch published before world commit");
    game.commitSecurity(launched);
    checkArc(launchWorld, before);
    require(launchWorld.plotPhase == PlotScene{5, 2} &&
                std::ranges::count_if(launchWorld.worldSchedule->events, [](const auto &row) {
                    return row.plotScene() == PlotScene{5, 5} || row.plotScene() == PlotScene{5, 6};
                }) == 2,
            "The live launch failed to save both independent successors");
    const auto firstAssignment = launchWorld.missions.back();
    auto afterFirstLaunch = earlierMissions;
    afterFirstLaunch.insert(afterFirstLaunch.end(), secondActFourAssignments.begin(), secondActFourAssignments.end());
    afterFirstLaunch.push_back(firstAssignment);
    require(launchWorld.missions == afterFirstLaunch && launchWorld.progress == before.progress && launchWorld.account == before.account &&
                launchWorld.links == before.links && launchWorld.codes == before.codes &&
                launchWorld.messages.size() == before.messages.size() + 2,
            "The first launch did not retire only the first Darwin, Jury and ShinyHammer assignments");
    const auto firstOutbreak = campaignEvent(launchWorld, {5, 5});
    const auto firstDefeat = campaignEvent(launchWorld, {5, 6});
    require(firstOutbreak.date > repeatDate && firstDefeat.date == launchWorld.date + 900,
            "The first launch did not leave time for the second launch before its successors");
    game.save(storage, content);
    auto saved = prepareSession(storage, content, launchWorld.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(launchWorld), "The saved launch, equipment or deadlines changed after reopening");
    game.publish(saved, content);

    auto &reopened = *game.state();
    reopened.date = repeatDate;
    reopened.worldNextUpdate = repeatDate - 1;
    auto repeatEqual = game.prepareWorldUpdate();
    game.commitSecurity(repeatEqual);
    const auto beforeRepeat = reopened;
    require(campaignEvent(reopened, {5, 2}).date == repeatDate &&
                beforeRepeat.missions == afterFirstLaunch,
            "The second launch ran at its equal-date tick");
    ++reopened.date;
    reopened.worldNextUpdate = repeatDate;
    auto repeated = game.prepareWorldUpdate();
    game.commitSecurity(repeated);
    checkArc(reopened, beforeRepeat);
    auto expectedFiles = beforeRepeat.gateway.files;
    require(expectedFiles.insert(tracker, occupied + 6).has_value() && reopened.gateway.files == expectedFiles,
            "The second tracker did not take the remaining space before the second payload");
    const auto nextSequence = beforeRepeat.worldSchedule->nextSequence;
    auto afterSecondLaunch = earlierMissions;
    afterSecondLaunch.push_back(firstAssignment);
    afterSecondLaunch.push_back(reopened.missions.back());
    require(reopened.missions == afterSecondLaunch && reopened.progress == beforeRepeat.progress &&
                reopened.account == beforeRepeat.account && reopened.links == beforeRepeat.links &&
                reopened.codes == beforeRepeat.codes &&
                reopened.messages.size() == beforeRepeat.messages.size() + 2 &&
                deadlines(*reopened.worldSchedule, firstOutbreak.date + 30, nextSequence, 5) &&
                deadlines(*reopened.worldSchedule, firstDefeat.date + 30, nextSequence + 1, 6),
            "The second launch replaced an assignment or lost its independent successors");
    const auto laterDefeat = *std::ranges::find(reopened.worldSchedule->events, nextSequence + 1, &WorldEvent::sequence);
    game.save(storage, content);
    auto paired = prepareSession(storage, content, reopened.profile, {}, {}, nullptr, reader);
    require(paired.state()->sameWorld(reopened), "The paired launch, equipment or deadlines changed after reopening");
    game.publish(paired, content);
    verifyArcDefeatFromLaunch(game, content, storage, firstDefeat, laterDefeat);
}

void verifyEarnedGrandTour(const ContentSet &content, const Resources::Reader &reader, const SessionState &accepted);

void verifyLaunchWarningOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                              SessionState checkpoint, std::uint32_t deadline);

void verifyActFiveOpening(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                          const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {5, 1});
    verifyLaunchWarningOrdinaryNotifications(content, reader, world, deadline.date);
    // The test jumps over days to reach the campaign deadline in one update.
    // Keep ordinary callbacks outside the warning and launch checks.
    const auto afterLaunch = deadline.date + 86400;
    for (auto &event : world.worldSchedule->events) {
        if (event.plotScene() || event.date >= afterLaunch) continue;
        event.date = afterLaunch;
        if (isLoanInterestEvent(event)) world.loanInterestNext = event.date;
    }
    std::ranges::sort(world.worldSchedule->events, {}, [](const auto &event) {
        return std::pair{event.date, event.sequence};
    });
    const auto isWarning = [](const SessionNews &story) {
        const auto *headline = std::get_if<SessionText>(&story.headline);
        return headline && headline->key == "hacker-elite:plot.revelation-launch.warning-headline";
    };
    const auto checkWarning = [&](const SessionState &candidate) {
        const auto story = std::ranges::find_if(*candidate.news, isWarning);
        const auto *details = story != candidate.news->end() && story->details ? std::get_if<SessionText>(&*story->details) : nullptr;
        require(candidate.plotPhase == PlotScene{5, 1} && story != candidate.news->end() && story->type == 0 &&
                    story->date == candidate.date && details &&
                    details->key == "hacker-elite:plot.revelation-launch.warning-details" &&
                    std::ranges::count_if(*candidate.news, isWarning) == 1,
                "The Act 5 opening did not publish exactly one dated warning");
    };
    const auto isLaunch = [](const WorldEvent &event) { return event.plotScene() == PlotScene{5, 2}; };
    world.date = deadline.date;
    world.worldNextUpdate = world.date - 1;
    auto equal = game.prepareWorldUpdate();
    game.commitSecurity(equal);
    require(campaignEvent(world, {5, 1}) == deadline && std::ranges::none_of(*world.news, isWarning),
            "The Act 5 warning ran at its equal-date tick");
    ++world.date;
    world.worldNextUpdate = deadline.date;
    for (const auto [faction, seed, hours] : {std::tuple{0, 11u, 0}, std::tuple{1, 1u, 5}}) {
        auto candidate = world;
        candidate.randomSeed = seed;
        candidate.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        const auto sequence = schedule.nextSequence;
        const auto before = candidate;
        (void)runPlotScene(content, candidate, schedule, {5, 1}, {});
        checkWarning(candidate);
        SessionRandom random(seed);
        require(scaledCampaignDraw(random, 6) == static_cast<std::uint32_t>(hours) && candidate.randomSeed == random.state() &&
                    std::ranges::count_if(schedule.events, isLaunch) == 1 &&
                    std::ranges::any_of(schedule.events, [&](const auto &event) {
                        return isLaunch(event) && event.date == candidate.date + 3600 * hours && event.sequence == sequence;
                    }) && schedule.nextSequence == sequence + 1 &&
                    candidate.campaignState == before.campaignState && candidate.campaignPrograms == before.campaignPrograms &&
                    candidate.missions == before.missions && candidate.messages == before.messages,
                "The Act 5 opening changed the launch draw or added unrelated effects");
    }
    const auto before = world;
    auto opened = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The Act 5 warning published before world commit");
    game.commitSecurity(opened);
    checkWarning(world);
    require(std::ranges::count_if(world.worldSchedule->events, isLaunch) == 1 &&
                std::ranges::none_of(world.worldSchedule->events, [](const auto &event) { return event.plotScene() == PlotScene{5, 1}; }),
            "The saved Act 5 deadline failed to hand off to the launch");
    game.save(storage, content);
    auto saved = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(world), "The Act 5 warning or launch deadline changed on reopen");
    game.publish(saved, content);
    verifyActFiveLaunch(game, content, storage, reader);
}

constexpr float shinyHammerSpoofVersion = 3.0f;

void prepareShinyHammerLan(SessionState &world, std::string_view address) {
    auto &site = *std::ranges::find(world.companyWorld->computers, address, &SessionComputer::address);
    require(site.lanTopology.has_value(), "Arunmor has no LAN topology");
    auto &lan = *site.lanTopology;
    // Start with reconnaissance and the earlier security tools already completed.
    for (auto &node : lan.nodes) {
        node.visibility = 2;
        if (node.lock) node.lock->enabled = false;
    }
    for (auto &link : lan.links) link.visibility = 3;
    if (std::ranges::any_of(lan.nodes, [](const auto &node) { return !node.validSubnets.empty(); })) {
        if (std::ranges::find(world.gateway.upgrades, "HUD_LANView") == world.gateway.upgrades.end())
            world.gateway.upgrades.push_back("HUD_LANView");
        require(world.gateway.files.insert({"LAN_Spoof", 2, 2, 0, 0, shinyHammerSpoofVersion, 6}).has_value(),
                "Could not install the ShinyHammer fixture's LAN Spoof");
    }
    for (auto &system : site.security.systems)
        if (system.type == 1 || system.type == 2) system.enabled = false;
}

void eraseShinyHammerFiles(GameSession &game, const ContentSet &content, std::string_view address) {
    auto &world = *game.state();
    const auto &lan = *world.findComputer(address)->lanTopology;
    struct LanRoute {
        std::string dial;
        std::vector<std::uint32_t> nodes;
    };
    const auto entry = lan.entry().id;
    std::vector<LanRoute> paths{{std::string(address), {entry}}};
    std::set<std::uint32_t> visited{entry};
    for (const auto &host : world.hosts) {
        if (host.lanDialUp && host.lanDialUp->computer == address && visited.insert(host.lanDialUp->node).second)
            paths.push_back({host.address, {host.lanDialUp->node}});
    }
    LanRoute route;
    for (std::size_t index = 0; index < paths.size(); ++index) {
        const auto path = paths[index];
        const auto &node = *lan.find(path.nodes.back());
        if (node.kind == LanNodeKind::MainServer) {
            route = path;
            break;
        }
        const auto extend = [&](std::uint32_t next) {
            if (!visited.insert(next).second) return;
            auto &extended = paths.emplace_back(path);
            extended.nodes.push_back(next);
        };
        for (const auto &link : lan.links) {
            if (link.from == node.id) extend(link.to);
            if (link.to == node.id) extend(link.from);
        }
        if (node.kind == LanNodeKind::RadioTransmitter)
            for (const auto &receiver : lan.nodes)
                if (receiver.receiverFrequency) extend(receiver.id);
    }
    require(!route.nodes.empty(), "The generated Arunmor LAN has no prepared path");

    auto connection = game.prepareConnection({"127.0.0.1", route.dial}, true, content);
    require(connection.connected(), "Could not dial the Arunmor LAN");
    game.commitConnection(connection);
    struct SpoofView final : LanDiscoveryPresentation {
        struct Commit final : LanDiscoveryCommit { void publish() noexcept override {} };
        bool active() const noexcept override { return true; }
        std::unique_ptr<LanDiscoveryCommit> prepare(const LanDiscoveryState &, LanDiscoveryCue,
                                                   std::optional<LanProbePlacement>,
                                                   std::optional<LanDiscoveryState>) override {
            return std::make_unique<Commit>();
        }
    };
    std::uint32_t taskTime = 0;
    for (std::size_t i = 1; i < route.nodes.size(); ++i) {
        const auto path = std::span(route.nodes).first(i + 1);
        const auto &node = *world.findComputer(address)->lanTopology->find(route.nodes[i]);
        if (!node.validSubnets.empty()) {
            const auto spoof = game.runInstalledSoftware("LAN_Spoof", shinyHammerSpoofVersion, content, "en");
            require(spoof.has_value(), "Could not launch LAN Spoof on the Arunmor LAN");
            const auto view = std::make_shared<SpoofView>();
            game.attachLanDiscovery(*spoof, view);
            game.tasks()->select(*spoof);
            require(game.targetLanTool(*spoof, node.validSubnets.front(), {0, 0}),
                    "Could not target an allowed Arunmor subnet identity");
            const auto *progress = game.lanDiscovery(*spoof);
            for (int tick = 0; tick < 8 && progress && progress->phase != LanDiscoveryPhase::Finished; ++tick) {
                taskTime += 1000;
                game.tasks()->update(300, 1, [&] { return taskTime; });
                progress = game.lanDiscovery(*spoof);
            }
            require(progress && progress->phase == LanDiscoveryPhase::Finished && game.tasks()->remove(*spoof),
                    "Arunmor subnet spoof did not complete");
        }
        if (game.currentLanNode()->kind == LanNodeKind::RadioTransmitter && node.receiverFrequency) {
            while (game.lanRadioFrequency() != *node.receiverFrequency)
                game.adjustLanRadioFrequency(*node.receiverFrequency - game.lanRadioFrequency());
            require(game.connectLanRadio(content) && game.currentLanNode()->id == node.id,
                    "Arunmor's transmitter did not reach the tuned receiver");
        } else {
            require(game.enterLanNode(path).has_value(), "Arunmor's generated LAN route rejected a prepared hop");
        }
    }
    require(game.atLanMainServer() && !game.permitsRemote(RemoteOperation::OpenConsole),
            "Arunmor LAN traversal skipped the main-server authentication gate");
    const auto *challenge = game.passwordScreenChallenge();
    require(challenge, "The generated Arunmor main server lost its password challenge");
    auto passwordPage = std::make_shared<ChallengePage>(game, SecurityChallengeKind::Password);
    auto password = game.preparePasswordAuthentication(challenge->password, passwordPage);
    require(password.has_value(), "The Arunmor main server rejected its password");
    auto passwordReturn = game.prepareHighSecurityReturn(passwordPage, std::move(*password));
    game.commitHighSecurity(passwordReturn);
    require(!game.permitsRemote(RemoteOperation::OpenConsole), "Password alone opened Arunmor's Console");

    const auto owner = std::ranges::find(world.companyWorld->companies, "Arunmor", &SessionCompany::name);
    require(owner != world.companyWorld->companies.end() && owner->administrator, "Arunmor has no voice challenge owner");
    auto voicePage = std::make_shared<ChallengePage>(game, SecurityChallengeKind::Voice);
    auto voice = game.prepareVoiceAuthentication(*owner->administrator, voicePage);
    require(voice.has_value(), "The Arunmor main server rejected its administrator's voice");
    auto voiceReturn = game.prepareHighSecurityReturn(voicePage, std::move(*voice));
    game.commitHighSecurity(voiceReturn);
    auto finish = game.prepareHighSecurityFinish(passwordPage);
    game.commitHighSecurity(finish);

    auto removeSystem = game.prepareConsole({ConsoleAction::Delete, ConsoleDirectory::System});
    require(removeSystem.outcome() == ConsoleOutcome::Ready, "Arunmor's Console did not admit SYS deletion");
    game.commitConsole(removeSystem);
    auto remove = game.prepareConsole({ConsoleAction::Delete, ConsoleDirectory::User});
    require(remove.outcome() == ConsoleOutcome::Ready, "Arunmor's Console rejected USR deletion");
    game.commitConsole(remove);
    auto erase = game.prepareConsole({ConsoleAction::Erase, ConsoleDirectory::User});
    require(erase.outcome() == ConsoleOutcome::Applied && !world.findHost(address)->files->formatted(),
            "Arunmor's prepared erase did not preserve the live file bank until commit");
    game.commitConsole(erase);
    auto shutdown = game.prepareConsole({ConsoleAction::Shutdown, ConsoleDirectory::System, true});
    require(shutdown.outcome() == ConsoleOutcome::KernelMissing && shutdown.state().findComputer(address)->running,
            "The failed-kernel branch would stop the physical Arunmor LAN");
    game.commitConsole(shutdown);
    auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(disconnect);
    const auto &files = *world.findHost(address)->files;
    require(world.findComputer(address)->running && files.formatted() &&
                std::ranges::none_of(files.entries(), [](const auto &file) { return file.has_value(); }) && !world.connected,
            "Arunmor's Console journey lost the deletion-only claim facts");
}

void verifyShinyHammerSecurityDeadline(const ContentSet &content, const Resources::Reader &reader, SessionState checkpoint,
                                       const SessionMission &mission, std::string_view address, const SessionDraft &claim) {
    isolateComputerActivity(checkpoint);
    auto &schedule = *checkpoint.worldSchedule;
    std::erase_if(schedule.events, [](const auto &event) { return isStatelessPackEvent(event, "hacker-elite", "security-reset"); });
    const auto due = checkpoint.date;
    schedule.insertPack(due, Test::basePackEvent("security-reset"));

    SessionMail mail(content);
    for (const bool queuedBeforeSweep : {true, false}) {
        auto candidate = checkpoint;
        if (queuedBeforeSweep) {
            auto queued = mail.prepareSend(candidate, claim, "en");
            require(queued.outcome == MailAdmission::Queued, "Could not queue ShinyHammer before the security sweep");
            candidate = std::move(queued.state);
        }
        const auto storage = saveCampaignBranch(content, std::move(candidate),
                                                queuedBeforeSweep ? "hammer-before-sweep" : "hammer-after-sweep");
        GameSession game;
        auto opened = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
        game.publish(opened, content);
        auto &world = *game.state();
        require(world.findHost(address)->files->formatted() && world.mail->pending.size() == std::size_t(queuedBeforeSweep),
                "The ShinyHammer branch lost its pending deletion or claim on reopen");
        const auto advance = [&](std::uint32_t when) {
            world.date = when;
            world.worldNextUpdate = when - 1;
            auto update = game.prepareWorldUpdate();
            game.commitSecurity(update);
        };
        advance(due + 1);
        require(world.findComputer(address)->running && !world.findHost(address)->files->formatted(),
                "The ShinyHammer security sweep did not clear the pending deletion");
        require(std::ranges::count_if(*world.news, [&](const auto &story) {
                    return story.type == 3 && story.date == due + 1 && story.data1 == address && story.data2 == " ";
                }) == 1, "The ShinyHammer security sweep did not publish one deletion report for Arunmor");
        require(std::ranges::any_of(world.worldSchedule->events, [&](const auto &event) {
                    return isStatelessPackEvent(event, "hacker-elite", "security-reset") && event.date == due + 480 * 60;
                }), "The ShinyHammer security sweep did not reschedule from the saved deadline");
        if (!queuedBeforeSweep) {
            auto queued = game.prepareMailSend(claim, "en");
            require(queued.outcome() == MailAdmission::Queued, "Could not queue ShinyHammer after the security sweep");
            game.commitMailSend(queued);
            advance(due + 4);
        }

        const auto report = queuedBeforeSweep ? "hacker-elite:plot.shiny-hammer.deletion-details" :
                                               "hacker-elite:plot.shiny-hammer.retry-details";
        const auto bulletin = std::ranges::find(world.worldSchedule->events, std::optional{PlotScene{4, 12}}, &WorldEvent::plotScene);
        require(world.mail->pending.empty() && world.account.balance == checkpoint.account.balance +
                    (queuedBeforeSweep ? mission.payment : 0) &&
                    world.progress->completedObjectives.contains(8) == queuedBeforeSweep &&
                    (std::ranges::find(world.missions, mission.id, &SessionMission::id) == world.missions.end()) == queuedBeforeSweep &&
                    world.campaignProgramVersion("faith") == (queuedBeforeSweep ? 1.5f : 2.5f) &&
                    (bulletin != world.worldSchedule->events.end()) == queuedBeforeSweep &&
                    std::ranges::any_of(world.messages, [&](const auto &message) {
                        return message.id >= checkpoint.mail->nextMessageId && message.sender == mission.contact && message.body.key == report;
                    }),
                "ShinyHammer did not settle only the claim seen before the security sweep");
        game.save(storage, content);
        const auto saved = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
        require(saved.state()->sameWorld(world), "The ShinyHammer deadline outcome changed on reopen");
    }
}

void verifyShinyHammerReply(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                           const Resources::Reader &reader, const SessionMission &mission, std::string_view address) {
    auto &world = *game.state();
    const auto site = [&](SessionState &state) -> SessionComputer & {
        return *std::ranges::find(state.companyWorld->computers, address, &SessionComputer::address);
    };
    const auto bank = [&](SessionState &state) -> FileBank & {
        return *std::ranges::find(state.hosts, address, &SessionHost::address)->files;
    };
    const SessionDraft claim{mission.contact, "ShinyHammer report", formatSessionText(content, "en", mission.description), {}};
    const auto retry = [&](SessionState &candidate, std::string_view subject, std::string_view body) {
        const auto before = candidate;
        require(runPlotReply(content, candidate, claim.to, claim).handled && candidate.messages.size() == before.messages.size() + 1 &&
                    candidate.messages.back().subject.key == subject && candidate.messages.back().body.key == body &&
                    candidate.account == before.account && candidate.missions == before.missions && candidate.progress == before.progress &&
                    candidate.campaignState == before.campaignState && candidate.worldSchedule == before.worldSchedule &&
                    candidate.campaignProgramVersion("faith") == before.campaignProgramVersion("faith") &&
                    candidate.randomSeed == before.randomSeed,
                "A failed ShinyHammer claim advanced the campaign");
    };
    auto missing = world;
    site(missing).name = "Unavailable Faith site";
    retry(missing, "hacker-elite:plot.inquiry.unavailable", "hacker-elite:plot.inquiry.unavailable-details");
    auto empty = world;
    bank(empty) = FileBank(bank(empty).memory().size());
    retry(empty, "hacker-elite:plot.shiny-hammer.report", "hacker-elite:plot.shiny-hammer.retry-details");

    world.setCampaignProgramVersion("faith", 2.5f);
    const auto checkReport = [&](const SessionMessage &message, std::string_view key) {
        return message.sender == mission.contact && message.subject.key == "hacker-elite:plot.shiny-hammer.report" &&
               message.body.key == key;
    };
    for (const auto [running, deleted, expected, key] : {
             std::tuple{false, false, 2.0f, "hacker-elite:plot.shiny-hammer.shutdown-details"},
             std::tuple{true, true, 1.5f, "hacker-elite:plot.shiny-hammer.deletion-details"},
             std::tuple{false, true, 0.5f, "hacker-elite:plot.shiny-hammer.complete-details"}}) {
        auto candidate = world;
        site(candidate).running = running;
        if (deleted) bank(candidate).format();
        SessionRandom random(world.randomSeed);
        const auto deadline = world.date + 3600 * (2 + scaledCampaignDraw(random, 3));
        require(runPlotReply(content, candidate, claim.to, claim).handled &&
                    candidate.account.balance == world.account.balance + mission.payment &&
                    candidate.campaignProgramVersion("faith") == expected &&
                    candidate.campaignState.get(baseCampaignOwner, "shiny-hammer-resolved") == 1 &&
                    candidate.progress->completedObjectives.contains(8) && candidate.randomSeed == random.state() &&
                    campaignEvent(candidate, {4, 12}).date == deadline &&
                    campaignEvent(candidate, {4, 12}).sequence == world.worldSchedule->nextSequence &&
                    std::ranges::any_of(candidate.messages, [&](const auto &m) { return checkReport(m, key); }),
                "ShinyHammer chose the wrong report, Faith loss or deadline for the saved flags");
    }

    eraseShinyHammerFiles(game, content, address);
    verifyShinyHammerSecurityDeadline(content, reader, world, mission, address, claim);
    auto unaligned = world;
    unaligned.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
    const auto unalignedBefore = unaligned;
    require(runPlotReply(content, unaligned, claim.to, claim).handled && unaligned.sameWorld(unalignedBefore),
            "An unaligned player could claim ShinyHammer");
    auto both = claim;
    both.body += "\n" + content.catalogs().lookup("en", "hacker-elite:plot.jury.assignment").message.text;
    auto competing = world;
    require(runPlotReply(content, competing, both.to, both).handled && competing.sameWorld(world),
            "A ShinyHammer claim ran before the resolved jury claim");

    world.setCampaignProgramVersion("faith", 0.75f);
    world.uplinkRating = 6;
    world.mail->uplinkScore = 85;
    auto queued = game.prepareMailSend(claim, "en");
    require(queued.outcome() == MailAdmission::Queued, "Could not queue the ShinyHammer reply");
    game.commitMailSend(queued);
    const auto submission = world.mail->pending.back().id;
    ++world.date;
    world.worldNextUpdate = world.date - 1;
    const auto before = world;
    auto paid = game.prepareWorldUpdate();
    require(world.sameWorld(before), "ShinyHammer paid before world commit");
    game.commitSecurity(paid);
    const auto followup = campaignEvent(world, {4, 12});
    const auto confirmation = std::ranges::find_if(world.messages, [&](const auto &message) {
        return checkReport(message, "hacker-elite:plot.shiny-hammer.deletion-details");
    });
    const auto promotion = std::ranges::find_if(world.messages, [&](const auto &message) {
        return message.subject.key == "hacker-elite:mail.uplink.subject" && message.id >= before.mail->nextMessageId;
    });
    const auto difficulty = static_cast<std::int32_t>(mission.difficulty);
    require(world.account.balance == before.account.balance + mission.payment && world.progress->completedObjectives.contains(8) &&
                world.mail->uplinkScore == before.mail->uplinkScore + difficulty &&
                world.mail->neuromancerScore == before.mail->neuromancerScore - difficulty &&
                confirmation != world.messages.end() && promotion != world.messages.end() && confirmation->id < promotion->id &&
                world.campaignState.get(baseCampaignOwner, "shiny-hammer-resolved") == 1 && world.campaignProgramVersion("faith") == 0.2f &&
                std::ranges::none_of(world.missions, [&](const auto &row) { return row.id == mission.id; }) &&
                std::ranges::none_of(world.mail->pending, [&](const auto &row) { return row.id == submission; }) &&
                followup.date >= before.date + 2 * 3600 && followup.date <= before.date + 4 * 3600 &&
                world.worldSchedule->pendingPlots == before.worldSchedule->pendingPlots,
            "The live ShinyHammer settlement lost its payment, Faith floor or Act 5 deadline");

    game.save(storage, content);
    auto saved = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(world), "ShinyHammer settlement changed on reopen");
    auto replay = *saved.state();
    require(runPlotReply(content, replay, claim.to, claim).handled && replay.sameWorld(world),
            "Repeating the ShinyHammer claim paid again");
    game.publish(saved, content);
    auto &report = *game.state();
    report.date = followup.date + 1;
    report.worldNextUpdate = followup.date;
    auto news = game.prepareWorldUpdate();
    game.commitSecurity(news);
    require(report.plotPhase == PlotScene{4, 12} && std::ranges::any_of(*report.news, [&](const auto &story) {
                const auto *headline = std::get_if<SessionText>(&story.headline);
                return story.type == 0 && story.date == report.date && headline && headline->key == "hacker-elite:plot.shiny-hammer.news-headline";
            }) && std::ranges::none_of(report.worldSchedule->events, [](const auto &event) { return event.plotScene() == PlotScene{4, 12}; }),
            "The saved ShinyHammer bulletin did not publish once");
    verifyActFiveOpening(game, content, storage, reader);
}

void checkShinyHammerAssignment(const SessionMission &mission) {
    require(mission.specialMission == 8 && mission.type == 0 && mission.difficulty == 15 &&
                mission.payment == 30000 && mission.contact == "internal@ARC.net" && !mission.contactTerms &&
                mission.links.empty() && mission.codes.empty(),
            "ShinyHammer lost its direct assignment or attached an access grant");
}

void verifyShinyHammerOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                            SessionState checkpoint, std::uint32_t deadline) {
    constexpr PlotScene issue{4, 9}, report{4, 12}, warning{5, 1};
    constexpr auto objective = std::optional{8u};
    constexpr std::uint32_t hour = 3600;
    constexpr std::uint32_t day = 24 * hour;
    const auto site = std::ranges::find(checkpoint.companyWorld->computers, "Arunmor Local Area Network", &SessionComputer::name);
    require(site != checkpoint.companyWorld->computers.end(), "The ShinyHammer tie needs the Arunmor LAN");
    const auto address = site->address;
    const auto *host = checkpoint.findHost(address);
    require(host && host->files, "The ShinyHammer tie needs the LAN file bank");
    const auto oldBank = *host->files;
    isolateComputerActivity(checkpoint);
    checkpoint.setCampaignProgramVersion("faith", 0.5f);
    checkpoint.bootComplete = true;
    checkpoint.date = deadline;
    checkpoint.worldNextUpdate = deadline - 1;
    checkpoint.loanInterestNext = deadline;
    checkpoint.worldSchedule->events.clear();
    checkpoint.worldSchedule->pendingPlots.clear();
    checkpoint.worldSchedule->missionDueEnabled = true;

    for (const bool arc : {false, true}) {
        for (const bool hammerFirst : {true, false}) {
            auto branch = checkpoint;
            branch.campaignState.set(baseCampaignOwner, campaignFactionKey, arc ? -1 : 1);
            auto &schedule = *branch.worldSchedule;
            if (hammerFirst) schedule.insertPlotScene(deadline, issue);
            for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) schedule.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
            if (!hammerFirst) schedule.insertPlotScene(deadline, issue);
            const auto storage = saveCampaignBranch(content, branch,
                std::string(arc ? "arc-shiny-hammer" : "arunmor-shiny-hammer") + (hammerFirst ? "-first" : "-last"));
            auto opening = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
            GameSession game;
            game.publish(opening, content);
            auto &world = *game.state();
            auto equal = game.prepareWorldUpdate();
            require(equal.dispatchesWorld(), "The ShinyHammer equality check did not reach the scheduler");
            game.commitSecurity(equal);
            require(world.worldSchedule == schedule && world.missions == branch.missions &&
                        *world.findHost(address)->files == oldBank && world.campaignProgramVersion("faith") == 0.5f,
                    "ShinyHammer or an ordinary notification ran at deadline equality");

            world.date = deadline + 1;
            world.worldNextUpdate = deadline;
            const auto before = world;
            auto due = game.prepareWorldUpdate();
            require(world.sameWorld(before), "The tied ShinyHammer issue published before commit");
            game.commitSecurity(due);
            const auto &events = world.worldSchedule->events;
            const auto &files = *world.findHost(address)->files;
            require(world.plotPhase == issue && world.codes == before.codes && world.links == before.links &&
                        std::ranges::count(world.missions, objective, &SessionMission::specialMission) == (arc ? 1 : 0) &&
                        std::ranges::none_of(world.missionBoard->offers, [&](const auto &offer) {
                            return offer.mission.specialMission == objective;
                        }) &&
                        std::ranges::count(events, std::optional{warning}, &WorldEvent::plotScene) == 1 &&
                        std::ranges::count(events, std::optional{report}, &WorldEvent::plotScene) == (arc ? 0 : 1) &&
                        std::ranges::none_of(events, [&](const auto &event) { return event.plotScene() == issue; }),
                    "The ShinyHammer batch changed access or published the wrong faction handoff");

            const auto &launch = campaignEvent(world, warning);
            const auto checkDate = [&](const WorldEvent &event, std::uint32_t earliest, std::uint32_t hours) {
                return event.date >= earliest && event.date < earliest + hours * hour &&
                    (event.date - earliest) % hour == 0 && event.sequence >= schedule.nextSequence;
            };
            require(checkDate(launch, world.date + 10 * day, 12), "ShinyHammer lost its launch warning");
            auto firstPlotSequence = launch.sequence;
            if (arc) {
                checkShinyHammerAssignment(*std::ranges::find(world.missions, objective, &SessionMission::specialMission));
                require(files.nextId() == oldBank.nextId() + 10 &&
                            std::ranges::all_of(oldBank.entries(), [&](const auto &old) {
                                return !old || (files.find(old->id) && *files.find(old->id) == *old);
                            }) &&
                            world.campaignProgramVersion("faith") == 0.5f &&
                            world.campaignState.get(baseCampaignOwner, "shiny-hammer-resolved") ==
                                before.campaignState.get(baseCampaignOwner, "shiny-hammer-resolved"),
                        "ARC ShinyHammer rewrote existing files or resolved its own assignment");
                for (int index = 0; index < 10; ++index) {
                    const auto name = "Arun-FAITH " + std::to_string(index) + ".dat";
                    require(std::ranges::count_if(files.entries(), [&](const auto &row) {
                        return row && row->id >= oldBank.nextId() && row->data.title == name && row->data.type == 1 &&
                            row->data.size >= 1 && row->data.size <= 10 && row->data.encrypted >= 0 &&
                            row->data.encrypted < 5;
                    }) == 1, "The ARC ShinyHammer handoff lost a numbered Faith file");
                }
            } else {
                const auto &outcome = campaignEvent(world, report);
                require(checkDate(outcome, world.date, 3) && outcome.sequence + 1 == launch.sequence &&
                            files == oldBank && world.missions == before.missions &&
                            world.campaignProgramVersion("faith") == 0.2f &&
                            world.campaignState.get(baseCampaignOwner, "shiny-hammer-resolved") == 1,
                        "The Arunmor ShinyHammer handoff lost the Faith floor or report");
                firstPlotSequence = outcome.sequence;
            }
            for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) {
                const auto event = std::ranges::find(events, kind, Test::StartupCampaign::fixtureNotificationKind);
                if (event == events.end() || std::ranges::count(events, kind, Test::StartupCampaign::fixtureNotificationKind) != 1 ||
                    event->date <= world.date || event->sequence < schedule.nextSequence ||
                    (hammerFirst ? event->sequence <= launch.sequence : event->sequence >= firstPlotSequence))
                    throw std::runtime_error("The ShinyHammer batch lost or reordered the successor for " +
                                             std::string(worldEventKindName(kind)));
            }
            game.save(storage, content);
            auto reopened = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
            require(reopened.state()->sameWorld(world), "Reopening changed the tied ShinyHammer handoff");
        }
    }
}

void verifyShinyHammerIssue(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                           const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {4, 9});
    verifyShinyHammerOrdinaryNotifications(content, reader, world, deadline.date);
    const auto site = std::ranges::find(world.companyWorld->computers, "Arunmor Local Area Network", &SessionComputer::name);
    require(site != world.companyWorld->computers.end(), "The ShinyHammer fixture lacks the Arunmor LAN");
    const auto address = site->address;
    const auto title = [](int index) { return "Arun-FAITH " + std::to_string(index) + ".dat"; };
    const auto assignment = [](const SessionState &state) {
        return std::ranges::find(state.missions, std::optional<std::uint32_t>{8}, &SessionMission::specialMission);
    };
    const auto checkAssignment = [&](const SessionState &state) {
        const auto mission = assignment(state);
        require(mission != state.missions.end(), "ShinyHammer lost its direct assignment");
        checkShinyHammerAssignment(*mission);
        require(state.links == world.links && state.codes == world.codes,
                "ShinyHammer published unintended access");
        require(std::ranges::none_of(state.missionBoard->offers, [](const auto &row) { return row.mission.specialMission == 8; }),
                "ShinyHammer also published a board offer");
    };
    const auto bank = [&](const SessionState &state) -> const FileBank & { return *state.findHost(address)->files; };
    const auto hasDeadline = [](const WorldSchedule &schedule, PlotScene scene, auto date, auto sequence) {
        return std::ranges::any_of(schedule.events, [&](const auto &event) {
            return event.plotScene() == scene && event.date == date && event.sequence == sequence;
        });
    };

    world.date = deadline.date;
    world.worldNextUpdate = world.date - 1;
    auto equal = game.prepareWorldUpdate();
    game.commitSecurity(equal);
    require(campaignEvent(world, {4, 9}) == deadline && assignment(world) == world.missions.end(),
            "ShinyHammer ran at its equal-date tick");
    ++world.date;
    world.worldNextUpdate = deadline.date;
    const auto sequence = world.worldSchedule->nextSequence;
    const auto run = [&](SessionState &candidate) {
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        (void)runPlotScene(content, candidate, schedule, {4, 9}, {});
        require(candidate.plotPhase == PlotScene{4, 9}, "ShinyHammer did not set its phase");
        return schedule;
    };

    auto missing = world;
    std::ranges::find(missing.companyWorld->computers, address, &SessionComputer::address)->name = "Unavailable Faith site";
    auto remaining = *missing.worldSchedule;
    const auto due = remaining.detachDue(missing.date);
    require(std::ranges::count(due, deadline) == 1, "Expected missing-site ShinyHammer to be due");
    for (const auto [faction, faith, expected, name] : {std::tuple{-1, 2.5f, 2.5f, "shiny-hammer-missing-arc"},
                                                       std::tuple{0, 0.5f, 0.2f, "shiny-hammer-missing-neutral"},
                                                       std::tuple{1, 2.5f, 1.5f, "shiny-hammer-missing-arunmor"}}) {
        auto candidate = missing;
        candidate.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        candidate.setCampaignProgramVersion("faith", faith);
        candidate.worldSchedule = run(candidate);
        const auto &schedule = *candidate.worldSchedule;
        require(candidate.missions == missing.missions && candidate.missionBoard == missing.missionBoard &&
                    candidate.hosts == missing.hosts && candidate.companyWorld == missing.companyWorld &&
                    candidate.links == missing.links && candidate.codes == missing.codes &&
                    candidate.campaignProgramVersion("faith") == expected,
                "Missing-site ShinyHammer changed files, awards, grants or Faith");
        SessionRandom random(world.randomSeed);
        if (faction == -1) {
            require(schedule == remaining && candidate.campaignState.get(baseCampaignOwner, "shiny-hammer-resolved").value_or(0) == 0 &&
                        candidate.messages.size() == missing.messages.size() + 2,
                    "Missing-site ARC ShinyHammer changed the queue or lost its notices");
            for (const auto &notice : std::span(candidate.messages).last(2)) {
                require(notice.sender == "Problems@UplinkCorporation.net" && notice.date == candidate.date &&
                            notice.subject.key == "hacker-elite:plot.inquiry.unavailable",
                        "Missing-site ARC ShinyHammer sent an unexpected notice");
            }
        } else {
            const auto bulletin = world.date + 3600 * scaledCampaignDraw(random, 3);
            const auto act5 = world.date + 10 * 86400 + 3600 * scaledCampaignDraw(random, 12);
            require(candidate.messages == missing.messages && schedule.nextSequence == sequence + 2 &&
                        candidate.campaignState.get(baseCampaignOwner, "shiny-hammer-resolved") == 1 &&
                        hasDeadline(schedule, {4, 12}, bulletin, sequence) && hasDeadline(schedule, {5, 1}, act5, sequence + 1) &&
                        std::ranges::all_of(remaining.events, [&](const auto &event) {
                            return std::ranges::find(schedule.events, event) != schedule.events.end();
                        }), "Missing-site non-ARC ShinyHammer changed the deadline order or sent a notice");
        }
        require(candidate.randomSeed == random.state(), "Missing-site ShinyHammer consumed the wrong draws");
        const auto branch = saveCampaignBranch(content, candidate, name);
        const auto reopened = prepareSession(branch, content, candidate.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(candidate), "Missing-site ShinyHammer changed on reopen");
    }

    auto candidate = world;
    FileBank full(7);
    const auto prior = full.insert({"Prior data", 1, 7});
    require(prior.has_value(), "Could not fill the ShinyHammer fixture bank");
    std::ranges::find(candidate.hosts, address, &SessionHost::address)->files = std::move(full);
    const auto schedule = run(candidate);
    checkAssignment(candidate);
    SessionRandom random(world.randomSeed);
    std::size_t extent = 7;
    const auto &rows = bank(candidate).entries();
    for (int index = 0; index < 10; ++index) {
        const auto size = 1 + static_cast<int>(scaledCampaignDraw(random, 10));
        const auto encryption = static_cast<int>(scaledCampaignDraw(random, 5));
        const FileData file{title(index), 1, size, encryption, 0, 1.0f, 0};
        require(rows.size() > std::size_t(index + 1) && rows[index + 1] && rows[index + 1]->data == file,
                "ShinyHammer changed the Faith file order, size or encryption draw");
        extent += size;
    }
    const auto act5 = world.date + 10 * 86400 + 3600 * scaledCampaignDraw(random, 12);
    require(rows.size() == 11 && bank(candidate).memory().size() == extent && bank(candidate).find(*prior) &&
                bank(candidate).find(*prior)->data.title == "Prior data" &&
                candidate.campaignProgramVersion("faith") == world.campaignProgramVersion("faith") &&
                candidate.campaignState.get(baseCampaignOwner, "shiny-hammer-resolved").value_or(0) == 0 &&
                candidate.randomSeed == random.state() && schedule.nextSequence == sequence + 1 &&
                hasDeadline(schedule, {5, 1}, act5, sequence),
            "The ARC ShinyHammer branch replaced a prior file or changed its common successor");

    const auto firstAssignment = *assignment(candidate);
    candidate.worldSchedule = schedule;
    candidate.worldSchedule->insertPlotScene(candidate.date, {4, 9});
    auto paired = decodeSessionRecord(encodeSessionRecord(candidate, content), candidate.profile, content);
    ++paired.date;
    const auto repeatSequence = paired.worldSchedule->nextSequence;
    paired.worldSchedule = run(paired);
    checkAssignment(paired);
    require(paired.missions.size() == candidate.missions.size() + 1 && *assignment(paired) == firstAssignment,
            "The second ShinyHammer dispatch did not preserve the first assignment");
    const auto secondAssignment = paired.missions.back();
    require(secondAssignment.specialMission == 8 && secondAssignment.id != firstAssignment.id &&
                secondAssignment.links.empty() && secondAssignment.codes.empty(),
            "The second ShinyHammer assignment lost its identity or granted access");
    const auto &pairedRows = bank(paired).entries();
    require(pairedRows.size() == rows.size() + 10 && std::ranges::equal(rows, pairedRows | std::views::take(rows.size())),
            "The second ShinyHammer dispatch replaced existing files");
    for (int index = 0; index < 10; ++index) {
        const auto size = 1 + static_cast<int>(scaledCampaignDraw(random, 10));
        const auto encryption = static_cast<int>(scaledCampaignDraw(random, 5));
        const FileData expected{title(index), 1, size, encryption, 0, 1.0f, 0};
        const auto &file = pairedRows[rows.size() + index];
        require(file && file->data == expected, "The repeated Faith deposit changed the file draws");
    }
    const auto repeatAct5 = paired.date + 10 * 86400 + 3600 * scaledCampaignDraw(random, 12);
    require(paired.randomSeed == random.state() && hasDeadline(*paired.worldSchedule, {5, 1}, act5, sequence) &&
                hasDeadline(*paired.worldSchedule, {5, 1}, repeatAct5, repeatSequence),
            "Repeating ShinyHammer changed the Act 5 warning deadlines");

    auto claimWorld = decodeSessionRecord(encodeSessionRecord(paired, content), paired.profile, content);
    require(claimWorld.sameWorld(paired), "The ShinyHammer assignments, files or warnings changed on reopen");
    std::ranges::find(claimWorld.hosts, address, &SessionHost::address)->files->format();
    claimWorld.setCampaignProgramVersion("faith", 3.0f);
    const SessionDraft claim{firstAssignment.contact, "ShinyHammer report", formatSessionText(content, "en", firstAssignment.description), {}};
    require(runPlotReply(content, claimWorld, claim.to, claim).handled &&
                claimWorld.account.balance == paired.account.balance + firstAssignment.payment &&
                claimWorld.campaignProgramVersion("faith") == 2.0f &&
                claimWorld.progress->completedObjectives.contains(8) &&
                std::ranges::find(claimWorld.missions, firstAssignment) == claimWorld.missions.end() &&
                std::ranges::find(claimWorld.missions, secondAssignment) != claimWorld.missions.end() &&
                std::ranges::count(claimWorld.worldSchedule->events, std::optional{PlotScene{4, 12}}, &WorldEvent::plotScene) == 1 &&
                hasDeadline(*claimWorld.worldSchedule, {5, 1}, act5, sequence) &&
                hasDeadline(*claimWorld.worldSchedule, {5, 1}, repeatAct5, repeatSequence),
            "The ShinyHammer reply did not settle only the first assignment and preserve both warnings");
    auto award = decodeSessionRecord(encodeSessionRecord(claimWorld, content), claimWorld.profile, content);
    require(runPlotReply(content, award, claim.to, claim).handled && award.sameWorld(claimWorld),
            "A repeated ShinyHammer claim changed the saved award or consumed the remaining assignment");

    const auto before = world;
    auto issued = game.prepareWorldUpdate();
    require(world.sameWorld(before), "ShinyHammer published before world commit");
    game.commitSecurity(issued);
    checkAssignment(world);
    require(world.plotPhase == PlotScene{4, 9} && world.links == before.links && world.codes == before.codes &&
                std::ranges::any_of(world.worldSchedule->events, [](const auto &event) { return event.plotScene() == PlotScene{5, 1}; }),
            "The live ShinyHammer assignment lost the transition to Act 5");
    for (int index = 0; index < 10; ++index)
        require(std::ranges::any_of(bank(world).entries(), [&](const auto &row) { return row && row->data.title == title(index); }),
                "The live ShinyHammer assignment lost a Faith file");
    const auto mission = *assignment(world);
    prepareShinyHammerLan(world, address);
    game.save(storage, content);
    auto saved = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(world), "The saved ShinyHammer files, mission or deadline changed on reopen");
    game.publish(saved, content);
    verifyShinyHammerReply(game, content, storage, reader, mission, address);
}

void verifyInfiltrationAtExpiry(const ContentSet &content, const Resources::Reader &reader,
                                SessionState fixture, const SessionMission &mission, const SessionDraft &claim,
                                bool accepted) {
    const auto expiry = campaignEvent(fixture, {4, 15});
    fixture.date = expiry.date;
    isolateComputerActivity(fixture);
    auto &events = fixture.worldSchedule->events;
    const auto deadline = std::ranges::find(events, expiry.sequence, &WorldEvent::sequence);
    require(deadline != events.end(), "The research report fixture lost its offer deadline");
    *deadline = expiry;
    std::rotate(events.begin(), deadline, deadline + 1);
    if (accepted) assignMissionOffer(content, fixture, mission.id, std::nullopt, {});
    auto queued = SessionMail(content).prepareSend(fixture, claim, "en");
    require(queued.outcome == MailAdmission::Queued, "Could not queue the research report at expiry");

    const auto storage = saveCampaignBranch(content, std::move(queued.state),
        accepted ? "research-assignment-at-expiry" : "research-board-at-expiry");
    auto opening = prepareSession(storage, content, fixture.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    auto &world = *game.state();
    require(world.date == expiry.date && world.mail->pending.size() == 1,
            "The report and offer deadline did not reopen together");
    ++world.date;
    const auto before = world;
    auto expectedQueue = *before.worldSchedule;
    require(expectedQueue.detachDue(before.date) == std::vector{expiry},
            "The fixture needs only the offer expiry to be due");
    SessionRandom random(prepareComputerActivity(content, before, before.randomSeed).randomSeed());
    expectedQueue.insertPlotScene(before.date + 3600 * (2 + scaledCampaignDraw(random, 6)), {4, 6});
    if (!accepted)
        expectedQueue.insertPlotScene(before.date + 3600 * scaledCampaignDraw(random, 6), {4, 6});

    auto sweep = game.prepareLiveWorldUpdate();
    require(world.sameWorld(before), "The expiry tick published before commit");
    game.commitSecurity(sweep);
    require(world.plotPhase == PlotScene{4, 15} && world.worldSchedule == expectedQueue &&
                world.randomSeed == random.state() && world.mail->pending.empty() &&
                world.campaignState.get(baseCampaignOwner, "infiltration-resolved") == 1 &&
                world.campaignProgramVersion("faith") == *before.campaignProgramVersion("faith") + (accepted ? 1.0f : 3.0f) &&
                world.account.balance == before.account.balance + (accepted ? mission.payment : 0) &&
                world.mail->uplinkScore == before.mail->uplinkScore + (accepted ? 10 : 0) &&
                world.mail->neuromancerScore == before.mail->neuromancerScore + (accepted ? 10 : 0) &&
                world.progress->completedObjectives.contains(3) == accepted &&
                std::ranges::none_of(world.missions, [&](const auto &item) { return item.id == mission.id; }) &&
                std::ranges::none_of(world.missionBoard->offers, [&](const auto &item) { return item.mission.id == mission.id; }) &&
                world.messages.size() > before.messages.size() &&
                std::ranges::count_if(std::span(world.messages).subspan(before.messages.size()), [](const auto &message) {
                    return message.subject.key == "hacker-elite:plot.infiltration.confirmed";
                }) == 1,
            "The co-due claim and expiry lost the ordered awards, draws or deadlines");
    game.save(storage, content);
    auto saved = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(world), "The co-due claim and expiry changed on reopen");
}

void verifyInfiltrationReply(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                             const Resources::Reader &reader, const SessionMission &mission) {
    auto &world = *game.state();
    const auto expiry = campaignEvent(world, {4, 15});
    const auto &delivery = mission.links[1];
    const SessionDraft claim{mission.contact, "Research delivery", formatSessionText(content, "en", mission.description), {}};
    const auto bank = [&](SessionState &state) -> FileBank & {
        return *std::ranges::find(state.hosts, delivery, &SessionHost::address)->files;
    };
    const auto confirmed = [&](const SessionMessage &message, std::int64_t units) {
        return message.sender == mission.contact && message.subject.key == "hacker-elite:plot.infiltration.confirmed" &&
            message.body.arguments == MessageArguments{{"player", world.profile.registration.name}, {"units", units}};
    };

    auto boardClaim = world;
    for (int part = 0; part < 3; ++part)
        require(bank(boardClaim).insert({"ARC-REVELATION " + std::to_string(part) + ".dat", 1, 10}).has_value(),
                "Could not stage a Revelation delivery for the board offer");
    for (const bool accepted : {false, true})
        verifyInfiltrationAtExpiry(content, reader, boardClaim, mission, claim, accepted);
    const auto deliveryBeforeClaim = bank(boardClaim);
    SessionRandom boardRandom(world.randomSeed);
    const auto boardBulletin = world.date + 3600 * (2 + scaledCampaignDraw(boardRandom, 6));
    require(runPlotReply(content, boardClaim, claim.to, claim).handled &&
                boardClaim.missionBoard == world.missionBoard && boardClaim.missions == world.missions &&
                boardClaim.account == world.account && boardClaim.progress == world.progress &&
                boardClaim.mail->uplinkScore == world.mail->uplinkScore &&
                boardClaim.mail->neuromancerScore == world.mail->neuromancerScore &&
                bank(boardClaim) == deliveryBeforeClaim && boardClaim.messages.size() == world.messages.size() + 1 &&
                confirmed(boardClaim.messages.back(), 30) &&
                boardClaim.campaignState.get(baseCampaignOwner, "infiltration-resolved") == 1 &&
                boardClaim.campaignProgramVersion("faith") == *world.campaignProgramVersion("faith") + 1.0f &&
                boardClaim.randomSeed == boardRandom.state() && campaignEvent(boardClaim, {4, 6}).date == boardBulletin &&
                campaignEvent(boardClaim, {4, 15}) == expiry,
            "A research claim before acceptance lost its separate progression or paid without an assignment");
    auto repeatClaim = boardClaim;
    require(runPlotReply(content, repeatClaim, claim.to, claim).handled && repeatClaim.sameWorld(boardClaim),
            "A repeated research claim advanced the unaccepted offer");
    verifyArunmorExpiry(content, boardClaim, 3, 15, 6, "infiltration-resolved", 2.0f, true);

    assignMissionOffer(content, world, mission.id, std::nullopt, {});
    verifyArunmorExpiry(content, world, 3, 15, 6, "infiltration-resolved", 2.0f, false);
    auto rejected = world;
    require(bank(rejected).insert({"ARC-REVELATION 0.dat", 1, 10, 5}).has_value(), "Could not stage encrypted research");
    const auto retry = [&](SessionState &candidate, std::string_view subject) {
        const auto before = candidate;
        require(runPlotReply(content, candidate, claim.to, claim).handled && candidate.messages.size() == before.messages.size() + 1 &&
                    candidate.messages.back().subject.key == subject && candidate.missions == before.missions &&
                    candidate.account == before.account && candidate.campaignState == before.campaignState &&
                    candidate.worldSchedule == before.worldSchedule && candidate.randomSeed == before.randomSeed,
                "An invalid Revelation delivery paid or advanced the assignment");
    };
    retry(rejected, "hacker-elite:plot.infiltration.retry");
    auto missing = world;
    std::ranges::find(missing.companyWorld->computers, delivery, &SessionComputer::address)->name = "Unavailable delivery site";
    retry(missing, "hacker-elite:plot.inquiry.unavailable");
    auto both = claim;
    both.body += "\n" + content.catalogs().lookup("en", "hacker-elite:plot.leader.assignment").message.text;
    auto competing = rejected;
    require(runPlotReply(content, competing, both.to, both).handled && competing.sameWorld(rejected),
            "The Revelation claim ran before the resolved controlled test claim");

    for (const auto [units, gain] : {std::pair{29, 0}, std::pair{30, 1}, std::pair{90, 3}}) {
        auto candidate = world;
        auto &files = bank(candidate);
        files.grow(files.memory().size() + units);
        require(files.insert({"ARC-REVELATION 9.dat", 1, units}).has_value(), "Could not stage a Revelation scoring boundary");
        const auto original = files;
        require(runPlotReply(content, candidate, claim.to, claim).handled &&
                    candidate.account.balance == world.account.balance + mission.payment &&
                    candidate.campaignProgramVersion("faith") == *world.campaignProgramVersion("faith") + float(gain) &&
                    files == original && std::ranges::any_of(candidate.messages, [&](const auto &m) { return confirmed(m, units); }),
                "A Revelation scoring boundary changed the payment, version gain or bank contents");
    }

    auto &files = bank(world);
    const auto discarded = files.insert({"Discarded upload", 1, 1});
    require(discarded.has_value(), "Could not stage a sparse Revelation delivery bank");
    for (int index = 0; index < 6; ++index) {
        const FileData encrypted{"ARC-REVELATION " + std::to_string(index) + ".dat", 1, 10, 5, 0, 1.0f, 0};
        const auto &rows = world.findHost(mission.links[0])->files->entries();
        const auto source = std::ranges::find_if(rows, [&](const auto &row) { return row && row->data == encrypted; });
        require(source != rows.end(), "An issued Revelation fragment is unavailable");
        auto readable = (*source)->data;
        readable.encrypted = 0;
        require(files.insert(std::move(readable)).has_value(), "Could not place a readable Revelation fragment");
    }
    require(files.insert({"Duplicate-REVELATION +0.dat", 1, 5}).has_value() &&
                files.insert({"Encrypted-REVELATION 7.dat", 1, 1, 5}).has_value() &&
                files.insert({"Outside-REVELATION 10.dat", 1, 1}).has_value() &&
                files.insert({"Invalid-REVELATION word.dat", 1, 1}).has_value() && files.erase(*discarded),
            "Could not stage Revelation delivery decoys and a hole");

    world.uplinkRating = 6;
    world.mail->uplinkScore = 85;
    auto queued = game.prepareMailSend(claim, "en");
    require(queued.outcome() == MailAdmission::Queued, "Could not send the Revelation research claim");
    game.commitMailSend(queued);
    const auto submission = world.mail->pending.back().id;
    ++world.date;
    world.worldNextUpdate = world.date - 1;
    const auto before = world;
    auto direct = before;
    SessionRandom random(world.randomSeed);
    const auto expected = world.date + 3600 * (2 + scaledCampaignDraw(random, 6));
    require(runPlotReply(content, direct, claim.to, claim).handled && direct.randomSeed == random.state() &&
                campaignEvent(direct, {4, 6}).date == expected &&
                campaignEvent(direct, {4, 6}).sequence == before.worldSchedule->nextSequence,
            "The Revelation delivery changed the exact bulletin draw");

    auto paid = game.prepareWorldUpdate();
    require(world.sameWorld(before), "Revelation settlement was visible before commit");
    game.commitSecurity(paid);
    const auto followup = campaignEvent(world, {4, 6});
    const auto confirmation = std::ranges::find_if(world.messages, [&](const auto &message) { return confirmed(message, 60); });
    const auto promotion = std::ranges::find_if(world.messages, [&](const auto &message) {
        return message.subject.key == "hacker-elite:mail.uplink.subject" && message.id >= before.mail->nextMessageId;
    });
    const auto difficulty = static_cast<std::int32_t>(mission.difficulty);
    require(world.account.balance == before.account.balance + mission.payment && world.progress->completedObjectives.contains(3) &&
                world.mail->uplinkScore == before.mail->uplinkScore + difficulty &&
                world.mail->neuromancerScore == before.mail->neuromancerScore + difficulty &&
                confirmation != world.messages.end() && promotion != world.messages.end() && confirmation->id < promotion->id &&
                world.campaignState.get(baseCampaignOwner, "infiltration-resolved") == 1 &&
                world.campaignProgramVersion("faith") == *before.campaignProgramVersion("faith") + 2.0f &&
                std::ranges::none_of(world.missions, [&](const auto &row) { return row.id == mission.id; }) &&
                std::ranges::none_of(world.mail->pending, [&](const auto &row) { return row.id == submission; }) &&
                world.findHost(delivery)->files == before.findHost(delivery)->files &&
                campaignEvent(world, {4, 15}) == expiry && world.worldSchedule->pendingPlots == before.worldSchedule->pendingPlots,
            "The Revelation payment changed the count, mail order, bank or parallel deadlines");

    game.save(storage, content);
    auto saved = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(world), "Revelation settlement changed on reopen");
    auto replay = *saved.state();
    require(runPlotReply(content, replay, claim.to, claim).handled && replay.sameWorld(world),
            "Repeating the Revelation claim paid again");
    game.publish(saved, content);
    auto &report = *game.state();
    report.date = followup.date + 1;
    report.worldNextUpdate = followup.date;
    auto news = game.prepareWorldUpdate();
    game.commitSecurity(news);
    require(report.plotPhase == PlotScene{4, 6} && std::ranges::any_of(*report.news, [&](const auto &story) {
                const auto *headline = std::get_if<SessionText>(&story.headline);
                return story.type == 0 && story.date == report.date && headline &&
                       headline->key == "hacker-elite:plot.infiltration.news-headline";
            }) && std::ranges::none_of(report.worldSchedule->events, [](const auto &event) { return event.plotScene() == PlotScene{4, 6}; }),
            "The saved Revelation research bulletin did not publish once");
    verifyShinyHammerIssue(game, content, storage, reader);
}

void verifyMissingAct4Delivery(const ContentSet &content, const Resources::Reader &reader, const SessionState &world,
                               const WorldEvent &deadline, const std::string &target, const std::string &source,
                               std::string_view name) {
    auto remaining = *world.worldSchedule;
    const auto due = remaining.detachDue(world.date);
    require(std::ranges::count(due, deadline) == 1, "Expected the pending delivery scene to be due");
    for (const auto &site : {target, source}) {
        auto before = world;
        std::ranges::find(before.companyWorld->computers, site, &SessionComputer::address)->name = "Unavailable delivery site";
        auto candidate = before;
        auto schedule = remaining;
        candidate.worldSchedule.reset();
        (void)runPlotScene(content, candidate, schedule, *deadline.plotScene(), {});
        candidate.worldSchedule = std::move(schedule);
        require(candidate.plotPhase == deadline.plotScene() && candidate.worldSchedule == remaining &&
                    candidate.hosts == before.hosts && candidate.companyWorld == before.companyWorld &&
                    candidate.missions == before.missions && candidate.missionBoard == before.missionBoard &&
                    candidate.links == before.links && candidate.codes == before.codes && candidate.randomSeed == before.randomSeed,
                "An absent Act 4 delivery site changed files, accounts, grants or deadlines");
        require(candidate.messages.size() == before.messages.size() + 2, "An absent delivery site did not send both notices");
        for (const auto &notice : std::span(candidate.messages).last(2)) {
            require(notice.sender == "Problems@UplinkCorporation.net" && notice.date == candidate.date &&
                        notice.subject.key == "hacker-elite:plot.inquiry.unavailable" &&
                        notice.links.empty() && notice.codes.empty(), "An absent delivery site sent an unexpected notice");
        }
        const auto branch = saveCampaignBranch(content, candidate, std::string(name) + (site == source ? "-missing-source" : "-missing-target"));
        const auto reopened = prepareSession(branch, content, candidate.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(candidate), "The failed delivery or its notices changed on reopen");
    }
}

enum class ArunmorDelivery { ControlledTest, Infiltration };

struct ArunmorExpiryExpectation {
    PlotScene expiry;
    PlotScene bulletin;
    std::string_view branchName;
    std::string_view resolution;
    float faithGain;
};

void verifyArunmorExpiryOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                              SessionState checkpoint, const SessionMissionOffer &offer,
                                              const ArunmorExpiryExpectation &expected);

void verifyArunmorDeliveryOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                                SessionState checkpoint, std::uint32_t deadline, ArunmorDelivery delivery,
                                                const SessionMission *tracer = nullptr);

void checkInfiltrationMission(const SessionState &state, const SessionMission &mission, const std::string &target,
                              const std::string &source, bool direct, int copies = 1) {
    constexpr auto objective = std::optional{3u};
    require(mission.type == 0 && mission.specialMission == objective && mission.difficulty == 10 &&
                mission.payment == 30000 && mission.contact == "internal@Arunmor.net" && mission.contactTerms &&
                mission.contactTerms->maximumPayment == 33000 && mission.links == std::vector{target, source} &&
                mission.codes.size() == 1 && mission.codes.front().address == source,
            "The infiltration briefing lost its terms, links or code");
    const auto code = parseAccessCode(mission.codes.front().value);
    require(code && code->hasName && code->code == "infiltrate", "The infiltration code has the wrong credentials");
    const auto *account = state.findComputer(source)->records.first("Name", code->key);
    require(account && account->field("Security") && *account->field("Security") == "3" &&
                (std::ranges::find(state.codes, mission.codes.front()) != state.codes.end()) == direct &&
                mission.details.arguments == MessageArguments{{"computer", "ARC Local Area Network"}, {"target", target},
                    {"source_computer", "Arunmor File Server"}, {"source", source}, {"login", std::string(code->key)},
                    {"password", "infiltrate"}, {"contact", mission.contact}},
            "The infiltration account, briefing or access publication differs");
    const auto &files = *state.findHost(target)->files;
    for (int index = 0; index < 9; ++index) {
        const FileData fragment{"ARC-REVELATION " + std::to_string(index) + ".dat", 1, 10, 5, 0, 1.0f, 0};
        require(std::ranges::count_if(files.entries(), [&](const auto &entry) { return entry && entry->data == fragment; }) == copies,
                "The ARC LAN lost an encrypted Revelation fragment");
    }
}

void verifyInfiltrationIssue(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                             const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {4, 3});
    verifyArunmorDeliveryOrdinaryNotifications(content, reader, world, deadline.date, ArunmorDelivery::Infiltration);
    const auto computerAddress = [&](std::string_view name) {
        const auto site = std::ranges::find(world.companyWorld->computers, name, &SessionComputer::name);
        require(site != world.companyWorld->computers.end(), "The infiltration fixture lacks one of its named sites");
        return site->address;
    };
    const auto target = computerAddress("ARC Local Area Network");
    const auto source = computerAddress("Arunmor File Server");
    constexpr auto objective = std::optional<std::uint32_t>{3};
    const auto offerFor = [](const SessionState &state) {
        return std::ranges::find_if(state.missionBoard->offers, [&](const auto &row) {
            return row.mission.specialMission == std::optional<std::uint32_t>{3};
        });
    };
    world.date = deadline.date;
    world.worldNextUpdate = world.date - 1;
    auto equal = game.prepareWorldUpdate();
    game.commitSecurity(equal);
    require(campaignEvent(world, {4, 3}) == deadline && offerFor(world) == world.missionBoard->offers.end(),
            "Infiltration ran at its equal-date tick");
    ++world.date;
    world.worldNextUpdate = deadline.date;
    const auto sequence = world.worldSchedule->nextSequence;
    const auto run = [&](SessionState &candidate) {
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        (void)runPlotScene(content, candidate, schedule, {4, 3}, {});
        require(candidate.plotPhase == PlotScene{4, 3}, "Infiltration did not set its phase");
        return schedule;
    };
    verifyMissingAct4Delivery(content, reader, world, deadline, target, source, "infiltration");
    for (const int faction : {-1, 0, 1}) {
        auto candidate = world;
        candidate.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        const bool direct = faction == 1;
        const auto server = std::ranges::find(candidate.companyWorld->computers, source, &SessionComputer::address);
        server->running = false;
        auto &bank = *std::ranges::find(candidate.hosts, target, &SessionHost::address)->files;
        bank = FileBank(19);
        const auto oldFile = bank.insert({"Prior research", 1, 19});
        require(oldFile.has_value(), "Could not fill the ARC LAN test bank");
        const auto schedule = run(candidate);
        const auto offer = offerFor(candidate);
        const auto assigned = std::ranges::find(candidate.missions, objective, &SessionMission::specialMission);
        require((offer != candidate.missionBoard->offers.end()) != direct && (assigned != candidate.missions.end()) == direct,
                "Infiltration was issued to the wrong faction destination");
        const auto &mission = direct ? *assigned : offer->mission;
        checkInfiltrationMission(candidate, mission, target, source, direct);
        require(!candidate.findComputer(source)->running && candidate.hosts.size() == world.hosts.size() &&
                    bank.memory().size() == 109 && bank.find(*oldFile) && bank.find(*oldFile)->data.title == "Prior research" &&
                    candidate.findHost(source)->files == world.findHost(source)->files,
                "Infiltration brought the server online or replaced either bank");

        SessionRandom random(world.randomSeed);
        std::string login = "tempaaaa";
        for (auto i = login.size(); i-- > 4;) login[i] = static_cast<char>('a' + scaledCampaignDraw(random, 26));
        if (!direct) {
            require(offer->minimumRating == 10 && offer->acceptRating == 99, "Infiltration lost its board ranks");
            const auto expiry = world.date + 7 * 86400 + 3600 * scaledCampaignDraw(random, 2);
            require(std::ranges::any_of(schedule.events, [&](const auto &event) {
                return event.plotScene() == PlotScene{4, 15} && event.date == expiry && event.sequence == sequence;
            }), "The infiltration offer did not retain board expiry");
        } else {
            require(std::ranges::none_of(schedule.events, [](const auto &event) { return event.plotScene() == PlotScene{4, 15}; }),
                    "The direct infiltration assignment scheduled board expiry");
        }
        const auto hammer = world.date + 4 * 86400 + 3600 * scaledCampaignDraw(random, 5);
        require(candidate.randomSeed == random.state() && schedule.pendingPlots == world.worldSchedule->pendingPlots &&
                    std::ranges::any_of(schedule.events, [&](const auto &event) {
                        return event.plotScene() == PlotScene{4, 9} && event.date == hammer && event.sequence == sequence + (direct ? 0 : 1);
                    }) && mission.codes.front().value == userIdAccessCode(login, "infiltrate"),
                "Infiltration changed the account draw or deadline order");
    }

    const auto repeated = repeatArunmorOffer(content, world, 3, 9, 15);
    for (const auto &row : repeated.missionBoard->offers)
        if (row.mission.specialMission == 3) checkInfiltrationMission(repeated, row.mission, target, source, false, 2);
    require(repeated.findHost(source)->files == world.findHost(source)->files,
            "Repeating Infiltration changed the delivery bank");
    verifyArunmorExpiry(content, repeated, 3, 15, 6, "infiltration-resolved", 2.0f, true);

    const auto before = world;
    auto issued = game.prepareWorldUpdate();
    require(world.sameWorld(before), "Infiltration published before world commit");
    game.commitSecurity(issued);
    const auto offer = offerFor(world);
    require(offer != world.missionBoard->offers.end() && world.plotPhase == PlotScene{4, 3},
            "The saved infiltration deadline did not publish the offer");
    checkInfiltrationMission(world, offer->mission, target, source, false);
    const auto mission = offer->mission;
    game.save(storage, content);
    auto saved = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(world), "Infiltration files, credentials or deadlines changed on reopen");
    game.publish(saved, content);
    verifyInfiltrationReply(game, content, storage, reader, mission);
}

void verifyJuryReply(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                     const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto mission = *std::ranges::find(world.missions, std::optional<std::uint32_t>{7}, &SessionMission::specialMission);
    const auto &bank = mission.links[0];
    const auto &home = mission.links[1];
    const auto person = world.findPerson(static_cast<PersonId>(*world.campaignState.get(baseCampaignOwner, "jury-target")))->name;
    const auto relay = std::ranges::find_if(world.companyWorld->computers, [&](const auto &site) {
        return site.address != bank && site.address != home && site.security.type == 2 && site.logs.has_value();
    });
    require(relay != world.companyWorld->computers.end(), "The jury fixture lacks a relay");
    const auto relayAddress = relay->address;
    const auto site = [](SessionState &state, std::string_view address) -> SessionComputer & {
        return *std::ranges::find(state.companyWorld->computers, address, &SessionComputer::address);
    };
    const auto logs = [&](SessionState &state, std::string_view address) -> AccessLogBank & { return *site(state, address).logs; };
    const auto incident = world.date - 120;
    const auto suspicious = [&](std::string source, std::int32_t type = 2) {
        return AccessLog{incident, std::move(source), "Unrelated account", type, 9, {}};
    };
    const auto route = [&](SessionState &state, std::string_view address, std::int32_t type) {
        const auto original = AccessLog{incident, home, "Route", type, 0, {bank, {}, {}}};
        auto marker = original;
        marker.type = -1;
        site(state, address).logs = AccessLogBank::restore({{marker, original}});
    };
    const SessionDraft claim{mission.contact, "Bank evidence", formatSessionText(content, "en", mission.description), {}};
    const auto retry = [&](SessionState &candidate, std::string_view subject) {
        const auto before = candidate;
        const auto reply = runPlotReply(content, candidate, claim.to, claim);
        require(reply.handled &&
                    candidate.messages.size() == before.messages.size() + 1 && candidate.messages.back().subject.key == subject &&
                    candidate.account == before.account && candidate.missions == before.missions && candidate.campaignState == before.campaignState &&
                    candidate.worldSchedule == before.worldSchedule && candidate.randomSeed == before.randomSeed,
                "A jury retry lost its feedback or advanced the assignment");
        return reply.effects.computerLogsChanged;
    };
    auto missing = world;
    site(missing, home).name = "Unavailable home";
    retry(missing, "hacker-elite:plot.inquiry.unavailable");
    auto noEvidence = world;
    site(noEvidence, bank).logs.emplace();
    logs(noEvidence, bank).append(suspicious(home, 1));
    logs(noEvidence, bank).append(suspicious(""));
    noEvidence.news->push_back({world.date, 2, person, relayAddress, "Other bank"});
    noEvidence.news->push_back({world.date, 2, "Other person", bank, "Other person"});
    noEvidence.news->push_back({world.date, 0, person, bank, "News without an arrest"});
    retry(noEvidence, "hacker-elite:plot.jury.retry");

    auto wrong = world;
    site(wrong, bank).logs.emplace();
    logs(wrong, bank).append(suspicious(relayAddress));
    route(wrong, relayAddress, 4);
    require(retry(wrong, "hacker-elite:plot.jury.wrong-person") &&
                logs(wrong, relayAddress).entries().front().visible->type == 4 &&
                logs(wrong, bank).entries().front().visible->suspicious == 9,
            "A failed jury trace lost its relay recovery or cleared the bank suspicion");
    auto arrest = wrong;
    arrest.news->push_back({world.date - 86400, 2, person, bank, "Matching arrest"});
    auto unknownName = arrest;
    unknownName.plotPersonNames.at("jury-target") = "Unavailable Jury target";
    retry(unknownName, "hacker-elite:plot.inquiry.unavailable");
    const auto other = std::ranges::find_if(world.population->people, [&](const auto &candidate) {
        return candidate.name != person;
    });
    require(other != world.population->people.end(), "The Jury fixture needs a different Person ID");
    for (bool legacy : {false, true}) {
        auto candidate = arrest;
        if (legacy)
            candidate.plotPersonNames.erase("jury-target");
        else
            candidate.campaignState.set(baseCampaignOwner, "jury-target", other->id);
        candidate = decodeSessionRecord(encodeSessionRecord(candidate, content), world.profile, content);
        require(runPlotReply(content, candidate, claim.to, claim).handled &&
                    candidate.account.balance == world.account.balance + mission.payment &&
                    logs(candidate, bank) == logs(wrong, bank) && candidate.progress->completedObjectives.contains(7),
                "The matching arrest did not settle against the persisted Jury selection");
    }

    auto both = claim;
    both.body += "\n" + content.catalogs().lookup("en", "hacker-elite:plot.darwin.assignment").message.text;
    auto competing = world;
    require(runPlotReply(content, competing, both.to, both).handled && competing.sameWorld(world),
            "A jury claim ran before the resolved Darwin claim in the same reply");

    const auto dialUp = std::ranges::find_if(world.hosts, [&](const auto &host) {
        if (!host.lanDialUp || host.lanDialUp->computer == bank || host.lanDialUp->computer == home) return false;
        const auto *computer = world.computerAt(host.address);
        return computer && computer->logs.has_value();
    });
    require(dialUp != world.hosts.end(), "The jury fixture lacks a dial-up relay");
    const auto dialledAddress = dialUp->address;
    const auto physicalRelay = dialUp->lanDialUp->computer;
    site(world, bank).logs.emplace();
    logs(world, bank).append(suspicious(home, 1));
    logs(world, bank).append(suspicious(dialledAddress));
    logs(world, bank).append(suspicious(dialledAddress));
    route(world, physicalRelay, 5);
    world.setCampaignProgramVersion("faith", 0.5f);
    world.uplinkRating = 6;
    world.mail->uplinkScore = 85;
    auto queued = game.prepareMailSend(claim, "en");
    require(queued.outcome() == MailAdmission::Queued, "Could not queue the jury reply");
    game.commitMailSend(queued);
    const auto submission = world.mail->pending.back().id;
    ++world.date;
    world.worldNextUpdate = world.date - 1;
    const auto before = world;
    auto direct = before;
    SessionRandom random(world.randomSeed);
    const auto expected = world.date + 3600 * (2 + scaledCampaignDraw(random, 6));
    const auto checked = runPlotReply(content, direct, claim.to, claim);
    require(checked.handled && checked.effects.computerLogsChanged && direct.randomSeed == random.state() &&
                campaignEvent(direct, {4, 11}).date == expected &&
                campaignEvent(direct, {4, 11}).sequence == before.worldSchedule->nextSequence,
            "The jury reply changed the exact bulletin draw");

    auto paid = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The jury reply published before world commit");
    game.commitSecurity(paid);
    const auto followup = campaignEvent(world, {4, 11});
    const auto confirmation = std::ranges::find_if(world.messages, [](const auto &message) {
        return message.subject.key == "hacker-elite:plot.jury.confirmed";
    });
    const auto promotion = std::ranges::find_if(world.messages, [&](const auto &message) {
        return message.subject.key == "hacker-elite:mail.uplink.subject" && message.id >= before.mail->nextMessageId;
    });
    const auto difficulty = static_cast<std::int32_t>(mission.difficulty);
    const auto &bankLogs = logs(world, bank).entries();
    require(world.account.balance == before.account.balance + mission.payment && world.progress->completedObjectives.contains(7) &&
                world.mail->uplinkScore == before.mail->uplinkScore + difficulty &&
                world.mail->neuromancerScore == before.mail->neuromancerScore - difficulty &&
                confirmation != world.messages.end() && promotion != world.messages.end() && confirmation->id < promotion->id &&
                world.campaignState.get(baseCampaignOwner, "jury-resolved") == 1 && world.campaignProgramVersion("faith") == 0.2f &&
                std::ranges::none_of(world.missions, [&](const auto &row) { return row.id == mission.id; }) &&
                std::ranges::none_of(world.mail->pending, [&](const auto &row) { return row.id == submission; }) &&
                bankLogs[0].visible->suspicious == 9 && bankLogs[1].visible->source == dialledAddress &&
                bankLogs[1].visible->suspicious == 0 && bankLogs[1].original->suspicious == 0 &&
                bankLogs[2].visible->suspicious == 9 && logs(world, physicalRelay).entries().front().visible->type == 5 &&
                world.worldSchedule->pendingPlots == before.worldSchedule->pendingPlots,
            "The jury settlement changed its first match, recovery, reward or parallel deadline");
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "The jury settlement changed on reopen");
    auto replay = *reopened.state();
    require(runPlotReply(content, replay, claim.to, claim).handled && replay.sameWorld(world),
            "A repeated jury claim published a second outcome");
    game.publish(reopened, content);
    auto &report = *game.state();
    report.date = followup.date + 1;
    report.worldNextUpdate = followup.date;
    auto news = game.prepareWorldUpdate();
    game.commitSecurity(news);
    require(report.plotPhase == PlotScene{4, 11} && std::ranges::any_of(*report.news, [&](const auto &story) {
                const auto *headline = std::get_if<SessionText>(&story.headline);
                return story.type == 0 && story.date == report.date && headline && headline->key == "hacker-elite:plot.jury.news-headline";
            }) && std::ranges::none_of(report.worldSchedule->events, [](const auto &event) { return event.plotScene() == PlotScene{4, 11}; }),
            "The saved jury bulletin did not publish once");
    verifyInfiltrationIssue(game, content, storage, reader);
}

SessionMission checkJuryAssignment(const SessionState &state, PersonId id, std::string_view address,
                                    std::uint32_t previous = 0) {
    const auto mission = std::ranges::find_if(state.missions, [&](const auto &row) {
        return row.specialMission == 7 && row.id != previous;
    });
    const auto &person = *state.findPerson(id);
    const auto &bank = *state.findComputer(address);
    const auto savedBank = state.campaignState.getText(baseCampaignOwner, "jury-bank");
    const std::vector links{bank.address, person.localHost};
    const MessageArguments args{{"person", person.name}, {"home", person.localHost}, {"computer", bank.name},
                                {"target", bank.address}, {"contact", std::string("internal@ARC.net")}};
    require(mission != state.missions.end() && mission->type == 0 && mission->difficulty == 10 &&
                mission->payment == 20000 && mission->contact == "internal@ARC.net" && mission->details.arguments == args &&
                mission->links == links && mission->codes.empty() &&
                std::ranges::all_of(links, [&](const auto &link) { return std::ranges::find(state.links, link) != state.links.end(); }) &&
                state.campaignState.get(baseCampaignOwner, "jury-target") == id &&
                state.plotPersonNames.at("jury-target") == person.name && savedBank == bank.address &&
                state.campaignState.get(baseCampaignOwner, "jury-resolved").value_or(0) == 0,
            "The jury assignment lost its target, briefing, access or saved evidence");
    return *mission;
}

void verifyJuryOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                     SessionState checkpoint, std::uint32_t deadline) {
    constexpr PlotScene jury{4, 8}, research{4, 3};
    constexpr auto dispatch = WorldEventKind::NpcMissionDispatch;
    constexpr std::uint32_t hour = 3600;
    for (auto &person : checkpoint.population->people) person.targetable = false;
    for (auto &company : checkpoint.companyWorld->companies) company.mailboxTargetable = false;
    // Keep one available bank so the case measures the person fallback independently.
    std::string bank;
    for (auto &host : checkpoint.hosts) {
        const auto *computer = checkpoint.findComputer(host.address);
        if (!computer || !(computer->security.type & 8) || !computer->running ||
            !host.targetable.value_or(false) || computer->company == "Government") continue;
        if (bank.empty()) bank = host.address;
        else host.targetable = false;
    }
    require(!bank.empty(), "The Jury callback tie needs a running bank");
    isolateComputerActivity(checkpoint);
    checkpoint.campaignState.set(baseCampaignOwner, campaignFactionKey, -1);
    checkpoint.bootComplete = true;
    checkpoint.date = deadline;
    checkpoint.worldNextUpdate = deadline - 1;
    checkpoint.loanInterestNext = deadline;
    checkpoint.missionBoard->offers.clear();
    checkpoint.worldSchedule->events.clear();
    checkpoint.worldSchedule->pendingPlots.clear();
    checkpoint.worldSchedule->missionDueEnabled = true;
    const auto initialPeople = checkpoint.population->people.size();
    const auto firstBirth = checkpoint.population->nextPersonId;

    for (const bool juryFirst : {true, false}) {
        auto branch = checkpoint;
        auto &schedule = *branch.worldSchedule;
        if (juryFirst) schedule.insertPlotScene(deadline, jury);
        for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) schedule.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
        if (!juryFirst) schedule.insertPlotScene(deadline, jury);
        const auto storage = saveCampaignBranch(content, branch,
            juryFirst ? "jury-before-dispatch" : "dispatch-before-jury");
        auto opening = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opening, content);
        auto &world = *game.state();
        auto equal = game.prepareWorldUpdate();
        require(equal.dispatchesWorld(), "The Jury equality check did not reach the world scheduler");
        game.commitSecurity(equal);
        require(world.worldSchedule == schedule && world.population == branch.population && world.missions == branch.missions,
                "Jury or NPC dispatch ran at deadline equality");

        world.date = deadline + 1;
        world.worldNextUpdate = deadline;
        const auto before = world;
        auto due = game.prepareWorldUpdate();
        require(world.sameWorld(before), "The tied Jury selection published before commit");
        game.commitSecurity(due);
        const auto *target = world.findPerson(firstBirth);
        require(world.plotPhase == jury && target && target->targetable && target->agent.has_value() == !juryFirst &&
                    world.actorFacts(PersonActor{firstBirth})->status == 0 &&
                    world.population->people.size() == initialPeople + (juryFirst ? 2 : 1),
                "The Jury and NPC dispatch did not see the expected births");
        if (juryFirst) {
            const auto *investigator = world.findPerson(firstBirth + 1);
            require(target->ratings.uplink.value_or(0) == 0 && investigator && investigator->agent &&
                        world.actorFacts(PersonActor{investigator->id})->status == 0,
                    "NPC dispatch did not birth an Agent after Jury created its zero-rank target");
        }
        const auto mission = checkJuryAssignment(world, firstBirth, bank);
        const auto &next = campaignEvent(world, research);
        const auto earliest = world.date + 4 * 24 * hour;
        const auto &events = world.worldSchedule->events;
        require(next.date >= earliest && next.date < earliest + 12 * hour &&
                    (next.date - earliest) % hour == 0 && next.sequence >= schedule.nextSequence &&
                    std::ranges::count(events, std::optional{research}, &WorldEvent::plotScene) == 1 &&
                    std::ranges::none_of(events, [&](const auto &event) { return event.plotScene() == jury; }) &&
                    Test::firstScheduledDeadline(*world.worldSchedule, dispatch) == deadline + 8 * hour,
                "The tied Jury assignment lost its research successor or the next NPC dispatch");
        for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) {
            const auto event = std::ranges::find(events, kind, Test::StartupCampaign::fixtureNotificationKind);
            if (event == events.end() || std::ranges::count(events, kind, Test::StartupCampaign::fixtureNotificationKind) != 1 ||
                event->date <= world.date || event->sequence < schedule.nextSequence ||
                (juryFirst ? event->sequence <= next.sequence : event->sequence >= next.sequence))
                throw std::runtime_error("The Jury assignment lost or reordered the successor for " +
                                         std::string(worldEventKindName(kind)));
        }
        game.save(storage, content);
        auto reopened = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(world), "Reopening changed the Jury target, bank or deadline");

        auto claimWorld = *reopened.state();
        std::ranges::find(claimWorld.companyWorld->computers, bank, &SessionComputer::address)->logs.emplace();
        claimWorld.news->push_back({claimWorld.date, 2, target->name, bank, "Reported arrest"});
        const SessionDraft claim{mission.contact, "Bank evidence", formatSessionText(content, "en", mission.description), {}};
        auto legacyClaim = claimWorld;
        legacyClaim.campaignState = {};
        for (const auto &[owner, values] : claimWorld.campaignState.owners())
            for (const auto &[key, value] : values)
                if (owner != baseCampaignOwner || key != "jury-bank") legacyClaim.campaignState.set(owner, key, value);
        for (unsigned part = 0; part < 4; ++part) {
            std::int64_t value = 0;
            for (unsigned byte = 0; byte < 6 && part * 6 + byte < bank.size(); ++byte)
                value |= static_cast<std::int64_t>(static_cast<unsigned char>(bank[part * 6 + byte])) << (8 * byte);
            legacyClaim.campaignState.set(baseCampaignOwner, "jury-bank-" + std::to_string(part + 1), value);
        }
        legacyClaim = decodeSessionRecord(encodeSessionRecord(legacyClaim, content), legacyClaim.profile, content);
        require(!legacyClaim.campaignState.getText(baseCampaignOwner, "jury-bank"),
                "The legacy jury fixture already contained the new address field");
        require(runPlotReply(content, legacyClaim, claim.to, claim).handled, "The legacy jury claim was not handled");
        require(runPlotReply(content, claimWorld, claim.to, claim).handled &&
                    claimWorld.account.balance == world.account.balance + mission.payment &&
                    claimWorld.progress->completedObjectives.contains(7),
                "The reopened Jury assignment did not settle its saved bank evidence");
        require(legacyClaim.campaignState.get(baseCampaignOwner, "jury-resolved") == 1,
                "The legacy jury claim did not settle");
        legacyClaim.campaignState = claimWorld.campaignState;
        require(legacyClaim.sameWorld(claimWorld), "The legacy address changed Jury settlement");
    }
}

void verifyJuryScene(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                     const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {4, 8});
    verifyJuryOrdinaryNotifications(content, reader, world, deadline.date);
    const CompanyWorldSource source{[&] { return loadSessionMask(content, reader, world.profile.gateway.defcon); },
        [&](std::string_view key) { return reader.read(key); }};
    world.date = deadline.date;
    world.worldNextUpdate = world.date - 1;
    auto equal = game.prepareWorldUpdate();
    game.commitSecurity(equal);
    require(campaignEvent(world, {4, 8}) == deadline, "The jury scene ran at its equal-date tick");
    ++world.date;
    world.worldNextUpdate = deadline.date;
    const auto sequence = world.worldSchedule->nextSequence;

    const auto run = [&](SessionState &candidate) {
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        (void)runPlotScene(content, candidate, schedule, {4, 8}, source);
        require(candidate.plotPhase == PlotScene{4, 8}, "The jury scene did not set its phase");
        return schedule;
    };
    const auto hasDeadline = [](const WorldSchedule &schedule, std::uint32_t scene, std::uint32_t date, auto sequence) {
        return std::ranges::any_of(schedule.events, [&](const auto &event) {
            return event.plotScene() == PlotScene{4, scene} && event.date == date && event.sequence == sequence;
        });
    };
    const auto missionFor = [](const SessionState &state) {
        return std::ranges::find(state.missions, std::optional<std::uint32_t>{7}, &SessionMission::specialMission);
    };
    for (const auto [faction, faith, expected] : {std::tuple{0, 0.5f, 0.2f}, std::tuple{1, 2.5f, 1.5f}}) {
        auto candidate = world;
        candidate.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        candidate.setCampaignProgramVersion("faith", faith);
        const auto schedule = run(candidate);
        SessionRandom random(world.randomSeed);
        const auto bulletin = world.date + 3600 * scaledCampaignDraw(random, 3);
        const auto next = world.date + 4 * 86400 + 3600 * scaledCampaignDraw(random, 12);
        require(candidate.missions == world.missions && candidate.campaignProgramVersion("faith") == expected &&
                    candidate.campaignState.get(baseCampaignOwner, "jury-resolved") == 1 &&
                    hasDeadline(schedule, 11, bulletin, sequence) && hasDeadline(schedule, 3, next, sequence + 1) &&
                    candidate.randomSeed == random.state(),
                "The non-ARC jury scene changed its Faith floor or deadline order");
    }

    std::vector<PersonId> people;
    const auto &actors = world.actorWorld->order;
    for (const auto i : namePreorder(actors.size(), [&](auto index) { return world.actorFacts(actors[index])->name; })) {
        if (const auto *person = std::get_if<PersonActor>(&actors[i]);
            person && world.findPerson(person->person)->targetable && world.actorFacts(*person)->status == 0)
            people.push_back(person->person);
    }
    std::vector<std::string> banks;
    const auto &computers = world.companyWorld->computers;
    for (const auto i : namePreorder(computers.size(), [&](auto index) -> std::string_view { return computers[index].name; })) {
        const auto &site = *std::ranges::find(computers, computers[i].name, &SessionComputer::name);
        if ((site.security.type & 8) && site.running && world.findHost(site.address)->targetable == true && site.company != "Government")
            banks.push_back(site.address);
    }
    require(!people.empty() && !banks.empty(), "The jury fixture lacks an eligible population or bank index");
    SessionRandom random(world.randomSeed);
    const auto person = people[scaledCampaignDraw(random, people.size())];
    const auto &bank = banks[scaledCampaignDraw(random, banks.size())];
    const auto next = world.date + 4 * 86400 + 3600 * scaledCampaignDraw(random, 12);
    auto direct = world;
    const auto schedule = run(direct);
    const auto firstAssignment = checkJuryAssignment(direct, person, bank);
    require(direct.randomSeed == random.state() && hasDeadline(schedule, 3, next, sequence) &&
                schedule.pendingPlots == world.worldSchedule->pendingPlots,
            "The ARC jury assignment changed index order, draws or the common successor");

    direct.worldSchedule = schedule;
    direct.worldSchedule->insertPlotScene(direct.date, {4, 8});
    auto paired = decodeSessionRecord(encodeSessionRecord(direct, content), direct.profile, content);
    ++paired.date;
    const auto repeatSequence = paired.worldSchedule->nextSequence;
    const auto repeatPerson = people[scaledCampaignDraw(random, people.size())];
    const auto &repeatBank = banks[scaledCampaignDraw(random, banks.size())];
    const auto repeatDeadline = paired.date + 4 * 86400 + 3600 * scaledCampaignDraw(random, 12);
    paired.worldSchedule = run(paired);
    const auto secondAssignment = checkJuryAssignment(paired, repeatPerson, repeatBank, firstAssignment.id);
    require(secondAssignment.links != firstAssignment.links && paired.missions.size() == direct.missions.size() + 1 &&
                std::ranges::find(paired.missions, firstAssignment) != paired.missions.end() &&
                paired.randomSeed == random.state() && hasDeadline(*paired.worldSchedule, 3, next, sequence) &&
                hasDeadline(*paired.worldSchedule, 3, repeatDeadline, repeatSequence),
            "The second jury issue replaced the first grant or deadline");

    auto claimWorld = decodeSessionRecord(encodeSessionRecord(paired, content), paired.profile, content);
    require(claimWorld.sameWorld(paired), "The paired jury assignments or deadlines changed on reopen");
    std::ranges::find(claimWorld.companyWorld->computers, repeatBank, &SessionComputer::address)->logs.emplace();
    const SessionDraft claim{firstAssignment.contact, "Bank evidence", formatSessionText(content, "en", firstAssignment.description), {}};
    claimWorld.news->push_back({claimWorld.date, 2, claimWorld.findPerson(person)->name, bank, "Earlier arrest"});
    require(runPlotReply(content, claimWorld, claim.to, claim).handled &&
                claimWorld.messages.back().subject.key == "hacker-elite:plot.jury.retry" &&
                claimWorld.account == paired.account && claimWorld.missions == paired.missions,
            "The first jury selection still qualified after the second assignment");
    claimWorld.news->push_back({claimWorld.date, 2, claimWorld.findPerson(repeatPerson)->name, repeatBank, "Latest arrest"});
    require(runPlotReply(content, claimWorld, claim.to, claim).handled &&
                claimWorld.account.balance == paired.account.balance + firstAssignment.payment &&
                claimWorld.progress->completedObjectives.contains(7) &&
                std::ranges::find(claimWorld.missions, firstAssignment) == claimWorld.missions.end() &&
                std::ranges::find(claimWorld.missions, secondAssignment) != claimWorld.missions.end() &&
                std::ranges::count(claimWorld.worldSchedule->events, std::optional{PlotScene{4, 11}}, &WorldEvent::plotScene) == 1,
            "The latest jury selection did not settle just the first assignment and queue one bulletin");
    auto award = decodeSessionRecord(encodeSessionRecord(claimWorld, content), claimWorld.profile, content);
    require(runPlotReply(content, award, claim.to, claim).handled && award.sameWorld(claimWorld),
            "A repeated jury claim changed the award or consumed the remaining assignment");

    auto missing = world;
    std::ranges::find(missing.companyWorld->computers, world.findPerson(person)->localHost, &SessionComputer::address)->name =
        "Unavailable home";
    const auto previousBank = direct.campaignState.getText(baseCampaignOwner, "jury-bank");
    missing.campaignState.set(baseCampaignOwner, "jury-bank", *previousBank);
    auto remaining = *missing.worldSchedule;
    const auto due = remaining.detachDue(missing.date);
    require(std::ranges::count(due, deadline) == 1, "The pending jury failure has no due scene");
    missing.worldSchedule = run(missing);
    SessionRandom failed(world.randomSeed);
    (void)scaledCampaignDraw(failed, people.size());
    require(missing.worldSchedule == remaining && missing.missions == world.missions && missing.links == world.links &&
                missing.codes == world.codes && missing.missionBoard == world.missionBoard && missing.randomSeed == failed.state() &&
                missing.campaignState.get(baseCampaignOwner, "jury-target") == person &&
                missing.plotPersonNames.at("jury-target") == world.findPerson(person)->name,
            "A missing jury home did not stop before the bank draw");
    require(missing.campaignState.getText(baseCampaignOwner, "jury-bank") == previousBank,
            "A missing jury home changed the prior bank address");
    require(missing.messages.size() == world.messages.size() + 1 &&
                missing.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable" &&
                missing.messages.back().date == missing.date,
            "A missing jury home did not send one dated compatibility notice");
    const auto missingStorage = saveCampaignBranch(content, missing, "jury-missing-home");
    const auto reopenedMissing = prepareSession(missingStorage, content, missing.profile, {}, {}, nullptr, reader);
    require(reopenedMissing.state()->sameWorld(missing), "The jury failure, target or prior bank changed on reopen");

    auto empty = world;
    for (auto &person : empty.population->people) person.targetable = false;
    for (auto &host : empty.hosts) host.targetable = false;
    const auto hasBankName = [&](const SessionCompany &company) {
        const auto name = company.name + " International Bank";
        return std::ranges::find(world.companyWorld->computers, name, &SessionComputer::name) !=
            world.companyWorld->computers.end();
    };
    auto shadowed = empty;
    // The person's financial record needs a bank before the mission selects one.
    for (auto &company : empty.companyWorld->companies)
        if (hasBankName(company)) company.type = 0;
    for (auto &company : shadowed.companyWorld->companies)
        if (!hasBankName(company)) company.type = 0;

    const auto population = empty.population->people.size();
    const auto bankCount = empty.financial->banks.size();
    const auto fallback = run(empty);
    const auto assignment = missionFor(empty);
    const auto born = empty.population->people.back().id;
    const auto account = std::ranges::find(empty.financial->people, born, &SessionPersonFinancial::person);
    require(empty.population->people.size() == population + 1 && empty.financial->banks.size() == bankCount + 1 &&
                assignment != empty.missions.end() && !empty.population->people.back().agent &&
                account != empty.financial->people.end() && account->accounts.size() == 1 &&
                account->accounts.front().bank == assignment->links.front() &&
                empty.findComputer(assignment->links.front())->security.type == 8 && fallback.nextSequence == sequence + 1,
            "The empty jury pools did not create a person and a usable bank");
    checkJuryAssignment(empty, born, assignment->links.front());

    const auto beforeCollision = shadowed;
    bool rejected = false;
    try { (void)run(shadowed); }
    catch (const ScriptError &error) {
        rejected = error.reason == ScriptFailure::Runtime &&
            std::string_view(error.what()).find("host.create_scene_person") != std::string_view::npos;
    }
    require(rejected && shadowed.population == beforeCollision.population && shadowed.financial == beforeCollision.financial &&
                shadowed.companyWorld == beforeCollision.companyWorld && shadowed.hosts == beforeCollision.hosts &&
                shadowed.missions == beforeCollision.missions,
            "A shadowed bank published a birth, account or Jury assignment");

    const auto before = world;
    auto issued = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The jury assignment published before world commit");
    game.commitSecurity(issued);
    const auto assignmentLive = missionFor(world);
    const auto selected = world.campaignState.get(baseCampaignOwner, "jury-target");
    require(world.plotPhase == PlotScene{4, 8} && assignmentLive != world.missions.end() && selected &&
                assignmentLive->links.size() == 2 &&
                std::ranges::any_of(world.worldSchedule->events, [](const auto &event) { return event.plotScene() == PlotScene{4, 3}; }),
            "The saved jury deadline did not issue the assignment and queue its successor");
    checkJuryAssignment(world, static_cast<PersonId>(*selected), assignmentLive->links.front());
    game.save(storage, content);
    auto saved = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(world), "The jury targets, links or deadline changed on reopen");
    game.publish(saved, content);
    verifyJuryReply(game, content, storage, reader);
}

void verifyLeaderReply(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                       const Resources::Reader &reader, const SessionMission &mission) {
    auto &world = *game.state();
    verifyArunmorExpiry(content, world, 2, 14, 5, "leader-resolved", 1.0f, true);

    const auto expiry = campaignEvent(world, {4, 14});
    const auto &target = mission.links.front();
    const auto site = [&](SessionState &state) -> SessionComputer & {
        return *std::ranges::find(state.companyWorld->computers, target, &SessionComputer::address);
    };
    site(world).revelationVersion = 0.0f;
    site(world).revelationDate.reset();
    if (world.plotInfections) std::erase(*world.plotInfections, target);
    const SessionDraft claim{mission.contact, "Controlled test report", formatSessionText(content, "en", mission.description), {}};

    auto boardClaim = world;
    SessionRandom boardRandom(world.randomSeed);
    const auto boardBulletin = world.date + 3600 * (2 + scaledCampaignDraw(boardRandom, 6));
    require(runPlotReply(content, boardClaim, claim.to, claim).handled &&
                boardClaim.missionBoard == world.missionBoard && boardClaim.missions == world.missions &&
                boardClaim.account == world.account && boardClaim.progress == world.progress &&
                boardClaim.mail->uplinkScore == world.mail->uplinkScore &&
                boardClaim.mail->neuromancerScore == world.mail->neuromancerScore &&
                boardClaim.messages.size() == world.messages.size() + 1 &&
                boardClaim.messages.back().subject.key == "hacker-elite:plot.leader.confirmed" &&
                boardClaim.campaignState.get(baseCampaignOwner, "leader-resolved") == 1 &&
                boardClaim.campaignProgramVersion("faith") == *world.campaignProgramVersion("faith") + 1.0f &&
                boardClaim.randomSeed == boardRandom.state() && campaignEvent(boardClaim, {4, 5}).date == boardBulletin &&
                campaignEvent(boardClaim, {4, 14}) == expiry,
            "A Leader claim before acceptance lost its separate progression or paid without an assignment");
    verifyArunmorExpiry(content, boardClaim, 2, 14, 5, "leader-resolved", 1.0f, true);

    assignMissionOffer(content, world, mission.id, std::nullopt, {});
    verifyArunmorExpiry(content, world, 2, 14, 5, "leader-resolved", 1.0f, false);
    auto unknown = world;
    site(unknown).revelationVersion.reset();
    const auto unknownBefore = unknown;
    require(runPlotReply(content, unknown, claim.to, claim).handled && unknown.sameWorld(unknownBefore),
            "The controlled test accepted an unknown infection value");
    auto missing = world;
    site(missing).name = "Unavailable Arunmor site";
    require(runPlotReply(content, missing, claim.to, claim).handled && missing.messages.size() == world.messages.size() + 1 &&
                missing.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable" &&
                missing.account == world.account && missing.missions == world.missions && missing.worldSchedule == world.worldSchedule,
            "A missing controlled test site did not produce only the compatibility notice");
    auto both = claim;
    both.body += "\n" + content.catalogs().lookup("en", "hacker-elite:plot.tracer.assignment").message.text;
    auto competing = world;
    require(runPlotReply(content, competing, both.to, both).handled && competing.sameWorld(world),
            "The controlled test claim ran before the resolved Tracer claim in the same reply");

    world.uplinkRating = 6;
    world.mail->uplinkScore = 85;
    auto queued = game.prepareMailSend(claim, "en");
    require(queued.outcome() == MailAdmission::Queued, "Could not send the controlled test claim");
    game.commitMailSend(queued);
    const auto submission = world.mail->pending.back().id;
    ++world.date;
    world.worldNextUpdate = world.date - 1;
    const auto before = world;
    auto direct = before;
    direct.progress->completedObjectives.insert(2);
    SessionRandom random(before.randomSeed);
    const auto expectedDeadline = before.date + 3600 * (2 + scaledCampaignDraw(random, 6));
    require(runPlotReply(content, direct, claim.to, claim).handled && direct.randomSeed == random.state() &&
                campaignEvent(direct, {4, 5}).date == expectedDeadline &&
                campaignEvent(direct, {4, 5}).sequence == before.worldSchedule->nextSequence &&
                direct.account.balance == before.account.balance + mission.payment &&
                std::ranges::none_of(direct.missions, [&](const auto &row) { return row.id == mission.id; }),
            "The controlled test lost its award or exact follow-up deadline with completion already recorded");
    auto payment = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The controlled test settled before the live mail commit");
    game.commitSecurity(payment);
    const auto confirmation = std::ranges::find_if(world.messages, [&](const auto &message) {
        return message.sender == mission.contact && message.subject.key == "hacker-elite:plot.leader.confirmed";
    });
    const auto promotion = std::ranges::find_if(world.messages, [&](const auto &message) {
        return message.subject.key == "hacker-elite:mail.uplink.subject" && message.id >= before.mail->nextMessageId;
    });
    const auto difficulty = static_cast<std::int32_t>(mission.difficulty);
    const auto bulletin = campaignEvent(world, {4, 5});
    require(confirmation != world.messages.end() && promotion != world.messages.end() && promotion->id < confirmation->id &&
                world.account.balance == before.account.balance + mission.payment &&
                world.mail->uplinkScore == before.mail->uplinkScore + difficulty &&
                world.mail->neuromancerScore == before.mail->neuromancerScore + difficulty &&
                world.progress->completedObjectives.contains(2) && world.campaignState.get(baseCampaignOwner, "leader-resolved") == 1 &&
                world.campaignProgramVersion("faith") == *before.campaignProgramVersion("faith") + 1.0f &&
                std::ranges::none_of(world.missions, [&](const auto &row) { return row.id == mission.id; }) &&
                std::ranges::none_of(world.mail->pending, [&](const auto &row) { return row.id == submission; }) &&
                bulletin.date >= before.date + 2 * 3600 && bulletin.date <= before.date + 7 * 3600 &&
                campaignEvent(world, {4, 14}) == expiry && world.worldSchedule->pendingPlots == before.worldSchedule->pendingPlots,
            "The controlled test lost its settlement, ordered confirmation or parallel deadlines");

    game.save(storage, content);
    auto saved = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(world), "The controlled test settlement changed on reopen");
    auto replay = *saved.state();
    require(runPlotReply(content, replay, claim.to, claim).handled && replay.sameWorld(world),
            "The controlled test paid or scheduled a second time for a repeated claim");
    game.publish(saved, content);
    auto &report = *game.state();
    report.date = bulletin.date + 1;
    report.worldNextUpdate = bulletin.date;
    auto news = game.prepareWorldUpdate();
    game.commitSecurity(news);
    require(report.plotPhase == PlotScene{4, 5} && std::ranges::any_of(*report.news, [&](const auto &story) {
                const auto *headline = std::get_if<SessionText>(&story.headline);
                return story.type == 0 && story.date == report.date && headline &&
                       headline->key == "hacker-elite:plot.leader.news-headline";
            }) && std::ranges::none_of(report.worldSchedule->events, [](const auto &event) { return event.plotScene() == PlotScene{4, 5}; }),
            "The saved controlled test follow-up did not publish its bulletin");
    verifyJuryScene(game, content, storage, reader);
}

void checkLeaderMission(const SessionState &state, const SessionMission &mission,
                        const std::string &target, const std::string &source) {
    require(mission.specialMission == 2 && mission.difficulty == 10 && mission.payment == 30000 &&
                mission.contact == "internal@Arunmor.net" && mission.contactTerms && mission.contactTerms->maximumPayment == 33000 &&
                mission.links == std::vector{target, source} && mission.codes.size() == 1 && mission.codes.front().address == source,
            "The leader assignment has incorrect terms or access grants");
    const auto code = parseAccessCode(mission.codes.front().value);
    require(code && code->hasName && code->code == "takemetoyourleader" &&
                state.findComputer(source)->records.first("Name", code->key) &&
                mission.details.arguments == MessageArguments{{"computer", "Arunmor Internal Services Machine"}, {"target", target},
                    {"source_computer", "Arunmor File Server"}, {"source", source}, {"login", std::string(code->key)},
                    {"password", "takemetoyourleader"}, {"contact", mission.contact}},
            "The leader assignment lost its issued account or briefing");
}

void verifyArunmorDeliveryOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                                SessionState checkpoint, std::uint32_t deadline, ArunmorDelivery delivery,
                                                const SessionMission *tracer) {
    const bool infiltration = delivery == ArunmorDelivery::Infiltration;
    const PlotScene issue{4, infiltration ? 3u : 2u}, successor{4, infiltration ? 9u : 8u},
        offerExpiry{4, infiltration ? 15u : 14u};
    const auto objective = std::optional{infiltration ? 3u : 2u};
    constexpr std::uint32_t hour = 3600;
    constexpr std::uint32_t day = 24 * hour;
    const auto named = [&](std::string_view name) {
        const auto found = std::ranges::find(checkpoint.companyWorld->computers, name, &SessionComputer::name);
        require(found != checkpoint.companyWorld->computers.end(), "The tied Arunmor delivery lacks a named site");
        return found->address;
    };
    const auto target = named(infiltration ? "ARC Local Area Network" : "Arunmor Internal Services Machine");
    const auto source = named("Arunmor File Server");
    const auto *sourceHost = checkpoint.findHost(source);
    const auto *targetHost = checkpoint.findHost(target);
    require(sourceHost && sourceHost->files && targetHost && (!infiltration || targetHost->files),
            "The tied Arunmor delivery lacks a required file bank");
    const auto oldBank = *sourceHost->files;
    const auto oldTargetBank = targetHost->files;
    const auto oldAccounts = checkpoint.findComputer(source)->records;
    if (tracer) {
        const auto account = parseAccessCode(tracer->codes.front().value);
        require(tracer->links.back() == source && account && oldAccounts.first("Name", account->key),
                "The controlled test branch needs Tracer's existing delivery account");
    }
    const auto deliveryCodes = [&](const SessionState &state) {
        std::vector<SessionCode> codes;
        std::ranges::copy_if(state.codes, std::back_inserter(codes), [&](const auto &code) { return code.address == source; });
        return codes;
    };
    require(!tracer || (deliveryCodes(checkpoint).empty() &&
                        std::ranges::find(checkpoint.links, source) == checkpoint.links.end()),
            "The Tracer board fixture already granted access to the delivery server");
    isolateComputerActivity(checkpoint);
    checkpoint.date = deadline;
    checkpoint.worldNextUpdate = deadline - 1;
    checkpoint.loanInterestNext = deadline;
    checkpoint.worldSchedule->events.clear();
    checkpoint.worldSchedule->pendingPlots.clear();
    checkpoint.worldSchedule->missionDueEnabled = true;

    for (const bool allied : {false, true}) {
        for (const bool plotFirst : {true, false}) {
            auto branch = checkpoint;
            branch.campaignState.set(baseCampaignOwner, campaignFactionKey, allied ? 1 : -1);
            auto &schedule = *branch.worldSchedule;
            if (plotFirst) schedule.insertPlotScene(deadline, issue);
            for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) schedule.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
            if (!plotFirst) schedule.insertPlotScene(deadline, issue);
            const auto storage = saveCampaignBranch(content, branch,
                std::string(infiltration ? "infiltration" : "controlled-test") +
                    (allied ? "-allied" : "-offer") + (plotFirst ? "-first" : "-last"));

            auto opening = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
            GameSession game;
            game.publish(opening, content);
            auto &world = *game.state();
            auto equal = game.prepareWorldUpdate();
            require(equal.dispatchesWorld(), "The Arunmor delivery equality check did not reach the scheduler");
            game.commitSecurity(equal);
            require(world.worldSchedule == schedule && world.missionBoard == branch.missionBoard &&
                        world.missions == branch.missions && *world.findHost(source)->files == oldBank &&
                        world.findComputer(source)->records == oldAccounts && world.findHost(target)->files == oldTargetBank,
                    "The Arunmor delivery batch ran at deadline equality");

            world.date = deadline + 1;
            world.worldNextUpdate = deadline;
            const auto before = world;
            auto due = game.prepareWorldUpdate();
            require(world.sameWorld(before), "The tied Arunmor delivery published before commit");
            game.commitSecurity(due);
            const auto &offers = world.missionBoard->offers;
            const auto isOffer = [&](const auto &row) { return row.mission.specialMission == objective; };
            require(world.plotPhase == issue && std::ranges::count_if(offers, isOffer) == (allied ? 0 : 1) &&
                        std::ranges::count(world.missions, objective, &SessionMission::specialMission) == (allied ? 1 : 0) &&
                        (!tracer || std::ranges::any_of(offers, [&](const auto &row) { return row.mission == *tracer; })),
                    "The Arunmor delivery replaced the Tracer offer or chose the wrong recipient");
            const auto offer = std::ranges::find_if(offers, isOffer);
            const auto assigned = std::ranges::find(world.missions, objective, &SessionMission::specialMission);
            const auto &mission = allied ? *assigned : offer->mission;
            if (infiltration)
                checkInfiltrationMission(world, mission, target, source, allied);
            else
                checkLeaderMission(world, mission, target, source);
            require(allied || (offer->date == world.date && offer->minimumRating == 10 && offer->acceptRating == 99),
                    "The Arunmor offer lost its date or rank gates");
            const auto &grant = mission.codes.front();
            const auto access = parseAccessCode(grant.value);
            const auto &accounts = world.findComputer(source)->records;
            const auto *account = accounts.first("Name", access->key);
            const auto &files = *world.findHost(source)->files;
            require(account->field("Security") && *account->field("Security") == "3" &&
                        account->field("Password") && *account->field("Password") == access->code &&
                        accounts.entries().size() == oldAccounts.entries().size() + 1 &&
                        std::ranges::all_of(oldAccounts.entries(), [&](const auto &entry) {
                            return std::ranges::find(accounts.entries(), entry) != accounts.entries().end();
                        }),
                    "The Arunmor handoff did not add its own account alongside existing accounts");
            const auto retainedFiles = [](const FileBank &oldFiles, const FileBank &newFiles) {
                return std::ranges::all_of(oldFiles.entries(), [&](const auto &entry) {
                    return !entry || (newFiles.find(entry->id) && *newFiles.find(entry->id) == *entry);
                });
            };
            if (infiltration) {
                require(files == oldBank && retainedFiles(*oldTargetBank, *world.findHost(target)->files),
                        "Infiltration changed the delivery files or overwrote prior ARC research");
            } else {
                const FileData payload{"Revelation", 2, 3, 0, 0, 1.0f, 0};
                require(retainedFiles(oldBank, files) &&
                            std::ranges::count_if(files.entries(), [&](const auto &entry) { return entry && entry->data == payload; }) == 1,
                        "The controlled test did not add Revelation alongside existing files");
            }
            auto expectedCodes = deliveryCodes(before);
            if (allied) expectedCodes.push_back(grant);
            const auto hasLink = [](const SessionState &state, const std::string &address) {
                return std::ranges::find(state.links, address) != state.links.end();
            };
            require(std::ranges::is_permutation(deliveryCodes(world), expectedCodes) &&
                        hasLink(world, source) == (allied || hasLink(before, source)) &&
                        hasLink(world, target) == (allied || hasLink(before, target)),
                    "The Arunmor handoff changed access outside the allied grant");

            const auto &events = world.worldSchedule->events;
            require(std::ranges::none_of(events, [&](const auto &event) { return event.plotScene() == issue; }) &&
                        std::ranges::count(events, std::optional{successor}, &WorldEvent::plotScene) == 1 &&
                        std::ranges::count(events, std::optional{offerExpiry}, &WorldEvent::plotScene) == (allied ? 0 : 1),
                    "The Arunmor delivery batch lost or duplicated a plot successor");
            const auto &next = campaignEvent(world, successor);
            const auto validDate = [&](const WorldEvent &event, std::uint32_t earliest, std::uint32_t hours) {
                return event.date >= earliest && event.date < earliest + hours * hour &&
                    (event.date - earliest) % hour == 0 && event.sequence >= schedule.nextSequence;
            };
            require(validDate(next, world.date + 4 * day, 5), "The tied Arunmor delivery lost its campaign successor");
            auto firstPlotSequence = next.sequence;
            if (!allied) {
                const auto &expiryEvent = campaignEvent(world, offerExpiry);
                require(validDate(expiryEvent, world.date + 7 * day, 2) && expiryEvent.sequence + 1 == next.sequence,
                        "The tied Arunmor offer lost its expiry before the follow-up");
                firstPlotSequence = expiryEvent.sequence;
            }
            for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) {
                const auto event = std::ranges::find(events, kind, Test::StartupCampaign::fixtureNotificationKind);
                if (event == events.end() || std::ranges::count(events, kind, Test::StartupCampaign::fixtureNotificationKind) != 1 ||
                    event->date <= world.date || event->sequence < schedule.nextSequence ||
                    (plotFirst ? event->sequence <= next.sequence : event->sequence >= firstPlotSequence))
                    throw std::runtime_error("The Arunmor delivery batch lost or reordered the successor for " +
                                             std::string(worldEventKindName(kind)));
            }
            game.save(storage, content);
            auto reopened = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
            require(reopened.state()->sameWorld(world), "Reopening changed the tied Arunmor handoff");
            if (!allied && plotFirst) {
                const auto expiry = infiltration
                    ? ArunmorExpiryExpectation{{4, 15}, {4, 6}, "infiltration", "infiltration-resolved", 2.0f}
                    : ArunmorExpiryExpectation{{4, 14}, {4, 5}, "controlled-test", "leader-resolved", 1.0f};
                verifyArunmorExpiryOrdinaryNotifications(content, reader, *reopened.state(), *offer, expiry);
            }
        }
    }
}

void verifyLeaderIssue(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                       const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {4, 2});
    const auto named = [&](std::string_view name) {
        const auto found = std::ranges::find(world.companyWorld->computers, name, &SessionComputer::name);
        require(found != world.companyWorld->computers.end(), "The leader fixture lacks an Arunmor site");
        return found->address;
    };
    const auto target = named("Arunmor Internal Services Machine");
    const auto source = named("Arunmor File Server");
    const auto locateOffer = [](const SessionState &state) {
        return std::ranges::find_if(state.missionBoard->offers, [](const auto &row) { return row.mission.specialMission == 2; });
    };
    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto exact = game.prepareWorldUpdate();
    game.commitSecurity(exact);
    require(campaignEvent(world, {4, 2}) == deadline && locateOffer(world) == world.missionBoard->offers.end(),
            "The leader assignment ran at its equal-date tick");
    ++world.date;
    world.worldNextUpdate = deadline.date;
    const auto sequence = world.worldSchedule->nextSequence;
    const auto run = [&](SessionState &candidate) {
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        (void)runPlotScene(content, candidate, schedule, {4, 2}, {});
        require(candidate.plotPhase == PlotScene{4, 2}, "The leader assignment did not set its phase");
        return schedule;
    };
    verifyMissingAct4Delivery(content, reader, world, deadline, target, source, "leader");
    const auto payload = FileData{"Revelation", 2, 3, 0, 0, 1.0f, 0};
    for (const int faction : {-1, 0, 1}) {
        auto candidate = world;
        candidate.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        const bool direct = faction == 1;
        const auto oldBank = *candidate.findHost(source)->files;
        const auto schedule = run(candidate);
        SessionRandom random(world.randomSeed);
        std::string login = "tempaaaa";
        for (auto i = login.size(); i-- > 4;) login[i] = static_cast<char>('a' + scaledCampaignDraw(random, 26));
        const auto offer = locateOffer(candidate);
        const auto assignment = std::ranges::find(candidate.missions, std::optional<std::uint32_t>{2}, &SessionMission::specialMission);
        require((offer != candidate.missionBoard->offers.end()) != direct && (assignment != candidate.missions.end()) == direct,
                "Leader assignment went to the wrong owner for the selected faction");
        const auto &mission = direct ? *assignment : offer->mission;
        checkLeaderMission(candidate, mission, target, source);
        const auto &files = *candidate.findHost(source)->files;
        require(candidate.hosts.size() == world.hosts.size() && candidate.companyWorld->computers.size() == world.companyWorld->computers.size() &&
                    std::ranges::any_of(files.entries(), [&](const auto &entry) { return entry && entry->data == payload; }) &&
                    std::ranges::all_of(oldBank.entries(), [&](const auto &entry) { return !entry || (files.find(entry->id) && *files.find(entry->id) == *entry); }) &&
                    mission.codes.front().value == userIdAccessCode(login, "takemetoyourleader") &&
                    (std::ranges::find(candidate.codes, mission.codes.front()) != candidate.codes.end()) == direct,
                "The leader scene replaced its server, changed prior files or granted access at the wrong time");
        if (!direct) {
            require(offer->minimumRating == 10 && offer->acceptRating == 99, "Leader offer lost the native rank gates");
            const auto expiry = world.date + 7 * 86400 + 3600 * scaledCampaignDraw(random, 2);
            require(std::ranges::any_of(schedule.events, [&](const auto &event) {
                return event.plotScene() == PlotScene{4, 14} && event.date == expiry && event.sequence == sequence;
            }), "Leader did not schedule board expiry");
        } else {
            require(std::ranges::none_of(schedule.events, [](const auto &event) { return event.plotScene() == PlotScene{4, 14}; }),
                    "A direct Leader assignment scheduled board expiry");
        }
        const auto jury = world.date + 4 * 86400 + 3600 * scaledCampaignDraw(random, 5);
        require(candidate.randomSeed == random.state() && schedule.pendingPlots == world.worldSchedule->pendingPlots &&
                    std::ranges::any_of(schedule.events, [&](const auto &event) {
                        return event.plotScene() == PlotScene{4, 8} && event.date == jury && event.sequence == sequence + (direct ? 0 : 1);
                    }),
                "The leader scene changed the conditional deadline order or RNG");
    }
    auto full = world;
    FileBank filled(2);
    require(filled.insert({"Existing file", 1, 2}).has_value(), "Could not fill the leader delivery bank");
    std::ranges::find(full.hosts, source, &SessionHost::address)->files = filled;
    (void)run(full);
    require(full.findHost(source)->files == filled && locateOffer(full) != full.missionBoard->offers.end(),
            "A full bank damaged an existing file or suppressed the native offer");

    const auto repeated = repeatArunmorOffer(content, world, 2, 8, 14);
    for (const auto &row : repeated.missionBoard->offers)
        if (row.mission.specialMission == 2) checkLeaderMission(repeated, row.mission, target, source);
    const auto countPayloads = [&](const SessionState &candidate) {
        return std::ranges::count_if(candidate.findHost(source)->files->entries(), [&](const auto &entry) {
            return entry && entry->data == payload;
        });
    };
    require(countPayloads(repeated) == countPayloads(world) + 2, "Repeated Leader issue did not deposit both program copies");
    verifyArunmorExpiry(content, repeated, 2, 14, 5, "leader-resolved", 1.0f, true);

    const auto before = world;
    auto staged = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The leader scene published its payload or offer before commit");
    game.commitSecurity(staged);
    const auto offer = locateOffer(world);
    require(offer != world.missionBoard->offers.end() && world.plotPhase == PlotScene{4, 2}, "The saved leader deadline did not issue the offer");
    checkLeaderMission(world, offer->mission, target, source);
    const auto mission = offer->mission;
    game.save(storage, content);
    auto saved = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(world), "Leader terms, payload or parallel deadlines changed on reopen");
    game.publish(saved, content);
    verifyLeaderReply(game, content, storage, reader, mission);
}

void verifyDarwinDelivery(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                          const Resources::Reader &reader, const SessionMission &mission) {
    auto &world = *game.state();
    const auto &delivery = mission.links[1];
    const SessionDraft claim{mission.contact, "Operation report", formatSessionText(content, "en", mission.description), {}};
    const auto bank = [&](SessionState &input) -> FileBank & {
        return *std::ranges::find(input.hosts, delivery, &SessionHost::address)->files;
    };
    const auto copyReadable = [&](SessionState &input, int part) {
        const FileData encrypted{"Darw-DARWIN " + std::to_string(part) + ".dat", 1, 10, 5, 0, 1.0f, 0};
        const auto &files = world.findHost(mission.links.front())->files->entries();
        const auto source = std::ranges::find_if(files, [&](const auto &file) { return file && file->data == encrypted; });
        require(source != files.end(), "The issued Darwin fragment is unavailable");
        auto readable = (*source)->data;
        readable.encrypted = 0;
        require(bank(input).insert(std::move(readable)).has_value(), "The test could not stage a readable Darwin fragment");
    };
    const auto confirmed = "hacker-elite:plot.darwin.confirmed";
    const auto isConfirmation = [&](const SessionMessage &message, std::int64_t units) {
        return message.sender == mission.contact && message.subject.key == confirmed &&
            message.body.arguments == MessageArguments{{"player", world.profile.registration.name}, {"units", units}};
    };
    auto retry = world;
    require(bank(retry).insert({"Darw-DARWIN 0.dat", 1, 10, 5}).has_value(), "Could not stage the encrypted delivery");
    require(runPlotReply(content, retry, claim.to, claim).handled && retry.messages.size() == world.messages.size() + 1 &&
                retry.messages.back().subject.key == "hacker-elite:plot.darwin.retry" &&
                retry.missions == world.missions && retry.account == world.account && retry.worldSchedule == world.worldSchedule &&
                retry.campaignState == world.campaignState && retry.randomSeed == world.randomSeed,
            "Unreadable Darwin data paid or consumed the assignment");
    auto missing = world;
    std::ranges::find(missing.companyWorld->computers, delivery, &SessionComputer::address)->name = "Missing ARC delivery site";
    require(runPlotReply(content, missing, claim.to, claim).handled && missing.messages.size() == world.messages.size() + 1 &&
                missing.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable" &&
                missing.missions == world.missions && missing.worldSchedule == world.worldSchedule,
            "A missing ARC delivery site did not produce only the compatibility notice");

    auto partial = world;
    copyReadable(partial, 0);
    require(runPlotReply(content, partial, claim.to, claim).handled && partial.account.balance == world.account.balance + mission.payment &&
                partial.campaignProgramVersion("revelation") == world.campaignProgramVersion("revelation") &&
                std::ranges::any_of(partial.messages, [&](const auto &message) { return isConfirmation(message, 10); }),
            "A sub-45 Gq Darwin delivery did not pay the full reward with zero version gain");

    SessionMail mail(content);
    for (const int units : {0, 44, 45}) {
        auto candidate = world;
        if (units == 45) candidate.progress->completedObjectives.insert(6);
        std::ranges::find(candidate.companyWorld->computers, delivery, &SessionComputer::address)->running = false;
        auto &files = bank(candidate);
        const int duplicateSize = units == 45 ? 44 : 45;
        require(files.insert({"DARWIN 9.dat", 1, 1, 5}, 50) &&
                    files.insert({"Report +9.backup DARWIN", 1, units, 0, 2}, 55) &&
                    files.insert({"DARWIN 9.dat", 1, duplicateSize}, 0),
                "Could not stage Darwin fragments with different file and memory orders");
        const auto deliveryBefore = bank(candidate);
        auto queued = mail.prepareSend(candidate, claim, "en");
        require(queued.outcome == MailAdmission::Queued, "Could not queue the Darwin boundary claim");
        auto reopened = decodeSessionRecord(encodeSessionRecord(queued.state, content), candidate.profile, content);
        auto paid = mail.prepare(reopened).state;
        require(paid.mail->pending.empty() && bank(paid) == deliveryBefore && !paid.findComputer(delivery)->running,
                "The Darwin claim changed the offline delivery bank");
        if (units == 0) {
            require(paid.missions == world.missions && paid.account == world.account && paid.randomSeed == world.randomSeed &&
                        paid.campaignState == world.campaignState && paid.worldSchedule == world.worldSchedule &&
                        paid.messages.size() == world.messages.size() + 1 &&
                        paid.messages.back().subject.key == "hacker-elite:plot.darwin.retry",
                    "A later duplicate overrode the first readable zero-size Darwin fragment");
            continue;
        }
        require(paid.account.balance == world.account.balance + mission.payment &&
                    std::ranges::none_of(paid.missions, [&](const auto &row) { return row.id == mission.id; }) &&
                    paid.progress->completedObjectives.contains(6) &&
                    paid.campaignProgramVersion("revelation") == *world.campaignProgramVersion("revelation") + units / 45 &&
                    std::ranges::any_of(paid.messages, [&](const auto &message) { return isConfirmation(message, units); }),
                "Darwin did not count the renamed fragment or truncated the version gain incorrectly");
    }

    const auto discarded = bank(world).insert({"Discarded slot", 1, 5});
    require(discarded.has_value(), "Could not stage a sparse Darwin bank");
    for (int part = 0; part < 5; ++part) copyReadable(world, part);
    require(bank(world).insert({"Different-DARWIN +0.dat", 1, 20}).has_value() &&
                bank(world).insert({"Encrypted-DARWIN 9.dat", 1, 5, 5}).has_value() &&
                bank(world).insert({"Outside-DARWIN 10.dat", 1, 5}).has_value() &&
                bank(world).insert({"Malformed-DARWIN other.dat", 1, 5}).has_value() && bank(world).erase(*discarded),
            "Could not populate the Darwin scan fixture");
    auto otherFaction = world;
    otherFaction.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
    const auto unaligned = otherFaction;
    require(runPlotReply(content, otherFaction, claim.to, claim).handled && otherFaction.sameWorld(unaligned),
            "An unaligned Player claimed the ARC-only Darwin delivery");
    auto unrelated = claim;
    unrelated.body = "I found DARWIN files.";
    auto ignored = world;
    require(runPlotReply(content, ignored, claim.to, unrelated).handled && ignored.sameWorld(world),
            "Mentioning the filename marker alone claimed Darwin");

    world.uplinkRating = 6;
    world.mail->uplinkScore = 85;
    game.save(storage, content);
    auto savedDelivery = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(savedDelivery.state()->sameWorld(world), "The readable delivery changed on reopen");
    game.publish(savedDelivery, content);
    auto &resumed = *game.state();
    auto queued = game.prepareMailSend(claim, "en");
    require(queued.outcome() == MailAdmission::Queued, "Could not send the Darwin claim");
    game.commitMailSend(queued);
    const auto submission = resumed.mail->pending.back().id;
    ++resumed.date;
    resumed.worldNextUpdate = resumed.date - 1;
    const auto before = resumed;
    auto direct = before;
    SessionRandom random(before.randomSeed);
    const auto expectedDeadline = before.date + 3600 * (2 + scaledCampaignDraw(random, 6));
    require(runPlotReply(content, direct, claim.to, claim).handled && direct.randomSeed == random.state() &&
                campaignEvent(direct, {4, 10}).date == expectedDeadline &&
                campaignEvent(direct, {4, 10}).sequence == before.worldSchedule->nextSequence,
            "Darwin did not draw once for its exact follow-up deadline");
    auto paid = game.prepareWorldUpdate();
    require(resumed.sameWorld(before), "Darwin settlement was visible before publication");
    game.commitSecurity(paid);
    const auto confirmation = std::ranges::find_if(resumed.messages, [&](const auto &message) {
        return message.sender == mission.contact && message.subject.key == confirmed;
    });
    const auto promotion = std::ranges::find_if(resumed.messages, [&](const auto &message) {
        return message.subject.key == "hacker-elite:mail.uplink.subject" && message.id >= before.mail->nextMessageId;
    });
    const auto difficulty = static_cast<std::int32_t>(mission.difficulty);
    const auto followup = campaignEvent(resumed, {4, 10});
    require(confirmation != resumed.messages.end() && promotion != resumed.messages.end() && confirmation->id < promotion->id &&
                confirmation->body.arguments == MessageArguments{{"player", resumed.profile.registration.name}, {"units", std::int64_t(50)}} &&
                resumed.account.balance == before.account.balance + mission.payment &&
                resumed.mail->uplinkScore == before.mail->uplinkScore + difficulty &&
                resumed.mail->neuromancerScore == before.mail->neuromancerScore - difficulty &&
                resumed.campaignProgramVersion("revelation") == *before.campaignProgramVersion("revelation") + 1.0f &&
                resumed.campaignState.get(baseCampaignOwner, "darwin-resolved") == 1 && resumed.progress->completedObjectives.contains(6) &&
                std::ranges::none_of(resumed.missions, [&](const auto &row) { return row.id == mission.id; }) &&
                std::ranges::none_of(resumed.mail->pending, [&](const auto &row) { return row.id == submission; }) &&
                resumed.findHost(delivery)->files == before.findHost(delivery)->files &&
                followup.date >= before.date + 2 * 3600 && followup.date <= before.date + 7 * 3600 &&
                resumed.worldSchedule->pendingPlots == before.worldSchedule->pendingPlots,
            "The received Darwin payment, version, delivery bank or parallel deadline is wrong");

    game.save(storage, content);
    auto saved = prepareSession(storage, content, resumed.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(resumed), "The settled Darwin claim changed on reopen");
    auto replay = *saved.state();
    require(runPlotReply(content, replay, claim.to, claim).handled && replay.sameWorld(resumed),
            "Darwin paid twice or duplicated its bulletin deadline");
    game.publish(saved, content);
    auto &newsWorld = *game.state();
    newsWorld.date = followup.date + 1;
    newsWorld.worldNextUpdate = followup.date;
    auto news = game.prepareWorldUpdate();
    game.commitSecurity(news);
    require(newsWorld.plotPhase == PlotScene{4, 10} && std::ranges::any_of(*newsWorld.news, [&](const auto &story) {
                const auto *headline = std::get_if<SessionText>(&story.headline);
                return story.type == 0 && story.date == newsWorld.date && headline &&
                    headline->key == "hacker-elite:plot.darwin.news-headline";
            }) && std::ranges::none_of(newsWorld.worldSchedule->events, [](const auto &event) { return event.plotScene() == PlotScene{4, 10}; }),
            "The durable Darwin deadline did not publish the intrusion bulletin");
    verifyLeaderIssue(game, content, storage, reader);
}

const SessionMission &checkDarwinAssignment(const SessionState &candidate, const std::string &address,
                                            const FileBank &oldBank, std::uint32_t previous = 0, int copies = 1) {
    const auto found = std::ranges::find_if(candidate.missions, [&](const auto &mission) {
        return mission.specialMission == 6 && mission.id != previous;
    });
    require(found != candidate.missions.end() && found->difficulty == 10 && found->payment == 15000 &&
                found->contact == "internal@ARC.net" && found->links.size() == 2 && found->links.front() == address &&
                found->codes.size() == 1 && found->codes.front().address == found->links[1] &&
                std::ranges::all_of(found->links, [&](const auto &link) { return std::ranges::find(candidate.links, link) != candidate.links.end(); }) &&
                std::ranges::find(candidate.codes, found->codes.front()) != candidate.codes.end(),
            "Darwin did not issue the direct objective and its access grants");
    const auto *server = candidate.findComputer(found->links[1]);
    const auto code = parseAccessCode(found->codes.front().value);
    const auto &bank = *candidate.findHost(address)->files;
    require(server && server->layout == ComputerLayout::FileServer && server->company == "ARC" && code &&
                code->hasName && code->code == "darwin" && server->records.first("Name", code->key) &&
                found->details.arguments == MessageArguments{{"computer", "Darwin Research Associates Local Area Network"},
                    {"target", address}, {"source_computer", server->name}, {"source", server->address},
                    {"login", std::string(code->key)}, {"password", "darwin"}, {"contact", found->contact}},
            "Darwin's delivery account or briefing is incomplete");
    for (int part = 0; part < 9; ++part) {
        const FileData fragment{"Darw-DARWIN " + std::to_string(part) + ".dat", 1, 10, 5, 0, 1.0f, 0};
        require(std::ranges::count_if(bank.entries(), [&](const auto &file) { return file && file->data == fragment; }) == copies,
                "Darwin did not deposit nine encrypted fragments per assignment");
    }
    require(std::ranges::all_of(oldBank.entries(), [&](const auto &file) {
                return !file || (bank.find(file->id) && *bank.find(file->id) == *file);
            }), "Darwin overwrote a pre-existing file");
    return *found;
}

void verifyDarwinOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                       SessionState checkpoint, std::uint32_t deadline) {
    constexpr PlotScene issue{4, 7}, controlledTest{4, 2}, research{4, 10};
    constexpr auto objective = std::optional{6u};
    constexpr std::uint32_t hour = 3600;
    constexpr std::uint32_t day = 24 * hour;
    const auto target = std::ranges::find(checkpoint.companyWorld->computers,
        "Darwin Research Associates Local Area Network", &SessionComputer::name);
    require(target != checkpoint.companyWorld->computers.end(), "The tied Darwin branch needs its research LAN");
    const auto address = target->address;
    const auto *site = checkpoint.findHost(address);
    require(site && site->files, "The tied Darwin branch needs the research LAN file bank");
    const auto oldBank = *site->files;
    if (!checkpoint.campaignProgramVersion("revelation"))
        checkpoint.setCampaignProgramVersion("revelation", 1.0f);
    const auto revelation = *checkpoint.campaignProgramVersion("revelation");
    isolateComputerActivity(checkpoint);
    checkpoint.bootComplete = true;
    checkpoint.date = deadline;
    checkpoint.worldNextUpdate = deadline - 1;
    checkpoint.loanInterestNext = deadline;
    checkpoint.worldSchedule->events.clear();
    checkpoint.worldSchedule->pendingPlots.clear();
    checkpoint.worldSchedule->missionDueEnabled = true;

    for (const bool arc : {false, true}) {
        for (const bool darwinFirst : {true, false}) {
            auto branch = checkpoint;
            branch.campaignState.set(baseCampaignOwner, campaignFactionKey, arc ? -1 : 1);
            auto &schedule = *branch.worldSchedule;
            if (darwinFirst) schedule.insertPlotScene(deadline, issue);
            for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) schedule.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
            if (!darwinFirst) schedule.insertPlotScene(deadline, issue);
            const auto storage = saveCampaignBranch(content, branch,
                std::string(arc ? "arc-darwin" : "arunmor-darwin") + (darwinFirst ? "-first" : "-last"));

            auto opening = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
            GameSession game;
            game.publish(opening, content);
            auto &world = *game.state();
            auto equal = game.prepareWorldUpdate();
            require(equal.dispatchesWorld(), "The Darwin equality check did not reach the scheduler");
            game.commitSecurity(equal);
            require(world.worldSchedule == schedule && world.missions == branch.missions &&
                        *world.findHost(address)->files == oldBank && world.campaignProgramVersion("revelation") == revelation,
                    "The Darwin batch ran at deadline equality");

            world.date = deadline + 1;
            world.worldNextUpdate = deadline;
            const auto before = world;
            auto due = game.prepareWorldUpdate();
            require(world.sameWorld(before), "The tied Darwin handoff published before commit");
            game.commitSecurity(due);
            const auto &events = world.worldSchedule->events;
            require(world.plotPhase == issue &&
                        std::ranges::count(world.missions, objective, &SessionMission::specialMission) == (arc ? 1 : 0) &&
                        std::ranges::count(events, std::optional{controlledTest}, &WorldEvent::plotScene) == 1 &&
                        std::ranges::count(events, std::optional{research}, &WorldEvent::plotScene) == (arc ? 0 : 1) &&
                        std::ranges::none_of(events, [&](const auto &event) { return event.plotScene() == issue; }),
                    "The Darwin batch issued the wrong faction objective or deadlines");
            const auto &controlled = campaignEvent(world, controlledTest);
            const auto checkDate = [&](const WorldEvent &event, std::uint32_t earliest, std::uint32_t hours) {
                return event.date >= earliest && event.date < earliest + hours * hour &&
                    (event.date - earliest) % hour == 0 && event.sequence >= schedule.nextSequence;
            };
            require(checkDate(controlled, world.date + 4 * day, 12), "Darwin lost the controlled-test deadline");
            auto firstPlotSequence = controlled.sequence;
            if (arc) {
                const auto &mission = checkDarwinAssignment(world, address, oldBank);
                const auto access = parseAccessCode(mission.codes.front().value);
                const auto *account = world.findComputer(mission.links.back())->records.first("Name", access->key);
                require(account->field("Security") && *account->field("Security") == "3" &&
                            account->field("Password") && *account->field("Password") == access->code &&
                            world.campaignProgramVersion("revelation") == revelation &&
                            world.campaignState.get(baseCampaignOwner, "darwin-resolved") ==
                                before.campaignState.get(baseCampaignOwner, "darwin-resolved"),
                        "The ARC Darwin batch changed its issued account or resolved the assignment");
            } else {
                const auto &report = campaignEvent(world, research);
                require(checkDate(report, world.date, 6) && report.sequence + 1 == controlled.sequence &&
                            world.campaignState.get(baseCampaignOwner, "darwin-resolved") == 1 &&
                            world.campaignProgramVersion("revelation") == revelation + 2.0f &&
                            world.missions == before.missions && *world.findHost(address)->files == oldBank,
                        "The Arunmor Darwin batch lost its program update or research deadline");
                firstPlotSequence = report.sequence;
            }
            for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) {
                const auto event = std::ranges::find(events, kind, Test::StartupCampaign::fixtureNotificationKind);
                if (event == events.end() || std::ranges::count(events, kind, Test::StartupCampaign::fixtureNotificationKind) != 1 ||
                    event->date <= world.date || event->sequence < schedule.nextSequence ||
                    (darwinFirst ? event->sequence <= controlled.sequence : event->sequence >= firstPlotSequence))
                    throw std::runtime_error("The Darwin batch lost or reordered the successor for " +
                                             std::string(worldEventKindName(kind)));
            }
            game.save(storage, content);
            auto reopened = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
            require(reopened.state()->sameWorld(world), "Reopening changed the tied Darwin handoff");
        }
    }
}

void verifyDarwinIssue(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                       const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {4, 7});
    verifyDarwinOrdinaryNotifications(content, reader, world, deadline.date);
    const auto target = std::ranges::find(world.companyWorld->computers, "Darwin Research Associates Local Area Network", &SessionComputer::name);
    require(target != world.companyWorld->computers.end(), "The Darwin fixture lacks its LAN");
    const auto address = target->address;
    const CompanyWorldSource source{[&] { return loadSessionMask(content, reader, world.profile.gateway.defcon); },
        [&](std::string_view key) { return reader.read(key); }};
    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto exact = game.prepareWorldUpdate();
    game.commitSecurity(exact);
    require(world.plotPhase == PlotScene{4, 4} && campaignEvent(world, {4, 7}) == deadline,
            "Darwin ran on its equal-date tick");
    ++world.date;
    world.worldNextUpdate = deadline.date;
    const auto run = [&](SessionState &candidate) {
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        (void)runPlotScene(content, candidate, schedule, {4, 7}, source);
        require(candidate.plotPhase == PlotScene{4, 7}, "Darwin did not advance the campaign phase");
        return schedule;
    };
    const auto sequence = world.worldSchedule->nextSequence;
    for (const int faction : {0, 1}) {
        auto alternate = world;
        alternate.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        const auto alternateSchedule = run(alternate);
        SessionRandom random(world.randomSeed);
        const auto first = world.date + 3600 * scaledCampaignDraw(random, 6);
        const auto second = world.date + 4 * 86400 + 3600 * scaledCampaignDraw(random, 12);
        require(alternate.campaignState.get(baseCampaignOwner, "darwin-resolved") == 1 &&
                    alternate.campaignProgramVersion("revelation") == *world.campaignProgramVersion("revelation") + 2.0f &&
                    alternate.missions == world.missions && alternate.hosts == world.hosts && alternate.randomSeed == random.state() &&
                    alternateSchedule.pendingPlots.empty() &&
                    std::ranges::any_of(alternateSchedule.events, [&](const auto &event) {
                        return event.plotScene() == PlotScene{4, 10} && event.date == first && event.sequence == sequence;
                    }) && std::ranges::any_of(alternateSchedule.events, [&](const auto &event) {
                        return event.plotScene() == PlotScene{4, 2} && event.date == second && event.sequence == sequence + 1;
                    }),
                "The non-ARC Darwin branch did not advance Revelation and save both deadlines in order");
    }
    world.campaignState.set(baseCampaignOwner, campaignFactionKey, -1);
    auto missing = world;
    std::ranges::find(missing.companyWorld->computers, address, &SessionComputer::address)->name = "Missing Darwin LAN";
    auto remaining = *missing.worldSchedule;
    const auto due = remaining.detachDue(missing.date);
    require(due.size() == 1 && due.front() == deadline, "Expected the missing Darwin issue to be the only due scene");
    missing.worldSchedule = run(missing);
    require(missing.worldSchedule == remaining && missing.randomSeed == world.randomSeed && missing.hosts == world.hosts &&
                missing.missions == world.missions && missing.links == world.links && missing.codes == world.codes &&
                missing.missionBoard == world.missionBoard && missing.campaignState == world.campaignState &&
                missing.campaignProgramVersion("revelation") == world.campaignProgramVersion("revelation"),
            "A missing Darwin LAN changed programs, grants, or deadlines");
    require(missing.messages.size() == world.messages.size() + 2, "The missing Darwin issue did not send both notices");
    for (const auto &notice : std::span(missing.messages).last(2)) {
        require(notice.sender == "Problems@UplinkCorporation.net" && notice.date == missing.date &&
                    notice.subject.key == "hacker-elite:plot.inquiry.unavailable" && notice.links.empty() && notice.codes.empty(),
                "The missing Darwin issue sent an unexpected notice");
    }
    const auto missingStorage = saveCampaignBranch(content, missing, "darwin-missing-lan");
    const auto reopenedMissing = prepareSession(missingStorage, content, missing.profile, {}, {}, nullptr, reader);
    require(reopenedMissing.state()->sameWorld(missing), "The missing Darwin issue or its notices changed on reopen");
    auto crowded = world;
    FileBank fragmentBank(19);
    require(fragmentBank.insert({"Existing file", 1, 10}, 9).has_value(), "Cannot prepare the fragmented Darwin bank");
    std::ranges::find(crowded.hosts, address, &SessionHost::address)->files = fragmentBank;
    const auto factory = prepareFileServer(content, crowded, "ARC", source);
    const auto schedule = run(crowded);
    const auto &prepared = checkDarwinAssignment(crowded, address, fragmentBank);
    require(crowded.findHost(address)->files->memory().size() == 109, "The Darwin bank did not grow by the fragment size at each miss");
    SessionRandom random(factory.state.randomSeed);
    std::string login = "tempaaaa";
    for (auto i = login.size(); i-- > 4;) login[i] = static_cast<char>('a' + scaledCampaignDraw(random, 26));
    const auto nextDate = world.date + 4 * 86400 + 3600 * scaledCampaignDraw(random, 12);
    require(prepared.links[1] == factory.address && prepared.codes.front().value == userIdAccessCode(login, "darwin") &&
                schedule.pendingPlots.empty() && std::ranges::any_of(schedule.events, [&](const auto &event) {
                    return event.plotScene() == PlotScene{4, 2} && event.sequence == sequence && event.date == nextDate;
                }) &&
                crowded.randomSeed == random.state() && crowded.campaignProgramVersion("revelation") == world.campaignProgramVersion("revelation"),
            "Darwin changed the account draws or scheduled the other faction's follow-up");

    {
        constexpr auto otherAddress = "198.51.100.66";
        auto sameName = factory.state;
        auto &servers = sameName.companyWorld->computers;
        auto first = std::ranges::find(servers, factory.address, &SessionComputer::address);
        first->running = false;
        auto other = *first;
        other.address = otherAddress;
        other.running = true;
        servers.push_back(std::move(other));
        auto otherHost = *sameName.findHost(factory.address);
        otherHost.address = otherAddress;
        require(otherHost.files->insert({"DARWIN 1.dat", 1, 90}).has_value(), "Cannot seed the later Darwin server");
        sameName.hosts.push_back(std::move(otherHost));
        const auto reload = [&](const SessionState &input) {
            auto saved = decodeSessionRecord(encodeSessionRecord(input, content), input.profile, content);
            selectPlotSceneDispatch(content, *saved.worldSchedule);
            require(saved.sameWorld(input), "The two saved File Servers changed on reopen");
            return saved;
        };
        sameName = reload(sameName);
        sameName.worldSchedule = run(sameName);
        const auto mission = checkDarwinAssignment(sameName, address, fragmentBank);
        require(mission.links.back() == factory.address && !sameName.findComputer(factory.address)->running &&
                    sameName.findComputer(otherAddress)->records.entries().empty(),
                "Darwin issued its grant to the later same-name server or modified the offline flag");
        sameName = reload(sameName);
        const SessionDraft claim{mission.contact, "Delivery report", formatSessionText(content, "en", mission.description), {}};
        const auto balance = sameName.account.balance;
        require(runPlotReply(content, sameName, claim.to, claim).handled &&
                    sameName.account.balance == balance && sameName.messages.back().subject.key ==
                    "hacker-elite:plot.darwin.retry",
                "Darwin used data from a same-name server without the grant");
        auto &bank = *std::ranges::find(sameName.hosts, factory.address, &SessionHost::address)->files;
        require(bank.insert({"DARWIN 1.dat", 1, 45}).has_value(), "Cannot seed the granted Darwin server");
        sameName = reload(sameName);
        require(runPlotReply(content, sameName, claim.to, claim).handled &&
                    sameName.account.balance == balance + mission.payment &&
                    sameName.progress->completedObjectives.contains(6) && campaignEvent(sameName, {4, 10}).date > sameName.date,
                "Darwin could not settle at the granted offline File Server");
        (void)reload(sameName);
    }

    auto paired = crowded;
    paired.worldSchedule = schedule;
    paired = decodeSessionRecord(encodeSessionRecord(paired, content), paired.profile, content);
    auto pairedQueue = std::move(*paired.worldSchedule);
    paired.worldSchedule.reset();
    paired.date += 30;
    const auto repeatSequence = pairedQueue.nextSequence;
    std::string repeatLogin = "tempaaaa";
    for (auto i = repeatLogin.size(); i-- > 4;) repeatLogin[i] = static_cast<char>('a' + scaledCampaignDraw(random, 26));
    const auto repeatDate = paired.date + 4 * 86400 + 3600 * scaledCampaignDraw(random, 12);
    (void)runPlotScene(content, paired, pairedQueue, {4, 7}, source);
    const auto repeat = checkDarwinAssignment(paired, address, *crowded.findHost(address)->files, prepared.id, 2);
    require(paired.missions.size() == crowded.missions.size() + 1 &&
                std::ranges::find(paired.missions, prepared) != paired.missions.end() &&
                repeat.links == prepared.links && repeatLogin != login &&
                repeat.codes == std::vector{SessionCode{factory.address, userIdAccessCode(repeatLogin, "darwin")}} &&
                paired.findComputer(factory.address)->records.first("Name", login) &&
                std::ranges::find(paired.codes, prepared.codes.front()) != paired.codes.end() &&
                paired.randomSeed == random.state() && pairedQueue.nextSequence == repeatSequence + 1 &&
                std::ranges::all_of(schedule.events, [&](const auto &event) {
                    return std::ranges::find(pairedQueue.events, event) != pairedQueue.events.end();
                }) &&
                std::ranges::any_of(pairedQueue.events, [&](const auto &event) {
                    return event.plotScene() == PlotScene{4, 2} && event.sequence == repeatSequence && event.date == repeatDate;
                }),
            "The second Darwin issue replaced the first grant or deadline");
    paired.worldSchedule = std::move(pairedQueue);
    auto reopenedPair = decodeSessionRecord(encodeSessionRecord(paired, content), paired.profile, content);
    require(reopenedPair.sameWorld(paired), "The paired Darwin assignments, grants or deadlines changed on reopen");

    auto &deliveryBank = *std::ranges::find(reopenedPair.hosts, factory.address, &SessionHost::address)->files;
    for (int part = 0; part < 5; ++part)
        require(deliveryBank.insert({"Darw-DARWIN " + std::to_string(part) + ".dat", 1, 10}).has_value(),
                "Could not stage a readable fragment to claim one of the paired assignments");
    const SessionDraft pairedClaim{prepared.contact, "Operation report", formatSessionText(content, "en", prepared.description), {}};
    require(runPlotReply(content, reopenedPair, pairedClaim.to, pairedClaim).handled &&
                reopenedPair.account.balance == paired.account.balance + prepared.payment &&
                reopenedPair.progress->completedObjectives.contains(6) &&
                std::ranges::find(reopenedPair.missions, prepared) == reopenedPair.missions.end() &&
                std::ranges::find(reopenedPair.missions, repeat) != reopenedPair.missions.end(),
            "Darwin did not pay and remove just the first assignment");
    auto reopenedAward = decodeSessionRecord(encodeSessionRecord(reopenedPair, content), reopenedPair.profile, content);
    require(runPlotReply(content, reopenedAward, pairedClaim.to, pairedClaim).handled && reopenedAward.sameWorld(reopenedPair),
            "A repeated Darwin claim changed the saved award or consumed the remaining assignment");

    const auto before = world;
    auto assigned = game.prepareWorldUpdate();
    require(world.sameWorld(before), "Darwin files or grants published before world commit");
    game.commitSecurity(assigned);
    const auto mission = checkDarwinAssignment(world, address, *before.findHost(address)->files);
    require(world.plotPhase == PlotScene{4, 7} && campaignEvent(world, {4, 2}).date > world.date,
            "The world scheduler did not save the common Darwin successor");
    game.save(storage, content);
    auto saved = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(world), "Darwin equipment, files or deadlines changed on reopen");
    game.publish(saved, content);
    verifyDarwinDelivery(game, content, storage, reader, mission);
}

class CampaignCopier final : public FileCopierPresentation {
public:
    CampaignCopier(GameSession &game, const ContentSet &content, const Resources::Reader &reader)
        : _game(game) {
        GatewayDefinitions definitions;
        definitions.load(reader.read("data/gatewaydefs.txt"));
        const auto handle = game.runInstalledSoftware("File_Copier", 1, content, "en", &definitions);
        require(handle.has_value(), "Could not launch File Copier for the campaign program");
        _handle = *handle;
    }
    TaskHandle handle() const { return _handle; }
    std::int32_t download(std::string_view address, std::int32_t remoteSlot) {
        auto &world = *_game.state();
        const auto &remote = *world.findHost(address)->files;
        const auto *source = remote.atMemory(remoteSlot);
        require(source, "The issued campaign file is missing from its remote slot");
        const auto issued = *source;
        select();
        auto download = _game.prepareRemoteFileTarget(FileSelection{issued.id, remoteSlot, FileTargetPosition{15, 140}});
        require(download.outcome() == FileTargetOutcome::Copier, "File Copier could not target the issued file");
        _game.commitFileTarget(download);
        waitFor(FileCopierPhase::Destination);
        const auto localSlot = world.gateway.files.findPlacement(issued.data);
        require(localSlot.has_value(), "The gateway could not fit the issued file");
        auto store = _game.prepareGatewayFileTarget({{}, *localSlot});
        _game.commitFileTarget(store);
        waitFor(FileCopierPhase::Source);
        const auto *local = world.gateway.files.atMemory(*localSlot);
        require(local && local->data == issued.data && remote.find(issued.id),
                "The download changed the issued file or removed its source");
        return *localSlot;
    }
    FileId upload(std::string_view target, std::int32_t localSlot) {
        auto &world = *_game.state();
        const auto local = *world.gateway.files.atMemory(localSlot);
        select();
        auto source = _game.prepareGatewayFileTarget({local.id, localSlot});
        _game.commitFileTarget(source);
        waitFor(FileCopierPhase::Destination);
        const auto remoteSlot = world.findHost(target)->files->findPlacement(local.data);
        require(remoteSlot.has_value(), "The campaign target could not fit the program");
        auto install = _game.prepareRemoteFileTarget(FileSelection{{}, *remoteSlot});
        require(install.outcome() == FileTargetOutcome::Copier, "File Copier could not target the campaign file bank");
        _game.commitFileTarget(install);
        const auto *installed = world.findHost(target)->files->atMemory(*remoteSlot);
        require(installed && installed->data == local.data && world.gateway.files.find(local.id),
                "The upload lost the program or removed the gateway copy");
        const auto id = installed->id;
        waitFor(FileCopierPhase::Source);
        return id;
    }

private:
    void select() { _game.tasks()->select(_handle); }
    void waitFor(FileCopierPhase phase) {
        for (unsigned ticks = 0; ticks < 512; ++ticks) {
            const auto *work = _game.fileCopier(_handle);
            require(work, "Campaign transfer lost File Copier");
            if (work->phase == phase) return;
            _now += 100;
            _game.updateTasks([&] { return _now; });
        }
        require(false, "Campaign transfer stalled");
    }
    struct Commit final : FileToolPresentationCommit { void publish() noexcept override {} };
    bool active() const noexcept override { return true; }
    std::unique_ptr<FileToolPresentationCommit> prepare(const FileCopierChange &) override {
        return std::make_unique<Commit>();
    }
    GameSession &_game;
    TaskHandle _handle;
    std::uint32_t _now = 0;
};

void authenticateCampaignAdmin(GameSession &game, const SessionComputer &computer) {
    const auto accounts = computer.accounts();
    const auto admin = std::ranges::find(accounts, "admin", &SessionComputerAccount::name);
    require(admin != accounts.end(), "The campaign target lacks its administrator");
    auto login = game.prepareAuthentication(admin->name, admin->password);
    require(login.has_value(), "The fixture credentials could not open the campaign Console");
    game.commitAuthentication(*login);
}

std::optional<TaskHandle> bypassCampaignFirewall(GameSession &game, const ContentSet &content, const std::string &target) {
    auto &world = *game.state();
    const auto &systems = world.findComputer(target)->security.systems;
    const auto firewall = std::ranges::find(systems, 2, &SecuritySystemState::type);
    if (firewall == systems.end() || !firewall->enabled) return {};

    // Supply the equipment for the guarded upload without changing the target's security settings.
    if (std::ranges::find(world.gateway.upgrades, "HUD_ConnectionAnalysis") == world.gateway.upgrades.end())
        world.gateway.upgrades.push_back("HUD_ConnectionAnalysis");
    const FileData software{"Firewall_Bypass", 2, 1, 0, 0, 5.0f, 5};
    if (std::ranges::none_of(world.gateway.files.entries(), [&](const auto &file) { return file && file->data == software; }))
        require(world.gateway.files.insert(software).has_value(), "The gateway could not fit Firewall Bypass");
    const auto bypass = game.runInstalledSoftware("Firewall_Bypass", 5, content, "en");
    require(bypass.has_value(), "Could not launch Firewall Bypass for the campaign transfer");
    game.tasks()->select(*bypass);
    require(game.targetSecurityBypass(*bypass, target, static_cast<std::size_t>(firewall - systems.begin())) &&
                game.securityBypass(*bypass)->effective,
            "Firewall Bypass could not open the campaign file bank");
    return bypass;
}

void connectCampaignConsole(GameSession &game, const ContentSet &content, const std::string &target,
                            std::string_view relayName) {
    const auto &world = *game.state();
    const auto &computers = world.companyWorld->computers;
    const auto relay = std::ranges::find(computers, relayName, &SessionComputer::name);
    require(relay != computers.end(), "The fixture lacks the campaign target's public relay");
    auto route = game.prepareConnection({"127.0.0.1", relay->address, target}, true, content);
    require(route.connected(), "The campaign target was unreachable");
    game.commitConnection(route);
    authenticateCampaignAdmin(game, *world.findComputer(target));
    require(bypassCampaignFirewall(game, content, target).has_value(), "The campaign target lacks an enabled Firewall");
}

void connectCampaignDelivery(GameSession &game, const ContentSet &content, const SessionMission &mission) {
    const auto &grant = mission.codes.front();
    auto dial = game.prepareConnection({"127.0.0.1", grant.address}, true, content);
    require(dial.connected(), "The campaign delivery server was unreachable");
    game.commitConnection(dial);
    const auto access = parseAccessCode(grant.value);
    require(access.has_value(), "The campaign issued an unreadable access code");
    auto login = game.prepareAuthentication(access->key, access->code);
    require(login.has_value(), "The campaign delivery grant did not authenticate");
    game.commitAuthentication(*login);
}

void installIssuedTracer(GameSession &game, const ContentSet &content, const Resources::Reader &reader,
                         const SessionMission &mission) {
    auto &world = *game.state();
    const auto &source = mission.links[1];
    const auto &target = mission.links[0];
    connectCampaignDelivery(game, content, mission);
    auto copier = std::make_shared<CampaignCopier>(game, content, reader);
    game.attachFileCopier(copier->handle(), copier);
    const auto localSlot = copier->download(source, 0);

    connectCampaignConsole(game, content, target, "ARC Public Access Server");
    const auto installed = copier->upload(target, localSlot);
    auto concealedBank = *world.findHost(target)->files;
    require(concealedBank.erase(installed), "The expected concealment lost the uploaded file");

    constexpr ConsoleRequest launch{.action = ConsoleAction::Run, .directory = ConsoleDirectory::User,
                                    .program = "revelationtracer"};
    const auto previousAddress = world.plotTracerAddress;
    auto run = game.prepareConsole(launch);
    require(run.outcome() == ConsoleOutcome::Applied && run.state().plotTracerAddress == target &&
                world.plotTracerAddress == previousAddress,
            "The ARC Console did not stage the Tracer installation");
    game.commitConsole(run);
    require(world.plotTracerAddress == target && *world.findHost(target)->files == concealedBank,
            "Tracer did not record ARC and conceal its uploaded file");
    auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(disconnect);
}

void verifyTracerReply(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                       const Resources::Reader &reader, const SessionMission &mission) {
    auto &world = *game.state();
    const auto &source = mission.links[1];
    const auto &target = mission.links[0];
    const auto program = world.findHost(source)->files->atMemory(0)->data;
    const auto expiry = campaignEvent(world, {4, 13});
    const auto hasNotice = [&](const SessionMessage &message, std::string_view key) {
        return message.sender == mission.contact && message.subject.key == key;
    };
    const SessionDraft claim{mission.contact, "Operation report", formatSessionText(content, "en", mission.description), {}};
    auto wrongAddress = world;
    require(runPlotProgram(content, wrongAddress, source, program, {}).ran && wrongAddress.plotTracerAddress == source,
            "The issued program did not record the wrong test destination");
    auto unrelated = claim;
    unrelated.body = "I ran RevelationTracer.";
    require(runPlotReply(content, wrongAddress, claim.to, unrelated).handled && wrongAddress.messages == world.messages,
            "Mentioning the executable alone matched the Tracer objective");
    require(runPlotReply(content, wrongAddress, claim.to, claim).handled && wrongAddress.messages.size() == world.messages.size() + 1 &&
                hasNotice(wrongAddress.messages.back(), "hacker-elite:plot.tracer.retry") &&
                wrongAddress.account == world.account && wrongAddress.missions == world.missions &&
                wrongAddress.campaignState == world.campaignState && wrongAddress.worldSchedule == world.worldSchedule,
            "An incorrect run location did not leave Tracer open with a retry message");

    installIssuedTracer(game, content, reader, mission);
    auto missing = world;
    std::ranges::find(missing.companyWorld->computers, target, &SessionComputer::address)->name = "Unavailable ARC target";
    require(runPlotReply(content, missing, claim.to, claim).handled && missing.messages.size() == world.messages.size() + 1 &&
                missing.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable" &&
                missing.account == world.account && missing.missions == world.missions && missing.worldSchedule == world.worldSchedule,
            "A missing Tracer target did not publish only the compatibility notice");
    world.uplinkRating = 6;
    world.mail->uplinkScore = 85;
    game.save(storage, content);
    auto checkpoint = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(checkpoint.state()->sameWorld(world), "The Tracer run address changed on reopen");
    game.publish(checkpoint, content);
    auto &resumed = *game.state();
    auto queued = game.prepareMailSend(claim, "en");
    require(queued.outcome() == MailAdmission::Queued, "The Tracer reply was not queued");
    game.commitMailSend(queued);
    const auto submission = resumed.mail->pending.back().id;
    ++resumed.date;
    resumed.worldNextUpdate = resumed.date - 1;
    const auto before = resumed;
    auto direct = before;
    SessionRandom random(before.randomSeed);
    const auto deadline = before.date + 3600 * (2 + scaledCampaignDraw(random, 6));
    require(runPlotReply(content, direct, claim.to, claim).handled && direct.randomSeed == random.state() &&
                campaignEvent(direct, {4, 4}).date == deadline &&
                campaignEvent(direct, {4, 4}).sequence == before.worldSchedule->nextSequence,
            "Tracer success did not draw once for its exact follow-up deadline");
    auto payment = game.prepareWorldUpdate();
    require(resumed.sameWorld(before), "Tracer settled before the live mail commit");
    game.commitSecurity(payment);
    const auto confirmed = std::ranges::find_if(resumed.messages, [&](const auto &message) {
        return hasNotice(message, "hacker-elite:plot.tracer.confirmed");
    });
    const auto promotion = std::ranges::find_if(resumed.messages, [&](const auto &message) {
        return message.subject.key == "hacker-elite:mail.uplink.subject" && message.id >= before.mail->nextMessageId;
    });
    const auto score = static_cast<std::int32_t>(mission.difficulty);
    require(resumed.account.balance == before.account.balance + mission.payment &&
                resumed.mail->uplinkScore == before.mail->uplinkScore + score &&
                resumed.mail->neuromancerScore == before.mail->neuromancerScore + score &&
                resumed.progress->completedObjectives.contains(1) &&
                std::ranges::none_of(resumed.missions, [&](const auto &row) { return row.id == mission.id; }) &&
                resumed.campaignState.get(baseCampaignOwner, "tracer-resolved") == 1 &&
                resumed.campaignProgramVersion("faith") == *before.campaignProgramVersion("faith") + 1.0f &&
                confirmed != resumed.messages.end() && promotion != resumed.messages.end() && confirmed->id < promotion->id &&
                std::ranges::none_of(resumed.mail->pending, [&](const auto &row) { return row.id == submission; }) &&
                campaignEvent(resumed, {4, 4}).date >= before.date + 2 * 3600 &&
                campaignEvent(resumed, {4, 4}).date <= before.date + 7 * 3600 &&
                campaignEvent(resumed, {4, 13}) == expiry,
            "The Tracer claim lost its ordered notice, rewards, guard or follow-up deadline");
    game.save(storage, content);
    auto saved = prepareSession(storage, content, resumed.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(resumed), "Tracer settlement changed on reopen");
    auto replay = *saved.state();
    require(runPlotReply(content, replay, claim.to, claim).handled && replay.sameWorld(resumed),
            "Repeating a resolved Tracer claim paid again or scheduled another follow-up");
    game.publish(saved, content);
    auto &report = *game.state();
    const auto bulletin = campaignEvent(report, {4, 4});
    report.date = bulletin.date + 1;
    report.worldNextUpdate = bulletin.date;
    auto news = game.prepareWorldUpdate();
    game.commitSecurity(news);
    require(report.plotPhase == PlotScene{4, 4} && std::ranges::any_of(*report.news, [&](const auto &story) {
                const auto *headline = std::get_if<SessionText>(&story.headline);
                return story.type == 0 && story.date == report.date && headline &&
                       headline->key == "hacker-elite:plot.tracer.news-headline";
            }) && std::ranges::none_of(report.worldSchedule->events, [](const auto &event) { return event.plotScene() == PlotScene{4, 4}; }),
            "The saved Tracer follow-up did not publish its one bulletin");
    verifyDarwinIssue(game, content, storage, reader);
}

void checkTracerMission(const SessionState &candidate, const SessionMission &mission,
                        const std::string &targetAddress, const FileBank *unchangedBank = nullptr) {
    require(mission.type == 0 && mission.difficulty == 10 && mission.payment == 10000 &&
                mission.contact == "internal@Arunmor.net" && mission.contactTerms && mission.contactTerms->maximumPayment == 11000 &&
                mission.links.size() == 2 && mission.links[0] == targetAddress && mission.codes.size() == 1 &&
                mission.codes.front().address == mission.links[1] &&
                mission.details.arguments == MessageArguments{{"contact", mission.contact}, {"source", mission.links[1]},
                    {"target", targetAddress}, {"computer", "ARC Internal Services Machine"}},
            "Tracer lost its target, source grant, terms or briefing");
    const auto &server = mission.links[1];
    const auto *computer = candidate.findComputer(server);
    const auto *host = candidate.findHost(server);
    require(computer && computer->layout == ComputerLayout::FileServer && computer->company == "Arunmor" &&
                host && host->files, "Tracer lost its delivery bank");
    if (unchangedBank) {
        require(*host->files == *unchangedBank, "Tracer changed the full delivery bank");
        return;
    }
    require(std::ranges::any_of(host->files->entries(), [](const auto &file) {
                return file && file->data == FileData{"RevelationTracer", 2, 3, 0, 0, 1.0f, 0};
            }), "Tracer did not put the executable into its delivery bank");
}

void verifyArunmorExpiryOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                              SessionState checkpoint, const SessionMissionOffer &contested,
                                              const ArunmorExpiryExpectation &expected) {
    const auto expiry = expected.expiry;
    const auto bulletin = expected.bulletin;
    constexpr std::uint32_t hour = 3600;
    constexpr std::uint32_t day = 24 * hour;
    constexpr auto housekeeping = WorldEventKind::OfferExpiry;
    // Stage a late tie: the original campaign deadline is only about seven days after issue.
    const auto originalExpiry = campaignEvent(checkpoint, expiry).date;
    require(originalExpiry >= contested.date + 7 * day && originalExpiry <= contested.date + 7 * day + hour,
            "Expected an issued board offer waiting for its campaign expiry");
    const auto deadline = contested.date + 31 * day;
    const auto ordinary = std::ranges::find_if(checkpoint.missions, [](const auto &mission) {
        return mission.type == 1 && !mission.specialMission;
    });
    require(ordinary != checkpoint.missions.end(), "The Arunmor expiry fixture needs a first board row");
    auto control = *ordinary;
    control.id = static_cast<std::uint32_t>(checkpoint.missionBoard->nextMissionId++);
    control.npcPriority = false;
    const SessionMissionOffer first{control, deadline + 1, control.details, 0, 0};
    checkpoint.missionBoard->offers = {first, contested};
    if (!checkpoint.campaignProgramVersion("faith"))
        checkpoint.setCampaignProgramVersion("faith", 1.0f);
    const auto faith = *checkpoint.campaignProgramVersion("faith");
    auto &queue = *checkpoint.worldSchedule;
    isolateComputerActivity(checkpoint);
    checkpoint.date = deadline;
    checkpoint.worldNextUpdate = deadline - 1;
    checkpoint.loanInterestNext = deadline;
    queue.events.clear();
    queue.pendingPlots.clear();
    queue.missionDueEnabled = true;

    for (const bool plotFirst : {true, false}) {
        auto branch = checkpoint;
        auto &schedule = *branch.worldSchedule;
        if (plotFirst) schedule.insertPlotScene(deadline, expiry);
        for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) schedule.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
        if (!plotFirst) schedule.insertPlotScene(deadline, expiry);
        const auto name = std::string(expected.branchName) + (plotFirst ? "-expiry-first" : "-housekeeping-first");
        const auto storage = saveCampaignBranch(content, branch, name);
        auto opening = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opening, content);
        auto &world = *game.state();
        auto equal = game.prepareWorldUpdate();
        require(equal.dispatchesWorld(), "The campaign expiry equality check did not reach the scheduler");
        game.commitSecurity(equal);
        require(world.worldSchedule == schedule && world.missionBoard == branch.missionBoard &&
                    world.campaignProgramVersion("faith") == faith && world.campaignState == branch.campaignState,
                "The tied campaign expiry changed the offer or Faith at equality");

        world.date = deadline + 1;
        world.worldNextUpdate = deadline;
        const auto before = world;
        auto due = game.prepareWorldUpdate();
        require(world.sameWorld(before), "The tied campaign expiry published before commit");
        game.commitSecurity(due);
        const auto &offers = world.missionBoard->offers;
        const auto &events = world.worldSchedule->events;
        require(world.plotPhase == expiry && std::ranges::find(offers, first) != offers.end() &&
                    std::ranges::none_of(offers, [&](const auto &offer) {
                        return offer.mission.specialMission == contested.mission.specialMission;
                    }) &&
                    world.missions == before.missions && world.progress == before.progress &&
                    std::ranges::find(world.codes, contested.mission.codes.front()) == world.codes.end() &&
                    std::ranges::none_of(events, [&](const auto &event) { return event.plotScene() == expiry; }) &&
                    Test::firstScheduledDeadline(*world.worldSchedule, housekeeping) == deadline + 7 * day,
                "The two expiry callbacks lost their control row or changed the saved assignment or access");
        const auto followup = std::ranges::find(events, std::optional{bulletin}, &WorldEvent::plotScene);
        if (plotFirst) {
            require(world.campaignState.get(baseCampaignOwner, expected.resolution) == 1 &&
                        world.campaignProgramVersion("faith") == faith + expected.faithGain &&
                        std::ranges::count(events, std::optional{bulletin}, &WorldEvent::plotScene) == 1 &&
                        followup != events.end() && followup->sequence == schedule.nextSequence &&
                        followup->date >= world.date && followup->date < world.date + 6 * hour &&
                        (followup->date - world.date) % hour == 0,
                    "Campaign expiry did not publish Faith and its bulletin before ordinary successors");
        } else {
            require(world.campaignState == before.campaignState && world.campaignProgramVersion("faith") == faith &&
                        followup == events.end(),
                    "Campaign expiry resolved the offer after ordinary housekeeping had already removed it");
            auto ordinary = before;
            std::erase_if(ordinary.worldSchedule->events, [&](const auto &event) { return event.plotScene() == expiry; });
            const auto controlStorage = saveCampaignBranch(content, ordinary, name + "-ordinary-only");
            auto control = prepareSession(controlStorage, content, ordinary.profile, {}, {}, nullptr, reader);
            GameSession controlGame;
            controlGame.publish(control, content);
            auto update = controlGame.prepareWorldUpdate();
            controlGame.commitSecurity(update);
            auto ordinaryResult = *controlGame.state();
            ordinaryResult.plotPhase = expiry;
            require(world.sameWorld(ordinaryResult), "An empty campaign expiry consumed RNG or changed ordinary effects");
        }
        for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) {
            const auto event = std::ranges::find(events, kind, Test::StartupCampaign::fixtureNotificationKind);
            if (event == events.end() || std::ranges::count(events, kind, Test::StartupCampaign::fixtureNotificationKind) != 1 ||
                event->date <= world.date || event->sequence < schedule.nextSequence ||
                (plotFirst && event->sequence <= followup->sequence))
                throw std::runtime_error("The campaign expiry batch lost or reordered the successor for " +
                                         std::string(worldEventKindName(kind)));
        }
        game.save(storage, content);
        auto reopened = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(world), "Reopening changed the tied campaign expiry");
    }
}

void verifyTracerOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                       SessionState checkpoint, std::uint32_t deadline) {
    constexpr PlotScene issue{4, 1}, darwin{4, 7}, offerExpiry{4, 13};
    constexpr auto objective = std::optional{1u};
    constexpr std::uint32_t hour = 3600;
    constexpr std::uint32_t day = 24 * hour;
    const auto target = std::ranges::find(checkpoint.companyWorld->computers, "ARC Internal Services Machine",
                                          &SessionComputer::name);
    require(target != checkpoint.companyWorld->computers.end(), "The tied Tracer branch needs the ARC target");
    const auto targetAddress = target->address;
    isolateComputerActivity(checkpoint);
    checkpoint.bootComplete = true;
    checkpoint.date = deadline;
    checkpoint.worldNextUpdate = deadline - 1;
    checkpoint.loanInterestNext = deadline;
    checkpoint.worldSchedule->events.clear();
    checkpoint.worldSchedule->pendingPlots.clear();
    checkpoint.worldSchedule->missionDueEnabled = true;

    for (const bool allied : {false, true}) {
        for (const bool tracerFirst : {true, false}) {
            auto branch = checkpoint;
            branch.campaignState.set(baseCampaignOwner, campaignFactionKey, allied ? 1 : 0);
            auto &schedule = *branch.worldSchedule;
            if (tracerFirst) schedule.insertPlotScene(deadline, issue);
            for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) schedule.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
            if (!tracerFirst) schedule.insertPlotScene(deadline, issue);
            const auto storage = saveCampaignBranch(content, branch,
                std::string(allied ? "allied-tracer" : "tracer-offer") + (tracerFirst ? "-first" : "-last"));

            auto opening = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
            GameSession game;
            game.publish(opening, content);
            auto &world = *game.state();
            require(world.worldSchedule == schedule && world.missions == branch.missions && world.missionBoard == branch.missionBoard,
                    "Reopening altered the tied Tracer checkpoint");
            auto equal = game.prepareWorldUpdate();
            require(equal.dispatchesWorld(), "The Tracer equality check did not reach the world scheduler");
            game.commitSecurity(equal);
            require(world.worldSchedule == schedule && world.missions == branch.missions && world.missionBoard == branch.missionBoard,
                    "The Tracer batch ran at deadline equality");

            world.date = deadline + 1;
            world.worldNextUpdate = deadline;
            const auto before = world;
            auto due = game.prepareWorldUpdate();
            require(world.sameWorld(before), "The tied Tracer handoff published before commit");
            game.commitSecurity(due);
            const auto &offers = world.missionBoard->offers;
            const auto offer = std::ranges::find_if(offers, [&](const auto &row) { return row.mission.specialMission == objective; });
            const auto assigned = std::ranges::find(world.missions, objective, &SessionMission::specialMission);
            require(world.plotPhase == issue &&
                        std::ranges::count(world.missions, objective, &SessionMission::specialMission) == (allied ? 1 : 0) &&
                        std::ranges::count_if(offers, [&](const auto &row) { return row.mission.specialMission == objective; }) == (allied ? 0 : 1),
                    "The Tracer batch issued the wrong assignment or board offer");
            const auto &mission = allied ? *assigned : offer->mission;
            checkTracerMission(world, mission, targetAddress);
            require(allied || (offer->date == world.date && offer->minimumRating == 10 && offer->acceptRating == 99),
                    "The tied Tracer offer changed its date or admission ranks");
            const auto &grant = mission.codes.front();
            const auto access = parseAccessCode(grant.value);
            const auto *account = access ? world.findComputer(grant.address)->records.first("Name", access->key) : nullptr;
            require(account && account->field("Password") && *account->field("Password") == access->code &&
                        account->field("Security") && *account->field("Security") == "3" &&
                        (std::ranges::find(world.codes, grant) != world.codes.end()) == allied &&
                        (std::ranges::find(world.links, grant.address) != world.links.end()) == allied &&
                        (!allied || std::ranges::find(world.links, targetAddress) != world.links.end()),
                    "The Tracer batch lost the delivery account or published access to the wrong faction");

            const auto &events = world.worldSchedule->events;
            require(std::ranges::none_of(events, [&](const auto &event) { return event.plotScene() == issue; }) &&
                        std::ranges::count(events, std::optional{darwin}, &WorldEvent::plotScene) == 1 &&
                        std::ranges::count(events, std::optional{offerExpiry}, &WorldEvent::plotScene) == (allied ? 0 : 1),
                    "The Tracer batch lost or duplicated a plot successor");
            const auto &darwinEvent = campaignEvent(world, darwin);
            const auto checkDate = [&](const WorldEvent &event, std::uint32_t earliest, std::uint32_t hours) {
                return event.date >= earliest && event.date < earliest + hours * hour &&
                    (event.date - earliest) % hour == 0 && event.sequence >= schedule.nextSequence;
            };
            require(checkDate(darwinEvent, world.date + 4 * day, 5), "The tied Tracer lost the Darwin deadline");
            auto firstPlotSequence = darwinEvent.sequence;
            if (!allied) {
                const auto &expiryEvent = campaignEvent(world, offerExpiry);
                require(checkDate(expiryEvent, world.date + 7 * day, 2) &&
                            expiryEvent.sequence + 1 == darwinEvent.sequence,
                        "The tied Tracer offer lost its expiry before Darwin");
                firstPlotSequence = expiryEvent.sequence;
            }
            for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) {
                const auto event = std::ranges::find(events, kind, Test::StartupCampaign::fixtureNotificationKind);
                if (event == events.end() || std::ranges::count(events, kind, Test::StartupCampaign::fixtureNotificationKind) != 1 ||
                    event->date <= world.date || event->sequence < schedule.nextSequence ||
                    (tracerFirst ? event->sequence <= darwinEvent.sequence : event->sequence >= firstPlotSequence))
                    throw std::runtime_error("The Tracer batch lost or reordered the successor for " +
                                             std::string(worldEventKindName(kind)));
            }
            game.save(storage, content);
            auto reopened = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
            require(reopened.state()->sameWorld(world), "Reopening changed the tied Tracer handoff");
            if (!allied && tracerFirst) {
                verifyArunmorExpiryOrdinaryNotifications(content, reader, *reopened.state(), *offer,
                                                        {{4, 13}, {4, 4}, "tracer", "tracer-resolved", 1.0f});
                verifyArunmorDeliveryOrdinaryNotifications(content, reader, *reopened.state(), world.date + 1,
                                                            ArunmorDelivery::ControlledTest, &mission);
            }
        }
    }
}

void verifyTracerIssue(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                       const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {4, 1});
    verifyTracerOrdinaryNotifications(content, reader, world, deadline.date);
    const auto target = std::ranges::find(world.companyWorld->computers, "ARC Internal Services Machine", &SessionComputer::name);
    require(target != world.companyWorld->computers.end(), "The Tracer fixture has no ARC target");
    const auto targetAddress = target->address;
    constexpr auto objective = std::optional<std::uint32_t>{1};
    const auto offerFor = [=](const SessionState &candidate) {
        return std::ranges::find_if(candidate.missionBoard->offers, [=](const auto &offer) {
            return offer.mission.specialMission == objective;
        });
    };
    const auto assignmentFor = [=](const SessionState &candidate) {
        return std::ranges::find(candidate.missions, objective, &SessionMission::specialMission);
    };
    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto exact = game.prepareWorldUpdate();
    game.commitSecurity(exact);
    require(world.plotPhase == PlotScene{3, 4} && campaignEvent(world, {4, 1}) == deadline,
            "Tracer dispatched on the equal-date tick");

    ++world.date;
    world.worldNextUpdate = deadline.date;
    const CompanyWorldSource source{[&] { return loadSessionMask(content, reader, world.profile.gateway.defcon); },
        [&](std::string_view key) { return reader.read(key); }};
    const auto preparedServer = prepareFileServer(content, world, "Arunmor", source);
    auto missing = world;
    std::ranges::find(missing.companyWorld->computers, targetAddress, &SessionComputer::address)->name = "Missing ARC target";
    auto missingSchedule = std::move(*missing.worldSchedule);
    missing.worldSchedule.reset();
    (void)missingSchedule.detachDue(missing.date);
    const auto missingSequence = missingSchedule.nextSequence;
    (void)runPlotScene(content, missing, missingSchedule, {4, 1}, source);
    const auto *server = missing.findComputer(preparedServer.address);
    require(server && server->records.entries().size() == 1 && missing.findHost(server->address)->files->atMemory(0) &&
                missing.messages.size() == world.messages.size() + 2 &&
                missing.messages[world.messages.size()].subject.key == "hacker-elite:plot.inquiry.unavailable" &&
                missing.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable" &&
                missingSchedule.nextSequence == missingSequence && missing.missions == world.missions &&
                missing.missionBoard == world.missionBoard,
            "A missing Tracer target lost the delivery setup or published a mission or deadline");
    auto fullServer = preparedServer.state;
    const auto fullHost = std::ranges::find(fullServer.hosts, preparedServer.address, &SessionHost::address);
    require(fullHost != fullServer.hosts.end() && fullHost->files, "Tracer fixture has no delivery bank to fill");
    auto &fullBank = *fullHost->files;
    const auto capacity = static_cast<std::int32_t>(fullBank.memory().size());
    require(fullBank.insert({"Existing archive", 1, capacity}).has_value(), "Tracer fixture could not fill the delivery bank");
    enum class DeliveryBank { New, Full, Offline };
    using enum DeliveryBank;
    for (const auto &[faction, bank] : {std::pair{0, New}, {1, New}, {-1, New}, {0, Full}, {1, Full}, {0, Offline}, {1, Offline}}) {
        auto candidate = bank == New ? world : bank == Full ? fullServer : preparedServer.state;
        if (bank == Offline) {
            auto &computers = candidate.companyWorld->computers;
            std::ranges::find(computers, preparedServer.address, &SessionComputer::address)->running = false;
        }
        candidate.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        const auto sequence = schedule.nextSequence;
        const auto effects = runPlotScene(content, candidate, schedule, {4, 1}, source);
        const bool direct = faction == 1;
        const auto offer = offerFor(candidate);
        const auto assignment = assignmentFor(candidate);
        require((assignment != candidate.missions.end()) == direct &&
                    (offer != candidate.missionBoard->offers.end()) != direct && effects.playerGrants == direct,
                "Tracer was sent to the wrong faction destination");
        const auto &mission = direct ? *assignment : offer->mission;
        checkTracerMission(candidate, mission, targetAddress, bank == Full ? &fullBank : nullptr);
        SessionRandom random(preparedServer.state.randomSeed);
        std::string login = "tempaaaa";
        for (auto i = login.size(); i-- > 4;) login[i] = static_cast<char>('a' + scaledCampaignDraw(random, 26));
        const auto *account = candidate.findComputer(mission.links[1])->records.first("Name", login);
        require(mission.links[1] == preparedServer.address &&
                    candidate.findComputer(mission.links[1])->running == (bank != Offline) &&
                    candidate.companyWorld->computers.size() == preparedServer.state.companyWorld->computers.size() &&
                    account && account->field("Security") && *account->field("Security") == "3" &&
                    mission.codes.front().value == userIdAccessCode(login, "tracer") &&
                    (std::ranges::find(candidate.links, mission.links[1]) != candidate.links.end()) == direct &&
                    (std::ranges::find(candidate.codes, mission.codes.front()) != candidate.codes.end()) == direct,
                "Tracer changed its account draws or published access before assignment");
        if (!direct) {
            require(offer->minimumRating == 10 && offer->acceptRating == 99, "Tracer lost the board admission ranks");
            const auto expiry = candidate.date + 7 * 86400 + 3600 * scaledCampaignDraw(random, 2);
            require(std::ranges::any_of(schedule.events, [&](const auto &event) {
                return event.plotScene() == PlotScene{4, 13} && event.date == expiry && event.sequence == sequence;
            }), "Tracer did not schedule board expiry");
        }
        const auto darwin = candidate.date + 4 * 86400 + 3600 * scaledCampaignDraw(random, 5);
        require(candidate.plotPhase == PlotScene{4, 1} && candidate.randomSeed == random.state() && schedule.pendingPlots.empty() &&
                    std::ranges::any_of(schedule.events, [&](const auto &event) {
                        return event.plotScene() == PlotScene{4, 7} && event.date == darwin && event.sequence == sequence + (direct ? 0 : 1);
                    }),
                "Tracer changed the conditional deadline or its RNG order");
    }

    auto repeated = preparedServer.state;
    auto repeatedQueue = std::move(*repeated.worldSchedule);
    repeated.worldSchedule.reset();
    (void)repeatedQueue.detachDue(repeated.date);
    (void)runPlotScene(content, repeated, repeatedQueue, {4, 1}, source);
    const auto initialOffer = offerFor(repeated);
    require(initialOffer != repeated.missionBoard->offers.end(), "The first Tracer offer is missing");
    const auto first = *initialOffer;
    (void)runPlotScene(content, repeated, repeatedQueue, {4, 1}, source);
    const auto firstOffer = offerFor(repeated);
    const auto end = repeated.missionBoard->offers.end();
    require(firstOffer != end && std::next(firstOffer) != end, "Both Tracer offers are required");
    const auto second = *std::next(firstOffer);
    checkTracerMission(repeated, first.mission, targetAddress);
    checkTracerMission(repeated, second.mission, targetAddress);
    const auto *deliverySite = repeated.findComputer(preparedServer.address);
    const auto &bank = *repeated.findHost(preparedServer.address)->files;
    require(*offerFor(repeated) == first && second.date == first.date && second.mission.specialMission == objective &&
                second.mission.id != first.mission.id && second.mission.codes != first.mission.codes &&
                deliverySite->records.entries().size() == 2 &&
                std::ranges::count_if(bank.entries(), [](const auto &file) {
                    return file && file->data.title == "RevelationTracer";
                }) == 2 &&
                std::ranges::count(repeatedQueue.events, std::optional{PlotScene{4, 7}}, &WorldEvent::plotScene) == 2 &&
                std::ranges::count(repeatedQueue.events, std::optional{PlotScene{4, 13}}, &WorldEvent::plotScene) == 2,
            "Tied Tracer scenes did not issue ordered offers, independent grants and both pairs of deadlines");
    repeated.worldSchedule = std::move(repeatedQueue);
    const auto restored = decodeSessionRecord(encodeSessionRecord(repeated, content), repeated.profile, content);
    require(restored.sameWorld(repeated), "Duplicate Tracer offers changed on reopen");

    auto accepted = restored;
    assignMissionOffer(content, accepted, second.mission.id, std::nullopt, {});
    accepted.validate(content);
    const auto remainingOffer = offerFor(accepted);
    const auto transferred = assignmentFor(accepted);
    require(remainingOffer != accepted.missionBoard->offers.end() && *remainingOffer == first &&
                transferred != accepted.missions.end() && *transferred == second.mission &&
                std::ranges::find(accepted.codes, second.mission.codes.front()) != accepted.codes.end() &&
                std::ranges::find(accepted.codes, first.mission.codes.front()) == accepted.codes.end() &&
                decodeSessionRecord(encodeSessionRecord(accepted, content), accepted.profile, content).sameWorld(accepted),
            "Accepting the second Tracer offer changed the first or gave access to both accounts");

    auto expiring = restored;
    auto expiries = std::move(*expiring.worldSchedule);
    expiring.worldSchedule.reset();
    const auto initialFaith = expiring.campaignProgramVersion("faith");
    require(initialFaith.has_value(), "Repeated Tracer expiry needs an initial Faith version");
    std::vector<WorldEvent> deadlines;
    std::ranges::copy_if(expiries.events, std::back_inserter(deadlines), [](const auto &event) {
        return event.plotScene() == PlotScene{4, 13};
    });
    for (std::size_t i = 0; i < deadlines.size(); ++i) {
        auto due = deadlines[i];
        std::erase(expiries.events, due);
        expiring.date = due.date + 1;
        (void)runPlotScene(content, expiring, expiries, {4, 13}, {});
        const auto remaining = offerFor(expiring);
        require(expiring.campaignProgramVersion("faith") == *initialFaith + static_cast<float>(i + 1) &&
                    std::ranges::count(expiries.events, std::optional{PlotScene{4, 4}}, &WorldEvent::plotScene) ==
                        static_cast<std::ptrdiff_t>(i + 1) &&
                    expiring.missions == restored.missions && expiring.account == restored.account &&
                    expiring.progress == restored.progress &&
                    (i == 0 ? remaining != expiring.missionBoard->offers.end() && *remaining == second
                            : remaining == expiring.missionBoard->offers.end()),
                "Each Tracer expiry should remove the first matching offer, raise Faith and schedule one bulletin");
    }

    const auto before = world;
    auto issued = game.prepareWorldUpdate();
    require(world.sameWorld(before), "Tracer published before commit");
    game.commitSecurity(issued);
    const auto offer = offerFor(world);
    require(world.plotPhase == PlotScene{4, 1} && offer != world.missionBoard->offers.end(), "The Act 4 deadline did not issue Tracer");
    verifyArunmorExpiry(content, world, 1, 13, 4, "tracer-resolved", 1.0f, true);
    checkTracerMission(world, offer->mission, targetAddress);
    const auto mission = offer->mission;

    auto uptake = world;
    require(uptake.population && uptake.npcWorld && uptake.worldSchedule, "Tracer fixture needs NPC dispatch state");
    const auto investigator = std::ranges::find_if(uptake.population->people, [](const auto &person) {
        return person.agent && person.ratings.uplink.has_value();
    });
    require(investigator != uptake.population->people.end(), "Tracer fixture needs an NPC investigator");
    for (auto &person : uptake.population->people) person.targetable = false;
    investigator->targetable = true;
    investigator->ratings.uplink = offer->minimumRating;
    const auto npc = std::ranges::find(uptake.npcWorld->people, investigator->id, &SessionNpcPerson::person);
    require(npc != uptake.npcWorld->people.end(), "Tracer fixture needs the investigator's queue");
    npc->status = 0;
    auto retained = *offer;
    retained.mission.npcPriority = true;
    require(!uptake.missions.empty() && uptake.missions.front().type == 1, "Tracer fixture needs an ordinary control assignment");
    auto ordinary = uptake.missions.front();
    ordinary.id = static_cast<std::uint32_t>(uptake.missionBoard->nextMissionId++);
    ordinary.npcPriority = true;
    ordinary.paymentStatus = 0;
    uptake.missionBoard->offers = {retained, {ordinary, retained.date, ordinary.details, 0, 0}};
    auto uptakeSchedule = std::move(*uptake.worldSchedule);
    uptake.worldSchedule.reset();
    std::erase_if(uptakeSchedule.events, [](const auto &event) { return isStatelessPackEvent(event, "hacker-elite", "npc-dispatch"); });
    const auto dispatched = prepareNpcMissionDispatch(content, uptake, uptakeSchedule, uptake.date - 1, source);
    const auto assigned = std::ranges::find(dispatched.state.npcWorld->people, investigator->id, &SessionNpcPerson::person);
    require(dispatched.observation.investigator == investigator->id && dispatched.observation.mission == ordinary.id &&
                dispatched.state.missionBoard->offers == std::vector{retained} &&
                assigned != dispatched.state.npcWorld->people.end() && !assigned->missions.empty() &&
                assigned->missions.back().id == ordinary.id &&
                std::ranges::find(assigned->codes, mission.codes.front()) == assigned->codes.end() &&
                dispatched.state.missions == uptake.missions && dispatched.state.codes == uptake.codes,
            "NPC dispatch did not retain the campaign offer and its private grant while assigning the ordinary offer");

    world.uplinkRating = 11;
    const auto service = std::ranges::find(world.companyWorld->computers, "Uplink Internal Services System", &SessionComputer::name);
    require(service != world.companyWorld->computers.end(), "The Tracer fixture lacks Uplink Internal Services");
    auto boardDial = game.prepareConnection({"127.0.0.1", service->address}, true, content);
    require(boardDial.connected(), "Could not reach the Tracer mission board");
    game.commitConnection(boardDial);
    auto boardLogin = game.prepareAuthentication(world.profile.registration.name, world.profile.registration.password);
    require(boardLogin.has_value(), "Could not authenticate to the Tracer mission board");
    game.commitAuthentication(*boardLogin);
    auto automatic = game.prepareMissionAdmission(mission.id, content);
    require(automatic.outcome() == MissionAdmissionOutcome::InsufficientRating,
            "Tracer could be auto-accepted at a playable rank");
    auto contact = game.prepareMissionContact(mission.id, content);
    require(contact.outcome() == MissionContactOutcome::Eligible, "Tracer was unavailable through Contact");
    game.commitMissionContact(contact);
    auto agreement = game.prepareMissionContactQuestion(MissionContactQuestion::Agree);
    require(agreement.outcome() == MissionContactOutcome::Agreed, "Tracer Contact could not accept the offer");
    game.commitMissionContact(agreement);
    require(offerFor(world) == world.missionBoard->offers.end() && assignmentFor(world) != world.missions.end() &&
                *assignmentFor(world) == mission && std::ranges::find(world.codes, mission.codes.front()) != world.codes.end() &&
                std::ranges::all_of(mission.links, [&](const auto &link) { return std::ranges::find(world.links, link) != world.links.end(); }),
            "Accepting Tracer lost its assignment or access grants");
    auto leaveBoard = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(leaveBoard);
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "Tracer terms or parallel deadlines changed on reopen");
    verifyArunmorExpiry(content, *reopened.state(), 1, 13, 4, "tracer-resolved", 1.0f, false);
    game.publish(reopened, content);
    verifyTracerReply(game, content, storage, reader, mission);
}

void verifyProgramOfferBoundary(const ContentSet &content, const Resources::Reader &reader, SessionState checkpoint) {
    constexpr PlotScene investigation{3, 4}, tracer{4, 1};
    const auto deadline = campaignEvent(checkpoint, tracer);
    checkpoint.date = deadline.date;
    checkpoint.worldNextUpdate = deadline.date - 1;
    checkpoint.campaignState.set(baseCampaignOwner, campaignFactionKey, -1);
    checkpoint.setCampaignProgramVersion("faith", 0.5f);
    checkpoint.mail->pending.clear();
    auto &events = checkpoint.worldSchedule->events;
    for (auto &event : events) {
        if (event == deadline || event.date > deadline.date + 10) continue;
        event.date = deadline.date + 86400;
        if (isLoanInterestEvent(event)) checkpoint.loanInterestNext = event.date;
    }
    std::ranges::sort(events, {}, [](const WorldEvent &event) { return std::pair{event.date, event.sequence}; });

    const auto storage = saveCampaignBranch(content, checkpoint, "program-offer-boundary");
    GameSession game;
    const auto reopen = [&] {
        game.save(storage, content);
        auto saved = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
        require(saved.state()->sameWorld(*game.state()), "The program offer boundary changed on reopen");
        game.publish(saved, content);
    };
    auto opening = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
    game.publish(opening, content);
    const auto sweep = [&] {
        auto update = game.prepareLiveWorldUpdate();
        game.commitSecurity(update);
    };
    sweep();
    require(game.state()->plotPhase == investigation && campaignEvent(*game.state(), tracer) == deadline,
            "The program offer closed at deadline equality");

    constexpr std::array versions{1.0f, 1.25f};
    for (const auto version : versions) {
        auto submission = game.prepareMailSend({"internal@Arunmor.net", "Program submission",
            "For your review.", FileData{"Revelation", 2, 3, 0, 0, version, 10}}, "en");
        require(submission.outcome() == MailAdmission::Queued, "Cannot queue a submission at the offer deadline");
        game.commitMailSend(submission);
    }
    reopen();
    const auto before = *game.state();
    const auto later = before.mail->pending.back();
    const auto purchases = [](const SessionState &world) {
        return std::ranges::count_if(world.messages, [](const SessionMessage &message) {
            return message.body.key == "hacker-elite:plot.revelation-submission.purchased";
        });
    };
    game.state()->date = game.state()->worldNextUpdate + 1;
    sweep();
    const auto &opened = *game.state();
    require(opened.plotPhase == tracer && opened.mail->pending == std::vector{later} &&
                opened.account.balance == before.account.balance + 25000 &&
                opened.mail->uplinkScore == before.mail->uplinkScore + 10 &&
                opened.mail->neuromancerScore == before.mail->neuromancerScore + 10 &&
                opened.campaignProgramVersion("faith") == versions.front() &&
                purchases(opened) == purchases(before) + 1 &&
                std::ranges::count_if(opened.missionBoard->offers, [](const auto &offer) {
                    return offer.mission.specialMission == 1;
                }) == 1,
            "The due sweep did not buy the first version before opening the Tracer offer");

    reopen();
    auto &world = *game.state();
    const auto purchased = world;
    world.date = world.worldNextUpdate + 1;
    sweep();
    require(world.plotPhase == tracer && world.mail->pending.empty() &&
                world.account == purchased.account && world.campaignPrograms == purchased.campaignPrograms &&
                world.mail->uplinkScore == purchased.mail->uplinkScore &&
                world.mail->neuromancerScore == purchased.mail->neuromancerScore &&
                world.messages == purchased.messages && world.missionBoard == purchased.missionBoard &&
                world.worldSchedule == purchased.worldSchedule,
            "The second submission received a reply or changed the new phase's offer");
    reopen();
}

struct BulletinText {
    std::string_view headline;
    std::string_view details;
    MessageArguments arguments;
    std::int32_t type = 0;
    std::string_view target{};
    std::optional<MessageArguments> headlineArguments{};
};

struct BulletinExpectation {
    PlotScene scene;
    std::optional<PlotScene> successor;
    std::string_view scope;
    std::vector<BulletinText> newestFirst;
    std::uint32_t successorDays;
    std::uint32_t successorHourChoices;
    bool immediateSuccessorWhenFirst = false;
    std::vector<SessionState::CampaignVersionRow> versionReport{};
    std::optional<WorldEvent> retainedEvent{};
    std::uint32_t successorHours = 0;
};

using BulletinEffectsCheck = std::function<void(const SessionState &published, const SessionState &ordinary, bool sceneFirst)>;

void verifyBulletinOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                         SessionState checkpoint, std::uint32_t deadline,
                                         const BulletinExpectation &expected, const BulletinEffectsCheck &checkEffects = {}) {
    constexpr std::uint32_t hour = 3600;
    constexpr std::uint32_t day = 24 * hour;
    const SessionNews agedStory{deadline - 31 * day, 0, "", "", std::string("Aged research report")};
    isolateComputerActivity(checkpoint);
    checkpoint.date = deadline;
    checkpoint.worldNextUpdate = deadline - 1;
    checkpoint.bootComplete = true;
    checkpoint.news = std::vector{agedStory};
    checkpoint.worldSchedule->events.clear();
    checkpoint.worldSchedule->pendingPlots.clear();
    checkpoint.worldSchedule->missionDueEnabled = true;
    checkpoint.loanInterestNext = deadline;
    if (expected.retainedEvent)
        checkpoint.worldSchedule->events.push_back(*expected.retainedEvent);

    for (const bool bulletinFirst : {true, false}) {
        auto branch = checkpoint;
        auto &schedule = *branch.worldSchedule;
        if (bulletinFirst) schedule.insertPlotScene(deadline, expected.scene);
        for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) schedule.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
        if (!bulletinFirst) schedule.insertPlotScene(deadline, expected.scene);
        const bool immediate = bulletinFirst && expected.immediateSuccessorWhenFirst;
        if (immediate) {
            auto due = branch;
            due.date = deadline + 1;
            due.worldNextUpdate = deadline;
            bool found = false;
            for (std::uint32_t seed = 1; seed <= 32 && !found; ++seed) {
                const auto activity = prepareComputerActivity(content, due, seed);
                SessionRandom random(activity.randomSeed());
                if (!activity.requested() && scaledCampaignDraw(random, expected.successorHourChoices) == 0) {
                    branch.randomSeed = seed;
                    found = true;
                }
            }
            require(found, "The warning fixture could not schedule an immediate launch");
        }
        const auto storage = saveCampaignBranch(content, branch,
            bulletinFirst ? std::string(expected.scope) + "-before-notifications" :
                            "notifications-before-" + std::string(expected.scope));
        auto opening = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opening, content);
        auto &state = *game.state();
        require(state.worldSchedule == schedule && state.news == checkpoint.news,
                "Reopening reordered the campaign bulletin and ordinary notifications");
        if (!expected.versionReport.empty())
            require(state.campaignPrograms == checkpoint.campaignPrograms && !state.hasCampaignVersionReport(),
                    "Reopening changed the saved program versions or published the report early");
        {
            auto equal = game.prepareWorldUpdate();
            require(equal.dispatchesWorld(), "The equality check did not reach the world scheduler");
            require(equal.state().worldSchedule == schedule && equal.state().news == checkpoint.news &&
                        equal.state().plotPhase == checkpoint.plotPhase,
                    "The bulletin or ordinary notifications changed the phase, news or schedule at deadline equality");
            require(equal.state().campaignVersionReportEntries() == checkpoint.campaignVersionReportEntries(),
                    "The campaign report changed at deadline equality");
            if (!expected.versionReport.empty())
                require(equal.state().campaignPrograms == checkpoint.campaignPrograms,
                        "The saved program versions changed at deadline equality");
            if (checkEffects)
                require(equal.state().missions == checkpoint.missions && equal.state().messages == state.messages &&
                            equal.state().personalMail == state.personalMail && equal.state().plotAgents == state.plotAgents &&
                            equal.state().plotPersonNames == state.plotPersonNames && equal.state().campaignState == state.campaignState &&
                            equal.state().links == state.links && equal.state().codes == state.codes,
                        "A tied campaign callback changed assignments, mail or roles at deadline equality");
            // Keep the saved seed for the replay that stages an immediate launch.
            if (!immediate) {
                game.commitSecurity(equal);
                require(state.worldSchedule == schedule && state.news == checkpoint.news,
                        "Committing the equality tick changed the bulletin or notifications");
            }
        }

        state.date = deadline + 1;
        state.worldNextUpdate = deadline;
        const auto before = state;
        auto due = game.prepareWorldUpdate();
        require(state.sameWorld(before), "The tied campaign bulletin published before commit");
        game.commitSecurity(due);
        const auto &news = *state.news;
        const auto matchesBulletin = [&](const SessionNews &story, const BulletinText &bulletin) {
            const auto *headline = std::get_if<SessionText>(&story.headline);
            const auto *details = story.details ? std::get_if<SessionText>(&*story.details) : nullptr;
            return story.type == bulletin.type && story.date == deadline + 1 &&
                (bulletin.target.empty() || (story.data1 == bulletin.target && story.data2.empty())) &&
                headline && headline->key == bulletin.headline &&
                (!bulletin.headlineArguments || headline->arguments == *bulletin.headlineArguments) &&
                details && details->key == bulletin.details && details->arguments == bulletin.arguments;
        };
        const auto publishedByScene = [&](const SessionNews &story) {
            return std::ranges::any_of(expected.newestFirst, [&](const auto &bulletin) {
                return matchesBulletin(story, bulletin);
            });
        };
        require(state.plotPhase == expected.scene &&
                    std::ranges::count_if(news, publishedByScene) == static_cast<std::ptrdiff_t>(expected.newestFirst.size()) &&
                    (expected.newestFirst.empty() || !std::ranges::search(news, expected.newestFirst, matchesBulletin).empty()),
                "The tied campaign callback lost, duplicated or reordered its dated articles");
        if (!expected.versionReport.empty()) {
            require(state.campaignVersionReport == expected.versionReport &&
                        state.campaignVersionReportEntries() == 1 && state.campaignPrograms == checkpoint.campaignPrograms,
                    "The tied version report changed the program versions or lost its report entry");
        }
        const bool displacesAgedStory = bulletinFirst && !expected.newestFirst.empty();
        if (displacesAgedStory) {
            require(std::ranges::find(news, agedStory) == news.end(),
                    "Housekeeping kept the aged story after the campaign bulletin displaced it");
        }
        if (!bulletinFirst || !expected.successor || !expected.versionReport.empty() || expected.newestFirst.empty() || checkEffects) {
            // Security reset can publish recovery news before housekeeping reaches the old story.
            auto ordinaryOnly = before;
            std::erase_if(ordinaryOnly.worldSchedule->events, [&](const auto &event) { return event.plotScene() == expected.scene; });
            const auto controlStorage = saveCampaignBranch(content, ordinaryOnly,
                std::string(expected.scope) + (bulletinFirst ? "-first-ordinary-only" : "-ordinary-only"));
            auto control = prepareSession(controlStorage, content, branch.profile, {}, {}, nullptr, reader);
            GameSession controlGame;
            controlGame.publish(control, content);
            auto dispatch = controlGame.prepareWorldUpdate();
            controlGame.commitSecurity(dispatch);
            auto surroundingNews = news;
            std::erase_if(surroundingNews, publishedByScene);
            auto ordinaryNews = *controlGame.state()->news;
            require(!ordinaryNews.empty(), "Ordinary housekeeping discarded the only aged story");
            if (displacesAgedStory) std::erase(ordinaryNews, agedStory);
            require(surroundingNews == ordinaryNews, "The bulletin changed unrelated news in the ordinary batch");
            if (checkEffects)
                checkEffects(state, *controlGame.state(), bulletinFirst);
            else if (!expected.successor) {
                auto ordinaryWorld = *controlGame.state();
                ordinaryWorld.news = state.news;
                ordinaryWorld.plotPhase = expected.scene;
                require(state.sameWorld(ordinaryWorld),
                        "The final bulletin changed RNG, deadlines or unrelated world state");
            }
        }
        const auto &events = state.worldSchedule->events;
        const WorldEvent *next = nullptr;
        if (expected.successor) {
            next = &campaignEvent(state, *expected.successor);
            const auto earliest = deadline + 1 + expected.successorDays * day + expected.successorHours * hour;
            require(next->date >= earliest && next->date < earliest + expected.successorHourChoices * hour &&
                        (!immediate || next->date == state.date) &&
                        (next->date - earliest) % hour == 0 && next->sequence >= schedule.nextSequence &&
                        std::ranges::count(events, expected.successor, &WorldEvent::plotScene) == 1 &&
                        std::ranges::none_of(events, [&](const auto &event) { return event.plotScene() == expected.scene; }),
                    "The tied campaign bulletin lost or duplicated its plot successor");
        } else {
            auto pending = events | std::views::filter([](const WorldEvent &event) { return event.plotScene().has_value(); });
            auto retained = schedule.events | std::views::filter([deadline](const WorldEvent &event) {
                return event.plotScene().has_value() && event.date > deadline;
            });
            require(std::ranges::equal(pending, retained), "The final bulletin changed the retained plot deadlines");
        }
        for (auto kind : Test::StartupCampaign::ordinaryNotificationKinds) {
            const auto event = std::ranges::find(events, kind, Test::StartupCampaign::fixtureNotificationKind);
            if (event == events.end() || std::ranges::count(events, kind, Test::StartupCampaign::fixtureNotificationKind) != 1 ||
                event->date <= state.date || event->sequence < schedule.nextSequence ||
                (next && (bulletinFirst ? event->sequence <= next->sequence : event->sequence >= next->sequence)))
                throw std::runtime_error("The campaign bulletin lost or reordered the successor for " +
                                         std::string(worldEventKindName(kind)));
        }
        game.save(storage, content);
        const auto reopened = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(state), "Reopening changed the tied campaign bulletin results");
    }
}

void verifyFindingsOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                         SessionState checkpoint, std::uint32_t deadline) {
    checkpoint.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);
    verifyBulletinOrdinaryNotifications(content, reader, std::move(checkpoint), deadline,
        {{3, 3}, PlotScene{3, 4}, "findings", {{"hacker-elite:plot.arunmor-findings.headline",
         "hacker-elite:plot.arunmor-findings.aligned-details", {}}}, 2, 12});
}

void verifyInvestigationOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                               SessionState checkpoint, std::uint32_t deadline) {
    // Keep the name that was captured at selection, even when the saved Person role is gone.
    const auto name = checkpoint.plotPersonNames.try_emplace("opening-lead", "Saved investigation lead").first->second;
    checkpoint.plotAgents.erase("opening-lead");
    verifyBulletinOrdinaryNotifications(content, reader, std::move(checkpoint), deadline,
        {{3, 4}, PlotScene{4, 1}, "investigation", {{"hacker-elite:plot.arc-investigation.headline",
         "hacker-elite:plot.arc-investigation.named-details", {{"person", name}}}}, 2, 12});
}

void verifyLaunchWarningOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                              SessionState checkpoint, std::uint32_t deadline) {
    verifyBulletinOrdinaryNotifications(content, reader, std::move(checkpoint), deadline,
        {{5, 1}, PlotScene{5, 2}, "launch-warning", {{"hacker-elite:plot.revelation-launch.warning-headline",
         "hacker-elite:plot.revelation-launch.warning-details", {}}}, 0, 6, true});
}

void verifyOutbreakReportOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                               const SessionState &checkpoint) {
    const auto deadline = campaignEvent(checkpoint, {5, 4}).date;
    verifyBulletinOrdinaryNotifications(content, reader, checkpoint, deadline,
        {{5, 4}, PlotScene{6, 1}, "outbreak-report", {{"hacker-elite:plot.revelation-launch.outbreak-headline",
         "hacker-elite:plot.revelation-launch.outbreak-details", {}}}, 2, 12});
}

void verifyActSixReportOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                             const SessionState &checkpoint, PlotScene scene) {
    const std::array<BulletinExpectation, 3> reports{{
        {{6, 1}, PlotScene{6, 2}, "investigation-statement",
         {{"hacker-elite:plot.revelation-investigation.statement-headline",
         "hacker-elite:plot.revelation-investigation.statement-details", {}}}, 7, 12},
        {{6, 2}, PlotScene{6, 3}, "investigation-verdict",
         {{"hacker-elite:plot.revelation-investigation.verdict-headline",
         "hacker-elite:plot.revelation-investigation.verdict-details", {}}}, 4, 12},
        {{6, 3}, std::nullopt, "investigation-retrospective",
         {{"hacker-elite:plot.revelation-investigation.retrospective-headline",
         "hacker-elite:plot.revelation-investigation.retrospective-details", {}}}, 0, 0},
    }};
    const auto report = std::ranges::find(reports, scene, &BulletinExpectation::scene);
    require(report != reports.end(), "Unknown Act 6 investigation report");
    verifyBulletinOrdinaryNotifications(content, reader, checkpoint, campaignEvent(checkpoint, scene).date, *report);
}

void verifyAct1InquiryReportsOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                                    const SessionState &checkpoint) {
    const auto verifyMailAndRoles = [](const SessionState &published, const SessionState &ordinary, bool) {
        require(published.personalMail == ordinary.personalMail && published.messages == ordinary.messages &&
                    published.plotAgents == ordinary.plotAgents && published.plotPersonNames == ordinary.plotPersonNames &&
                    published.campaignState == ordinary.campaignState,
                "An inquiry report modified the retained mail, roles or cancellation state");
    };
    auto doubts = checkpoint;
    const auto runnerUp = std::ranges::find_if(doubts.population->people, [](const SessionPerson &person) {
        return person.agent && !person.agent->handle.empty();
    });
    require(runnerUp != doubts.population->people.end(), "The doubts report needs a saved runner-up");
    doubts.plotPersonNames.insert_or_assign("opening-runner-up", runnerUp->name);
    doubts.plotAgents.erase("opening-runner-up");
    const auto alias = runnerUp->agent->handle;
    verifyBulletinOrdinaryNotifications(content, reader, std::move(doubts), checkpoint.date,
        {{1, 3}, PlotScene{1, 4}, "inquiry-doubts",
         {{"hacker-elite:plot.inquiry.doubts-headline", "hacker-elite:plot.inquiry.doubts-details",
           {{"alias", alias}}}}, 2, 12}, verifyMailAndRoles);

    for (const bool cancelled : {false, true}) {
        auto warning = checkpoint;
        if (cancelled)
            warning.campaignState.set(baseCampaignOwner, "inquiry-warning-cancelled", 1);
        std::vector<BulletinText> bulletins;
        if (!cancelled)
            bulletins.push_back({"hacker-elite:plot.inquiry.warning-headline",
                                 "hacker-elite:plot.inquiry.warning-details", {}});
        verifyBulletinOrdinaryNotifications(content, reader, std::move(warning), checkpoint.date,
            {{1, 8}, PlotScene{2, 1}, cancelled ? "inquiry-warning-cancelled" : "inquiry-warning-report",
             std::move(bulletins), 3, 12}, verifyMailAndRoles);
    }
}

void verifyAct4ResultOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                            const SessionState &checkpoint) {
    struct Result {
        std::uint32_t scene;
        std::string_view name;
        PlotScene later;
    };
    constexpr std::array results{
        Result{4, "tracer", {4, 7}}, Result{5, "leader", {4, 7}}, Result{6, "infiltration", {4, 7}},
        Result{10, "darwin", {4, 2}}, Result{11, "jury", {4, 9}}, Result{12, "shiny-hammer", {5, 1}},
    };
    for (const auto &result : results) {
        const auto scope = "act4-result-" + std::string(result.name);
        const auto prefix = "hacker-elite:plot." + std::string(result.name);
        const auto headline = prefix + ".news-headline";
        const auto details = prefix + ".news-details";
        auto branch = checkpoint;
        const auto sequence = branch.worldSchedule->nextSequence;
        branch.worldSchedule->insertPlotScene(checkpoint.date + 86400, result.later);
        const auto retained = std::ranges::find(branch.worldSchedule->events, sequence, &WorldEvent::sequence);
        require(retained != branch.worldSchedule->events.end(), "The result fixture lost its later scene");
        verifyBulletinOrdinaryNotifications(content, reader, branch, checkpoint.date,
            {.scene = {4, result.scene}, .successor = std::nullopt, .scope = scope,
             .newestFirst = {{headline, details, {}}}, .successorDays = 0,
             .successorHourChoices = 0, .retainedEvent = *retained});
    }
}

void verifyVersionReportOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                              SessionState checkpoint, std::uint32_t deadline) {
    checkpoint.setCampaignProgramVersion("faith", 0.2f);
    checkpoint.setCampaignProgramVersion("revelation", 1.0f);
    verifyBulletinOrdinaryNotifications(content, reader, std::move(checkpoint), deadline,
        {{3, 2}, PlotScene{3, 3}, "version-report",
         {{"hacker-elite:plot.version-report.service-headline",
           "hacker-elite:plot.version-report.service-details", {}},
          {"hacker-elite:plot.version-report.research-headline",
           "hacker-elite:plot.version-report.research-details", {}}},
         2, 12, false, SessionState::legacyCampaignVersionReport()});
}

void verifyArcInvestigation(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                            const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {3, 4});
    verifyInvestigationOrdinaryNotifications(content, reader, world, deadline.date);
    world.date = deadline.date + 1;
    world.worldNextUpdate = deadline.date;
    const auto before = world;
    const auto *lead = world.findPerson(world.plotAgents.at("opening-lead"));
    require(lead && lead->agent && lead->name != lead->agent->handle,
            "The investigation fixture needs distinct names for the lead Agent");
    const auto name = lead->name;
    const auto bulletin = [&](const SessionNews &story, std::string_view savedName) {
        const auto *headline = std::get_if<SessionText>(&story.headline);
        const auto *details = story.details ? std::get_if<SessionText>(&*story.details) : nullptr;
        if (story.type != 0 || story.date != before.date || !headline || !details ||
            headline->key != "hacker-elite:plot.arc-investigation.headline") return false;
        return !savedName.empty() ? details->key == "hacker-elite:plot.arc-investigation.named-details" &&
            details->arguments == MessageArguments{{"person", std::string(savedName)}} :
            details->key == "hacker-elite:plot.arc-investigation.generic-details" && details->arguments.empty();
    };
    SessionRandom random(before.randomSeed);
    const auto nextDate = before.date + 2 * 86400 + 3600 * scaledCampaignDraw(random, 12);
    constexpr std::string_view recordedName = "Name at selection";
    enum class LeadState { SavedName, NameOnly, LegacyRole, Unknown };
    for (const auto input : {LeadState::SavedName, LeadState::NameOnly, LeadState::LegacyRole, LeadState::Unknown}) {
        auto candidate = before;
        std::string_view expectedName;
        if (input == LeadState::NameOnly || input == LeadState::Unknown)
            candidate.plotAgents.erase("opening-lead");
        if (input == LeadState::SavedName || input == LeadState::NameOnly) {
            candidate.plotPersonNames.insert_or_assign("opening-lead", recordedName);
            expectedName = recordedName;
        } else {
            candidate.plotPersonNames.erase("opening-lead");
            if (input == LeadState::LegacyRole) expectedName = name;
        }
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        const auto sequence = schedule.nextSequence;
        (void)runPlotScene(content, candidate, schedule, {3, 4}, {});
        require(candidate.plotPhase == PlotScene{3, 4} && candidate.news->size() == before.news->size() + 1 &&
                    bulletin(candidate.news->front(), expectedName) && candidate.randomSeed == random.state() &&
                    schedule.pendingPlots.empty() && std::ranges::any_of(schedule.events, [&](const auto &event) {
                        return event.plotScene() == PlotScene{4, 1} && event.date == nextDate && event.sequence == sequence;
                    }),
                "The ARC investigation did not publish its article and one-draw Act 4 deadline");
    }
    auto staged = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The ARC investigation published before commit");
    game.commitSecurity(staged);
    require(world.plotPhase == PlotScene{3, 4} && world.hasCampaignVersionReport() &&
                std::ranges::any_of(*world.news, [&](const auto &story) { return bulletin(story, name); }) &&
                world.worldSchedule->pendingPlots.empty() && campaignEvent(world, {4, 1}).date >= world.date,
            "Scheduled ARC investigation lost the saved name, report unlock or Act 4 deadline");
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "The ARC investigation or Act 4 deadline changed on reload");
    verifyProgramOfferBoundary(content, reader, *reopened.state());
    game.publish(reopened, content);
    verifyTracerIssue(game, content, storage, reader);
}

void verifyArunmorFindings(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                           const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {3, 3});
    world.date = deadline.date + 1;
    world.worldNextUpdate = deadline.date;
    const auto before = world;
    const auto bulletin = [&](const auto &story, std::string_view detailsKey) {
        const auto *headline = std::get_if<SessionText>(&story.headline);
        const auto *details = story.details ? std::get_if<SessionText>(&*story.details) : nullptr;
        return story.type == 0 && story.date == before.date && headline && details &&
            headline->key == "hacker-elite:plot.arunmor-findings.headline" && details->key == detailsKey;
    };
    const auto aligned = "hacker-elite:plot.arunmor-findings.aligned-details";
    const auto open = "hacker-elite:plot.arunmor-findings.open-details";
    SessionRandom random(before.randomSeed);
    const auto nextDate = before.date + 2 * 86400 + 3600 * scaledCampaignDraw(random, 12);
    for (const auto faction : {0, -1, 1}) {
        auto candidate = before;
        candidate.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        const auto sequence = schedule.nextSequence;
        (void)runPlotScene(content, candidate, schedule, {3, 3}, {});
        const auto next = std::ranges::find(schedule.events, std::optional{PlotScene{3, 4}}, &WorldEvent::plotScene);
        require(candidate.plotPhase == PlotScene{3, 3} &&
                    candidate.campaignState.get(baseCampaignOwner, campaignFactionKey) == faction &&
                    candidate.news->size() == before.news->size() + 1 &&
                    bulletin(candidate.news->front(), faction == 1 ? aligned : open) &&
                    candidate.messages == before.messages && candidate.missions == before.missions &&
                    candidate.missionBoard == before.missionBoard && candidate.randomSeed == random.state() &&
                    schedule.pendingPlots.empty() && next != schedule.events.end() &&
                    next->date == nextDate && next->sequence == sequence,
                "Arunmor findings did not select the faction bulletin and leave its one-draw successor");
    }
    auto staged = game.prepareWorldUpdate();
    require(world.sameWorld(before), "Arunmor findings published before commit");
    game.commitSecurity(staged);
    require(world.plotPhase == PlotScene{3, 3} && world.hasCampaignVersionReport() &&
                std::ranges::any_of(*world.news, [&](const auto &story) { return bulletin(story, open); }) &&
                world.worldSchedule->pendingPlots.empty() && campaignEvent(world, {3, 4}).date > world.date,
            "Scheduled Arunmor findings lost the bulletin, report unlock or scene 4");
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "Arunmor findings or scene 4 changed on reload");
    game.publish(reopened, content);
    verifyArcInvestigation(game, content, storage, reader);
}

void verifyPairedAct3Reports(const ContentSet &content, const Resources::Reader &reader, SessionState checkpoint) {
    constexpr PlotScene findings{3, 3}, investigation{3, 4}, tracer{4, 1};
    const auto deadline = campaignEvent(checkpoint, findings).date;
    checkpoint.worldSchedule->insertPlotScene(deadline, findings);
    checkpoint.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);
    // Keep ordinary deadlines outside the report chain, including both random offsets.
    for (auto &event : checkpoint.worldSchedule->events) {
        if (event.plotScene() || event.date > deadline + 7 * 86400) continue;
        event.date = deadline + 7 * 86400;
        if (isLoanInterestEvent(event)) checkpoint.loanInterestNext = event.date;
    }
    std::ranges::sort(checkpoint.worldSchedule->events, {}, [](const auto &event) {
        return std::pair{event.date, event.sequence};
    });
    const auto storage = saveCampaignBranch(content, checkpoint, "paired-act3-reports");
    auto opening = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    const auto lead = game.state()->findPerson(game.state()->plotAgents.at("opening-lead"))->name;
    const auto events = [&](PlotScene scene) {
        std::vector<WorldEvent> result;
        for (const auto &event : game.state()->worldSchedule->events)
            if (event.plotScene() == scene) result.push_back(event);
        return result;
    };
    const auto advance = [&](std::uint32_t date) {
        game.state()->date = date;
        game.state()->worldNextUpdate = date - 1;
        auto update = game.prepareWorldUpdate();
        game.commitSecurity(update);
    };
    const auto dispatch = [&](PlotScene scene, PlotScene successor, std::string_view headline,
                              std::string_view details, const MessageArguments &arguments) {
        int publications = 0;
        while (!events(scene).empty()) {
            const auto before = events(scene);
            const auto previousSuccessors = events(successor).size();
            const auto due = before.front().date;
            const auto count = std::ranges::count(before, due, &WorldEvent::date);
            advance(due);
            require(events(scene) == before && events(successor).size() == previousSuccessors,
                    "A paired Act 3 report dispatched at its exact deadline");
            advance(due + 1);
            const auto after = events(successor);
            require(game.state()->plotPhase == scene && events(scene).size() + count == before.size() &&
                        after.size() == previousSuccessors + count,
                    "Paired Act 3 reports lost a dispatch or successor insertion");
            require(std::ranges::count_if(*game.state()->news, [&](const auto &story) {
                const auto *title = std::get_if<SessionText>(&story.headline);
                const auto *body = story.details ? std::get_if<SessionText>(&*story.details) : nullptr;
                return story.date == due + 1 && story.type == 0 && title && body && title->key == headline &&
                       body->key == details && body->arguments == arguments;
            }) == count, "A paired Act 3 dispatch lost its bulletin or chose the wrong text");
            publications += count;
        }
        require(publications == 2, "The paired Act 3 replay did not publish both reports");
    };
    const auto reopen = [&] {
        const auto before = *game.state();
        game.save(storage, content);
        auto saved = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
        require(saved.state()->sameWorld(before), "Paired Act 3 reports or their deadlines changed on reopen");
        game.publish(saved, content);
    };

    const auto initial = events(findings);
    require(initial.size() == 2 && initial.front().date == initial.back().date &&
                initial.front().sequence < initial.back().sequence,
            "The staged findings deadlines did not survive reopening in insertion order");
    dispatch(findings, investigation, "hacker-elite:plot.arunmor-findings.headline",
             "hacker-elite:plot.arunmor-findings.aligned-details", {});
    reopen();
    dispatch(investigation, tracer, "hacker-elite:plot.arc-investigation.headline",
             "hacker-elite:plot.arc-investigation.named-details", {{"person", lead}});
    reopen();
    require(events(tracer).size() == 2, "Reopening lost an Act 4 successor from the federal reports");
}

void verifyVersionReport(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                         const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {3, 2});
    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto exact = game.prepareWorldUpdate();
    game.commitSecurity(exact);
    require(!world.hasCampaignVersionReport() && campaignEvent(world, {3, 2}) == deadline,
            "The report opened on its equal-date tick");

    world.date = deadline.date + 1;
    world.worldNextUpdate = deadline.date;
    const auto before = world;
    const auto checkNews = [&](const SessionState &candidate) {
        const auto &news = *candidate.news;
        const auto bulletin = [&](const SessionNews &story, std::string_view key) {
            const auto *headline = std::get_if<SessionText>(&story.headline);
            return story.type == 0 && story.date == candidate.date && headline && headline->key == key;
        };
        const auto published = std::ranges::find_if(news, [&](const auto &story) {
            return bulletin(story, "hacker-elite:plot.version-report.service-headline");
        });
        require(candidate.plotPhase == PlotScene{3, 2} && published != news.end() && std::next(published) != news.end() &&
                    bulletin(*std::next(published), "hacker-elite:plot.version-report.research-headline") &&
                    candidate.campaignProgramVersion("faith") == before.campaignProgramVersion("faith") &&
                    candidate.campaignProgramVersion("revelation") == before.campaignProgramVersion("revelation"),
                "The version report did not publish both stories in order with the existing versions");
    };
    auto direct = [&](SessionState candidate, bool missingService) {
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        const auto sequence = schedule.nextSequence;
        if (missingService) {
            auto &computers = candidate.companyWorld->computers;
            const auto site = std::ranges::find(computers, "Uplink Internal Services System", &SessionComputer::name);
            require(site != computers.end(), "The canonical Uplink service is missing from the startup fixture");
            site->name = "Unavailable Uplink site";
        }
        (void)runPlotScene(content, candidate, schedule, {3, 2}, {});
        checkNews(candidate);
        require(candidate.news->size() == before.news->size() + 2, "The version scene changed unrelated news");
        if (missingService) {
            require(!candidate.hasCampaignVersionReport() && candidate.randomSeed == before.randomSeed &&
                        schedule.nextSequence == sequence && schedule.pendingPlots.empty() &&
                        candidate.messages.size() == before.messages.size() + 1 &&
                        candidate.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable",
                    "An absent Uplink service did not preserve the stories and stop before unlocking or drawing");
        } else {
            SessionRandom random(before.randomSeed);
            const auto successor = before.date + 2 * 86400 + 3600 * scaledCampaignDraw(random, 12);
            const auto next = std::ranges::find(schedule.events, std::optional{PlotScene{3, 3}}, &WorldEvent::plotScene);
            require(candidate.hasCampaignVersionReport() && candidate.randomSeed == random.state() &&
                        schedule.pendingPlots.empty() && next != schedule.events.end() &&
                        next->date == successor && next->sequence == sequence,
                    "The report did not unlock with its one-draw successor");
        }
    };
    direct(before, true);
    direct(before, false);

    auto staged = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The report or its stories published before commit");
    game.commitSecurity(staged);
    checkNews(world);
    require(world.campaignVersionReportEntries() == 1 && world.worldSchedule->pendingPlots.empty() &&
                campaignEvent(world, {3, 3}).date > world.date,
            "Scheduled publication lost the version report or its successor");
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "The published report changed after save and reload");

    GameSession repeatGame;
    auto repeatOpening = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    repeatGame.publish(repeatOpening, content);
    auto &repeated = *repeatGame.state();
    const auto firstSuccessor = campaignEvent(world, {3, 3});
    repeated.worldSchedule->insertPlotScene(repeated.date - 1, {3, 2});
    repeated.worldNextUpdate = repeated.date - 1;
    const auto secondSequence = repeated.worldSchedule->nextSequence;
    const auto earliestSuccessor = repeated.date + 2 * 86400;
    auto repeat = repeatGame.prepareWorldUpdate();
    require(repeated.campaignVersionReportEntries() == 1, "The repeat published before commit");
    repeatGame.commitSecurity(repeat);
    const auto &events = repeated.worldSchedule->events;
    const auto secondSuccessor = std::ranges::find(events, secondSequence, &WorldEvent::sequence);
    require(repeated.campaignVersionReportEntries() == 2 &&
                repeated.campaignVersionReport == world.campaignVersionReport,
            "Repeating the scene did not add an entry to the shared report");
    require(repeated.news->size() == world.news->size() + 2,
            "Repeating the report did not publish another pair of stories");
    require(std::ranges::find(events, firstSuccessor) != events.end(),
            "Repeating the report lost its earlier successor");
    require(secondSuccessor != events.end() && secondSuccessor->plotScene() == PlotScene{3, 3} &&
                secondSuccessor->date >= earliestSuccessor &&
                secondSuccessor->date <= earliestSuccessor + 11 * 3600 &&
                (secondSuccessor->date - earliestSuccessor) % 3600 == 0,
            "Repeating the report did not queue a second findings deadline within the native range");
    require(decodeSessionRecord(encodeSessionRecord(repeated, content), repeated.profile, content).sameWorld(repeated),
            "Repeating the report did not preserve both entries and deadlines on reopen");

    auto missing = repeated;
    auto &computers = missing.companyWorld->computers;
    const auto unavailable = std::ranges::find(computers, "Uplink Internal Services System", &SessionComputer::name);
    require(unavailable != computers.end(), "The repeated report fixture has no canonical Uplink service");
    unavailable->name = "Unavailable Uplink site";
    ++missing.date;
    missing.worldNextUpdate = missing.date - 1;
    missing.worldSchedule->insertPlotScene(missing.date - 1, {3, 2});
    const auto branch = saveCampaignBranch(content, missing, "missing-version-report-service");
    auto pending = prepareSession(branch, content, missing.profile, {}, {}, nullptr, reader);
    GameSession missingGame;
    missingGame.publish(pending, content);
    const auto &failed = *missingGame.state();
    require(std::ranges::none_of(failed.companyWorld->computers, [](const auto &computer) {
                return computer.name == "Uplink Internal Services System";
            }), "The reopened fixture restored the missing service name");
    const auto beforeFailure = failed;
    auto remaining = *beforeFailure.worldSchedule;
    const auto due = remaining.detachDue(beforeFailure.date);
    require(due.size() == 1 && due.front().plotScene() == PlotScene{3, 2}, "Expected only the failed repeat to be due");
    auto compatibility = missingGame.prepareWorldUpdate();
    require(failed.sameWorld(beforeFailure), "The missing-service outcome published before commit");
    missingGame.commitSecurity(compatibility);
    checkNews(failed);
    require(failed.campaignVersionReportEntries() == beforeFailure.campaignVersionReportEntries() &&
                failed.campaignVersionReport == beforeFailure.campaignVersionReport,
            "A missing service changed the earlier report");
    require(failed.worldSchedule == remaining, "A missing service changed the pending deadlines");
    require(failed.news->size() == beforeFailure.news->size() + 2, "The missing-service tick lost a story");
    require(failed.messages.size() == beforeFailure.messages.size() + 1 &&
                failed.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable",
            "The missing-service tick did not send one compatibility notice");
    missingGame.save(branch, content);
    const auto afterFailure = prepareSession(branch, content, missing.profile, {}, {}, nullptr, reader);
    require(afterFailure.state()->sameWorld(failed), "The missing-service outcome changed on reopen");

    verifyFindingsOrdinaryNotifications(content, reader, *reopened.state(),
                                        campaignEvent(*reopened.state(), {3, 3}).date);
    verifyPairedAct3Reports(content, reader, *reopened.state());
    game.publish(reopened, content);
    verifyArunmorFindings(game, content, storage, reader);
}

SessionMission stageAct3ExpiringAssignment(SessionState &world) {
    SessionMission expiring;
    expiring.id = static_cast<std::uint32_t>(world.missionBoard->nextMissionId++);
    expiring.specialMission = 5;
    expiring.contact = "internal@ARC.net";
    expiring.employer = {std::string(plotSceneTarget), "hacker-elite:plot.inquiry.arc-sender", {}};
    expiring.description = {std::string(plotSceneTarget), "hacker-elite:plot.directory.assignment", {}};
    expiring.details = {std::string(plotSceneTarget), "hacker-elite:plot.directory.briefing",
        {{"address", "127.0.0.1"}, {"contact", expiring.contact}}};
    world.missions.push_back(expiring);
    return expiring;
}

void verifyAct3IncidentOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                             const SessionState &checkpoint, std::uint32_t deadline) {
    const std::array factions{std::pair{-1, "act3-incident-arc"}, std::pair{0, "act3-incident-unaligned"},
                              std::pair{1, "act3-incident-arunmor"}};
    for (const auto &[faction, scope] : factions) {
        auto branch = checkpoint;
        branch.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        const auto objective = stageAct3ExpiringAssignment(branch);
        const bool aligned = faction == 1;
        const BulletinText bulletin{
            aligned ? "hacker-elite:plot.arunmor-incident.response-headline" :
                      "hacker-elite:plot.arunmor-incident.headline",
            aligned ? "hacker-elite:plot.arunmor-incident.response-details" :
                      "hacker-elite:plot.arunmor-incident.details", {}};
        const auto checkEffects = [&](const SessionState &published, const SessionState &ordinary, bool) {
            auto assignments = ordinary.missions;
            require(std::erase(assignments, objective) == 1 && published.missions == assignments &&
                        published.progress == ordinary.progress && published.account == ordinary.account &&
                        published.links == ordinary.links && published.codes == ordinary.codes &&
                        published.mail->uplinkScore == ordinary.mail->uplinkScore &&
                        published.mail->neuromancerScore == ordinary.mail->neuromancerScore,
                    "The tied incident lost an unrelated assignment, progress, grants or rewards");
            const auto warning = [](const SessionMessage &message) {
                return message.subject.key == "hacker-elite:plot.arunmor-incident.warning-subject";
            };
            require(std::ranges::count_if(published.messages, warning) == (aligned ? 1 : 0) &&
                        std::ranges::none_of(ordinary.messages, warning),
                    "The incident sent the wrong faction-specific warning");
            auto messages = published.messages;
            if (aligned) {
                const auto notice = std::ranges::find_if(messages, warning);
                require(notice->date == deadline + 1 && notice->sender == "internal@ARC.net" && notice->to == "PLAYER" &&
                            notice->from.key == "hacker-elite:plot.inquiry.arc-sender" &&
                            notice->body.key == "hacker-elite:plot.arunmor-incident.warning-body" &&
                            notice->from.arguments.empty() && notice->subject.arguments.empty() &&
                            notice->body.arguments.empty() && notice->links.empty() && notice->codes.empty() && !notice->attachment,
                        "The tied incident lost ARC's dated warning or attached unexpected grants");
                // The warning shifts the IDs of ordinary messages delivered after it.
                const auto next = messages.erase(notice);
                for (auto message = next; message != messages.end(); ++message)
                    --message->id;
            }
            require(messages == ordinary.messages &&
                        published.mail->nextMessageId == ordinary.mail->nextMessageId + (aligned ? 1u : 0u),
                    "The tied incident added, removed or changed unrelated messages");
        };
        verifyBulletinOrdinaryNotifications(content, reader, std::move(branch), deadline,
            {{3, 1}, PlotScene{3, 2}, scope, {bulletin}, 1, 12}, checkEffects);
    }
}

void verifyAct3Opening(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                       const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {3, 1});
    const auto originalAssignments = world.missions;
    const auto expiring = stageAct3ExpiringAssignment(world);
    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto exact = game.prepareWorldUpdate();
    game.commitSecurity(exact);
    require(world.plotPhase == PlotScene{2, 2} && campaignEvent(world, {3, 1}) == deadline && world.missions.back() == expiring,
            "Act 3 expired the assignment on its equal-date tick");

    world.date = deadline.date + 1;
    world.worldNextUpdate = deadline.date;
    const auto checkEffects = [&](const SessionState &candidate, bool arunmor) {
        require(candidate.plotPhase == PlotScene{3, 1} && candidate.missions == originalAssignments &&
                    candidate.news->size() == world.news->size() + 1 && candidate.progress == world.progress &&
                    candidate.account == world.account && candidate.links == world.links && candidate.codes == world.codes &&
                    candidate.messages.size() == world.messages.size() + (arunmor ? 1 : 0),
                "Act 3 changed rewards or failed to publish expiry, bulletin and conditional mail");
        const auto &story = candidate.news->front();
        const std::string_view expected = arunmor ? "hacker-elite:plot.arunmor-incident.response-headline" :
            "hacker-elite:plot.arunmor-incident.headline";
        require(story.type == 0 && story.date == candidate.date && std::get<SessionText>(story.headline).key == expected,
                "Act 3 published the wrong faction bulletin");
        if (arunmor) {
            const auto &message = candidate.messages.back();
            require(message.sender == "internal@ARC.net" &&
                        message.subject.key == "hacker-elite:plot.arunmor-incident.warning-subject",
                    "The Arunmor-aligned Player did not receive ARC's warning");
        }
    };
    const auto sequence = world.worldSchedule->nextSequence;
    SessionRandom random(world.randomSeed);
    const auto successor = world.date + 86400 + 3600 * scaledCampaignDraw(random, 12);
    for (const auto faction : {0, -1, 1}) {
        auto candidate = world;
        candidate.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        const auto effects = runPlotScene(content, candidate, schedule, {3, 1}, {});
        checkEffects(candidate, faction == 1);
        const auto next = std::ranges::find(schedule.events, std::optional{PlotScene{3, 2}}, &WorldEvent::plotScene);
        require(effects.expiredSpecialAssignments == std::vector{expiring.id} && candidate.randomSeed == random.state() &&
                    schedule.pendingPlots.empty() && next != schedule.events.end() &&
                    next->date == successor && next->sequence == sequence,
                "Act 3 did not expire only objective 5 and save its one-draw successor");
    }
    const auto before = world;
    auto staged = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The Act 3 expiry or news published before commit");
    game.commitSecurity(staged);
    const auto next = campaignEvent(world, {3, 2});
    require(world.plotPhase == PlotScene{3, 1} && world.missions == originalAssignments,
            "The reopened first scene of Act 3 did not expire objective 5");
    require(std::ranges::any_of(*world.news, [&](const auto &story) {
                const auto *headline = std::get_if<SessionText>(&story.headline);
                return story.type == 0 && story.date == world.date && headline &&
                    headline->key == "hacker-elite:plot.arunmor-incident.headline";
            }) && std::ranges::none_of(world.messages, [](const auto &message) {
                    return message.subject.key == "hacker-elite:plot.arunmor-incident.warning-subject";
                }), "The reopened first scene of Act 3 did not publish the unaligned bulletin");
    require(world.worldSchedule->pendingPlots.empty() && next.date > world.date,
            "The reopened first scene of Act 3 did not leave exactly one runnable successor");
    game.save(storage, content);
    const auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "Act 3 assignment expiry, news or schedule changed on reopen");
    verifyVersionReport(game, content, storage, reader);
}

void verifyUnalignedCampaign(const ContentSet &content, const Resources::Reader &reader, const SessionState &launched);

void verifyAct2LaunchOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                           const SessionState &checkpoint) {
    const auto deadline = campaignEvent(checkpoint, {2, 2}).date;
    constexpr std::string_view targetName = "Arunmor Internal Services Machine";
    const auto &computers = checkpoint.companyWorld->computers;
    const auto site = std::ranges::find(computers, targetName, &SessionComputer::name);
    require(site != computers.end() && site->running && site->revelationVersion == 0.0f &&
                (!checkpoint.plotInfections || checkpoint.plotInfections->empty()) && checkpoint.plotInfectionAttempts == 0 &&
                checkpoint.campaignProgramVersion("faith") == 0.0f &&
                checkpoint.campaignProgramVersion("revelation") == 1.0f &&
                checkpoint.campaignState.get(baseCampaignOwner, campaignFactionKey) == 0,
            "The first launch needs a clean Arunmor target and an unaligned campaign");
    const auto target = site->address;
    const auto checkEffects = [&](const SessionState &published, const SessionState &ordinary, bool) {
        const auto &successor = campaignEvent(published, {3, 1});
        const auto reset = std::ranges::find_if(published.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::SecurityReset));
        require(reset != published.worldSchedule->events.end(), "The launch lost the security sweep successor");
        const bool recovered = successor.sequence < reset->sequence;
        const auto *computer = published.findComputer(target);
        const auto *host = published.findHost(target);
        auto tracked = ordinary.plotInfections.value_or(std::vector<std::string>{});
        if (!recovered)
            tracked.push_back(target);
        require(computer && host && computer->running == recovered &&
                    computer->revelationVersion == (recovered ? 0.0f : 1.0f) &&
                    computer->revelationDate == published.date &&
                    computer->logs && computer->logs->entries().empty() && host->files &&
                    host->files->formatted() == !recovered &&
                    std::ranges::none_of(host->files->entries(), [](const auto &entry) { return entry.has_value(); }) &&
                    published.plotInfections == tracked,
                "The tied launch lost the infection or applied recovery in the wrong order");

        auto programs = ordinary.campaignPrograms;
        programs->at("faith") = 0.2f;
        require(published.campaignPrograms == programs && published.plotInfectionAttempts == 1 &&
                    published.campaignState == ordinary.campaignState && published.messages == ordinary.messages &&
                    published.account == ordinary.account && published.missions == ordinary.missions &&
                    published.links == ordinary.links && published.codes == ordinary.codes,
                "The tied launch lost the Faith update or changed unrelated player state");
    };
    verifyBulletinOrdinaryNotifications(content, reader, checkpoint, deadline,
        {{2, 2}, PlotScene{3, 1}, "act2-arunmor-launch",
         {{"hacker-elite:plot.launch.headline.company.first", "hacker-elite:plot.launch.details.partial",
           {{"company", "Arunmor"}, {"computer", std::string(targetName)}}, 6, target, MessageArguments{{"company", "Arunmor"}}}},
         0, 12}, checkEffects);
}

void verifyAct2Launch(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                      const Resources::Reader &reader) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {2, 2});
    const auto &computers = world.companyWorld->computers;
    const auto site = std::ranges::find(computers, "Arunmor Internal Services Machine", &SessionComputer::name);
    const auto relay = std::ranges::find(computers, "Arunmor Public Access Server", &SessionComputer::name);
    require(site != computers.end() && relay != computers.end() && site->revelationVersion == 0.0f,
            "The startup fixture lacks the clean Arunmor target or relay");
    const auto target = site->address;
    const auto route = std::vector<std::string>{"127.0.0.1", relay->address, target};
    // Keep recovery on a later tick so this fixture can observe the immediate launch.
    for (auto &event : world.worldSchedule->events)
        if (isStatelessPackEvent(event, "hacker-elite", "security-reset") && event.date <= deadline.date)
            event.date = deadline.date + 86400;
    std::ranges::sort(world.worldSchedule->events, {}, [](const auto &event) {
        return std::pair{event.date, event.sequence};
    });
    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto exact = game.prepareWorldUpdate();
    game.commitSecurity(exact);
    require(world.plotPhase == PlotScene{2, 1} && campaignEvent(world, {2, 2}) == deadline,
            "The Arunmor launch ran on the equal-date tick");

    world.date = deadline.date + 1;
    world.worldNextUpdate = deadline.date;
    const auto checkInfection = [&](const SessionState &candidate, std::string_view ordinal) {
        const auto *computer = candidate.findComputer(target);
        const auto *host = candidate.findHost(target);
        require(computer && host, "The launch lost the Arunmor host");
        require(!computer->running && computer->revelationVersion == 1.0f && computer->revelationDate == candidate.date,
                "The Arunmor host did not record the expected shutdown and infection date");
        require(computer->logs && computer->logs->entries().empty(), "The Arunmor launch retained log entries");
        require(host->files && host->files->formatted() &&
                    std::ranges::none_of(host->files->entries(), [](const auto &file) { return file.has_value(); }),
                "The Arunmor launch retained files or lost the format flag");
        require(candidate.plotInfections && std::ranges::count(*candidate.plotInfections, target) == 1,
                "The Arunmor launch did not track the target exactly once");
        const auto &story = candidate.news->front();
        const auto &headline = std::get<SessionText>(story.headline);
        const auto expected = ordinal == "later" ? MessageArguments{} : MessageArguments{{"company", "Arunmor"}};
        require(story.date == candidate.date && story.type == 6 && story.data1 == target && story.data2.empty() && story.details &&
                    headline.key == std::string("hacker-elite:plot.launch.headline.") + std::string(ordinal) &&
                    headline.arguments == expected &&
                    std::get<SessionText>(*story.details).key == "hacker-elite:plot.launch.details.partial" &&
                    std::get<SessionText>(*story.details).arguments ==
                        MessageArguments{{"company", "Arunmor"}, {"computer", "Arunmor Internal Services Machine"}},
                "The Arunmor report lost its exposure, target or attempt ordinal");
    };
    const auto run = [&](SessionState &candidate) {
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        (void)runPlotScene(content, candidate, schedule, {2, 2}, {});
        require(candidate.plotPhase == PlotScene{2, 2}, "The Arunmor scene did not advance phase");
        return schedule;
    };
    const auto sequence = world.worldSchedule->nextSequence;
    SessionRandom random(world.randomSeed);
    const auto successor = world.date + 3600 * scaledCampaignDraw(random, 12);
    const auto checkDeadline = [&](const SessionState &candidate, const WorldSchedule &queue) {
        const auto next = std::ranges::find(queue.events, std::optional{PlotScene{3, 1}}, &WorldEvent::plotScene);
        require(candidate.campaignProgramVersion("faith") == 0.2f && candidate.randomSeed == random.state() &&
                    queue.pendingPlots.empty() && next != queue.events.end() && next->date == successor && next->sequence == sequence,
                "The launch did not initialize Faith and use one Act 3 deadline draw");
    };
    auto second = world;
    second.plotInfectionAttempts = 1;
    checkDeadline(second, run(second));
    checkInfection(second, "company.second");
    require(second.plotInfectionAttempts == 2 && second.news->size() == world.news->size() + 1,
            "The report did not use the incremented attempt count");

    auto historic = world;
    historic.campaignState = {};
    historic.plotInfectionAttempts.reset();
    checkDeadline(historic, run(historic));
    checkInfection(historic, "later");
    require(!historic.campaignState.get(baseCampaignOwner, campaignFactionKey) && !historic.plotInfectionAttempts,
            "The launch inferred history missing from an older save");

    auto infected = world;
    auto existing = std::ranges::find(infected.companyWorld->computers, target, &SessionComputer::address);
    existing->revelationVersion = 1.5f;
    existing->revelationDate = world.date - 10;
    infected.plotInfections = std::vector{target};
    const auto before = *existing;
    checkDeadline(infected, run(infected));
    require(infected.plotInfectionAttempts == *world.plotInfectionAttempts + 1 && infected.news == world.news &&
                *infected.findComputer(target) == before && infected.findHost(target)->files == world.findHost(target)->files &&
                infected.plotInfections == std::vector{target}, "A positive target was reported or changed by the launch");

    for (const auto faction : {-1, 1, 2}) {
        auto signedUp = world;
        signedUp.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        const auto queue = run(signedUp);
        require(signedUp.randomSeed == world.randomSeed && signedUp.plotInfectionAttempts == world.plotInfectionAttempts &&
                    signedUp.campaignProgramVersion("faith") == world.campaignProgramVersion("faith") && signedUp.news == world.news &&
                    signedUp.plotInfections == world.plotInfections && *signedUp.findComputer(target) == *world.findComputer(target) &&
                    queue.pendingPlots.empty() && queue.nextSequence == sequence,
                "A nonzero faction ran the unsigned-player effects");
    }
    auto missing = world;
    std::ranges::find(missing.companyWorld->computers, target, &SessionComputer::address)->name = "Missing Arunmor target";
    auto missingQueue = run(missing);
    require(missing.randomSeed == world.randomSeed && missing.plotInfectionAttempts == *world.plotInfectionAttempts + 1 &&
                missing.campaignProgramVersion("faith") == world.campaignProgramVersion("faith") && missing.news == world.news &&
                missing.messages.size() == world.messages.size() + 1 &&
                missing.messages.back().sender == "Problems@UplinkCorporation.net" &&
                missing.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable" &&
                missingQueue.pendingPlots.empty() && missingQueue.nextSequence == sequence,
            "A missing Arunmor target did not retain just the attempt and compatibility notice");
    missing.worldSchedule = std::move(missingQueue);
    const auto reopenedMissing = decodeSessionRecord(encodeSessionRecord(missing, content), missing.profile, content);
    require(reopenedMissing.sameWorld(missing), "The missing Arunmor launch attempt changed on reopen");

    auto connection = game.prepareConnection(route, true, content);
    require(connection.connected(), "The startup fixture could not dial Arunmor through its relay");
    game.commitConnection(connection);
    world.worldNextUpdate = deadline.date;
    const auto liveBefore = world;
    auto update = game.prepareWorldUpdate();
    require(world.sameWorld(liveBefore), "The Arunmor launch published before commit");
    game.commitSecurity(update);
    checkInfection(world, "company.first");
    require(world.connected && world.route == route && world.plotPhase == PlotScene{2, 2} && world.campaignProgramVersion("faith") == 0.2f &&
                world.plotInfectionAttempts == 1 && world.news->size() == liveBefore.news->size() + 1 &&
                world.worldSchedule->pendingPlots.empty() && campaignEvent(world, {3, 1}).date >= world.date,
            "The live launch did not preserve the connection and save Act 3 scene 1");
    auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(disconnect);
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "The Arunmor shutdown, report or Act 3 deadline changed on reopen");
    game.publish(reopened, content);
    verifyUnalignedCampaign(content, reader, *game.state());
    verifyAct3Opening(game, content, storage, reader);
}

void verifyArunmorAcceptance(GameSession &game, const ContentSet &content, const FileData &program) {
    auto &world = *game.state();
    const auto launch = campaignEvent(world, {2, 2});
    const std::string mailbox = "internal@Arunmor.net";
    const auto acknowledgement = [&](const SessionMessage &message) {
        return message.sender == mailbox && message.subject.key == "hacker-elite:plot.maiden-flight.arunmor-accepted";
    };
    const SessionDraft reply{mailbox, "Counteroffer reply", "Here is the program.", program};
    auto wrongType = program;
    wrongType.type = 1;
    auto wrongName = program;
    wrongName.title += " copy";
    for (const auto &attachment : {std::optional<FileData>{}, std::optional(wrongType), std::optional(wrongName)}) {
        auto rejected = world;
        auto draft = reply;
        draft.attachment = attachment;
        const auto result = runPlotReply(content, rejected, mailbox, draft, {});
        require(!result.handled && !result.retain && rejected.sameWorld(world),
                "Arunmor accepted a missing attachment, wrong type or wrong title");
    }

    auto direct = world;
    auto newer = reply;
    newer.attachment->version = 1.25f;
    SessionRandom random(world.randomSeed);
    const auto deadline = world.date + 3600 * scaledCampaignDraw(random, 12);
    const auto disposition = runPlotReply(content, direct, mailbox, newer, {});
    require(!disposition.handled && !disposition.retain && direct.campaignProgramVersion("faith") == 1.25f &&
                direct.randomSeed == random.state() && campaignEvent(direct, {3, 1}).date == deadline,
            "Arunmor lost ordinary reply handling, the attached version or its one-hour draw");

    auto queued = game.prepareMailSend(reply, "en");
    require(queued.outcome() == MailAdmission::Queued, "Arunmor counteroffer reply was not queued");
    game.commitMailSend(queued);
    const auto submission = world.mail->pending.back().id;
    ++world.date;
    world.worldNextUpdate = world.date - 1;
    const auto before = world;
    auto accepted = game.prepareWorldUpdate();
    require(world.sameWorld(before), "Arunmor's acceptance published before commit");
    game.commitSecurity(accepted);
    require(world.plotPhase == PlotScene{2, 4} && world.campaignState.get(baseCampaignOwner, campaignFactionKey) == 1 &&
                world.campaignProgramVersion("faith") == program.version && world.account.balance == before.account.balance + 15000 &&
                world.mail->uplinkScore == before.mail->uplinkScore + 10 &&
                world.mail->neuromancerScore == before.mail->neuromancerScore + 10 && world.missions == before.missions &&
                world.progress->completedObjectives.contains(0) && !world.progress->completedObjectives.contains(5) &&
                std::ranges::count_if(world.messages, acknowledgement) == 1 &&
                std::ranges::none_of(world.mail->pending, [&](const auto &item) { return item.id == submission; }) &&
                campaignEvent(world, {2, 2}) == launch,
            "Arunmor did not publish the payment, scores, acceptance and objective with the consumed submission");
    auto restored = decodeSessionRecord(encodeSessionRecord(world, content), world.profile, content);
    selectPlotSceneDispatch(content, *restored.worldSchedule);
    require(restored.sameWorld(world) && campaignEvent(restored, {3, 1}) == campaignEvent(world, {3, 1}),
            "Arunmor's acceptance or next deadline changed on reopen");
    const auto replay = runPlotReply(content, restored, mailbox, reply, {});
    require(!replay.handled && !replay.retain && restored.sameWorld(world), "Arunmor paid the same offer twice");
}

void verifyPairedUnalignedAftermath(const ContentSet &content, const Resources::Reader &reader, SessionState checkpoint,
                                   const std::vector<SessionMission> &ordinary, const std::vector<SessionMission> &secondAssignments) {
    checkpoint.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
    isolateComputerActivity(checkpoint);
    auto &schedule = *checkpoint.worldSchedule;
    std::erase_if(schedule.events, [](const WorldEvent &event) { return event.plotScene().has_value(); });
    schedule.pendingPlots.clear();
    // Advance directly to campaign deadlines while preserving ordinary scheduled work in the save.
    for (auto &event : schedule.events) {
        event.date += 20 * 86400;
        if (isLoanInterestEvent(event)) checkpoint.loanInterestNext = event.date;
    }
    const auto warning = checkpoint.date + 1;
    schedule.insertPlotScene(warning, {5, 1});
    schedule.insertPlotScene(warning + 30, {5, 1});

    const auto storage = saveCampaignBranch(content, checkpoint, "paired-unaligned-aftermath");
    auto opening = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
    require(opening.state()->worldSchedule->events == schedule.events,
            "The saved unaligned warnings changed before dispatch");
    GameSession game;
    game.publish(opening, content);
    const auto advance = [&](std::uint32_t date) {
        auto &state = *game.state();
        state.date = date;
        state.worldNextUpdate = date - 1;
        auto update = game.prepareLiveWorldUpdate();
        game.commitSecurity(update);
    };

    constexpr auto producer = "hacker-elite:world.plot-scene";
    struct Dispatch {
        PlotScene scene;
        std::string_view article;
        PlotScene successor;
        int days;
        int maxHours;
    };
    constexpr Dispatch dispatches[] = {
        {{5, 1}, "plot.revelation-launch.warning", {5, 2}, 0, 5},
        {{5, 2}, {}, {5, 4}, 0, 1},
        {{5, 4}, "plot.revelation-launch.outbreak", {6, 1}, 2, 11},
        {{6, 1}, "plot.revelation-investigation.statement", {6, 2}, 7, 11},
        {{6, 2}, "plot.revelation-investigation.verdict", {6, 3}, 4, 11},
        {{6, 3}, "plot.revelation-investigation.retrospective", {}, 0, 0},
    };
    unsigned seen[std::size(dispatches)]{};
    auto remaining = checkpoint.missions;
    for (std::size_t i = 0; i < 2 * std::size(dispatches); ++i) {
        auto pending = game.state()->worldSchedule->events;
        require(!pending.empty() && pending.front().plotScene(), "The unaligned campaign lost one chain");
        const auto deadline = pending.front();
        const auto stage = std::ranges::find(dispatches, *deadline.plotScene(), &Dispatch::scene);
        require(stage != std::ranges::end(dispatches), "The unaligned campaign queued an unexpected scene");
        const auto [scene, article, successor, days, maxHours] = *stage;
        const auto previousNews = game.state()->news->size();
        const auto sequence = game.state()->worldSchedule->nextSequence;
        advance(deadline.date);
        require(game.state()->worldSchedule->events == pending && game.state()->missions == remaining &&
                    game.state()->news->size() == previousNews && game.state()->worldSchedule->nextSequence == sequence,
                "Unaligned campaign work dispatched at its exact deadline");

        advance(deadline.date + 1);
        const auto dispatched = ++seen[stage - dispatches];
        const auto &state = *game.state();
        const auto &next = state.worldSchedule->events;
        pending.erase(pending.begin());
        auto retained = next | std::views::filter([&](const auto &event) { return event.sequence < sequence; });
        require(state.plotPhase == scene && std::ranges::equal(retained, pending),
                "Unaligned campaign dispatch lost or reran a queued event");
        if (scene == PlotScene{5, 2}) {
            remaining = ordinary;
            if (dispatched == 1) remaining.insert(remaining.end(), secondAssignments.begin(), secondAssignments.end());
        }
        require(state.missions == remaining && state.messages == checkpoint.messages && state.progress == checkpoint.progress &&
                    state.account == checkpoint.account && state.campaignPrograms == checkpoint.campaignPrograms &&
                    state.plotInfections == checkpoint.plotInfections,
                "Unaligned campaign work changed awards, mail, programs, infections or the wrong assignment");

        require(state.news->size() == previousNews + !article.empty(),
                "Unaligned campaign work lost a bulletin or added one at launch");
        if (!article.empty()) {
            const auto &story = state.news->front();
            const auto key = "hacker-elite:" + std::string(article);
            require(story.type == 0 && story.date == state.date &&
                        story.headline == SessionNewsText{SessionText{producer, key + "-headline", {}}} &&
                        story.details == SessionNewsText{SessionText{producer, key + "-details", {}}},
                    "Unaligned campaign work selected the wrong bulletin or timestamp");
        }
        require(state.worldSchedule->nextSequence == sequence + (successor.act != 0),
                "Unaligned campaign work scheduled the wrong number of successors");
        if (successor.act) {
            const auto event = std::ranges::find(next, sequence, &WorldEvent::sequence);
            const auto earliest = state.date + days * 86400;
            require(event != next.end() && event->plotScene() == successor && event->date >= earliest &&
                        event->date <= earliest + maxHours * 3600 && (event->date - earliest) % 3600 == 0,
                    "Unaligned campaign work queued the wrong successor or deadline");
        }
        game.save(storage, content);
        auto opened = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
        require(opened.state()->sameWorld(state), "Unaligned reports or deadlines changed on reopen");
        game.publish(opened, content);
    }
    require(std::ranges::all_of(seen, [](unsigned count) { return count == 2; }) &&
                std::ranges::none_of(game.state()->worldSchedule->events, [](const auto &event) { return event.plotScene().has_value(); }) &&
                game.state()->worldSchedule->pendingPlots.empty(), "The unaligned campaign did not finish both report chains");
}

void verifyTimedTransmissionWithBypass(const ContentSet &content, const Resources::Reader &reader,
                                       const SessionState &firstSave) {
    auto fixture = firstSave;
    isolateComputerActivity(fixture);
    auto &computers = fixture.companyWorld->computers;
    const auto source = std::ranges::find(computers, "ARC Internal Services Machine", &SessionComputer::name);
    const auto target = std::ranges::find(computers, "Arunmor Internal Services Machine", &SessionComputer::name);
    require(source != computers.end() && target != computers.end() && source->running && target->running &&
                target->revelationVersion == 0.0f &&
                std::ranges::all_of(target->security.systems, &SecuritySystemState::enabled),
            "The transmission fixture lacks a running source and fully protected target");
    const auto origin = source->address;
    const auto destination = target->address;
    // Both native target masks draw the same computer in this fixture.
    for (auto &host : fixture.hosts)
        host.targetable = host.address == destination;
    constexpr float version = 1.25f;
    source->revelationVersion = version;
    source->revelationDate = fixture.date - 181;
    fixture.plotInfections = std::vector{origin};
    fixture.plotInfectionAttempts = 0;
    const auto storage = saveCampaignBranch(content, std::move(fixture), "timed-transmission");
    auto opening = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    connectCampaignConsole(game, content, destination, "Arunmor Public Access Server");
    require(game.security()->progress.tracing && game.security()->progress.cursor == 0,
            "The timed transmission did not start under an active trace");
    auto &world = *game.state();
    world.worldNextUpdate = world.date - 1;
    const auto before = world;
    const auto bypass = game.tasks()->first("Firewall_Bypass");
    require(bool(bypass), "The transmission fixture lost its firewall bypass");
    game.toggleSecurityBypass(bypass);
    {
        auto resisted = game.prepareLiveWorldUpdate();
        require(resisted.state().findComputer(destination)->revelationVersion == 0.0f &&
                    resisted.state().plotInfectionAttempts == 2 && world.sameWorld(before),
                "A fully protected computer did not resist both timed transmissions");
    }
    game.toggleSecurityBypass(bypass);
    auto sweep = game.prepareLiveWorldUpdate();
    require(world.sameWorld(before), "The timed transmission changed the live world before commit");
    game.commitSecurity(sweep);
    const auto *infected = world.findComputer(destination);
    require(world.connected && !world.findComputer(origin)->running &&
                world.findHost(origin)->files->formatted() &&
                infected->running && infected->revelationVersion == version && infected->revelationDate == world.date &&
                world.plotInfections == std::optional{std::vector{destination}} && world.plotInfectionAttempts == 1,
            "The timed transmission did not infect the bypassed target before stopping the source");
    auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(disconnect);
    game.save(storage, content);
    const auto saved = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(world) &&
                std::ranges::all_of(saved.state()->findComputer(destination)->security.systems, [](const auto &system) {
                    return system.enabled && !system.bypassed;
                }),
            "Saved transmission changed the infection or captured a transient bypass");
}

void verifyTimedTransmissionRelease(const ContentSet &content, const Resources::Reader &reader,
                                    const SessionState &firstSave) {
    for (const std::size_t count : {18u, 19u}) {
        auto fixture = firstSave;
        isolateComputerActivity(fixture);
        auto &computers = fixture.companyWorld->computers;
        const auto target = std::ranges::find(computers, "Arunmor Internal Services Machine", &SessionComputer::name);
        require(target != computers.end() && target->running && target->revelationVersion == 0.0f &&
                    target->security.type == 2, "The timed release fixture needs a clean target for both masks");
        const auto destination = target->address;
        for (auto &host : fixture.hosts)
            host.targetable = host.address == destination;

        constexpr float version = 1.25f;
        std::vector<std::string> tracked;
        for (auto &computer : computers) {
            const auto *host = fixture.findHost(computer.address);
            if (computer.address == destination || !computer.running || computer.security.type != 2 ||
                computer.revelationVersion != 0.0f || !host || !host->files)
                continue;
            computer.revelationVersion = version;
            // Only the source reaches its three-minute boundary on this sweep.
            computer.revelationDate = tracked.empty() ? fixture.date - 180 : fixture.date;
            tracked.push_back(computer.address);
            if (tracked.size() == count) break;
        }
        require(tracked.size() == count, "The timed release fixture has too few tracked hosts");
        const auto origin = tracked.front();
        fixture.plotInfections = tracked;
        fixture.plotInfectionAttempts = 0;
        const auto storage = saveCampaignBranch(content, std::move(fixture), "timed-release-" + std::to_string(count));
        auto opening = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opening, content);
        auto &world = *game.state();
        auto equality = game.prepareLiveWorldUpdate();
        game.commitSecurity(equality);
        const auto queue = *world.worldSchedule;
        require(world.findComputer(origin)->running && world.findComputer(destination)->revelationVersion == 0.0f &&
                    world.plotInfections == tracked && world.plotInfectionAttempts == 0 &&
                    !world.campaignState.get(baseCampaignOwner, "revelation-released").value_or(0),
                "Timed transmission ran at exactly three minutes");

        ++world.date;
        world.worldNextUpdate = world.date - 1;
        auto sweep = game.prepareLiveWorldUpdate();
        game.commitSecurity(sweep);
        const bool released = count == 19;
        tracked.erase(tracked.begin());
        tracked.push_back(destination);
        const auto &schedule = *world.worldSchedule;
        require(world.plotInfections == tracked && world.plotInfectionAttempts == 1 &&
                    !world.findComputer(origin)->running && world.findHost(origin)->files->formatted() &&
                    world.findComputer(destination)->revelationVersion == version &&
                    world.findComputer(destination)->revelationDate == world.date,
                "Timed transmission failed to record one infection before removing the source");
        require(world.campaignState.get(baseCampaignOwner, "revelation-released").value_or(0) == released &&
                    schedule.events.size() == queue.events.size() + released &&
                    std::equal(queue.events.begin(), queue.events.end(), schedule.events.begin() + released) &&
                    schedule.nextSequence == queue.nextSequence + released,
                "Timed transmission changed the wrong release state or pending events");
        if (released)
            require(campaignEvent(world, {5, 7}).date == world.date + 10,
                    "The transient twentieth infection did not schedule release ten seconds later");

        game.save(storage, content);
        const auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(world), "The timed release or final infection list changed on reopen");
    }
}

void verifyTwoTimedShutdowns(const ContentSet &content, const Resources::Reader &reader,
                             const SessionState &firstSave) {
    auto fixture = firstSave;
    isolateComputerActivity(fixture);
    auto &computers = fixture.companyWorld->computers;
    const auto order = namePreorder(computers.size(), [&](auto i) -> std::string_view { return computers[i].name; });
    std::vector<std::string> eligible;
    for (const auto index : order) {
        const auto &computer = computers[index];
        const auto *host = fixture.findHost(computer.address);
        if (computer.security.type == 2 && computer.running && computer.revelationVersion == 0.0f &&
            computer.company != "Government" && computer.logs && host && host->files &&
            std::ranges::any_of(host->files->entries(), [](const auto &entry) { return entry.has_value(); }) &&
            std::ranges::count(computers, computer.name, &SessionComputer::name) == 1) {
            eligible.push_back(computer.address);
            if (eligible.size() == 3) break;
        }
    }
    require(eligible.size() == 3, "Two-shutdown fixture needs three ordered type-2 computers");
    const auto &first = eligible[0], &second = eligible[1], &destination = eligible[2];
    for (auto &host : fixture.hosts) host.targetable = std::ranges::find(eligible, host.address) != eligible.end();
    for (auto &computer : computers) {
        computer.running = std::ranges::find(eligible, computer.address) != eligible.end();
        if (computer.address != first && computer.address != second) continue;
        computer.revelationVersion = computer.address == first ? 1.25f : 1.5f;
        computer.revelationDate = fixture.date - 180;
        computer.logs->append({fixture.date, "127.0.0.1", "fixture", 1, 0, {}});
    }
    fixture.plotInfections = std::vector{first, second};
    fixture.plotInfectionAttempts = 0;
    fixture.randomSeed = 8;
    const auto storage = saveCampaignBranch(content, std::move(fixture), "two-timed-shutdowns");
    auto opening = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    auto &world = *game.state();
    const auto queue = world.worldSchedule;
    const auto originalFirst = *world.findComputer(first);
    const auto originalSecond = *world.findComputer(second);
    auto equality = game.prepareLiveWorldUpdate();
    game.commitSecurity(equality);
    require(*world.findComputer(first) == originalFirst && *world.findComputer(second) == originalSecond &&
                world.plotInfections == std::vector{first, second} && world.plotInfectionAttempts == 0 &&
                world.findComputer(destination)->revelationVersion == 0.0f && world.worldSchedule == queue,
            "Either timed shutdown ran at equality");

    ++world.date;
    world.worldNextUpdate = world.date - 1;
    // This seed misses the clean slot with pool size three and selects it with size two.
    world.randomSeed = 8;
    auto sweep = game.prepareLiveWorldUpdate();
    require(world.findComputer(first)->running && world.findComputer(second)->running,
            "Preparing timed shutdowns changed the live computer bank");
    game.commitSecurity(sweep);
    for (const auto &address : {first, second}) {
        const auto *computer = world.findComputer(address);
        require(!computer->running && computer->logs->entries().empty() &&
                    world.findHost(address)->files->formatted(),
                "An expired source kept its running flag or unformatted banks");
    }
    const auto *receiver = world.findComputer(destination);
    require(receiver->running && receiver->revelationVersion == 1.5f && receiver->revelationDate == world.date &&
                world.plotInfections == std::vector{destination} && world.plotInfectionAttempts == 1 &&
                world.randomSeed == 152077264u && world.worldSchedule == queue,
            "The second shutdown did not exclude the stopped source or changed the ambient draw order");
    game.save(storage, content);
    const auto reopened = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "The two timed shutdowns changed on reload");
}

void verifyArunmorSubmission(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                             const Resources::Reader &reader, FileId issuedProgram) {
    for (const auto scene : {PlotScene{2, 3}, PlotScene{3, 1}, PlotScene{3, 2}}) {
        auto &world = *game.state();
        const auto deadline = campaignEvent(world, scene);
        world.date = deadline.date + 1;
        world.worldNextUpdate = deadline.date;
        auto update = game.prepareWorldUpdate();
        game.commitSecurity(update);
        require(world.plotPhase == scene, "The ARC branch did not reach its scheduled scene before the submission");
    }
    const auto &world = *game.state();
    const auto *issued = world.gateway.files.find(issuedProgram);
    require(issued && issued->data.title == "Revelation" && issued->data.type == 2 &&
                issued->data.version == 1.0f && world.campaignProgramVersion("faith") == 0.1f &&
                world.campaignState.get(baseCampaignOwner, campaignFactionKey) == -1,
            "Act 3 lost ARC's original program or the eligible purchase terms");
    const SessionDraft draft{"internal@Arunmor.net", "Program submission", "For the Faith project.", issued->data};
    const auto successor = campaignEvent(world, {3, 3});

    for (const bool purchase : {true, false}) {
        auto queued = game.prepareMailSend(draft, "en");
        require(queued.outcome() == MailAdmission::Queued, "Arunmor's program submission was not queued");
        game.commitMailSend(queued);
        const auto submission = game.state()->mail->pending.back();
        require(submission.mailbox == draft.to && submission.draft.attachment == draft.attachment,
                "The queued submission lost its recipient or the issued attachment");
        game.save(storage, content);
        auto saved = prepareSession(storage, content, game.state()->profile, {}, {}, nullptr, reader);
        require(saved.state()->sameWorld(*game.state()), "Arunmor's queued submission changed on reopen");
        game.publish(saved, content);

        auto &active = *game.state();
        ++active.date;
        active.worldNextUpdate = active.date - 1;
        const auto before = active;
        auto delivery = game.prepareWorldUpdate();
        require(active.sameWorld(before), "Arunmor's reply was published before the mail commit");
        game.commitSecurity(delivery);
        const auto body = purchase ? "hacker-elite:plot.revelation-submission.purchased"
                                   : "hacker-elite:plot.revelation-submission.already-known";
        require(active.messages.size() > before.messages.size(), "Arunmor's submission reply was missing");
        const auto replies = std::span(active.messages).subspan(before.messages.size());
        require(std::ranges::count_if(replies, [&](const auto &message) {
                    return message.sender == "Arunmor" &&
                        message.subject.key == "hacker-elite:plot.revelation-submission.subject" &&
                        message.body.key == body;
                }) == 1 &&
                    std::ranges::none_of(active.mail->pending, [&](const auto &item) { return item.id == submission.id; }),
                "Arunmor did not publish the expected reply and consume the saved submission");
        require(active.account.balance == before.account.balance + (purchase ? 25000 : 0) &&
                    active.mail->uplinkScore == before.mail->uplinkScore + (purchase ? 10 : 0) &&
                    active.mail->neuromancerScore == before.mail->neuromancerScore + (purchase ? 10 : 0) &&
                    active.campaignProgramVersion("faith") == draft.attachment->version &&
                    active.campaignProgramVersion("revelation") == before.campaignProgramVersion("revelation") &&
                    active.gateway.files == before.gateway.files && active.campaignState == before.campaignState &&
                    active.progress == before.progress && active.missions == before.missions &&
                    active.plotPhase == PlotScene{3, 2} && active.worldSchedule == before.worldSchedule &&
                    campaignEvent(active, {3, 3}) == successor,
                "Arunmor changed the wrong payment, program, score or campaign deadline");
        game.save(storage, content);
        auto settled = prepareSession(storage, content, active.profile, {}, {}, nullptr, reader);
        require(settled.state()->sameWorld(active), "Arunmor's settled submission changed on reopen");
        game.publish(settled, content);
    }
}

void verifyCounterofferAfterArc(const ContentSet &content, const Resources::Reader &reader,
                               const SessionState &checkpoint, FileId issuedProgram) {
    const auto storage = saveCampaignBranch(content, checkpoint, "counteroffer-after-arc");
    auto saved = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(saved, content);
    const auto tick = [&](std::uint32_t date) {
        game.state()->date = date;
        game.state()->worldNextUpdate = date - 1;
        auto update = game.prepareWorldUpdate();
        game.commitSecurity(update);
    };
    const auto offer = campaignEvent(checkpoint, {2, 3});
    const auto arc = campaignEvent(checkpoint, {3, 1});
    tick(offer.date);
    require(game.state()->plotPhase == PlotScene{2, 4} && campaignEvent(*game.state(), {2, 3}) == offer,
            "A settled ARC objective triggered the counteroffer at equality");

    const auto *program = game.state()->gateway.files.find(issuedProgram);
    require(program, "The ARC executable was missing after reload");
    const SessionDraft reply{"internal@Arunmor.net", "Counteroffer reply", "Here is the program.", program->data};
    const auto submit = [&] {
        auto queued = game.prepareMailSend(reply, "en");
        require(queued.outcome() == MailAdmission::Queued, "The post-ARC counteroffer reply was not queued");
        game.commitMailSend(queued);
        return game.state()->mail->pending.back().id;
    };
    const auto early = submit();
    const auto later = submit();
    const auto pending = [&](auto id) {
        return std::ranges::any_of(game.state()->mail->pending, [id](const auto &item) { return item.id == id; });
    };
    tick(offer.date + 1);
    const auto &invited = *game.state();
    require(invited.plotPhase == PlotScene{2, 3} && invited.campaignState.get(baseCampaignOwner, campaignFactionKey) == -1 &&
                invited.account == checkpoint.account && invited.progress == checkpoint.progress &&
                invited.campaignProgramVersion("faith") == checkpoint.campaignProgramVersion("faith") &&
                !pending(early) && pending(later) && campaignEvent(invited, {3, 1}) == arc &&
                std::ranges::count(invited.messages, "hacker-elite:plot.maiden-flight.counteroffer-subject",
                    [](const SessionMessage &message) -> const std::string & { return message.subject.key; }) == 1,
            "The mail sweep did not consume only the first reply before the counteroffer opened");
    game.save(storage, content);
    auto withReply = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
    require(withReply.state()->sameWorld(invited), "The remaining counteroffer reply changed on reopen");
    game.publish(withReply, content);

    auto &world = *game.state();
    const auto before = world;
    tick(world.date + 1);
    const auto &events = world.worldSchedule->events;
    std::vector<WorldEvent> incidents;
    for (const auto &event : events)
        if (event.plotScene() == PlotScene{3, 1}) incidents.push_back(event);
    require(world.plotPhase == PlotScene{2, 4} && world.campaignState.get(baseCampaignOwner, campaignFactionKey) == 1 &&
                world.account.balance == before.account.balance + 15000 &&
                world.mail->uplinkScore == before.mail->uplinkScore + 10 &&
                world.mail->neuromancerScore == before.mail->neuromancerScore + 10 &&
                world.campaignProgramVersion("faith") == reply.attachment->version &&
                world.progress->completedObjectives.contains(0) && world.progress->completedObjectives.contains(5) &&
                world.missions == before.missions && !pending(later) && incidents.size() == 2 &&
                std::ranges::find(incidents, arc) != incidents.end(),
            "The faction switch lost the new reward, the earlier objective or the parallel Act 3 events");
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "The two Act 3 deadlines changed on reopen");
    game.publish(reopened, content);
    tick(incidents.back().date + 1);
    const auto &dispatched = game.state()->worldSchedule->events;
    require(game.state()->plotPhase == PlotScene{3, 1} &&
                std::ranges::count(dispatched, std::optional{PlotScene{3, 1}}, &WorldEvent::plotScene) == 0 &&
                std::ranges::count(dispatched, std::optional{PlotScene{3, 2}}, &WorldEvent::plotScene) == 2,
            "The scheduler coalesced the two Act 3 incident events or their successors");
}

enum class Act2LaunchTiming { Later, Due };

void verifyCompetingAct2Replies(const ContentSet &content, const Resources::Reader &reader,
                               SessionState checkpoint, const FileData &program, Act2LaunchTiming launchTiming) {
    const bool launchDue = launchTiming == Act2LaunchTiming::Due;
    const SessionDraft claim{"internal@ARC.net", "Operation update", "Please check the result.", {}};
    const SessionDraft submission{"internal@Arunmor.net", "Counteroffer reply", "Here is the program.", program};
    const auto assignment = std::ranges::find(checkpoint.missions, std::optional<std::uint32_t>{5}, &SessionMission::specialMission);
    require(assignment != checkpoint.missions.end(), "The competing replies need an active Maiden Flight assignment");

    checkpoint.plotPhase = PlotScene{2, 3};
    isolateComputerActivity(checkpoint);
    for (const bool arcFirst : {true, false}) {
        auto fixture = checkpoint;
        auto &events = fixture.worldSchedule->events;
        const auto launchSequence = campaignEvent(fixture, {2, 2}).sequence;
        if (launchDue) {
            std::ranges::find(events, launchSequence, &WorldEvent::sequence)->date = fixture.date;
            std::ranges::sort(events, {}, [](const auto &event) { return std::pair{event.date, event.sequence}; });
        }
        auto &actors = fixture.actorWorld->order;
        const auto first = std::ranges::find(actors, SessionActorReference{MailboxActor{arcFirst ? "ARC" : "Arunmor"}});
        require(first != actors.end(), "The competing replies need both campaign mailboxes");
        std::rotate(actors.begin(), first, std::next(first));

        std::string branch = arcFirst ? "arc-mailbox-first" : "arunmor-mailbox-first";
        if (launchDue) branch += "-with-launch";
        const auto storage = saveCampaignBranch(content, fixture, branch);
        auto saved = prepareSession(storage, content, fixture.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(saved, content);
        for (const auto *draft : {arcFirst ? &submission : &claim, arcFirst ? &claim : &submission}) {
            auto request = game.prepareMailSend(*draft, "en");
            require(request.outcome() == MailAdmission::Queued, "Could not queue the competing reply");
            game.commitMailSend(request);
        }
        const auto queued = *game.state();
        require(queued.mail->pending.size() == 2 && queued.mail->pending.front().mailbox == (arcFirst ? submission.to : claim.to),
                "The earlier submission must belong to the later mailbox");
        game.save(storage, content);
        auto reopened = prepareSession(storage, content, fixture.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(queued), "The saved campaign reply or mailbox order changed");
        game.publish(reopened, content);

        auto &world = *game.state();
        world.worldNextUpdate = world.date;
        auto equality = game.prepareWorldUpdate();
        game.commitSecurity(equality);
        require(world.mail->pending == queued.mail->pending && world.account == queued.account &&
                    world.plotPhase == queued.plotPhase, "A competing reply dispatched at the world deadline");

        ++world.date;
        const auto before = world;
        const auto activity = prepareComputerActivity(content, before, before.randomSeed);
        SessionRandom random(activity.randomSeed());
        const auto hours = arcFirst ? 2 + scaledCampaignDraw(random, 6) : scaledCampaignDraw(random, 12);
        auto tick = game.prepareWorldUpdate();
        require(world.sameWorld(before), "A competing reply published before commit");
        game.commitSecurity(tick);

        const auto score = static_cast<std::int32_t>(assignment->difficulty);
        const auto winner = arcFirst ? 5u : 0u;
        const auto loser = arcFirst ? 0u : 5u;
        constexpr auto arcNotice = "hacker-elite:plot.maiden-flight.arc-accepted";
        constexpr auto arunmorNotice = "hacker-elite:plot.maiden-flight.arunmor-accepted";
        require(world.messages.size() > before.messages.size(), "The winning reply did not publish a notice");
        const auto notices = std::span(world.messages).subspan(before.messages.size());
        const auto subjectKey = [](const SessionMessage &message) -> const std::string & { return message.subject.key; };
        const PlotScene expectedPhase{2, launchDue ? 2u : 4u};
        require(world.mail->pending.empty() && world.plotPhase == expectedPhase &&
                    world.campaignState.get(baseCampaignOwner, campaignFactionKey) == (arcFirst ? -1 : 1) &&
                    world.account.balance == before.account.balance + (arcFirst ? assignment->payment : 15000) &&
                    world.mail->uplinkScore == before.mail->uplinkScore + (arcFirst ? score : 10) &&
                    world.mail->neuromancerScore == before.mail->neuromancerScore + (arcFirst ? -score : 10) &&
                    world.progress->completedObjectives.contains(winner) &&
                    !world.progress->completedObjectives.contains(loser) &&
                    world.campaignProgramVersion("faith") == (arcFirst ? 0.1f : program.version) &&
                    std::ranges::count(notices, arcFirst ? arcNotice : arunmorNotice, subjectKey) == 1 &&
                    std::ranges::count(notices, arcFirst ? arunmorNotice : arcNotice, subjectKey) == 0,
                "The first campaign mailbox did not settle alone and consume the competing reply");
        require(std::ranges::none_of(world.missions, [&](const auto &mission) { return mission.id == assignment->id; }) == arcFirst,
                "The competing replies retired the wrong assignment");
        const auto deadline = campaignEvent(world, {3, 1}).date;
        require(std::ranges::count(world.worldSchedule->events, std::optional{PlotScene{3, 1}}, &WorldEvent::plotScene) == 1 &&
                    deadline == world.date + hours * 3600 && world.randomSeed == random.state(),
                "The competing replies queued the wrong Act 3 successor or drew more than once");
        require((std::ranges::find(world.worldSchedule->events, launchSequence, &WorldEvent::sequence) ==
                    world.worldSchedule->events.end()) == launchDue && world.plotInfectionAttempts == before.plotInfectionAttempts,
                "The launch ignored the chosen faction or was consumed before its deadline");

        game.save(storage, content);
        auto settled = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
        require(settled.state()->sameWorld(world), "The winning reply and its successor changed on reopen");
    }
}

void verifyArcSettlement(const ContentSet &content, const Resources::Reader &reader, const SessionState &world,
                         const FileData &program) {
    const SessionDraft reply{"internal@ARC.net", "Operation update", "Please check the result.", {}};
    const auto site = std::ranges::find(world.companyWorld->computers, "Arunmor Internal Services Machine", &SessionComputer::name);
    const auto assignment = std::ranges::find(world.missions, std::optional<std::uint32_t>{5}, &SessionMission::specialMission);
    require(site != world.companyWorld->computers.end() && assignment != world.missions.end(),
            "The ARC settlement fixture lacks its target or assignment");
    const auto arunmorLaunch = campaignEvent(world, {2, 2});
    const auto counteroffer = campaignEvent(world, {2, 3});
    const auto ack = [](const SessionMessage &message) {
        return message.sender == "internal@ARC.net" && message.subject.key == "hacker-elite:plot.maiden-flight.arc-accepted";
    };
    SessionMail mail(content);
    const auto deliver = [&](const SessionState &input) {
        auto sent = mail.prepareSend(input, reply, "en");
        require(sent.outcome == MailAdmission::Queued, "ARC settlement reply was not queued");
        const auto submission = sent.state.mail->pending.back().id;
        auto delivered = mail.prepare(sent.state).state;
        require(std::ranges::none_of(delivered.mail->pending, [&](const auto &item) { return item.id == submission; }),
                "ARC did not consume its campaign reply");
        return delivered;
    };
    const auto clean = deliver(world);
    require(clean.plotPhase == world.plotPhase && clean.account == world.account && clean.missions == world.missions &&
                clean.messages == world.messages && clean.worldSchedule == world.worldSchedule && clean.randomSeed == world.randomSeed,
            "ARC credited a claim against a clean target");

    auto missing = world;
    missing.plotPhase = PlotScene{2, 3};
    std::ranges::find(missing.companyWorld->computers, site->address, &SessionComputer::address)->name = "Unavailable Arunmor target";
    const auto unavailable = deliver(missing);
    require(unavailable.plotPhase == missing.plotPhase && unavailable.missions == missing.missions &&
                unavailable.account == missing.account && unavailable.worldSchedule == missing.worldSchedule &&
                unavailable.messages.size() == missing.messages.size() + 1 &&
                unavailable.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable",
            "ARC did not report a missing target before settlement");

    const auto storage = saveCampaignBranch(content, world, "maiden-flight-arc");
    auto opening = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(opening.state()->sameWorld(world), "Maiden Flight's issued program changed on reopen");
    GameSession game;
    game.publish(opening, content);
    auto &active = *game.state();
    const auto target = site->address;
    connectCampaignConsole(game, content, target, "Arunmor Public Access Server");
    auto copier = std::make_shared<CampaignCopier>(game, content, reader);
    game.attachFileCopier(copier->handle(), copier);
    const auto &gatewayFiles = active.gateway.files;
    const auto issued = std::ranges::find_if(gatewayFiles.entries(), [&](const auto &file) {
        return file && file->data == program;
    });
    require(issued != gatewayFiles.entries().end(), "The ARC attachment is missing from gateway memory");
    const auto issuedId = (*issued)->id;
    const auto slot = gatewayFiles.memoryIndex(static_cast<std::int32_t>(issued - gatewayFiles.entries().begin()));
    require(slot >= 0, "The ARC attachment has no gateway memory slot");
    copier->upload(target, slot);
    const auto &trace = game.security()->progress;
    require(trace.tracing && trace.cursor == 0, "Maiden Flight did not reach the launch with an active trace");

    constexpr ConsoleRequest launch{.action = ConsoleAction::Run, .directory = ConsoleDirectory::User,
                                    .program = "revelation"};
    auto run = game.prepareConsole(launch);
    require(run.outcome() == ConsoleOutcome::Disconnected &&
                active.connected && active.findComputer(target)->revelationVersion == 0.0f,
            "The Arunmor Console did not stage the ARC launch and disconnect");
    game.commitConsole(run);
    const auto *host = active.findComputer(target);
    require(!active.connected && !host->running && host->revelationVersion == program.version &&
                host->revelationDate == active.date && active.findHost(target)->files->formatted() &&
                std::ranges::count(*active.plotInfections, target) == 1,
            "The issued Revelation did not produce the saved Maiden Flight infection");
    game.save(storage, content);
    auto infectedSave = prepareSession(storage, content, active.profile, {}, {}, nullptr, reader);
    require(infectedSave.state()->sameWorld(active), "The Maiden Flight infection changed on reopen");
    game.publish(infectedSave, content);
    auto &paid = *game.state();
    ++paid.date;
    paid.worldNextUpdate = paid.date - 1;
    auto infected = paid;
    auto queued = game.prepareMailSend(reply, "en");
    require(queued.outcome() == MailAdmission::Queued, "The Maiden Flight claim was not queued");
    game.commitMailSend(queued);
    const auto claimId = paid.mail->pending.back().id;
    SessionRandom random(infected.randomSeed);
    const auto successor = infected.date + 3600 * (2 + scaledCampaignDraw(random, 6));
    const auto mailOnly = deliver(infected);
    require(mailOnly.randomSeed == random.state() && campaignEvent(mailOnly, {3, 1}).date == successor,
            "The Maiden Flight reply changed its one-draw deadline");
    const auto scoreDelta = static_cast<std::int32_t>(assignment->difficulty);
    auto payment = game.prepareWorldUpdate();
    require(paid.account == infected.account && paid.missions == infected.missions,
            "Maiden Flight settled before the mail commit");
    game.commitSecurity(payment);
    const auto next = campaignEvent(paid, {3, 1}).date;
    require(paid.plotPhase == PlotScene{2, 4} && paid.campaignState.get(baseCampaignOwner, campaignFactionKey) == -1 &&
                paid.campaignProgramVersion("revelation") == 1.0f && paid.campaignProgramVersion("faith") == 0.1f &&
                paid.account.balance == infected.account.balance + assignment->payment &&
                paid.mail->uplinkScore == infected.mail->uplinkScore + scoreDelta &&
                paid.mail->neuromancerScore == infected.mail->neuromancerScore - scoreDelta &&
                paid.progress->completedObjectives.contains(5) && paid.missions.size() + 1 == infected.missions.size() &&
                std::ranges::none_of(paid.missions, [&](const auto &mission) { return mission.id == assignment->id; }) &&
                std::ranges::none_of(paid.mail->pending, [&](const auto &item) { return item.id == claimId; }) &&
                std::ranges::count_if(paid.messages, ack) == 1 &&
                next >= paid.date + 2 * 3600 && next <= paid.date + 7 * 3600 &&
                campaignEvent(paid, {2, 2}) == arunmorLaunch &&
                campaignEvent(paid, {2, 3}) == counteroffer,
            "ARC did not settle the earned objective and save its one-draw successor alongside the pending scenes");
    game.save(storage, content);
    auto saved = prepareSession(storage, content, paid.profile, {}, {}, nullptr, reader);
    const auto &restored = *saved.state();
    require(restored.sameWorld(paid), "ARC settlement changed on reload");
    const auto replay = deliver(restored);
    require(replay.plotPhase == restored.plotPhase && replay.account == restored.account &&
                replay.messages == restored.messages && replay.worldSchedule == restored.worldSchedule,
            "ARC paid or scheduled Maiden Flight a second time in phase 2.4");
    verifyCounterofferAfterArc(content, reader, restored, issuedId);
    verifyCompetingAct2Replies(content, reader, infected, program, Act2LaunchTiming::Later);
    verifyCompetingAct2Replies(content, reader, infected, program, Act2LaunchTiming::Due);

    infected.plotPhase = PlotScene{2, 3};
    std::erase_if(infected.missions, [&](const auto &mission) { return mission.id == assignment->id; });
    const auto unassigned = deliver(infected);
    require(unassigned.plotPhase == PlotScene{2, 4} && unassigned.account == infected.account &&
                unassigned.progress == infected.progress && std::ranges::count_if(unassigned.messages, ack) == 1 &&
                campaignEvent(unassigned, {3, 1}).date == successor,
            "A positive target without an assignment failed to advance the story or received a reward");
    game.publish(saved, content);
    verifyArunmorSubmission(game, content, storage, reader, issuedId);
    verifyEarnedGrandTour(content, reader, *game.state());
}

void verifyRepeatedMaidenFlight(const ContentSet &content, SessionState world, const SessionDraft &reply) {
    const auto readAssignments = [&] {
        std::vector<std::uint32_t> ids;
        for (const auto &mission : world.missions)
            if (mission.specialMission == 5) ids.push_back(mission.id);
        return ids;
    };
    const auto firstAssignments = readAssignments();
    require(firstAssignments.size() == 1, "The first Maiden Flight assignment is missing");
    const auto firstLaunch = campaignEvent(world, {2, 2});
    const auto firstCounteroffer = campaignEvent(world, {2, 3});
    const auto secondClosure = firstCounteroffer.date + 3600;
    world.worldSchedule->insertPlotScene(secondClosure, {2, 1});
    const auto dispatch = [&](std::uint32_t deadline, PlotScene scene) {
        world.date = deadline + 1;
        auto schedule = std::move(*world.worldSchedule);
        world.worldSchedule.reset();
        const auto ready = schedule.detachDue(world.date);
        require(std::ranges::any_of(ready, [&](const auto &event) { return event.plotScene() == scene && event.date == deadline; }),
                "The repeated Maiden Flight fixture lost a due scene");
        (void)runPlotScene(content, world, schedule, scene, {});
        world.worldSchedule = std::move(schedule);
    };
    dispatch(firstCounteroffer.date, {2, 3});
    dispatch(secondClosure, {2, 1});

    SessionMail mail(content);
    const auto submit = [&] {
        auto queued = mail.prepareSend(world, reply, "en");
        require(queued.outcome == MailAdmission::Queued, "Cannot queue a repeated Maiden Flight reply");
        const auto queuedId = queued.state.mail->pending.back().id;
        world = mail.prepare(queued.state).state;
        require(std::ranges::none_of(world.mail->pending, [queuedId](const auto &item) { return item.id == queuedId; }),
                "A repeated Maiden Flight reply was left pending");
    };
    const auto reopen = [&] {
        auto restored = decodeSessionRecord(encodeSessionRecord(world, content), world.profile, content);
        require(restored.sameWorld(world), "Repeated Maiden Flight state changed on reopen");
        world = std::move(restored);
    };
    world.gateway.files = FileBank(world.gateway.memory);
    require(world.gateway.files.insert({"Existing file", 0, static_cast<std::int32_t>(world.gateway.memory)}, 0).has_value(),
            "Could not fill the gateway before the second ARC welcome");
    const auto before = world;
    submit();
    const auto both = readAssignments();
    const auto counteroffer = campaignEvent(world, {2, 3});
    require(world.plotPhase == PlotScene{2, 2} && both.size() == 2 &&
                both.front() == firstAssignments.front() && both.back() == before.missionBoard->nextMissionId &&
                world.account.balance == before.account.balance + 10000 &&
                world.messages.size() == before.messages.size() + 1 &&
                world.messages.back().subject.key == "hacker-elite:plot.maiden-flight.welcome-subject" &&
                world.messages.back().attachment == FileData{"Revelation", 2, 3, 0, 0, 1.0f, 10} &&
                counteroffer.date == world.date + 120 &&
                std::ranges::find(world.worldSchedule->events, firstLaunch) != world.worldSchedule->events.end(),
            "The second ARC contact did not append an independent assignment and counteroffer");
    require(world.gateway.files == before.gateway.files,
            "The second ARC welcome changed gateway storage despite having no space for the attachment");
    reopen();

    const auto arunmor = std::ranges::find(world.companyWorld->computers, "Arunmor Internal Services Machine", &SessionComputer::name);
    require(arunmor != world.companyWorld->computers.end() && arunmor->revelationVersion == 0.0f,
            "The repeated Maiden Flight fixture requires a clean target");
    arunmor->revelationVersion = 1.0f;
    arunmor->revelationDate = world.date;
    if (!world.plotInfections) world.plotInfections.emplace();
    world.plotInfections->push_back(arunmor->address);
    auto second = std::ranges::find(world.missions, both.back(), &SessionMission::id);
    require(second != world.missions.end(), "The second ARC assignment is missing");
    second->contact = "internal@arc.net";
    second->details.arguments.at("contact") = second->contact;
    reopen();

    const auto settle = [&](const std::vector<std::uint32_t> &remaining, int neuromancerDelta) {
        const auto prior = world;
        const auto sequence = world.worldSchedule->nextSequence;
        submit();
        const auto event = std::ranges::find(world.worldSchedule->events, sequence, &WorldEvent::sequence);
        require(readAssignments() == remaining && world.progress->completedObjectives.contains(5) &&
                    world.account.balance == prior.account.balance + 10000 &&
                    world.mail->uplinkScore == prior.mail->uplinkScore + 6 &&
                    world.mail->neuromancerScore == prior.mail->neuromancerScore + neuromancerDelta &&
                    world.plotPhase == PlotScene{2, 4} && event != world.worldSchedule->events.end() &&
                    event->plotScene() == PlotScene{3, 1} && event->date >= world.date + 2 * 3600 && event->date <= world.date + 7 * 3600,
                "The ARC claim did not pay and remove only the first matching assignment");
        return *event;
    };
    const auto firstIncident = settle({both.back()}, -6);
    reopen();
    dispatch(counteroffer.date, {2, 3});
    settle({}, 6);
    require(std::ranges::find(world.worldSchedule->events, firstIncident) != world.worldSchedule->events.end(),
            "The second payment replaced the first Act 3 deadline");
    reopen();
}

void sweepCampaign(GameSession &game, std::uint32_t date) {
    game.state()->date = date;
    game.state()->worldNextUpdate = date - 1;
    auto update = game.prepareWorldUpdate();
    game.commitSecurity(update);
}

void verifyUnalignedCampaign(const ContentSet &content, const Resources::Reader &reader, const SessionState &launched) {
    const auto storage = saveCampaignBranch(content, launched, "unaligned-campaign");
    auto opening = prepareSession(storage, content, launched.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    const auto reopen = [&] {
        const auto before = *game.state();
        game.save(storage, content);
        auto saved = prepareSession(storage, content, before.profile, {}, {}, nullptr, reader);
        require(saved.state()->sameWorld(before), "The unaligned campaign changed on reopen");
        game.publish(saved, content);
    };
    const auto dispatch = [&](WorldEvent due) {
        sweepCampaign(game, due.date);
        const auto &waiting = game.state()->worldSchedule->events;
        require(std::ranges::find(waiting, due) != waiting.end(), "An unaligned campaign event ran at equality");
        sweepCampaign(game, due.date + 1);
        const auto &next = game.state()->worldSchedule->events;
        require(std::ranges::find(next, due) == next.end() &&
                    game.state()->campaignState.get(baseCampaignOwner, campaignFactionKey).value_or(0) == 0,
                "The unaligned campaign lost its scheduled event or changed faction");
    };
    struct Offer {
        std::uint32_t objective;
        PlotScene issue;
        PlotScene expiry;
        std::optional<std::uint32_t> id;
    };
    std::array<Offer, 3> offers{{{1, {4, 1}, {4, 13}, {}}, {2, {4, 2}, {4, 14}, {}}, {3, {4, 3}, {4, 15}, {}}}};
    unsigned expiries = 0;
    for (int step = 0; step < 32 && game.state()->plotPhase != PlotScene{5, 1}; ++step) {
        const auto &events = game.state()->worldSchedule->events;
        const auto next = std::ranges::find_if(events, [](const auto &event) { return event.plotScene().has_value(); });
        require(next != events.end(), "The unaligned campaign lost its next saved deadline");
        const auto due = *next;
        dispatch(due);
        const auto &state = *game.state();
        for (auto &offer : offers) {
            if (due.plotScene() == offer.issue) {
                const auto &board = state.missionBoard->offers;
                const auto issued = std::ranges::find_if(board, [&](const auto &row) {
                    return row.mission.specialMission == offer.objective;
                });
                require(!offer.id && issued != board.end() &&
                            std::ranges::find(state.missions, std::optional{offer.objective}, &SessionMission::specialMission) ==
                                state.missions.end(),
                        "An unaligned assignment was not issued to the board");
                offer.id = issued->mission.id;
            } else if (due.plotScene() == offer.expiry) {
                require(offer.id && std::ranges::none_of(state.missionBoard->offers, [&](const auto &row) {
                            return row.mission.id == *offer.id;
                        }), "An ignored unaligned board offer did not expire");
                ++expiries;
            }
        }
    }

    const auto &warning = *game.state();
    require(warning.plotPhase == PlotScene{5, 1} && expiries == offers.size() && warning.missions == launched.missions &&
                warning.account == launched.account && warning.progress == launched.progress &&
                warning.plotInfectionAttempts == 1 && warning.campaignProgramVersion("revelation") == 3.0f &&
                warning.campaignProgramVersion("faith") == 2.2f,
            "Declining all faction offers did not lead to the unaligned warning and program versions");
    const auto beforeLaunch = warning;
    reopen();

    const auto launch = campaignEvent(*game.state(), {5, 2});
    dispatch(launch);
    const auto &aftermath = *game.state();
    const auto damage = campaignEvent(aftermath, {5, 4});
    const auto delay = damage.date - aftermath.date;
    require(aftermath.plotPhase == PlotScene{5, 2} && (delay == 0 || delay == 3600) &&
                aftermath.messages == beforeLaunch.messages && aftermath.gateway.files == beforeLaunch.gateway.files &&
                aftermath.missions == beforeLaunch.missions && aftermath.plotInfections == beforeLaunch.plotInfections &&
                std::ranges::count_if(aftermath.worldSchedule->events, [](const auto &event) { return event.plotScene().has_value(); }) == 1,
            "The unaligned launch delivered an assignment, changed history or lost the damage report");
    reopen();
    verifyOutbreakReportOrdinaryNotifications(content, reader, *game.state());

    constexpr std::array reports{
        std::pair{PlotScene{5, 4}, "hacker-elite:plot.revelation-launch.outbreak-headline"},
        std::pair{PlotScene{6, 1}, "hacker-elite:plot.revelation-investigation.statement-headline"},
        std::pair{PlotScene{6, 2}, "hacker-elite:plot.revelation-investigation.verdict-headline"},
        std::pair{PlotScene{6, 3}, "hacker-elite:plot.revelation-investigation.retrospective-headline"},
    };
    for (const auto &[scene, headline] : reports) {
        if (scene.act == 6) verifyActSixReportOrdinaryNotifications(content, reader, *game.state(), scene);
        dispatch(campaignEvent(*game.state(), scene));
        const auto &state = *game.state();
        const auto &bulletin = state.news->front();
        const auto *title = std::get_if<SessionText>(&bulletin.headline);
        require(state.plotPhase == scene && bulletin.type == 0 && bulletin.date == state.date && title && title->key == headline,
                "The unaligned campaign did not publish its scheduled report");
        reopen();
    }
    const auto &finished = *game.state();
    require(!finished.obituary && !finished.plotVictory && finished.missions == launched.missions &&
                finished.progress == launched.progress && finished.account == launched.account &&
                finished.plotInfectionAttempts == 1 && finished.plotInfections == beforeLaunch.plotInfections &&
                finished.campaignPrograms == beforeLaunch.campaignPrograms && finished.worldSchedule->pendingPlots.empty() &&
                std::ranges::none_of(finished.worldSchedule->events, [](const auto &event) { return event.plotScene().has_value(); }),
            "The final unaligned report lost the saved world or left another campaign deadline");
}

void dispatchEarnedArunmorScene(GameSession &game, PlotScene scene) {
    const auto due = campaignEvent(*game.state(), scene);
    sweepCampaign(game, due.date);
    require(campaignEvent(*game.state(), scene) == due, "An earned Arunmor scene ran on the equal-date tick");
    sweepCampaign(game, due.date + 1);
    require(game.state()->plotPhase == scene &&
                std::ranges::find(game.state()->worldSchedule->events, due) == game.state()->worldSchedule->events.end() &&
                game.state()->campaignState.get(baseCampaignOwner, campaignFactionKey) == 1,
            "The earned Arunmor route lost a scene or changed faction");
}

void connectGeneratedCampaignConsole(GameSession &game, const ContentSet &content, const std::string &address) {
    const auto &world = *game.state();
    const auto *computer = world.findComputer(address);
    require(computer && computer->running, "The campaign target is unavailable");
    const auto &companies = world.companyWorld->companies;
    const auto owner = std::ranges::find(companies, computer->company, &SessionCompany::name);
    require(owner != companies.end() && !owner->publicHost.empty(), "The campaign target lacks a public relay");
    const auto administrator = owner->administrator;
    const bool mainframe = computer->security.type == 4;
    std::vector<std::string> path{"127.0.0.1", owner->publicHost, address};
    auto route = mainframe ? game.prepareMainframeConnection(std::move(path), content)
                           : game.prepareConnection(std::move(path), true, content);
    require(route.connected(), "The campaign route could not reach its target");
    game.commitConnection(route);
    const auto &connected = *game.state()->findComputer(address);
    if (!mainframe) {
        authenticateCampaignAdmin(game, connected);
        return;
    }

    const auto accounts = connected.accounts();
    const auto admin = std::ranges::find(accounts, "admin", &SessionComputerAccount::name);
    require(admin != accounts.end() && administrator, "The campaign mainframe lacks its authentication facts");
    auto passwordPage = std::make_shared<ChallengePage>(game, SecurityChallengeKind::Password);
    auto password = game.prepareAuthentication(admin->name, admin->password, passwordPage);
    require(password.has_value(), "The campaign mainframe rejected its fixture password");
    auto passwordReturn = game.prepareHighSecurityReturn(passwordPage, std::move(*password));
    game.commitHighSecurity(passwordReturn);
    auto voicePage = std::make_shared<ChallengePage>(game, SecurityChallengeKind::Voice);
    auto voice = game.prepareVoiceAuthentication(*administrator, voicePage);
    require(voice.has_value(), "The campaign mainframe rejected its fixture voice");
    auto voiceReturn = game.prepareHighSecurityReturn(voicePage, std::move(*voice));
    game.commitHighSecurity(voiceReturn);
    auto finish = game.prepareHighSecurityFinish(passwordPage);
    game.commitHighSecurity(finish);
}

enum class GrandTourVictoryChecks { Settlement, OrdinaryNotifications };

void finishEarnedGrandTour(GameSession &game, const ContentSet &content, const Resources::Reader &reader,
                           const SessionStorage &storage, const FileBank &gatewayBefore,
                           GrandTourVictoryChecks checks = GrandTourVictoryChecks::Settlement) {
    const auto &world = *game.state();
    const auto profile = world.profile;
    const auto assignment = std::ranges::find(world.missions, std::optional{9u}, &SessionMission::specialMission);
    require(world.campaignState.get(baseCampaignOwner, campaignFactionKey) == -1 &&
                assignment != world.missions.end() && assignment->contact == "internal@ARC.net" &&
                assignment->payment == 50000 && assignment->difficulty == 20,
            "The earned ARC launch did not issue GrandTour");
    const auto mission = *assignment;
    const auto defeat = campaignEvent(world, {5, 6});
    const auto outbreak = campaignEvent(world, {5, 5});
    const FileData payload{"Revelation", 2, 3, 0, 0, *world.campaignProgramVersion("revelation"), 10};
    const bool stopsTarget = payload.version <= 1.0f;
    const auto &files = world.gateway.files;
    const auto issued = std::ranges::find_if(files.entries(), [&](const auto &entry) {
        return entry && entry->data == payload && !gatewayBefore.find(entry->id);
    });
    require(issued != files.entries().end(), "GrandTour's issued Revelation did not enter gateway memory");
    const auto issuedId = (*issued)->id;
    const auto localSlot = files.memoryIndex(static_cast<std::int32_t>(issued - files.entries().begin()));
    require(localSlot >= 0, "GrandTour's issued Revelation lost its gateway slot");

    std::vector<std::string> targets;
    for (const auto &computer : world.companyWorld->computers) {
        const auto *host = world.findHost(computer.address);
        if ((computer.security.type == 2 || computer.security.type == 4) && computer.running &&
            computer.revelationVersion == 0.0f && host && host->targetable.value_or(false) &&
            host->files && host->files->findPlacement(payload) &&
            std::ranges::any_of(computer.security.systems, [](const auto &system) {
                return system.type == 2 && system.enabled;
            }))
            targets.push_back(computer.address);
    }
    const auto infections = [&] {
        return game.state()->plotInfections ? game.state()->plotInfections->size() : std::size_t{0};
    };
    require(infections() < 20 && infections() + targets.size() >= 20 && !revelationReleased(content, world),
            "The earned ARC launch needs enough clean targets to reach the release threshold");
    auto copier = std::make_shared<CampaignCopier>(game, content, reader);
    game.attachFileCopier(copier->handle(), copier);
    constexpr ConsoleRequest runRevelation{.action = ConsoleAction::Run, .directory = ConsoleDirectory::User,
                                           .program = "revelation"};
    for (const auto &address : targets) {
        const auto tracked = infections();
        connectGeneratedCampaignConsole(game, content, address);
        const auto bypass = bypassCampaignFirewall(game, content, address);
        require(bypass.has_value(), "GrandTour's test target lost its Firewall");
        copier->upload(address, localSlot);
        const auto filesBeforeRun = *game.state()->findHost(address)->files;
        auto run = game.prepareConsole(runRevelation);
        require(run.outcome() == ConsoleOutcome::Disconnected, "GrandTour's issued Revelation did not run from Console");
        game.commitConsole(run);
        const auto &infected = *game.state();
        const auto &target = *infected.findComputer(address);
        const auto &targetFiles = *infected.findHost(address)->files;
        require(!infected.connected && infections() == tracked + 1 &&
                    infected.plotInfections->back() == address &&
                    target.revelationVersion == payload.version && !infected.plotVictory,
                "GrandTour's live Console run did not track a new infection");
        require(stopsTarget ? !target.running && targetFiles.formatted()
                            : target.running && targetFiles == filesBeforeRun,
                "GrandTour's Console run applied the wrong shutdown or file effects for its version");
        if (game.tasks()->record(*bypass)) game.tasks()->remove(*bypass);
        if (infections() == 19) {
            const auto checkpoint = *game.state();
            game.save(storage, content);
            auto reopened = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
            require(reopened.state()->sameWorld(checkpoint) && reopened.state()->generation == game.state()->generation,
                    "GrandTour changed at the nineteenth infection on reopen");
            game.publish(reopened, content);
            const auto &resumed = *game.state();
            const auto *program = resumed.gateway.files.atMemory(localSlot);
            require(resumed.plotInfections == checkpoint.plotInfections && !resumed.connected &&
                        !revelationReleased(content, resumed) && !resumed.plotVictory &&
                        campaignEvent(resumed, {5, 5}) == outbreak && campaignEvent(resumed, {5, 6}) == defeat &&
                        std::ranges::none_of(resumed.worldSchedule->events, [](const auto &event) {
                            return event.plotScene() == PlotScene{5, 7};
                        }) &&
                        std::ranges::find(resumed.missions, mission) != resumed.missions.end() &&
                        program && program->id == issuedId && program->data == payload &&
                        !game.tasks()->first("File_Copier"),
                    "GrandTour lost its pending deadlines, assignment or issued program on reopen");
            copier = std::make_shared<CampaignCopier>(game, content, reader);
            game.attachFileCopier(copier->handle(), copier);
        }
        if (infections() == 20) break;
        require(!revelationReleased(content, *game.state()), "GrandTour released Revelation before the twentieth infection");
    }

    const auto &released = *game.state();
    const auto victory = campaignEvent(released, {5, 7});
    require(infections() == 20 && revelationReleased(content, released) && victory.date == released.date + 10 &&
                victory.date < outbreak.date && victory.date < defeat.date && campaignEvent(released, {5, 6}) == defeat &&
                campaignEvent(released, {5, 5}) == outbreak,
            "The twentieth infection did not save the ten-second victory ahead of the original deadlines");
    const auto balance = released.account.balance;
    const auto scores = std::pair{released.mail->uplinkScore, released.mail->neuromancerScore};
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(released), "GrandTour lost its earned twentieth infection or victory deadline on reopen");
    if (checks == GrandTourVictoryChecks::OrdinaryNotifications)
        verifyGrandTourVictoryOrdinaryNotifications(content, reader, *reopened.state());
    game.publish(reopened, content);

    sweepCampaign(game, victory.date);
    require(!game.state()->obituary && campaignEvent(*game.state(), {5, 7}) == victory,
            "The earned GrandTour victory ran at its equal-date tick");
    auto &ending = *game.state();
    ending.date = victory.date + 1;
    ending.worldNextUpdate = victory.date;
    const auto before = ending;
    auto terminal = game.prepareWorldUpdate();
    require(ending.sameWorld(before), "The earned GrandTour victory published before the checked save");
    (void)game.completeTerminal(terminal, storage, content);
    require(ending.plotPhase == PlotScene{5, 7} && ending.obituary && ending.speed == 0 &&
                ending.obituary->reason.key == "hacker-elite:plot.revelation-victory.ending" &&
                ending.plotVictory && ending.plotVictory->code == "ARCAJBIMOHBBKAECBAM" &&
                ending.progress->completedObjectives.contains(5) && ending.progress->completedObjectives.contains(9) &&
                ending.account.balance == balance + mission.payment &&
                ending.mail->uplinkScore == scores.first + 20 && ending.mail->neuromancerScore == scores.second - 20 &&
                std::ranges::find(ending.missions, mission.id, &SessionMission::id) == ending.missions.end() &&
                campaignEvent(ending, {5, 6}) == defeat,
            "The earned GrandTour ending lost its award, code or preserved defeat deadline");
    auto saved = storage.load(ending.profile, content);
    require(saved && saved->state.sameWorld(ending), "The earned GrandTour ending changed on reopen");
}

void advanceEarnedArcTo(GameSession &game, PlotScene scene) {
    for (int step = 0; step < 8 && game.state()->plotPhase != scene; ++step) {
        const auto &events = game.state()->worldSchedule->events;
        const auto next = std::ranges::find_if(events, [](const auto &event) { return event.plotScene().has_value(); });
        require(next != events.end(), "The earned ARC route lost its saved deadline");
        const auto due = *next;
        sweepCampaign(game, std::max(game.state()->date, due.date + 1));
        require(std::ranges::find(game.state()->worldSchedule->events, due) == game.state()->worldSchedule->events.end(),
                "An earned ARC deadline stayed queued after dispatch");
    }
    require(game.state()->plotPhase == scene, "The earned ARC route did not reach its next assignment");
}

constexpr auto paidShinyHammerFixture = "paid-shiny-hammer";

void reopenEarnedCampaignSave(GameSession &game, const ContentSet &content, const Resources::Reader &reader,
                              const SessionStorage &storage) {
    const auto before = *game.state();
    game.save(storage, content);
    auto saved = prepareSession(storage, content, before.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(before), "The earned campaign branch changed on reopen");
    game.publish(saved, content);
}

void verifyEarnedGrandTourWithOneProgramSlot(const ContentSet &content, const Resources::Reader &reader,
                                            SessionState checkpoint) {
    const auto launch = campaignEvent(checkpoint, {5, 2});
    const auto profile = checkpoint.profile;
    const auto capacity = static_cast<std::int32_t>(checkpoint.gateway.memory);
    require(capacity > 3, "GrandTour capacity fixture needs a gateway larger than one program");
    auto &files = checkpoint.gateway.files;
    files = FileBank(capacity);
    require(files.insert({"Reserved gateway data", 0, capacity - 3}, 0).has_value(),
            "Could not leave one free program slot in the earned gateway");
    const auto storage = saveCampaignBranch(content, checkpoint, "earned-grandtour-one-program-slot");
    auto opening = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    require(opening.state()->sameWorld(checkpoint), "The constrained GrandTour checkpoint changed on reopen");
    GameSession game;
    game.publish(opening, content);

    sweepCampaign(game, launch.date);
    auto before = *game.state();
    require(campaignEvent(before, {5, 2}) == launch && before.gateway.files == files,
            "The constrained launch ran at the equal-date tick");
    sweepCampaign(game, launch.date + 1);
    const auto &launched = *game.state();
    const FileData tracker{"Revelation_Tracker", 2, 3, 0, 0, 1.0f, 10};
    const FileData revelation{"Revelation", 2, 3, 0, 0, *before.campaignProgramVersion("revelation"), 10};
    auto installed = before.gateway.files;
    require(installed.insert(tracker, capacity - tracker.size).has_value() && launched.gateway.files == installed,
            "The last free gateway run did not install just the tracker");
    require(launched.messages.size() == before.messages.size() + 2 &&
                launched.messages[before.messages.size()].attachment == tracker &&
                launched.messages.back().attachment == revelation,
            "The constrained launch lost the attachments or changed their order");
    const auto assignment = std::ranges::find(launched.missions, std::optional{9u}, &SessionMission::specialMission);
    require(launched.plotPhase == PlotScene{5, 2} && assignment != launched.missions.end() &&
                assignment->id == before.missionBoard->nextMissionId && assignment->payment == 50000 &&
                std::ranges::count(launched.missions, std::optional{9u}, &SessionMission::specialMission) == 1 &&
                launched.account == before.account && launched.progress == before.progress &&
                campaignEvent(launched, {5, 5}).date == launched.date + 120,
            "The constrained launch lost its assignment or outbreak deadline");
    const auto defeat = campaignEvent(launched, {5, 6});
    require(defeat.date == launched.date + 900, "The constrained launch changed the defeat deadline");
    const auto mission = *assignment;
    reopenEarnedCampaignSave(game, content, reader, storage);
    verifyArcDefeatFromLaunch(game, content, storage, defeat, std::nullopt);
    const auto &defeated = *game.state();
    require(defeated.account == before.account && defeated.progress == before.progress &&
                std::ranges::find(defeated.missions, mission) != defeated.missions.end() &&
                defeated.gateway.files == installed && defeated.messages.back().attachment == revelation,
            "Constrained GrandTour defeat paid, removed the assignment or lost the undelivered program");
}

void continueEarnedGrandTour(GameSession &game, const ContentSet &content, const Resources::Reader &reader,
                            const SessionStorage &storage) {
    advanceEarnedArcTo(game, {5, 1});
    verifyEarnedGrandTourWithOneProgramSlot(content, reader, *game.state());
    const auto launch = campaignEvent(*game.state(), {5, 2});
    const auto gatewayBefore = game.state()->gateway.files;
    sweepCampaign(game, launch.date);
    require(campaignEvent(*game.state(), {5, 2}) == launch, "GrandTour ran at its exact deadline");
    sweepCampaign(game, launch.date + 1);
    const auto &launched = *game.state();
    require(launched.plotPhase == PlotScene{5, 2} &&
                launched.campaignProgramVersion("faith") == 3.0f && launched.campaignProgramVersion("revelation") == 2.0f &&
                campaignEvent(launched, {5, 5}).date == launched.date + 120 &&
                campaignEvent(launched, {5, 6}).date == launched.date + 900,
            "The paid ARC assignments did not carry their program versions into GrandTour");
    reopenEarnedCampaignSave(game, content, reader, storage);
    {
        auto branch = *game.state();
        const auto deadline = campaignEvent(branch, {5, 6});
        const auto before = branch;
        require(std::ranges::any_of(branch.missions, [](const auto &mission) { return mission.specialMission == 9; }) &&
                    !branch.progress->completedObjectives.contains(9),
                "The earned defeat branch lost its unfinished Objective 9");
        const auto branchStorage = saveCampaignBranch(content, branch, "earned-grandtour-defeat");
        auto opened = prepareSession(branchStorage, content, branch.profile, {}, {}, nullptr, reader);
        require(opened.state()->sameWorld(branch), "The earned defeat branch changed on reopen");
        GameSession defeatGame;
        defeatGame.publish(opened, content);
        verifyCloseWindowOrdinaryNotifications(content, reader, *defeatGame.state());
        verifyArcDefeatFromLaunch(defeatGame, content, branchStorage, deadline, std::nullopt);
        const auto &defeated = *defeatGame.state();
        require(defeated.progress == before.progress && defeated.account.balance == before.account.balance &&
                    defeated.mail->uplinkScore == before.mail->uplinkScore &&
                    defeated.mail->neuromancerScore == before.mail->neuromancerScore,
                "The earned defeat awarded or completed Objective 9");
    }
    finishEarnedGrandTour(game, content, reader, storage, gatewayBefore, GrandTourVictoryChecks::OrdinaryNotifications);
}

bool hasShinyHammerBulletin(const SessionState &state) {
    if (!state.news || state.news->empty()) return false;
    const auto &story = state.news->front();
    const auto *headline = std::get_if<SessionText>(&story.headline);
    return story.type == 0 && headline && headline->key == "hacker-elite:plot.shiny-hammer.news-headline";
}

void verifyGrandTourResume(const fs::path &root, const ContentSet &content, const Resources::Reader &reader) {
    const auto directory = root / paidShinyHammerFixture;
    OnboardingProfile profile;
    require(OnboardingProfiles(directory).load("Fresh", profile).succeeded(),
            "Could not open the generated paid ShinyHammer profile");
    const SessionStorage storage(directory);
    auto opening = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    const auto &checkpoint = *opening.state();
    require(checkpoint.plotPhase == PlotScene{4, 12} && hasShinyHammerBulletin(checkpoint) && checkpoint.progress &&
                checkpoint.campaignState.get(baseCampaignOwner, campaignFactionKey) == -1 &&
                checkpoint.campaignState.get(baseCampaignOwner, "shiny-hammer-resolved") == 1 &&
                std::ranges::all_of(std::views::iota(5u, 9u), [&](auto objective) {
                    return checkpoint.progress->completedObjectives.contains(objective);
                }) &&
                !checkpoint.progress->completedObjectives.contains(9),
            "Expected the earned ARC checkpoint after the paid ShinyHammer bulletin");

    verifyLaunchWarningOrdinaryNotifications(content, reader, checkpoint, campaignEvent(checkpoint, {5, 1}).date);
    GameSession game;
    game.publish(opening, content);
    continueEarnedGrandTour(game, content, reader, storage);
}

void verifyEarnedShinyHammer(GameSession &game, const ContentSet &content, const Resources::Reader &reader) {
    const auto profile = game.state()->profile;
    const auto storage = saveCampaignBranch(content, *game.state(), "earned-shiny-hammer");
    auto opening = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    game.publish(opening, content);
    const auto reopen = [&] { reopenEarnedCampaignSave(game, content, reader, storage); };

    advanceEarnedArcTo(game, {4, 9});
    auto &issued = *game.state();
    const auto assignment = std::ranges::find(issued.missions, std::optional{8u}, &SessionMission::specialMission);
    require(issued.progress->completedObjectives.contains(7) && assignment != issued.missions.end() &&
                assignment->contact == "internal@ARC.net" && assignment->payment == 30000 &&
                assignment->links.empty() && assignment->codes.empty(),
            "The paid Jury route did not issue ShinyHammer");
    const auto mission = *assignment;
    const auto lan = std::ranges::find(issued.companyWorld->computers, "Arunmor Local Area Network", &SessionComputer::name);
    require(lan != issued.companyWorld->computers.end(), "ShinyHammer's Arunmor LAN is missing");
    const auto address = lan->address;
    const auto *host = issued.findHost(address);
    require(host && host->files && std::ranges::count_if(host->files->entries(), [](const auto &file) {
                return file && file->data.title.starts_with("Arun-FAITH ");
            }) == 10,
            "ShinyHammer did not deposit ten Faith fragments on the generated LAN");
    const auto warning = campaignEvent(issued, {5, 1});
    prepareShinyHammerLan(issued, address);
    reopen();
    eraseShinyHammerFiles(game, content, address);

    const SessionDraft claim{mission.contact, "LAN disruption report", formatSessionText(content, "en", mission.description), {}};
    auto queued = game.prepareMailSend(claim, "en");
    require(queued.outcome() == MailAdmission::Queued, "Could not queue the earned ShinyHammer claim");
    game.commitMailSend(queued);
    reopen();

    const auto before = *game.state();
    sweepCampaign(game, before.date + 1);
    const auto &paid = *game.state();
    require(paid.findComputer(address)->running && paid.findHost(address)->files->formatted() &&
                paid.account.balance == before.account.balance + 30000 && paid.progress->completedObjectives.contains(8) &&
                paid.campaignState.get(baseCampaignOwner, "shiny-hammer-resolved") == 1 &&
                paid.campaignProgramVersion("faith") == std::max(0.2f, *before.campaignProgramVersion("faith") - 1.0f) &&
                std::ranges::find(paid.missions, mission.id, &SessionMission::id) == paid.missions.end() &&
                campaignEvent(paid, {5, 1}) == warning &&
                std::ranges::any_of(paid.messages, [&](const auto &message) {
                    return message.id >= before.mail->nextMessageId &&
                           message.body.key == "hacker-elite:plot.shiny-hammer.deletion-details";
                }),
            "The earned ShinyHammer claim did not pay for the Console erase");
    const auto bulletin = campaignEvent(paid, {4, 12});
    reopen();
    sweepCampaign(game, bulletin.date);
    require(campaignEvent(*game.state(), {4, 12}) == bulletin, "The ShinyHammer bulletin ran at its exact deadline");
    sweepCampaign(game, bulletin.date + 1);
    const auto &reported = *game.state();
    require(reported.plotPhase == PlotScene{4, 12} && hasShinyHammerBulletin(reported),
            "The saved ShinyHammer bulletin did not publish");
    reopen();

    if (std::getenv("HE_CAPTURE_PAID_SHINY_HAMMER"))
        fs::copy("earned-shiny-hammer", paidShinyHammerFixture, fs::copy_options::recursive);
    continueEarnedGrandTour(game, content, reader, storage);
}

void verifyEarnedJury(GameSession &game, const ContentSet &content, const Resources::Reader &reader) {
    advanceEarnedArcTo(game, {4, 8});
    const auto &issued = *game.state();
    const auto assignment = std::ranges::find(issued.missions, std::optional{7u}, &SessionMission::specialMission);
    require(issued.plotPhase == PlotScene{4, 8} && issued.progress->completedObjectives.contains(6) &&
                assignment != issued.missions.end() && assignment->contact == "internal@ARC.net" &&
                assignment->payment == 20000 && assignment->links.size() == 2,
            "The paid Darwin route did not issue Jury and its grants");
    const auto mission = *assignment;
    const auto bank = mission.links[0], home = mission.links[1];
    const auto &name = issued.plotPersonNames.at("jury-target");
    const auto person = std::ranges::find(issued.population->people, name, &SessionPerson::name);
    require(person != issued.population->people.end() && person->localHost == home,
            "The earned Jury assignment did not retain its selected person and home");

    const CompanyWorldSource source{[&] { return loadSessionMask(content, reader, issued.profile.gateway.defcon); },
        [reader](std::string_view key) { return reader.read(key); }};
    auto connected = prepareNpcConnection(content, issued, person->id, bank, source);
    const auto &route = connected.observation.route;
    require(route.size() >= 3 && route.front() == home && route.back() == bank,
            "The Jury NPC did not connect from the assigned home");
    const auto &logs = connected.state.findComputer(bank)->logs->entries();
    const auto evidence = std::ranges::find_if(logs, [&](const auto &pair) {
        return pair.visible && pair.original && pair.visible->owner == name && pair.visible->source == route[route.size() - 2] &&
               pair.visible->type == 2 && pair.visible->date == issued.date &&
               pair.visible->suspicious != 0 && pair.original->suspicious != 0;
    });
    require(evidence != logs.end(), "The NPC bank connection did not leave paired suspicious evidence");
    const auto slot = static_cast<std::size_t>(evidence - logs.begin());
    const auto profile = issued.profile;
    const auto storage = saveCampaignBranch(content, std::move(connected.state), "earned-jury");
    auto opening = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    game.publish(opening, content);
    const auto reopen = [&] {
        const auto before = *game.state();
        game.save(storage, content);
        auto saved = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
        require(saved.state()->sameWorld(before), "Jury's trace evidence or award changed on reopen");
        game.publish(saved, content);
    };

    const SessionDraft claim{mission.contact, "Bank evidence", formatSessionText(content, "en", mission.description), {}};
    auto queued = game.prepareMailSend(claim, "en");
    require(queued.outcome() == MailAdmission::Queued, "Could not queue the earned Jury claim");
    game.commitMailSend(queued);
    reopen();

    const auto before = *game.state();
    const auto infiltration = campaignEvent(before, {4, 3});
    sweepCampaign(game, before.date + 1);
    const auto &paid = *game.state();
    const auto &cleared = paid.findComputer(bank)->logs->entries().at(slot);
    require(paid.account.balance == before.account.balance + 20000 && paid.progress->completedObjectives.contains(7) &&
                paid.campaignState.get(baseCampaignOwner, "jury-resolved") == 1 &&
                paid.campaignProgramVersion("faith") == std::max(0.2f, *before.campaignProgramVersion("faith") - 1.0f) &&
                std::ranges::find(paid.missions, mission.id, &SessionMission::id) == paid.missions.end() &&
                cleared.visible && cleared.original && cleared.visible->suspicious == 0 && cleared.original->suspicious == 0 &&
                campaignEvent(paid, {4, 3}) == infiltration,
            "The earned Jury claim did not pay for the traced NPC connection");
    const auto bulletin = campaignEvent(paid, {4, 11});
    reopen();
    sweepCampaign(game, bulletin.date);
    require(campaignEvent(*game.state(), {4, 11}) == bulletin, "The Jury bulletin ran at its exact deadline");
    sweepCampaign(game, bulletin.date + 1);
    const auto &reported = *game.state();
    const auto *headline = std::get_if<SessionText>(&reported.news->front().headline);
    require(reported.plotPhase == PlotScene{4, 11} && headline &&
                headline->key == "hacker-elite:plot.jury.news-headline" &&
                campaignEvent(reported, {4, 3}) == infiltration,
            "The saved Jury bulletin did not run or retain Infiltration");
    reopen();
    verifyEarnedShinyHammer(game, content, reader);
}

void verifyEarnedDarwin(const ContentSet &content, const Resources::Reader &reader, const SessionState &issued) {
    const auto storage = saveCampaignBranch(content, issued, "earned-darwin");
    auto opening = prepareSession(storage, content, issued.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    const auto reopen = [&] {
        const auto before = *game.state();
        game.save(storage, content);
        auto saved = prepareSession(storage, content, issued.profile, {}, {}, nullptr, reader);
        require(saved.state()->sameWorld(before), "The earned Darwin delivery changed on reopen");
        game.publish(saved, content);
    };

    auto &world = *game.state();
    const auto assignment = std::ranges::find(world.missions, std::optional{6u}, &SessionMission::specialMission);
    require(world.sameWorld(issued) && assignment != world.missions.end() && assignment->contact == "internal@ARC.net" &&
                assignment->payment == 15000 && assignment->links.size() == 2 && assignment->codes.size() == 1 &&
                assignment->codes.front().address == assignment->links[1],
            "The ARC campaign did not issue the Darwin assignment and grants");
    const auto mission = *assignment;
    const auto &source = *world.findHost(mission.links.front())->files;
    auto &destination = *std::ranges::find(world.hosts, mission.links.back(), &SessionHost::address)->files;
    // The LAN journey covers File Copier and Decrypter. Use the issued fragments to stage its readable delivery.
    for (int part = 0; part < 5; ++part) {
        const FileData encrypted{"Darw-DARWIN " + std::to_string(part) + ".dat", 1, 10, 5, 0, 1.0f, 0};
        const auto file = std::ranges::find_if(source.entries(), [&](const auto &row) { return row && row->data == encrypted; });
        require(file != source.entries().end(), "The generated Darwin LAN lacks its issued fragment");
        auto readable = (*file)->data;
        readable.encrypted = 0;
        require(destination.insert(std::move(readable)).has_value(), "The ARC File Server could not fit the Darwin delivery");
    }

    const SessionDraft claim{mission.contact, "Research delivery", formatSessionText(content, "en", mission.description), {}};
    auto queued = game.prepareMailSend(claim, "en");
    require(queued.outcome() == MailAdmission::Queued, "Could not queue the earned Darwin claim");
    game.commitMailSend(queued);
    const auto submission = world.mail->pending.back().id;
    reopen();

    const auto before = *game.state();
    const auto leader = campaignEvent(before, {4, 2});
    sweepCampaign(game, before.date + 1);
    const auto &settled = *game.state();
    const auto receipt = std::ranges::find_if(settled.messages, [&](const auto &message) {
        return message.id >= before.mail->nextMessageId && message.sender == mission.contact &&
               message.subject.key == "hacker-elite:plot.darwin.confirmed" &&
               message.body.arguments == MessageArguments{{"player", settled.profile.registration.name}, {"units", std::int64_t(50)}};
    });
    require(settled.account.balance == before.account.balance + 15000 && settled.progress->completedObjectives.contains(6) &&
                settled.campaignProgramVersion("revelation") == *before.campaignProgramVersion("revelation") + 1.0f &&
                settled.campaignState.get(baseCampaignOwner, "darwin-resolved") == 1 && receipt != settled.messages.end() &&
                std::ranges::find(settled.missions, mission.id, &SessionMission::id) == settled.missions.end() &&
                std::ranges::none_of(settled.mail->pending, [&](const auto &row) { return row.id == submission; }) &&
                settled.findHost(mission.links.back())->files == before.findHost(mission.links.back())->files &&
                campaignEvent(settled, {4, 2}) == leader,
            "The earned Darwin delivery did not pay, retire the assignment and advance Revelation");

    const auto report = campaignEvent(settled, {4, 10});
    const auto delay = report.date - settled.date;
    require(delay >= 2 * 3600 && delay <= 7 * 3600 && delay % 3600 == 0, "Darwin queued the wrong bulletin deadline");
    reopen();
    sweepCampaign(game, report.date);
    require(campaignEvent(*game.state(), {4, 10}) == report, "Darwin's report ran at its equal-date tick");
    sweepCampaign(game, report.date + 1);
    const auto &reported = *game.state();
    const auto *headline = std::get_if<SessionText>(&reported.news->front().headline);
    require(reported.plotPhase == PlotScene{4, 10} && reported.news->front().type == 0 &&
                reported.news->front().date == reported.date && headline &&
                headline->key == "hacker-elite:plot.darwin.news-headline" && campaignEvent(reported, {4, 2}) == leader,
            "Darwin did not publish its saved bulletin or retain the Leader deadline");
    reopen();
    verifyEarnedJury(game, content, reader);
}

void verifyEarnedGrandTour(const ContentSet &content, const Resources::Reader &reader, const SessionState &accepted) {
    const auto storage = saveCampaignBranch(content, accepted, "earned-grand-tour");
    auto opening = prepareSession(storage, content, accepted.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    require(game.state()->progress->completedObjectives.contains(5) &&
                game.state()->campaignState.get(baseCampaignOwner, campaignFactionKey) == -1,
            "GrandTour did not start from the earned Maiden Flight settlement");
    bool reachedDarwin = false;
    for (int step = 0; step < 32 && game.state()->plotPhase != PlotScene{5, 1}; ++step) {
        const auto &events = game.state()->worldSchedule->events;
        const auto event = std::ranges::find_if(events, [](const auto &row) { return row.plotScene().has_value(); });
        require(event != events.end(), "The earned ARC route lost its next scene before the warning");
        const auto due = *event;
        sweepCampaign(game, std::max(game.state()->date, due.date + 1));
        const auto &later = game.state()->worldSchedule->events;
        require(std::ranges::find(later, due) == later.end(), "The earned ARC route did not consume its saved deadline");
        if (due.plotScene() == PlotScene{4, 7}) {
            verifyEarnedDarwin(content, reader, *game.state());
            reachedDarwin = true;
        }
    }
    require(reachedDarwin && game.state()->plotPhase == PlotScene{5, 1},
            "The earned ARC route did not reach Darwin and the launch warning");
    const auto launch = campaignEvent(*game.state(), {5, 2});
    const auto gatewayBefore = game.state()->gateway.files;
    sweepCampaign(game, launch.date);
    require(campaignEvent(*game.state(), {5, 2}) == launch, "The earned ARC launch ran at equality");
    sweepCampaign(game, launch.date + 1);

    const auto &world = *game.state();
    const auto defeat = campaignEvent(world, {5, 6});
    const auto outbreak = campaignEvent(world, {5, 5});
    require(world.campaignProgramVersion("faith") == 5.0f && world.campaignProgramVersion("revelation") == 1.0f &&
                world.plotPhase == PlotScene{5, 5} && outbreak.date == world.date + 60 &&
                defeat.date == world.date + 900,
            "The overdue first outbreak did not run on the second launch pass");
    finishEarnedGrandTour(game, content, reader, storage, gatewayBefore);
}

constexpr auto counterAttackRaidFixture = "counterattack-raid";

enum class OutbreakCleanupOrder { AfterCleanup, DuringCleanup };

void continueEarnedArunmorRecovery(GameSession &game, const ContentSet &content, const Resources::Reader &reader,
                                  const SessionStorage &storage,
                                  OutbreakCleanupOrder order = OutbreakCleanupOrder::AfterCleanup) {
    const auto reopen = [&] { reopenEarnedCampaignSave(game, content, reader, storage); };
    const auto dispatch = [&](PlotScene scene) { dispatchEarnedArunmorScene(game, scene); };
    const auto &raided = *game.state();
    require(raided.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) == 1 &&
                raided.campaignState.get(baseCampaignOwner, "skip-outbreak-tick") == 1 &&
                raided.plotInfections && !raided.plotInfections->empty() && !raided.plotVictory &&
                std::ranges::any_of(raided.messages, [](const auto &message) {
                    return message.subject.key == "hacker-elite:plot.revelation-deadline.raid";
                }),
            "The earned raid did not preserve the outbreak and arm recovery");
    const auto assignment = std::ranges::find(raided.missions, std::optional{4u}, &SessionMission::specialMission);
    require(assignment != raided.missions.end() && assignment->contact == "internal@Arunmor.net" &&
                assignment->difficulty == 20 && assignment->payment == 50000 && assignment->links.size() == 1 &&
                assignment->codes.size() == 1 && assignment->codes.front().address == assignment->links.front(),
            "The raid checkpoint lost its CounterAttack assignment");
    const auto mission = *assignment;
    const auto targets = *raided.plotInfections;
    require(targets.size() >= 2, "The earned recovery needs multiple infection targets");
    const auto outbreak = campaignEvent(raided, {5, 5});
    const auto news = *raided.news;
    const auto balance = raided.account.balance;
    const auto scores = std::pair{raided.mail->uplinkScore, raided.mail->neuromancerScore};
    const auto remainingAfterFirst = std::vector(targets.begin() + 1, targets.end());
    const auto recoveryStillPending = [&](const SessionState &state) {
        return state.plotInfections == remainingAfterFirst && !state.progress->completedObjectives.contains(4) &&
            std::ranges::find(state.missions, mission) != state.missions.end() && state.account.balance == balance &&
            state.mail->uplinkScore == scores.first && state.mail->neuromancerScore == scores.second &&
            state.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) == 1 && !state.plotVictory && !state.obituary && state.news == news &&
            std::ranges::find(state.worldSchedule->events, std::optional{PlotScene{5, 3}}, &WorldEvent::plotScene) ==
                state.worldSchedule->events.end();
    };
    const auto &delivery = mission.links.front();
    const auto &bank = *raided.findHost(delivery)->files;
    const FileData tracker{"Revelation_Tracker", 2, 3, 0, 0, 1.0f, 10};
    const FileData faith{"Faith", 2, 3, 0, 0, *raided.campaignProgramVersion("faith"), 10};
    require(bank.atMemory(0) && bank.atMemory(0)->data == tracker && bank.atMemory(3) && bank.atMemory(3)->data == faith,
            "The earned CounterAttack delivery lost its programs or Faith version");
    connectCampaignDelivery(game, content, mission);
    auto copier = std::make_shared<CampaignCopier>(game, content, reader);
    game.attachFileCopier(copier->handle(), copier);
    const auto localSlot = copier->download(delivery, 3);
    const auto issuedFaith = *game.state()->gateway.files.atMemory(localSlot);

    constexpr ConsoleRequest runFaith{.action = ConsoleAction::Run, .directory = ConsoleDirectory::User, .program = "faith"};
    for (std::size_t i = 0; i < targets.size(); ++i) {
        const auto &target = targets[i];
        connectGeneratedCampaignConsole(game, content, target);
        const auto bypass = bypassCampaignFirewall(game, content, target);
        copier->upload(target, localSlot);
        for (int attempt = 0; attempt < 32 && *game.state()->findComputer(target)->revelationVersion > 0.0f; ++attempt) {
            auto run = game.prepareConsole(runFaith);
            require(run.outcome() == ConsoleOutcome::Applied, "Console did not stage Faith during CounterAttack");
            game.commitConsole(run);
        }
        require(game.state()->findComputer(target)->revelationVersion == 0.0f,
                "The issued Faith never cleared the recovery target");
        if (!game.state()->plotInfections->empty())
            require(!game.state()->plotVictory && game.state()->account.balance == balance,
                    "CounterAttack paid with active infections remaining");
        if (bypass) require(game.tasks()->remove(*bypass), "The recovery Firewall Bypass could not retire");
        auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
        game.commitConnection(disconnect);
        if (i == 0) {
            const auto &partial = *game.state();
            require(recoveryStillPending(partial) &&
                        partial.campaignState.get(baseCampaignOwner, "skip-outbreak-tick") == 1 &&
                        campaignEvent(partial, {5, 5}) == outbreak,
                    "The first Faith cleanup changed the outstanding recovery or outbreak");
            if (order == OutbreakCleanupOrder::AfterCleanup)
                verifyOutbreakStopOrdinaryNotifications(content, reader, partial);
            if (order == OutbreakCleanupOrder::DuringCleanup) {
                dispatch({5, 5});
                const auto &consumed = *game.state();
                require(recoveryStillPending(consumed) &&
                            consumed.campaignState.get(baseCampaignOwner, "skip-outbreak-tick") == 0 &&
                            std::ranges::none_of(consumed.worldSchedule->events, [](const auto &event) {
                                return event.plotScene() == PlotScene{5, 5};
                            }),
                        "The outbreak callback changed partial recovery or queued a successor");
            }
            reopen();
            const auto *savedFaith = game.state()->gateway.files.atMemory(localSlot);
            require(savedFaith && *savedFaith == issuedFaith, "Reopening lost the issued Faith file or its gateway slot");
            copier = std::make_shared<CampaignCopier>(game, content, reader);
            game.attachFileCopier(copier->handle(), copier);
        }
    }

    const auto &recovered = *game.state();
    require(recovered.plotInfections->empty() && !recovered.obituary && recovered.plotVictory &&
                recovered.plotVictory->code == "ARUAJBIMOHBBKAPCEAM" &&
                recovered.account.balance == balance + mission.payment &&
                recovered.mail->uplinkScore == scores.first + 20 && recovered.mail->neuromancerScore == scores.second + 20 &&
                recovered.progress->completedObjectives.contains(4) &&
                std::ranges::find(recovered.missions, mission.id, &SessionMission::id) == recovered.missions.end() &&
                campaignEvent(recovered, {5, 3}).date == recovered.date + 3 * 3600,
            "The last Faith cleanup lost the earned CounterAttack award, code or containment deadline");
    const auto victory = recovered.plotVictory;
    reopen();

    if (order == OutbreakCleanupOrder::AfterCleanup)
        dispatch({5, 5});
    require(game.state()->plotInfections->empty() &&
                game.state()->campaignState.get(baseCampaignOwner, "skip-outbreak-tick") == 0 &&
                std::ranges::none_of(game.state()->worldSchedule->events, [](const auto &event) {
                    return event.plotScene() == PlotScene{5, 5};
                }), "The completed recovery kept a pending outbreak or stop flag");
    if (order == OutbreakCleanupOrder::AfterCleanup)
        verifyContainmentReportOrdinaryNotifications(content, reader, *game.state());
    for (const auto scene : {PlotScene{5, 3}, PlotScene{6, 1}, PlotScene{6, 2}, PlotScene{6, 3}})
        dispatch(scene);
    const auto &aftermath = *game.state();
    for (const auto headline : {"hacker-elite:plot.revelation-launch.contained-headline",
                               "hacker-elite:plot.revelation-investigation.statement-headline",
                               "hacker-elite:plot.revelation-investigation.verdict-headline",
                               "hacker-elite:plot.revelation-investigation.retrospective-headline"}) {
        require(std::ranges::any_of(*aftermath.news, [headline](const auto &story) {
                    const auto *title = std::get_if<SessionText>(&story.headline);
                    return story.type == 0 && title && title->key == headline;
                }), "The earned CounterAttack aftermath lost a report");
    }
    require(aftermath.plotVictory == victory && aftermath.account.balance == balance + mission.payment &&
                std::ranges::none_of(aftermath.worldSchedule->events, [](const auto &event) {
                    const auto scene = event.plotScene();
                    return scene && (scene->act == 5 || scene->act == 6);
                }),
            "The earned aftermath changed the victory or retained a campaign deadline");
    reopen();
}

void verifyEarnedArunmorRecovery(GameSession &game, const ContentSet &content, const Resources::Reader &reader,
                                const SessionStorage &storage) {
    const auto dispatch = [&](PlotScene scene) { dispatchEarnedArunmorScene(game, scene); };
    dispatch({5, 2});
    const auto &launched = *game.state();
    const auto assignment = std::ranges::find(launched.missions, std::optional{4u}, &SessionMission::specialMission);
    require(assignment != launched.missions.end() && assignment->contact == "internal@Arunmor.net" &&
                assignment->difficulty == 20 && assignment->payment == 50000 && assignment->links.size() == 1 &&
                assignment->codes.size() == 1 && assignment->codes.front().address == assignment->links.front() &&
                launched.plotInfections && launched.plotInfections->size() == 3 &&
                launched.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) == 0,
            "The earned CounterAttack launch lost its assignment or initial infections");
    const auto raid = campaignEvent(launched, {5, 6});
    require(raid.date == launched.date + 600, "The earned CounterAttack raid lost its ten-minute deadline");
    while (campaignEvent(*game.state(), {5, 5}).date < raid.date)
        dispatch({5, 5});
    verifyCloseWindowOrdinaryNotifications(content, reader, *game.state());
    dispatch({5, 6});
    reopenEarnedCampaignSave(game, content, reader, storage);

    if (std::getenv("HE_CAPTURE_COUNTERATTACK_RAID"))
        (void)saveCampaignBranch(content, *game.state(), counterAttackRaidFixture);
    continueEarnedArunmorRecovery(game, content, reader, storage);
}

void verifyCounterAttackResume(const fs::path &root, const ContentSet &content, const Resources::Reader &reader) {
    const auto directory = root / counterAttackRaidFixture;
    OnboardingProfile profile;
    require(OnboardingProfiles(directory).load("Fresh", profile).succeeded(), "Could not open the CounterAttack profile");
    const SessionStorage storage(directory);
    auto opening = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    const auto &checkpoint = *opening.state();
    require(checkpoint.plotPhase == PlotScene{5, 6} && checkpoint.progress &&
                checkpoint.campaignState.get(baseCampaignOwner, campaignFactionKey) == 1 &&
                std::ranges::all_of(std::views::iota(0u, 4u), [&](auto objective) {
                    return checkpoint.progress->completedObjectives.contains(objective);
                }) && !checkpoint.progress->completedObjectives.contains(4),
            "Expected the earned CounterAttack raid checkpoint");
    const auto sibling = saveCampaignBranch(content, checkpoint, "counterattack-outbreak-during-cleanup");
    GameSession game;
    game.publish(opening, content);
    continueEarnedArunmorRecovery(game, content, reader, storage);
    auto alternate = prepareSession(sibling, content, profile, {}, {}, nullptr, reader);
    GameSession duringCleanup;
    duringCleanup.publish(alternate, content);
    continueEarnedArunmorRecovery(duringCleanup, content, reader, sibling, OutbreakCleanupOrder::DuringCleanup);
}

void verifyEarnedArunmorCampaign(const ContentSet &content, const Resources::Reader &reader, const SessionState &accepted) {
    const auto storage = saveCampaignBranch(content, accepted, "arunmor-act4");
    auto opening = prepareSession(storage, content, accepted.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    const auto reopen = [&] {
        const auto before = *game.state();
        game.save(storage, content);
        auto saved = prepareSession(storage, content, accepted.profile, {}, {}, nullptr, reader);
        require(saved.state()->sameWorld(before), "The earned Arunmor route changed on reopen");
        game.publish(saved, content);
    };
    const auto pending = [&](PlotScene scene) {
        return std::ranges::find(game.state()->worldSchedule->events, std::optional{scene}, &WorldEvent::plotScene) !=
               game.state()->worldSchedule->events.end();
    };
    const auto dispatch = [&](PlotScene scene) { dispatchEarnedArunmorScene(game, scene); };
    const auto assignment = [&](std::uint32_t objective, std::int32_t payment, PlotScene expiry) {
        const auto &world = *game.state();
        const auto mission = std::ranges::find(world.missions, std::optional{objective}, &SessionMission::specialMission);
        require(mission != world.missions.end() && mission->contact == "internal@Arunmor.net" &&
                    mission->difficulty == 10 && mission->payment == payment && mission->contactTerms &&
                    mission->contactTerms->maximumPayment == payment * 11 / 10 && mission->links.size() == 2 &&
                    mission->codes.size() == 1 && mission->codes.front().address == mission->links[1] &&
                    std::ranges::none_of(world.missionBoard->offers, [&](const auto &offer) {
                        return offer.mission.specialMission == objective;
                    }) && !pending(expiry),
                "The earned Arunmor faction did not issue a direct assignment");
        return *mission;
    };
    const auto settle = [&](const SessionMission &mission, std::string_view resolution, PlotScene report, PlotScene successor) {
        const SessionDraft claim{mission.contact, "Operation report", formatSessionText(content, "en", mission.description), {}};
        const auto followUp = campaignEvent(*game.state(), successor);
        auto queued = game.prepareMailSend(claim, "en");
        require(queued.outcome() == MailAdmission::Queued, "The earned Arunmor reply was not queued");
        game.commitMailSend(queued);
        const auto submission = game.state()->mail->pending.back().id;
        reopen();

        const auto before = *game.state();
        const auto now = before.date + 1;
        sweepCampaign(game, now);
        const auto &settled = *game.state();
        require(settled.account.balance == before.account.balance + mission.payment &&
                    settled.campaignProgramVersion("faith") == *before.campaignProgramVersion("faith") + 1.0f &&
                    settled.progress->completedObjectives.contains(*mission.specialMission) &&
                    settled.campaignState.get(baseCampaignOwner, resolution) == 1 &&
                    std::ranges::find(settled.missions, mission.id, &SessionMission::id) == settled.missions.end() &&
                    std::ranges::none_of(settled.mail->pending, [&](const auto &row) { return row.id == submission; }),
                "The earned Arunmor reply did not publish the award and retire its assignment");
        const auto delay = campaignEvent(settled, report).date - now;
        require(delay >= 2 * 3600 && delay <= 7 * 3600 && delay % 3600 == 0 &&
                    campaignEvent(settled, successor) == followUp,
                "The earned Arunmor reply lost its expected follow-up deadlines");
        reopen();
        dispatch(report);
    };

    for (const auto scene : {PlotScene{3, 1}, PlotScene{3, 2}, PlotScene{3, 3}, PlotScene{3, 4}, PlotScene{4, 1}})
        dispatch(scene);
    const auto tracer = assignment(1, 10000, {4, 13});
    const auto &issued = *game.state();
    require(!pending({2, 2}) && issued.hasCampaignVersionReport() &&
                issued.campaignProgramVersion("faith") == accepted.campaignProgramVersion("faith") &&
                std::ranges::find(issued.missions, std::optional<std::uint32_t>{5}, &SessionMission::specialMission) ==
                    issued.missions.end(),
            "The earlier launch or Maiden Flight remained active after the Arunmor reports");

    reopen();
    installIssuedTracer(game, content, reader, tracer);
    settle(tracer, "tracer-resolved", {4, 4}, {4, 7});
    require(game.state()->plotTracerAddress == tracer.links.front(), "The earned Tracer installation changed after payment");

    const auto revelation = *game.state()->campaignProgramVersion("revelation");
    dispatch({4, 7});
    require(game.state()->campaignProgramVersion("revelation") == revelation + 2.0f &&
                game.state()->campaignState.get(baseCampaignOwner, "darwin-resolved") == 1,
            "The Arunmor route did not record the alternate Darwin outcome");
    dispatch({4, 10});
    dispatch({4, 2});

    const auto leader = assignment(2, 30000, {4, 14});
    const auto *controlledSite = game.state()->findComputer(leader.links[0]);
    require(leader.links[1] == tracer.links[1] && controlledSite && controlledSite->revelationVersion == 0.0f,
            "Leader lost Arunmor's delivery server or its known-clean target");
    reopen();
    connectCampaignDelivery(game, content, leader);
    const auto &files = *game.state()->findHost(leader.links[1])->files;
    const FileData payload{"Revelation", 2, 3, 0, 0, 1.0f, 0};
    const auto file = std::ranges::find_if(files.entries(), [&](const auto &entry) { return entry && entry->data == payload; });
    require(file != files.entries().end(), "Leader did not stock the issued Revelation program");
    auto copier = std::make_shared<CampaignCopier>(game, content, reader);
    game.attachFileCopier(copier->handle(), copier);
    copier->download(leader.links[1], files.memoryIndex(static_cast<std::int32_t>(file - files.entries().begin())));
    auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(disconnect);
    settle(leader, "leader-resolved", {4, 5}, {4, 8});

    dispatch({4, 8});
    dispatch({4, 11});
    dispatch({4, 3});
    const auto research = assignment(3, 30000, {4, 15});
    require(research.links[1] == leader.links[1], "Infiltration did not reuse the earned delivery server");
    reopen();
    auto &world = *game.state();
    const auto &source = *world.findHost(research.links[0])->files;
    auto &delivery = *std::ranges::find(world.hosts, research.links[1], &SessionHost::address)->files;
    for (int part = 0; part < 9; ++part) {
        FileData fragment{"ARC-REVELATION " + std::to_string(part) + ".dat", 1, 10, 5};
        require(std::ranges::any_of(source.entries(), [&](const auto &file) { return file && file->data == fragment; }),
                "Infiltration lost an issued research fragment");
        if (part < 3) {
            fragment.encrypted = 0;
            require(delivery.insert(std::move(fragment)).has_value(), "Could not stage readable copies of the issued research");
        }
    }
    settle(research, "infiltration-resolved", {4, 6}, {4, 9});

    dispatch({4, 9});
    dispatch({4, 12});
    dispatch({5, 1});
    require(std::ranges::all_of(std::array{0u, 1u, 2u, 3u}, [&](auto objective) {
                return game.state()->progress->completedObjectives.contains(objective);
            }) && campaignEvent(*game.state(), {5, 2}).date >= game.state()->date,
            "The paid Arunmor route did not reach the Revelation launch warning");
    reopen();
    verifyEarnedArunmorRecovery(game, content, reader, storage);
}

void verifyCounterofferOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                              const SessionState &checkpoint) {
    const auto counteroffer = campaignEvent(checkpoint, {2, 3});
    const auto launch = campaignEvent(checkpoint, {2, 2});
    require(launch.date > counteroffer.date + 1, "The counteroffer needs a separate launch deadline");
    const auto checkEffects = [&](const SessionState &published, const SessionState &ordinary, bool sceneFirst) {
        constexpr std::string_view subject = "hacker-elite:plot.maiden-flight.counteroffer-subject";
        const auto isCounteroffer = [&](const SessionMessage &message) { return message.subject.key == subject; };
        auto actual = published;
        auto notice = std::ranges::find_if(actual.messages, isCounteroffer);
        const auto fee = std::ranges::find_if(actual.messages, [&](const SessionMessage &message) {
            return message.id >= checkpoint.mail->nextMessageId &&
                   message.subject.key == "hacker-elite:membership-fee.subject";
        });
        require(notice != actual.messages.end() && std::ranges::count_if(actual.messages, isCounteroffer) == 1 &&
                    fee != actual.messages.end() && (notice->id < fee->id) == sceneFirst &&
                    notice->date == published.date && notice->sender == "internal@Arunmor.net" && notice->to == "PLAYER" &&
                    notice->body.key == "hacker-elite:plot.maiden-flight.counteroffer-body" &&
                    notice->body.arguments == MessageArguments{{"player", checkpoint.profile.registration.name}} &&
                    notice->links.empty() && notice->codes.empty() && !notice->attachment,
                "The Arunmor counteroffer disappeared or lost its order relative to the membership notice");

        const auto next = actual.messages.erase(notice);
        for (auto message = next; message != actual.messages.end(); ++message)
            --message->id;
        --actual.mail->nextMessageId;
        actual.plotPhase = ordinary.plotPhase;
        require(actual.sameWorld(ordinary) && campaignEvent(actual, {2, 2}) == launch,
                "The counteroffer changed the earned assignment, separate launch deadline or ordinary effects");
    };
    verifyBulletinOrdinaryNotifications(content, reader, checkpoint, counteroffer.date,
        {.scene = {2, 3}, .successor = std::nullopt, .scope = "act2-maiden-flight-counteroffer",
         .newestFirst = {}, .successorDays = 0, .successorHourChoices = 0, .retainedEvent = launch}, checkEffects);
}

void verifyMaidenFlight(GameSession &game, const ContentSet &content, const Resources::Reader &reader,
                        bool counterofferTiesOnly = false) {
    auto &world = *game.state();
    const auto arunmorLaunch = campaignEvent(world, {2, 2});
    const SessionDraft reply{"internal@ARC.net", "Inquiry reply", "I received your message.", {}};
    const FileData program{"Revelation", 2, 3, 0, 0, 1.0f, 10};
    const auto welcomeKey = "hacker-elite:plot.maiden-flight.welcome-subject";
    const auto counterofferKey = "hacker-elite:plot.maiden-flight.counteroffer-subject";
    const auto isSubject = [](const SessionMessage &message, std::string_view key) { return message.subject.key == key; };

    auto missing = world;
    const auto site = std::ranges::find(missing.companyWorld->computers, "Arunmor Internal Services Machine", &SessionComputer::name);
    require(site != missing.companyWorld->computers.end(), "The Act 2 fixture has no Arunmor service");
    site->name = "Unavailable Arunmor site";
    auto direct = missing;
    const auto result = runPlotReply(content, direct, reply.to, reply, {});
    const auto welcomeAndNotices = [&](const SessionState &state) {
        const auto index = world.messages.size();
        return state.messages.size() >= index + 3 && isSubject(state.messages[index], welcomeKey) &&
               state.messages[index].attachment == program &&
               isSubject(state.messages[index + 1], "hacker-elite:plot.inquiry.unavailable") &&
               isSubject(state.messages[index + 2], "hacker-elite:plot.inquiry.unavailable");
    };
    require(!result.handled && !result.retain && direct.plotPhase == world.plotPhase &&
                direct.account.balance == world.account.balance + 10000 && direct.missions == world.missions &&
                direct.worldSchedule == world.worldSchedule && direct.messages.size() == world.messages.size() + 3 &&
                welcomeAndNotices(direct),
            "Missing Arunmor service did not retain the welcome and credit without issuing Maiden Flight");

    const std::string producer = "hacker-elite:missions.generate";
    const std::string filename = "maiden-flight-fallback.dat";
    const auto ordinaryId = static_cast<std::uint32_t>(missing.missionBoard->nextMissionId++);
    constexpr std::int32_t ordinaryPayment = 125;
    require(missing.findHost(site->address)->files.has_value(), "The ordinary claim fixture has no known bank");
    missing.missions.push_back(SessionMission{.id = ordinaryId, .type = 2, .difficulty = 2, .payment = ordinaryPayment,
        .employer = {producer, "hacker-elite:world.company.name", {{"company", "ARC"}}},
        .description = {producer, "hacker-elite:missions.deletion.description.key-files", {}},
        .details = {producer, "hacker-elite:missions.deletion.details", {{"employer", "ARC"}, {"location", site->name},
            {"address", site->address}, {"target_file", filename}, {"storage", std::int64_t(1)}, {"contact", reply.to}}},
        .contact = reply.to, .target = site->address, .data = filename, .displayFile = filename, .links = {site->address}});
    auto claim = reply;
    claim.body += "\n" + formatSessionText(content, "en", missing.missions.back().description);
    SessionMail mail(content);
    auto sent = mail.prepareSend(missing, claim, "en");
    require(sent.outcome == MailAdmission::Queued, "The ordinary ARC claim was not queued");
    const auto claimId = sent.state.mail->pending.back().id;
    const auto fallback = mail.prepare(sent.state);
    require(fallback.completed == 1 && fallback.state.missions == world.missions &&
                fallback.state.account.balance == world.account.balance + 10000 + ordinaryPayment &&
                fallback.state.plotPhase == world.plotPhase && fallback.state.worldSchedule == world.worldSchedule &&
                welcomeAndNotices(fallback.state) && std::ranges::none_of(fallback.state.mail->pending,
                    [&](const auto &item) { return item.id == claimId; }) &&
                std::ranges::any_of(fallback.state.messages | std::views::drop(world.messages.size() + 3),
                    [&](const auto &message) { return isSubject(message, "hacker-elite:mail.completed.subject"); }),
            "ARC compatibility notices did not precede and preserve ordinary claim settlement");

    auto queued = game.prepareMailSend(reply, "en");
    require(queued.outcome() == MailAdmission::Queued, "ARC did not accept an ordinary Player reply");
    game.commitMailSend(queued);
    const auto submission = world.mail->pending.back().id;
    ++world.date;
    world.worldNextUpdate = world.date - 1;
    const auto before = world;
    auto staged = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The Maiden Flight assignment published before acceptance");
    game.commitSecurity(staged);
    const auto assignment = std::ranges::find(world.missions, std::optional<std::uint32_t>{5}, &SessionMission::specialMission);
    const auto welcome = std::ranges::find_if(world.messages, [&](const auto &message) { return isSubject(message, welcomeKey); });
    require(world.plotPhase == PlotScene{2, 2} && world.campaignState == before.campaignState &&
                world.account.balance == before.account.balance + 10000 &&
                assignment != world.missions.end() && assignment->difficulty == 6 && assignment->payment == 10000 &&
                assignment->contact == reply.to && assignment->links.empty() && assignment->codes.empty() &&
                welcome != world.messages.end() && welcome->sender == reply.to && welcome->attachment == program &&
                welcome->body.arguments == MessageArguments{{"player", world.profile.registration.name}} &&
                std::ranges::none_of(world.mail->pending, [&](const auto &item) { return item.id == submission; }),
            "ARC did not publish the credit, program and direct assignment with the consumed submission");
    require(std::ranges::any_of(world.gateway.files.entries(), [&](const auto &file) { return file && file->data == program; }),
            "ARC's attached program did not enter gateway memory");
    const auto deadline = campaignEvent(world, {2, 3});
    require(deadline.date == before.date + 120 && campaignEvent(world, {2, 2}) == arunmorLaunch,
            "ARC did not schedule its parallel counteroffer for two minutes later");
    auto restored = decodeSessionRecord(encodeSessionRecord(world, content), world.profile, content);
    selectPlotSceneDispatch(content, *restored.worldSchedule);
    require(restored.sameWorld(world) && campaignEvent(restored, {2, 3}) == deadline,
            "The Maiden Flight delivery or counteroffer deadline changed on reload");
    verifyCounterofferOrdinaryNotifications(content, reader, restored);
    if (counterofferTiesOnly)
        return;
    verifyRepeatedMaidenFlight(content, restored, reply);
    verifyArcSettlement(content, reader, restored, program);

    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto exact = game.prepareWorldUpdate();
    game.commitSecurity(exact);
    require(campaignEvent(world, {2, 3}) == deadline &&
                std::ranges::none_of(world.messages, [&](const auto &message) { return isSubject(message, counterofferKey); }),
            "The Arunmor counteroffer ran on the equal-date tick");
    ++world.date;
    world.worldNextUpdate = deadline.date;
    const auto balance = world.account.balance;
    const auto missions = world.missions;
    auto counteroffer = game.prepareWorldUpdate();
    game.commitSecurity(counteroffer);
    const auto letter = std::ranges::find_if(world.messages, [&](const auto &message) { return isSubject(message, counterofferKey); });
    require(world.plotPhase == PlotScene{2, 3} && world.account.balance == balance && world.missions == missions &&
                letter != world.messages.end() && letter->sender == "internal@Arunmor.net" && !letter->attachment &&
                letter->body.arguments == MessageArguments{{"player", world.profile.registration.name}} &&
                std::ranges::count_if(world.messages, [&](const auto &message) { return isSubject(message, counterofferKey); }) == 1 &&
                std::ranges::none_of(world.worldSchedule->events, [](const auto &event) { return event.plotScene() == PlotScene{2, 3}; }) &&
                campaignEvent(world, {2, 2}) == arunmorLaunch,
            "The counteroffer failed to publish once or changed the assignment, credits or other deadline");
    verifyArunmorAcceptance(game, content, program);
    verifyEarnedArunmorCampaign(content, reader, *game.state());
}

const FileData inquiryManifest{"r7-manifest.dat", 1, 3, 5, 0, 0.7f, 0};

std::string authenticateInquiryHome(GameSession &game, const ContentSet &content) {
    const auto &world = *game.state();
    const auto home = world.findPerson(world.plotAgents.at("opening-lead"))->localHost;
    auto route = game.prepareConnection({"127.0.0.1", home}, true, content);
    require(route.connected(), "The lead Agent's home was unreachable");
    game.commitConnection(route);
    const auto *challenge = game.passwordScreenChallenge();
    require(challenge && !game.permitsRemote(RemoteOperation::BrowsePersonalComputer),
            "The lead Agent's home did not require its saved password");
    auto page = std::make_shared<ChallengePage>(game, SecurityChallengeKind::Password);
    auto password = game.preparePasswordAuthentication(challenge->password, page);
    require(password.has_value(), "The lead Agent's home rejected the fixture password");
    game.commitAuthentication(*password);
    require(game.permitsRemote(RemoteOperation::BrowsePersonalComputer), "The password did not open the personal menu");
    return home;
}

FileId retrieveInquiryManifest(GameSession &game, const ContentSet &content, const Resources::Reader &reader) {
    const auto home = authenticateInquiryHome(game, content);
    require(game.permitsRemote(RemoteOperation::ListFiles), "The authenticated Agent's home did not open its files");
    auto &world = *game.state();
    const auto &files = *world.findHost(home)->files;
    const auto issued = std::ranges::find_if(files.entries(), [](const auto &file) {
        return file && file->data == inquiryManifest;
    });
    require(issued != files.entries().end(), "The lead Agent's home lacks the deposited manifest");
    const auto remoteSlot = files.memoryIndex(static_cast<std::int32_t>(issued - files.entries().begin()));
    require(remoteSlot >= 0, "The deposited manifest has no remote memory slot");
    auto copier = std::make_shared<CampaignCopier>(game, content, reader);
    game.attachFileCopier(copier->handle(), copier);
    const auto localSlot = copier->download(home, remoteSlot);
    const auto copied = world.gateway.files.atMemory(localSlot)->id;
    auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(disconnect);
    return copied;
}

void verifyInquiryVisit(const ContentSet &content, const Resources::Reader &reader, const SessionState &source) {
    const auto storage = saveCampaignBranch(content, source, "inquiry-visit");
    auto opening = prepareSession(storage, content, source.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    const auto &beforeVisit = *game.state();
    require(!recordedCampaignVisit(beforeVisit) && std::ranges::none_of(beforeVisit.gateway.files.entries(), [](const auto &file) {
                return file && file->data.title == inquiryManifest.title;
            }), "The inquiry visit must begin without a visit or a manifest copy");
    const auto &computers = beforeVisit.companyWorld->computers;
    const auto terminal = std::ranges::find(computers, "Andromeda Access Terminal", &SessionComputer::name);
    require(terminal != computers.end(), "The inquiry visit could not find the public ARC terminal");
    auto visit = game.prepareConnection({"127.0.0.1", terminal->address}, true, content);
    require(visit.connected(), "The inquiry visit could not dial the public ARC terminal");
    game.commitConnection(visit);
    require(recordedCampaignVisit(beforeVisit) && !game.remotePrincipal(), "The public dial did not record an unauthenticated visit");
    auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(disconnect);
    game.save(storage, content);
    auto saved = prepareSession(storage, content, source.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(beforeVisit), "The admitted inquiry visit changed on reopen");
    game.publish(saved, content);

    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {2, 1});
    const auto messageCount = world.messages.size();
    const auto home = world.findPerson(world.plotAgents.at("opening-lead"))->localHost;
    world.date = deadline.date + 1;
    world.worldNextUpdate = deadline.date;
    auto update = game.prepareWorldUpdate();
    game.commitSecurity(update);
    require(world.plotPhase == PlotScene{2, 1} && world.messages.size() == messageCount + 1 &&
                world.messages.back().sender == "internal@ARC.net" &&
                world.messages.back().subject.key == "hacker-elite:plot.inquiry.arc-visit-subject" &&
                world.messages.back().body.key == "hacker-elite:plot.inquiry.arc-visit-body" &&
                world.messages.back().body.arguments == MessageArguments{{"player", world.profile.registration.name}} &&
                publicServiceKind(content, world, home) == PublicServiceKind::FixedNotice &&
                campaignEvent(world, {2, 2}).date >= world.date + 7 * 86400,
            "The saved visit did not lead to ARC's recruitment message and the closed home");
    game.save(storage, content);
    const auto closed = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(closed.state()->sameWorld(world), "ARC's visit-only recruitment or the next scene changed on reopen");
}

void checkClosedInquiryHome(const ContentSet &content, const SessionState &candidate, const SessionState &before, std::string_view home) {
    const auto *computer = candidate.findComputer(home);
    const auto *host = candidate.findHost(home);
    const auto *previousComputer = before.findComputer(home);
    const auto *previousHost = before.findHost(home);
    require(computer && host && previousComputer && previousHost && computer->name == previousComputer->name &&
                computer->company == previousComputer->company && host->location == previousHost->location &&
                computer->security == SecurityComputer{16, 0, 1, {}} && computer->siteNotice &&
                computer->siteNotice->body.key == "hacker-elite:plot.inquiry.closed-body" &&
                publicServiceKind(content, candidate, home) == PublicServiceKind::FixedNotice &&
                !computer->layout && !computer->passwordChallenge && !computer->highSecurity &&
                computer->records.entries().empty() && computer->logs && computer->logs->entries().empty() &&
                host->targetable == false && host->files == FileBank{} && host->recentHacks == RecentHacks{} &&
                std::ranges::none_of(candidate.personalMail, [&](const auto &row) { return row.computer == home; }),
            "The inquiry transition did not replace the home in place with fresh banks and a notice");
}

void verifyAct2Transition(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                          const Resources::Reader &reader, FileId copiedManifest) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {2, 1});
    const auto lead = world.plotAgents.at("opening-lead");
    const auto home = world.findPerson(lead)->localHost;
    const auto alias = world.findPerson(lead)->agent->handle;
    const auto *bank = &*world.findHost(home)->files;
    const auto *copied = world.gateway.files.find(copiedManifest);
    require(copied && copied->data == inquiryManifest, "The encrypted manifest changed on reopen");
    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto exact = game.prepareWorldUpdate();
    game.commitSecurity(exact);
    require(world.plotPhase == PlotScene{1, 8} && campaignEvent(world, {2, 1}) == deadline,
            "The inquiry transition ran on the equal-date tick");

    world.date = deadline.date + 1;
    world.worldNextUpdate = deadline.date;
    std::ranges::find(world.hosts, home, &SessionHost::address)->recentHacks = {7, 3, 4};
    const auto checkMail = [&](const SessionState &candidate, std::string_view branch) {
        require(candidate.messages.size() == world.messages.size() + (branch.empty() ? 0 : 1),
                "The inquiry transition published the wrong number of notices");
        if (branch.empty()) return;
        const auto key = "hacker-elite:plot.inquiry.arc-" + std::string(branch);
        const auto &message = candidate.messages.back();
        MessageArguments names{{"player", world.profile.registration.name}};
        if (branch == "cancelled") names.emplace("alias", alias);
        require(message.sender == "internal@ARC.net" && message.subject.key == key + "-subject" &&
                    message.body.key == key + "-body" && message.body.arguments == names,
                "ARC's message did not match the saved inquiry facts");
    };
    const auto dispatch = [&](SessionState &candidate) {
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        (void)runPlotScene(content, candidate, schedule, {2, 1}, {});
        require(candidate.plotPhase == PlotScene{2, 1}, "Act 2 did not advance to its first scene");
        return schedule;
    };
    enum class LeadBinding { Current, LegacyRole, SavedNameOnly, MissingPerson };
    const struct {
        std::string_view branch;
        LeadBinding lead;
    } inputs[] = {
        {"", LeadBinding::Current}, {"visit", LeadBinding::Current},
        {"cancelled", LeadBinding::Current}, {"manifest", LeadBinding::Current},
        {"manifest", LeadBinding::LegacyRole}, {"cancelled", LeadBinding::SavedNameOnly},
        {"manifest", LeadBinding::MissingPerson}, {"cancelled", LeadBinding::MissingPerson},
    };
    for (const auto &[branch, binding] : inputs) {
        auto candidate = world;
        if (binding == LeadBinding::LegacyRole) candidate.plotPersonNames.erase("opening-lead");
        if (binding == LeadBinding::SavedNameOnly || binding == LeadBinding::MissingPerson)
            candidate.plotAgents.erase("opening-lead");
        if (binding == LeadBinding::MissingPerson)
            candidate.findPerson(lead)->name = "Different saved Person name";
        candidate.campaignState.set(baseCampaignOwner, campaignSiteVisitedKey, branch.empty() ? 0 : 1);
        const bool warningCancelled = branch == "cancelled" || branch == "manifest";
        if (warningCancelled)
            candidate.personalMail.back().status = SessionPersonalMail::Status::Cancelled;
        if (branch != "manifest")
            require(candidate.gateway.files.erase(copiedManifest), "Cannot prepare the branch without the manifest");
        if (branch.empty()) {
            auto wrongTitle = inquiryManifest;
            wrongTitle.title = "R7-manifest.dat";
            require(candidate.gateway.files.insert(wrongTitle).has_value(), "Cannot stage the near-match file");
        }
        const auto gatewayBank = candidate.gateway.files;
        SessionRandom random(candidate.randomSeed);
        const auto date = candidate.date + 7 * 86400 + 3600 * scaledCampaignDraw(random, 12);
        const auto sequence = candidate.worldSchedule->nextSequence;
        const auto schedule = dispatch(candidate);
        checkClosedInquiryHome(content, candidate, world, home);
        require(candidate.campaignState.get(baseCampaignOwner, "inquiry-warning-cancelled").has_value() == warningCancelled,
                "Home closure did not preserve the cancellation independently of ARC's reply");
        if (branch == "cancelled" && binding == LeadBinding::MissingPerson) {
            require(candidate.campaignProgramVersion("revelation") == 1.0f && candidate.gateway.files == gatewayBank &&
                        candidate.messages.size() == world.messages.size() + 1 &&
                        candidate.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable" &&
                        candidate.randomSeed == world.randomSeed && schedule.nextSequence == sequence &&
                        schedule.pendingPlots.empty(),
                    "A missing named Agent did not stop the cancellation reply after home closure");
            continue;
        }
        checkMail(candidate, branch);
        const auto next = std::ranges::find(schedule.events, std::optional{PlotScene{2, 2}}, &WorldEvent::plotScene);
        require(candidate.campaignProgramVersion("revelation") == 1.0f && candidate.gateway.files == gatewayBank &&
                    candidate.randomSeed == random.state() && schedule.pendingPlots.empty() && next != schedule.events.end() &&
                    next->date == date && next->sequence == sequence,
                "The inquiry home replacement altered the Player files or skipped the saved version and one-hour draw");
    }

    auto missing = world;
    std::erase_if(missing.companyWorld->computers, [&](const auto &computer) { return computer.address == home; });
    std::erase_if(missing.personalMail, [&](const auto &row) { return row.computer == home; });
    const auto missingQueue = dispatch(missing);
    require(missing.campaignProgramVersion("revelation") == world.campaignProgramVersion("revelation") && missing.randomSeed == world.randomSeed &&
                missing.messages.size() == world.messages.size() + 1 &&
                missing.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable" &&
                missingQueue.pendingPlots.empty(), "A missing home did not stop the Act 2 transition before drawing");

    const auto before = world;
    auto pending = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The inquiry home changed before world publication");
    game.commitSecurity(pending);
    checkClosedInquiryHome(content, world, before, home);
    require(&*world.findHost(home)->files == bank && world.gateway.files == before.gateway.files &&
                world.campaignProgramVersion("revelation") == 1.0f &&
                world.messages.size() == before.messages.size() + 1 &&
                world.messages.back().subject.key == "hacker-elite:plot.inquiry.arc-manifest-subject" &&
                world.worldSchedule->pendingPlots.empty() && campaignEvent(world, {2, 2}).date >= world.date + 7 * 86400,
            "The live transition did not publish the closed home, ARC response and scene 2");
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "The closed home, ARC message or scene 2 deadline changed on reopen");
    auto arcOpening = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    GameSession arc;
    arc.publish(arcOpening, content);
    verifyMaidenFlight(arc, content, reader);
    game.publish(reopened, content);
    verifyAct2Launch(game, content, storage, reader);
}

void verifyInquiryBulletin(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                           const Resources::Reader &reader, SessionState cancelled) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {1, 8});
    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto exact = game.prepareWorldUpdate();
    game.commitSecurity(exact);
    require(world.plotPhase == PlotScene{1, 7} && campaignEvent(world, {1, 8}) == deadline,
            "The inquiry bulletin ran on the equal-date tick");

    world.date = deadline.date + 1;
    world.worldNextUpdate = deadline.date;
    const auto checkStory = [](const SessionState &candidate) {
        const auto matches = std::ranges::count_if(*candidate.news, [&](const auto &story) {
            const auto *headline = std::get_if<SessionText>(&story.headline);
            const auto *details = story.details ? std::get_if<SessionText>(&*story.details) : nullptr;
            return story.type == 0 && story.date == candidate.date && headline && details &&
                headline->key == "hacker-elite:plot.inquiry.warning-headline" &&
                details->key == "hacker-elite:plot.inquiry.warning-details";
        });
        require(matches == 1, "The inquiry bulletin was missing, duplicated or changed");
    };
    const auto checkDispatch = [&](SessionState candidate, bool wasCancelled) {
        candidate.date = campaignEvent(candidate, {1, 8}).date + 1;
        const auto news = candidate.news;
        const auto mail = candidate.personalMail;
        SessionRandom random(candidate.randomSeed);
        const auto date = candidate.date + 3 * 86400 + 3600 * scaledCampaignDraw(random, 12);
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        const auto sequence = schedule.nextSequence;
        (void)runPlotScene(content, candidate, schedule, {1, 8}, {});
        const auto next = std::ranges::find(schedule.events, std::optional{PlotScene{2, 1}}, &WorldEvent::plotScene);
        require(candidate.plotPhase == PlotScene{1, 8} && candidate.randomSeed == random.state() &&
                    candidate.personalMail == mail && schedule.pendingPlots.empty() && next != schedule.events.end() &&
                    next->date == date && next->sequence == sequence,
                "The inquiry bulletin did not preserve the mail queue and draw exactly one Act 2 deadline");
        if (wasCancelled) {
            require(candidate.news == news, "A cancelled warning produced a bulletin");
        } else {
            require(candidate.news->size() == news->size() + 1, "The warning scene changed unrelated news");
            checkStory(candidate);
        }
    };
    checkDispatch(std::move(cancelled), true);
    checkDispatch(world, false);

    const auto before = world;
    auto pending = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The inquiry bulletin published before commit");
    game.commitSecurity(pending);
    checkStory(world);
    require(world.plotPhase == PlotScene{1, 8} && world.worldSchedule->pendingPlots.empty() &&
                campaignEvent(world, {2, 1}).date >= world.date + 3 * 86400,
            "The inquiry bulletin did not preserve the transition to Act 2");
    verifyInquiryVisit(content, reader, world);
    const auto copied = retrieveInquiryManifest(game, content, reader);
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "The inquiry bulletin or Act 2 deadline changed on reopen");
    game.publish(reopened, content);
    verifyAct2Transition(game, content, storage, reader, copied);
}

void verifyInquiryClosureOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                               const SessionState &checkpoint, const std::string &home,
                                               const std::string &otherAddress, std::string_view alias) {
    const auto deadline = campaignEvent(checkpoint, {2, 1}).date;
    const auto cancelled = std::ranges::find_if(checkpoint.personalMail, [&](const SessionPersonalMail &row) {
        return row.computer == home && row.id == 2 && row.status == SessionPersonalMail::Status::Cancelled;
    });
    require(cancelled != checkpoint.personalMail.end() &&
                !checkpoint.campaignState.get(baseCampaignOwner, "inquiry-warning-cancelled") &&
                checkpoint.findComputer(home)->revelationVersion > 0.0f,
            "Closure needs a cancelled warning row and an infected home before the marker is saved");
    const auto checkEffects = [&](const SessionState &published, const SessionState &ordinary, bool) {
        checkClosedInquiryHome(content, published, checkpoint, home);
        const auto *closed = published.findComputer(home);
        const auto *otherComputer = published.findComputer(otherAddress);
        const auto *otherHost = published.findHost(otherAddress);
        require(closed->revelationVersion == 0.0f && !closed->revelationDate && otherComputer && otherHost &&
                    published.plotInfections == ordinary.plotInfections &&
                    *otherComputer == *ordinary.findComputer(otherAddress) && *otherHost == *ordinary.findHost(otherAddress),
                "The tied closure changed the retained infection history or another tracked computer");

        auto expected = ordinary;
        expected.campaignState.set(baseCampaignOwner, "inquiry-warning-cancelled", 1);
        expected.setCampaignProgramVersion("revelation", 1.0f);
        std::erase_if(expected.personalMail, [&](const SessionPersonalMail &row) { return row.computer == home; });
        require(published.campaignState == expected.campaignState && published.campaignPrograms == expected.campaignPrograms &&
                    published.personalMail == expected.personalMail && published.missions == expected.missions &&
                    published.account == expected.account && published.progress == expected.progress &&
                    published.gateway.files == expected.gateway.files && published.links == expected.links &&
                    published.codes == expected.codes && published.plotAgents == expected.plotAgents &&
                    published.plotPersonNames == expected.plotPersonNames &&
                    published.mail->uplinkScore == expected.mail->uplinkScore &&
                    published.mail->neuromancerScore == expected.mail->neuromancerScore,
                "The closure lost the cancellation marker or changed unrelated campaign state");

        auto messages = published.messages;
        const auto isReply = [](const SessionMessage &message) {
            return message.subject.key == "hacker-elite:plot.inquiry.arc-cancelled-subject";
        };
        require(std::ranges::count_if(messages, isReply) == 1, "Closure must publish one cancellation reply");
        const auto notice = std::ranges::find_if(messages, isReply);
        require(notice->date == deadline + 1 && notice->to == "PLAYER" && notice->sender == "internal@ARC.net" &&
                    notice->body.key == "hacker-elite:plot.inquiry.arc-cancelled-body" &&
                    notice->body.arguments == MessageArguments{{"player", checkpoint.profile.registration.name},
                                                               {"alias", std::string(alias)}} &&
                    notice->links.empty() && notice->codes.empty() && !notice->attachment,
                "The tied closure lost ARC's cancellation reply or attached unexpected grants");
        // Ordinary messages delivered after the closure carry IDs one higher.
        const auto next = messages.erase(notice);
        for (auto message = next; message != messages.end(); ++message)
            --message->id;
        require(messages == ordinary.messages && published.mail->nextMessageId == ordinary.mail->nextMessageId + 1,
                "The tied closure changed unrelated mail");
    };
    verifyBulletinOrdinaryNotifications(content, reader, checkpoint, deadline,
        {{2, 1}, PlotScene{2, 2}, "inquiry-home-closure", {}, 7, 12}, checkEffects);
}

enum class InquiryReplay { Full, WarningTies, ClosureTies, LaunchTies, CounterofferTies };

void verifyInquiryCancellation(const ContentSet &content, const Resources::Reader &reader, const SessionState &source,
                               InquiryReplay replay = InquiryReplay::Full) {
    const auto storage = saveCampaignBranch(content, source, "inquiry-cancellation");
    auto opening = prepareSession(storage, content, source.profile, {}, {}, nullptr, reader);
    require(opening.state()->sameWorld(source), "The cancellation branch changed the saved inquiry");
    GameSession game;
    game.publish(opening, content);
    const auto home = authenticateInquiryHome(game, content);
    auto &active = *game.state();
    const auto original = active.personalMail;
    auto expected = original;
    const auto warning = std::ranges::find_if(expected, [&](const auto &row) {
        return row.computer == home && row.id == 2 && row.pending();
    });
    require(warning != expected.end() && warning->subject.key == "hacker-elite:plot.inquiry.alert-subject",
            "The lead Agent's warning was unavailable for cancellation");
    warning->status = SessionPersonalMail::Status::Cancelled;
    auto cancel = game.preparePersonalMailCancel(warning->id);
    require(cancel.state().personalMail == expected && active.personalMail == original,
            "Mail Settings did not stage only the selected warning cancellation");
    game.commitPersonalMailCancel(cancel);
    require(active.personalMail == expected, "Mail Settings did not commit the selected warning cancellation");
    auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(disconnect);
    game.save(storage, content);
    auto saved = prepareSession(storage, content, active.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(active), "The warning cancellation changed on reopen");
    game.publish(saved, content);

    auto &world = *game.state();
    const auto lead = world.plotAgents.at("opening-lead");
    const auto alias = world.findPerson(lead)->agent->handle;
    const auto messages = world.messages;
    const auto links = world.links;
    const auto codes = world.codes;
    const auto headlines = world.news;
    const auto advance = [&](PlotScene scene) {
        const auto deadline = campaignEvent(world, scene);
        world.date = deadline.date + 1;
        world.worldNextUpdate = deadline.date;
        auto update = game.prepareWorldUpdate();
        game.commitSecurity(update);
        require(world.plotPhase == scene, "The cancelled inquiry did not reach its saved scene");
    };
    advance({1, 7});
    require(world.messages == messages && world.links == links && world.codes == codes && world.personalMail == expected,
            "The cancelled warning still delivered mail or access grants");
    advance({1, 8});
    require(world.news == headlines && world.messages == messages && world.personalMail == expected,
            "The cancelled warning still produced a bulletin or changed the mail queue");
    require(std::ranges::none_of(world.gateway.files.entries(), [](const auto &file) {
                return file && file->data.title == inquiryManifest.title;
            }), "The cancellation branch needs an empty manifest result");
    if (replay == InquiryReplay::LaunchTies || replay == InquiryReplay::CounterofferTies) {
        advance({2, 1});
        if (replay == InquiryReplay::LaunchTies)
            verifyAct2LaunchOrdinaryNotifications(content, reader, world);
        else
            verifyMaidenFlight(game, content, reader, true);
        return;
    }

    auto &computers = world.companyWorld->computers;
    auto infectedHome = std::ranges::find(computers, home, &SessionComputer::address);
    const auto other = std::ranges::find_if(computers, [&](const auto &computer) {
        return computer.address != home && computer.running && computer.security.type == 2 &&
            computer.revelationVersion == 0.0f;
    });
    require(infectedHome != computers.end() && other != computers.end(), "The closure fixture needs two infection targets");
    const auto otherAddress = other->address;
    for (auto target : {infectedHome, other}) {
        target->revelationVersion = 1.0f;
        target->revelationDate = world.date;
    }
    const std::vector tracked{home, otherAddress};
    world.plotInfections = tracked;
    verifyInquiryClosureOrdinaryNotifications(content, reader, world, home, otherAddress, alias);
    if (replay == InquiryReplay::ClosureTies)
        return;
    advance({2, 1});
    require(world.messages.size() == messages.size() + 1 && world.messages.back().sender == "internal@ARC.net" &&
                world.messages.back().subject.key == "hacker-elite:plot.inquiry.arc-cancelled-subject" &&
                world.messages.back().body.arguments == MessageArguments{{"player", world.profile.registration.name}, {"alias", alias}} &&
                std::ranges::none_of(world.personalMail, [&](const auto &row) { return row.computer == home; }) &&
                publicServiceKind(content, world, home) == PublicServiceKind::FixedNotice &&
                campaignEvent(world, {2, 2}).date >= world.date + 7 * 86400,
            "The cancelled inquiry did not publish ARC's alternate reply and close the home");
    require(world.findComputer(home)->revelationVersion == 0.0f && !world.findComputer(home)->revelationDate &&
                world.findComputer(otherAddress)->revelationVersion == 1.0f && world.plotInfections == tracked,
            "Closing an infected home changed address order or left infection on the replacement");
    game.save(storage, content);
    const auto closed = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(closed.state()->sameWorld(world), "The cancelled inquiry's closed home or reply changed on reopen");

    auto reinfected = *closed.state();
    const FileData faith{"Faith", 2, 3, 0, 0, 2.0f, 10};
    const FileData revelation{"Revelation", 2, 3, 0, 0, 2.0f, 10};
    SessionRandom faithDraw(reinfected.randomSeed);
    (void)faithDraw.draw(0, 99);
    require(runPlotProgram(content, reinfected, home, faith, {}).ran &&
                reinfected.randomSeed == faithDraw.state() && reinfected.plotInfections == tracked,
            "Running Faith on a clean tracked home did not follow the clean-target draw");
    require(runPlotProgram(content, reinfected, otherAddress, faith, {}).ran &&
                reinfected.plotInfections == std::vector{home},
            "Disinfecting the other site dropped the clean home row");
    require(runPlotProgram(content, reinfected, home, revelation, {}).launchAttempted &&
                reinfected.findComputer(home)->revelationVersion == 2.0f &&
                reinfected.plotInfections == std::vector{home, home},
            "Reinfection did not append a second address");
    auto offline = reinfected;
    std::ranges::find(offline.companyWorld->computers, home, &SessionComputer::address)->running = false;
    const auto offlineStorage = saveCampaignBranch(content, offline, "inquiry-offline-notice");
    auto restart = prepareSession(offlineStorage, content, world.profile, {}, {}, nullptr, reader);
    require(restart.state()->sameWorld(offline), "The duplicate tracker rows changed on reopen");
    GameSession recovering;
    recovering.publish(restart, content);
    auto recovery = recovering.prepareSecurityReset();
    recovering.commitSecurity(recovery);
    const auto *recovered = recovering.state()->findComputer(home);
    require(recovered->running && recovered->revelationVersion == 0.0f &&
                recovering.state()->plotInfections == std::vector{home},
            "Restarting the notice did not clear its infection while leaving one adjacent row");

    reinfected = decodeSessionRecord(encodeSessionRecord(reinfected, content), world.profile, content);
    require(runPlotProgram(content, reinfected, home, faith, {}).ran &&
                reinfected.findComputer(home)->revelationVersion == 0.0f &&
                reinfected.plotInfections == std::vector{home},
            "Faith did not clear the reopened infection while leaving one adjacent row");

    auto late = *closed.state();
    require(late.campaignState.get(baseCampaignOwner, "inquiry-warning-cancelled") == 1,
            "The closed home's warning cancellation did not survive reopening");
    const auto launch = campaignEvent(late, {2, 2});
    auto schedule = std::move(*late.worldSchedule);
    late.worldSchedule.reset();
    SessionRandom random(late.randomSeed);
    const auto reportDate = late.date + 3600 * (2 + scaledCampaignDraw(random, 12));
    (void)runPlotScene(content, late, schedule, {1, 7}, {});
    late.worldSchedule = std::move(schedule);
    const auto report = campaignEvent(late, {1, 8});
    require(late.plotPhase == PlotScene{1, 7} && late.randomSeed == random.state() && report.date == reportDate &&
                late.messages == world.messages && late.links == links && late.codes == codes &&
                late.personalMail == world.personalMail,
            "A late warning after home closure delivered mail or skipped its successor");

    late = decodeSessionRecord(encodeSessionRecord(late, content), world.profile, content);
    late.date = report.date + 1;
    const auto closureDate = late.date + 3 * 86400 + 3600 * scaledCampaignDraw(random, 12);
    schedule = std::move(*late.worldSchedule);
    late.worldSchedule.reset();
    (void)schedule.detachDue(late.date);
    (void)runPlotScene(content, late, schedule, {1, 8}, {});
    late.worldSchedule = std::move(schedule);
    require(late.plotPhase == PlotScene{1, 8} && late.randomSeed == random.state() &&
                late.news == headlines && late.messages == world.messages &&
                campaignEvent(late, {2, 1}).date == closureDate && campaignEvent(late, {2, 2}) == launch,
            "A late cancelled bulletin after reopening changed the news or skipped its successor");

    late.date = closureDate + 1;
    late.setCampaignProgramVersion("revelation", 2.0f);
    std::ranges::find(late.hosts, home, &SessionHost::address)->recentHacks = {7, 3, 4};
    const auto renewed = late.date + 7 * 86400 + 3600 * scaledCampaignDraw(random, 12);
    schedule = std::move(*late.worldSchedule);
    late.worldSchedule.reset();
    (void)schedule.detachDue(late.date);
    const auto seq = schedule.nextSequence;
    (void)runPlotScene(content, late, schedule, {2, 1}, {});
    require(late.plotPhase == PlotScene{2, 1} && late.randomSeed == random.state() &&
                late.campaignProgramVersion("revelation") == 1.0f &&
                *late.findComputer(home) == *world.findComputer(home) &&
                *late.findHost(home) == *world.findHost(home) && late.personalMail == world.personalMail,
            "A repeated inquiry closure did not reset the same home and Revelation version");
    require(late.messages.size() == world.messages.size() + 1 &&
                late.messages.back().sender == world.messages.back().sender &&
                late.messages.back().subject == world.messages.back().subject &&
                late.messages.back().body == world.messages.back().body,
            "A repeated inquiry closure did not send the cancellation offer again");
    require(std::ranges::find(schedule.events, launch) != schedule.events.end() &&
                std::ranges::count_if(schedule.events, [&](const auto &event) {
                    return event.plotScene() == PlotScene{2, 2} && event.date == renewed && event.sequence == seq;
                }) == 1,
            "A repeated inquiry closure merged the independent launch deadlines");
    late.worldSchedule = std::move(schedule);
    require(decodeSessionRecord(encodeSessionRecord(late, content), world.profile, content).sameWorld(late),
            "A repeated inquiry closure changed on reopening");
}

void verifyInquiryWarningOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                               const SessionState &checkpoint, const std::string &mainframe) {
    const auto deadline = campaignEvent(checkpoint, {1, 7}).date;
    const auto lead = checkpoint.plotAgents.at("opening-lead");
    const auto &person = *checkpoint.findPerson(lead);
    const auto &alias = person.agent->handle;
    const SessionCode code{mainframe, userIdAccessCode(alias, "relayarchive")};
    const auto warningAtHome = [&](const SessionPersonalMail &row) {
        return row.computer == person.localHost && row.id == 2;
    };
    const auto isWarning = [](const SessionMessage &message) {
        return message.subject.key == "hacker-elite:plot.inquiry.warning-subject";
    };

    for (const bool cancelled : {false, true}) {
        auto branch = checkpoint;
        const auto row = std::ranges::find_if(branch.personalMail, warningAtHome);
        require(row != branch.personalMail.end() && row->status == SessionPersonalMail::Status::Pending &&
                    row->additionalPending == 0,
                "Warning replay needs one pending copy at the lead's home");
        if (cancelled)
            row->retirePending(SessionPersonalMail::Status::Cancelled);
        const auto checkEffects = [&](const SessionState &published, const SessionState &ordinary, bool) {
            auto expectedMail = ordinary.personalMail;
            auto expectedLinks = ordinary.links;
            auto expectedCodes = ordinary.codes;
            auto messages = published.messages;
            require(std::ranges::none_of(ordinary.messages, isWarning) &&
                        std::ranges::count_if(messages, isWarning) == (cancelled ? 0 : 1),
                    "The tied scene lost or duplicated a warning or ignored its cancellation");
            if (!cancelled) {
                const auto notice = std::ranges::find_if(messages, isWarning);
                require(notice->date == deadline + 1 && notice->to == "PLAYER" && notice->sender == "Agent " + alias &&
                            notice->from.key == "hacker-elite:plot.inquiry.warning-sender" &&
                            notice->from.arguments == MessageArguments{{"alias", alias}} &&
                            notice->body.key == "hacker-elite:plot.inquiry.warning-body" &&
                            notice->links == std::vector{mainframe} && notice->codes == std::vector{code} && !notice->attachment,
                        "The tied warning lost its sender, ARC link or lead-derived code");
                const auto pending = std::ranges::find_if(expectedMail, warningAtHome);
                require(pending != expectedMail.end() && pending->pending(), "Ordinary notifications retired the warning row");
                pending->status = SessionPersonalMail::Status::Sent;
                if (std::ranges::find(expectedLinks, mainframe) == expectedLinks.end())
                    expectedLinks.insert(expectedLinks.begin(), mainframe);
                require(std::ranges::find(expectedCodes, mainframe, &SessionCode::address) == expectedCodes.end(),
                        "The warning fixture already has an ARC mainframe code");
                expectedCodes.push_back(code);
                // Messages published after the warning receive the following IDs.
                const auto next = messages.erase(notice);
                for (auto message = next; message != messages.end(); ++message)
                    --message->id;
            }
            require(published.personalMail == expectedMail && published.links == expectedLinks &&
                        published.codes == expectedCodes && messages == ordinary.messages &&
                        published.mail->nextMessageId == ordinary.mail->nextMessageId + (cancelled ? 0u : 1u) &&
                        published.account == ordinary.account && published.progress == ordinary.progress &&
                        published.missions == ordinary.missions && published.plotAgents == ordinary.plotAgents &&
                        published.plotPersonNames == ordinary.plotPersonNames && published.campaignState == ordinary.campaignState,
                    "The warning changed unrelated mail, grants, rewards or campaign state");
        };
        verifyBulletinOrdinaryNotifications(content, reader, std::move(branch), deadline,
            {.scene = {1, 7}, .successor = PlotScene{1, 8},
             .scope = cancelled ? "inquiry-cancelled-delivery" : "inquiry-warning-delivery",
             .newestFirst = {}, .successorDays = 0, .successorHourChoices = 12, .successorHours = 2},
            checkEffects);
    }
}

void verifyInquiryWarning(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                          const Resources::Reader &reader, const std::string &mainframe) {
    auto &world = *game.state();
    verifyInquiryCancellation(content, reader, world);
    const auto deadline = campaignEvent(world, {1, 7});
    const auto lead = world.plotAgents.at("opening-lead");
    const auto home = world.findPerson(lead)->localHost;
    const auto alias = world.findPerson(lead)->agent->handle;
    const SessionCode code{mainframe, userIdAccessCode(alias, "relayarchive")};
    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto exact = game.prepareWorldUpdate();
    game.commitSecurity(exact);
    require(world.plotPhase == PlotScene{1, 5} && campaignEvent(world, {1, 7}) == deadline,
            "The warning scene ran on the equal-date tick");

    world.date = deadline.date + 1;
    world.worldNextUpdate = deadline.date;
    const auto checkWarning = [&](const SessionState &candidate) {
        const auto message = std::ranges::find_if(candidate.messages, [&](const auto &entry) {
            return entry.subject.key == "hacker-elite:plot.inquiry.warning-subject" && entry.date == candidate.date;
        });
        require(message != candidate.messages.end() && message->to == "PLAYER" && message->sender == "Agent " + alias &&
                    message->from.arguments == MessageArguments{{"alias", alias}} &&
                    message->body.key == "hacker-elite:plot.inquiry.warning-body" &&
                    message->links == std::vector{mainframe} && message->codes == std::vector{code} &&
                    std::ranges::find(candidate.links, mainframe) != candidate.links.end() &&
                    std::ranges::find(candidate.codes, code) != candidate.codes.end(),
                "The warning lost its sender, ARC link or lead-derived code");
    };
    const auto runWarning = [&](SessionState &candidate) {
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        (void)runPlotScene(content, candidate, schedule, {1, 7}, {});
        require(candidate.plotPhase == PlotScene{1, 7}, "The warning scene did not advance phase");
        return schedule;
    };
    const auto sequence = world.worldSchedule->nextSequence;
    SessionRandom random(world.randomSeed);
    const auto successor = world.date + 3600 * (2 + scaledCampaignDraw(random, 12));
    auto cancelled = world;
    cancelled.personalMail.back().status = SessionPersonalMail::Status::Cancelled;
    cancelled.plotAgents.erase("opening-lead");
    cancelled.plotPersonNames.erase("opening-lead");
    std::ranges::find(cancelled.companyWorld->computers, mainframe, &SessionComputer::address)->name = "Missing ARC mainframe";
    auto cancelledSave = decodeSessionRecord(encodeSessionRecord(cancelled, content), world.profile, content);
    cancelledSave.worldSchedule = runWarning(cancelledSave);
    const auto cancelledEvent = campaignEvent(cancelledSave, {1, 8});
    require(cancelledSave.worldSchedule->pendingPlots.empty() && cancelledEvent.date == successor && cancelledEvent.sequence == sequence &&
                cancelledSave.randomSeed == random.state() && cancelledSave.personalMail == cancelled.personalMail &&
                cancelledSave.messages == world.messages && cancelledSave.links == world.links && cancelledSave.codes == world.codes,
            "A saved cancellation did not bypass both compatibility checks and schedule scene 8");

    auto direct = world;
    direct.plotAgents.erase("opening-lead");
    direct.worldSchedule = runWarning(direct);
    checkWarning(direct);
    require(campaignEvent(direct, {1, 8}) == cancelledEvent && direct.randomSeed == random.state(),
            "Delivery and cancellation used different successor draws");

    auto withoutMainframe = world;
    std::ranges::find(withoutMainframe.companyWorld->computers, mainframe, &SessionComputer::address)->name = "Missing ARC mainframe";
    const auto unavailable = [](const SessionState &state) {
        return state.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable";
    };
    const auto missingQueue = runWarning(withoutMainframe);
    require(withoutMainframe.messages.size() == world.messages.size() + 1 && unavailable(withoutMainframe) &&
                withoutMainframe.links == world.links && withoutMainframe.codes == world.codes &&
                withoutMainframe.personalMail == world.personalMail && withoutMainframe.randomSeed == world.randomSeed &&
                missingQueue.nextSequence == sequence && missingQueue.pendingPlots.empty(),
            "An unavailable mainframe did not stop delivery before any grant or draw");

    auto withoutHome = world;
    std::erase_if(withoutHome.companyWorld->computers, [&](const auto &computer) { return computer.address == home; });
    std::erase_if(withoutHome.personalMail, [&](const auto &row) { return row.computer == home; });
    const auto missingHomeQueue = runWarning(withoutHome);
    checkWarning(withoutHome);
    require(withoutHome.messages.size() == world.messages.size() + 2 && unavailable(withoutHome) &&
                missingHomeQueue.nextSequence == sequence && missingHomeQueue.pendingPlots.empty() &&
                withoutHome.randomSeed == world.randomSeed,
            "An unavailable home discarded the already delivered warning or scheduled its successor");

    const auto before = world;
    auto pending = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The warning scene published before commit");
    game.commitSecurity(pending);
    checkWarning(world);
    auto expectedMail = before.personalMail;
    expectedMail.back().status = SessionPersonalMail::Status::Sent;
    const auto followUp = campaignEvent(world, {1, 8});
    require(world.plotPhase == PlotScene{1, 7} && world.messages.size() == before.messages.size() + 1 &&
                world.personalMail == expectedMail && world.worldSchedule->pendingPlots.empty() &&
                followUp.date >= world.date + 2 * 3600 && followUp.date <= world.date + 13 * 3600,
            "The live scene failed to mark only the warning sent and schedule scene 8");
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "The warning, grants, sent row or scene 8 deadline changed on reopen");

    auto repeated = *reopened.state();
    ++repeated.date;
    const auto repeatSequence = repeated.worldSchedule->nextSequence;
    SessionRandom repeatRandom(repeated.randomSeed);
    const auto repeatDeadline = repeated.date + 3600 * (2 + scaledCampaignDraw(repeatRandom, 12));
    repeated.worldSchedule = runWarning(repeated);
    checkWarning(repeated);
    require(repeated.messages.size() == world.messages.size() + 1 && repeated.personalMail == world.personalMail &&
                repeated.links == world.links && repeated.codes == world.codes,
            "A repeated warning should add one inbox message and leave the sent outbox and known grants intact");
    const auto &events = repeated.worldSchedule->events;
    const auto next = std::ranges::find(events, repeatSequence, &WorldEvent::sequence);
    require(next != events.end() && next->plotScene() == PlotScene{1, 8} && next->date == repeatDeadline &&
                repeated.randomSeed == repeatRandom.state() && std::ranges::find(events, followUp) != events.end(),
            "A repeated warning did not keep both independently drawn deadlines");
    require(decodeSessionRecord(encodeSessionRecord(repeated, content), repeated.profile, content).sameWorld(repeated),
            "The second warning and its deadline changed on reopen");

    game.publish(reopened, content);
    verifyInquiryBulletin(game, content, storage, reader, std::move(cancelledSave));
}

enum class InquiryInvestigators { LeadAndReserve, LeadOnly };

void verifyInquiryStatusTie(const ContentSet &content, const Resources::Reader &reader,
                            const SessionState &checkpoint, InquiryInvestigators investigators,
                            std::span<const WorldEventKind> notifications = {}) {
    constexpr std::array dispatchOnly{WorldEventKind::NpcMissionDispatch};
    if (notifications.empty()) notifications = dispatchOnly;
    const bool ordinaryBatch = notifications.size() > 1;
    auto fixture = checkpoint;
    const auto lead = fixture.plotAgents.at("opening-lead");
    const auto reserve = fixture.plotAgents.at("opening-runner-up");
    const bool hasReserve = investigators == InquiryInvestigators::LeadAndReserve;
    for (auto &person : fixture.population->people)
        person.targetable = person.id == lead || (hasReserve && person.id == reserve);
    for (auto &company : fixture.companyWorld->companies)
        company.mailboxTargetable = false;
    require(fixture.actorFacts(PersonActor{lead})->status == 0 &&
                fixture.actorFacts(PersonActor{reserve})->status == 0 &&
                fixture.findPerson(lead)->ratings.uplink.value_or(0) > 0 &&
                fixture.findPerson(reserve)->ratings.uplink.value_or(0) > 0,
            "The inquiry tie requires an active lead and runner-up with positive ranks");
    const auto &actors = fixture.actorWorld->order;
    const auto preorder = namePreorder(actors.size(), [&](auto index) { return fixture.actorFacts(actors[index])->name; });
    const auto first = std::ranges::find_if(preorder, [&](auto index) {
        const auto *person = std::get_if<PersonActor>(&actors[index]);
        return person && (person->person == lead || person->person == reserve);
    });
    require(first != preorder.end(), "The inquiry Agents are absent from the person index");
    const auto leadIndex = !hasReserve || std::get<PersonActor>(actors[*first]).person == lead ? 0u : 1u;
    if (!hasReserve) {
        // Administrator replacement accepts a targetable person with zero Uplink rank.
        const auto administrator = std::ranges::find_if(fixture.population->people, [&](const auto &person) {
            return !person.agent && person.ratings.uplink.value_or(0) == 0 &&
                fixture.actorFacts(PersonActor{person.id})->status == 0;
        });
        require(administrator != fixture.population->people.end(), "The inquiry tie requires an eligible administrator");
        administrator->targetable = true;
    }

    const PlotScene loss{1, 5};
    const auto deadline = campaignEvent(fixture, loss).date;
    fixture.date = deadline + 1;
    isolateComputerActivity(fixture);
    bool leadDraw = false;
    for (std::uint32_t seed = 1; seed <= 32 && !leadDraw; ++seed) {
        auto activity = prepareComputerActivity(content, fixture, seed);
        SessionRandom sample(activity.randomSeed());
        if (!activity.requested() && scaledCampaignDraw(sample, hasReserve ? 2 : 1) == leadIndex) {
            fixture.randomSeed = seed;
            leadDraw = true;
        }
    }
    require(leadDraw, "The inquiry tie fixture could not select the lead before retirement");
    auto ordinary = fixture.missions.front();
    require(ordinary.type == 1, "The inquiry tie fixture needs the ordinary theft assignment");
    ordinary.id = static_cast<std::uint32_t>(fixture.missionBoard->nextMissionId++);
    ordinary.npcPriority = true;
    ordinary.paymentStatus = 0;
    fixture.missionBoard->offers = {{ordinary, fixture.date, ordinary.details, 0, 0}};

    auto &queue = *fixture.worldSchedule;
    std::erase_if(queue.events, [&](const auto &event) {
        return isPlotSceneEvent(event) ||
               std::ranges::find(notifications, Test::StartupCampaign::fixtureNotificationKind(event)) != notifications.end();
    });
    queue.pendingPlots.clear();
    if (ordinaryBatch) {
        fixture.loanInterestNext = deadline;
        queue.missionDueEnabled = true;
    }
    for (const bool sceneFirst : {true, false}) {
        auto branch = fixture;
        auto &schedule = *branch.worldSchedule;
        if (sceneFirst) schedule.insertPlotScene(deadline, loss);
        for (const auto kind : notifications) schedule.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
        if (!sceneFirst) schedule.insertPlotScene(deadline, loss);

        const auto branchName = ordinaryBatch ? "inquiry-loss-ordinary-batch" :
            hasReserve ? "inquiry-two-eligible" : "inquiry-one-eligible";
        const auto scenario = std::string(branchName) + (sceneFirst ? "-status-first" : "-dispatch-first");
        const auto storage = saveCampaignBranch(content, branch, scenario);
        auto opened = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opened, content);
        auto &state = *game.state();
        state.bootComplete = true;
        require(state.worldSchedule == schedule, "Reopening reordered the inquiry tie");
        state.date = deadline;
        state.worldNextUpdate = deadline - 1;
        {
            auto equal = game.prepareWorldUpdate();
            require(equal.state().worldSchedule == schedule && equal.state().missionBoard == fixture.missionBoard &&
                        equal.state().actorFacts(PersonActor{lead})->status == 0,
                    "The inquiry or investigator selection ran at equality");
        }
        state.date = deadline + 1;
        state.worldNextUpdate = deadline;
        auto due = game.prepareWorldUpdate();
        const bool expectsBirth = sceneFirst && !hasReserve;
        const auto expectedPeople = fixture.population->people.size() + (expectsBirth ? 1 : 0);
        require(due.state().plotPhase == loss && due.state().actorFacts(PersonActor{lead})->status == 2,
                (scenario + " did not prepare the lead's status change").c_str());
        require(due.state().population->people.size() == expectedPeople,
                (scenario + " prepared " + std::to_string(due.state().population->people.size()) +
                " people, expected " + std::to_string(expectedPeople)).c_str());
        game.commitSecurity(due);
        const auto assigned = std::ranges::find_if(state.npcWorld->people, [&](const auto &person) {
            return std::ranges::find(person.missions, ordinary.id, &SessionMission::id) != person.missions.end();
        });
        require(state.plotPhase == loss && state.actorFacts(PersonActor{lead})->status == 2 &&
                    state.population->people.size() == expectedPeople,
                (scenario + " did not publish the inquiry status and population").c_str());
        require((ordinaryBatch || state.missionBoard->offers.empty()) &&
                    std::ranges::none_of(state.missionBoard->offers, [&](const auto &offer) {
                        return offer.mission.id == ordinary.id;
                    }) && assigned != state.npcWorld->people.end() &&
                    std::ranges::count(assigned->missions, ordinary) == 1,
                (scenario + " did not transfer the offer to one investigator").c_str());
        if (expectsBirth) {
            const auto *investigator = state.findPerson(assigned->person);
            require(investigator && investigator->agent && state.findHost(investigator->localHost) &&
                        !fixture.findPerson(assigned->person) && assigned->status == 0,
                    "The dispatch did not assign an active new Agent with a registered home");
        } else {
            require(assigned->person == (sceneFirst ? reserve : lead),
                    "The dispatch selected the wrong existing Agent at the inquiry deadline");
        }
        const auto verifySuccessors = [&](const SessionState &result) {
            const auto &events = result.worldSchedule->events;
            const auto npc = [&](const auto &event) { return isStatelessPackEvent(event, "hacker-elite", "npc-dispatch"); };
            const auto scene = [&](const auto &event) { return event.plotScene() == PlotScene{1, 7}; };
            require(std::ranges::count_if(events, npc) == 1 && std::ranges::count_if(events, scene) == 1 &&
                        std::ranges::none_of(events, [&](const auto &event) { return event.plotScene() == loss; }),
                    "The inquiry tie did not consume both events and queue both successors");
            const auto &dispatch = *std::ranges::find_if(events, npc);
            const auto &followup = campaignEvent(result, {1, 7});
            const auto delay = followup.date - result.date;
            require(dispatch.date == deadline + 480 * 60 && delay >= 5 * 86400 &&
                        delay <= 5 * 86400 + 11 * 3600 && delay % 3600 == 0,
                    "The inquiry tie queued a successor at the wrong deadline");
            for (const auto kind : notifications) {
                const auto next = std::ranges::find(events, kind, Test::StartupCampaign::fixtureNotificationKind);
                require(next != events.end() && next->date > result.date && next->sequence >= schedule.nextSequence &&
                            std::ranges::count(events, kind, Test::StartupCampaign::fixtureNotificationKind) == 1 &&
                            (sceneFirst ? next->sequence > followup.sequence : next->sequence < followup.sequence),
                        "Inquiry notification successor missing or out of insertion order");
            }
        };
        verifySuccessors(state);
        game.save(storage, content);
        auto reopened = prepareSession(storage, content, state.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(state) && reopened.state()->generation == state.generation,
                "Reopening lost the inquiry status or investigator assignment");
        verifySuccessors(*reopened.state());
    }
}

void verifyInquiryLoss(GameSession &game, const ContentSet &content, const SessionStorage &storage,
                       const Resources::Reader &reader, const std::string &mainframe, InquiryReplay replay) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {1, 5});
    const auto lead = world.plotAgents.at("opening-lead");
    const auto home = world.findPerson(lead)->localHost;
    const auto alias = world.findPerson(lead)->agent->handle;
    const auto bank = *world.findHost(home)->files;
    const auto logCount = world.findComputer(mainframe)->logs->entries().size();
    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto exact = game.prepareWorldUpdate();
    game.commitSecurity(exact);
    require(world.plotPhase == PlotScene{1, 4} && campaignEvent(world, {1, 5}) == deadline,
            "The loss scene ran on the equal-date tick");

    world.date = deadline.date + 1;
    world.worldNextUpdate = deadline.date;
    const auto checkLog = [&](const SessionState &state) {
        const auto &entries = state.findComputer(mainframe)->logs->entries();
        require(entries.size() > logCount + 1, "The lead left no route logs for the ARC mainframe");
        const auto &pair = entries.back();
        require(pair.visible && pair.visible == pair.original && pair.visible->date == state.date &&
                    pair.visible->type == 1 && pair.visible->suspicious == 0 && pair.visible->owner == "unknown" &&
                    pair.visible->source == "unknown" && pair.visible->data[0] == "Copied file r7-manifest.dat" &&
                    !pair.visible->data[1] && !pair.visible->data[2],
                "The lead's separate copy log lost its metadata or paired original");
        require(state.findPerson(lead)->connection == SessionActorConnection{0, 0, {home}},
                "The scripted connection did not restore the lead's local route");
    };

    auto withoutHome = world;
    auto &computers = withoutHome.companyWorld->computers;
    std::ranges::find(computers, home, &SessionComputer::address)->layout.reset();
    auto schedule = std::move(*withoutHome.worldSchedule);
    withoutHome.worldSchedule.reset();
    (void)schedule.detachDue(withoutHome.date);
    const auto sequence = schedule.nextSequence;
    (void)runPlotScene(content, withoutHome, schedule, {1, 5}, {});
    checkLog(withoutHome);
    require(withoutHome.plotPhase == PlotScene{1, 5} && withoutHome.randomSeed != world.randomSeed &&
                withoutHome.actorFacts(PersonActor{lead})->status == world.actorFacts(PersonActor{lead})->status &&
                withoutHome.findHost(home)->files == bank && withoutHome.personalMail == world.personalMail &&
                withoutHome.news == world.news && schedule.nextSequence == sequence && schedule.pendingPlots.empty() &&
                withoutHome.messages.size() == world.messages.size() + 1 &&
                withoutHome.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable",
            "The missing home altered the effects before or after its compatibility check");

    const auto before = world;
    auto pending = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The loss scene published before commit");
    game.commitSecurity(pending);
    checkLog(world);
    require(world.plotPhase == PlotScene{1, 5} && world.actorFacts(PersonActor{lead})->status == 2 &&
                world.news->size() == before.news->size() + 1 && world.route == before.route,
            "The loss scene failed to publish the lead's status and bulletin or changed the Player route");
    const auto &story = world.news->front();
    require(story.type == 0 && story.date == world.date && story.details &&
                std::get<SessionText>(story.headline).key == "hacker-elite:plot.inquiry.loss-headline" &&
                std::get<SessionText>(*story.details).arguments == MessageArguments{{"alias", alias}},
            "The loss bulletin omitted the saved alias");
    const auto &publishedBank = *world.findHost(home)->files;
    const auto *manifest = publishedBank.find(bank.nextId());
    require(publishedBank.memory().size() == bank.memory().size() + 5 && manifest &&
                manifest->data == inquiryManifest,
            "The lead's home did not receive the encrypted manifest in a five-unit expansion");
    const auto &mail = world.personalMail;
    require(mail.size() == before.personalMail.size() + 2 &&
                mail[mail.size() - 2].computer == home && mail[mail.size() - 2].id == 1 &&
                mail[mail.size() - 2].pending() && mail[mail.size() - 2].subject.key == "hacker-elite:plot.inquiry.handover-subject" &&
                mail.back().computer == home && mail.back().id == 2 && mail.back().pending() &&
                mail.back().subject.key == "hacker-elite:plot.inquiry.alert-subject",
            "The loss scene omitted either pending message from the saved personal computer");
    const auto earliest = world.date + 5 * 86400;
    const auto followUp = campaignEvent(world, {1, 7});
    require(world.worldSchedule->pendingPlots.empty() && followUp.date >= earliest && followUp.date <= earliest + 11 * 3600 &&
                (followUp.date - earliest) % 3600 == 0,
            "The loss scene did not save the five-day deadline for scene 7");

    const auto dispatchLoss = [&](SessionState &state) {
        auto events = std::move(*state.worldSchedule);
        state.worldSchedule.reset();
        (void)events.detachDue(state.date);
        (void)runPlotScene(content, state, events, {1, 5}, {});
        state.worldSchedule = std::move(events);
    };
    auto roomy = before;
    dispatchLoss(roomy);
    auto full = before;
    FileBank fullBank(FileBank::maxFiles);
    for (std::size_t index = 0; index < FileBank::maxFiles; ++index)
        require(fullBank.insert({"Stored data", 1, 1, 0, 0, 1.0f, 0}).has_value(),
                "Could not fill the Agent's file table");
    std::ranges::find(full.hosts, home, &SessionHost::address)->files = fullBank;
    dispatchLoss(full);
    checkLog(full);
    fullBank.grow(FileBank::maxFiles + 5);
    require(full.findHost(home)->files == fullBank, "Rejected deposit changed entries or discarded bank growth");
    require(full.personalMail == roomy.personalMail && full.personalMail.size() == before.personalMail.size() + 2 &&
                full.actorFacts(PersonActor{lead})->status == 2 && full.news == roomy.news,
            "Rejected deposit prevented the loss scene from publishing mail, status or news");
    require(campaignEvent(full, {1, 7}) == campaignEvent(roomy, {1, 7}) && full.randomSeed == roomy.randomSeed,
            "Rejected deposit changed the warning deadline or the final RNG");
    require(decodeSessionRecord(encodeSessionRecord(full, content), full.profile, content).sameWorld(full),
            "The loss scene with a rejected deposit changed on reopen");

    auto repeated = world;
    repeated.plotAgents.erase("opening-lead");
    ++repeated.date;
    auto repeatedQueue = std::move(*repeated.worldSchedule);
    repeated.worldSchedule.reset();
    (void)runPlotScene(content, repeated, repeatedQueue, {1, 5}, {});
    repeated.worldSchedule = std::move(repeatedQueue);
    checkLog(repeated);
    const auto &repeatedBank = *repeated.findHost(home)->files;
    const auto *retainedManifest = repeatedBank.find(manifest->id);
    const auto *secondManifest = repeatedBank.find(publishedBank.nextId());
    require(repeatedBank.memory().size() == publishedBank.memory().size() + 5 &&
                retainedManifest && retainedManifest->data == inquiryManifest && secondManifest && secondManifest->data == inquiryManifest &&
                repeated.news->size() == world.news->size() + 1 && repeated.personalMail.size() == mail.size() &&
                repeated.personalMail[mail.size() - 2].additionalPending == 1 && repeated.personalMail.back().additionalPending == 1 &&
                std::ranges::count(repeated.worldSchedule->events, std::optional{PlotScene{1, 7}}, &WorldEvent::plotScene) == 2 &&
                std::ranges::find(repeated.worldSchedule->events, followUp) != repeated.worldSchedule->events.end(),
            "The repeated loss did not retain both mail copies, manifests and warning deadlines");

    using MailStatus = SessionPersonalMail::Status;
    const auto reopen = [&](const SessionState &state) {
        return decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content);
    };
    auto savedPair = reopen(repeated);
    require(savedPair.sameWorld(repeated), "Repeated loss state changed on reopen");
    for (const bool cancel : {false, true}) {
        auto warnings = savedPair;
        if (cancel) warnings.personalMail.back().retirePending(MailStatus::Cancelled);
        warnings = reopen(warnings);
        auto pending = std::move(*warnings.worldSchedule);
        warnings.worldSchedule.reset();
        for (int i = 0; i < 2; ++i) {
            const auto due = std::ranges::find(pending.events, std::optional{PlotScene{1, 7}}, &WorldEvent::plotScene);
            require(due != pending.events.end(), "The second loss warning was lost");
            warnings.date = due->date + 1;
            pending.events.erase(due);
            (void)runPlotScene(content, warnings, pending, {1, 7}, {});
            const auto &warning = warnings.personalMail.back();
            require(warning.status == (cancel ? MailStatus::Cancelled : MailStatus::Sent) &&
                        warning.pending() == (cancel || i == 0) &&
                        warnings.messages.size() == savedPair.messages.size() + (cancel ? 0 : i + 1),
                    "Repeated warning delivery lost a mail copy or ignored a saved cancellation");
            warnings.worldSchedule = std::move(pending);
            auto restored = reopen(warnings);
            require(restored.sameWorld(warnings), "Repeated warning state changed on reopen");
            pending = std::move(*restored.worldSchedule);
            restored.worldSchedule.reset();
            warnings = std::move(restored);
        }
        require(std::ranges::count(pending.events, std::optional{PlotScene{1, 8}}, &WorldEvent::plotScene) == 2,
                "Repeated warnings did not add both bulletin deadlines");
    }

    for (const bool cancel : {false, true}) {
        auto rebound = world;
        if (cancel) rebound.personalMail.back().retirePending(MailStatus::Cancelled);
        auto queue = std::move(*rebound.worldSchedule);
        rebound.worldSchedule.reset();
        (void)runPlotScene(content, rebound, queue, {1, 2}, {});
        const auto currentLead = rebound.plotAgents.at("opening-lead");
        const auto &currentAgent = *rebound.findPerson(currentLead);
        const auto currentHome = currentAgent.localHost;
        const auto currentAlias = currentAgent.agent->handle;
        require(currentLead != lead && currentHome != home, "The repeated inquiry did not replace the lead");
        (void)runPlotScene(content, rebound, queue, {1, 5}, {});
        rebound.worldSchedule = std::move(queue);
        rebound = reopen(rebound);
        queue = std::move(*rebound.worldSchedule);
        rebound.worldSchedule.reset();
        const auto warningAt = [&](std::string_view address) -> const SessionPersonalMail & {
            const auto found = std::ranges::find_if(rebound.personalMail, [&](const auto &row) {
                return row.computer == address && row.id == 2;
            });
            require(found != rebound.personalMail.end(), "A warning row was lost during lead replacement");
            return *found;
        };
        require(warningAt(currentHome).pending(), "The replacement lead's home has no pending warning");
        const auto beforeDelivery = rebound.messages.size();
        for (int i = 0; i < 2; ++i) {
            const auto due = std::ranges::find(queue.events, std::optional{PlotScene{1, 7}}, &WorldEvent::plotScene);
            require(due != queue.events.end(), "A warning deadline was lost during lead replacement");
            rebound.date = due->date + 1;
            queue.events.erase(due);
            (void)runPlotScene(content, rebound, queue, {1, 7}, {});
            require(warningAt(home).status == (cancel ? MailStatus::Cancelled : MailStatus::Pending) &&
                        warningAt(currentHome).status == (cancel ? MailStatus::Pending : MailStatus::Sent) &&
                        rebound.messages.size() == beforeDelivery + (cancel ? 0 : i + 1),
                    "A warning used the former lead's row or missed the former lead's cancellation");
            if (!cancel) {
                const auto &message = rebound.messages.back();
                const SessionCode currentCode{mainframe, userIdAccessCode(currentAlias, "relayarchive")};
                require(message.sender == "Agent " + currentAlias && message.codes == std::vector{currentCode},
                        "A warning kept the former lead's sender or access code");
            }
        }
        const auto bulletins = rebound.news->size();
        (void)runPlotScene(content, rebound, queue, {1, 8}, {});
        require(rebound.news->size() == bulletins + (cancel ? 0 : 1),
                "The bulletin ignored the warning cancellation at the former lead's home");
    }

    game.save(storage, content);
    auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "The lead's connection, manifest, mail or deadline changed on reopen");
    game.publish(reopened, content);
    if (replay == InquiryReplay::ClosureTies || replay == InquiryReplay::LaunchTies ||
        replay == InquiryReplay::CounterofferTies) {
        verifyInquiryCancellation(content, reader, *game.state(), replay);
        return;
    }
    verifyInquiryWarningOrdinaryNotifications(content, reader, *game.state(), mainframe);
    if (replay == InquiryReplay::Full)
        verifyInquiryWarning(game, content, storage, reader, mainframe);
}

enum class StartupScope { Full, AuthoredLan, InitialMissionRules, OpeningCampaignRule, Campaign, DirectoryTie, DirectoryAssignmentNotifications, DirectoryRetirementNotifications, InquiryTie, QueuedOpeningNotifications, OpeningInquiryNotifications, InquiryWarningNotifications, InquiryClosureNotifications, Act2ArunmorLaunchNotifications, Act2CounterofferNotifications, Act1InquiryReportNotifications, Act3IncidentNotifications, Act3VersionReportNotifications, Act3FindingsNotifications,
                          Act3InvestigationNotifications, Act4TracerNotifications, Act4DarwinNotifications, Act4JuryNotifications,
                          Act4InfiltrationNotifications, Act4ShinyHammerNotifications, Act4ResultNotifications, Act5LaunchWarningNotifications, Act5OutbreakReportNotifications,
                          Act5CloseWindowNotifications, Act6InvestigationNotifications,
                          ArcLaunchNotifications, ArcEndingTie,
                          GrandTourJourney, GrandTourResume, CounterAttackResume };

void verifyInquiryNotificationTies(const ContentSet &content, const Resources::Reader &reader,
                                   const SessionState &checkpoint, const std::string &mainframe,
                                   std::span<const WorldEventKind> kinds) {
    const PlotScene response{1, 4};
    constexpr auto day = 86400;
    const auto deadline = campaignEvent(checkpoint, response).date;
    const SessionNews agedStory{deadline - 31 * day, 0, "", "", std::string("Aged opening report")};
    const AccessLog agedLog{deadline - 41 * day, mainframe, "Old visit", 1, 0, {}};
    const AccessLog retainedLog{deadline, mainframe, "Recent visit", 1, 0, {}};
    auto fixture = checkpoint;
    fixture.date = deadline + 1;
    isolateComputerActivity(fixture);
    fixture.news = std::vector{agedStory};
    const auto target = std::ranges::find(fixture.companyWorld->computers, mainframe, &SessionComputer::address);
    require(target != fixture.companyWorld->computers.end(), "Missing mainframe in the housekeeping fixture");
    target->logs = AccessLogBank::restore({{agedLog, agedLog}, {retainedLog, retainedLog}});
    auto &queue = *fixture.worldSchedule;
    std::erase_if(queue.events, [&](const auto &event) {
        return isPlotSceneEvent(event) || std::ranges::find(kinds, Test::StartupCampaign::fixtureNotificationKind(event)) != kinds.end();
    });
    queue.pendingPlots.clear();
    if (std::ranges::find(kinds, WorldEventKind::LoanInterest) != kinds.end()) fixture.loanInterestNext = deadline;
    if (std::ranges::find(kinds, WorldEventKind::MissionDueCheck) != kinds.end()) queue.missionDueEnabled = true;

    const bool housekeepingOnly = kinds.size() == 1;
    std::optional<AccessLogBank> firstLogs;
    for (const bool sceneFirst : {true, false}) {
        auto branch = fixture;
        auto &schedule = *branch.worldSchedule;
        if (sceneFirst) schedule.insertPlotScene(deadline, response);
        for (auto kind : kinds) schedule.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
        if (!sceneFirst) schedule.insertPlotScene(deadline, response);
        const auto storage = saveCampaignBranch(content, branch,
            housekeepingOnly ? (sceneFirst ? "inquiry-before-housekeeping" : "housekeeping-before-inquiry") :
                               (sceneFirst ? "inquiry-before-batch" : "batch-before-inquiry"));
        auto opened = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opened, content);
        auto &state = *game.state();
        state.bootComplete = true;
        require(state.worldSchedule == schedule, "Reopening reordered the tied inquiry and housekeeping callbacks");
        state.date = deadline;
        state.worldNextUpdate = deadline - 1;
        {
            auto equal = game.prepareWorldUpdate();
            require(equal.state().worldSchedule == schedule && equal.state().news == fixture.news &&
                        equal.state().findComputer(mainframe)->logs == target->logs,
                    "The inquiry or housekeeping changed news or logs at equality");
        }
        state.date = deadline + 1;
        state.worldNextUpdate = deadline;
        auto due = game.prepareWorldUpdate();
        game.commitSecurity(due);
        const auto &news = *state.news;
        const auto *headline = news.empty() ? nullptr : std::get_if<SessionText>(&news.front().headline);
        require(headline && headline->key == "hacker-elite:plot.inquiry.response-headline" &&
                    news.size() == (sceneFirst ? 1 : 2) && (sceneFirst || news.back() == agedStory),
                "Housekeeping did not apply the first-story rule to the current bulletin order");
        const auto &logs = *state.findComputer(mainframe)->logs;
        const auto &entries = logs.entries();
        require(entries.size() == 4 && entries.front() == AccessLogPair{retainedLog, retainedLog} &&
                    std::ranges::all_of(entries | std::views::drop(1), [&](const auto &pair) {
                        return pair.visible && pair.visible == pair.original && pair.visible->date == state.date;
                    }),
                "The tied callbacks lost the retained log or one of the three new pairs");
        if (housekeepingOnly && firstLogs)
            require(logs == *firstLogs, "The two callback orders produced different paired logs");
        else if (housekeepingOnly)
            firstLogs = logs;
        require(state.plotPhase == response && state.campaignProgramVersion("revelation") == 0.7f &&
                    campaignEvent(state, {1, 5}).date >= state.date + 7 * day &&
                    Test::firstScheduledDeadline(*state.worldSchedule, WorldEventKind::OfferExpiry) == deadline + 7 * day,
                "The tied callbacks lost the inquiry response or a successor");
        const auto successor = campaignEvent(state, {1, 5});
        const auto &events = state.worldSchedule->events;
        for (auto kind : kinds) {
            const auto event = std::ranges::find(events, kind, Test::StartupCampaign::fixtureNotificationKind);
            if (event == events.end() || std::ranges::count(events, kind, Test::StartupCampaign::fixtureNotificationKind) != 1 ||
                event->date <= state.date || event->sequence < schedule.nextSequence ||
                (sceneFirst ? event->sequence <= successor.sequence : event->sequence >= successor.sequence))
                throw std::runtime_error("The inquiry lost or reordered its successor against " +
                                         std::string(worldEventKindName(kind)));
        }
        game.save(storage, content);
        auto reopened = prepareSession(storage, content, state.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(state), "Reopening lost the saved news and log results of the tie");
    }
}

void verifyInquiryLogs(GameSession &game, const ContentSet &content,
                       const SessionStorage &storage, const Resources::Reader &reader,
                       StartupScope scope) {
    auto &world = *game.state();
    const auto deadline = campaignEvent(world, {1, 4});
    const auto &computers = world.companyWorld->computers;
    const auto target = std::ranges::find(computers, "ARC Central Mainframe", &SessionComputer::name);
    require(target != computers.end() && target->logs, "The generated ARC mainframe lacks a log bank");
    const auto address = target->address;
    constexpr std::array housekeeping{WorldEventKind::OfferExpiry};
    verifyInquiryNotificationTies(content, reader, world, address, housekeeping);
    verifyInquiryNotificationTies(content, reader, world, address, Test::StartupCampaign::ordinaryNotificationKinds);
    const auto roles = world.plotAgents;
    const auto lead = world.findPerson(roles.at("opening-lead"))->agent->handle;
    const auto runner = world.findPerson(roles.at("opening-runner-up"))->agent->handle;
    const auto previousVersion = world.campaignProgramVersion("revelation");
    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto atDeadline = game.prepareWorldUpdate();
    game.commitSecurity(atDeadline);
    require(world.plotPhase == PlotScene{1, 3} && campaignEvent(world, {1, 4}) == deadline &&
                world.campaignProgramVersion("revelation") == previousVersion,
            "The inquiry log scene ran on the equal-date tick");

    world.date = deadline.date + 1;
    world.worldNextUpdate = deadline.date;
    const auto bank = *world.findComputer(address)->logs;
    constexpr std::array details{"Deleted file r7-engine.dat", "Deleted file r7-samples.dat", "Deleted file r7-notes.dat"};
    const auto checkLog = [&](const AccessLogPair &pair, std::size_t index) {
        require(pair.visible && pair.visible == pair.original && pair.visible->date == world.date &&
                    pair.visible->owner == " " && pair.visible->type == 1 && pair.visible->suspicious == 0 &&
                    pair.visible->data[0] == details[index] && !pair.visible->data[1] && !pair.visible->data[2],
                "The inquiry log lost its date, metadata, order or paired original");
    };
    enum class SceneInput { SavedNamesOnly, MissingLead, MissingRunner, MissingBank };
    const auto checkScene = [&](SceneInput input) {
        auto candidate = world;
        if (input == SceneInput::SavedNamesOnly) candidate.plotAgents.clear();
        if (input == SceneInput::MissingLead || input == SceneInput::MissingRunner) {
            const auto role = input == SceneInput::MissingLead ? "opening-lead" : "opening-runner-up";
            candidate.plotAgents.erase(role);
            candidate.plotPersonNames.erase(role);
        }
        if (input == SceneInput::MissingBank)
            std::ranges::find(candidate.companyWorld->computers, address, &SessionComputer::address)->logs.reset();
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        const auto sequence = schedule.nextSequence;
        (void)runPlotScene(content, candidate, schedule, {1, 4}, {});
        require(candidate.plotPhase == PlotScene{1, 4}, "The inquiry log scene did not advance its phase");
        const auto version = input == SceneInput::MissingLead || input == SceneInput::MissingRunner
            ? previousVersion : std::optional{0.7f};
        require(candidate.campaignProgramVersion("revelation") == version,
                "The inquiry response stored the wrong Revelation version");
        if (input != SceneInput::SavedNamesOnly) {
            require(candidate.randomSeed == world.randomSeed && schedule.nextSequence == sequence &&
                        schedule.pendingPlots.empty() && candidate.messages.size() == world.messages.size() + 1 &&
                        candidate.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable" &&
                        candidate.news->size() == world.news->size() + (input == SceneInput::MissingBank ? 1 : 0),
                    "The inquiry log scene did not preserve the native compatibility-check order");
            if (input == SceneInput::MissingBank) {
                candidate.worldSchedule = std::move(schedule);
                const auto restored = decodeSessionRecord(encodeSessionRecord(candidate, content), candidate.profile, content);
                require(restored.sameWorld(candidate), "The inquiry response with an absent log bank changed on reload");
            }
            return;
        }

        const auto &story = candidate.news->front();
        require(candidate.news->size() == world.news->size() + 1 && story.details &&
                    std::get<SessionText>(*story.details).arguments == MessageArguments{{"lead", lead}, {"runner", runner}},
                "The inquiry log scene lost the saved names' aliases");
        const auto locations = namePreorder(world.hosts.size(), [&](auto index) -> std::string_view {
            return world.hosts[index].address;
        });
        SessionRandom random(world.randomSeed);
        const auto &entries = candidate.findComputer(address)->logs->entries();
        require(entries.size() == bank.entries().size() + details.size() &&
                    std::ranges::equal(entries.begin(), entries.begin() + bank.entries().size(),
                                       bank.entries().begin(), bank.entries().end()),
                "The scene overwrote existing log entries or failed to append three new ones");
        for (std::size_t i = 0; i < details.size(); ++i) {
            const auto &entry = entries[bank.entries().size() + i];
            checkLog(entry, i);
            const auto location = scaledCampaignDraw(random, locations.size());
            require(entry.visible->source == world.hosts[locations[location]].address,
                    "The scene did not use the expected location draw");
        }
        const auto date = world.date + 7 * 86400 + 3600 * scaledCampaignDraw(random, 12);
        const auto next = std::ranges::find(schedule.events, std::optional{PlotScene{1, 5}}, &WorldEvent::plotScene);
        require(candidate.randomSeed == random.state() && schedule.pendingPlots.empty() &&
                    next != schedule.events.end() && next->date == date && next->sequence == sequence,
                "The inquiry log scene did not draw its successor hour after all three sources");
    };
    checkScene(SceneInput::MissingLead);
    checkScene(SceneInput::MissingRunner);
    checkScene(SceneInput::MissingBank);
    checkScene(SceneInput::SavedNamesOnly);

    const auto before = world;
    auto pending = game.prepareWorldUpdate();
    require(world.sameWorld(before), "The inquiry log scene published before commit");
    game.commitSecurity(pending);
    require(world.plotPhase == PlotScene{1, 4} && world.plotAgents == roles &&
                world.campaignProgramVersion("revelation") == 0.7f &&
                world.news->size() == before.news->size() + 1 &&
                world.worldSchedule->pendingPlots.empty() && campaignEvent(world, {1, 5}).date >= world.date + 7 * 86400,
            "The reopened inquiry did not publish its bulletin and save scene 5");
    const auto &story = world.news->front();
    require(story.type == 0 && story.date == world.date && story.details &&
                std::get<SessionText>(story.headline).key == "hacker-elite:plot.inquiry.response-headline" &&
                std::get<SessionText>(*story.details).arguments == MessageArguments{{"lead", lead}, {"runner", runner}},
            "The inquiry bulletin lost the two saved aliases");
    const auto &published = world.findComputer(address)->logs->entries();
    require(published.size() >= bank.entries().size() + details.size(), "The live scene omitted a deletion log");
    for (std::size_t i = 0; i < details.size(); ++i)
        checkLog(published[published.size() - details.size() + i], i);
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "The inquiry bulletin, logs or successor changed on reopen");
    game.publish(reopened, content);
    verifyInquiryStatusTie(content, reader, *game.state(), InquiryInvestigators::LeadAndReserve);
    verifyInquiryStatusTie(content, reader, *game.state(), InquiryInvestigators::LeadOnly);
    verifyInquiryStatusTie(content, reader, *game.state(), InquiryInvestigators::LeadOnly,
                           Test::StartupCampaign::ordinaryNotificationKinds);
    if (scope != StartupScope::InquiryTie) {
        const auto replay = scope == StartupScope::Act2CounterofferNotifications ? InquiryReplay::CounterofferTies :
            scope == StartupScope::Act2ArunmorLaunchNotifications ? InquiryReplay::LaunchTies :
            scope == StartupScope::InquiryClosureNotifications ? InquiryReplay::ClosureTies :
            scope == StartupScope::InquiryWarningNotifications ? InquiryReplay::WarningTies : InquiryReplay::Full;
        verifyInquiryLoss(game, content, storage, reader, address, replay);
    }
}

void verifyQueuedOpeningOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                               SessionState checkpoint, const WorldEvent &original, std::uint32_t midnight) {
    const PlotScene opening{1, 1};
    const auto deadline = checkpoint.date;
    isolateComputerActivity(checkpoint);
    checkpoint.worldSchedule->events = {original};
    checkpoint.worldSchedule->pendingPlots.clear();
    checkpoint.worldSchedule->missionDueEnabled = true;
    checkpoint.loanInterestNext = deadline;

    for (const bool sceneFirst : {true, false}) {
        auto branch = checkpoint;
        auto &queue = *branch.worldSchedule;
        if (sceneFirst) queue.insertPlotScene(deadline, opening);
        for (const auto kind : Test::StartupCampaign::ordinaryNotificationKinds)
            queue.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
        if (!sceneFirst) queue.insertPlotScene(deadline, opening);
        const auto admitted = queue;
        queue.selectPlotScenes([&](PlotScene scene) { return scene != opening; });
        const auto storage = saveCampaignBranch(content, branch,
            sceneFirst ? "queued-opening-before-notifications" : "queued-opening-after-notifications");
        auto prepared = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(prepared, content);
        auto &world = *game.state();
        require(world.worldSchedule == admitted, "Reloading did not admit the opening in its saved order");

        auto equal = game.prepareWorldUpdate();
        game.commitSecurity(equal);
        require(world.worldSchedule == admitted && world.plotPhase == checkpoint.plotPhase &&
                    world.campaignPrograms == checkpoint.campaignPrograms,
                "The queued opening ran at deadline equality");

        world.date = deadline + 1;
        world.worldNextUpdate = deadline;
        const auto before = world;
        auto ordinary = before;
        std::erase_if(ordinary.worldSchedule->events, [&](const auto &event) { return event.plotScene() == opening; });
        const auto controlStorage = saveCampaignBranch(content, ordinary,
            sceneFirst ? "queued-opening-first-control" : "queued-opening-last-control");
        auto control = prepareSession(controlStorage, content, branch.profile, {}, {}, nullptr, reader);
        GameSession controlGame;
        controlGame.publish(control, content);
        auto ordinaryTick = controlGame.prepareWorldUpdate();
        controlGame.commitSecurity(ordinaryTick);
        const auto &notificationResult = *controlGame.state();
        const auto sceneSeed = sceneFirst ? prepareComputerActivity(content, before, before.randomSeed).randomSeed()
                                          : notificationResult.randomSeed;
        SessionRandom random(sceneSeed);
        const auto newDeadline = midnight + 3600 * scaledCampaignDraw(random, 12);

        auto due = game.prepareWorldUpdate();
        require(world.sameWorld(before), "The queued opening published before commit");
        game.commitSecurity(due);
        auto programs = notificationResult.campaignPrograms;
        programs->at("revelation") = 0.2f;
        require(world.plotPhase == opening && world.campaignPrograms == programs &&
                    world.campaignState == notificationResult.campaignState &&
                    world.account == notificationResult.account && world.missions == notificationResult.missions &&
                    world.messages == notificationResult.messages && world.news == notificationResult.news,
                "The queued opening lost its Revelation reset or changed ordinary effects");

        const auto &events = world.worldSchedule->events;
        require(std::ranges::find(events, original) != events.end() &&
                    std::ranges::count_if(events, [](const WorldEvent &event) { return event.plotScene().has_value(); }) == 2,
                "The queued opening lost the previous inquiry or scheduled an extra scene");
        const auto successor = std::ranges::find_if(events, [&](const WorldEvent &event) {
            return event.sequence >= admitted.nextSequence && event.plotScene() == original.plotScene();
        });
        require(successor != events.end() && successor->date == newDeadline,
                "The queued opening did not use its calendar date and single hour draw");
        for (const auto kind : Test::StartupCampaign::ordinaryNotificationKinds) {
            const auto recurring = std::ranges::find(events, kind, Test::StartupCampaign::fixtureNotificationKind);
            require(recurring != events.end() && std::ranges::count(events, kind, Test::StartupCampaign::fixtureNotificationKind) == 1 &&
                        recurring->sequence >= admitted.nextSequence && recurring->date > world.date &&
                        (successor->sequence < recurring->sequence) == sceneFirst,
                    "The queued opening lost or reordered an ordinary successor");
        }
        game.save(storage, content);
        const auto reopened = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(world), "The parallel opening inquiry deadlines changed on reopen");
    }
}

void verifyQueuedOpeningScene(const fs::path &root, const ContentSet &content, const SessionState &firstSave,
                              const Resources::Reader &reader, bool notificationsOnly = false) {
    const auto midnight = GameDate::fromFields({2010, 3, 25, 0, 0, 0})->seconds();
    const auto original = campaignEvent(firstSave, {1, 2});
    const PlotScene opening{1, 1};
    auto saved = firstSave;
    saved.bootComplete = true;
    saved.date = midnight - 2;
    saved.worldNextUpdate = saved.date - 1;
    saved.setCampaignProgramVersion("revelation", 1.0f);
    saved.setCampaignProgramVersion("faith", 1.25f);
    saved.campaignState.set(baseCampaignOwner, campaignFactionKey, -1);
    verifyQueuedOpeningOrdinaryNotifications(content, reader, saved, original, midnight);
    if (notificationsOnly)
        return;

    const auto path = root / "campaign-queued-opening";
    fs::copy(root / "active", path, fs::copy_options::recursive);
    const SessionStorage storage(path);
    auto &queue = *saved.worldSchedule;
    for (auto &event : queue.events) {
        if (!event.plotScene()) event.date = original.date + 16 * 86400;
        if (isLoanInterestEvent(event)) saved.loanInterestNext = event.date;
    }
    std::ranges::sort(queue.events, {}, [](const auto &event) { return std::pair{event.date, event.sequence}; });
    const auto openingSequence = queue.nextSequence;
    queue.insertPlotScene(saved.date, opening);
    queue.selectPlotScenes([&](PlotScene scene) { return scene != opening; });
    storage.save(saved, content);

    auto prepared = prepareSession(storage, content, saved.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(prepared, content);
    auto &world = *game.state();
    require(campaignEvent(world, opening).sequence == openingSequence && world.worldSchedule->pendingPlots.empty(),
            "Reopening failed to admit the retained Act 1 scene 1 with its original insertion ID");
    auto equal = game.prepareWorldUpdate();
    game.commitSecurity(equal);
    require(world.plotPhase == saved.plotPhase && campaignEvent(world, opening).date == saved.date,
            "Act 1 scene 1 ran at its equal-date tick");

    ++world.date;
    world.worldNextUpdate = world.date - 1;
    const auto before = world;
    auto direct = before;
    auto schedule = std::move(*direct.worldSchedule);
    direct.worldSchedule.reset();
    (void)schedule.detachDue(direct.date);
    const auto sequence = schedule.nextSequence;
    SessionRandom random(before.randomSeed);
    const auto deadline = midnight + 3600 * scaledCampaignDraw(random, 12);
    (void)runPlotScene(content, direct, schedule, opening, {});
    const auto successor = std::ranges::find(schedule.events, sequence, &WorldEvent::sequence);
    require(successor != schedule.events.end() && successor->plotScene() == PlotScene{1, 2} &&
                successor->date == deadline && direct.randomSeed == random.state(),
            "Act 1 scene 1 lost its single hour draw or fixed calendar deadline");

    auto update = game.prepareWorldUpdate();
    require(world.sameWorld(before), "Act 1 scene 1 published before commit");
    game.commitSecurity(update);
    const auto &events = world.worldSchedule->events;
    require(world.plotPhase == opening && world.campaignProgramVersion("revelation") == 0.2f &&
                world.campaignProgramVersion("faith") == 1.25f && world.campaignState == before.campaignState &&
                std::ranges::find(events, openingSequence, &WorldEvent::sequence) == events.end() &&
                std::ranges::find(events, original) != events.end() && std::ranges::count(events, original.plotScene(), &WorldEvent::plotScene) == 2,
            "Act 1 scene 1 lost its phase, isolated Revelation reset or parallel scene 2 deadline");
}

void verifyDirectoryAssignmentOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                                     SessionState checkpoint) {
    constexpr PlotScene directory{12, 1};
    const auto due = checkpoint.date + 7 * 86400;
    const auto isAssignment = [](const SessionMission &mission) { return mission.specialMission == 10; };
    isolateComputerActivity(checkpoint);
    checkpoint.worldSchedule->events.clear();
    checkpoint.worldSchedule->pendingPlots.clear();
    checkpoint.worldSchedule->missionDueEnabled = true;
    const auto &internal = checkpoint.initializedWorld->roles.at(InitializedComputerRole::UplinkInternal);
    const auto *executable = checkpoint.findHost(internal)->files->at(0);
    require(executable && executable->data.title == agentDirectoryProgram &&
                std::ranges::none_of(checkpoint.missions, isAssignment) &&
                !checkpoint.progress->completedObjectives.contains(10),
            "The Directory replay needs its executable and an unissued delivery objective");
    const auto version = executable->data.version;
    require(checkpoint.gateway.files.insert(executable->data).has_value(),
            "The Directory executable does not fit in the replay gateway");

    for (const bool directoryFirst : {true, false}) {
        auto branch = checkpoint;
        const auto scheduleOrdinary = [&](SessionState &state, std::uint32_t date) {
            for (const auto kind : Test::StartupCampaign::ordinaryNotificationKinds)
                state.worldSchedule->insertPack(date, Test::basePackEvent(worldEventKindName(kind)));
            state.loanInterestNext = date;
        };
        scheduleOrdinary(branch, directoryFirst ? due + 86400 : due);
        const auto storage = saveCampaignBranch(content, branch,
            directoryFirst ? "directory-assignment-before-notifications" : "directory-assignment-after-notifications");
        auto opening = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opening, content);
        auto &launchState = *game.state();
        const auto sequence = launchState.worldSchedule->nextSequence;
        const auto seed = launchState.randomSeed;
        for (int launch = 0; launch < 2; ++launch) {
            const auto task = game.runInstalledSoftware(agentDirectoryProgram, version, content, "en");
            require(task.has_value(), "The Directory executable did not launch from the gateway");
            game.openAgentDirectory(*task, content);
            require(game.tasks()->remove(*task), "The Directory task could not be closed between launches");
        }
        const auto &launched = *launchState.worldSchedule;
        const auto isLaunch = [&](const WorldEvent &event) { return event.plotScene() == directory; };
        require(launchState.randomSeed == seed && launched.nextSequence == sequence + 2 &&
                    std::ranges::count_if(launched.events, isLaunch) == 2 &&
                    std::ranges::all_of(launched.events | std::views::filter(isLaunch), [&](const auto &event) {
                        return event.date == due && event.sequence >= sequence && event.sequence <= sequence + 1;
                    }), "Opening the Directory twice did not earn two deadlines at the same date");
        if (directoryFirst) {
            std::erase_if(launchState.worldSchedule->events, [&](const auto &event) { return !isLaunch(event); });
            scheduleOrdinary(launchState, due);
        }
        launchState.date = due;
        launchState.worldNextUpdate = due - 1;
        const auto expectedQueue = *launchState.worldSchedule;
        game.save(storage, content);
        auto saved = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        require(saved.state()->sameWorld(launchState), "The earned Directory deadlines changed on reopen");
        game.publish(saved, content);
        auto &world = *game.state();
        auto equal = game.prepareWorldUpdate();
        game.commitSecurity(equal);
        require(world.worldSchedule == expectedQueue && std::ranges::none_of(world.missions, isAssignment),
                "The Directory assignment ran at deadline equality");

        world.date = due + 1;
        world.worldNextUpdate = due;
        const auto before = world;
        auto update = game.prepareWorldUpdate();
        require(world.sameWorld(before), "The Directory assignment published before commit");
        game.commitSecurity(update);
        require(std::ranges::count_if(world.missions, isAssignment) == 1 &&
                    world.plotPhase == before.plotPhase && world.progress == before.progress &&
                    world.campaignPrograms == before.campaignPrograms &&
                    std::ranges::none_of(world.worldSchedule->events, [](const auto &event) { return event.plotScene().has_value(); }),
                "The tied Directory deadlines issued an extra assignment or changed campaign progression");
        const auto &mission = *std::ranges::find_if(world.missions, isAssignment);
        require(mission.difficulty == 0 && mission.payment == 10 && mission.links == std::vector{mission.target} &&
                    mission.codes.size() == 1 && mission.codes.front().address == mission.target &&
                    std::ranges::find(world.links, mission.target) != world.links.end() &&
                    std::ranges::find(world.codes, mission.codes.front()) != world.codes.end() &&
                    (directoryFirst ? mission.id == before.missionBoard->nextMissionId
                                    : mission.id + 1 == world.missionBoard->nextMissionId),
                "The tied Directory assignment lost its terms, grants or place in mission ID order");

        const auto *computer = world.findComputer(mission.target);
        const auto *host = world.findHost(mission.target);
        require(computer && computer->layout == ComputerLayout::FileServer &&
                    mission.contact == "internal@" + computer->company + ".net" && host && host->files,
                "The tied Directory assignment did not identify its employer's delivery server");
        const auto *previous = before.findHost(mission.target);
        require(previous ? previous->files == host->files : *host->files == FileBank{100},
                "The tied Directory callback changed an existing delivery bank or populated a new one");

        const auto access = parseAccessCode(mission.codes.front().value);
        const auto accounts = computer->accounts();
        require(access && std::ranges::count_if(accounts, [&](const auto &account) {
                    return account.name == access->key && account.password == access->code && account.security == 3;
                }) == 1, "The tied Directory grant does not identify one saved delivery account");
        require(mission.details.key == "hacker-elite:plot.directory.credentialed-briefing" &&
                    mission.details.arguments == MessageArguments{{"address", mission.target}, {"contact", mission.contact},
                        {"login", std::string(access->key)}, {"password", std::string(access->code)}},
                "The Directory briefing does not match the issued grant");

        const auto &events = world.worldSchedule->events;
        for (const auto kind : Test::StartupCampaign::ordinaryNotificationKinds) {
            const auto next = std::ranges::find(events, kind, Test::StartupCampaign::fixtureNotificationKind);
            require(next != events.end() && std::ranges::count(events, kind, Test::StartupCampaign::fixtureNotificationKind) == 1 &&
                        next->date > world.date && next->sequence >= expectedQueue.nextSequence,
                    "The tied Directory assignment lost an ordinary successor");
        }
        game.save(storage, content);
        const auto reopened = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(world), "The Directory assignment or delivery account changed on reopen");
    }
}

enum class DirectoryFollowUpBatch { AgentAttempt, OrdinaryNotifications };

void verifyDirectoryFollowUpWithAgentBirths(const ContentSet &content, const SessionState &firstSave,
                                            const Resources::Reader &reader, bool retirementFirst,
                                            DirectoryFollowUpBatch batch = DirectoryFollowUpBatch::AgentAttempt) {
    const bool withOrdinary = batch == DirectoryFollowUpBatch::OrdinaryNotifications;
    auto candidate = firstSave;
    const auto canBeSelected = [&](const SessionPerson &person) {
        return person.targetable && person.ratings.uplink.value_or(0) > 0 &&
            candidate.actorFacts(PersonActor{person.id})->status == 0;
    };
    const auto eligible = std::ranges::find_if(candidate.population->people, [&](const SessionPerson &person) {
        return person.agent && canBeSelected(person);
    });
    require(eligible != candidate.population->people.end(), "The Directory fixture lacks an active Agent");
    const auto last = eligible->id;
    for (auto &person : candidate.population->people)
        if (person.id != last && canBeSelected(person)) person.targetable = false;
    isolateComputerActivity(candidate);
    candidate.progress->completedObjectives.insert(10);
    const PlotScene followUp{13, 1};
    const auto deadline = candidate.date + 120;
    std::vector<std::string> eligibleBanks;
    for (auto &host : candidate.hosts) {
        const auto *bank = candidate.findComputer(host.address);
        if (!bank || bank->security.type != 8 || !candidate.findFinancialBank(host.address) ||
            !bank->running || !host.targetable.value_or(false) || bank->company == "Government") continue;
        if (eligibleBanks.size() < 2) eligibleBanks.push_back(host.address);
        else host.targetable = false;
    }
    require(eligibleBanks.size() == 2, "The Directory fixture needs two running eligible banks");
    const auto &target = eligibleBanks.front();
    if (withOrdinary) {
        auto &bank = *std::ranges::find(candidate.hosts, target, &SessionHost::address);
        // Recovery needs a captured file history even for an empty bank.
        if (!bank.files)
            bank.files.emplace(0);
        for (auto &company : candidate.companyWorld->companies)
            company.mailboxTargetable = false;
    }

    auto &npc = *std::ranges::find(candidate.npcWorld->people, last, &SessionNpcPerson::person);
    const auto remaining = npc.missions;
    auto shutdown = candidate.missions.front();
    shutdown.id = candidate.missionBoard->nextMissionId++;
    shutdown.type = 8;
    shutdown.data = target;
    npc.missions.insert(npc.missions.begin(), std::move(shutdown));

    auto &queue = *candidate.worldSchedule;
    std::erase_if(queue.events, [&](const WorldEvent &event) {
        return withOrdinary || isPlotSceneEvent(event) || isNpcAttemptEvent(event);
    });
    queue.pendingPlots.clear();
    if (withOrdinary) {
        candidate.missionBoard->offers.clear();
        candidate.loanInterestNext = deadline;
        queue.missionDueEnabled = true;
    }
    const auto addOrdinary = [&] {
        // Let the dispatcher select an investigator before generation adds offers.
        queue.insertPack(deadline, Test::basePackEvent("npc-dispatch"));
        for (const auto kind : Test::StartupCampaign::ordinaryNotificationKinds)
            if (kind != WorldEventKind::NpcMissionDispatch)
                queue.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
    };
    if (withOrdinary && !retirementFirst) addOrdinary();
    if (retirementFirst) queue.insertPlotScene(deadline, followUp);
    queue.insertPack(deadline, Test::basePackEvent("npc-attempt", candidate.findPerson(last)->name));
    if (!retirementFirst) queue.insertPlotScene(deadline, followUp);
    if (withOrdinary && retirementFirst) addOrdinary();
    queue.insertPlotScene(deadline + 86400, {1, 2});
    const auto retained = campaignEvent(candidate, {1, 2});

    const auto storage = saveCampaignBranch(content, candidate,
        std::string(retirementFirst ? "directory-retirement-first" : "directory-attempt-first") +
            (withOrdinary ? "-ordinary" : ""));
    auto opening = prepareSession(storage, content, candidate.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    auto &state = *game.state();
    state.bootComplete = true;
    require(state.worldSchedule == queue, "Reopening changed the Directory scenario schedule");
    state.date = deadline;
    state.worldNextUpdate = deadline - 1;
    auto equality = game.prepareWorldUpdate();
    require(equality.state().worldSchedule == queue && equality.state().findComputer(target)->running,
            "The Directory notification or shutdown ran at deadline equality");
    game.commitSecurity(equality);

    state.date = deadline + 1;
    state.worldNextUpdate = deadline;
    const auto before = state;
    auto due = game.prepareWorldUpdate();
    require(state.sameWorld(before), "Directory preparation published an uncommitted result");
    game.commitSecurity(due);

    const auto &people = state.population->people;
    const auto retired = [](const SessionState &world) {
        return std::ranges::count(world.npcWorld->people, 2, &SessionNpcPerson::status);
    };
    const auto dispatchBirth = withOrdinary && retirementFirst ? 1 : 0;
    require(people.size() == before.population->people.size() + 4 + dispatchBirth &&
                retired(state) == retired(before) + 5 && state.actorFacts(PersonActor{last})->status == 2 &&
                std::ranges::all_of(people, [&](const SessionPerson &person) {
                    return before.findPerson(person.id) || person.agent.has_value();
                }),
            "The Directory follow-up or ordinary dispatch changed the expected retirement and birth counts");
    require(std::ranges::count_if(people, [&](const SessionPerson &person) {
                return !before.findPerson(person.id) && state.actorFacts(PersonActor{person.id})->status == 2;
            }) == 4, "The Directory follow-up did not retire four newborn Agents");
    const auto &attempted = *std::ranges::find(state.npcWorld->people, last, &SessionNpcPerson::person);
    const bool recovered = withOrdinary && retirementFirst;
    require(attempted.missions == remaining && state.findComputer(target)->running == recovered,
            "The Agent's due attempt did not consume its saved head or the security sweep recovered out of order");
    const auto newbornAccountsAtTarget = std::ranges::count_if(state.financial->people, [&](const auto &person) {
        return !before.findPerson(person.person) && state.actorFacts(PersonActor{person.person})->status == 2 &&
            std::ranges::any_of(person.accounts, [&](const auto &account) {
            return account.bank == target;
        });
    });
    require((newbornAccountsAtTarget > 0) == retirementFirst,
            retirementFirst ? "The Directory births never selected the running target bank" :
                              "A Directory birth selected the bank after the queued shutdown");
    const auto losses = [&](const SessionNews &story) {
        const auto *headline = std::get_if<SessionText>(&story.headline);
        return story.date == state.date && story.type == 0 && headline &&
            headline->key == "hacker-elite:plot.directory.losses-headline";
    };
    require(std::ranges::count_if(*state.news, losses) == 1 && state.plotPhase == before.plotPhase &&
                state.progress == before.progress && state.missions == before.missions &&
                campaignEvent(state, {1, 2}) == retained,
            "The Directory follow-up changed progression or lost the bulletin or unrelated deadline");
    const auto &events = state.worldSchedule->events;
    if (withOrdinary) {
        const auto recovery = [&](const SessionNews &story) {
            const auto *headline = std::get_if<SessionText>(&story.headline);
            return story.date == state.date && story.type == 5 && story.data1 == target && headline &&
                headline->key == "hacker-elite:news.computer-destruction.headline";
        };
        require(std::ranges::count_if(*state.news, recovery) == recovered &&
                    state.account.balance == before.account.balance - 300 &&
                    state.account.loan == before.account.loan + 50 &&
                    std::ranges::none_of(events, [&](const WorldEvent &event) {
                        return event.plotScene() == followUp || isNpcAttemptEvent(event);
                    }), "The full Directory batch lost a recovery, ordinary charge or due callback");
        for (const auto kind : Test::StartupCampaign::ordinaryNotificationKinds) {
            const auto next = std::ranges::find(events, kind, Test::StartupCampaign::fixtureNotificationKind);
            require(next != events.end() && std::ranges::count(events, kind, Test::StartupCampaign::fixtureNotificationKind) == 1 &&
                        next->date > state.date && next->sequence >= queue.nextSequence,
                    "The full Directory batch lost an ordinary successor");
        }
    } else {
        require(state.news->size() == before.news->size() + 1 && losses(state.news->front()) &&
                    state.account == before.account && std::ranges::equal(events, queue.events | std::views::drop(2)) &&
                    state.worldSchedule->nextSequence == queue.nextSequence,
                "The two Directory callbacks changed an unrelated result or deadline");
    }
    game.save(storage, content);
    auto saved = prepareSession(storage, content, candidate.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(state), "Directory retirements, shutdown or bulletin changed on reopen");
}

void verifyOpeningInquiryOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                              const SessionState &checkpoint, std::uint32_t deadline,
                                              PersonId lead, PersonId runnerUp) {
    const auto *leadPerson = checkpoint.findPerson(lead);
    const auto *runnerPerson = checkpoint.findPerson(runnerUp);
    require(leadPerson && runnerPerson && checkpoint.plotAgents.empty() && checkpoint.plotPersonNames.empty(),
            "The opening inquiry replay needs two candidates before any roles have been saved");
    const auto &home = leadPerson->localHost;
    const auto &runnerHome = runnerPerson->localHost;
    const auto checkEffects = [&](const SessionState &published, const SessionState &ordinary, bool) {
        auto agents = ordinary.plotAgents;
        agents.emplace("opening-lead", lead);
        agents.emplace("opening-runner-up", runnerUp);
        auto names = ordinary.plotPersonNames;
        names.emplace("opening-lead", leadPerson->name);
        names.emplace("opening-runner-up", runnerPerson->name);
        require(published.plotAgents == agents && published.plotPersonNames == names,
                "The tied opening inquiry lost the ranking or the investigators' saved names");

        const auto *computer = published.findComputer(home);
        const auto *host = published.findHost(home);
        const auto *ordinaryComputer = ordinary.findComputer(home);
        const auto *ordinaryHost = ordinary.findHost(home);
        const auto *runnerComputer = published.findComputer(runnerHome);
        const auto *ordinaryRunner = ordinary.findComputer(runnerHome);
        require(computer && host && ordinaryComputer && ordinaryHost && runnerComputer && ordinaryRunner,
                "The tied opening inquiry lost an investigator's home");
        auto protectedComputer = *ordinaryComputer;
        protectedComputer.layout = ComputerLayout::PlotPersonal;
        protectedComputer.passwordChallenge = SessionPasswordChallenge{"relayarchive", 50};
        auto protectedHost = *ordinaryHost;
        if (!protectedHost.files)
            protectedHost.files.emplace(0);
        require(*computer == protectedComputer && *host == protectedHost && *runnerComputer == *ordinaryRunner,
                "The tied opening inquiry changed the home bank or protected the wrong site");
        require(published.messages == ordinary.messages && published.personalMail == ordinary.personalMail &&
                    published.campaignPrograms == ordinary.campaignPrograms &&
                    published.account == ordinary.account && published.missions == ordinary.missions &&
                    published.links == ordinary.links && published.codes == ordinary.codes,
                "The tied opening inquiry changed unrelated mail, programs, assignments or grants");
    };
    verifyBulletinOrdinaryNotifications(content, reader, checkpoint, deadline,
        {{1, 2}, PlotScene{1, 3}, "opening-inquiry",
         {{"hacker-elite:plot.inquiry.headline", "hacker-elite:plot.inquiry.details", {}}}, 4, 12}, checkEffects);
}

void verifyShippedFirstScene(const fs::path &root, const ContentSet &content, const SessionState &firstSave,
                             const Resources::Reader &reader, StartupScope scope) {
    const auto deadline = campaignEvent(firstSave, {1, 2});
    const auto path = root / "campaign-shipped-first-scene";
    fs::copy(root / "active", path, fs::copy_options::recursive);
    const SessionStorage storage(path);
    auto opening = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    auto &world = *game.state();
    world.bootComplete = true;
    const auto &order = world.actorWorld->order;
    const auto preorder = namePreorder(order.size(), [&](auto index) { return world.actorFacts(order[index])->name; });
    std::vector<PersonId> rank;
    for (auto index : preorder | std::views::reverse) {
        if (const auto *person = std::get_if<PersonActor>(&order[index]);
            person && world.findPerson(person->person)->agent && world.actorFacts(*person)->status == 0)
            rank.push_back(person->person);
    }
    require(rank.size() >= 2, "The generated save lacks the two opening candidates");
    // Pick a tie where preorder and in-order traversal choose different leads.
    const auto tied = std::ranges::adjacent_find(rank, std::ranges::less{},
        [&](PersonId id) -> const std::string & { return world.findPerson(id)->name; });
    require(tied != rank.end(), "The generated save lacks an order-sensitive Agent pair");
    const auto tiedLead = *tied;
    const auto tiedRunnerUp = *std::next(tied);
    std::ranges::stable_sort(rank, std::greater{}, [&](PersonId id) { return *world.findPerson(id)->ratings.uplinkScore; });
    const auto home = world.findPerson(rank[0])->localHost;
    const auto files = world.findHost(home)->files.value_or(FileBank(0));

    // The campaign clock jumps span several weeks. Keep ordinary deadlines past the ending.
    for (auto &event : world.worldSchedule->events) {
        if (!event.plotScene()) event.date = deadline.date + 90 * 86400;
        if (isLoanInterestEvent(event)) world.loanInterestNext = event.date;
    }
    std::ranges::sort(world.worldSchedule->events, {}, [](const auto &event) {
        return std::pair{event.date, event.sequence};
    });
    world.date = deadline.date;
    world.worldNextUpdate = deadline.date - 1;
    auto atDeadline = game.prepareWorldUpdate();
    game.commitSecurity(atDeadline);
    require(world.plotAgents.empty() && campaignEvent(world, {1, 2}) == deadline,
            "The shipped opening ran on its equal-date tick");

    world.date = deadline.date + 1;
    world.worldNextUpdate = deadline.date;
    auto tiedWorld = world;
    const auto topScore = *world.findPerson(rank.front())->ratings.uplinkScore + 1;
    tiedWorld.findPerson(tiedLead)->ratings.uplinkScore = topScore;
    tiedWorld.findPerson(tiedRunnerUp)->ratings.uplinkScore = topScore;
    if (scope == StartupScope::Campaign || scope == StartupScope::OpeningInquiryNotifications) {
        verifyOpeningInquiryOrdinaryNotifications(content, reader, tiedWorld, deadline.date, tiedLead, tiedRunnerUp);
        if (scope == StartupScope::OpeningInquiryNotifications)
            return;
    }
    auto tiedSchedule = std::move(*tiedWorld.worldSchedule);
    tiedWorld.worldSchedule.reset();
    (void)tiedSchedule.detachDue(tiedWorld.date);
    const CompanyWorldSource unused{};
    (void)runPlotScene(content, tiedWorld, tiedSchedule, {1, 2}, unused);
    require(tiedWorld.plotAgents.at("opening-lead") == tiedLead &&
                tiedWorld.plotAgents.at("opening-runner-up") == tiedRunnerUp,
            "The shipped opening lost its later-preorder Agent tie break");

    auto missing = world;
    auto &computers = missing.companyWorld->computers;
    std::erase_if(computers, [&](const auto &computer) { return computer.address == home; });
    auto detached = std::move(*missing.worldSchedule);
    missing.worldSchedule.reset();
    (void)detached.detachDue(missing.date);
    (void)runPlotScene(content, missing, detached, {1, 2}, unused);
    require(missing.plotPhase == PlotScene{1, 2} && missing.plotAgents.at("opening-lead") == rank[0] &&
                missing.plotAgents.at("opening-runner-up") == rank[1] && missing.randomSeed == world.randomSeed &&
                missing.news->size() == world.news->size() + 1 && detached.pendingPlots.empty() &&
                missing.messages.size() == world.messages.size() + 1 &&
                missing.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable",
            "Unavailable personal computer lost the opening facts or incorrectly queued the successor");

    const auto beforeDispatch = world;
    auto scene = game.prepareWorldUpdate();
    require(world.sameWorld(beforeDispatch), "The shipped opening published before world commit");
    game.commitSecurity(scene);
    require(world.plotPhase == PlotScene{1, 2} && world.plotAgents.at("opening-lead") == rank[0] &&
                world.plotAgents.at("opening-runner-up") == rank[1] &&
                world.findComputer(home)->layout == ComputerLayout::PlotPersonal &&
                world.findComputer(home)->passwordChallenge == SessionPasswordChallenge{"relayarchive", 50} &&
                world.findHost(home)->files == files && world.news->size() == beforeDispatch.news->size() + 1 &&
                world.news->front().type == 0 && world.news->front().date == world.date &&
                std::get<SessionText>(world.news->front().headline).key == "hacker-elite:plot.inquiry.headline",
            "The shipped opening changed its ranking, home contents, or story");
    const auto earliest = world.date + 4 * 86400;
    const auto followUp = campaignEvent(world, {1, 3});
    require(world.worldSchedule->pendingPlots.empty() &&
                followUp.sequence == beforeDispatch.worldSchedule->nextSequence &&
                followUp.date >= earliest && followUp.date <= earliest + 11 * 3600 &&
                (followUp.date - earliest) % 3600 == 0,
            "The shipped opening did not save its four-day and hour successor");
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(world), "The shipped opening facts changed on reopen");
    game.publish(reopened, content);
    auto &resumed = *game.state();
    const auto alias = resumed.findPerson(rank[1])->agent->handle;
    resumed.date = followUp.date;
    resumed.worldNextUpdate = followUp.date - 1;
    auto exactTick = game.prepareWorldUpdate();
    game.commitSecurity(exactTick);
    require(resumed.plotPhase == PlotScene{1, 2} && campaignEvent(resumed, {1, 3}) == followUp,
            "The inquiry follow-up ran on the equal-date tick");

    resumed.date = followUp.date + 1;
    resumed.worldNextUpdate = followUp.date;
    enum class RunnerBinding { LegacyId, SavedNameOnly, ConflictingId, UnknownName };
    const auto checkRole = [&](RunnerBinding binding) {
        auto candidate = resumed;
        if (binding == RunnerBinding::LegacyId) candidate.plotPersonNames.erase("opening-runner-up");
        if (binding == RunnerBinding::SavedNameOnly) candidate.plotAgents.erase("opening-runner-up");
        if (binding == RunnerBinding::ConflictingId) candidate.plotAgents.at("opening-runner-up") = rank[0];
        if (binding == RunnerBinding::UnknownName)
            candidate.plotPersonNames.at("opening-runner-up") = "Missing inquiry Person";
        auto schedule = std::move(*candidate.worldSchedule);
        candidate.worldSchedule.reset();
        (void)schedule.detachDue(candidate.date);
        const auto previousSequence = schedule.nextSequence;
        (void)runPlotScene(content, candidate, schedule, {1, 3}, unused);
        require(candidate.plotPhase == PlotScene{1, 3}, "The inquiry follow-up did not advance its phase");
        if (binding != RunnerBinding::UnknownName) {
            const auto &story = candidate.news->front();
            require(candidate.news->size() == resumed.news->size() + 1 && story.details &&
                        std::get<SessionText>(*story.details).arguments == MessageArguments{{"alias", alias}},
                    "The inquiry follow-up used the wrong runner-up alias");
            SessionRandom random(resumed.randomSeed);
            const auto date = candidate.date + 2 * 86400 + 3600 * scaledCampaignDraw(random, 12);
            const auto next = std::ranges::find(schedule.events, std::optional{PlotScene{1, 4}}, &WorldEvent::plotScene);
            require(candidate.randomSeed == random.state() && schedule.pendingPlots.empty() &&
                        next != schedule.events.end() && next->date == date && next->sequence == previousSequence,
                    "The inquiry follow-up did not use exactly one saved hour draw");
        } else {
            require(candidate.randomSeed == resumed.randomSeed && candidate.news == resumed.news &&
                        candidate.messages.size() == resumed.messages.size() + 1 &&
                        candidate.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable" &&
                        schedule.pendingPlots.empty() && schedule.nextSequence == previousSequence,
                    "The missing runner-up incorrectly produced news, a draw or a successor");
        }
    };
    checkRole(RunnerBinding::LegacyId);
    checkRole(RunnerBinding::SavedNameOnly);
    checkRole(RunnerBinding::ConflictingId);
    checkRole(RunnerBinding::UnknownName);

    const auto newsCount = resumed.news->size();
    const auto roles = resumed.plotAgents;
    auto continueScene = game.prepareWorldUpdate();
    game.commitSecurity(continueScene);
    require(resumed.plotPhase == PlotScene{1, 3} && resumed.plotAgents == roles &&
                resumed.news->size() == newsCount + 1 &&
                resumed.worldSchedule->pendingPlots.empty() &&
                campaignEvent(resumed, {1, 4}).date >= resumed.date + 2 * 86400,
            "The inquiry follow-up did not publish its news and save scene 4");
    const auto &story = resumed.news->front();
    require(story.type == 0 && story.date == resumed.date &&
                std::get<SessionText>(story.headline).key == "hacker-elite:plot.inquiry.doubts-headline" &&
                story.details && std::get<SessionText>(*story.details).arguments.at("alias") == MessageArgument(alias),
            "The inquiry follow-up lost the reopened Agent's alias");
    game.save(storage, content);
    auto continued = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
    require(continued.state()->sameWorld(resumed), "The inquiry follow-up changed on reopen");
    game.publish(continued, content);
    verifyInquiryLogs(game, content, storage, reader, scope);
}

void verifyPlotCompanies(const SessionState &state, int arcAlignment, bool beforeWarmUp) {
    const auto &world = *state.companyWorld;
    const auto authored = std::ranges::find(world.computers, authoredAddress, &SessionComputer::address);
    require(authored != world.computers.end(), "Plot startup fixture lost its authored LAN");
    auto machine = std::next(authored);
    const auto verifyCompany = [&](const char *name, int type, int size, int alignment, int terminals, bool retiresOfficers) {
        const auto company = std::ranges::find(world.companies, name, &SessionCompany::name);
        require(company != world.companies.end() && company->type == type && company->alignment == alignment &&
                    (!beforeWarmUp || (company->size == size && company->growth == 10)) && company->stock &&
                    company->stock->prices[company->stock->month] > 0 && !company->mailboxTargetable &&
                    company->mailbox == std::string("internal@") + name + ".net" &&
                    company->administrator && company->managingDirector,
                "Plot startup omitted the company facts, officers, mailbox or first stock quote");
        for (const auto *officer : {&*company->managingDirector, &*company->administrator}) {
            const auto actor = state.findActor(*officer);
            require(actor && std::holds_alternative<PersonActor>(*actor) &&
                        state.findPerson(std::get<PersonActor>(*actor).person)->targetable != retiresOfficers,
                    "Plot startup changed officer eligibility");
        }
        require(!retiresOfficers || company->managingDirector != company->administrator,
                "Plot startup selected the same retired person twice");
        const auto mailbox = state.actorFacts(MailboxActor{name});
        require(mailbox && mailbox->localHost == company->publicHost && mailbox->status == 0,
                "Plot mailbox was not initialized at its public access server");
        require(machine != world.computers.end() && machine->address == company->publicHost,
                "Plot company did not create its public server first");
        for (const int kind : {1, 2, 4, 0x40}) {
            require(machine != world.computers.end() && machine->company == name && machine->security.type == kind &&
                        state.findHost(machine->address)->targetable == false,
                    "Plot company computer order or targetability changed");
            if (kind == 4) {
                const auto expected = retiresOfficers ? std::optional<std::int32_t>{600} : std::nullopt;
                require(machine->cypherDifficulty == expected && machine->highSecurity &&
                            machine->highSecurity->size() == (retiresOfficers ? 3 : 2) &&
                            (!retiresOfficers || machine->highSecurity->back().kind == SecurityChallengeKind::Cypher),
                        "Plot mainframe did not preserve its cypher admission");
            }
            ++machine;
        }
        for (int i = 0; i < terminals; ++i, ++machine) {
            require(machine != world.computers.end() && machine->company == name &&
                        machine->layout == ComputerLayout::AccessTerminal && state.findHost(machine->address)->targetable == false,
                    "Plot startup omitted a company access terminal");
        }
    };
    verifyCompany("ARC", 2, 50, arcAlignment, 8, true);
    require(machine != world.computers.end() && machine->name == "Andromeda Access Terminal" &&
                machine->company == "ARC" && machine->security.type == 0 && machine->security.speed == 20 &&
                machine->security.action == 1 && state.findHost(machine->address)->targetable == false &&
                machine->logs && (!beforeWarmUp || machine->logs->entries().empty()),
            "Andromeda did not open as an untargetable computer between ARC and Arunmor");
    ++machine;
    verifyCompany("Arunmor", 2, 50, 0, 8, true);
    verifyCompany("Darwin Research Associates", 4, 20, 0, 3, false);
}

void verifyHarbourLan(const SessionStorage &storage, const ContentSet &content,
                               SessionState imported, std::string_view address) {
    auto &computers = imported.companyWorld->computers;
    auto &computer = *std::ranges::find(computers, address, &SessionComputer::address);
    require(!computer.passwordChallenge && !computer.highSecurity && computer.lanTopology,
            "Authored main servers fell back to computer-wide security");
    auto &topology = *computer.lanTopology;
    const auto *first = topology.find(1), *second = topology.find(2);
    require(first && second && first->mainServerSecurity && second->mainServerSecurity &&
                first->mainServerGuards && (*first->mainServerGuards)[0] == 3 &&
                second->mainServerGuards && (*second->mainServerGuards)[1] == 4,
            "Authored main servers lost node-local security or guard slots");
    const auto firstPassword = first->mainServerSecurity->password;
    const auto secondPassword = second->mainServerSecurity->password;
    require(!firstPassword.password.empty() && !secondPassword.password.empty() && firstPassword != secondPassword,
            "Fixture needs distinct generated main-server passwords");
    require(topology.isLocked(*first) && !topology.isLocked(*second), "Guard state leaked between servers");
    const auto *secondaryRouter = topology.find(5);
    require(topology.entry().id == 0 && topology.entry().visibility == 2 &&
                secondaryRouter && secondaryRouter->kind == LanNodeKind::Router && secondaryRouter->visibility == 2 &&
                secondaryRouter->scan && secondaryRouter->authoredNote == "Harbour secondary router.",
            "Authored routers lost their slot order, discovery facts or status note");
    require(topology.links.size() == 5 && topology.links[2].from == 2 && topology.links[2].to == 0 &&
                topology.links[2].anchors == LanLinkAnchors{{0, 0.25f}, {1, 0.75f}} &&
                topology.links[2].probe && topology.links[2].probe->difficulty == 4 &&
                topology.links[3].from == 0 && topology.links[3].to == 0 &&
                topology.links[3].anchors == LanLinkAnchors{{0.25f, 0}, {0.75f, 0}} &&
                topology.links[3].probe && topology.links[3].probe->difficulty == 2,
            "Authored link rows lost their order, endpoints, anchors or probe difficulty");

    // Start after discovery to isolate traversal and authentication.
    for (auto &node : topology.nodes) node.visibility = 2;
    for (auto &link : topology.links) link.visibility = 3;
    imported.rememberCode({std::string(address), passwordAccessCode(firstPassword.password), 1});
    imported.rememberCode({std::string(address), passwordAccessCode(secondPassword.password), 2});
    imported.bootComplete = true;
    storage.save(imported, content);
    const auto restored = storage.load(imported.profile, content);
    require(restored && restored->state.sameWorld(imported), "Node security and remembered codes changed on reopen");

    GameSession session;
    auto opening = prepareSession(storage, content, imported.profile, {});
    session.publish(opening, content);
    auto connection = session.prepareConnection({"127.0.0.1", std::string(address)}, true, content);
    require(connection.outcome() == ConnectionOutcome::Allowed, "Could not connect to the authored test LAN");
    session.commitConnection(connection);
    require(session.currentLanNode() && session.currentLanNode()->id == 0 &&
                session.enterLanNode(std::array<std::uint32_t, 2>{0, 5}) && session.currentLanNode()->id == 5 &&
                !session.remoteIdentity() && session.resetLanPath() && session.currentLanNode()->id == 0,
            "Dialling, traversal or Reset selected the wrong authored router");
    constexpr std::array<std::uint32_t, 2> east{0, 1}, west{0, 2};
    require(!session.enterLanNode(east) && session.enterLanNode(west) && session.passwordScreenNodeScope() == 2 &&
                *session.passwordScreenChallenge() == secondPassword &&
                session.highSecurityRequirements(*session.state())->back().kind == SecurityChallengeKind::Voice,
            "Traversal used another main server's guard or challenge");

    auto page = std::make_shared<ChallengePage>(session, SecurityChallengeKind::Password);
    require(!session.preparePasswordAuthentication(firstPassword.password, page), "East password opened the west server");
    auto accepted = session.preparePasswordAuthentication(secondPassword.password, page);
    require(accepted.has_value(), "West server rejected its own password");
    require(session.resetLanPath(), "Could not return from the west server to the router");
    bool stale = false;
    try { (void)session.prepareHighSecurityReturn(page, std::move(*accepted)); }
    catch (const std::logic_error &) { stale = true; }
    require(stale && !session.remoteIdentity() && !session.passwordScreenChallenge(),
            "A password proof from the previous main server survived LAN navigation");
    require(session.enterLanNode(west).has_value(), "Could not revisit the west server");
    auto fresh = session.preparePasswordAuthentication(secondPassword.password, page);
    require(fresh.has_value(), "West server rejected a fresh password proof");
    auto returned = session.prepareHighSecurityReturn(page, std::move(*fresh));
    session.commitHighSecurity(returned);
    const auto &live = *session.state()->findComputer(address)->lanTopology;
    require(live.find(1)->mainServerSecurity->requirements.front().security == 10 &&
                live.find(2)->mainServerSecurity->requirements ==
                    std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, 1},
                                                            {SecurityChallengeKind::Voice, 10}},
            "Returning from Password updated the wrong main server or completed the voice requirement");
    require(!session.permitsRemote(RemoteOperation::ListFiles), "Password alone unlocked the west server");
    const auto &companies = session.state()->companyWorld->companies;
    const auto owner = std::ranges::find(companies, "Harbour Workshop", &SessionCompany::name);
    require(owner != companies.end() && owner->administrator, "Authored server omitted its voice challenge owner");
    auto voicePage = std::make_shared<ChallengePage>(session, SecurityChallengeKind::Voice);
    auto voice = session.prepareVoiceAuthentication(*owner->administrator, voicePage);
    require(voice.has_value(), "The west server rejected its administrator's voice");
    auto voiceReturn = session.prepareHighSecurityReturn(voicePage, std::move(*voice));
    session.commitHighSecurity(voiceReturn);
    auto finish = session.prepareHighSecurityFinish(page);
    session.commitHighSecurity(finish);
    require(session.permitsRemote(RemoteOperation::ListFiles) && session.permitsRemote(RemoteOperation::ReadLogs) &&
                session.permitsRemote(RemoteOperation::OpenConsole), "Both challenges did not open the main-server menu");
    require(session.resetLanPath() && !session.permitsRemote(RemoteOperation::ListFiles),
            "Leaving a main server retained its permission to open Files");
}

void verifyAuthoredLan(const SessionState &state, int speed) {
    const auto &world = *state.companyWorld;
    const auto company = std::ranges::find(world.companies, "Copper Lab", &SessionCompany::name);
    require(company != world.companies.end() && company->stock && company->managingDirector && company->administrator,
            "Authored LAN omitted its company, stock or officials");
    const auto server = std::ranges::find(world.computers, authoredAddress, &SessionComputer::address);
    const auto publicServer = std::ranges::find(world.computers, company->publicHost, &SessionComputer::address);
    const auto *host = state.findHost(authoredAddress);
    require(server != world.computers.end() && publicServer < server && server->security.type == 0x40 &&
                server->security.speed == speed && server->passwordChallenge && server->logs && server->lanTopology &&
                host && host->location == WorldPoint{21,19} && host->targetable == false && host->files &&
                !host->files->entries().empty(),
            "Authored LAN omitted its placement, facilities, security or file data");
    const auto accounts = server->accounts();
    require(!accounts.empty() && accounts.front().name == "admin", "Authored LAN omitted its administrator login");
    const auto &topology = *server->lanTopology;
    const auto *dial = state.findHost("012");
    require(topology.nodes.size() == 10 && topology.links.size() == 9 && topology.entry().id == 0 &&
                topology.entry().visibility == 2 &&
                topology.nodes[1].authoredNote == "Dial the dispatch modem from the annex." &&
                topology.nodes[3].authentication && topology.nodes[3].authentication->locks[0] == 2 &&
                topology.nodes[5].validSubnets == std::vector<std::uint32_t>{1} &&
                topology.nodes[5].mainServerGuards && (*topology.nodes[5].mainServerGuards)[0] == 2 &&
                topology.nodes[6].kind == LanNodeKind::RadioTransmitter && topology.nodes[7].receiverFrequency == 1537 &&
                topology.links.front().anchors == LanLinkAnchors{{1, 0.25f}, {0, 0.75f}} &&
                dial && dial->lanDialUp == LanDialUp{authoredAddress, 4}, "Authored LAN graph declarations differ");
    require(topology.nodes[0].authoredNote == "The dispatch network serves the east yard." &&
                topology.nodes[2].authoredNote == "The annex shutter is checked at closing time." &&
                !topology.nodes[3].authoredNote && topology.nodes[4].authoredNote == "The night shift uses this modem." &&
                topology.nodes[7].authoredNote == "Shift reports arrive on this relay." &&
                topology.nodes[8].authoredNote == "Watch for parcels on the east port." &&
                topology.nodes[9].kind == LanNodeKind::RadioReceiver && !topology.nodes[9].receiverFrequency &&
                topology.nodes[9].authoredNote == "Dispatch wired this relay to the old feed.",
            "Authored notes were omitted or attached to a node without a secondary message");
    const auto mailbox = state.actorFacts(MailboxActor{"Copper Lab"});
    require(mailbox && mailbox->localHost == company->publicHost && mailbox->status == 0,
            "Authored company mailbox is missing from the actor world");
}
#ifndef _WIN32
class WriteLimit {
public:
    WriteLimit() {
        require(getrlimit(RLIMIT_FSIZE, &_previous) == 0, "Could not read write limit");
        _signal = std::signal(SIGXFSZ, SIG_IGN);
        auto limit = _previous;
        limit.rlim_cur = 512;
        if (setrlimit(RLIMIT_FSIZE, &limit) != 0) {
            std::signal(SIGXFSZ, _signal);
            throw std::runtime_error("Could not install write limit");
        }
    }
    WriteLimit(const WriteLimit &) = delete;
    WriteLimit &operator=(const WriteLimit &) = delete;
    ~WriteLimit() {
        setrlimit(RLIMIT_FSIZE, &_previous);
        std::signal(SIGXFSZ, _signal);
    }

private:
    rlimit _previous{};
    using SignalHandler = void (*)(int);
    SignalHandler _signal;
};
#endif
void verifyRegistrationFlow(const fs::path &root, const fs::path &base, const CatalogLoginData &shared) {
    const auto reader = shared.resources->reader();
    for (const auto &name : {"registration-rank-first", "registration-duplicate-delivery"}) {
        const bool duplicate = std::string_view(name) == "registration-duplicate-delivery";
        const auto content = ContentSet::load({base, root / "boot-fixtures" / name}, &shared.data);
        const auto home = root / name;
        require(fs::create_directory(home), "Could not create registration fixture directory");
        const SessionStorage storage(home);
        auto opening = prepareUnregisteredOpening(storage, content, shared.defconMap, SessionRandom(12345), reader, 100);
        const auto before = *opening.state();
        const AgentRegistration registration{"RegistrationAgent", "startup-private-key"};
        bool rejected = false;
        try {
            opening.registerOpeningPlayer(registration, content);
        } catch (const std::runtime_error &error) {
            if (std::string_view(error.what()) != "Opening registration step is unavailable") throw;
            rejected = true;
        }
        require(rejected == duplicate && fs::is_empty(home), "Registration flow published early or accepted a duplicate step");
        const auto &after = *opening.state();
        if (duplicate) {
            require(after.profile.registration == before.profile.registration && after.sameWorld(before) &&
                        after.randomSeed == before.randomSeed && after.pendingPlayerBank == before.pendingPlayerBank,
                    "Duplicate delivery leaked registration changes");
        } else {
            require(after.profile.registration == registration && after.uplinkRating == 1 && !after.pendingPlayerBank &&
                        after.messages.size() == before.messages.size() + 1 &&
                        after.missions.size() == before.missions.size() + 1,
                    "Selected registration flow lost the account, rank, welcome mail or starter mission");
        }
    }
}

void verifyOpeningRules(const fs::path &root, const fs::path &base, const CatalogLoginData &shared,
                        const std::string &script) {
    const auto home = root / (fs::path(script).stem().string() + "-profiles");
    require(fs::create_directory(home), "Could not create opening fixture directory");
    const SessionStorage storage(home);
    const auto reader = shared.resources->reader();
    const auto source = Detail::readFile(root / script, maxScriptSourceBytes);
    std::unique_ptr<ContentSet> selected;
    std::unique_ptr<ContentSet> restoredSelection;
    std::optional<SessionOpening> opening;
    std::optional<SessionMissionBoard> publishedBoard;
    OnboardingProfile profile;
    const auto load = [&](const std::string &fixture) {
        require(validContentPackId(fixture), "Invalid opening fixture name");
        return std::make_unique<ContentSet>(ContentSet::load({base, root / "boot-fixtures" / fixture}, &shared.data));
    };
    const auto offer = [&](const ScriptValue &arg) -> const SessionMissionOffer * {
        const auto &board = opening->state()->missionBoard.value();
        const auto &title = std::get<std::string>(arg);
        const auto found = std::ranges::find_if(board.offers, [&](const auto &row) { return row.mission.data == title; });
        return found == board.offers.end() ? nullptr : &*found;
    };
    const auto sceneEntry = [&](std::span<const ScriptValue> args) -> PlotSceneEvent {
        const PlotScene scene{static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])),
                              static_cast<std::uint32_t>(std::get<std::int64_t>(args[1]))};
        const auto &queue = opening->state()->worldSchedule.value();
        if (std::get<bool>(args[2])) {
            const auto found = std::ranges::find_if(queue.pendingPlots, [&](const auto &row) {
                return row.act == scene.act && row.scene == scene.scene;
            });
            return found == queue.pendingPlots.end() ? PlotSceneEvent{} : *found;
        }
        const auto found = std::ranges::find_if(queue.events, [&](const auto &row) { return row.plotScene() == scene; });
        if (found == queue.events.end()) return {};
        return {found->date, found->sequence, scene.act, scene.scene};
    };
    using enum ScriptKind;
    ScriptProgram scenario(std::string(source.begin(), source.end()), script, {
        {"open", {String}, String, [&](auto args) -> ScriptValue {
            auto content = load(std::get<std::string>(args[0]));
            try {
                opening.emplace(prepareUnregisteredOpening(storage, *content, shared.defconMap, SessionRandom(12345), reader, 100));
            } catch (const std::runtime_error &error) {
                return std::string(error.what());
            }
            selected = std::move(content);
            return std::string{};
        }},
        {"contains", {String, String}, Boolean, [](auto args) {
            return std::get<std::string>(args[0]).find(std::get<std::string>(args[1])) != std::string::npos;
        }},
        {"empty_storage", {}, Boolean, [&](auto) { return fs::is_empty(home); }},
        {"offer", {String}, String, [&](auto args) -> ScriptValue {
            const auto *row = offer(args[0]);
            if (!row || !row->mission.contactTerms) return std::string{};
            return std::to_string(row->mission.id) + " " + std::to_string(row->mission.payment) + " " +
                   std::to_string(row->mission.contactTerms->maximumPayment);
        }},
        {"target_has_file", {String}, Boolean, [&](auto args) {
            const auto *row = offer(args[0]);
            const auto *host = row ? opening->state()->findHost(row->mission.target) : nullptr;
            return host && host->files && std::ranges::any_of(host->files->entries(), [&](const auto &file) {
                return file && file->data.title == row->mission.data;
            });
        }},
        {"campaign_program_version", {String}, Number, [&](auto args) -> double {
            return opening->state()->campaignProgramVersion(std::get<std::string>(args[0])).value_or(-1.f);
        }},
        {"campaign_faction", {}, Integer, [&](auto) -> std::int64_t {
            return opening->state()->campaignState.get(baseCampaignOwner, campaignFactionKey).value_or(-2);
        }},
        {"random_seed", {}, Integer, [&](auto) -> std::int64_t {
            return std::get<std::uint32_t>(opening->state()->randomSeed.value());
        }},
        {"scene_deadline", {Integer, Integer, Boolean}, Integer, [&](auto args) -> std::int64_t {
            return sceneEntry(args).date;
        }},
        {"scene_sequence", {Integer, Integer, Boolean}, Integer, [&](auto args) -> std::int64_t {
            return sceneEntry(args).sequence;
        }},
        {"publish", {}, Nil, [&](auto) -> ScriptValue {
            require(opening.has_value(), "Missing fixture opening");
            opening->registerOpeningPlayer({"OpeningAgent", "startup-private-key"}, *selected);
            const GatewaySelection gateway{1, shared.defconMap};
            opening->selectOpeningGateway(gateway, resolveGatewayLocations(*selected, gateway.defcon).at(gateway.index));
            profile = opening->state()->profile;
            profile.stage = OnboardingProfile::Stage::GatewaySelected;
            const OnboardingProfiles profiles(home);
            require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
                    "Could not create opening fixture profile");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
            opening->finishOpeningMenus(profile, *selected);
            GameSession game;
            game.publish(*opening, *selected);
            publishedBoard = game.state()->missionBoard;
            return {};
        }},
        {"reopen", {String}, Nil, [&](auto args) -> ScriptValue {
            const auto &fixture = std::get<std::string>(args[0]);
            auto content = fixture.empty() ? nullptr : load(fixture);
            opening.emplace(prepareSession(storage, content ? *content : *selected, profile, {}, {}, nullptr, reader));
            restoredSelection = std::move(content);
            return {};
        }},
        {"same_saved_board", {}, Boolean, [&](auto) { return opening->state()->missionBoard == publishedBoard; }},
    });
    scenario.invoke("run");
}

void verifyOpeningPhaseFlows(const fs::path &root, const fs::path &base, const CatalogLoginData &shared,
                             const SessionState &saved) {
    const auto reader = shared.resources->reader();
    const auto reordered = ContentSet::load({base, root / "boot-fixtures/late-world-plot-first"}, &shared.data);
    const auto home = root / "opening-phase-flows";
    require(fs::create_directory(home), "Could not create late world fixture directory");
    const SessionStorage storage(home);
    unsigned offerObservations = 0;
    const auto opening = prepareUnregisteredOpening(storage, reordered, shared.defconMap, SessionRandom(12345), reader, 100,
        [&](const SessionState &candidate) {
            ++offerObservations;
            require(candidate.companyWorld && candidate.mail && candidate.missionBoard && candidate.missionBoard->offers.empty() &&
                        candidate.missionBoard->nextMissionId == 1,
                    "Initial offer observer must see the prepared board before generation");
        });
    require(offerObservations == 1, "Initial offer preparation must notify its observer once");
    const auto &world = *opening.state()->companyWorld;
    const auto arc = std::ranges::find(world.companies, "ARC", &SessionCompany::name);
    const auto authored = std::ranges::find(world.companies, "Copper Lab", &SessionCompany::name);
    require(arc < authored && authored != world.companies.end() &&
                std::ranges::all_of(world.computers, [](const auto &computer) { return computer.logs.has_value(); }),
            "Selected late world flow lost birth order or log banks");

    const auto verifyRejected = [&](auto prepare, std::string_view message) {
        const auto before = snapshot(home);
        bool rejected = false;
        try {
            prepare();
        } catch (const std::runtime_error &error) {
            if (std::string_view(error.what()) != message) throw;
            rejected = true;
        }
        require(rejected && snapshot(home) == before, "Invalid phase order succeeded or wrote a partial opening");
    };
    const auto duplicate = root / "boot-fixtures/late-world-duplicate";
    const auto earlyCampaign = root / "boot-fixtures/opening-schedule-too-early";
    const auto earlyHistory = root / "boot-fixtures/opening-history-too-early";
    const auto earlyOffers = root / "boot-fixtures/opening-offers-too-early";
    const auto earlySchedule = root / "boot-fixtures/new-world-schedule-too-early";
    const auto rejectedSweep = root / "boot-fixtures/opening-rejected-sweep";
    for (const auto &[pack, message] : std::array{
             std::pair{duplicate, "Late world opening step is unavailable"},
             std::pair{earlyCampaign, "Opening schedule step is unavailable"},
             std::pair{earlyHistory, "Opening actors step is unavailable"},
             std::pair{earlyOffers, "Opening missions step is unavailable"},
             std::pair{earlySchedule, "New session world step is unavailable"},
             std::pair{rejectedSweep, "World sweep evaluation failed"}}) {
        const auto invalid = ContentSet::load({base, pack}, &shared.data);
        verifyRejected([&] {
            (void)prepareUnregisteredOpening(storage, invalid, shared.defconMap, SessionRandom(12345), reader, 100);
        }, message);
    }

    const auto earlyRegistration = root / "boot-fixtures/opening-register-too-early";
    const auto invalidCheckpoint = ContentSet::load({base, earlyRegistration}, &shared.data);
    auto checkpoint = saved.profile;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Could not create the finalization fixture checkpoint");
    const auto mask = loadSessionMask(invalidCheckpoint, reader, saved.profile.gateway.defcon);
    const CompanyWorldSource source{[&] { return mask; }, [read = reader](std::string_view key) { return read.read(key); }};
    verifyRejected([&] {
        (void)prepareSession(storage, invalidCheckpoint, saved.profile, [&](auto stop) {
            return createOpeningSession(invalidCheckpoint, saved.profile, mask, SessionRandom(12345), std::move(stop));
        }, {}, &source, reader);
    }, "Opening finalization step is unavailable");

    const auto unusedFlows = ContentSet::load(
        {base, duplicate, earlyCampaign, earlyHistory, earlyOffers, earlySchedule, earlyRegistration, rejectedSweep}, &shared.data);
    const auto restored = prepareSession(*shared.sessions, unusedFlows, saved.profile, {}, {}, nullptr, reader);
    require(restored.state()->sameWorld(saved), "Restore reran an opening phase or changed captured facts");
}

struct OpeningInquiryOptions {
    bool recordConnect = true;
    bool recordDisconnect = true;
    bool sweepFirst = false;
};

void verifyInquiryBeforeRegistration(const fs::path &home, const ContentSet &content,
                                     const Resources::Reader &reader, bool defcon, OpeningInquiryOptions options = {}) {
    require(fs::create_directory(home), "Could not create the pre-registration inquiry directory");
    const SessionStorage storage(home);
    constexpr std::uint32_t menuStart = 100;
    auto opening = prepareUnregisteredOpening(storage, content, defcon, SessionRandom(203), reader, menuStart);
    const auto cutover = opening.state()->date;
    const auto inquiry = campaignEvent(*opening.state(), {1, 2});
    require(inquiry.date <= cutover && opening.state()->unregisteredOpening() && opening.state()->plotAgents.empty(),
            "The opening fixture must reach a due inquiry before dispatch or registration");

    opening.updateOpeningMenus(menuStart + 1001);
    const auto &leadState = *opening.state();
    const auto sweepDate = cutover + (options.sweepFirst ? 0 : 1);
    require(leadState.date == cutover + 1 && leadState.unregisteredOpening() && leadState.uplinkRating == 0 &&
                leadState.worldNextUpdate == sweepDate + 2 &&
                leadState.plotPhase == PlotScene{1, 2} && leadState.plotAgents.size() == 2 && fs::is_empty(home),
            "The first menu sweep did not run the inquiry on the private unregistered world");
    const auto roles = leadState.plotAgents;
    require(roles.at("opening-lead") != roles.at("opening-runner-up"), "The inquiry reused one Agent for both roles");
    const auto *lead = leadState.findPerson(roles.at("opening-lead"));
    const auto *runner = leadState.findPerson(roles.at("opening-runner-up"));
    require(lead && runner && leadState.plotPersonNames.size() == 2 &&
                leadState.plotPersonNames.at("opening-lead") == lead->name &&
                leadState.plotPersonNames.at("opening-runner-up") == runner->name,
            "The inquiry did not preserve the selected Agents' real names");
    const auto *computer = lead ? leadState.findComputer(lead->localHost) : nullptr;
    require(computer && computer->layout == ComputerLayout::PlotPersonal && computer->passwordChallenge && leadState.news &&
                computer->passwordChallenge->difficulty == 50 &&
                std::ranges::count_if(*leadState.news, [&](const auto &story) {
                    const auto *headline = std::get_if<SessionText>(&story.headline);
                    return story.date == sweepDate && headline && headline->key == "hacker-elite:plot.inquiry.headline";
                }) == 1, "The pre-registration inquiry lost the lead's home or dated bulletin");
    const auto homeAddress = computer->address;
    const auto phaseDate = leadState.date;
    const auto followUp = campaignEvent(leadState, {1, 3});
    const auto earliest = sweepDate + 4 * 86400;
    require(followUp.date >= earliest && followUp.date <= earliest + 11 * 3600 &&
                (followUp.date - earliest) % 3600 == 0, "The inquiry queued the wrong follow-up deadline");

    opening.registerOpeningPlayer({"InquiryAgent", "startup-private-key"}, content);
    const auto &registered = *opening.state();
    const auto *registeredHome = registered.findComputer(homeAddress);
    require(!registered.unregisteredOpening() && registered.uplinkRating == 1 && registered.plotAgents == roles &&
                registered.plotPhase == PlotScene{1, 2} && registered.date == phaseDate && registeredHome &&
                registeredHome->layout == ComputerLayout::PlotPersonal && registeredHome->passwordChallenge &&
                registeredHome->passwordChallenge->difficulty == 50 && campaignEvent(registered, {1, 3}) == followUp &&
                fs::is_empty(home), "Registration lost the inquiry or published before gateway selection");

    const GatewaySelection gateway{1, defcon};
    opening.selectOpeningGateway(gateway, resolveGatewayLocations(content, defcon).at(gateway.index));
    auto profile = opening.state()->profile;
    profile.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
            "Could not create the pre-registration inquiry profile");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    const auto publicAddress = opening.state()->initializedWorld->roles.at(InitializedComputerRole::UplinkPublic);
    const auto beforeBoot = opening.state()->findComputer(publicAddress)->logs->entries();
    const auto openingDate = GameDate::fromFields({2010, 2, 24, 0, 0, 0})->seconds();
    const AccessLog connect{openingDate, "127.0.0.1", "PLAYER", 2, 0};
    require(std::ranges::count(beforeBoot, AccessLogPair{connect, connect}) == (options.recordConnect ? 1 : 0),
            "Opening did not honor the selected public connection policy");
    const AccessLog disconnect{opening.state()->date, "127.0.0.1", "PLAYER", 3, 0};
    const auto randomSeed = opening.state()->randomSeed;
    opening.finishOpeningMenus(profile, content);
    const auto beforeSave = *opening.state();
    const auto &afterBoot = beforeSave.findComputer(publicAddress)->logs->entries();
    if (options.recordDisconnect) {
        require(afterBoot.size() == beforeBoot.size() + 1 &&
                    std::ranges::equal(beforeBoot, afterBoot | std::views::take(beforeBoot.size())) &&
                    afterBoot.back() == AccessLogPair{disconnect, disconnect},
                "Starting gateway boot did not record exactly one paired public-server disconnect");
    } else {
        require(afterBoot == beforeBoot, "Opening handoff ignored the selected menu disconnect policy");
    }
    require(beforeSave.randomSeed == randomSeed && !beforeSave.connected &&
                beforeSave.route == std::vector<std::string>{"127.0.0.1"},
            "Opening handoff changed RNG or opened a live route");
    opening.finishOpeningMenus(profile, content);
    require(opening.state()->sameWorld(beforeSave), "Retrying the boot handoff changed the prepared disconnect");
    GameSession game;
    game.publish(opening, content);
    auto reopened = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    require(game.state()->generation == 1 && game.state()->sameWorld(beforeSave) && reopened.state()->sameWorld(*game.state()),
            "The pre-registration inquiry changed on first save or reopen");
}

void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &fallback, StartupScope scope) {
    const SdlLifetime sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite session startup", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto sharedData = [&](std::string_view pack = {}, std::string locale = "en", bool dateOnly = false) {
        std::vector<std::string> args{"test",       "--login",      "macos",      utf8(root),
                                      utf8(data),   utf8(base),     "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(fallback), "--locale",   locale};
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        std::vector<fs::path> packs{base};
        if (!pack.empty())
            packs.push_back(root / "boot-fixtures" / pack);
        if (dateOnly)
            packs.push_back(root / "boot-fixtures/date-only");
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        return shared;
    };
    if (scope == StartupScope::InitialMissionRules || scope == StartupScope::OpeningCampaignRule ||
        scope == StartupScope::Full) {
        const auto shared = sharedData();
        if (scope != StartupScope::OpeningCampaignRule)
            verifyOpeningRules(root, base, *shared, "initial_offer_rules.lua");
        if (scope != StartupScope::InitialMissionRules) {
            verifyOpeningRules(root, base, *shared, "opening_campaign_rule.lua");
            verifyOpeningRules(root, base, *shared, "legacy_campaign_values.lua");
        }
        if (scope != StartupScope::Full) return;
    }
    const auto click = [&](Frontend &frontend, SDL_Rect area, std::uint32_t now) {
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.windowID = SDL_GetWindowID(window.get());
        event.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), area.x + area.w / 2.f, area.y + area.h / 2.f,
                                            &event.button.x, &event.button.y));
        frontend.event(event, now);
    };
    struct MenuWaits { std::uint32_t registration = 0, gateway = 0; };
    const auto reachExplanation = [&](Frontend &frontend, std::string_view name, unsigned gateway = 0,
                                      MenuWaits waits = {}) {
        click(frontend, frontend.login()->controls.buttons.get("newgame")->bounds,Test::initialTime(Test::onboardingTime(100)));
        Test::finishInitialLoading(frontend,Test::initialTime(Test::onboardingTime(100)));
        require(frontend.about() != nullptr, "Loading did not enter About");
        click(frontend, frontend.about()->buttons.get("publicserver_ok")->bounds, Test::onboardingTime(102));
        frontend.update(Test::onboardingTime(1102));
        click(frontend, frontend.publicMenu()->buttons.get("publicserver_option1")->bounds, Test::onboardingTime(1103));
        click(frontend, frontend.membership()->buttons.get("publicserver_continue")->bounds, Test::onboardingTime(1104));
        if (waits.registration) {
            const auto beforeForm = snapshot(root / "active");
            // Deliver the acceptance click before the final idle frame.
            for (std::uint32_t elapsed = 1001; elapsed < waits.registration; elapsed += 1001)
                frontend.update(Test::onboardingTime(1104) + elapsed);
            require(frontend.registration() && !frontend.registrationDraft() && !frontend.session() &&
                        snapshot(root / "active") == beforeForm,
                    "Waiting on the registration form published a Player or wrote a save");
        }
        auto input = frontend.registration()->input();
        require(input->replace("registration_name", std::string(name)) &&
                    input->replace("registration_password", "startup-private-key") &&
                    input->replace("registration_password2", "startup-private-key"),
                "Could not fill registration");
        const auto acceptedAt = Test::onboardingTime(1105) + waits.registration;
        click(frontend, frontend.registration()->buttons.get("registration_done")->bounds, acceptedAt);
        require(frontend.gateway() != nullptr, "Registration did not enter gateway map");
        const auto beforeChoice = snapshot(root / "active");
        for (std::uint32_t elapsed = 1001; elapsed <= waits.gateway; elapsed += 1001)
            frontend.update(acceptedAt + elapsed);
        require(!frontend.session() && snapshot(root / "active") == beforeChoice,
                "Waiting on the gateway picker published a private world");
        if (waits.gateway)
            require(!frontend.animating() && frontend.waitTimeout(acceptedAt + waits.gateway) == 16,
                    "An idle gateway picker stopped waking the opening clock");
        const auto marker = "nearestgateway_location " + std::to_string(gateway);
        click(frontend, frontend.gateway()->buttons.get(marker)->bounds, acceptedAt + waits.gateway + 1);
        require(frontend.explanation() && frontend.onboardingProfile() && !frontend.session(),
                "Selected checkpoint did not precede session startup");
    };
    const auto start = [&](Frontend &frontend, std::uint32_t wait = 0) {
        const auto now = Test::onboardingTime(1107) + wait;
        click(frontend, frontend.explanation()->buttons.get("gateway_done")->bounds, now);
        Test::finishGatewayConnection(frontend, now);
    };
    const auto retry = [&](Frontend &frontend, std::uint32_t now) {
        require(frontend.connection() && frontend.connection()->buttons.get("gateway_retry"),
                "Failed startup has no explicit Retry");
        frontend.connection()->messages.close();
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = SDL_GetWindowID(window.get());
        event.key.key = SDLK_KP_ENTER;
        frontend.event(event, now);
    };
    const auto leave = [&](Frontend &frontend, std::uint32_t now) {
        if (frontend.desktop()) {
            frontend.desktop()->messages().close();
            click(frontend, frontend.desktop()->buttons().get("hud_mainmenu")->bounds, now);
        } else if (frontend.boot()) {
            frontend.boot()->messages.close();
            click(frontend, frontend.boot()->buttons.get("onboarding_return")->bounds, now);
        } else {
            frontend.connection()->messages.close();
            click(frontend, frontend.connection()->buttons.get("onboarding_return")->bounds, now);
        }
        require(frontend.login() && !frontend.boot() && !frontend.connection() && !frontend.session() &&
                    !frontend.onboardingProfile(),
                "Return retained live session/startup ownership");
    };
    const auto removeAgent = [&](std::string_view name) {
        for (const auto suffix : {".usr", ".tmp", ".state0", ".state1"})
            fs::remove(root / "active" / (std::string(name) + suffix));
    };
    const auto deliveredStarter = [](const SessionState &state) {
        return std::ranges::count_if(state.messages, [&](const auto &message) {
            return message.subject.key == "hacker-elite:session.mail.welcome.subject" &&
                message.date <= state.date && message.codes.size() == 1;
        }) == 1 && std::ranges::count_if(state.missions, [](const auto &mission) {
            return mission.description.key == "hacker-elite:session.mission.test.description" &&
                mission.contactTerms.has_value();
        }) == 1;
    };
    const auto mask = root / "graphics/worldmaplarge_mask_defcon.tif", parked = root / "parked-mask.tif";
    const auto authoredFile = root / "data/lans/dispatch.txt";
    fs::create_directories(authoredFile.parent_path());
    const auto mountAuthored = [&] { fs::copy_file(root / "authored-lan.txt", authoredFile); };
    const auto original = snapshot(root / "active");
    {
        mountAuthored();
        auto shared = sharedData();
        if (scope == StartupScope::CounterAttackResume) {
            verifyCounterAttackResume(root, *shared->content, shared->resources->reader());
            std::cout << "CounterAttack passed from the earned raid checkpoint\n";
            return;
        }
        if (scope == StartupScope::GrandTourResume) {
            verifyGrandTourResume(root, *shared->content, shared->resources->reader());
            std::cout << "GrandTour passed from the paid ShinyHammer checkpoint\n";
            return;
        }
        if (scope == StartupScope::Full || scope == StartupScope::AuthoredLan) {
            const auto activity = ContentSet::load({base, root / "boot-fixtures/activity-custom"}, &shared->data);
            const auto failedInfection = ContentSet::load({base, root / "boot-fixtures/activity-infection-error"}, &shared->data);
            const auto shutdownOnly = ContentSet::load({base, root / "boot-fixtures/activity-infection-effects"}, &shared->data);
            const auto declinedTransmission = ContentSet::load({base, root / "boot-fixtures/transmission-declined"}, &shared->data);
            const auto failedTransmission = ContentSet::load({base, root / "boot-fixtures/transmission-error"}, &shared->data);
            const auto outbreak = ContentSet::load({base, root / "boot-fixtures/outbreak-observer"}, &shared->data);
            const auto failedOutbreak = ContentSet::load({base, root / "boot-fixtures/outbreak-error"}, &shared->data);
            verifyComputerActivity(*shared->content, activity, failedInfection, shutdownOnly,
                                   declinedTransmission, failedTransmission, outbreak, failedOutbreak);
        }
        if (scope == StartupScope::Campaign) {
            constexpr std::uint32_t startedAt = 100;
            const auto reader = shared->resources->reader();
            const auto inquiryContent = ContentSet::load({base, root / "boot-fixtures/inquiry-at-cutover"}, &shared->data);
            verifyInquiryBeforeRegistration(root / "pre-registration-inquiry", inquiryContent, reader, shared->defconMap);
            for (const auto elapsed : {1000u, 1001u}) {
                auto opening = prepareUnregisteredOpening(*shared->sessions, *shared->content,
                    shared->defconMap, SessionRandom(12345), reader, startedAt);
                const auto cutover = opening.state()->date;
                require(opening.state()->worldNextUpdate < cutover && opening.state()->unregisteredOpening(),
                        "Warm-up dispatched the first live sweep before the opening returned");
                opening.updateOpeningMenus(startedAt + elapsed);
                const auto firstLiveDate = cutover + (elapsed == 1001);
                require(opening.state()->date == firstLiveDate && opening.state()->worldNextUpdate == firstLiveDate + 2 &&
                            opening.state()->unregisteredOpening(),
                        "The first menu sweep did not use its clock advance before registration");
            }
        }
        if (scope == StartupScope::Full) {
            verifyRegistrationFlow(root, base, *shared);
            for (const std::string_view variant : {"", "checkpoint-disconnect-only", "opening-sweep-first",
                                                   "opening-no-public-connection", "population-skips-public-connection"}) {
                std::vector<fs::path> packs{base, root / "boot-fixtures/inquiry-at-cutover"};
                if (!variant.empty()) packs.push_back(root / "boot-fixtures" / variant);
                const auto content = ContentSet::load(packs, &shared->data);
                const bool connected = variant != "opening-no-public-connection" &&
                                       variant != "population-skips-public-connection";
                verifyInquiryBeforeRegistration(root / (variant.empty() ? "opening-disconnect" : variant),
                                                 content, shared->resources->reader(), shared->defconMap,
                                                 {.recordConnect = connected,
                                                  .recordDisconnect = connected && variant != "checkpoint-disconnect-only",
                                                  .sweepFirst = variant == "opening-sweep-first"});
            }
        }
        unsigned openingStarts = 0;
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(0)),
                          &SessionStorage::save, [&] { ++openingStarts; return SessionRandom(12345); });
        constexpr MenuWaits waits{.registration=4004, .gateway=4004};
        constexpr auto wait = waits.registration + waits.gateway;
        reachExplanation(frontend, "Fresh", 1, waits);
        std::weak_ptr<Button> previous = frontend.explanation()->buttons.get("gateway_done");
        start(frontend, wait);
        require(frontend.boot() && !frontend.connection() && previous.expired() && frontend.session() &&
                    !frontend.failed(),
                "Published session did not replace the preceding owners with real boot");
        const auto &state = *frontend.session();
        require(state.generation == 1 && !state.bootComplete && !state.connected &&
                    state.route == std::vector<std::string>{"127.0.0.1"} && deliveredStarter(state),
                "New session lost its boot checkpoint or one-time initial delivery");
        const auto cutoff = GameDate::fromFields({2010, 3, 24, 0, 0, 0})->seconds();
        const auto welcome = std::ranges::find_if(state.messages, [](const auto &message) {
            return message.subject.key == "hacker-elite:session.mail.welcome.subject";
        });
        const auto &roles = state.initializedWorld->roles;
        require(state.links == std::vector<std::string>{roles.at(InitializedComputerRole::UplinkTest),
                    roles.at(InitializedComputerRole::UplinkInternal), state.account.bank,
                    roles.at(InitializedComputerRole::InterNic), roles.at(InitializedComputerRole::UplinkPublic)},
                "Registration did not prepend the bank, welcome and test-assignment links in delivery order");
        const auto interestDeadline = welcome->date > cutoff ? cutoff + 30 * 86400 : cutoff;
        // One second at warm-up cutover, one live step before membership, three at the form.
        require(welcome->date % 60 == 5 && openingStarts == 1,
                "Registration did not use the world date of the last idle frame");
        require(welcome->date >= cutoff && state.worldNextUpdate >= state.date && state.worldNextUpdate <= state.date + 2 &&
                    state.worldSchedule && state.loanInterestNext == interestDeadline &&
                    state.account.loan == 3000 && state.account.balance == 3000 && state.uplinkRating == 1,
                "First save lost the pre-registration sweep or registered the account before interest ran");
        require(state.date >= welcome->date + 7 && state.profile.gateway.index == 1 &&
                    state.findHost("127.0.0.1")->location == resolveGatewayLocations(*shared->content, state.profile.gateway.defcon)[1],
                "The first save lost the menu-time sweeps or selected gateway location");
        const auto saved = snapshot(root / "active");
        const auto written = shared->sessions->load(state.profile, *shared->content);
        require(written && written->state.generation == 1 && written->state.sameWorld(state),
                "The first save did not retain the complete world candidate before boot");
        if (scope == StartupScope::Act1InquiryReportNotifications || scope == StartupScope::Campaign) {
            verifyAct1InquiryReportsOrdinaryNotifications(*shared->content, shared->resources->reader(), state);
            if (scope == StartupScope::Act1InquiryReportNotifications) {
                std::cout << "Saved Act 1 inquiry reports and ordinary notification orders passed\n";
                return;
            }
        }
        if (scope == StartupScope::Act3IncidentNotifications || scope == StartupScope::Campaign) {
            verifyAct3IncidentOrdinaryNotifications(*shared->content, shared->resources->reader(), state, state.date);
            if (scope == StartupScope::Act3IncidentNotifications) {
                std::cout << "Saved Act 3 incident and ordinary notification orders passed\n";
                return;
            }
        }
        if (scope == StartupScope::Act3VersionReportNotifications || scope == StartupScope::Campaign) {
            verifyVersionReportOrdinaryNotifications(*shared->content, shared->resources->reader(), state, state.date);
            const auto selected = ContentSet::load({base, root / "boot-fixtures/report-entries"}, &shared->data);
            auto authored = state;
            authored.setCampaignProgramVersion("faith", 0.2f);
            for (const std::size_t expected : {2, 4}) {
                runPlotScene(selected, authored, *authored.worldSchedule, {3, 2}, {});
                require(authored.campaignVersionReportEntries() == expected && authored.campaignVersionReport.size() == 1,
                        "The replacement scene did not choose its report entry count");
                const auto bytes = encodeSessionRecord(authored, selected);
                auto restored = decodeSessionRecord(bytes, authored.profile, selected);
                require(restored.sameWorld(authored), "The selected report count changed on reload");
                authored = std::move(restored);
            }
            const auto priorReport = authored;
            bool rejected = false;
            try {
                runPlotScene(selected, authored, *authored.worldSchedule, {3, 2}, {});
            } catch (const std::runtime_error &) {
                rejected = true;
            }
            require(rejected && authored.sameWorld(priorReport),
                    "An invalid report count changed the saved report");
            if (scope == StartupScope::Act3VersionReportNotifications) {
                std::cout << "Saved Act 3 version report and ordinary notification orders passed\n";
                return;
            }
        }
        if (scope == StartupScope::Act3FindingsNotifications) {
            verifyFindingsOrdinaryNotifications(*shared->content, shared->resources->reader(), state, state.date);
            std::cout << "Saved Act 3 findings and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::Act3InvestigationNotifications) {
            verifyInvestigationOrdinaryNotifications(*shared->content, shared->resources->reader(), state, state.date);
            std::cout << "Saved Act 3 investigation and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::Act4TracerNotifications) {
            verifyTracerOrdinaryNotifications(*shared->content, shared->resources->reader(), state, state.date);
            std::cout << "Saved Act 4 Tracer and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::Act4DarwinNotifications) {
            verifyDarwinOrdinaryNotifications(*shared->content, shared->resources->reader(), state, state.date);
            std::cout << "Saved Act 4 Darwin and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::Act4JuryNotifications) {
            verifyJuryOrdinaryNotifications(*shared->content, shared->resources->reader(), state, state.date);
            std::cout << "Saved Act 4 Jury and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::Act4InfiltrationNotifications) {
            const auto reader = shared->resources->reader();
            const CompanyWorldSource source{[&] { return loadSessionMask(*shared->content, reader, state.profile.gateway.defcon); },
                [&](std::string_view key) { return reader.read(key); }};
            auto server = prepareFileServer(*shared->content, state, "Arunmor", source);
            verifyArunmorDeliveryOrdinaryNotifications(*shared->content, reader, std::move(server.state), state.date,
                                                        ArunmorDelivery::Infiltration);
            std::cout << "Saved Act 4 Infiltration and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::Act4ShinyHammerNotifications) {
            verifyShinyHammerOrdinaryNotifications(*shared->content, shared->resources->reader(), state, state.date);
            std::cout << "Saved Act 4 ShinyHammer and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::Act4ResultNotifications || scope == StartupScope::Campaign) {
            verifyAct4ResultOrdinaryNotifications(*shared->content, shared->resources->reader(), state);
            if (scope == StartupScope::Act4ResultNotifications) {
                std::cout << "Saved Act 4 result bulletins and ordinary notification orders passed\n";
                return;
            }
        }
        if (scope == StartupScope::Act5LaunchWarningNotifications) {
            verifyLaunchWarningOrdinaryNotifications(*shared->content, shared->resources->reader(), state, state.date);
            std::cout << "Saved Act 5 launch warning and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::Act5OutbreakReportNotifications || scope == StartupScope::Act6InvestigationNotifications) {
            auto unaligned = state;
            unaligned.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
            auto schedule = std::move(*unaligned.worldSchedule);
            unaligned.worldSchedule.reset();
            (void)runPlotScene(*shared->content, unaligned, schedule, {5, 2}, {});
            require(unaligned.plotPhase == PlotScene{5, 2}, "The focused outbreak report requires the unaligned launch");
            const auto reader = shared->resources->reader();
            if (scope == StartupScope::Act6InvestigationNotifications) {
                verifyRevelationAftermath(*shared->content, std::move(unaligned), std::move(schedule), {5, 4}, "outbreak", &reader);
                std::cout << "Saved Act 6 investigation and ordinary notification orders passed\n";
            } else {
                unaligned.worldSchedule = std::move(schedule);
                verifyOutbreakReportOrdinaryNotifications(*shared->content, reader, unaligned);
                std::cout << "Saved Act 5 outbreak report and ordinary notification orders passed\n";
            }
            return;
        }
        if (scope == StartupScope::Act5CloseWindowNotifications) {
            for (const auto faction : {-1, 1}) {
                auto checkpoint = state;
                checkpoint.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
                checkpoint.worldSchedule->insertPlotScene(state.date, {5, 6});
                checkpoint.worldSchedule->insertPlotScene(state.date + 60, {5, 5});
                verifyCloseWindowOrdinaryNotifications(*shared->content, shared->resources->reader(), std::move(checkpoint));
            }
            std::cout << "Saved Act 5 close window and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::ArcLaunchNotifications) {
            verifyArcLaunchOrdinaryNotifications(*shared->content, shared->resources->reader(), state);
            std::cout << "ARC launch and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::ArcEndingTie) {
            verifyGeneratedArcEndingTie(*shared->content, shared->resources->reader(), state);
            std::cout << "Generated ARC ending tie passed\n";
            return;
        }
        if (scope == StartupScope::QueuedOpeningNotifications) {
            verifyQueuedOpeningScene(root, *shared->content, state, shared->resources->reader(), true);
            std::cout << "Saved queued opening scene and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::OpeningInquiryNotifications) {
            verifyShippedFirstScene(root, *shared->content, state, shared->resources->reader(), scope);
            std::cout << "Saved opening inquiry and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::Act2CounterofferNotifications) {
            verifyShippedFirstScene(root, *shared->content, state, shared->resources->reader(), scope);
            std::cout << "Saved Maiden Flight counteroffer and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::Act2ArunmorLaunchNotifications) {
            verifyShippedFirstScene(root, *shared->content, state, shared->resources->reader(), scope);
            std::cout << "Saved first Arunmor launch and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::InquiryClosureNotifications) {
            verifyShippedFirstScene(root, *shared->content, state, shared->resources->reader(), scope);
            std::cout << "Saved inquiry closure and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::InquiryWarningNotifications) {
            verifyShippedFirstScene(root, *shared->content, state, shared->resources->reader(), scope);
            std::cout << "Saved inquiry warning and ordinary notification orders passed\n";
            return;
        }
        if (scope == StartupScope::GrandTourJourney || scope == StartupScope::InquiryTie) {
            verifyShippedFirstScene(root, *shared->content, state, shared->resources->reader(), scope);
            std::cout << (scope == StartupScope::GrandTourJourney ? "GrandTour journeys passed\n" :
                                                                 "Saved inquiry callback orders passed\n");
            return;
        }
        if (scope == StartupScope::Campaign || scope == StartupScope::DirectoryAssignmentNotifications) {
            verifyDirectoryAssignmentOrdinaryNotifications(*shared->content, shared->resources->reader(), state);
            if (scope == StartupScope::DirectoryAssignmentNotifications) {
                std::cout << "Earned Directory assignment and ordinary notification orders passed\n";
                return;
            }
        }
        if (scope == StartupScope::Campaign || scope == StartupScope::DirectoryRetirementNotifications) {
            for (const bool retirementFirst : {true, false})
                verifyDirectoryFollowUpWithAgentBirths(*shared->content, state, shared->resources->reader(), retirementFirst,
                                                       DirectoryFollowUpBatch::OrdinaryNotifications);
            if (scope == StartupScope::DirectoryRetirementNotifications) {
                std::cout << "Saved Directory retirement and ordinary notification orders passed\n";
                return;
            }
        }
        if (scope == StartupScope::Campaign || scope == StartupScope::DirectoryTie) {
            for (const bool retirementFirst : {true, false})
                verifyDirectoryFollowUpWithAgentBirths(*shared->content, state, shared->resources->reader(), retirementFirst);
            if (scope == StartupScope::DirectoryTie) {
                std::cout << "Both saved Directory and Agent attempt orders passed\n";
                return;
            }
        }
        {
            auto menuWorld = state;
            menuWorld.generation = 0;
            menuWorld.loanInterestNext = menuWorld.date;
            menuWorld.worldNextUpdate = menuWorld.date;
            ++menuWorld.date;
            auto &schedule = *menuWorld.worldSchedule;
            std::erase_if(schedule.events, [](const auto &event) {
                return isLoanInterestEvent(event);
            });
            schedule.insertPack(*menuWorld.loanInterestNext, Test::basePackEvent("loan-interest"));
            const auto reader = shared->resources->reader();
            const CompanyWorldSource source{[&] { return loadSessionMask(*shared->content, reader, menuWorld.profile.gateway.defcon); },
                                            [&](std::string_view key) { return reader.read(key); }};
            SessionSecurity security(*shared->content, menuWorld, {}, reader);
            security.advanceOpening(menuWorld, source);
            require(menuWorld.account.loan == 3050 && menuWorld.account.balance == state.account.balance &&
                        menuWorld.loanInterestNext == state.date + 30 * 86400 &&
                        std::ranges::count_if(menuWorld.messages, [](const auto &message) {
                            return message.subject.key == "hacker-elite:loan-interest.subject";
                        }) == 1,
                    "Gateway onboarding skipped interest on the registered Player's loan");
        }
        verifyTwoTimedShutdowns(*shared->content, shared->resources->reader(), state);
        verifyTimedTransmissionWithBypass(*shared->content, shared->resources->reader(), state);
        if (scope == StartupScope::Campaign) {
            verifyTimedTransmissionRelease(*shared->content, shared->resources->reader(), state);
            verifySignedOutbreakHandoff(*shared->content, shared->resources->reader(), state);
            verifyCounterAttackLaunchRelease(*shared->content, shared->resources->reader(), state);
            verifyArcLaunchOrdinaryNotifications(*shared->content, shared->resources->reader(), state);
            verifyGeneratedArcEndingTie(*shared->content, shared->resources->reader(), state);
            verifyQueuedOpeningScene(root, *shared->content, state, shared->resources->reader());
            verifyShippedFirstScene(root, *shared->content, state, shared->resources->reader(), scope);
            std::cout << "Shipped campaign from generated first save through the ARC defeat passed\n";
            return;
        }
        std::size_t agentsWithCodes = 0;
        for (const auto &facts : state.financial->people) {
            const auto *person = state.findPerson(facts.person);
            const auto npc = std::ranges::find(state.npcWorld->people, facts.person, &SessionNpcPerson::person);
            require(person && npc != state.npcWorld->people.end() && facts.accounts.size() == 1,
                    "Opening did not save the person and NPC owner for a bank account");
            const auto &ref = facts.accounts.front();
            const auto logins = state.findComputer(ref.bank)->accounts();
            const auto login = std::ranges::find(logins, std::to_string(ref.number), &SessionComputerAccount::name);
            require(login != logins.end(), "Opening did not save the login for an NPC account");
            const SessionCode code{ref.bank, userIdAccessCode(login->name, login->password)};
            require(std::ranges::count(npc->codes, code) == (person->agent ? 1 : 0) &&
                        std::ranges::count(state.codes, code) == 0,
                    "Opening lost or shared an Agent's private bank code");
            if (person->agent) ++agentsWithCodes;
        }
        require(agentsWithCodes >= 30, "Opening omitted the generated Agents' bank codes");
        constexpr auto stockMarketAddress = "456.789.159.459";
        const auto *stockMarket = state.findComputer(stockMarketAddress);
        require(stockMarket && state.initializedWorld &&
                    state.initializedWorld->role(stockMarketAddress) == InitializedComputerRole::StockMarket &&
                    stockMarket->loginDifficulty == 120,
                "Stock market identity was absent from its first save");
        auto legacyMarket = written->state;
        legacyMarket.initializedWorld->roles.erase(InitializedComputerRole::StockMarket);
        recoverServiceRoles(*shared->content, legacyMarket, {});
        require(legacyMarket.sameWorld(written->state), "Legacy stock market recovery changed captured world facts");
        auto legacyNotices = written->state;
        const std::array notices{
            std::pair{InitializedComputerRole::OcpNotice, "265.125.767.1"},
            std::pair{InitializedComputerRole::SjGamesNotice, "849.23.459.24"},
            std::pair{InitializedComputerRole::UplinkCredits, "128.185.0.2"}
        };
        for (const auto &[role, address] : notices) {
            require(state.initializedWorld->role(address) == role && state.findComputer(address),
                    "New session omitted a fixed site notice");
            legacyNotices.initializedWorld->roles.erase(role);
        }
        recoverFixedNoticeRoles(*shared->content, legacyNotices);
        require(legacyNotices.sameWorld(written->state), "Legacy notice recovery changed captured world facts");
        constexpr auto introversion = "128.128.128.128";
        const auto *studio = state.findComputer(introversion);
        require(studio && studio->passwordChallenge && studio->passwordChallenge->difficulty == 30 &&
                    state.initializedWorld->role(introversion) == InitializedComputerRole::Introversion &&
                    !state.findHost(introversion)->listed,
                "First save omitted the hidden studio or its raw challenge");
        auto legacyStudio = written->state;
        legacyStudio.initializedWorld->roles.erase(InitializedComputerRole::Introversion);
        recoverServiceRoles(*shared->content, legacyStudio, {});
        require(legacyStudio.sameWorld(written->state), "Legacy studio recovery changed captured world facts");
        constexpr auto protovision = "284.345.42.283";
        const auto *games = state.findComputer(protovision);
        require(games && games->passwordChallenge == SessionPasswordChallenge{"joshua", -1} &&
                    state.initializedWorld->role(protovision) == InitializedComputerRole::Protovision,
                "First save omitted the game server or changed its fixed challenge");
        const auto &fixedCompanies = state.companyWorld->companies;
        const auto gameCompany = std::ranges::find(fixedCompanies, games->company, &SessionCompany::name);
        require(gameCompany != fixedCompanies.end() && gameCompany->type == 2 && gameCompany->stock &&
                    !gameCompany->mailboxTargetable && state.findComputer(gameCompany->publicHost),
                "First save omitted the fixed site's owning company or public service");
        const auto &actors = state.actorWorld->order;
        const auto mailbox = std::ranges::find(actors, SessionActorReference{MailboxActor{games->company}});
        require(mailbox != actors.end() && mailbox != actors.begin() &&
                    std::get_if<MailboxActor>(&*std::prev(mailbox)) &&
                    std::get<MailboxActor>(*std::prev(mailbox)).company == "Government" &&
                    state.actorFacts(*mailbox)->localHost == gameCompany->publicHost,
                "First save misplaced the fixed-site company mailbox");
        auto legacyGames = written->state;
        legacyGames.initializedWorld->roles.erase(InitializedComputerRole::Protovision);
        std::ranges::find(legacyGames.companyWorld->computers, protovision,
                          &SessionComputer::address)->passwordChallenge.reset();
        recoverProtovisionRole(*shared->content, legacyGames);
        require(legacyGames.sameWorld(written->state), "Game server recovery changed captured world facts");
        const auto openingDate = GameDate::fromFields({2010, 2, 24, 0, 0, 0})->seconds();
        const auto &openingPublic = state.initializedWorld->roles.at(InitializedComputerRole::UplinkPublic);
        for (const auto &[address, expected] : std::array{
            std::pair{std::string("127.0.0.1"), AccessLog{openingDate, "LOCAL", "PLAYER", 4, 0, {openingPublic}}},
            std::pair{openingPublic, AccessLog{openingDate, "127.0.0.1", "PLAYER", 2, 0, {}}}
        }) {
            const auto &logs = written->state.findComputer(address)->logs->entries();
            require(!logs.empty() && logs.front().visible == expected && logs.front().original == expected &&
                        std::ranges::count(logs, std::optional{expected}, &AccessLogPair::visible) == 1,
                    "First save lost or duplicated the paired opening connection");
        }
        const auto *bank = state.findFinancialBank(state.account.bank);
        require(!state.pendingPlayerBank && bank && bank->previousNumber() == state.account.number &&
                    bank->entries().size() == 1 && std::holds_alternative<CurrentFinancialAccount>(bank->entries().front().value) &&
                    state.financial->playerAccounts == std::vector<FinancialAccountReference>{{state.account.bank, state.account.number}} &&
                    std::ranges::count(state.links, state.account.bank) == 1,
                "The first save omitted the allocated bank cursor, current account or bank link");
        const auto &events = state.worldSchedule->events;
        const auto growth = std::ranges::find_if(events, [](const auto &event) {
            return isStatelessPackEvent(event, "hacker-elite", "company-growth");
        });
        require(growth != events.end() && growth->date > openingDate &&
                    std::ranges::any_of(state.missionBoard->offers, [openingDate](const auto &offer) {
                        return offer.date > openingDate;
                    }),
                "Opening omitted scheduled world growth or its recurring mission attempts");
        require(state.companyWorld.has_value(), "Normal startup did not publish its company world");
        const auto &world = *state.companyWorld;
        require(std::ranges::count_if(world.computers, [](const auto &computer) {
                    return computer.layout == ComputerLayout::LanRouter && computer.lanTopology.has_value();
                }) == 44 && std::ranges::count_if(world.computers, [](const auto &computer) {
                    return computer.security.type == 4 && computer.highSecurity.has_value();
                }) == 43 && std::ranges::count_if(world.computers, [](const auto &computer) {
                    return computer.layout == ComputerLayout::AccessTerminal;
                }) > 0 && written->state.companyWorld == state.companyWorld && written->state.hosts == state.hosts,
                "Normal startup did not publish and save the starting mainframes, LANs and access terminals");
        verifyAuthoredLan(state, 5);
        if (scope == StartupScope::Full) verifyOpeningPhaseFlows(root, base, *shared, written->state);
        require(state.actorWorld && !state.actorWorld->mailboxes.empty() &&
                    std::ranges::all_of(state.actorWorld->mailboxes, [](const auto &mailbox) {
                        return mailbox.localHost && mailbox.remoteHost == mailbox.localHost;
                    }) && written->state.actorWorld == state.actorWorld,
                "First save lost the starting location of an ordinary, authored or plot mailbox");
        verifyPlotCompanies(state, -100, false);
        verifyAgentDirectoryBank(state);
        const auto plotStart = GameDate::fromFields({2010, 3, 25, 0, 0, 0})->seconds();
        verifyOpeningPlot(state, 0.2f, plotStart, plotStart + 11 * 3600);
        verifyPlotSiteVisit(root, *shared->content, state.profile, shared->resources->reader(), "ARC");
        verifyFirstSaveCampaignHandoff(root, base, shared->data, state, shared->resources->reader());
        auto plotInput = state;
        plotInput.campaignPrograms.reset();
        plotInput.campaignState = {};
        plotInput.plotPhase.reset();
        plotInput.plotInfectionAttempts.reset();
        std::erase_if(plotInput.worldSchedule->events, [](const auto &event) { return event.plotScene().has_value(); });
        plotInput.randomSeed = 90817;
        const auto expectedDate = plotStart + 3600;
        const auto plotOnly = prepareOpeningPlot(*shared->content, plotInput, "hacker-elite:world.plot-opening");
        require(plotOnly.worldSchedule->pendingPlots == std::vector{PlotSceneEvent{expectedDate, plotInput.worldSchedule->nextSequence, 1, 2}} &&
                    plotOnly.worldSchedule->events == plotInput.worldSchedule->events &&
                    plotOnly.randomSeed == 1498041062u,
                "Opening scene did not consume exactly its scaled hour draw before warm-up");
        const auto customStart = ContentSet::load({base, root / "boot-fixtures/custom-opening-deadlines"}, &shared->data);
        const auto deadline = GameDate::fromFields({2010, 3, 26, 7, 0, 0})->seconds();
        const auto sequence = plotInput.worldSchedule->nextSequence;
        auto customOpening = prepareOpeningPlot(customStart, plotInput, "hacker-elite:world.plot-opening");
        const std::vector customDeadlines{PlotSceneEvent{deadline, sequence + 1, 7, 4},
                                          PlotSceneEvent{deadline + 60, sequence, 8, 3}};
        require(customOpening.worldSchedule->pendingPlots == customDeadlines && customOpening.randomSeed == plotInput.randomSeed,
                "The custom initializer lost its scene IDs, deadline order or RNG");
        selectPlotSceneDispatch(customStart, *customOpening.worldSchedule);
        require(customOpening.worldSchedule->pendingPlots == std::vector{customDeadlines.back()} &&
                    campaignEvent(customOpening, {7, 4}).sequence == sequence + 1,
                "Opening deadlines ignored the selected admission rule");
        runPlotScene(customStart, customOpening, *customOpening.worldSchedule, {7, 4}, {});
        require(customOpening.campaignState.get("org.example.opening-deadlines", "scene-ran") == customOpening.date,
                "The opening deadline did not reach its replacement scene");
        const auto restoredOpening = decodeSessionRecord(encodeSessionRecord(customOpening, customStart),
                                                         customOpening.profile, customStart);
        require(restoredOpening.sameWorld(customOpening) &&
                    restoredOpening.campaignVersionReportEntries() == 1 &&
                    restoredOpening.campaignProgramVersion("survey") == 3.25f &&
                    !restoredOpening.campaignProgramVersion("revelation") &&
                    restoredOpening.campaignVersionReport.size() == 1 &&
                    restoredOpening.campaignVersionReport.front().program == "survey" &&
                    restoredOpening.campaignVersionReport.front().label.key == "org.example.opening-deadlines:sample.text",
                "The custom version did not survive scene dispatch and save/reload");
        plotInput.campaignState.set("org.example.opening-deadlines", "skip", 1);
        const auto noScene = prepareOpeningPlot(customStart, plotInput, "hacker-elite:world.plot-opening");
        require(noScene.worldSchedule == plotInput.worldSchedule && noScene.randomSeed == plotInput.randomSeed,
                "An initializer with no deadlines acquired an engine-selected event");
        fs::remove(authoredFile);
        Resources reopened;
        reopened.load(root, ResourceVariant::MacOS);
        require(reopened.reader().list("data/lans/", ".txt").empty(), "Reopened mount retained the removed LAN definition");
        const auto precisionFile = authoredFile.parent_path() / "precision.txt";
        constexpr std::string_view precisionAddress = "111.402.77.10";
        const auto &dispatchLan = *state.findComputer(authoredAddress);
        {
            std::ofstream definition(precisionFile);
            definition << "NAME " << dispatchLan.name << "\nCOMPANY Precision Laboratory\nIP " << precisionAddress
                       << "\nXPOS 22\nYPOS 19\n"
                          "0 ROUTER 7 30 1 -1 -1 -1\n.\n.\n.\n.\n";
            require(bool(definition), "Could not write the precision LAN fixture");
        }
        Resources precision;
        precision.load(root, ResourceVariant::MacOS);
        const CompanyWorldSource precisionSource{
            [&] { return loadSessionMask(*shared->content, precision, state.profile.gateway.defcon); },
            [&](std::string_view key) { return precision.read(key); }};
        auto precisionWorld = state;
        // The first normal draw is 24.999999469..., which a binary32 store rounds to 25.
        precisionWorld.randomSeed = 445740;
        const auto imported = prepareAuthoredLans(*shared->content, precisionWorld, precisionSource, precision.reader());
        const auto *firstLan = imported.findComputer(authoredAddress);
        const auto *secondLan = imported.findComputer(precisionAddress);
        require(firstLan && *firstLan == dispatchLan && secondLan && secondLan->name == dispatchLan.name &&
                    secondLan->company == "Precision Laboratory" && secondLan->lanTopology,
                "A shared name prevented authored LANs from keeping separate addresses");
        auto restored = decodeSessionRecord(encodeSessionRecord(imported, *shared->content), imported.profile, *shared->content);
        selectPlotSceneDispatch(*shared->content, *restored.worldSchedule);
        require(restored.sameWorld(imported), "Same-name authored LANs changed on restore");
        const auto &companies = imported.companyWorld->companies;
        const auto company = std::ranges::find(companies, "Precision Laboratory", &SessionCompany::name);
        require(company != companies.end() && company->size == 24 && company->growth == 11 && company->alignment == -20,
                "Authored LAN company dimensions did not truncate the three ordered extended results");
        fs::remove(precisionFile);
        const auto modemsFile = authoredFile.parent_path() / "modems.txt";
        constexpr auto modemsAddress = "111.402.77.11";
        constexpr int modemCount = 16;
        const auto writeModems = [&](bool shortNumbers) {
            std::ofstream definition(modemsFile);
            definition << "NAME Switchyard Router\nCOMPANY Switchyard Laboratory\nIP " << modemsAddress
                       << "\nXPOS 22\nYPOS 19\n0 ROUTER 7 30 1 -1 -1 -1\n";
            for (int slot = 1; slot <= modemCount; ++slot) {
                definition << slot << " MODEM 7 20 1 -1 -1 -1";
                if (slot > 2) definition << " 0555-1000" << 100 + slot;
                else if (shortNumbers) definition << (slot == 1 ? " 0" : " 01");
                definition << '\n';
            }
            definition << ".\n.\n.\n.\n";
            require(bool(definition), "Could not write the authored modem fixture");
        };
        writeModems(false);
        Resources modems;
        modems.load(root, ResourceVariant::MacOS);
        const CompanyWorldSource modemsSource{
            [] {
                // The small land area makes this seed revisit an earlier modem's neighborhood.
                Image mask{594, 315, std::vector<std::uint8_t>(594 * 315 * 4)};
                for (int y = 140; y < 164; ++y)
                    for (int x = 300; x < 324; ++x)
                        mask.rgba[(y * mask.width + x) * 4] = 255;
                return mask;
            },
            [&](std::string_view key) { return modems.read(key); }};
        const auto omittedWorld = prepareAuthoredLans(*shared->content, precisionWorld, modemsSource, modems.reader());
        writeModems(true);
        const auto modemWorld = prepareAuthoredLans(*shared->content, precisionWorld, modemsSource, modems.reader());
        const auto *omittedNetwork = omittedWorld.findComputer(modemsAddress);
        const auto *shortNetwork = modemWorld.findComputer(modemsAddress);
        require(omittedNetwork && omittedNetwork->lanTopology && shortNetwork &&
                    omittedNetwork->lanTopology == shortNetwork->lanTopology &&
                    omittedWorld.randomSeed == modemWorld.randomSeed,
                "Short and omitted modem fields produced different LANs or RNG states");
        require(!modemWorld.findHost("0") && !modemWorld.findHost("01"), "Short modem fields became dial-up aliases");
        std::vector<WorldPoint> modemPositions;
        for (int slot = 1; slot <= modemCount; ++slot) {
            const auto entry = std::optional{LanDialUp{modemsAddress, std::uint32_t(slot)}};
            const auto dial = std::ranges::find(modemWorld.hosts, entry, &SessionHost::lanDialUp);
            const auto omitted = std::ranges::find(omittedWorld.hosts, entry, &SessionHost::lanDialUp);
            require(dial != modemWorld.hosts.end() && omitted != omittedWorld.hosts.end() &&
                        dial->address == omitted->address && dial->location == omitted->location,
                    "Authored modem fields changed dial-up aliases or positions");
            require(std::ranges::none_of(modemPositions, [&](const auto &position) {
                return std::abs(position.x - dial->location.x) <= 1 && std::abs(position.y - dial->location.y) <= 1;
            }), "Authored modem placement ignored an earlier dial-up location");
            modemPositions.push_back(dial->location);
        }
        fs::remove(modemsFile);
        const auto dualFile = authoredFile.parent_path() / "dual.txt";
        constexpr auto dualAddress = "111.402.77.12";
        const auto writeHarbour = [&](bool parallelLink, std::string_view subnets = {}) {
            std::ofstream definition(dualFile);
            definition << "NAME Harbour Servers\nCOMPANY Harbour Workshop\nIP " << dualAddress
                       << "\nXPOS 22\nYPOS 19\n"
                          "40 ROUTER 15 15 1 -1 -1 -1\n"
                          "1 MAINSERVER 50 15 1 3 -1 -1\n"
                          "2 MAINSERVER 15 50 3 -1 4 -1\n"
                          "3 LOCK 65 15 1 1 0 -1\n"
                          "4 LOCK 15 65 1 0 1 -1\n"
                          "5 ROUTER 30 30 2 -1 -1 -1\n.\n"
                          "LINK 0 1 0.5 1 0 0.5 1\n"
                          "LINK 0 0.5 1 2 0.5 0 1\n"
                          "LINK 99 0 0 0 0 0 1\n";
            if (parallelLink) definition << "LINK 2 0 0.25 0 1 0.75 4\n";
            definition << "LINK 0 0.25 0 0 0.75 0 2\n"
                          "LINK 0 1 1 5 0 0 0\n.\n"
                       << subnets << ".\nDATA 5 Harbour secondary router.\n.\n";
            require(bool(definition), "Could not write the Harbour LAN");
        };
        writeHarbour(false);
        Resources dual;
        dual.load(root, ResourceVariant::MacOS);
        const CompanyWorldSource dualSource{
            [&] { return loadSessionMask(*shared->content, dual, state.profile.gateway.defcon); },
            [&](std::string_view key) { return dual.read(key); }};
        const auto smallerWorld = prepareAuthoredLans(*shared->content, precisionWorld, dualSource, dual.reader());
        writeHarbour(true);
        auto dualWorld = prepareAuthoredLans(*shared->content, precisionWorld, dualSource, dual.reader());
        const auto *smaller = smallerWorld.findComputer(dualAddress);
        const auto *expanded = dualWorld.findComputer(dualAddress);
        require(smaller && smaller->lanTopology && expanded && expanded->lanTopology,
                "An authored Harbour LAN was skipped");
        const auto &originalLan = *smaller->lanTopology;
        const auto &expandedLan = *expanded->lanTopology;
        require(originalLan.nodes == expandedLan.nodes && originalLan.links.size() == 4 && expandedLan.links.size() == 5,
                "Adding a parallel link changed node generation or displaced a link");
        // One extra cluster draw precedes the entire sequence of saved merge thresholds.
        for (std::size_t i = 1; i < originalLan.links.size(); ++i) {
            const auto &original = originalLan.links[i].probe;
            const auto &extra = expandedLan.links[i - 1].probe;
            require(original && extra && original->threshold == extra->threshold,
                    "The parallel link failed to shift the merge draw sequence by one");
        }
        const auto dualProfiles = root / "dual-profiles";
        fs::copy(root / "active", dualProfiles, fs::copy_options::recursive);
        verifyHarbourLan(SessionStorage(dualProfiles), *shared->content, std::move(dualWorld), dualAddress);
        fs::remove_all(dualProfiles);
        writeHarbour(true, "VALIDSUBNET 1 99\n");
        const auto malformedWorld = prepareAuthoredLans(*shared->content, precisionWorld, dualSource, dual.reader());
        require(!malformedWorld.findHost(dualAddress) &&
                    malformedWorld.companyWorld->companies.size() == precisionWorld.companyWorld->companies.size() &&
                    malformedWorld.randomSeed == precisionWorld.randomSeed,
                "A LAN with a missing allowed subnet node affected startup");
        fs::remove(dualFile);
        auto savedOpening = prepareSession(*shared->sessions, *shared->content, state.profile, {}, {}, nullptr,
                                          reopened.reader());
        GameSession resumed;
        resumed.publish(savedOpening, *shared->content);
        verifyAuthoredLan(*resumed.state(), 5);
        verifyPlotCompanies(*resumed.state(), -100, false);
        verifyAgentDirectoryBank(*resumed.state());
        require(resumed.state()->campaignProgramVersion("revelation") == state.campaignProgramVersion("revelation") &&
                    resumed.state()->campaignProgramVersion("faith") == state.campaignProgramVersion("faith") &&
                    resumed.state()->campaignState.get(baseCampaignOwner, campaignFactionKey) ==
                        state.campaignState.get(baseCampaignOwner, campaignFactionKey) &&
                    resumed.state()->plotPhase == state.plotPhase &&
                    resumed.state()->campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) ==
                        state.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) &&
                    campaignEvent(*resumed.state(), {1, 2}) == campaignEvent(state, {1, 2}),
                "Restoring the first save reran plot startup or moved its scene");
        verifyLiveComputerActivity(resumed, *shared->content, false);
        for (const bool existingName : {true, false})
            verifyTransmissionFallback(*shared->content, reopened.reader(), written->state, existingName);
        for (const auto scenario : {InfectedConnectionCase::Primary, InfectedConnectionCase::Failing,
                                    InfectedConnectionCase::DialUp}) {
            const auto name = scenario == InfectedConnectionCase::Failing ? "ordered-shutdown-error" : "ordered-shutdown";
            const auto selected = ContentSet::load({base, root / "boot-fixtures" / name}, &shared->data);
            auto infectedOpening = prepareSession(*shared->sessions, selected, state.profile, {}, {}, nullptr,
                                                  reopened.reader());
            GameSession infectedConnection;
            infectedConnection.publish(infectedOpening, selected);
            verifyInfectedConnection(infectedConnection, selected, scenario);
        }
        resumed.state()->bootComplete = true;
        auto connection = resumed.prepareConnection({"127.0.0.1", authoredAddress}, true, *shared->content);
        require(connection.outcome() == ConnectionOutcome::Allowed, "Saved authored LAN refused normal dialling");
        resumed.commitConnection(connection);
        require(resumed.currentLanNode() && resumed.currentLanNode()->id == 0,
                "Saved authored LAN did not reopen at its router");
        auto &computers = resumed.state()->companyWorld->computers;
        auto &network = *std::ranges::find(computers, authoredAddress, &SessionComputer::address)->lanTopology;
        // Begin after wired discovery so the test can exercise both entry modes.
        network.find(6)->visibility = 2;
        network.find(9)->visibility = 2;
        for (auto &link : network.links)
            if (link.from == 0 && (link.to == 6 || link.to == 9)) link.visibility = 3;
        require(resumed.enterLanNode(std::array<std::uint32_t, 2>{0, 6}) && resumed.lanRadioFrequency() == 1600 &&
                    !resumed.connectLanRadio(*shared->content) && resumed.currentLanNode()->id == 6,
                "Untunable receiver's two declared fields combined into a false wireless match");
        require(resumed.resetLanPath() && resumed.enterLanNode(std::array<std::uint32_t, 2>{0, 9}) &&
                    resumed.currentLanNode()->id == 9,
                "Untunable receiver could not be reached over its wired link");
        auto modem = resumed.prepareConnection({"127.0.0.1", "012"}, true, *shared->content);
        require(modem.outcome() == ConnectionOutcome::Allowed, "Saved authored LAN refused its declared dial-up number");
        resumed.commitConnection(modem);
        require(resumed.currentLanNode() && resumed.currentLanNode()->id == 4 && snapshot(root / "active") == saved,
                "Saved authored LAN did not reopen at its modem or rewrote storage");
        const auto mapImage = root / "graphics/worldmapsmall_defcon.tif", parkedMap = root / "parked-small-map.tif";
        fs::rename(mapImage, parkedMap);
        for (std::uint32_t now = 2000 + wait; now < 20000 + wait; now += 101)
            frontend.update(now);
        require(frontend.boot() && frontend.boot()->messages.visible() && !frontend.desktop() &&
                    !frontend.session()->bootComplete && snapshot(root / "active") == saved,
                "Failed desktop preparation changed completion or session storage");
        frontend.draw(0);
        check(SDL_RenderPresent(renderer.get()));
        frontend.boot()->messages.close();
        frontend.update(50000);
        require(!frontend.desktop() && !frontend.boot()->messages.visible() && snapshot(root / "active") == saved,
                "Failed desktop preparation retried without consent");
        fs::rename(parkedMap, mapImage);
        leave(frontend, 50001);
        require(snapshot(root / "active") == saved, "Return rewrote the unfinished session");
        removeAgent("Fresh");
    }
    {
        mountAuthored();
        auto shared = sharedData("authored-custom", "en", true);
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(
            {base, root / "boot-fixtures/authored-custom", root / "boot-fixtures/date-only",
             root / "boot-fixtures/opening-feedback"}, &shared->data));
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(0)));
        reachExplanation(frontend, "MaskRetry");
        fs::rename(mask, parked);
        start(frontend);
        require(frontend.connection() && !frontend.boot() && !frontend.session() && frontend.failed() &&
                    frontend.onboardingProfile()->stage == OnboardingProfile::Stage::GatewayConnected,
                "Missing mask lost the connected checkpoint or installed partial state");
        frontend.connection()->messages.update(99999, false);
        require(frontend.connection()->messages.errorReference().starts_with("HE-") &&
                    frontend.connection()->messages.text() == shared->content->catalogs().lookup(
                        "en", "hacker-elite:session.open.boot-failed").message.text,
                "Gateway failure lost its selected feedback or diagnostic reference");
        const auto saved = snapshot(root / "active");
        frontend.update(100000);
        require(snapshot(root / "active") == saved && !frontend.session(),
                "Missing-mask startup retried automatically");
        SDL_Event foreign{};
        foreign.type = SDL_EVENT_KEY_DOWN;
        foreign.key.windowID = SDL_GetWindowID(window.get()) + 1;
        foreign.key.key = SDLK_RETURN;
        frontend.event(foreign, 100001);
        require(!frontend.session(), "Foreign-window Return retried startup");
        fs::rename(parked, mask);
        retry(frontend, 100002);
        require(frontend.boot() && frontend.session() && frontend.session()->generation == 1,
                "Explicit startup retry did not publish a complete session");
        verifyAuthoredLan(*frontend.session(), 6);
        verifyPlotCompanies(*frontend.session(), -99, true);
        const auto customPlotDate = GameDate::fromFields({2010, 3, 26, 7, 0, 0})->seconds();
        verifyOpeningPlot(*frontend.session(), 0.5f, customPlotDate, customPlotDate);
        const auto firstSave = shared->sessions->load(frontend.session()->profile, *shared->content);
        require(firstSave && firstSave->state.worldSchedule == frontend.session()->worldSchedule,
                "The date-only first save differs from the published queue");
        const auto &dateOnlyState = firstSave->state;
        const auto &publicHost = dateOnlyState.initializedWorld->roles.at(InitializedComputerRole::UplinkPublic);
        const auto &logs = dateOnlyState.findComputer(publicHost)->logs->entries();
        require(std::ranges::none_of(logs, [](const auto &entry) {
            return entry.original && entry.original->owner == "PLAYER" &&
                   entry.original->source == "127.0.0.1" && (entry.original->type == 2 || entry.original->type == 3);
        }), "Date-only opening wrote a public route log");
        verifyOpeningSchedule(firstSave->state);
        fs::remove(authoredFile);
        leave(frontend, 100003);
        removeAgent("MaskRetry");
    }
    if (scope == StartupScope::AuthoredLan) {
        require(snapshot(root / "active") == original, "Authored LAN startup changed unrelated profiles");
        std::cout << "Default and replacement authored LAN startup and restoration checks passed\n";
        return;
    }
    {
        auto shared = sharedData("hold-connected-destination");
        unsigned openingStarts = 0;
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(0)),
                          &SessionStorage::save, [&] { ++openingStarts; return SessionRandom(12345); });
        reachExplanation(frontend, "HeldHandoff");
        start(frontend);
        require(frontend.connection() && frontend.connection()->buttons.get("gateway_retry") &&
                    frontend.connection()->messages.visible() && !frontend.session() && !frontend.boot() &&
                    frontend.onboardingProfile()->stage == OnboardingProfile::Stage::GatewayConnected &&
                    !fs::exists(root / "active/HeldHandoff.state0") && openingStarts == 1,
                "Held connected destination lost its completed checkpoint or published a session");

        const auto checkpoint = root / "active/HeldHandoff.tmp";
        const auto bytes = Detail::readFile(checkpoint, 256 * 1024);
        const auto writtenAt = fs::last_write_time(checkpoint);
        const auto arrival = frontend.connection()->buttons.get("loading.start_target2");
        frontend.update(100000);
        require(frontend.connection() && frontend.connection()->buttons.get("loading.start_target2") == arrival &&
                    !frontend.session(), "Holding the connected destination replayed or retried the arrival");
        retry(frontend, 100001);
        require(frontend.boot() && frontend.session() && frontend.session()->generation == 1 && openingStarts == 1 &&
                    Detail::readFile(checkpoint, 256 * 1024) == bytes && fs::last_write_time(checkpoint) == writtenAt,
                "The connected retry recreated the opening or rewrote its checkpoint");
        leave(frontend, 100002);
        removeAgent("HeldHandoff");
    }
    {
        auto shared = sharedData("deferred-session-destination");
        unsigned openingStarts = 0;
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(0)),
                          &SessionStorage::save, [&] { ++openingStarts; return SessionRandom(12345); });
        reachExplanation(frontend, "HeldBoot");
        start(frontend);
        require(frontend.connection() && frontend.connection()->buttons.get("gateway_retry") &&
                    frontend.connection()->messages.visible() && !frontend.session() && !frontend.boot() &&
                    !fs::exists(root / "active/HeldBoot.state0") && openingStarts == 1,
                "A held session destination installed boot or published a save");
        const auto checkpoint = root / "active/HeldBoot.tmp";
        const auto bytes = Detail::readFile(checkpoint, 256 * 1024);
        const auto writtenAt = fs::last_write_time(checkpoint);
        retry(frontend, 100001);
        require(frontend.boot() && frontend.session() && frontend.session()->generation == 1 &&
                    !frontend.session()->bootComplete && openingStarts == 1 &&
                    Detail::readFile(checkpoint, 256 * 1024) == bytes && fs::last_write_time(checkpoint) == writtenAt,
                "Retry lost the prepared session or rewrote its connected checkpoint");
        leave(frontend, 100002);
        removeAgent("HeldBoot");
    }
    {
        auto shared = sharedData("startup-budget");
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(0)));
        reachExplanation(frontend, "BudgetFailure");
        start(frontend);
        require(frontend.failed() && frontend.connection() && !frontend.session() && !frontend.boot(),
                "Budget failure installed partial session state");
        frontend.connection()->messages.update(100000, false);
        require(frontend.connection()->messages.text() == shared->content->catalogs().lookup(
                    "en", "hacker-elite:session.open.content-limit").message.text,
                "Budget failure lost its actionable startup message");
        require(frontend.connection()->buttons.get("gateway_retry") != nullptr,
                "Budget failure lost explicit retry");
        const auto saved = snapshot(root / "active");
        frontend.update(100001);
        require(snapshot(root / "active") == saved && !frontend.session(),
                "Budget failure retried or published without consent");
        leave(frontend, 100002);
        removeAgent("BudgetFailure");
    }
#ifndef _WIN32
    {
        auto shared = sharedData("activity-custom");
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(0)));
        reachExplanation(frontend, "WriteRetry");
        require(shared->onboarding->complete(*frontend.onboardingProfile()).succeeded(),
                "Could not prepare idempotent connected checkpoint");
        const auto checkpoint = snapshot(root / "active");
        {
            const WriteLimit limit;
            start(frontend);
        }
        require(frontend.connection() && frontend.failed() && !frontend.session() && !frontend.boot() &&
                    snapshot(root / "active") == checkpoint,
                "Partial first save published state or damaged checkpoints");
        fs::rename(mask, parked);
        fs::create_directory(root / "active/WriteRetry.state0");
        retry(frontend, 2000);
        require(frontend.connection() && !frontend.session() && fs::is_directory(root / "active/WriteRetry.state0"),
                "Blocked publication lost the pending candidate");
        fs::remove(root / "active/WriteRetry.state0");
        retry(frontend, 2001);
        require(frontend.boot() && frontend.session() && frontend.session()->generation == 1 &&
                    deliveredStarter(*frontend.session()),
                "Save retry regenerated the world, reread the absent mask or duplicated delivery");
        const auto activitySave = shared->sessions->load(frontend.session()->profile, *shared->content);
        require(activitySave && std::ranges::any_of(activitySave->state.hosts, [](const SessionHost &host) {
            return host.files && std::ranges::any_of(host.files->entries(), [](const auto &file) {
                return file && file->data.title == "custom-ambient";
            });
        }), "Selected ambient activity did not reach the first saved world");
        auto restored = prepareSession(*shared->sessions, *shared->content, frontend.session()->profile, {}, {}, nullptr,
                                       shared->resources->reader());
        GameSession activitySession;
        activitySession.publish(restored, *shared->content);
        verifyLiveComputerActivity(activitySession, *shared->content, true);
        activitySession.save(*shared->sessions, *shared->content);
        const auto savedActivity = shared->sessions->load(activitySession.state()->profile, *shared->content);
        require(savedActivity && savedActivity->state.sameWorld(*activitySession.state()),
                "Save and load lost committed live computer activity");
        for (const auto &[name, bytes] : checkpoint)
            require(Detail::readFile(root / "active" / name, 4 * 1024 * 1024) == bytes,
                    "Session publication rewrote its connected checkpoint");
        leave(frontend, 2002);
        fs::rename(parked, mask);
        removeAgent("WriteRetry");
    }
#endif
    {
        auto shared = sharedData();
        shared->sessions.reset();
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(0)));
        reachExplanation(frontend, "NoStore");
        start(frontend);
        require(frontend.connection() && !frontend.session() && !frontend.boot() &&
                    frontend.onboardingProfile()->stage == OnboardingProfile::Stage::GatewayConnected,
                "Missing explicit session storage was inferred or discarded the checkpoint");
        const auto files = snapshot(root / "active");
        retry(frontend, 2000);
        require(snapshot(root / "active") == files && !frontend.session(),
                "Unconfigured retry wrote a default session location");
        leave(frontend, 2001);
        removeAgent("NoStore");
    }
    {
        auto shared = sharedData("bad-start", "en", true);
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(0)));
        reachExplanation(frontend, "BadBoot");
        start(frontend);
        require(frontend.connection() && !frontend.boot() && !frontend.session() && frontend.failed() &&
                    !fs::exists(root / "active/BadBoot.state0"),
                "Failed boot preparation published a session or replaced the connection");
        const auto saved = snapshot(root / "active");
        frontend.update(20000);
        require(snapshot(root / "active") == saved, "Failed boot preparation retried automatically");
        leave(frontend, 20001);
        require(snapshot(root / "active") == saved, "Abandoning preparation wrote a session");
        removeAgent("BadBoot");
    }
    for (const bool completed : {false, true}) {
        auto shared = sharedData({}, "fr");
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(0)));
        const std::string name = completed ? "Booted" : "Restored";
        reachExplanation(frontend, name);
        auto profile = *frontend.onboardingProfile();
        require(shared->onboarding->complete(profile).succeeded(), "Could not prepare saved checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const auto map = loadSessionMask(*shared->content, *shared->resources, true);
        const CompanyWorldSource source{[&] { return map; },
            [&](std::string_view key) { return shared->resources->read(key); }};
        auto opening = prepareSession(*shared->sessions, *shared->content, profile,
            [&](ScriptCancellation stop) {
                return createSession(*shared->content, profile, map, SessionRandom(12345),
                                     std::move(stop), SessionCreationFacts::PendingWorld);
            }, {}, &source, shared->resources->reader());
        auto saved = *opening.state();
        saved.bootComplete = completed;
        saved.age = 123;
        saved.account.balance = 3456;
        shared->sessions->save(saved, *shared->content);
        const auto files = snapshot(root / "active");
        const auto random = saved.randomSeed;
        fs::rename(mask, parked);
        start(frontend);
        if (completed) {
            require(frontend.desktop() && !frontend.connection() && !frontend.boot() && frontend.session() &&
                        frontend.session()->bootComplete && frontend.session()->generation == 1 &&
                        frontend.session()->randomSeed == random && frontend.session()->age == 123 &&
                        frontend.session()->account.balance == 3456 &&
                        frontend.desktop()->buttons().get("okbutton 0 0 127.0.0.1"),
                    "Booted startup did not restore Desktop and its login acknowledgement");
        } else {
            require(frontend.boot() && frontend.session() && frontend.session()->generation == 1 &&
                        frontend.session()->randomSeed == random && frontend.session()->age == 123 &&
                        frontend.session()->account.balance == 3456 && frontend.session()->messages.size() == 1,
                    "Existing session was regenerated instead of restored before mask/seed/rule work");
        }
        require(snapshot(root / "active") == files, "Restoring for startup rewrote the saved session");
        frontend.draw(0);
        check(SDL_RenderPresent(renderer.get()));
        leave(frontend, completed ? 20002 : 3000);
        fs::rename(parked, mask);
        removeAgent(name);
    }
    {
        auto shared = sharedData("custom", "fr", true);
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(0)));
        reachExplanation(frontend, "Élodie");
        start(frontend);
        require(frontend.boot() && frontend.session(),"French boot did not publish");
        frontend.update(2107);
        require(frontend.boot()->buttons.get("downloadingUOS_title")->caption=="Écran","Frontend bypassed translated boot text");
        const auto saved = snapshot(root / "active");
        const auto mapImage = root / "graphics/worldmapsmall_defcon.tif", parkedMap = root / "parked-small-map.tif";
        fs::rename(mapImage, parkedMap);
        Test::finishGatewayBoot(frontend,1107);
        require(frontend.boot()->messages.visible() && !frontend.session()->bootComplete &&
                    snapshot(root / "active") == saved,
                "Translated boot bypassed checked completion boundary");
        frontend.draw(0);
        check(SDL_RenderPresent(renderer.get()));
        fs::rename(parkedMap, mapImage);
        leave(frontend, 12000);
        removeAgent("Élodie");
    }
    require(snapshot(root / "active") == original, "Startup changed unrelated profile storage");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "Frontend session publication, retained retry, boot and restoration checks passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        StartupScope scope = StartupScope::Full;
        if (argc == 6) {
            const std::string_view option(argv[5]);
            if (option == "--authored-lan") scope = StartupScope::AuthoredLan;
            else if (option == "--initial-mission-rules") scope = StartupScope::InitialMissionRules;
            else if (option == "--opening-campaign-rule") scope = StartupScope::OpeningCampaignRule;
            else if (option == "--campaign") scope = StartupScope::Campaign;
            else if (option == "--directory-tie") scope = StartupScope::DirectoryTie;
            else if (option == "--directory-retirement-notifications") scope = StartupScope::DirectoryRetirementNotifications;
            else if (option == "--directory-assignment-notifications") scope = StartupScope::DirectoryAssignmentNotifications;
            else if (option == "--inquiry-tie") scope = StartupScope::InquiryTie;
            else if (option == "--act1-queued-opening-notifications") scope = StartupScope::QueuedOpeningNotifications;
            else if (option == "--act1-opening-inquiry-notifications") scope = StartupScope::OpeningInquiryNotifications;
            else if (option == "--act2-counteroffer-notifications") scope = StartupScope::Act2CounterofferNotifications;
            else if (option == "--act2-arunmor-launch-notifications") scope = StartupScope::Act2ArunmorLaunchNotifications;
            else if (option == "--act2-inquiry-closure-notifications") scope = StartupScope::InquiryClosureNotifications;
            else if (option == "--act1-inquiry-warning-notifications") scope = StartupScope::InquiryWarningNotifications;
            else if (option == "--act1-inquiry-report-notifications") scope = StartupScope::Act1InquiryReportNotifications;
            else if (option == "--act3-incident-notifications") scope = StartupScope::Act3IncidentNotifications;
            else if (option == "--act3-version-report-notifications") scope = StartupScope::Act3VersionReportNotifications;
            else if (option == "--act3-findings-notifications") scope = StartupScope::Act3FindingsNotifications;
            else if (option == "--act3-investigation-notifications") scope = StartupScope::Act3InvestigationNotifications;
            else if (option == "--act4-tracer-notifications") scope = StartupScope::Act4TracerNotifications;
            else if (option == "--act4-darwin-notifications") scope = StartupScope::Act4DarwinNotifications;
            else if (option == "--act4-jury-notifications") scope = StartupScope::Act4JuryNotifications;
            else if (option == "--act4-infiltration-notifications") scope = StartupScope::Act4InfiltrationNotifications;
            else if (option == "--act4-shinyhammer-notifications") scope = StartupScope::Act4ShinyHammerNotifications;
            else if (option == "--act4-result-notifications") scope = StartupScope::Act4ResultNotifications;
            else if (option == "--act5-launch-warning-notifications") scope = StartupScope::Act5LaunchWarningNotifications;
            else if (option == "--act5-outbreak-report-notifications") scope = StartupScope::Act5OutbreakReportNotifications;
            else if (option == "--act6-investigation-notifications") scope = StartupScope::Act6InvestigationNotifications;
            else if (option == "--act5-close-window-notifications") scope = StartupScope::Act5CloseWindowNotifications;
            else if (option == "--arc-launch-notifications") scope = StartupScope::ArcLaunchNotifications;
            else if (option == "--arc-ending-tie") scope = StartupScope::ArcEndingTie;
            else if (option == "--grand-tour-journey") scope = StartupScope::GrandTourJourney;
            else if (option == "--counterattack-resume") scope = StartupScope::CounterAttackResume;
            else if (option == "--grand-tour-resume") scope = StartupScope::GrandTourResume;
            else throw std::invalid_argument("Unknown startup scenario: " + std::string(option));
        } else if (argc != 5) {
            throw std::invalid_argument("Expected ROOT DATA BASE FONT [SCENARIO]");
        }
        const auto path = [](const char *value) {
            const std::string_view s(value);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), scope);
        return 0;
    } catch (const std::exception &failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
