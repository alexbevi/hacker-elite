// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "voice_scenario.h"
#include "high_security_child_scenario.h"
#include "financial_world_fixture.h"
#include "file_bank_fixture.h"
#include "fixtures/mainframe_native.h"
#include "lan_scenario.h"
#include "lan_menu_fixture.h"
#include "app/frontend.h"
#include "game/access_codes.h"
#include "game/company_world.h"
#include "game/plot.h"
#include "game/log_trace.h"
#include "game/file_copier.h"
#include "game/session_creation.h"
#include "game/session_mail.h"
#include "profiles/onboarding_identity.h"
#include "ui/file_server_rows.h"
#include <cstdlib>
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <iostream>
#include <ranges>
#include <tuple>

namespace {
using namespace HackerElite;
constexpr char agentDirectoryProgram[] = "Uplink_Agent_List";
constexpr char customDirectoryProgram[] = "Pack_Agent_List";
namespace fs = std::filesystem;
constexpr auto phone = "10.20.30.42";
constexpr auto modemNumber = "01234-567890";
constexpr auto secondTestLan = "77.8.9.14";
std::string stage;
void require(bool ok, std::string why) { if (!ok) throw std::runtime_error(stage + ": " + why); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error(stage + ": expected rejection");
}
constexpr auto routerNote = "Copper dispatch reports through this router.";
constexpr auto hubNote = "The annex uses the east port.";
constexpr auto lockNote = "Release the annex shutter before delivery.";
constexpr auto modemNote = "The evening shift uses this line.";
constexpr auto receiverNote = "The eastern relay is staffed until dawn.";

struct ResearchMission {
    std::string_view mode;
    std::string_view sourceCompany;
    std::string_view employer;
    std::string_view fragmentPrefix;
    std::string_view upgradedProgram;
    std::string_view confirmation;
    std::uint32_t objective;
    std::uint32_t scene;
    int faction;
    unsigned fragments;
};
constexpr ResearchMission researchMissions[]{
    {"lan-infiltration", "ARC", "Arunmor", "ARC-REVELATION", "faith",
        "hacker-elite:plot.infiltration.confirmed", 3, 3, 1, 3},
    {"lan-darwin", "Darwin Research Associates", "ARC", "Darw-DARWIN", "revelation",
        "hacker-elite:plot.darwin.confirmed", 6, 7, -1, 5},
};

struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    GameSession session;
    fs::path home;
    std::string address, name;
    std::uint32_t now = 0;
    bool custom;
    const ResearchMission *research = nullptr;
    bool lan() const { return name.starts_with("lan-"); }
    bool developmentViews() const {
        return name == "lan-pursuit-default" || name == "lan-radio-default" ||
               name == "lan-locks-retained" || name == "lan-bridge-shared-lock" || name == "lan-generated-modem-deferred" || wiredModem();
    }
    bool pursuit() const { return name.starts_with("lan-pursuit-"); }
    bool modem() const { return name.starts_with("lan-modem-"); }
    bool wiredModem() const {
        return name == "lan-modem-internal" || name == "lan-modem-deferred" || name.starts_with("lan-modem-arrival-");
    }
    Fixture(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
            std::string mode, bool restore = false) : home(root / (mode + "-profiles")), name(mode), custom(mode == "custom" || mode == "lan-custom") {
        stage = mode; fs::create_directory(home);
        const auto matchingResearch = std::ranges::find(researchMissions, mode, &ResearchMission::mode);
        if (matchingResearch != std::end(researchMissions)) research = matchingResearch;
        std::vector<std::string> args{"test","--login","macos",root.string(),data.string(),base.string(),
            "--profiles",home.string(),"--fallback",font.string()};
        if (custom || mode.starts_with("bad-") || mode == "review-error" || mode == "partial-review" ||
            mode == "agent-directory-custom" || mode == "agent-directory-failure" ||
            mode == "agent-directory-view" || mode == "agent-directory-invalid-view" ||
            mode.starts_with("agent-directory-projection") || mode.starts_with("agent-directory-startup-") ||
            (lan() && fs::exists(root / mode / "manifest.json"))) args.insert(args.end(),{"--pack",(root/mode).string()});
        if (developmentViews())
            args.insert(args.end(), {"--pack", (root / "reception").string(), "--dev-pack", base.string()});
        if (mode == "agent-directory-view")
            args.insert(args.end(), {"--dev-pack", base.string()});
        if (mode == "child-routes")
            args.insert(args.end(), {"--pack", (root / mode).string(), "--dev-pack", base.string()});
        if (mode == "lan-log-server-rollback")
            for (const auto pack : {"lan-log-server", "password-logs-failure"})
                args.insert(args.end(), {"--pack", (root / pack).string()});
        std::vector<char*> argv; for (auto &value:args) argv.push_back(value.data());
        shared = loadCatalogLogin(argv.size(),argv.data(),1);
        OnboardingProfile profile{{"Agent","mainframe-private-marker"},{3,true},OnboardingProfile::Stage::GatewaySelected,
            captureOnboardingIdentity(*shared->content)};
        if (restore) require(shared->onboarding->load("Agent",profile).succeeded(),"Profile restore failed");
        else {
            require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),"Profile creation failed");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        auto make = [&](ScriptCancellation token) {
            auto state = createSession(*shared->content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(42),token);
            Test::addFinancialWorld(state);
            state.companyWorld->companies[0].administrator = "Speaker";
            state.companyWorld->companies[0].managingDirector = "Speaker";
            state.population->people[0].name = "Speaker";
            CompanyWorldSource source{[] { return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}; },
                [](std::string_view key) { require(key=="data/wordlist.txt","Unexpected factory resource");
                    const std::string words="alpha beta gamma"; return std::vector<std::uint8_t>(words.begin(),words.end()); }};
            const bool stagedBridge = mode.starts_with("lan-bridge-staged-");
            const bool generatedBridge = mode.starts_with("lan-bridge-") && !stagedBridge;
            const bool guardedMainServer = mode == "lan-main-server-guard";
            const bool generated = mode.starts_with("lan-generated") || mode.starts_with("lan-log-server") ||
                mode == "lan-status-nodes" || generatedBridge ||
                mode.starts_with("lan-radio-") || guardedMainServer;
            const bool generatedLocks = mode == "lan-generated-locks";
            const bool generatedModem = mode.starts_with("lan-generated-modem");
            const bool generatedSubnet = mode.starts_with("lan-generated-subnet");
            const bool generatedTerminalNote = mode == "lan-generated-terminal-note";
            const bool generatedRadio = mode.starts_with("lan-generated-radio-");
            const bool generatedLevelTwo = mode.starts_with("lan-generated-level-two-");
            const bool generatedSections = mode == "lan-generated-level-two-guards" ||
                mode == "lan-generated-level-two-remote";
            const bool generatedUpper = mode.starts_with("lan-generated-upper-");
            const bool generatedLevelOne = mode == "lan-generated-level-one" || generatedTerminalNote || generatedRadio;
            if (generatedLevelTwo) state.companyWorld->companies[0].size = 20;
            else if (generatedLevelOne) state.companyWorld->companies[0].size = 10;
            if (generated) state.randomSeed = generatedBridge ? 20 : generatedLocks ? 13 : generatedModem ? 27 :
                generatedSubnet ? 96 : generatedTerminalNote ? 14 :
                mode == "lan-generated-radio-guarded" ? 24 : generatedRadio ? 172 : generatedLevelOne ? 19 : 146;
            if (generatedLevelTwo) {
                constexpr std::array seeds{std::pair{"cross", 101u}, std::pair{"bridge", 4113u},
                    std::pair{"guards", 558u}, std::pair{"remote", 12414u}};
                const auto seed = std::ranges::find_if(seeds, [&](auto entry) { return mode.ends_with(entry.first); });
                require(seed != seeds.end(), "Unknown level-two fixture");
                state.randomSeed = seed->second;
            }
            if (generatedUpper) {
                struct LayoutSeed {
                    std::string_view layout;
                    std::uint32_t seed;
                    int companySize;
                };
                constexpr std::array seeds{LayoutSeed{"chain", 14581, 40}, LayoutSeed{"dial-up", 746, 40},
                    LayoutSeed{"frequencies", 2897, 40}, LayoutSeed{"serial", 11724, 30}};
                const auto seed = std::ranges::find_if(seeds, [&](const auto &entry) { return mode.ends_with(entry.layout); });
                require(seed != seeds.end(), "Unknown upper-tier fixture");
                state.randomSeed = seed->seed;
                state.companyWorld->companies[0].size = seed->companySize;
            }
            auto created = generated ? prepareLanComputer(*shared->content, state, "Fixture Company", source, token) :
                prepareCentralMainframe(*shared->content, state, "Fixture Company", source, token);
            state = std::move(created.state); address = std::move(created.address);
            require(!address.empty(), "Factory did not create its selected layout");
            auto &target = *std::ranges::find(state.companyWorld->computers,address,&SessionComputer::address);
            if (mode == "lan-bridge-shared-lock") {
                auto &lan = *target.lanTopology;
                const auto bridge = std::ranges::find(lan.nodes, LanNodeKind::IsolationBridge, &LanNode::kind);
                auto &slots = bridge->isolationBridge->locks;
                slots[1] = slots[0];
                lan.find(*slots[0])->lock->auxiliary = true;
                for (auto &node : lan.nodes) node.visibility = 2;
                for (auto &link : lan.links) link.visibility = 3;
                const auto bridgeId = bridge->id;
                const auto pageLess = lan.nodes.back().id + 1;
                const auto x = std::ranges::max_element(lan.nodes, {}, &LanNode::x)->x + 130;
                lan.nodes.push_back({pageLess, LanNodeKind::FileServer, x, bridge->y, 2});
                lan.links.push_back({bridgeId, pageLess, 3});
            }
            if (generatedRadio || generatedLevelTwo || generatedUpper) {
                // Start after wired discovery. Receiver visibility and lock states still come from the puzzle.
                for (auto &node : target.lanTopology->nodes)
                    if (node.kind != LanNodeKind::RadioReceiver) node.visibility = 2;
                for (auto &link : target.lanTopology->links) link.visibility = 3;
            }
            if (mode == "unknown") target.highSecurity.reset();
            if (mode == "reset") {
                target.security.speed = -1;
                target.security.action = 0;
            }
            if (lan() && !generated) {
                Test::stageLanMainServer(target);
                if (mode.starts_with("lan-hop-")) {
                    auto &lan = *target.lanTopology;
                    lan.nodes.push_back({.id = 24, .kind = LanNodeKind::Lock, .x = 100, .y = 90,
                        .visibility = 2, .lock = LanLock{true, false}});
                    lan.nodes.push_back({.id = 25, .kind = LanNodeKind::Hub, .x = 200, .y = 90,
                        .visibility = 2, .validSubnets = {15}});
                    lan.links.push_back({7, 24, 3});
                    lan.links.push_back({7, 25, 3});
                }
                if (mode == "lan-default" || mode == "lan-custom" || research) {
                    target.lanTopology->find(3)->authoredNote = routerNote;
                    target.lanTopology->find(7)->authoredNote = hubNote;
                }
                if (name != "lan-modem-no-hud") state.gateway.upgrades.push_back("HUD_LANView");
            }
            if (stagedBridge) {
                target.lanTopology = LanTopology{{
                    {.id = 0, .kind = LanNodeKind::Lock, .x = 100, .y = 100, .visibility = 2, .lock = LanLock{false, false}},
                    {.id = 1, .kind = LanNodeKind::IsolationBridge, .x = 200, .y = 0, .visibility = 2,
                        .isolationBridge = LanIsolationBridge{{0, 2}}},
                    {.id = 2, .kind = LanNodeKind::Lock, .x = 300, .y = 100, .visibility = 2, .lock = LanLock{false, false}},
                    {.id = 3, .kind = LanNodeKind::Modem, .x = 0, .y = 200, .visibility = 2,
                        .passwordChallenge = SessionPasswordChallenge{"modem-fixture", 200}},
                    {4, LanNodeKind::Router, 0, 0, 2},
                    {5, LanNodeKind::MainServer, 400, 0, 2}
                }, {{0, 1, 3}, {1, 2, 3}, {1, 3, 3}, {4, 0, 3}, {2, 5, 3}}};
            }
            if (mode == "lan-console-retained") {
                target.lanTopology->nodes.push_back({18, LanNodeKind::FileServer, 420, 170, 2});
                target.lanTopology->nodes.push_back({19, LanNodeKind::FileServer, 530, 210, 2});
                target.lanTopology->links.push_back({15, 18, 3});
                target.lanTopology->links.push_back({18, 19, 3});
                target.security.systems.clear();
                target.security.speed = -1;
                target.security.action = 0;
                auto &host = *std::ranges::find(state.hosts, address, &SessionHost::address);
                require(host.files->insert({"Retained console fixture", 1, 2}).has_value(),
                        "Could not stage a file for the delayed delete");
            }
            if (mode.starts_with("lan-locks-")) {
                auto &lan = *target.lanTopology;
                lan.nodes.push_back({24, LanNodeKind::Lock, 200, 100, 2, {}, {}, {}, LanLock{true, false}});
                lan.nodes.back().authoredNote = lockNote;
                lan.nodes.push_back({25, LanNodeKind::Authentication, 100, 100, 2, {}, {},
                    LanAuthentication{{"fixture-lan-auth-password", 150}, 180,
                        {{SecurityChallengeKind::Password, 10}, {SecurityChallengeKind::Cypher, 10}},
                        {24, std::nullopt, 26}}});
                lan.nodes.push_back({26, LanNodeKind::Lock, 300, 100, 2, {}, {}, {}, LanLock{true, false}});
                lan.nodes.push_back({27, LanNodeKind::Lock, 300, 0, 2, {}, {}, {}, LanLock{true, false}});
                lan.nodes.push_back({28, LanNodeKind::Authentication, 0, 100, 0, {}, {},
                    LanAuthentication{{"sealed-controller", 150}, 180,
                        {{SecurityChallengeKind::Password, 10}, {SecurityChallengeKind::Cypher, 10}},
                        {std::nullopt, 24, std::nullopt}}});
                lan.links = {{3, 7, 3}, {7, 24, 3}, {7, 25, 3}, {24, 15, 0, LanDiscoveryParameters{0, 1}},
                             {7, 26, 3}, {7, 27, 3}};
                if (mode == "lan-locks-default" || mode == "lan-locks-retained") {
                    lan.nodes.push_back({29, LanNodeKind::FileServer, 100, 200, 2});
                    lan.links.push_back({25, 29, 3});
                }
                if (mode == "lan-locks-retained") {
                    lan.nodes.push_back({30, LanNodeKind::FileServer, 285, 245, 2});
                    lan.links.push_back({29, 30, 3});
                    for (auto &challenge : lan.find(25)->authentication->requirements) challenge.security = 1;
                }
                state.gateway.cpus = {100};
                require(state.gateway.files.insert({"Decypher", 2, 2, 0, 0, 3, 4}).has_value() &&
                        state.gateway.files.insert({"LAN_Probe", 2, 3, 0, 0, 3, 6}).has_value(),
                        "Cannot install LAN lock fixture tools");
            }
            if (mode.starts_with("lan-force")) {
                auto &lan = *target.lanTopology;
                lan.nodes.push_back({24, LanNodeKind::Lock, 100, 100, 2, {}, {}, {}, LanLock{true, true}});
                lan.nodes.push_back({26, LanNodeKind::Lock, 200, 100, 2, {}, {}, {}, LanLock{true, false}});
                lan.links.insert(lan.links.end(), {{7, 24, 3}, {7, 26, 3}});
                state.gateway.cpus = {100};
                require(state.gateway.files.insert({"LAN_Force", 2, 3, 0, 0, 1, 6}).has_value(),
                        "Cannot install LAN Force v1");
                if (mode == "lan-force-public-redial") state.gateway.upgrades.push_back("HUD_ConnectionAnalysis");
            }
            if (mode.starts_with("lan-spoof-")) {
                auto &lan = *target.lanTopology;
                lan.find(7)->scan = LanDiscoveryParameters{0, 1};
                lan.find(15)->validSubnets = {7};
                state.gateway.cpus = {100};
                require(state.gateway.files.insert({"LAN_Spoof", 2, 3, 0, 0, 1, 6}).has_value(),
                        "Cannot install LAN Spoof v1");
            }
            if (mode.starts_with("lan-probe-redial")) {
                auto &lan = *target.lanTopology;
                lan.find(7)->visibility = 1;
                lan.find(15)->visibility = 0;
                lan.links.back() = {7, 15, 0, LanDiscoveryParameters{512, 1}};
                state.gateway.cpus = {100};
                require(state.gateway.files.insert({"LAN_Probe", 2, 3, 0, 0, 1, 6}).has_value(),
                        "Cannot install LAN Probe v1");
            }
            if (mode == "lan-terminal") {
                auto &lan = *target.lanTopology;
                lan.nodes.push_back({24, LanNodeKind::Terminal, 80, 100, 2, {},
                    SessionPasswordChallenge{"fixture-terminal-password", 75}});
                lan.nodes.back().authoredNote = "Dispatch closes at midnight.";
                lan.nodes.push_back({25, LanNodeKind::Terminal, 200, 100, 2, {},
                    SessionPasswordChallenge{"another-terminal-password", 75}});
                lan.links.push_back({7, 24, 3});
                lan.links.push_back({7, 25, 3});
                lan.nodes.push_back({26, LanNodeKind::FileServer, 160, 190, 2});
                lan.links.push_back({24, 26, 3});
                lan.links.push_back({25, 26, 3});
            }
            if (modem()) {
                target.externallyOpen = name != "lan-modem-private";
                target.running = name != "lan-modem-offline";
                const unsigned visibility = wiredModem() ? 2 : 0;
                target.lanTopology->nodes.push_back({24, LanNodeKind::Modem, 300, 0, visibility, {},
                    SessionPasswordChallenge{"fixture-modem-password", 200}});
                target.lanTopology->nodes.back().authoredNote = modemNote;
                target.lanTopology->links.push_back({7, 24, 3});
                if (wiredModem()) {
                    target.lanTopology->nodes.push_back({25, LanNodeKind::FileServer, 405, 110, 2});
                    target.lanTopology->links.push_back({24, 25, 3});
                }
                auto relay = std::ranges::find(state.companyWorld->computers, Test::companyPublic, &SessionComputer::address);
                relay->logs.emplace();
            }
            if (modem() || stagedBridge) {
                auto alias = *state.findHost(Test::companyPublic);
                alias.address = modemNumber;
                alias.location = {325, 100};
                alias.listed = false;
                alias.targetable = false;
                alias.lanDialUp = LanDialUp{target.address, stagedBridge ? 3u : 24u};
                state.hosts.push_back(std::move(alias));
                state.links.push_back(modemNumber);
            }
            if (generated) {
                if (mode.starts_with("lan-radio-")) {
                    target.lanTopology->find(1)->authoredNote = "Dispatch closes at midnight.";
                    target.lanTopology->find(5)->authoredNote = receiverNote;
                }
                if (mode.starts_with("lan-radio-page-less")) {
                    target.lanTopology->nodes.push_back({10, LanNodeKind::FileServer, 300, 120, 2});
                    target.lanTopology->links.push_back({3, 10, 3});
                }
                state.gateway.upgrades.push_back("HUD_LANView");
                state.gateway.cpus = {100};
                require(state.gateway.files.insert({"LAN_Scan", 2, 2, 0, 0, 3, 6}).has_value() &&
                        state.gateway.files.insert({"LAN_Probe", 2, 3, 0, 0, 3, 6}).has_value(),
                        "Cannot install generated LAN discovery tools");
                if (generatedLocks || generatedLevelOne || generatedLevelTwo || generatedUpper || guardedMainServer)
                    require(state.gateway.files.insert({"Decypher", 2, 2, 0, 0, 3, 4}).has_value(),
                            "Cannot install generated LAN Decypher");
                if (generatedSections || guardedMainServer || mode == "lan-bridge-default")
                    require(state.gateway.files.insert({"LAN_Force", 2, 2, 0, 0, 1, 6}).has_value(),
                            "Cannot install LAN Force for generated locks");
                if (generatedUpper)
                    require(state.gateway.files.insert({"LAN_Spoof", 2, 3, 0, 0, 2, 6}).has_value(),
                            "Cannot install LAN Spoof v2 for upper-tier layouts");
                else if (generatedSubnet || generatedLevelOne || generatedLevelTwo || mode == "lan-radio-default")
                    require(state.gateway.files.insert({"LAN_Spoof", 2, 2, 0, 0, 1, 6}).has_value(),
                            "Cannot install generated LAN Spoof");
                if (generatedModem || mode == "lan-generated-upper-dial-up") {
                    auto relay = std::ranges::find(state.companyWorld->computers, Test::companyPublic, &SessionComputer::address);
                    relay->logs.emplace();
                }
            } else {
                // Gate journeys start after system disabling; the entry guard retains Monitor.
                for (auto &system : target.security.systems)
                    system.enabled = (mode == "partial" || mode == "partial-review") && system.type == 4;
            }
            if (pursuit()) {
                target.security.systems = {{1, 5, true, false}, {4, 5, true, false}};
                // Keep the physical trace active while the test advances the LAN timers.
                target.security.speed = 1000;
                state.population->people[0].ratings.uplink = 5;
                state.population->people[1].ratings.uplink = 0;
                auto relay = std::ranges::find(state.companyWorld->computers, Test::companyPublic, &SessionComputer::address);
                relay->logs.emplace();
            }
            if (!generated) {
                target.records.append({{"Name","reader"},{"Password","read-code"},{"Security","3"}});
                target.records.append({{"Name","limited"},{"Password","limited-code"},{"Security","4"}});
            }
            const bool partial = mode == "partial" || mode == "partial-review";
            if (mode.starts_with("bad-") || partial || mode == "review-error")
                for (auto &row : *target.highSecurity) row.security = partial && row.kind == SecurityChallengeKind::Voice ? 10 : 1;
            auto host = *state.findHost(Test::companyPublic); host.address = phone; host.location={300,100};
            state.companyWorld->companies.push_back({"Speaker",{},{},0,0,0,0,false,"Unlisted","Unlisted"});
            state.companyWorld->computers.push_back({phone,"Speaker phone","Speaker",{32,0,1,{}},0,true,true,{}});
            state.hosts.push_back(std::move(host)); state.links.push_back(address); state.links.push_back(phone);
            state.population->people[0].phone = phone;
            state.highSecurityHacks=0; state.gateway.memory=128; Test::resizeBank(state.gateway.files,128);
            for (const auto &file:std::array{FileData{"Voice_Analyser",2,5,0,0,2,10},
                FileData{"Password_Breaker",2,2,0,0,1,4}, FileData{std::string(phone)+" sample",1,1,0,0,1,0}})
                require(state.gateway.files.insert(file).has_value(),"Cannot install tools/sample");
            if (mode == "lan-console-retained")
                require(state.gateway.files.insert({"Log_Deleter", 2, 1, 0, 0, 1, 3}).has_value(),
                        "Cannot install the retained Logs targeting fixture");
            if (research) {
                auto &network = *std::ranges::find(state.companyWorld->computers, address, &SessionComputer::address);
                network.name = std::string(research->sourceCompany) + " Local Area Network";
                if (research->objective == 6) {
                    // Darwin's fragment prefix comes from the LAN's company field.
                    network.company = research->sourceCompany;
                    state.companyWorld->companies.push_back({.name = network.company, .type = 4,
                        .administrator = "Speaker", .managingDirector = "Speaker"});
                }
                std::ranges::find(state.hosts, address, &SessionHost::address)->files.emplace(0);
                const std::string employerHost = "10.20.30.43";
                const std::string employer(research->employer);
                state.companyWorld->companies.push_back({employer, "internal@" + employer + ".net", employerHost, 2, 3, 0, 0});
                state.companyWorld->computers.push_back({employerHost, employer + " Public Access Server", employer,
                    {1, -1, 0, {}}, 0, true, true, {}});
                auto publicAccess = *state.findHost(Test::companyPublic);
                publicAccess.address = employerHost;
                state.hosts.push_back(std::move(publicAccess));
                state = prepareFileServer(*shared->content, state, employer, source, token).state;
                state.setCampaignProgramVersion("revelation", 1.0f);
                state.setCampaignProgramVersion("faith", 1.0f);
                state.campaignState.set(baseCampaignOwner, campaignFactionKey, research->faction);
                state.gateway.cpus = {200};
                state.gateway.modem = 8;
                require(state.gateway.files.insert({"Decrypter", 2, 2, 0, 0, 7, 4}).has_value(),
                        "Cannot install the research Decrypter");
            }
            if (mode.starts_with("agent-directory")) {
                if (mode != "agent-directory-legacy") state.setCampaignProgramVersion("revelation", 0.2f);
                state.population->people[0].agent = SessionAgentFacts{"Aardvark"};
                state.population->people[1].agent = SessionAgentFacts{"Zebra"};
                for (auto &person : state.population->people) person.ratings.uplink = 1;
                if (mode == "agent-directory") {
                    auto &population = *state.population;
                    for (unsigned i = 0; i < 6; ++i) {
                        auto person = population.people[1];
                        person.id = population.nextPersonId++;
                        person.name = "Directory contact " + std::to_string(i);
                        person.agent.reset();
                        person.ratings.uplink = i < 3 ? 1 : 0;
                        population.people.push_back(std::move(person));
                    }
                }
                if (mode == "agent-directory-many") {
                    auto &population = *state.population;
                    for (unsigned i = 0; i < 8; ++i) {
                        auto person = population.people[1];
                        person.id = population.nextPersonId++;
                        person.name = "Relay analyst " + std::to_string(i);
                        person.agent = SessionAgentFacts{"Zulu" + std::to_string(i)};
                        population.people.push_back(std::move(person));
                    }
                }
                for (const auto &file : std::array{
                         FileData{mode == "agent-directory-custom" ? customDirectoryProgram : agentDirectoryProgram, 2, 2, 0, 0, 1, 10},
                         FileData{"Copy_of_Uplink_Agent_Data   +000.backup", 1, 5, 0, 0, 1, 0},
                         FileData{"Uplink_Agent_Data 3.dat", 1, 5, 0, 0, 1, 0},
                         FileData{"Uplink_Agent_Data 6.dat", 1, 5, 7, 0, 1, 0},
                         FileData{"Uplink_Agent_Data 6.dat.invalid", 1, 5, 0, 0, 1, 0},
                         FileData{"Uplink_Agent_Data unknown", 1, 5, 7, 0, 1, 0},
                         FileData{"Uplink_Agent_Data -6.dat", 1, 5, 7, 0, 1, 0},
                         FileData{"Uplink_Agent_Data +-0.dat", 1, 5, 7, 0, 1, 0},
                         FileData{"Uplink_Agent_Data 10.dat", 1, 5, 7, 0, 1, 0},
                         FileData{"Uplink_Agent_Data 8.dat", 1, 5, 7, 0, 1, 0}})
                    require(state.gateway.files.insert(file).has_value(), "Cannot install agent directory fixture");
            }
            if (mode == "lan-force-redial" || mode == "lan-force-phase-redial" ||
                mode.starts_with("lan-spoof-") || mode.starts_with("lan-probe-redial")) {
                auto second = *state.findComputer(address);
                auto host = *state.findHost(address);
                second.address = host.address = secondTestLan;
                second.name = "Annex LAN";
                if (mode.starts_with("lan-spoof-")) second.lanTopology->find(7)->scan->difficulty = 8;
                if (mode.starts_with("lan-probe-redial")) second.lanTopology->links.back().visibility = 1;
                state.companyWorld->computers.push_back(std::move(second));
                state.hosts.push_back(std::move(host));
            }
            return state;
        };
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,make,{},nullptr,shared->resources->reader());
        session.publish(opening,*shared->content); session.state()->bootComplete=true; session.state()->speed=0;
        if (address.empty()) for (const auto &target:session.state()->companyWorld->computers)
            if (lan() ? target.layout == ComputerLayout::LanRouter : target.security.type == 4) address = target.address;
        require(!address.empty(), "Mainframe or LAN birth/restore missing");
        if (!mode.starts_with("lan-log-server") && mode != "lan-status-nodes") {
            const auto &requirements = session.state()->findComputer(address)->highSecurity;
            require(mode == "unknown" ? !requirements : requirements && requirements->size() == 2,
                    "Mainframe or LAN challenges missing");
        }
    }
    auto record() const { return encodeSessionRecord(*session.state(),*shared->content); }
    std::int32_t level(SecurityChallengeKind kind) const {
        const auto &rows=*session.state()->findComputer(address)->highSecurity;
        return std::ranges::find(rows,kind,&SessionSecurityChallenge::kind)->security;
    }
};
struct Tour {
    Fixture &f; SDL_Renderer &renderer; Desktop desktop;
    Tour(Fixture &fixture,SDL_Renderer &r,TaskClock taskClock={}):f(fixture),renderer(r),
        desktop(r,*f.shared,f.session,*f.session.state(),0,Desktop::Entry::Restored,std::move(taskClock)) {
        desktop.start(0);click("okbutton 0 0 127.0.0.1");frames(10);
    }
    void frame(bool checkError=true,unsigned delta=110) {
        desktop.update(f.now+=delta);
        if(checkError) if(auto error=desktop.takeError()) throw std::runtime_error(stage+": "+*error);
    }
    void frames(unsigned count) { while(count--)frame(); }
    unsigned pixelCount(SDL_Rect bounds, const auto &matches) {
        desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
            SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
        require(bool(pixels), "Could not read the rendered desktop");
        unsigned count = 0;
        for (int y = bounds.y; y < bounds.y + bounds.h; ++y) {
            for (int x = bounds.x; x < bounds.x + bounds.w; ++x) {
                SDL_Color color{};
                require(SDL_ReadSurfacePixel(pixels.get(), x, y, &color.r, &color.g, &color.b, &color.a),
                        "Could not sample the rendered desktop");
                if (matches(color)) ++count;
            }
        }
        return count;
    }
    unsigned whiteInk(SDL_Rect bounds) {
        return pixelCount(bounds, [](SDL_Color color) {
            return color.r > 200 && color.g > 200 && color.b > 200;
        });
    }
    void pressReturn() {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
        event.key.key = SDLK_RETURN;
        desktop.event(event, ++f.now);
    }
    std::shared_ptr<Button> button(std::string id) {
        const auto b=desktop.buttons().get(id);require(bool(b),"Missing control "+id);return b;
    }
    void click(std::string id, int row = 1, int column = 1) {
        const auto b=button(id);float x,y;
        require(SDL_RenderCoordinatesToWindow(&renderer,b->bounds.x+float(column),b->bounds.y+float(row),&x,&y),"Pointer conversion failed");
        for(const auto type:{SDL_EVENT_MOUSE_MOTION,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP}) {
            SDL_Event event{};event.type=type;
            if(type==SDL_EVENT_MOUSE_MOTION) {
                event.motion.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));event.motion.x=x;event.motion.y=y;
            } else {
                event.button.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));event.button.button=SDL_BUTTON_LEFT;
                event.button.x=x;event.button.y=y;
            }
            desktop.event(event,++f.now);
        }
    }
    void dial(std::string_view firstControl, std::string_view target = {}) {
        f.session.state()->speed=1;
        const auto endpoint = target.empty() ? f.address : std::string(target);
        f.session.state()->route = {"127.0.0.1", Test::companyPublic};
        if (endpoint != Test::companyPublic) f.session.state()->route.push_back(endpoint);
        click("worldmap_smallmap");
        click("worldmap_connect");
        const auto ready = [&] {
            return f.session.state()->connected && f.session.state()->route.back() == endpoint &&
                desktop.buttons().get(firstControl);
        };
        for (unsigned i = 0; i < 100 && !ready(); ++i) frame();
        require(ready(), "Dial did not show its entry screen");
        f.session.state()->speed=0;frames(10);
    }
    void connect() { dial("highsecurity_proceed"); }
    void row(SecurityChallengeKind kind) {
        const auto &rows=*f.session.state()->findComputer(f.address)->highSecurity;
        click("highsecurity_systemtitle "+std::to_string(std::ranges::find(rows,kind,&SessionSecurityChallenge::kind)-rows.begin()));frames(10);
    }
    void password(std::string user="admin") {
        row(SecurityChallengeKind::Password);
        require(button("useridscreen_maintitle")->caption=="Fixture Company","UserID title differs");
        const auto *record=f.session.state()->findComputer(f.address)->records.first("Name",user);
        button("useridscreen_name")->caption=user;button("useridscreen_code")->caption=*record->field("Password");
        click("useridscreen_proceed");frames(10);
        require(desktop.buttons().get("highsecurity_proceed") && !f.session.remotePrincipal() && f.level(SecurityChallengeKind::Password)==(user=="admin"?1:3),"Password skipped parent scope");
    }
    void clickSoftware(std::string_view title, unsigned category) {
        click("hud_software"); frames(6); click("hud_swmenu " + std::to_string(category)); frames(6);
        std::string id;
        for (const auto &row : desktop.buttons().drawing())
            if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with(title))
                id = row.button->id();
        require(!id.empty(), "Software not found in launcher");
        click(id);
    }
    TaskHandle launch(std::string_view title, unsigned category) {
        clickSoftware(title, category);
        frames(2);
        const auto task = f.session.tasks()->first(title);
        require(bool(task), "Software did not launch");
        return task;
    }
    void voice() {
        Test::voiceScenario(*this, f.home.parent_path(), f.lan() ? "lan-main-server" : "mainframe");
    }
    std::string menu(unsigned row) {return "menuscreentext "+std::to_string(row)+" "+std::to_string(Test::MainframeNative::pages.at(row))+" "+f.address;}
    void command(std::string value,unsigned framesCount=80) {
        auto field=button("console_typehere");field->caption+=value;
        SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));event.key.key=SDLK_RETURN;
        desktop.event(event,++f.now);while(framesCount--)frame(true,1001);
    }
};
void journey(Fixture &f,SDL_Renderer &renderer,bool restore) {
    Tour t(f,renderer);t.connect();
    const auto &requirements=*f.session.state()->findComputer(f.address)->highSecurity;
    for(unsigned i=0;i<requirements.size();++i)
        require(t.button("highsecurity_systemtitle "+std::to_string(i))->caption ==
            (requirements[i].kind==SecurityChallengeKind::Password ? Test::MainframeNative::password : Test::MainframeNative::voice),"Native parent caption differs");
    require(t.button("highsecurity_maintitle")->caption=="Fixture Company"&&!f.session.remoteIdentity(),"Entry title or authority differs");
    rejects([&]{f.session.prepareAuthentication("admin",*f.session.state()->findComputer(f.address)->records.first("Name","admin")->field("Password"));});
    t.click("highsecurity_proceed");t.frames(2);require(!f.session.remotePrincipal(),"Incomplete parent granted access");
    t.password(f.name=="reader"?"reader":"admin");t.voice();
    const auto score=*f.session.state()->highSecurityHacks;
    t.click("highsecurity_proceed");t.frames(10);
    const auto level=f.name=="reader"?3:f.custom?2:1;
    require(f.session.remotePrincipal()&&f.session.remotePrincipal()->name=="Valid"&&f.session.remotePrincipal()->security==level&&
        f.session.state()->highSecurityHacks==score+1&&f.level(SecurityChallengeKind::Password)==10&&f.level(SecurityChallengeKind::Voice)==10,"Final parent did not aggregate, reset and count once");
    if (level == 1) {
        t.click(t.menu(2));
        t.frames(10);
        t.command("cd usr", 10);
        t.command("delete");
        require(f.session.state()->findHost(f.address)->files->formatted(), "Mainframe console did not format files");
        t.command("exit", 10);
    }
    f.session.save(*f.shared->sessions,*f.shared->content);
    OnboardingProfile profile;require(f.shared->onboarding->load("Agent",profile).succeeded(),"Saved profile missing");
    const auto saved=f.shared->sessions->load(profile,*f.shared->content);
    require(saved&&saved->state.sameWorld(*f.session.state()),"Saved mainframe changed world/RNG");
    if(level==1) {
        t.click(t.menu(2));t.frames(10);t.command("cd sys",10);t.command("delete");t.command("shutdown");
        require(!f.session.state()->findComputer(f.address)->running,"Mainframe shutdown did not stop the base computer");
    } else { t.click("worldmap_connect");t.frames(10); }
    require(!f.session.remotePrincipal()&&!f.session.state()->connected,"Disconnect kept authority");
    if(!restore)std::cout<<f.name<<" mainframe gate and save passed\n";
}
void credentialReset(Fixture &f, SDL_Renderer &renderer) {
    Tour t(f, renderer);
    t.connect();
    t.password();
    t.voice();
    t.click("highsecurity_proceed");
    t.frames(2);
    t.click(t.menu(0));
    const auto files = t.button("fileserverscreen_maintitle");

    auto &game = f.session;
    auto &state = *game.state();
    const auto computer = [&] { return state.findComputer(f.address); };
    const auto password = [&] { return *computer()->records.first("Name", "admin")->field("Password"); };
    require(game.permitsRemote(RemoteOperation::ListFiles) && !computer()->security.systems.empty(),
            "The fixture did not open Files on a protected mainframe");
    const auto route = state.route;
    const auto score = state.highSecurityHacks.value();
    const auto requirements = computer()->highSecurity;
    const auto oldPassword = password();
    const auto disableDevice = [&] {
        const std::array<std::size_t, 1> device{0};
        auto disabled = game.prepareSystemDisable({device, false});
        game.commitSecurity(disabled);
    };
    disableDevice();

    constexpr std::string_view reset = "security-reset";
    auto &queue = *state.worldSchedule;
    const auto due = state.date;
    std::erase_if(queue.events, Test::matchesScheduledEvent(reset));
    for (auto &event : queue.events)
        event.date = std::max(event.date, due + 60);
    std::ranges::sort(queue.events, {}, [](const auto &event) { return std::pair{event.date, event.sequence}; });
    state.loanInterestNext = queue.firstLoanInterestDeadline();
    queue.insertPack(due, Test::basePackEvent(reset));
    state.speed = 1;
    state.worldNextUpdate = due - 1;
    t.frame();
    require(game.permitsRemote(RemoteOperation::ListFiles) && t.desktop.buttons().contains(files) &&
                Test::firstScheduledDeadline(queue, reset) == due,
            "The reset ran at deadline equality");

    state.date = state.worldNextUpdate + 1;
    const auto before = f.record();
    auto collision = t.desktop.buttons().add("highsecurity_proceed", {0, 0, 0, 0});
    t.frame(false);
    require(t.desktop.takeError().has_value() && f.record() == before &&
                t.desktop.buttons().contains(files) && game.permitsRemote(RemoteOperation::ListFiles),
            "Failed challenge screen preparation published the reset or retired Files");
    t.desktop.buttons().remove(collision);
    t.desktop.messages().close();

    t.frame();
    require(state.connected && state.route == route && !game.remoteIdentity() &&
                password() != oldPassword && computer()->security.systems.front().enabled &&
                Test::firstScheduledDeadline(queue, reset) == due + 28800 && computer()->highSecurity == requirements &&
                state.highSecurityHacks == score,
            "The reset changed the route or requirements, or missed credential rotation");
    require(!t.desktop.buttons().contains(files) && t.desktop.buttons().get("highsecurity_proceed"),
            "The reset left Files open instead of returning to the challenge screen");

    t.click("highsecurity_proceed");
    t.frames(2);
    require(!game.remoteIdentity() && state.highSecurityHacks == score,
            "Returning to the challenge screen reused the old grant");

    const auto priorChallenge = t.button("highsecurity_proceed");
    const auto secondDue = state.worldNextUpdate;
    disableDevice();
    queue.insertPack(secondDue, Test::basePackEvent(reset));
    state.date = secondDue + 1;
    t.frame();
    require(!t.desktop.buttons().contains(priorChallenge) && t.desktop.buttons().get("highsecurity_proceed") &&
                !game.remoteIdentity() && state.route == route && computer()->highSecurity == requirements &&
                Test::firstScheduledDeadline(queue, reset) == due + 28800,
            "A second reset left the challenge screen attached to retired access");
    t.password();
    if (const auto analyser = game.tasks()->first("Voice_Analyser")) {
        t.click("analyser_close " + std::to_string(analyser.instance));
        t.frames(2);
    }
    t.voice();
    t.click("highsecurity_proceed");
    t.frames(2);
    require(state.connected && state.route == route && game.permitsRemote(RemoteOperation::ListFiles) &&
                state.highSecurityHacks == score + 1, "The new credentials could not renew mainframe access");
}

void deliverResearch(Tour &t, const SessionMission &mission, const ResearchMission &research) {
    auto &game = t.f.session;
    auto &world = *game.state();
    const auto &content = *t.f.shared->content;
    const auto source = mission.links.front();
    const auto destination = mission.links.back();
    const auto original = *world.findHost(source)->files;
    world.speed = 1;
    if (const auto analyser = game.tasks()->first("Voice_Analyser")) {
        SDL_Event drop{};
        drop.type = SDL_EVENT_MOUSE_BUTTON_UP;
        drop.button.button = SDL_BUTTON_RIGHT;
        drop.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&t.renderer));
        drop.button.x = 200;
        drop.button.y = 600;
        t.desktop.event(drop, ++t.f.now);
        t.click("analyser_close " + std::to_string(analyser.instance));
        t.frame();
        require(!game.voiceAnalyser(analyser), "The finished voice task did not close");
    }
    const auto clickFileRow = [&](std::string_view label) {
        constexpr auto down = "scrolldown fileserverscreen_scroll";
        constexpr auto first = "fileserverscreen_file 0";
        while (true) {
            for (const auto &entry : t.desktop.buttons().drawing()) {
                if (entry.button->id().starts_with("fileserverscreen_file ") && entry.button->caption.starts_with(label)) {
                    t.click(entry.button->id());
                    return;
                }
            }
            if (!t.desktop.buttons().get(down)) break;
            const auto previous = t.button(first)->caption;
            t.click(down);
            if (t.button(first)->caption == previous) break;
        }
        throw std::runtime_error("The current file bank has no row for " + std::string(label));
    };
    const auto until = [&](auto ready, std::string_view failure) {
        for (unsigned i = 0; i < 256 && !ready(); ++i) t.frame();
        require(ready(), std::string(failure));
    };
    const auto fragment = [&](std::size_t index) {
        return std::string(research.fragmentPrefix) + " " + std::to_string(index) + ".dat";
    };
    int memoryOffset = 0;
    const auto targetMemorySlot = [&](int slot) {
        constexpr int visibleRows = 48;
        while (slot >= memoryOffset + visibleRows) {
            t.click("scrolldown memory_scroll");
            ++memoryOffset;
        }
        while (slot < memoryOffset) {
            t.click("scrollup memory_scroll");
            --memoryOffset;
        }
        const auto id = "memory_block " + std::to_string(slot - memoryOffset);
        const auto row = t.button(id);
        // An anchored Decrypter can cover the left side of a Memory row.
        const int column = row->bounds.w - 5;
        const auto hit = t.desktop.buttons().findAt({row->bounds.x + column, row->bounds.y + 1});
        require(hit == row, "Memory slot " + std::to_string(slot) + " received " + (hit ? hit->id() : "no control"));
        t.click(id, 1, column);
    };
    std::vector<std::int32_t> memory(research.fragments);
    const auto copier = t.launch("File_Copier", 1);
    t.click("hud_memory");
    t.frames(6);
    const auto atDestination = [&] {
        return game.fileCopier(copier) && game.fileCopier(copier)->phase == FileCopierPhase::Destination;
    };
    const auto atSource = [&] {
        return game.fileCopier(copier) && game.fileCopier(copier)->phase == FileCopierPhase::Source;
    };
    for (std::size_t index = 0; index < memory.size(); ++index) {
        game.tasks()->select(copier);
        const auto title = fragment(index);
        const FileData expected{title, 1, 10, 5, 0, 1.0f, 0};
        require(std::ranges::any_of(original.entries(), [&](const auto &file) { return file && file->data == expected; }),
                "The campaign mission did not deposit the expected encrypted fragment");
        clickFileRow(title);
        until(atDestination, "Research download never reached its destination phase");
        const auto slot = world.gateway.files.findPlacement(expected);
        require(slot.has_value(), "The gateway has no room for a research fragment");
        memory[index] = *slot;
        targetMemorySlot(*slot);
        const auto *copied = world.gateway.files.atMemory(*slot);
        require(copied && copied->data == expected, "The LAN Files click lost encrypted research metadata");
        until(atSource, "File Copier did not reset after the download");
    }

    const auto decrypter = t.launch("Decrypter", 4);
    for (const auto slot : memory) {
        game.tasks()->select(decrypter);
        targetMemorySlot(slot);
        until([&] { return world.gateway.files.atMemory(slot)->data.encrypted == 0; },
              "Decrypter did not make the copied fragment readable");
        t.frames(2);
    }
    require(*world.findHost(source)->files == original, "The LAN source changed during copy or local decryption");
    t.click("worldmap_connect");
    t.frames(10);
    t.click("disconnectedscreen_click 0 127.0.0.1");
    t.dial("useridscreen_proceed", destination);
    const auto access = parseAccessCode(mission.codes.front().value);
    require(access && access->hasName, "The generated research assignment omitted its server login");
    t.button("useridscreen_name")->caption = access->key;
    t.button("useridscreen_code")->caption = access->code;
    t.click("useridscreen_proceed");
    t.frames(10);
    require(game.remotePrincipal() && game.remotePrincipal()->security == 3 &&
                game.permitsRemote(RemoteOperation::ListFiles), "The issued File Server account could not open its bank");

    world.speed = 1;
    if (!t.desktop.buttons().get("memory_title")) {
        t.click("hud_memory");
        t.frames(6);
    }
    for (std::size_t index = 0; index < memory.size(); ++index) {
        game.tasks()->select(copier);
        targetMemorySlot(memory[index]);
        until(atDestination, "Research upload never reached its destination phase");
        clickFileRow("Free space");
        const auto &rows = world.findHost(destination)->files->entries();
        const FileData expected{fragment(index), 1, 10, 0, 0, 1.0f, 0};
        require(std::ranges::any_of(rows, [&](const auto &row) { return row && row->data == expected; }),
                "The File Server did not receive a readable fragment through its free-space row");
        until(atSource, "File Copier did not reset after the upload");
    }

    t.click("worldmap_connect");
    t.frames(10);
    require(!world.connected, "The delivery connection did not close");
    const auto balance = world.account.balance;
    const auto version = world.campaignProgramVersion(research.upgradedProgram).value();
    const SessionDraft claim{mission.contact, "Research delivery", formatSessionText(content, "en", mission.description), {}};
    auto queued = game.prepareMailSend(claim, "en");
    require(queued.outcome() == MailAdmission::Queued, "The research claim did not reach the employer mailbox");
    game.commitMailSend(queued);
    world.date = std::max(world.date, world.worldNextUpdate) + 1;
    auto settlement = game.prepareWorldUpdate();
    game.commitSecurity(settlement);
    require(world.progress->completedObjectives.contains(research.objective) &&
                world.account.balance == balance + mission.payment &&
                world.campaignProgramVersion(research.upgradedProgram) == version + 1.0f &&
                std::ranges::any_of(world.messages, [&](const auto &message) {
                    return message.subject.key == research.confirmation &&
                           message.body.arguments.at("units") == MessageArgument{std::int64_t(research.fragments) * 10};
                }), "The delivered fragments did not earn the saved payment and program upgrade");
    const auto &storage = *t.f.shared->sessions;
    game.save(storage, content);
    const auto saved = storage.load(world.profile, content);
    require(saved && saved->state.sameWorld(world), "The paid research delivery changed on reopen");
}

void verifyRetainedLanWelcome(Tour &t, unsigned destination, std::string_view gate, std::string_view nextControl) {
    auto &game = t.f.session;
    const auto origin = game.currentLanNode()->id;
    const auto button = t.button(std::string(gate));
    const auto foreground = t.f.shared->assets->theme.color("DefaultText").rgb();
    const auto gateInk = [&] {
        return t.pixelCount(button->bounds, [&](SDL_Color color) {
            return color.r == foreground.r && color.g == foreground.g && color.b == foreground.b;
        });
    };
    const auto ink = gateInk();
    require(ink > 0, "The welcome did not draw its entry control");
    t.click("hud_lanview");
    t.click("lansystem " + std::to_string(destination));
    t.click("lan_connect");
    t.click("lan_title");
    require(game.currentLanNode()->id == destination && button->bounds.w > 0 && gateInk() == ink,
            "The page-less node hid the retained welcome control");
    t.pressReturn();
    require(t.desktop.buttons().get(std::string(nextControl)) && !game.remoteIdentity() &&
                game.currentLanNode()->id == destination && game.lanPath().back() == destination,
            "The retained welcome did not open its challenge menu");
    t.click("hud_lanview");
    t.click("lansystem " + std::to_string(origin));
    t.click("lan_connect");
    require(game.currentLanNode()->id == origin && button->bounds.w > 0, "Returning to the welcome lost its entry control");
}

void verifyGuestLanMainMenu(Tour &t, unsigned activeNode) {
    t.frames(10);
    auto &game = t.f.session;
    const auto menu = t.button("menuscreen_subtitle");
    require(menu->caption == "Main Menu" && game.currentLanNode()->id == activeNode && !game.remoteIdentity(),
            "Closing the retained service did not reopen the main menu as Guest");
    const auto before = *game.state();
    for (unsigned row = 0; row < 3; ++row) {
        require(t.button(t.menu(row))->bounds.x == 140, "The Guest service row did not finish entering the menu");
        t.click(t.menu(row));
    }
    require(t.desktop.buttons().contains(menu) && !t.desktop.messages().visible() && !t.desktop.takeError() &&
                game.state()->sameWorld(before) && game.currentLanNode()->id == activeNode && !game.remoteIdentity(),
            "The Guest menu retained an authenticated service action");
}

void lanJourney(Fixture &f, SDL_Renderer &renderer, const fs::path &root, bool restore) {
    std::optional<SessionMission> research;
    auto &game = f.session;
    constexpr auto pageLess = 14u;
    if (f.custom && !restore && !f.research) {
        auto &computers = game.state()->companyWorld->computers;
        auto &lan = *std::ranges::find(computers, f.address, &SessionComputer::address)->lanTopology;
        lan.nodes.insert(lan.nodes.end() - 1, {pageLess, LanNodeKind::FileServer, 590, 290, 2});
        lan.links.push_back({15, pageLess, 3});
    }
    if (f.research) {
        auto &world = *game.state();
        for (auto &event : world.worldSchedule->events) {
            if (!event.plotScene()) event.date = world.date + 86400;
            if (isLoanInterestEvent(event)) world.loanInterestNext = event.date;
        }
        std::ranges::sort(world.worldSchedule->events, {}, [](const WorldEvent &event) {
            return std::pair{event.date, event.sequence};
        });
        world.worldSchedule->insertPlotScene(world.date - 1, {4, f.research->scene});
        world.worldNextUpdate = world.date - 1;
        auto issue = game.prepareWorldUpdate();
        game.commitSecurity(issue);
        const auto mission = std::ranges::find(world.missions, std::optional{f.research->objective}, &SessionMission::specialMission);
        require(mission != world.missions.end() && mission->links.size() == 2 && mission->links.front() == f.address &&
                    mission->codes.size() == 1, "The campaign scene did not issue the research assignment and server login");
        research = *mission;
    }
    Tour t(f, renderer);
    const auto capture = [&](std::string_view name) {
        if (restore || f.custom || research) return;
        t.desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer, nullptr),
            SDL_DestroySurface);
        require(pixels && SDL_SaveBMP(pixels.get(), (root / name).string().c_str()), "LAN capture failed");
    };
    const auto dial = [&] {
        t.dial("hud_lanview");
        game.state()->speed = 1;
        require(game.currentLanNode() && game.currentLanNode()->id == 3 && !game.remoteIdentity() &&
                !t.desktop.buttons().get("highsecurity_proceed"), "Public dial bypassed the router");
        const auto caption = t.button("messagescreen_message");
        require(!caption->caption.ends_with(routerNote), "Router note appeared before its reveal completed");
        t.frame(true, 1000);
        require(caption->caption.ends_with(routerNote), "Router note did not reach the entry page");
    };
    const auto enter = [&](bool finishWelcome) {
        t.click("hud_lanview");
        t.click("lansystem 15");
        t.click("lan_connect");
        require(!game.atLanMainServer() && !t.button("lan_main_server_ok")->bounds.w,
                "A discovered node skipped the staged links");
        t.click("lansystem 7");
        t.click("lan_connect");
        const auto caption = t.button("messagescreen_message");
        require(caption->caption.empty(), "Hub status skipped the start of its reveal");
        t.frame(true, 1000);
        require(!caption->caption.empty() && !caption->caption.ends_with(hubNote), "Hub status did not reveal gradually");
        t.frame(true, 1000);
        require(caption->caption.ends_with(hubNote), "Hub note did not follow the entered node");
        t.click("hud_lanview");
        t.click("lansystem 15");
        t.click("lan_connect");
        require(game.atLanMainServer() && t.button("lan_main_server_ok")->bounds.w > 0 &&
                !game.remotePrincipal() && !t.desktop.buttons().get("highsecurity_proceed"),
                "Path did not show the unauthenticated LAN welcome");
        const auto welcome = t.button("messagescreen_message");
        require(welcome->caption.empty(), "Main-server welcome skipped the start of its reveal");
        if (finishWelcome) {
            if (f.custom && !restore && !f.research)
                verifyRetainedLanWelcome(t, pageLess, "lan_main_server_ok", "highsecurity_proceed");
            game.state()->speed = 0;
            constexpr std::string_view fullWelcome =
                "Connected to the LAN main server. Verify your identity to access its services.";
            t.frame(true, 1000);
            require(!welcome->caption.empty() && welcome->caption != fullWelcome && fullWelcome.starts_with(welcome->caption),
                    "Main-server welcome did not reveal gradually");
            t.frame(true, 1000);
            require(welcome->caption == fullWelcome, "Main-server welcome did not finish its reveal");
            game.state()->speed = 1;
            capture("lan-main-server-entry.bmp");
            t.click("lan_main_server_ok");
        } else {
            t.pressReturn();
        }
        require(t.button("highsecurity_maintitle")->caption == "Authentication Server" &&
                t.button("highsecurity_systemtitle 0")->caption == "UserID / password verification" &&
                t.button("highsecurity_systemtitle 1")->caption == "Voice Print Analysis",
                "LAN parent or its challenge order differs");
    };
    dial();
    const auto physical = game.lanConnectionEpoch();
    require(!game.enterLanNode(std::array<std::uint32_t, 2>{3, 15}), "Unlinked path changed LAN authority");
    rejects([&] { game.preparePasswordAuthentication("lan-fixture-password", {}); });
    enter(true);
    capture("lan-main-server-parent.bmp");
    t.click("highsecurity_proceed");
    require(!game.remoteIdentity(), "An incomplete LAN parent granted access");
    t.row(SecurityChallengeKind::Password);
    require(t.button("passwordscreen_maintitle")->caption == "Main Server" &&
            !t.desktop.buttons().get("useridscreen_name"), "LAN password used a UserID screen");
    const auto oldField = t.button("passwordscreen_password");
    const auto breaker = t.launch("Password_Breaker", 4);
    t.click("passwordbreaker " + std::to_string(breaker.instance));
    t.click("passwordscreen_password");
    const auto *task = game.passwordBreaker(breaker);
    require(task && task->targeted && task->progress.nominal == 500 && !game.remoteIdentity(),
            "LAN Password Breaker did not bind the captured PasswordScreen");
    t.click("hud_lanview");
    t.click("lan_cancel");
    require(game.currentLanNode()->id == 3 && game.lanConnectionEpoch() == physical &&
            !t.desktop.buttons().contains(oldField) && !game.remoteIdentity(), "Leaving the node retained its PasswordScreen");
    require(t.button("lan_title")->bounds.w > 0 && std::ranges::equal(game.lanPath(), std::array{3u}),
            "Reset from the password page did not reopen LAN View at the entry");
    t.click("lan_title");
    t.frames(6);
    require(!game.passwordBreaker(breaker), "Leaving the node retained its Password Breaker target");
    if (f.custom && !research) {
        const auto retain = [&](const char *titleId, const char *controlId) {
            const auto control = t.button(controlId);
            const auto title = t.button(titleId)->bounds;
            const auto ink = t.whiteInk(title);
            t.click("hud_lanview");
            t.click("lansystem " + std::to_string(pageLess));
            t.click("lan_connect");
            t.click("lan_title");
            require(game.currentLanNode()->id == pageLess && game.lanConnectionEpoch() == physical &&
                    t.desktop.buttons().contains(control) && ink > 0 && t.whiteInk(title) == ink,
                    "A page-less File Server blanked " + std::string(titleId));
            return control;
        };
        const auto reset = [&](const auto &control) {
            t.click("hud_lanview");
            t.click("lan_cancel");
            require(game.currentLanNode()->id == 3 && !t.desktop.buttons().contains(control),
                    "Reset did not retire the retained authentication screen");
            t.click("lan_title");
        };

        enter(false);
        const auto proceed = retain("highsecurity_maintitle", "highsecurity_proceed");
        t.click(proceed->id());
        require(t.desktop.buttons().contains(proceed) && !game.remoteIdentity(),
                "The incomplete retained challenge menu granted access");
        t.row(SecurityChallengeKind::Password);
        t.button("passwordscreen_password")->caption = "lan-fixture-password";
        t.frames(5);
        require(f.level(SecurityChallengeKind::Password) == 1 && !game.remotePrincipal(),
                "The retained password skipped the menu checks");
        t.voice();
        const auto analyser = game.tasks()->first("Voice_Analyser");
        t.click("analyser_close " + std::to_string(analyser.instance));
        game.state()->speed = 1;
        t.click("highsecurity_proceed");
        require(game.currentLanNode()->id == pageLess && game.remotePrincipal() && game.remotePrincipal()->security == 2 &&
                    game.permitsRemote(RemoteOperation::ListFiles) && !game.permitsRemote(RemoteOperation::ReadLogs) &&
                    !game.permitsRemote(RemoteOperation::OpenConsole), "The retained menu lost the selected access thresholds");
        t.click(t.menu(0));
        t.frames(10);
        reset(t.button("fileserverscreen_maintitle"));
    }
    enter(false);
    t.row(SecurityChallengeKind::Password);
    t.button("passwordscreen_password")->caption = "wrong";
    t.frames(2);
    require(t.desktop.buttons().get("passwordscreen_password") && !game.remoteIdentity(),
            "Wrong LAN password retired the child or granted access");
    t.button("passwordscreen_password")->caption = "lan-fixture-password";
    t.frames(5);
    require(t.desktop.buttons().get("highsecurity_proceed") && f.level(SecurityChallengeKind::Password) == 1 &&
            !game.remotePrincipal() && !game.permitsRemote(RemoteOperation::ListFiles),
            "LAN password bypassed the parent");
    t.click("highsecurity_proceed");
    require(!game.remotePrincipal(), "Password alone unlocked the LAN main server");
    t.voice();
    const auto score = game.state()->highSecurityHacks.value();
    t.click("highsecurity_proceed");
    t.frames(10);
    require(game.remotePrincipal() && game.remotePrincipal()->name == "Valid" &&
            game.remotePrincipal()->security == (f.custom ? 2 : 1) && game.state()->highSecurityHacks == score + 1 &&
            f.level(SecurityChallengeKind::Password) == 10 && f.level(SecurityChallengeKind::Voice) == 10 &&
            t.button("menuscreen_subtitle")->caption == "Main Menu", "LAN parent did not commit its native grant and reset");
    require(game.permitsRemote(RemoteOperation::ListFiles) && !game.permitsRemote(RemoteOperation::ReadRecords) &&
            game.permitsRemote(RemoteOperation::ReadLogs) == !f.custom &&
            game.permitsRemote(RemoteOperation::OpenConsole) == !f.custom, "LAN menu thresholds differ");
    capture("lan-main-server-menu.bmp");
    const auto *logs = &*game.state()->findComputer(f.address)->logs;
    const auto logCount = logs->entries().size();
    const auto date = game.state()->date;
    const auto &route = game.state()->route;
    const AccessLog entry{date, route[route.size() - 2], "PLAYER", 1, 0, {"Accessed fileserver"}};
    t.click(t.menu(0));
    require(logs->entries().size() == logCount + 1 && logs->entries().back().visible == entry &&
            logs->entries().back().original == entry, "LAN Files did not log entry on the physical server");
    t.frames(10);
    require(t.button("fileserverscreen_maintitle")->caption == "Main Server" &&
            t.button("fileserverscreen_subtitle")->caption == "File server", "LAN file authority did not open Files");
    if (research) {
        deliverResearch(t, *research, *f.research);
        std::cout << f.name << " collection, decryption, upload and settlement passed\n";
        return;
    }
    t.click("fileserverscreen_click 3 " + f.address); t.frames(10);
    require(t.desktop.buttons().get(t.menu(0)) != nullptr, "LAN Files did not return to the main server menu");
    if (f.custom) {
        t.click(t.menu(1)); t.frames(2);
        require(!t.desktop.buttons().get("logscreen_maintitle"), "Read-only LAN access opened Logs");
        t.click(t.menu(0)); t.frames(10);
        const auto row = t.button("fileserverscreen_file 0");
        const auto bounds = t.button("fileserverscreen_filenametitle")->bounds;
        const auto header = t.whiteInk(bounds);
        t.click("hud_lanview");
        t.click("lansystem " + std::to_string(pageLess));
        require(game.lanPath().back() == pageLess, "The retained-Files test could not stage the page-less node");
        t.click("lan_connect");
        require(game.currentLanNode()->id == pageLess && game.lanConnectionEpoch() == physical,
                "The retained-Files test did not reach the page-less node on its original connection");
        require(!game.remoteIdentity() && !game.permitsRemote(RemoteOperation::ListFiles),
                "A page-less File Server inherited another node's Files grant");
        t.click("lan_title");
        auto &state = *game.state();
        state.speed = 1;
        const auto overdue = state.date - 1;
        std::erase_if(state.worldSchedule->events, [](const auto &event) {
            return isStatelessPackEvent(event, "hacker-elite", "offer-expiry");
        });
        state.worldSchedule->insertPack(overdue, Test::basePackEvent("offer-expiry"));
        state.worldNextUpdate = overdue;
        t.frame();
        require(state.worldNextUpdate > overdue &&
                    std::ranges::none_of(state.worldSchedule->events, [&](const auto &event) {
                        return isStatelessPackEvent(event, "hacker-elite", "offer-expiry") && event.date == overdue;
                    }), "A retained Files page blocked an unrelated world update at " +
                        std::to_string(state.date) + " with cursor " + std::to_string(state.worldNextUpdate));
        require(header > 0 && t.whiteInk(bounds) == header, "A page-less File Server blanked the retained Files view");
        const auto beforeRow = logs->entries().size();
        const auto &fileBank = *state.findHost(f.address)->files;
        const auto first = fileServerRows(fileBank).front();
        const auto *file = first.file ? fileBank.find(*first.file) : nullptr;
        const auto detail = file ? "Accessed file " + file->data.title : "Accessed memory file index 0";
        const AccessLog rowEntry{state.date, route[route.size() - 2], "PLAYER", 1, 0, {detail}};
        t.click(row->id());
        require(t.desktop.buttons().contains(row) && logs->entries().size() == beforeRow + 1 &&
                    logs->entries().back().visible == rowEntry && logs->entries().back().original == rowEntry,
                "The retained Files row did not append the paired access log on its physical LAN");
        require(game.currentLanNode()->id == pageLess && game.lanConnectionEpoch() == physical &&
                    !game.remoteIdentity() && !game.permitsRemote(RemoteOperation::ListFiles),
                "The file row restored the revoked grant or changed traversal");
        require(file != nullptr, "The retained Files fixture has no file in its first row");
        const auto source = file->data;
        if (const auto analyser = game.tasks()->first("Voice_Analyser")) {
            game.tasks()->deselect();
            t.click("analyser_close " + std::to_string(analyser.instance));
            t.frame();
            require(!game.voiceAnalyser(analyser), "Voice Analyser still covers gateway memory");
        }
        const auto copier = t.launch("File_Copier", 1);
        t.click(row->id());
        require(!game.tasks()->selected(), "The retained file row did not consume the File Copier selection");
        for (int i = 0; i < 400 && game.fileCopier(copier)->phase != FileCopierPhase::Destination; ++i) t.frame();
        require(game.fileCopier(copier)->phase == FileCopierPhase::Destination,
                "The retained file row did not supply the File Copier source");
        const auto slot = state.gateway.files.findPlacement(source);
        require(slot && *slot < 48, "No visible memory slot for the retained file");
        t.click("hud_memory");
        t.frames(6);
        game.tasks()->select(copier);
        const auto memoryRow = t.button("memory_block " + std::to_string(*slot));
        const auto column = memoryRow->bounds.w - 5;
        const auto receiver = t.desktop.buttons().findAt({memoryRow->bounds.x + column, memoryRow->bounds.y + 1});
        require(receiver == memoryRow, "Retained File Copier destination is covered by " +
                (receiver ? receiver->id() : std::string("no widget")));
        t.click(memoryRow->id(), 1, column);
        const auto *copied = state.gateway.files.atMemory(*slot);
        require(copied && copied->data == source, "Retained File Copier did not store the selected file in gateway memory");
        require(fileBank.find(*first.file) && fileBank.find(*first.file)->data == source && !game.remoteIdentity(),
                "Retained File Copier changed its source or Guest scope");
        t.click("memory_title");
        t.frames(6);
        t.click("filecopier_close " + std::to_string(copier.instance));
        t.click("fileserverscreen_click 3 " + f.address);
        verifyGuestLanMainMenu(t, pageLess);
        require(!t.desktop.buttons().contains(row) && game.lanConnectionEpoch() == physical,
                "Closing retained Files kept its rows or changed the connection");
        t.click("hud_lanview");
        t.click("lansystem 7"); t.click("lan_connect");
        require(game.currentLanNode()->id == 7 && game.lanConnectionEpoch() == physical && !game.remoteIdentity() &&
                !t.desktop.buttons().contains(row) && !game.permitsRemote(RemoteOperation::ListFiles),
                "A hub inherited the retained Files page or authority");
        t.click("worldmap_connect"); t.frames(10);
    } else {
        t.click(t.menu(1)); t.frames(10);
        require(t.button("logscreen_maintitle")->caption == "Log Server" &&
                t.button("logscreen_subtitle")->caption == "Access Logs", "LAN administrator could not open Logs");
        t.click("logscreen_close"); t.frames(10);
        t.click(t.menu(2)); t.frames(10);
        t.command("exit", 10);
        require(t.desktop.buttons().get(t.menu(2)) != nullptr, "LAN Console did not return to the main-server menu");
        t.click(t.menu(2)); t.frames(10);
        t.command("cd sys", 10); t.command("delete"); t.command("shutdown");
        require(game.state()->findComputer(f.address)->running, "LAN kernel failure destroyed the physical computer");
    }
    require(!game.state()->connected && !game.remoteIdentity() && !game.currentLanNode() &&
            !t.desktop.buttons().get("lan_overlay") && t.desktop.buttons().get("hud_lanview"),
            "LAN disconnect retained the view or removed the installed toolbar control");
    if (!restore) {
        game.save(*f.shared->sessions, *f.shared->content);
        std::cout << f.name << " staged entry, password/voice scope, menu permissions and disconnect passed\n";
    }
}

void retainedLanConsole(Fixture &f, SDL_Renderer &renderer) {
    Tour t(f, renderer);
    auto &game = f.session;
    t.dial("hud_lanview");
    game.state()->speed = 1;
    t.click("hud_lanview");
    t.click("lansystem 7");
    t.click("lansystem 15");
    t.click("lan_connect");
    t.click("lan_main_server_ok");
    t.row(SecurityChallengeKind::Password);
    const auto fieldBeforeHop = t.button("passwordscreen_password");
    const auto breaker = t.launch("Password_Breaker", 4);
    t.click(fieldBeforeHop->id());
    const auto hop = [&](unsigned id) {
        t.click("hud_lanview");
        require(t.button("lan_title")->bounds.w > 0, "LAN hop could not open the map");
        t.click("lansystem " + std::to_string(id));
        require(std::ranges::find(game.lanPath(), id) != game.lanPath().end(),
                "LAN hop could not stage node " + std::to_string(id));
        t.click("lan_connect");
        t.click("lan_title");
        require(game.currentLanNode()->id == id, "LAN hop did not enter node " + std::to_string(id));
        require(!game.remoteIdentity(), "LAN hop kept the old authority");
    };
    hop(18);
    fieldBeforeHop->caption = "wrong";
    t.frames(3);
    require(game.passwordBreaker(breaker) && game.passwordBreaker(breaker)->targeted &&
                t.desktop.buttons().contains(fieldBeforeHop) && !game.remoteIdentity(),
            "The hop retired the main-server field or accepted a wrong password");
    t.click("passwordbreaker_close " + std::to_string(breaker.instance));
    fieldBeforeHop->caption = "lan-fixture-password";
    t.frames(5);
    Test::voiceScenario(t, f.home.parent_path(), "lan-main-server", hop);
    t.click("highsecurity_proceed");
    t.frames(10);
    require(game.currentLanNode()->id == 18 && game.remotePrincipal() && game.remotePrincipal()->security == 1 &&
                game.permitsRemote(RemoteOperation::ListFiles) && game.permitsRemote(RemoteOperation::ReadLogs) &&
                game.permitsRemote(RemoteOperation::OpenConsole) &&
                std::ranges::equal(game.lanPath(), std::array{3u, 7u, 15u, 18u}),
            "The retained main-server login lost traversal or selected permissions");
    t.click(t.menu(0));
    t.frames(10);
    require(t.button("fileserverscreen_maintitle")->caption == "Main Server", "Retained authority did not open Files");
    t.click("fileserverscreen_click 3 " + f.address);
    t.frames(10);
    t.click(t.menu(1));
    t.frames(10);
    require(t.button("logscreen_maintitle")->caption == "Log Server", "Retained authority did not open Logs");
    t.click("logscreen_close");
    t.frames(10);
    t.click(t.menu(2));
    t.frames(10);
    t.command("cd usr", 10);
    const auto title = t.button("console_title");
    const auto field = t.button("console_typehere");
    const auto row = t.button("console_text 20");
    const auto &before = *game.state()->findHost(f.address)->files;
    const auto files = before;
    require(field->caption == "usr:>" && !files.entries().empty(), "Console target has no file to delete");
    t.command("delete", 0);
    for (int i = 0; i < 12 && row->caption != "Deleting all files in USR..."; ++i)
        t.frame(true, 250);
    require(row->caption == "Deleting all files in USR..." && before == files,
            "The Console did not reach a pending file deletion");
    const auto physical = game.lanConnectionEpoch();
    const auto foreground = f.shared->assets->theme.color("DefaultText").rgb();
    const auto consoleText = [&](SDL_Color color) {
        return color.r == foreground.r && color.g == foreground.g && color.b == foreground.b;
    };
    const auto ink = t.pixelCount(row->bounds, consoleText);
    require(ink > 0, "The pending delete did not draw any Console text");

    t.click("hud_lanview");
    t.click("lansystem 19");
    t.click("lan_connect");
    t.click("lan_title");
    require(game.currentLanNode()->id == 19 && game.lanConnectionEpoch() == physical &&
                !game.remoteIdentity() && !game.permitsRemote(RemoteOperation::OpenConsole) &&
                t.desktop.buttons().contains(title), "Page-less entry changed the physical route or kept Console authority");
    require(t.pixelCount(row->bounds, consoleText) == ink, "Page-less entry blanked the Console");

    rejects([&] { (void)game.prepareConsole({ConsoleAction::Erase, ConsoleDirectory::User}); });
    rejects([&] { (void)game.prepareConsole({ConsoleAction::Enter}, {}, 15); });
    for (int i = 0; i < 80 && !before.formatted(); ++i) t.frame(true, 1001);
    require(before.entries().empty() && before.formatted() && game.currentLanNode()->id == 19 &&
                game.lanConnectionEpoch() == physical && !game.remoteIdentity(),
            "Queued deletion did not finish on the physical LAN as Guest");

    t.click("console_typehere");
    SDL_Event text{};
    text.type = SDL_EVENT_TEXT_INPUT;
    text.text.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    text.text.text = "exit";
    t.desktop.event(text, ++f.now);
    require(field->caption == "usr:>exit", "Retained Console lost its text input after the hop");
    t.click("console_post");
    hop(18);
    for (int i = 0; i < 16 && t.desktop.buttons().contains(title); ++i) t.frame(true, 1001);
    verifyGuestLanMainMenu(t, 18);
    require(game.lanConnectionEpoch() == physical && !t.desktop.buttons().contains(title),
            "Queued Exit did not retire the Console on its original LAN connection");

    const auto enterHub = [&] {
        t.click("hud_lanview");
        t.click("lansystem 7");
        t.click("lan_connect");
    };
    enterHub();
    require(game.currentLanNode()->id == 7 && game.lanConnectionEpoch() == physical,
            "Entering a hub after Console Exit changed the connection");

    const auto authenticate = [&] {
        t.click("hud_lanview");
        t.click("lansystem 15");
        t.click("lan_connect");
        t.click("lan_main_server_ok");
        t.row(SecurityChallengeKind::Password);
        t.button("passwordscreen_password")->caption = "lan-fixture-password";
        t.frames(5);
        t.voice();
        const auto analyserTask = game.tasks()->first("Voice_Analyser");
        t.click("analyser_close " + std::to_string(analyserTask.instance));
        game.state()->speed = 1;
        t.click("highsecurity_proceed");
    };
    authenticate();
    t.frames(10);
    t.click(t.menu(1));
    const auto logRow = t.button("logscreen_log 0");
    hop(18);
    const auto deleter = t.launch("Log_Deleter", 3);
    const auto &logs = *game.state()->findComputer(f.address)->logs;
    const auto slot = logs.entries().size() - 1;
    const auto original = logs.entries()[slot].original;
    require(original && logs.entries()[slot].visible == original, "Retained Logs fixture lacks a visible entry");
    require(game.tasks()->selected() == deleter, "Log Deleter was not selected on the retained page");
    t.click(logRow->id());
    const auto *work = game.logDeleter(deleter);
    require(work && work->slot == static_cast<int>(slot) && !game.tasks()->selected(),
            "The retained Logs row did not target the physical log slot");
    for (int i = 0; i < 400 && game.logDeleter(deleter)->slot != -1; ++i) t.frame();
    require(logs.entries()[slot].visible && logs.entries()[slot].visible->type == -1 &&
                logs.entries()[slot].original == original && !game.remoteIdentity(),
            "The retained Log Deleter changed the original or lost Guest scope");
    SDL_Event drop{};
    drop.type = SDL_EVENT_MOUSE_BUTTON_UP;
    drop.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    drop.button.button = SDL_BUTTON_RIGHT;
    t.desktop.event(drop, ++f.now);
    t.click("logdeleter_close " + std::to_string(deleter.instance));
    require(!game.logDeleter(deleter), "Closing the retained Log Deleter did not retire its window");
    t.click("logscreen_close");
    verifyGuestLanMainMenu(t, 18);
    require(game.lanConnectionEpoch() == physical && !t.desktop.buttons().contains(logRow),
            "Closing retained Logs kept its rows or changed the connection");

    enterHub();
    authenticate();
    t.frames(10);
    t.click(t.menu(2));
    t.frames(10);
    hop(18);
    const auto shutdownRow = t.button("console_text 20");
    t.command("cd sys", 10);
    t.command("delete", 35);
    t.command("shutdown", 0);
    constexpr std::string_view disconnect = "System failure - disconnecting remote users...";
    for (int i = 0; i < 60 && shutdownRow->caption != disconnect; ++i) t.frame(true, 1001);
    require(shutdownRow->caption == disconnect, "The retained Console did not reach the missing-kernel disconnect");

    t.frame(true, 1);
    t.frame(true, 3000);
    require(game.state()->connected && game.lanConnectionEpoch() == physical &&
                std::ranges::equal(game.lanPath(), std::array{3u, 7u, 15u, 18u}) &&
                game.state()->findComputer(f.address)->running && t.desktop.buttons().contains(shutdownRow),
            "The retained Console altered the physical LAN at the disconnect deadline");
    t.frame(true, 1);
    require(!game.state()->connected && game.lanPath().empty() && !game.remoteIdentity() &&
                game.state()->findComputer(f.address)->running && !t.desktop.buttons().contains(shutdownRow),
            "The delayed shutdown did not release the retained Console and LAN route");

    game.save(*f.shared->sessions, *f.shared->content);
    const auto reopened = prepareSession(*f.shared->sessions, *f.shared->content, game.state()->profile, {}, {}, nullptr,
                                         f.shared->resources->reader());
    require(reopened.state()->sameWorld(*game.state()), "The retained Console shutdown changed on reopen");
}

void lanStatusNodesJourney(Fixture &f, SDL_Renderer &renderer, bool restore) {
    auto &game = f.session;
    auto &computers = game.state()->companyWorld->computers;
    auto &topology = *std::ranges::find(computers, f.address, &SessionComputer::address)->lanTopology;
    constexpr unsigned fileServer = 5;
    constexpr unsigned partialNode = 6;
    if (!restore) {
        topology.find(3)->authoredNote = "Check the dispatch register.";
        topology.nodes.push_back({fileServer, LanNodeKind::FileServer, 600, 100, 2});
        topology.links.push_back({4, fileServer, 3});
        topology.nodes.push_back({partialNode, LanNodeKind::Hub, 750, 100, 2});
        topology.links.push_back({fileServer, partialNode, 1});
        topology.links.push_back({fileServer, partialNode, 2});
    }
    const std::array partialLinks{LanLink{fileServer, partialNode, 1}, LanLink{fileServer, partialNode, 2}};
    const auto isPartialHop = [](const LanLink &link) { return link.from == fileServer && link.to == partialNode; };
    require(std::ranges::equal(topology.links | std::views::filter(isPartialHop), partialLinks),
            "The saved parallel partial links lost their distinct visibility");
    const auto *captured = topology.find(fileServer);
    require(captured && captured->kind == LanNodeKind::FileServer && !captured->passwordChallenge,
            "The save lost the page-less File Server node");
    Tour t(f, renderer);
    t.dial("hud_lanview");
    game.state()->speed = 1;
    const auto connection = game.lanConnectionEpoch();
    const auto before = game.state()->findComputer(f.address)->logs;
    using namespace Test::Scenario;
    const auto root = f.home.parent_path();
    DesktopInput input{&renderer, SDL_GetRenderWindow(&renderer), &t.desktop, f.now, {}};
    auto host = input.bindings(f.shared->assets->theme, root, "");
    bindLan(host, game);
    host.insert(host.end(), {
        {"click", {String}, Nil, [&](Args a) -> ScriptValue {
            t.click(text(a[0]));
            return {};
        }},
        {"select_node", {Integer}, Nil, [&](Args a) -> ScriptValue {
            t.click("lansystem " + std::to_string(number(a[0])), 13, 42);
            return {};
        }},
        {"same_connection", {}, Boolean, [&](Args) {
            return game.state()->connected && game.lanConnectionEpoch() == connection;
        }},
        {"same_logs", {}, Boolean, [&](Args) { return game.state()->findComputer(f.address)->logs == before; }},
        {"password", {}, Boolean, [&](Args) { return bool(game.lanPasswordNode()); }},
        {"identity", {}, Boolean, [&](Args) { return bool(game.remoteIdentity()); }},
        {"world_tick", {}, Nil, [&](Args) -> ScriptValue {
            std::erase_if(game.state()->worldSchedule->events, [](const auto &event) {
                return isStatelessPackEvent(event, "hacker-elite", "npc-dispatch");
            });
            game.state()->date = game.state()->worldNextUpdate + 1;
            t.frame();
            return {};
        }},
    });
    const auto bytes = Detail::readFile(root / "lan_status.lua", maxScriptSourceBytes);
    ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "lan_status.lua", std::move(host));
    const std::array<ScriptValue, 1> args{restore};
    std::get<std::monostate>(suite.invoke("run", args));
    if (!restore) game.save(*f.shared->sessions, *f.shared->content);
    std::cout << "LAN status nodes, saved File Server traversal and pursuit passed\n";
}

void lanScenario(Tour &tour, const char *script, std::string_view entry, std::vector<ScriptHostFunction> extra);

void lanForceRedialJourney(Fixture &f, SDL_Renderer &renderer) {
    auto &game = f.session;
    const bool publicServer = f.name == "lan-force-public-redial";
    const bool replacementPhase = f.name == "lan-force-phase-redial";
    const auto endpoint = publicServer ? Test::companyPublic : secondTestLan;
    const auto lock = [&](std::string_view computer) {
        return *game.state()->findComputer(computer)->lanTopology->find(24)->lock;
    };
    std::optional<std::uint32_t> heldCpuTime;
    Tour t(f, renderer, [&] { return heldCpuTime.value_or(f.now); });
    t.dial("hud_lanview");
    t.click("hud_lanview");
    const auto tool = t.launch("LAN_Force", 6);
    t.click("lansystem 24");
    game.state()->speed = 1;
    t.frames(10);
    const auto work = [&] { return game.lanDiscovery(tool); };
    const auto checkWork = [&](std::string_view phase) {
        using namespace Test::Scenario;
        lanScenario(t, "lan_force_work.lua", phase, {
            {"phase", {}, String, [&](Args) { return work() ? lanDiscoveryPhaseId(work()->phase) : std::string{}; }},
            {"completed", {}, Integer, [&](Args) { return work() ? std::int64_t(work()->completed) : -1; }},
            {"required", {}, Integer, [&](Args) { return work() ? std::int64_t(work()->required) : -1; }},
            {"instance", {}, String, [&](Args) { return std::to_string(tool.instance); }},
            {"replacement", {}, Boolean, [&](Args) { return replacementPhase; }},
        });
    };
    checkWork("partial");
    require(lock(f.address) == LanLock{true, true}, "Partial Force work opened the original lock");

    heldCpuTime = f.now;
    t.click("worldmap_connect");
    t.frames(10);
    require(!game.state()->connected, "Could not disconnect from the first LAN");
    t.dial("messagescreen_maintitle", endpoint);
    checkWork("partial");
    require(game.state()->connected && game.state()->route.back() == endpoint &&
            game.lanPursuit().phase == LanPursuitPhase::Dormant, "The second dial did not reset pursuit");

    heldCpuTime.reset();
    game.state()->speed = 1;
    game.state()->randomSeed = 42;
    game.state()->worldNextUpdate = game.state()->date + 3600;
    t.frame();
    checkWork("finished");
    require(lock(f.address) == LanLock{false, true}, "The final Force tick did not open the originally targeted lock");
    if (replacementPhase) {
        require(game.lanPursuit().phase == LanPursuitPhase::Dormant && game.state()->randomSeed == 42 &&
                    lock(secondTestLan) == LanLock{true, true},
                "Replacement completion changed the second lock, pursuit or RNG");
        return;
    }
    const auto armed = game.lanPursuit();
    require(armed == LanPursuit{LanPursuitPhase::Alert, {}, f.now, 8000} &&
            game.state()->randomSeed == 0x45a3c485, "Force did not arm the administrator alert");
    if (!publicServer) {
        require(game.currentLanNode()->id == 3 && lock(secondTestLan) == LanLock{true, true},
                "Force changed the second LAN's node or lock");
        return;
    }
    require(!game.currentLanNode() && game.lanPath().empty(), "The public dial activated LAN traversal");
    const auto sirens = [&] {
        return std::ranges::count_if(t.desktop.takeSoundCommands(), [](const auto &command) {
            const auto *sound = std::get_if<PlaySound>(&command);
            return sound && sound->resource == "sounds/siren.wav";
        });
    };
    const auto control = t.button("hud_lanview");
    require(!SDL_HasRectIntersection(&control->bounds, &t.button("hud_analyser")->bounds),
            "The LAN View and Connection Analysis controls overlap");
    t.click("hud_lanview");
    t.click("messagescreen_maintitle");
    require(!t.desktop.buttons().get("lan_overlay") && sirens() == 0,
            "The public-server alert opened a map or sounded before the monitor update");
    t.frame();
    const auto brightness = [&] {
        unsigned sum = 0;
        t.pixelCount(control->bounds, [&](SDL_Color color) { sum += color.r + color.g + color.b; return false; });
        return sum;
    };
    SDL_Event motion{};
    motion.type = SDL_EVENT_MOUSE_MOTION;
    motion.motion.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    require(SDL_RenderCoordinatesToWindow(&renderer, 0, 0, &motion.motion.x, &motion.motion.y),
            "Pointer conversion failed");
    t.desktop.event(motion, ++f.now);
    require(t.desktop.buttons().state(control) == ButtonState::Normal,
            "Pointer interaction already highlighted the LAN View control");
    const auto beforeHighlight = brightness();
    for (auto &event : game.state()->worldSchedule->events) {
        event.date += 86400;
        if (isLoanInterestEvent(event)) game.state()->loanInterestNext = event.date;
    }
    game.state()->worldNextUpdate = game.state()->date - 1;
    t.frame(true, 9000);
    auto announced = armed;
    announced.hudHighlighted = true;
    require(game.lanPursuit() == announced && !game.security()->progress.tracing,
            "The inactive monitor did not publish its highlight or advanced pursuit");
    require(sirens() == 1, "The inactive monitor did not queue a single siren");
    require(brightness() != beforeHighlight, "The LAN View control did not render its highlight");
    game.state()->worldNextUpdate = game.state()->date - 1;
    t.frame();
    require(game.lanPursuit() == announced && sirens() == 0, "The inactive monitor repeated its announcement");

    t.click("worldmap_connect");
    t.frames(10);
    require(!game.state()->connected && game.lanPursuit() == armed && t.button("hud_lanview") == control,
            "Disconnect did not clear the highlight while retaining the alert and toolbar control");
    t.dial("messagescreen_maintitle");
    require(game.lanPursuit() == LanPursuit{} && game.currentLanNode()->id == 3 &&
            lock(f.address) == LanLock{false, true}, "Redial did not reset the monitor or preserve the opened lock");
}

void lanForceJourney(Fixture &f, SDL_Renderer &renderer, bool restore) {
    auto &game = f.session;
    const auto lock = [&](unsigned id) { return *game.state()->findComputer(f.address)->lanTopology->find(id)->lock; };
    Tour t(f, renderer);
    if (restore) {
        require(lock(24) == LanLock{false, true} && lock(26) == LanLock{true, false} &&
                game.lanPursuit().phase == LanPursuitPhase::Dormant && !game.tasks()->first("LAN_Force"),
                "Reopening lost the forced lock or restored transient tool/pursuit state");
        t.dial("hud_lanview");
        t.click("hud_lanview");
        t.click("lansystem 7");
        const auto tool = t.launch("LAN_Force", 6);
        game.state()->randomSeed = 42;
        t.click("lansystem 24");
        game.state()->speed = 1;
        t.frames(10);
        const auto *work = game.lanDiscovery(tool);
        require(work && work->phase == LanDiscoveryPhase::Scanning && work->completed == 90 &&
                game.lanPursuit().phase == LanPursuitPhase::Dormant && game.state()->randomSeed == 42,
                "Forcing the reopened lock skipped work or woke pursuit early");
        t.frame();
        work = game.lanDiscovery(tool);
        require(work && work->phase == LanDiscoveryPhase::Finished && lock(24) == LanLock{false, true} &&
                game.lanPursuit() == LanPursuit{LanPursuitPhase::Alert, {}, f.now, 8000} &&
                game.state()->randomSeed == 0x45a3c485,
                "Forcing the reopened lock did not start a fresh alert at completion");
        return;
    }
    t.dial("hud_lanview");
    game.state()->speed = 1;
    const auto access = game.lanConnectionEpoch();
    const auto tool = t.launch("LAN_Force", 6);
    const auto suffix = " " + std::to_string(tool.instance);
    const auto work = [&] { return game.lanDiscovery(tool); };
    const auto sirens = [&] {
        return std::ranges::count_if(t.desktop.takeSoundCommands(), [](const auto &command) {
            const auto *sound = std::get_if<PlaySound>(&command);
            return sound && sound->resource == "sounds/siren.wav";
        });
    };
    t.click("hud_lanview");
    t.click("lansystem 7");
    require(work() && work()->phase == LanDiscoveryPhase::Idle && game.lanPath().back() == 7 &&
                !game.tasks()->selected() && game.tasks()->isLastTarget(tool),
            "The hub click did not consume Force's target selection");
    t.click("lansystem 24");
    require(work()->phase == LanDiscoveryPhase::Idle && lock(24) == LanLock{true, true},
            "Force started on a subsequent click without being selected again");
    const auto selectForce = [&] {
        t.click("lanforce_border" + suffix, 2);
        t.frame();
        require(game.tasks()->selected() == tool, "Force could not be reselected");
    };
    game.state()->speed = 0;
    selectForce();
    t.click("lansystem 26");
    require(work()->phase == LanDiscoveryPhase::Targeted, "Could not target the first lock while paused");
    selectForce();
    t.click("lansystem 7");
    require(work()->phase == LanDiscoveryPhase::Idle && !game.tasks()->selected(),
            "A hub click did not clear the pending Force target");
    selectForce();
    t.click("lansystem 26");
    require(work()->phase == LanDiscoveryPhase::Targeted, "Could not target a lock after clearing the pending target");
    selectForce();
    t.click("lansystem 24");
    const bool denied = f.name == "lan-force-denied";
    const bool error = f.name == "lan-force-error";
    const auto required = denied ? 25 : 100;
    require(work()->phase == LanDiscoveryPhase::Targeted && work()->required == required &&
            game.lanPath().back() == 7 && lock(24) == LanLock{true, true}, "Force selection traversed or changed the lock");
    (void)sirens();
    game.state()->randomSeed = 42;
    game.state()->speed = 1;
    t.frame();
    require(work()->phase == LanDiscoveryPhase::Scanning && work()->completed == 0,
            "Targeting tick consumed work or failed to start");
    game.state()->speed = 0;
    selectForce();
    t.click("lansystem 26");
    require(work()->phase == LanDiscoveryPhase::Scanning && work()->completed == 0 && !game.tasks()->selected(),
            "A target click did not consume the selection while Force was working");
    game.state()->speed = 1;
    for (auto completed = 10; completed < required; completed += 10) {
        t.frame();
        require(work()->completed == completed && lock(24) == LanLock{true, true} &&
                game.lanPursuit().phase == LanPursuitPhase::Dormant && game.state()->randomSeed == 42,
                "Force published effects before reaching its work requirement");
    }
    t.frame(!error);
    require(game.lanConnectionEpoch() == access && game.currentLanNode()->id == 3 && !game.remoteIdentity() &&
            !game.canOperateLanLocks() && lock(26) == LanLock{true, false}, "Force changed scope, authority or a different lock");
    if (denied || error) {
        require(lock(24) == LanLock{true, true} && game.lanPursuit().phase == LanPursuitPhase::Dormant &&
                game.state()->randomSeed == 42 && sirens() == 0, "Denied or failed Force published world effects");
        if (error) require(!work() && t.desktop.takeError().has_value(), "Failed wake did not retire the task");
        else require(work() && work()->phase == LanDiscoveryPhase::Failed && work()->completed == required &&
                     t.button("lanforce_progress" + suffix)->caption == "Lock unchanged", "Selected Force denial was not displayed");
        return;
    }
    require(work()->phase == LanDiscoveryPhase::Finished && lock(24) == LanLock{false, true} &&
            t.button("lanforce_progress" + suffix)->caption == "Lock opened" && t.button("lanforce_progress" + suffix)->bounds.w == 120,
            "Force did not open the primary lock or display completion");
    const auto armed = game.lanPursuit();
    require(armed == LanPursuit{LanPursuitPhase::Alert, {}, f.now, 8000} && game.state()->randomSeed == 0x45a3c485 &&
            sirens() == 0, "Force did not arm the native delay silently");
    game.state()->speed = 0;
    selectForce();
    t.click("lansystem 26");
    require(work()->phase == LanDiscoveryPhase::Finished && work()->completed == 0 && !game.tasks()->selected() &&
            t.button("lanforce_progress" + suffix)->caption == "Lock opened" &&
            t.button("lanforce_progress" + suffix)->bounds.w == 120, "Retargeting finished Force changed its result");
    require(!game.lanPursuit().hudHighlighted && sirens() == 0, "Paused Force announced the alert before a world update");
    game.state()->speed = 1;
    for (auto &event : game.state()->worldSchedule->events) {
        event.date += 86400;
        if (isLoanInterestEvent(event)) game.state()->loanInterestNext = event.date;
    }
    game.state()->date = game.state()->worldNextUpdate + 1;
    t.frame();
    const auto alarm = game.lanPursuit();
    const auto alertedSeed = game.state()->randomSeed;
    require(alarm.hudHighlighted && alarm.phase == armed.phase && alarm.armedAt == armed.armedAt &&
                alarm.delay == armed.delay && sirens() == 1,
            "The update after forcing the lock did not announce the existing alert");
    require(work()->phase == LanDiscoveryPhase::Idle && work()->completed == 0 && lock(26) == LanLock{true, false},
            "Finished Force did not discard its replacement target");
    t.click("lanforce_border" + suffix, 2);
    t.frame();
    t.click("lansystem 24");
    require(work()->phase == LanDiscoveryPhase::Targeted && game.lanPath().back() == 24,
            "An open lock could not be traversed and targeted again");
    t.frames(11);
    require(work()->phase == LanDiscoveryPhase::Finished && game.lanPursuit() == alarm &&
            game.state()->randomSeed == alertedSeed && sirens() == 0, "Force restarted an already active alert");
    t.click("lanforce_border" + suffix, 2);
    t.frame();
    t.click("lansystem 26");
    require(work()->phase == LanDiscoveryPhase::Targeted, "Could not select a new lock");
    t.click("lanforce_close" + suffix);
    t.frame();
    require(!work() && lock(26) == LanLock{true, false}, "Closing Force changed an unfinished lock");

    const auto pending = t.launch("LAN_Force", 6);
    t.click("lansystem 26");
    t.frame();
    const auto *started = game.lanDiscovery(pending);
    require(started && started->phase == LanDiscoveryPhase::Scanning, "Could not start the stale-target case");
    t.click("worldmap_connect");
    t.frames(3);
    require(!game.lanConnectionEpoch() && !game.lanDiscovery(pending) && lock(26) == LanLock{true, false},
            "Disconnect retained work or changed an unfinished lock");
    game.save(*f.shared->sessions, *f.shared->content);
}

void lanLogServerJourney(Fixture &f, SDL_Renderer &renderer, bool restore) {
    constexpr auto pageLess = 3u;
    const bool rollback = f.name == "lan-log-server-rollback";
    if (!restore && (f.name == "lan-log-server" || rollback)) {
        auto &computers = f.session.state()->companyWorld->computers;
        auto &lan = *std::ranges::find(computers, f.address, &SessionComputer::address)->lanTopology;
        lan.nodes.push_back({pageLess, LanNodeKind::FileServer, 450, 50, 2});
        lan.links.push_back({2, pageLess, 3});
    }
    Tour t(f, renderer);
    auto &game = f.session;
    t.dial("hud_lanview");
    game.state()->speed = 1;
    t.click("hud_lanview");
    t.click("lansystem 2");
    require(game.lanPath().size() == 1, "Log server bypassed its hub");
    t.click("lansystem 1");
    t.click("lansystem 2");
    t.click("lan_connect");
    const auto welcome = t.button("messagescreen_message");
    require(welcome->caption.empty() && t.button("lan_log_server_ok")->bounds.w > 0,
            "Log-server welcome did not start its reveal with OK available");
    game.state()->worldNextUpdate = game.state()->date - 1;
    t.frame();
    require(game.atLanLogServer() && game.lanPursuit().phase == LanPursuitPhase::Alert &&
                !game.permitsRemote(RemoteOperation::ReadLogs),
            "Entering the log server lost pursuit or granted access");
    const auto entries = [&] { return game.state()->findComputer(f.address)->logs->entries().size(); };
    const auto before = entries();
    const auto hopToPageLess = [&] {
        t.click("hud_lanview");
        t.click("lansystem " + std::to_string(pageLess));
        t.click("lan_connect");
        t.click("lan_title");
        require(game.currentLanNode()->id == pageLess && !game.remoteIdentity(),
                "The page-less hop failed to move or revoke access");
    };
    const auto hopFromWelcome = [&] {
        hopToPageLess();
        require(t.button("lan_log_server_ok")->bounds.w > 0 && !game.lanPasswordNode(),
                "The page-less hop lost the welcome or opened its challenge early");
    };
    if (f.name == "lan-log-server" && !restore) {
        require(!welcome->caption.empty() && !welcome->caption.ends_with("password to continue."),
                "Log-server welcome did not reveal gradually");
        t.pressReturn();
    } else {
        if (rollback) hopFromWelcome();
        t.click("lan_log_server_ok");
    }
    t.frames(4);
    require(t.button("passwordscreen_maintitle")->caption == "Log Server", "Log server did not open its own password page");
    t.button("passwordscreen_password")->caption = "wrong";
    t.frames(4);
    require(entries() == before && !game.remoteIdentity(), "Wrong log-server password changed logs or access");
    const auto breaker = t.launch("Password_Breaker", 4);
    t.click("passwordscreen_password");
    const auto *work = game.passwordBreaker(breaker);
    require(work && work->targeted && work->progress.nominal == 300, "Incorrect log-server password task binding");
    t.click("passwordbreaker_close " + std::to_string(breaker.instance));
    const auto passwordField = t.button("passwordscreen_password");
    const auto takeLoginCues = [&] {
        return std::ranges::count_if(t.desktop.takeSoundCommands(), [](const auto &command) {
            const auto *play = std::get_if<PlaySound>(&command);
            return play && play->resource == "sounds/login.wav";
        });
    };
    (void)takeLoginCues();
    passwordField->caption = "fixture-log-code";
    if (rollback || f.name == "lan-log-server-denied") {
        bool failure = false;
        for (unsigned i = 0; i < 8 && !failure; ++i) {
            t.frame(false);
            failure = t.desktop.takeError().has_value();
        }
        require(failure && entries() == before && game.lanPasswordNode() && !game.remoteIdentity() &&
                    !t.desktop.buttons().get("logscreen_maintitle"),
                "Rejected Logs entry changed the password page, log bank or access");
        require(game.currentLanNode()->id == (rollback ? pageLess : 2u), "Rejected Logs entry moved the active node");
        require(t.desktop.buttons().contains(passwordField) && takeLoginCues() == 0,
                "Rejected Logs entry retired the password field or published its login cue");
        return;
    }
    t.frames(8);
    require(entries() == before + 1 && game.permitsRemote(RemoteOperation::ReadLogs) &&
                !game.permitsRemote(RemoteOperation::ListFiles) && !game.permitsRemote(RemoteOperation::OpenConsole) &&
                t.button("logscreen_maintitle")->caption == "Log Server",
            "Log-server password did not publish its single scoped grant and log");
    require(!t.desktop.buttons().contains(passwordField) && takeLoginCues() == 1,
            "Accepted Logs entry retained the password field or missed its single login cue");
    t.click("logscreen_close");
    t.frames(3);
    require(game.atLanLogServer() && game.permitsRemote(RemoteOperation::ReadLogs), "Log close followed an absent next page");
    const auto row = t.button("logscreen_log 0");
    if (f.name == "lan-log-server") {
        const auto physical = game.lanConnectionEpoch();
        const auto bounds = t.button("logscreen_maintitle")->bounds;
        const auto title = t.whiteInk(bounds);
        t.click("hud_lanview");
        t.click("lansystem " + std::to_string(pageLess));
        t.click("lan_connect");
        require(game.currentLanNode()->id == pageLess && game.lanConnectionEpoch() == physical &&
                    !game.remoteIdentity() && !game.permitsRemote(RemoteOperation::ReadLogs),
                "A page-less File Server inherited a Logs grant");
        t.click("lan_title");

        auto &state = *game.state();
        state.speed = 1;
        const auto overdue = state.date - 1;
        std::erase_if(state.worldSchedule->events, [](const auto &event) {
            return isStatelessPackEvent(event, "hacker-elite", "offer-expiry");
        });
        state.worldSchedule->insertPack(overdue, Test::basePackEvent("offer-expiry"));
        state.worldNextUpdate = overdue;
        t.frame();
        require(state.worldNextUpdate > overdue &&
                    std::ranges::none_of(state.worldSchedule->events, [&](const auto &event) {
                        return isStatelessPackEvent(event, "hacker-elite", "offer-expiry") && event.date == overdue;
                    }), "A retained Logs page blocked an unrelated world update");
        require(title > 0 && t.whiteInk(bounds) == title, "A page-less File Server blanked the retained Logs title");
        const auto beforeRow = entries();
        t.click(row->id());
        t.frame();
        require(t.desktop.buttons().contains(row) && entries() == beforeRow && !game.remoteIdentity(),
                "A retained log row without a selected tool changed the bank or grant");
        t.click("logscreen_close");
        require(t.desktop.buttons().contains(row) && !t.desktop.buttons().get("menuscreen_subtitle"),
                "The retained dedicated log server followed an absent next page");
    }
    t.click("hud_lanview");
    t.click("lansystem 1");
    t.click("lan_connect");
    t.frames(4);
    require(game.currentLanNode()->kind == LanNodeKind::Hub && !game.remoteIdentity() &&
                !t.desktop.buttons().contains(row) && !t.desktop.buttons().get("logscreen_maintitle"),
            "An entered hub retained Logs or its scope");
    if (f.name == "lan-log-server") {
        t.click("hud_lanview");
        t.click("lansystem 2");
        t.click("lan_connect");
        const auto physical = game.lanConnectionEpoch();
        const auto beforeLogin = entries();
        std::optional<TaskHandle> retainedBreaker;
        if (restore) {
            hopFromWelcome();
            t.pressReturn();
            t.button("passwordscreen_password")->caption = "wrong";
        } else {
            t.click("lan_log_server_ok");
            game.state()->gateway.cpus = {1000};
            const auto field = t.button("passwordscreen_password");
            field->caption = "wrong";
            retainedBreaker = t.launch("Password_Breaker", 4);
            t.click(field->id());
            const auto *targeted = game.passwordBreaker(*retainedBreaker);
            require(targeted && targeted->targeted, "The open prompt did not accept Password Breaker");
            hopToPageLess();
            require(t.desktop.buttons().contains(field) && field->caption == "wrong",
                    "The page-less hop replaced the open password field");
        }
        const auto staged = std::vector(game.lanPath().begin(), game.lanPath().end());
        require(game.lanPasswordNode() && game.lanPasswordNode()->id == 2 &&
                    t.button("passwordscreen_maintitle")->caption == "Log Server",
                "The page-less hop lost the original log-server challenge");
        t.frames(4);
        require(entries() == beforeLogin && !game.remoteIdentity(), "Wrong retained password changed the log bank or grant");
        if (retainedBreaker) {
            require(game.passwordBreaker(*retainedBreaker), "Password Breaker lost its retained field");
            for (unsigned i = 0; i < 100 && game.passwordBreaker(*retainedBreaker); ++i) t.frame();
            require(!game.passwordBreaker(*retainedBreaker), "Password Breaker did not finish on the retained field");
        } else {
            t.button("passwordscreen_password")->caption = "fixture-log-code";
        }
        t.frames(8);
        t.click("logscreen_close");
        require(t.button("logscreen_maintitle")->caption == "Log Server" && entries() == beforeLogin + 1 &&
                    game.permitsRemote(RemoteOperation::ReadLogs) && !game.permitsRemote(RemoteOperation::ListFiles) &&
                    !game.permitsRemote(RemoteOperation::OpenConsole) && game.lanConnectionEpoch() == physical &&
                    game.currentLanNode()->id == pageLess && std::ranges::equal(game.lanPath(), staged),
                "The retained log-server login changed traversal or lost its scoped Logs grant");
        const auto &accepted = game.state()->findComputer(f.address)->logs->entries().back();
        require(accepted.visible && accepted.visible == accepted.original &&
                    accepted.visible->data[0] == "Password authentication accepted", "Retained login logged the wrong evidence");
        t.click("hud_lanview");
        t.click("lansystem 1");
        t.click("lan_connect");
        require(!game.remoteIdentity() && !game.lanLogServerPage() && !t.desktop.buttons().get("logscreen_maintitle"),
                "Leaving the retained log-server page kept its access");
    }
    if (!restore) game.save(*f.shared->sessions, *f.shared->content);
    std::cout << "LAN log-server entry, password, log scope and pursuit passed\n";
}

void lanScenario(Tour &tour, const char *script, std::string_view entry,
                 std::vector<ScriptHostFunction> extra = {}) {
    using namespace Test::Scenario;
    auto &f = tour.f;
    const auto root = f.home.parent_path();
    DesktopInput input{&tour.renderer, SDL_GetRenderWindow(&tour.renderer), &tour.desktop, f.now, {}};
    auto host = input.bindings(f.shared->assets->theme, root, "reception");
    bindLan(host, f.session);
    const auto pursuit = f.session.lanPursuit();
    host.push_back({"milliseconds", {}, Integer, [&](Args) { return std::int64_t(f.now); }});
    host.push_back({"can_operate_locks", {}, Boolean, [&](Args) { return f.session.canOperateLanLocks(); }});
    host.push_back({"same_pursuit", {}, Boolean, [&](Args) { return f.session.lanPursuit() == pursuit; }});
    host.insert(host.end(), extra.begin(), extra.end());
    const auto bytes = Detail::readFile(root / script, maxScriptSourceBytes);
    ScriptProgram suite(std::string(bytes.begin(), bytes.end()), script, std::move(host));
    const std::array<ScriptValue, 1> args{f.developmentViews()};
    std::get<std::monostate>(suite.invoke(entry, args));
}

void lanPursuitJourney(Fixture &f, SDL_Renderer &renderer, bool restore) {
    auto &game = f.session;
    const bool custom = f.name.ends_with("-custom");
    const bool failure = f.name.ends_with("-error");
    const bool monitorCatch = f.name.ends_with("-monitor");
    const bool queuedAttempt = f.name.ends_with("-queued");
    auto investigator = [&]() -> const SessionNpcPerson & {
        const auto &people = game.state()->npcWorld->people;
        return *std::ranges::find(people, 7, &SessionNpcPerson::person);
    };
    const auto event = [&]() {
        const auto &events = game.state()->worldSchedule->events;
        const auto found = std::ranges::find_if(events, [&](const auto &entry) {
            return registeredEventEffect(*f.shared->content, entry.pack) == npcAttemptEventName;
        });
        require(found != events.end() && found->pack.payload == "Speaker", "Named LAN investigation attempt missing");
        return *found;
    };
    const auto verifyQueue = [&]() {
        const auto &missions = investigator().missions;
        require(missions.size() == 2 && missions.front().type == 6 && missions.front().traceHacker == "PLAYER" &&
                missions.front().links == std::vector{f.address} && missions.front().npcPriority,
                "LAN trace investigation did not precede the former queue head");
        const auto &offers = game.state()->missionBoard->offers;
        require(std::ranges::none_of(offers, [&](const auto &offer) { return offer.mission.id == missions.front().id; }),
                "LAN trace investigation remained on the public board");
    };
    const auto &progress = game.lanPursuit();
    if (restore) {
        require(progress.phase == LanPursuitPhase::Dormant && !game.currentLanNode(),
                "Restore resumed transient LAN pursuit");
        if (queuedAttempt) {
            const auto &missions = investigator().missions;
            require(missions.size() == 1 && missions.front().type != 6,
                    "Restore lost the former head or revived the consumed investigation");
            const auto scheduled = event();
            require(scheduled.date > game.state()->date, "Restore lost the pending attempt deadline");
            game.state()->date = scheduled.date;
            auto waiting = game.prepareWorldUpdate();
            game.commitSecurity(waiting);
            require(event() == scheduled && investigator().missions.size() == 1,
                    "The saved attempt ran at its exact deadline");
            game.state()->date = game.state()->worldNextUpdate + 1;
            auto next = game.prepareWorldUpdate();
            game.commitSecurity(next);
            require(investigator().missions.empty() &&
                        std::ranges::none_of(game.state()->worldSchedule->events, [&](const auto &candidate) {
                            return candidate.sequence == scheduled.sequence;
                        }), "The later attempt did not consume the former head");
            return;
        }
        verifyQueue();
        const auto scheduled = event();
        const auto before = game.state()->findComputer(f.address)->logs->entries();
        game.state()->date = scheduled.date + 1;
        game.state()->worldNextUpdate = scheduled.date;
        auto update = game.prepareWorldUpdate();
        game.commitSecurity(update);
        require(investigator().missions.size() == 1 &&
                std::ranges::none_of(game.state()->worldSchedule->events, [&](const auto &candidate) {
                    return candidate.sequence == scheduled.sequence;
                }) && game.state()->findComputer(f.address)->logs->entries() != before,
                "Saved LAN investigation did not use the scheduled log-trace path");
        return;
    }

    if (!custom && !failure) {
        const std::array<std::uint32_t, 3> path{3, 7, 15};
        const auto first = advanceLanPursuit(*f.shared->content, {}, 42, 15, true, path, 42);
        const auto date = lanInvestigationDate(*f.shared->content, 100, 42);
        require(first.state.delay == 8000 && first.random == 0x45a3c485 && date.date == 126 &&
                date.random == 0x45a3c485, "LAN native timer truncation or RNG width differs");

        constexpr std::uint32_t roundingSeed = 1294143;
        const auto rounded = advanceLanPursuit(*f.shared->content, {}, 42, 15, true, path, roundingSeed);
        const auto investigation = lanInvestigationDate(*f.shared->content, 100, roundingSeed);
        require(rounded.state.delay == 11000 && rounded.random == 0x1e12c537,
                "The LAN timer must round to binary32 before truncating");
        require(investigation.date == 131 && investigation.random == 0x1e12c537,
                "The LAN investigation must truncate the extended result");
        const auto beforeDeadline = advanceLanPursuit(*f.shared->content, rounded.state, 11041,
                                                      15, true, path, rounded.random);
        require(beforeDeadline.state == rounded.state && beforeDeadline.random == rounded.random &&
                    !beforeDeadline.beginTrace,
                "The LAN timer advanced one millisecond before its rounded deadline");
        const auto atDeadline = advanceLanPursuit(*f.shared->content, rounded.state, 11042,
                                                  15, true, path, rounded.random);
        require(atDeadline.state.phase == LanPursuitPhase::Following && atDeadline.state.administrator == path.front() &&
                    atDeadline.beginTrace,
                "The LAN timer did not start pursuit at exact equality");

        const std::array<std::uint32_t, 6> radioPath{3, 7, 14, 7, 14, 15};
        const LanPursuit atReceiver{LanPursuitPhase::Following, 14, 42, 8000};
        const auto next = advanceLanPursuit(*f.shared->content, atReceiver, 8042, 15, true, radioPath, 42);
        require(next.state.phase == LanPursuitPhase::Following && next.state.administrator == 7 &&
                    next.state.armedAt == 8042 && next.state.delay == 8000 && next.random == 0x45a3c485,
                "LAN pursuit did not take the hop after the first visit to the radio receiver");
    }
    require(!game.state()->missions.empty(), "LAN fixture requires a former assignment");
    auto former = game.state()->missions.front();
    former.id = static_cast<std::uint32_t>(game.state()->missionBoard->nextMissionId++);
    const auto formerId = former.id;
    std::ranges::find(game.state()->npcWorld->people, 7, &SessionNpcPerson::person)->missions.push_back(std::move(former));
    Tour t(f, renderer);
    t.dial("hud_lanview");
    game.state()->speed = 1;
    const auto admittedTick = [&](unsigned elapsed = 110) {
        game.state()->date = game.state()->worldNextUpdate + 1;
        t.frame(true, elapsed);
    };
    t.frame();
    require(progress.phase == LanPursuitPhase::Dormant && !game.security()->progress.tracing,
            "Entering a router woke the LAN administrator");
    t.click("hud_lanview");
    lanScenario(t, "lan_pursuit.lua", "notice_hidden");
    t.click("lansystem 7"); t.click("lan_connect");
    t.frame();
    require(progress.phase == LanPursuitPhase::Dormant && !game.security()->progress.tracing,
            "Entering a hub woke the LAN administrator");

    t.click("hud_lanview"); t.click("lansystem 15"); t.click("lan_connect");
    (void)t.desktop.takeSoundCommands();
    if (!custom && !failure) {
        game.state()->date = game.state()->worldNextUpdate;
        const auto seed = game.state()->randomSeed;
        t.frame();
        require(progress.phase == LanPursuitPhase::Dormant && game.state()->randomSeed == seed,
                "LAN pursuit advanced at the world-update deadline");
    }
    const bool insensitive = f.name.ends_with("-insensitive");
    {
        using enum ScriptKind;
        lanScenario(t, "lan_pursuit.lua", "alert_timing", {
            {"admitted_tick", {Integer}, Nil, [&](auto args) -> ScriptValue {
                admittedTick(static_cast<unsigned>(std::get<std::int64_t>(args[0])));
                return {};
            }},
            {"alert_delay", {}, Integer, [&](auto) { return std::int64_t(progress.delay); }},
            {"has_administrator", {}, Boolean, [&](auto) { return progress.administrator.has_value(); }},
            {"tracing", {}, Boolean, [&](auto) { return game.security()->progress.tracing; }},
            {"hud_highlighted", {}, Boolean, [&](auto) { return progress.hudHighlighted; }},
            {"sensitive", {}, Boolean, [&](auto) { return !insensitive; }},
            {"quiet", {}, Boolean, [&](auto) { return f.name.ends_with("-quiet"); }},
        });
    }
    if (insensitive) return;
    if (custom) require(progress.delay == 250, "Selected pursuit did not choose its own delay");
    else require(progress.delay >= 5000 && progress.delay <= 15000 && progress.delay % 1000 == 0,
                 "Default pursuit did not use integral native seconds");

    lanScenario(t, "lan_pursuit.lua", "notice_hidden");
    t.click("hud_lanview");
    lanScenario(t, "lan_pursuit.lua", "notice_alert");
    admittedTick(progress.armedAt + progress.delay - f.now - 1);
    require(progress.phase == LanPursuitPhase::Alert, "LAN administrator entered before its deadline");
    if (!custom) {
        const auto seed = game.state()->randomSeed;
        t.frame(true, 1);
        require(progress.phase == LanPursuitPhase::Alert && game.state()->randomSeed == seed,
                "Elapsed LAN timer bypassed the world-update gate");
    }
    admittedTick(1);
    require(progress.phase == LanPursuitPhase::Following && progress.administrator == 3 &&
            game.security()->progress.tracing, "Administrator arrival did not start a trace at the route entry");
    lanScenario(t, "lan_pursuit.lua", "notice_follow");
    admittedTick(progress.delay);
    require(progress.administrator == 7, "Administrator skipped the intervening hub");

    t.desktop.draw();
    const auto entry = t.button("lansystem 3")->bounds;
    const auto hub = t.button("lansystem 7")->bounds;
    const auto server = t.button("lansystem 15")->bounds;
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer, nullptr),
        SDL_DestroySurface);
    const auto pixel = [&](int x, int y) {
        SDL_Color color{};
        require(pixels && SDL_ReadSurfacePixel(pixels.get(), x, y, &color.r, &color.g, &color.b, &color.a),
                "Could not read LAN pursuit pixels");
        return std::array{color.r, color.g, color.b, color.a};
    };
    constexpr std::array<std::uint8_t, 4> followed{225, 75, 59, 255}, staged{92, 211, 148, 255};
    const auto y = hub.y + hub.h / 2;
    require(pixel(hub.x, hub.y + 5) == followed &&
                pixel((entry.x + entry.w + hub.x) / 2, y) == followed &&
                pixel((hub.x + hub.w + server.x) / 2, y) == staged,
            "LAN View did not distinguish the administrator's followed wire from the remaining route");
    lanScenario(t, "lan_pursuit.lua", "retract");
    admittedTick(progress.armedAt + progress.delay - f.now);
    require(progress.phase == LanPursuitPhase::Alert && game.currentLanNode()->id == 15,
            "Retracting the staged path did not restart pursuit");
    lanScenario(t, "lan_pursuit.lua", "notice_default_alert");
    t.click("lansystem 7");
    t.click("lan_title");
    t.click("hud_lanview");
    require(game.lanPath().back() == 15 && game.currentLanNode()->id == 15,
            "Reopening LAN View did not restage its reachable active node");
    t.click("lan_title");
    admittedTick(progress.armedAt + progress.delay - f.now);
    admittedTick(progress.delay);
    admittedTick(progress.delay);
    require(progress.administrator == 15 && progress.phase == LanPursuitPhase::Following,
            "Administrator did not follow the rebuilt path");
    admittedTick(1);
    require(progress.phase == LanPursuitPhase::Caught && investigator().missions.size() == 1,
            "Arrival committed catch effects before the catch tick");
    t.click("hud_lanview");
    lanScenario(t, "lan_pursuit.lua", "notice_caught");
    t.click("lan_title");

    if (monitorCatch) {
        auto stop = game.prepareSecurity(SecurityEvent::EndTrace);
        game.commitSecurity(stop);
        for (unsigned tick = 0; tick < 4 && game.security()->progress.flagged != 0; ++tick) {
            game.state()->date = std::max(game.state()->worldNextUpdate, game.security()->progress.monitorDeadline) + 1;
            auto update = game.prepareWorldUpdate();
            game.commitSecurity(update);
        }
        require(game.security()->progress.flagged == 0, "Monitor did not flag the proxy");
        const std::array<std::size_t, 1> proxy{0};
        auto disable = game.prepareSystemDisable({proxy, false});
        game.commitSecurity(disable);
        require(!game.security()->progress.tracing, "The proxy tool started the test trace early");
        game.state()->date = std::max(game.state()->worldNextUpdate, game.security()->progress.monitorDeadline) + 1;
    } else if (!custom && !failure) {
        // Make the next physical trace hop due on the same tick as the LAN catch.
        require(game.state()->connected && game.security()->progress.cursor == 1,
                "Fixture did not reach the final physical trace hop");
        game.state()->date = std::max(game.state()->worldNextUpdate, game.security()->progress.deadline) + 1;
    } else {
        game.state()->date = game.state()->worldNextUpdate + 1;
    }
    std::optional<std::uint64_t> dueAttempt;
    if (queuedAttempt) {
        auto &schedule = *game.state()->worldSchedule;
        dueAttempt = schedule.nextSequence;
        schedule.insertPack(game.state()->date - 1, Test::basePackEvent("npc-attempt", "Speaker"));
    }
    const auto before = f.record();
    if (failure) {
        using enum ScriptKind;
        const auto scenario = f.name.ends_with("-sequence-error") ? "rejected_sequence"
            : f.name.ends_with("-consequence-error") ? "rejected_consequences"
            : f.name.ends_with("-attempt-error") ? "rejected_attempt" : "rejected_catch";
        lanScenario(t, "lan_pursuit.lua", scenario, {
            {"tick_catch", {}, Nil, [&](auto) -> ScriptValue {
                t.frame(false, 1);
                return {};
            }},
            {"same_world", {}, Boolean, [&](auto) { return f.record() == before; }},
            {"connected", {}, Boolean, [&](auto) { return game.state()->connected; }},
        });
        return;
    }
    std::optional<SessionSecurityChange> pending;
    using enum ScriptKind;
    lanScenario(t, "lan_pursuit.lua", "published_catch", {
        {"prepare_catch", {}, Nil, [&](auto) -> ScriptValue {
            pending.emplace(game.prepareWorldUpdate(f.now + 1));
            return {};
        }},
        {"preview_disconnect", {}, Boolean, [&](auto) {
            return pending->outcome() == SecurityCaughtOutcome::Disconnect && !pending->caught();
        }},
        {"monitor_due", {}, Boolean, [&](auto) { return monitorCatch; }},
        {"preview_suspicious_log", {}, Boolean, [&](auto) {
            const auto &logs = pending->state().findComputer(f.address)->logs->entries();
            return std::ranges::any_of(logs, [](const auto &pair) {
                return pair.visible && pair.visible == pair.original && pair.visible->suspicious > 0 &&
                    pair.visible->owner == "PLAYER";
            });
        }},
        {"revise_route", {Boolean}, Boolean, [&](auto args) {
            const std::array<std::uint32_t, 3> staged{3, 7, 15};
            return game.stageLanPath(std::span(staged).first(std::get<bool>(args[0]) ? 3 : 2));
        }},
        {"try_publish_preview", {}, Boolean, [&](auto) {
            try {
                game.commitSecurity(pending.value());
                return true;
            } catch (const std::exception &) {
                return false;
            }
        }},
        {"tick_catch", {}, Nil, [&](auto) -> ScriptValue {
            t.frame(true, 1);
            return {};
        }},
        {"same_world", {}, Boolean, [&](auto) { return f.record() == before; }},
        {"connected", {}, Boolean, [&](auto) { return game.state()->connected; }},
        {"has_principal", {}, Boolean, [&](auto) { return game.remotePrincipal() != nullptr; }},
        {"pursuit_cleared", {}, Boolean, [&](auto) { return game.lanPursuit() == LanPursuit{}; }},
        {"custom_attempt", {}, Boolean, [&](auto) { return custom; }},
        {"attempt_event", {}, String, [&](auto) {
            const auto attempt = event().pack;
            return attempt.owner + ":" + attempt.name;
        }},
    });
    if (dueAttempt) {
        const auto &missions = investigator().missions;
        require(missions.size() == 1 && missions.front().id == formerId,
                "The due attempt consumed the former head instead of the new LAN investigation");
        const auto &events = game.state()->worldSchedule->events;
        require(std::ranges::count_if(events, isNpcAttemptEvent) == 1 &&
                    event().sequence == *dueAttempt + 1,
                "The due attempt removed or replaced the catch's later deadline");
    } else {
        verifyQueue();
    }
    const auto delay = event().date - game.state()->date;
    require(custom ? delay == 45 : delay >= 20 && delay <= 40, "LAN attempt date differs from the selected rule");
    game.save(*f.shared->sessions, *f.shared->content);
    std::cout << f.name << " LAN pursuit, disconnect and scheduled investigation passed\n";
}

void modemJourney(Fixture &f, SDL_Renderer &renderer, const fs::path &root, bool restore) {
    auto &game = f.session;
    const auto physical = [&] { return game.state()->findComputer(f.address); };
    const auto &alias = *game.state()->findHost(modemNumber);
    require(alias.lanDialUp == LanDialUp{f.address, 24} && !alias.files &&
            game.state()->computerAt(modemNumber) == physical() && !game.state()->findComputer(modemNumber),
            "Dial-up number acquired a separate computer or file bank");
    require(physical()->lanTopology->find(24)->visibility == (restore || f.wiredModem() ? 2 : 0),
            "Modem visibility did not match the saved fixture");
    if (f.name == "lan-modem-offline" || f.name == "lan-modem-private") {
        const auto before = f.record();
        auto pending = game.prepareConnection({"127.0.0.1", modemNumber}, true, *f.shared->content);
        require(pending.outcome() == (f.name.ends_with("offline") ? ConnectionOutcome::Offline : ConnectionOutcome::Private) &&
                f.record() == before && !pending.connected(), "Alias bypassed owning computer admission");
        game.commitConnection(pending);
        require(physical()->lanTopology->find(24)->visibility == 0, "Rejected dial revealed its modem");
        if (f.name.ends_with("private")) {
            auto allowed = game.prepareConnection({"127.0.0.1", Test::companyPublic, modemNumber}, true, *f.shared->content);
            require(allowed.outcome() == ConnectionOutcome::Allowed && allowed.connected(),
                    "Same-company route did not admit protected dial-up");
            require(physical()->lanTopology->find(24)->visibility == 0, "Connection preparation revealed its modem");
        }
        return;
    }

    Tour t(f, renderer);
    const bool hud = f.name != "lan-modem-no-hud";
    const bool internal = f.wiredModem();
    if (internal) t.dial("messagescreen_message");
    else if (hud) t.dial("messagescreen_message", modemNumber);
    else {
        game.state()->speed = 1;
        const auto at = std::ranges::find(game.state()->links, modemNumber);
        require(at != game.state()->links.end(), "Dial-up address missing from Links");
        t.click("linksscreen_link " + std::to_string(at - game.state()->links.begin()));
        for (unsigned i = 0; i < 60 && !game.state()->connected; ++i) t.frame();
    }
    if (!internal) {
        require(game.state()->route.back() == modemNumber && game.currentLanNode() && game.currentLanNode()->id == 24 &&
                !game.lanPasswordNode() && !game.remoteIdentity() &&
                !t.desktop.buttons().get("passwordscreen_password") && bool(t.desktop.buttons().get("hud_lanview")) == hud,
                "Dial-up entry did not select the modem status as Guest");
        lanScenario(t, "lan_modem.lua", "dialled");
        require(game.currentLanNode()->visibility == 2, "Successful dial did not reveal its modem");
        const auto &log = physical()->logs->entries().back();
        require(log.visible && log.visible == log.original && log.visible->type == 2,
                "Dial-up connection did not write a paired physical log");
        if (!hud) return;
        const auto &relay = game.state()->findComputer(Test::companyPublic)->logs->entries().back();
        require(relay.visible && relay.visible == relay.original && relay.visible->data[0] == modemNumber,
                "Relay log changed the raw dial-up destination");
        if (!restore) {
            t.desktop.draw();
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer, nullptr),
                SDL_DestroySurface);
            require(pixels && SDL_SaveBMP(pixels.get(), (root / "lan-modem-entry.bmp").string().c_str()), "Modem capture failed");
        }
    }

    const auto launchModem = [&] {
        require(game.lanPasswordNode() && !game.remotePrincipal(), "Modem skipped its password challenge");
        lanScenario(t, "lan_modem.lua", "guarded");
        auto field = t.button("passwordscreen_password");
        const auto task = t.launch("Password_Breaker", 4);
        t.click("passwordbreaker " + std::to_string(task.instance));
        t.click("passwordscreen_password");
        const auto *breaker = game.passwordBreaker(task);
        require(breaker && breaker->targeted && breaker->progress.nominal == 200 &&
                game.passwordScreenKey() == modemNumber, "Modem target used the wrong password challenge");
        const auto physicalEpoch = game.lanConnectionEpoch();
        if (internal) {
            lanScenario(t, "lan_modem.lua", "retain");
            require(game.currentLanNode()->id == 25 && game.lanPasswordNode() && game.lanPasswordNode()->id == 24 &&
                        game.passwordScreenKey() == modemNumber && t.desktop.buttons().contains(field) && !game.remoteIdentity(),
                    "The page-less hop lost the open modem challenge or its dial-up number");
        }
        field->caption = "lan-fixture-password";
        t.frames(2);
        require(game.lanPasswordNode() && t.desktop.buttons().contains(field), "Main-server password opened the modem");
        if (internal) {
            const auto *retained = game.passwordBreaker(task);
            require(retained && retained->targeted, "The modem hop lost its Password Breaker target");
        }
        field->caption = "fixture-modem-password";
        t.frames(4);
        const auto *identity = game.remoteIdentity();
        require(identity && identity->name == "Admin" && identity->security == 1 &&
                !game.lanPasswordNode() && !game.permitsRemote(RemoteOperation::ListFiles) &&
                !t.desktop.buttons().contains(field),
                "Accepted modem password did not open the status with scoped authority");
        lanScenario(t, "lan_modem.lua", "accepted");
        if (internal) require(game.lanConnectionEpoch() == physicalEpoch && game.currentLanNode()->id == 25 &&
                                  std::ranges::equal(game.lanPath(), std::array{3u, 7u, 24u, 25u}),
                              "The retained modem login changed traversal");
        const auto &entry = physical()->logs->entries().back();
        require(entry.visible && entry.original == entry.visible && entry.visible->data[0] == "Password authentication accepted",
                "Modem challenge did not write to the physical access log");
    };

    game.state()->speed = 1;
    if (internal) {
        lanScenario(t, "lan_modem.lua", f.name == "lan-modem-deferred" ? "deferred" : "wired");
        launchModem();
        require(game.state()->route.back() == f.address, "Internal modem changed the dialled route");
        return;
    }
    t.click("hud_lanview"); t.click("lansystem 7"); t.click("lan_cancel");
    require(t.button("lan_title")->bounds.w > 0 && game.lanPath().size() == 1 && game.lanPath()[0] == 24,
            "Reset lost the alias-specific entry or graph");
    t.click("hud_lanview");
    launchModem();

    t.click("hud_lanview"); t.click("lansystem 7"); t.click("lansystem 15"); t.click("lan_connect");
    require(game.atLanMainServer() && !game.remoteIdentity() && game.state()->route.back() == modemNumber,
            "Traversal changed the dialled number or carried the modem grant");
    t.click("lan_main_server_ok"); t.row(SecurityChallengeKind::Password);
    t.button("passwordscreen_password")->caption = "fixture-modem-password";
    t.frames(2);
    require(t.desktop.buttons().get("passwordscreen_password") && !game.remoteIdentity(),
            "Modem password opened the main-server child");
    t.button("passwordscreen_password")->caption = "lan-fixture-password";
    t.frames(4);
    require(f.level(SecurityChallengeKind::Password) == 1 && !game.remotePrincipal(),
            "Main-server PasswordScreen lost its checked scope through the alias");
    t.voice();
    t.click("highsecurity_proceed"); t.frames(10);
    const auto menu = [&](unsigned row) {
        return "menuscreentext " + std::to_string(row) + " " + std::to_string(4 + row) + " " + modemNumber;
    };
    require(game.permitsRemote(RemoteOperation::ListFiles) && game.permitsRemote(RemoteOperation::ReadLogs) &&
            game.permitsRemote(RemoteOperation::OpenConsole), "LAN main-server permissions did not use the physical computer");
    t.click(menu(0)); t.frames(10);
    require(t.button("fileserverscreen_maintitle")->caption == "Main Server", "File page did not reach the physical bank");
    t.click("fileserverscreen_click 3 " + std::string(modemNumber)); t.frames(10);
    t.click(menu(1)); t.frames(10);
    require(t.button("logscreen_maintitle")->caption == "Log Server", "Log page did not reach the physical bank");
    t.click("logscreen_close"); t.frames(10);
    t.click(menu(2)); t.frames(10);
    t.command("exit", 10);
    require(t.desktop.buttons().get(menu(0)) != nullptr, "Console did not return through the alias");
    if (restore) {
        auto &state = *game.state();
        state.setCampaignProgramVersion("revelation", 0.5f);
        state.plotInfectionAttempts = 0;
        if (!state.news) state.news.emplace();
        const auto reports = state.news->size();
        auto &bank = *std::ranges::find(state.hosts, f.address, &SessionHost::address)->files;
        require(bank.insert({"Revelation", 2, 2, 0, 0, 0.5f}).has_value() &&
                    bank.insert({"Faith", 2, 2, 0, 0, 0.5f}).has_value() &&
                    bank.insert({"RevelationTracer", 2, 2}).has_value(),
                "Cannot install the modem's campaign programs");
        auto trace = game.prepareSecurity(SecurityEvent::EndTrace);
        game.commitSecurity(trace);

        t.click(menu(2)); t.frames(10);
        t.command("cd usr", 10);

        auto shutdown = state.missions.front();
        shutdown.id = state.missionBoard->nextMissionId++;
        shutdown.type = 8;
        shutdown.data = f.address;
        auto &investigator = state.npcWorld->people.front();
        auto &person = *state.findPerson(investigator.person);
        person.ratings.uplink = 0;
        investigator.missions.push_back(std::move(shutdown));
        auto &computer = *std::ranges::find(state.companyWorld->computers, f.address, &SessionComputer::address);
        const auto infectedDate = state.date;
        computer.revelationVersion = 0.5f;
        computer.revelationDate = infectedDate;
        state.plotInfections = std::vector{f.address};
        state.worldSchedule->insertPack(state.date - 1, Test::basePackEvent("npc-attempt", person.name));
        state.worldNextUpdate = state.date - 1;
        const auto beforeShutdown = bank;
        auto update = game.prepareWorldUpdate();
        game.commitSecurity(update);
        require(!physical()->running && state.connected && f.session.remotePrincipal() &&
                    *state.findHost(f.address)->files == beforeShutdown,
                "NPC shutdown changed the authenticated route or removed its programs");

        t.command("run faith", 40);
        require(!physical()->running && physical()->revelationVersion == 0.0f &&
                    physical()->revelationDate == infectedDate && state.plotInfections->empty(),
                "Faith did not clean the stopped host without restarting it");
        t.command("run revelationtracer", 40);
        require(state.plotTracerAddress == f.address &&
                    !findConsoleFile(*state.findHost(f.address)->files, "revelationtracer"),
                "Tracer did not record its address and conceal itself on the stopped host");
        t.command("run revelation", 40);
        require(state.connected && state.route.back() == modemNumber && game.atLanMainServer() &&
                    t.desktop.buttons().get("console_typehere"),
                "Console launch disconnected the modem route");
        require(!physical()->running && physical()->revelationVersion == 0.5f &&
                    state.findHost(f.address)->files->formatted() && physical()->logs->entries().empty() &&
                    state.plotInfectionAttempts == 1 && state.news->size() == reports + 1 &&
                    state.news->front().data1 == f.address,
                "Console launch lost the physical infection, file format, logs or report");
    }
    t.click("worldmap_connect"); t.frames(10);
    require(!game.state()->connected && !game.currentLanNode() && !game.remoteIdentity(), "Alias disconnect retained node authority");
    if (!restore) game.save(*f.shared->sessions, *f.shared->content);

    auto history = *game.state();
    auto &computers = history.companyWorld->computers;
    auto &destination = *std::ranges::find(computers, Test::companyPublic, &SessionComputer::address);
    auto &modem = *std::ranges::find(computers, f.address, &SessionComputer::address);
    destination.logs.emplace();
    destination.logs->append({history.date, modemNumber, "PLAYER", 2, 1, {}});
    modem.logs.emplace();
    modem.logs->append({history.date, "LOCAL", "PLAYER", 4, 0, {std::string(Test::companyPublic), {}, {}}});
    LogTraceRule rule(*f.shared->content);
    const auto trace = rule.attempt(history, "PLAYER", Test::companyPublic, 10);
    require(std::ranges::any_of(trace.observations, [&](const auto &observation) {
        const auto *lookup = std::get_if<LogTraceLookup>(&observation);
        return lookup && lookup->endpoint == f.address;
    }), "NPC trace did not resolve the modem as a source location");
}

void verifyDirectoryReissue(const Fixture &f, SessionState staged, const SessionMission &first,
                            SessionRandomState issuingSeed) {
    const auto &content = *f.shared->content;
    const auto resources = f.shared->resources->reader();
    const auto home = f.home / "directory-reissue";
    fs::create_directory(home);
    auto profile = staged.profile;
    profile.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
            "Cannot create reissue checkpoint");
    const SessionStorage storage(home);
    staged.generation = 0;
    staged.randomSeed = issuingSeed;
    auto &server = *std::ranges::find(staged.companyWorld->computers, first.target, &SessionComputer::address);
    server.running = false;
    auto &bank = *std::ranges::find(staged.hosts, first.target, &SessionHost::address)->files;
    require(bank.insert({"Delivery note.txt", 1, 3}).has_value(),
            "Cannot stage the existing delivery file");
    const auto retainedBank = bank;
    const auto retainedAccounts = server.records.entries();
    const auto retainedProgress = staged.progress;
    const auto computerCount = staged.companyWorld->computers.size();
    const auto due = staged.date + 7 * 86400;
    for (auto &event : staged.worldSchedule->events) {
        event.date = due + 86400;
        if (isLoanInterestEvent(event))
            staged.loanInterestNext = event.date;
    }
    std::ranges::sort(staged.worldSchedule->events, {}, &WorldEvent::sequence);
    storage.save(staged, content);

    GameSession game;
    const auto reopen = [&] {
        auto opening = prepareSession(storage, content, staged.profile, {}, {}, nullptr, resources);
        game.publish(opening, content);
    };
    reopen();
    for (unsigned launch = 0; launch < 2; ++launch) {
        const auto handle = game.runInstalledSoftware(agentDirectoryProgram, 1, content, "en");
        require(handle.has_value(), "Cannot relaunch the Directory after abandonment");
        game.openAgentDirectory(*handle, content);
    }
    game.save(storage, content);
    reopen();
    auto &world = *game.state();
    const auto directory = [](const WorldEvent &event) { return event.plotScene() == PlotScene{12, 1}; };
    require(std::ranges::count_if(world.worldSchedule->events, directory) == 2,
            "The paired Directory deadlines disappeared on reopen");
    const auto dispatch = [&](std::uint32_t date) {
        world.date = date;
        world.worldNextUpdate = date - 1;
        auto update = game.prepareWorldUpdate();
        game.commitSecurity(update);
    };
    dispatch(due);
    require(world.missions == staged.missions && world.randomSeed == issuingSeed,
            "Directory reissue dispatched at deadline equality");
    dispatch(due + 1);
    require(world.missions.size() == staged.missions.size() + 1 &&
                std::ranges::none_of(world.worldSchedule->events, directory),
            "Paired reissue deadlines failed to grant exactly one assignment");
    const auto &reissued = world.missions.back();
    const auto *reused = world.findComputer(first.target);
    const auto *delivery = world.findHost(first.target);
    require(reissued.specialMission == 10 && reissued.id != first.id && reissued.target == first.target &&
                reissued.links == first.links && reissued.codes.size() == 1 && reissued.codes != first.codes &&
                std::ranges::find(world.codes, reissued.codes.front()) != world.codes.end(),
            "Directory reissue lost its delivery site or fresh grant");
    require(reused && delivery && delivery->files, "Directory reissue lost the existing server or its bank");
    const auto &accounts = reused->records.entries();
    require(!reused->running && world.companyWorld->computers.size() == computerCount &&
                *delivery->files == retainedBank && accounts.size() == retainedAccounts.size() + 1 &&
                std::equal(retainedAccounts.begin(), retainedAccounts.end(), accounts.begin()) &&
                world.progress == retainedProgress && world.account == staged.account,
            "Directory reissue changed the existing delivery file, records, or settlement state");
    const auto credentials = parseAccessCode(reissued.codes.front().value);
    const auto &appended = accounts.back();
    require(credentials && appended.field("Name") && *appended.field("Name") == credentials->key &&
                appended.field("Password") && *appended.field("Password") == credentials->code,
            "The reissued grant does not match the appended account");
    game.save(storage, content);
    const auto saved = storage.load(staged.profile, content);
    require(saved && saved->state.sameWorld(world), "Directory reissue changed on reload");
}

void agentDirectoryJourney(Fixture &f, SDL_Renderer &renderer, bool restore) {
    Tour t(f, renderer);
    auto &game = f.session;
    const auto &state = *game.state();
    if (f.name == "agent-directory" && !restore)
        game.state()->worldSchedule->retainPlotScene(state.date + 3, 32, 1);
    const auto before = *state.worldSchedule;
    const auto date = state.date;
    const auto random = state.randomSeed;
    if (f.name.starts_with("agent-directory-startup-")) {
        const auto prior = game.startTutorial(*f.shared->content, f.shared->locale);
        t.desktop.takeSoundCommands();
        t.clickSoftware(agentDirectoryProgram, 10);
        t.frame(false);
        const auto error = t.desktop.takeError();
        const auto handle = game.tasks()->first(agentDirectoryProgram);
        const bool duplicate = f.name == "agent-directory-startup-duplicate";
        const bool rejected = duplicate || f.name == "agent-directory-startup-invalid";
        require(game.tasks()->selected() == prior && game.tasks()->contains(prior) &&
                    *state.worldSchedule == before && state.randomSeed == random &&
                    t.desktop.buttons().get("svb_priority 0"),
                "Directory startup changed the previous selection or the world");
        require(bool(handle) != rejected && bool(t.desktop.buttons().get("svb_priority 1")) != rejected,
                "Directory startup published an unexpected task or CPU row");
        if (rejected) {
            const auto reason = duplicate ? "Unavailable or repeated task startup effect" : "Unknown task startup selection";
            require(error && error->find(reason) != std::string::npos &&
                        std::ranges::none_of(t.desktop.buttons().drawing(), [](const auto &row) {
                            return row.button->id().starts_with("agent_directory_");
                        }) && std::ranges::none_of(t.desktop.takeSoundCommands(), [](const auto &sound) {
                            const auto *cue = std::get_if<PlaySound>(&sound);
                            return cue && cue->resource == "sounds/runsoftware.wav";
                        }),
                    "Rejected startup published a directory window or launch cue");
        } else {
            const auto title = "agent_directory_title " + std::to_string(handle.instance);
            require(!error && t.desktop.buttons().get(title), "Skipping startup did not publish the directory");
        }
        return;
    }
    if (f.name == "agent-directory-failure" || f.name == "agent-directory-invalid-view" ||
        f.name == "agent-directory-projection-player" || f.name == "agent-directory-projection-incomplete") {
        const bool presentationFailed = f.name == "agent-directory-invalid-view";
        const bool startupFailed = f.name == "agent-directory-failure";
        TaskHandle prior;
        if (presentationFailed || startupFailed) {
            prior = game.startTutorial(*f.shared->content, f.shared->locale);
            t.frame();
        }
        const auto priorRow = t.desktop.buttons().get("svb_priority 0");
        require(bool(priorRow) == bool(prior), "Expected the previous task row before Directory launch");
        t.desktop.takeSoundCommands();
        t.clickSoftware(agentDirectoryProgram, 10);
        t.frame(false);
        const auto error = t.desktop.takeError();
        require(error && !game.tasks()->first(agentDirectoryProgram) &&
                    game.tasks()->selected() == prior && (!prior || game.tasks()->contains(prior)) &&
                    t.desktop.buttons().get("svb_priority 0") == priorRow &&
                    !t.desktop.buttons().get("svb_priority 1") &&
                    std::ranges::none_of(t.desktop.buttons().drawing(), [](const auto &row) {
                        return row.button->id().starts_with("agent_directory_");
                    }) && std::ranges::none_of(t.desktop.takeSoundCommands(), [](const auto &sound) {
                        const auto *cue = std::get_if<PlaySound>(&sound);
                        return cue && cue->resource == "sounds/runsoftware.wav";
                    }) && *state.worldSchedule == before && state.randomSeed == random,
                "Failed Directory launch changed the previous task or published a window, cue, or callback");
        if (presentationFailed)
            require(error->find("fixture layout rejection") != std::string::npos,
                    "Directory failed before the presentation preflight");
        if (startupFailed)
            require(error->find("after schedule") != std::string::npos,
                    "Directory failed before the Lua startup effect");
        if (f.name == "agent-directory-projection-player")
            require(error->find("Invalid Agent Directory row") != std::string::npos,
                    "Directory failed before rejecting a readable Player identity");
        if (f.name == "agent-directory-projection-incomplete")
            require(error->find("Agent Directory projection omitted rows") != std::string::npos,
                    "Directory failed before rejecting a partial projection");
        return;
    }
    const auto due = date + 7 * 86400;
    const PlotScene directory{12, 1};
    if (restore) {
        const auto count = std::ranges::count_if(before.events, [&](const auto &event) {
            return event.date == due && event.plotScene() == directory;
        });
        require(count == 2 && before.pendingPlots.size() == 1 && before.pendingPlots.front().act == 32 &&
                    before.pendingPlots.front().scene == 1,
                "Runnable directory deadlines or the retained scene did not survive reopening");
    }
    const bool custom = f.name == "agent-directory-custom";
    const auto verifyLaunch = [&](std::uint64_t sequence) {
        const auto &queue = *state.worldSchedule;
        const bool scheduled = custom
            ? std::ranges::find(queue.pendingPlots, PlotSceneEvent{date + 9, sequence, 30, 2}) != queue.pendingPlots.end()
            : std::ranges::any_of(queue.events, [&](const auto &event) {
                return event.date == due && event.sequence == sequence && event.plotScene() == directory;
            });
        require(queue.nextSequence == sequence + 1 && scheduled && state.randomSeed == random,
                "Directory launch lost the selected deadline or shared insertion identity");
    };
    const auto handle = t.launch(custom ? customDirectoryProgram : agentDirectoryProgram, 10);
    if (f.name == "agent-directory-legacy")
        require(*state.worldSchedule == before, "Directory launch changed an uninitialized campaign");
    else
        verifyLaunch(before.nextSequence);
    if (custom) {
        const auto title = "agent_directory_title " + std::to_string(handle.instance);
        const auto window = t.desktop.buttons().get(title);
        const auto schedule = *state.worldSchedule;
        require(window && game.tasks()->first(customDirectoryProgram) == handle, "Pack Directory did not open");
        t.click("svb_priority 0");
        require(t.desktop.buttons().get(title) == window && *state.worldSchedule == schedule &&
                    game.tasks()->first(customDirectoryProgram) == handle && !t.desktop.takeError(),
                "CPU reopen replaced the pack Directory or repeated its launch callback");
    }
    {
        using namespace Test::Scenario;
        const auto root = f.home.parent_path();
        DesktopInput input{&renderer, SDL_GetRenderWindow(&renderer), &t.desktop, f.now, {}};
        auto host = input.bindings(f.shared->assets->theme, root, "");
        const auto bytes = Detail::readFile(root / "agent_directory.lua", maxScriptSourceBytes);
        ScriptProgram scenario(std::string(bytes.begin(), bytes.end()), "agent_directory.lua", std::move(host));
        const std::array<ScriptValue, 3> args{std::to_string(handle.instance), f.name, state.population->people[1].name};
        std::get<std::monostate>(scenario.invoke("browse", args));
    }
    require(!game.tasks()->contains(handle), "Closing the directory left its task installed");
    if (!restore && f.name == "agent-directory") {
        const auto next = state.worldSchedule->nextSequence;
        require(t.launch(agentDirectoryProgram, 10) != handle, "Reopening reused a retired directory task");
        verifyLaunch(next);
        game.save(*f.shared->sessions, *f.shared->content);
    }
    if (restore) {
        auto &world = *game.state();
        auto &schedule = *world.worldSchedule;
        for (auto &event : schedule.events) {
            if (!event.plotScene()) event.date = due + 86400;
            if (isLoanInterestEvent(event)) world.loanInterestNext = event.date;
        }
        std::ranges::sort(schedule.events, {}, [](const WorldEvent &event) {
            return std::pair{event.date, event.sequence};
        });
        world.date = due;
        world.worldNextUpdate = due - 1;
        const auto directoryAssignment = [](const SessionMission &mission) { return mission.specialMission == 10; };
        const auto objectiveCount = [&] { return std::ranges::count_if(world.missions, directoryAssignment); };
        require(!objectiveCount(), "Directory assignment arrived before dispatch");
        auto exact = game.prepareWorldUpdate();
        game.commitSecurity(exact);
        require(!objectiveCount(), "Directory assignment arrived at an equal-date tick");
        world.date = due + 1;
        world.worldNextUpdate = due;
        const auto missionId = world.missionBoard->nextMissionId;
        const auto phase = world.plotPhase;
        const auto issuingSeed = world.randomSeed;
        auto update = game.prepareWorldUpdate();
        require(!objectiveCount(), "Directory assignment published while preparing the candidate");
        game.commitSecurity(update);
        require(objectiveCount() == 1 && world.missionBoard->nextMissionId == missionId + 1 &&
                    world.plotPhase == phase && world.worldSchedule->pendingPlots == before.pendingPlots &&
                    std::ranges::none_of(world.worldSchedule->events, [&](const auto &event) { return event.plotScene() == directory; }),
                "Due directory callbacks changed the campaign phase, consumed the retained scene, or assigned twice");
        const auto &mission = *std::ranges::find_if(world.missions, directoryAssignment);
        require(mission.difficulty == 0 && mission.payment == 10 && mission.links.size() == 1 &&
                    mission.target == mission.links.front() &&
                    mission.codes.size() == 1 && mission.codes.front().address == mission.target &&
                    std::ranges::find(world.links, mission.target) != world.links.end() &&
                    std::ranges::find(world.codes, mission.codes.front()) != world.codes.end(),
                "Directory assignment failed to publish its destination and access grant");
        const auto deliveryAddress = mission.target;
        const auto *server = world.findComputer(deliveryAddress);
        const auto *bank = world.findHost(deliveryAddress);
        const auto credentials = parseAccessCode(mission.codes.front().value);
        const auto *account = server && credentials ? server->records.first("Name", credentials->key) : nullptr;
        require(server && server->layout == ComputerLayout::FileServer && bank && bank->files &&
                    bank->files->memory().size() == 100 && bank->files->entries().empty() &&
                    account && account->field("Password") && *account->field("Password") == credentials->code &&
                    account->field("Security") && *account->field("Security") == "3" &&
                    credentials->key.starts_with("temp") && credentials->key.size() == 8,
                "Directory delivery credentials or bank do not match the assignment");
        const auto briefing = formatSessionText(*f.shared->content, "en", mission.details);
        require(briefing.find(deliveryAddress) != std::string::npos && briefing.find(mission.contact) != std::string::npos &&
                    briefing.find("Login " + std::string(credentials->key) + "\nPassword " + std::string(credentials->code)) != std::string::npos &&
                    briefing.find("50,000 credits") != std::string::npos && briefing.find("partial deliveries") != std::string::npos,
                "Directory briefing omitted the File Server credentials or delivery terms");
        auto duplicate = world;
        auto duplicateSchedule = *duplicate.worldSchedule;
        const CompanyWorldSource unused{};
        (void)runPlotScene(*f.shared->content, duplicate, duplicateSchedule, directory, unused);
        require(duplicate.sameWorld(world) && duplicateSchedule == *world.worldSchedule,
                "An assigned directory objective drew RNG or regenerated the server");
        game.save(*f.shared->sessions, *f.shared->content);
        const auto assigned = prepareSession(*f.shared->sessions, *f.shared->content, world.profile, {}, {}, nullptr,
                                             f.shared->resources->reader());
        require(assigned.state()->missions == world.missions && assigned.state()->links == world.links &&
                    assigned.state()->codes == world.codes && assigned.state()->worldSchedule == world.worldSchedule,
                "Reopening lost the assignment, its grants or the retained scene");
        const auto abandoned = SessionMail(*f.shared->content).prepareAbandonment(*assigned.state(), mission.id);
        require(abandoned.outcome == MailAdmission::MissionAbandoned &&
                    std::ranges::none_of(abandoned.state.missions, directoryAssignment) &&
                    abandoned.state.account == world.account && abandoned.state.mail->uplinkScore == world.mail->uplinkScore &&
                    abandoned.state.mail->neuromancerScore == world.mail->neuromancerScore,
                "Abandoning the optional directory assignment changed the account or ratings");
        verifyDirectoryReissue(f, abandoned.state, mission, issuingSeed);

        const std::string login(credentials->key), contact = mission.contact;
        const auto claim = formatSessionText(*f.shared->content, "en", mission.description);
        t.dial("useridscreen_code 0", deliveryAddress);
        t.click("useridscreen_code 0");
        t.frames(20);
        t.click("useridscreen_proceed");
        t.frames(20);
        require(game.remotePrincipal() && game.remotePrincipal()->name == login &&
                    game.permitsRemote(RemoteOperation::ListFiles),
                "The saved Player grant did not open the delivery server through UserID");
        const auto queueReport = [&](GameSession &session, std::string_view title) {
            auto report = session.prepareMailSend({contact, "Delivery report", std::string(title), {}}, "en");
            require(report.outcome() == MailAdmission::Queued, "Directory report did not reach the employer mailbox");
            session.commitMailSend(report);
        };
        const auto dispatchReport = [&](std::string_view title) {
            queueReport(game, title);
            world.worldNextUpdate = world.date - 1;
            auto dispatch = game.prepareWorldUpdate();
            game.commitSecurity(dispatch);
        };
        const auto balance = world.account.balance;
        const auto messageCount = world.messages.size();
        dispatchReport(std::string(32768, 'x'));
        require(world.mail->pending.empty() && world.messages.size() == messageCount && objectiveCount() == 1,
                "A message without the assignment name was handled as a directory claim");
        dispatchReport(claim);
        require(world.account.balance == balance && objectiveCount() == 1 &&
                    world.messages.back().body.key == "hacker-elite:plot.directory.no-data",
                "An empty delivery paid or failed to send its retry");

        auto &gateway = world.gateway.files;
        if (std::ranges::none_of(gateway.entries(), [](const auto &entry) {
                return entry && entry->data.title == "File_Copier";
            }))
            require(gateway.insert({"File_Copier", 2, 2, 0, 0, 1, 1}).has_value(), "Cannot install delivery File Copier");
        const auto copier = t.launch("File_Copier", 1);
        const auto upload = [&](FileData file) {
            const auto slot = world.gateway.files.findPlacement(file);
            require(slot.has_value(), "No room for a delivery file at the gateway");
            const auto id = world.gateway.files.insert(file, *slot);
            require(id.has_value() && game.fileCopier(copier)->phase == FileCopierPhase::Source,
                    "Cannot stage the next upload source");
            auto source = game.prepareGatewayFileTarget({*id, *slot});
            game.commitFileTarget(source);
            world.speed = 1;
            for (unsigned tick = 0; tick < 500 && game.fileCopier(copier)->phase != FileCopierPhase::Destination; ++tick)
                t.frame();
            world.speed = 0;
            require(game.fileCopier(copier)->phase == FileCopierPhase::Destination, "Directory upload did not become ready");
            const auto *remote = world.findHost(deliveryAddress);
            const auto space = remote->files->findPlacement(file);
            require(space.has_value(), "The assigned File Server has no room for the upload");
            auto destination = game.prepareRemoteFileTarget(FileSelection{{}, *space});
            game.commitFileTarget(destination);
            require(world.findHost(deliveryAddress)->files->atMemory(*space)->data == file,
                    "File Copier did not publish the delivered file");
            world.speed = 1;
            t.frames(3);
            world.speed = 0;
            require(world.gateway.files.erase(*id), "Cannot clear the test gateway upload source");
        };
        upload({agentDirectoryProgram, 2, 2, 0, 0, 1, 10});
        dispatchReport(claim);
        require(world.account.balance == balance && objectiveCount() == 1 &&
                    world.messages.back().body.key == "hacker-elite:plot.directory.reader-only",
                "A reader-only delivery paid or used the wrong retry");
        upload({"Uplink_Agent_Data 0.dat", 1, 3, 7, 0, 1, 0});
        upload({"Uplink_Agent_Data invalid.dat", 1, 3, 0, 0, 1, 0});
        for (const auto part : {0, 1, 2, 3, 5, 6, 7, 8, 9})
            upload({"Uplink_Agent_Data " + std::to_string(part) + ".dat", 1, 5, 0, 0, 1, 0});
        upload({"Uplink_Agent_Data 0.dat", 1, 6, 0, 0, 1, 0});
        const auto deliveredFiles = *world.findHost(deliveryAddress)->files;

        queueReport(game, claim);
        game.save(*f.shared->sessions, *f.shared->content);
        auto pending = prepareSession(*f.shared->sessions, *f.shared->content, world.profile, {}, {}, nullptr,
                                      f.shared->resources->reader());
        GameSession settling;
        settling.publish(pending, *f.shared->content);
        auto &saved = *settling.state();
        saved.worldNextUpdate = saved.date - 1;
        const auto unpaid = saved;
        auto fragmentsOnly = unpaid;
        std::ranges::find_if(fragmentsOnly.missions, directoryAssignment)->target.clear();
        auto &comparisonBank = *std::ranges::find(fragmentsOnly.hosts, deliveryAddress, &SessionHost::address)->files;
        const auto readerEntry = std::ranges::find_if(comparisonBank.entries(), [](const auto &entry) {
            return entry && entry->data.title == agentDirectoryProgram;
        });
        require(readerEntry != comparisonBank.entries().end() && comparisonBank.erase((*readerEntry)->id),
                "Cannot isolate the no-reader award");
        const auto &pendingDraft = unpaid.mail->pending.front().draft;
        const auto &content = *f.shared->content;
        auto staleSave = unpaid;
        staleSave.progress->completedObjectives.insert(10);
        auto &staleAssignment = *std::ranges::find_if(staleSave.missions, directoryAssignment);
        staleAssignment.target.clear();
        staleAssignment.links.clear();
        auto retained = decodeSessionRecord(encodeSessionRecord(staleSave, content), staleSave.profile, content);
        const auto unrelated = SessionDraft{contact, "Directory report", "Where should I send my report?", {}};
        require(!runPlotReply(content, retained, contact, unrelated).handled && retained.sameWorld(staleSave),
                "Unrelated mail withdrew an already-completed directory assignment");
        const auto withdrawal = SessionMail(content).prepare(retained);
        const auto &withdrawn = withdrawal.state;
        require(withdrawn.mail->pending.empty() && withdrawn.missions.size() + 1 == retained.missions.size() &&
                    std::ranges::none_of(withdrawn.missions, directoryAssignment) &&
                    withdrawn.messages.size() == retained.messages.size() + 1 && withdrawn.messages.back().sender == contact &&
                    withdrawn.messages.back().body.key == "hacker-elite:plot.directory.withdrawn-details" &&
                    withdrawn.account == retained.account && withdrawn.progress == retained.progress &&
                    withdrawn.mail->uplinkScore == retained.mail->uplinkScore &&
                    withdrawn.mail->neuromancerScore == retained.mail->neuromancerScore &&
                    withdrawn.worldSchedule == retained.worldSchedule && withdrawn.randomSeed == retained.randomSeed,
                "A retained directory assignment was not withdrawn without a second settlement");
        const auto checkReceipt = [&](const SessionState &result, std::int64_t coverage, std::int64_t credits,
                                      const char *kind, const char *reader) {
            require(result.messages.size() > unpaid.messages.size(), "Directory claim did not send a receipt");
            const auto &receipt = result.messages[unpaid.messages.size()];
            require(receipt.sender == contact && receipt.body.key == "hacker-elite:plot.directory.delivery-summary" &&
                        receipt.body.arguments == MessageArguments{{"coverage_kind", std::string(kind)}, {"coverage", coverage},
                            {"reader", std::string(reader)}, {"payment", credits}},
                    "First settlement notice lost its coverage, reader or payment details");
            return formatSessionText(*f.shared->content, "en", receipt.body);
        };
        fragmentsOnly = decodeSessionRecord(encodeSessionRecord(fragmentsOnly, content), fragmentsOnly.profile, content);
        require(runPlotReply(content, fragmentsOnly, contact, pendingDraft).handled &&
                    fragmentsOnly.account.balance == unpaid.account.balance + 33700,
                "A legacy assignment did not use its File Server link to award nine fragments");
        const auto fragmentsReceipt = checkReceipt(fragmentsOnly, 90, 33700, "partial", "missing");
        require(fragmentsReceipt.find("90 percent") != std::string::npos &&
                    fragmentsReceipt.find("33,700") != std::string::npos &&
                    fragmentsReceipt.find("did not include") != std::string::npos,
                "The rendered partial receipt lost the coverage, lower award or missing reader");

        auto smallDelivery = unpaid;
        auto &smallBank = *std::ranges::find(smallDelivery.hosts, deliveryAddress, &SessionHost::address)->files;
        smallBank.format();
        require(smallBank.insert({agentDirectoryProgram, 2, 2, 0, 0, 1, 10}).has_value() &&
                    smallBank.insert({"Uplink_Agent_Data 0.dat", 1, 2, 0, 0, 1, 0}).has_value(),
                "Cannot stage a 2 Gq Directory delivery with the reader");
        const auto smallSettlement = SessionMail(content).prepare(smallDelivery);
        require(smallSettlement.state.account.balance == unpaid.account.balance + 14000,
                "The Directory award at 2 Gq must use Linux x86 extended arithmetic");
        checkReceipt(smallSettlement.state, 0, 14000, "partial", "included");

        auto reorderedGrants = unpaid;
        auto &navigation = std::ranges::find_if(reorderedGrants.missions, directoryAssignment)->links;
        navigation.insert(navigation.begin(), Test::companyPublic);
        auto restoredGrants = decodeSessionRecord(encodeSessionRecord(reorderedGrants, content), reorderedGrants.profile, content);
        const auto delivery = SessionMail(content).prepare(restoredGrants);
        require(delivery.state.mail->pending.empty() && delivery.state.account.balance == unpaid.account.balance + 46200 &&
                    delivery.state.progress->completedObjectives.contains(10) &&
                    std::ranges::none_of(delivery.state.missions, directoryAssignment),
                "A second link displaced the saved Directory completion destination");
        checkReceipt(delivery.state, 90, 46200, "partial", "included");

        auto fullDelivery = unpaid;
        auto &fullBank = *std::ranges::find(fullDelivery.hosts, deliveryAddress, &SessionHost::address)->files;
        require(fullBank.insert({"Uplink_Agent_Data 4.dat", 1, 5, 0, 0, 1, 0}).has_value(),
                "Cannot stage a synthetic tenth fragment");
        require(runPlotReply(*f.shared->content, fullDelivery, contact, pendingDraft).handled &&
                    fullDelivery.account.balance == unpaid.account.balance + 50000,
                "Ten fragments with the reader did not earn the full award");
        const auto fullReceipt = checkReceipt(fullDelivery, 100, 50000, "complete", "included");
        require(fullReceipt.find("nearly all") != std::string::npos && fullReceipt.find("50,000 credit award") != std::string::npos,
                "The rendered full receipt lost the full-coverage or full-award wording");

        auto surplusDelivery = unpaid;
        auto &surplusBank = *std::ranges::find(surplusDelivery.hosts, deliveryAddress, &SessionHost::address)->files;
        require(surplusBank.insert({"Uplink_Agent_Data 4.dat", 1, 10, 0, 0, 1, 0}).has_value(),
                "Cannot stage a 55 Gq Directory delivery");
        const auto paidSurplus = SessionMail(content).prepare(surplusDelivery);
        const auto &surplus = paidSurplus.state;
        require(surplus.mail->pending.empty() && surplus.account.balance == unpaid.account.balance + 53700 &&
                    surplus.mail->uplinkScore == unpaid.mail->uplinkScore &&
                    surplus.mail->neuromancerScore == unpaid.mail->neuromancerScore - 200 &&
                    surplus.progress->completedObjectives.contains(10) &&
                    std::ranges::none_of(surplus.missions, directoryAssignment) &&
                    surplus.findHost(deliveryAddress)->files == surplusBank &&
                    std::ranges::count_if(surplus.worldSchedule->events, [&](const WorldEvent &event) {
                        return event.plotScene() == PlotScene{13, 1} && event.date == unpaid.date + 7 * 86400;
                    }) == 1,
                "A Directory award above 50,000 lost the settlement effects or follow-up");
        const auto surplusReceipt = checkReceipt(surplus, 110, 53700, "partial", "included");
        require(surplusReceipt.find("110 percent") != std::string::npos && surplusReceipt.find("53,700") != std::string::npos,
                "The rendered surplus receipt capped the reported coverage or award");

        auto mixed = unpaid;
        mixed.mail->pending.clear();
        const auto directoryMission = *std::ranges::find_if(mixed.missions, directoryAssignment);
        constexpr auto missionOwner = "hacker-elite:missions.generate";
        const auto ordinaryClaim = SessionText{missionOwner, "hacker-elite:missions.deletion.description.key-files", {}};
        const auto addDeletion = [&](std::int32_t credits) {
            SessionMission row;
            row.id = mixed.missionBoard->nextMissionId++;
            row.type = 2;
            row.payment = credits;
            row.contact = contact;
            row.target = deliveryAddress;
            row.data = row.displayFile = "Deleted survey notes";
            row.employer = directoryMission.employer;
            row.description = ordinaryClaim;
            row.details = {missionOwner, "hacker-elite:missions.deletion.details",
                {{"employer", "Survey Office"}, {"location", "Fixture"}, {"address", deliveryAddress},
                 {"target_file", row.displayFile}, {"storage", std::int64_t(1)}, {"contact", contact}}};
            return row;
        };
        const auto beforeDirectory = addDeletion(101), firstSkipped = addDeletion(202);
        const auto secondSkipped = addDeletion(303), afterDirectory = addDeletion(404);
        mixed.missions = {beforeDirectory, firstSkipped, directoryMission, secondSkipped, afterDirectory};
        const auto report = claim + "\n" + formatSessionText(content, "en", ordinaryClaim);
        SessionMail mail(content);
        const auto queued = mail.prepareSend(mixed, {contact, "Combined delivery", report, {}}, "en");
        require(queued.outcome == MailAdmission::Queued, "Cannot submit the combined mission report");
        const auto evaluated = mail.prepare(queued.state);
        const auto &settled = evaluated.state;
        std::vector<std::string> outcomes;
        for (auto i = mixed.messages.size(); i < settled.messages.size(); ++i)
            if (settled.messages[i].sender == contact) outcomes.push_back(settled.messages[i].body.key);
        require(settled.mail->pending.empty() && settled.missions == std::vector{firstSkipped, secondSkipped} &&
                    settled.account.balance == mixed.account.balance + 101 + 46200 + 404 &&
                    settled.mail->neuromancerScore == mixed.mail->neuromancerScore + 5 - 200 + 5 &&
                    outcomes == std::vector<std::string>{"hacker-elite:mail.completed.full",
                        "hacker-elite:plot.directory.delivery-summary", "hacker-elite:mail.completed.full"},
                "Mixed mail did not settle in assignment order or preserve the two shifted skips");

        mixed.missions = {beforeDirectory, directoryMission, afterDirectory};
        const auto skipsDirectory = mail.prepareSend(mixed, {contact, "Combined delivery", report, {}}, "en");
        require(skipsDirectory.outcome == MailAdmission::Queued, "Cannot submit the first mixed report");
        const auto nextReport = mail.prepareSend(skipsDirectory.state, {contact, "Second delivery report", report, {}}, "en");
        require(nextReport.outcome == MailAdmission::Queued, "Cannot queue a second report to the same employer");
        const auto skipped = mail.prepare(nextReport.state);
        require(skipped.state.mail->pending.size() == 1 &&
                    skipped.state.mail->pending.front().draft.subject == "Second delivery report" &&
                    skipped.state.missions == std::vector{directoryMission} &&
                    skipped.state.account.balance == mixed.account.balance + 101 + 404 &&
                    skipped.state.worldSchedule == mixed.worldSchedule &&
                    !skipped.state.progress->completedObjectives.contains(10),
                "The first visit did not leave the adjacent Directory claim and second report pending");

        const auto reopenedClaim = decodeSessionRecord(encodeSessionRecord(skipped.state, content), skipped.state.profile, content);
        const auto deferredSettlement = mail.prepare(reopenedClaim);
        require(deferredSettlement.state.mail->pending.empty() && deferredSettlement.state.missions.empty() &&
                    deferredSettlement.state.account.balance == skipped.state.account.balance + 46200 &&
                    deferredSettlement.state.mail->neuromancerScore == skipped.state.mail->neuromancerScore - 200 &&
                    deferredSettlement.state.progress->completedObjectives.contains(10) &&
                    std::ranges::count_if(deferredSettlement.state.worldSchedule->events, [&](const WorldEvent &event) {
                        return event.plotScene() == PlotScene{13, 1} && event.date == reopenedClaim.date + 7 * 86400;
                    }) == 1,
                "The second report did not settle the deferred Directory assignment after reopening");

        auto payment = settling.prepareWorldUpdate();
        require(saved.sameWorld(unpaid), "Directory payment published during preparation");
        settling.commitSecurity(payment);
        require(saved.account.balance == unpaid.account.balance + 46200 &&
                    saved.account.logs.size() == unpaid.account.logs.size() + 1 &&
                    saved.mail->uplinkScore == unpaid.mail->uplinkScore &&
                    saved.mail->neuromancerScore == unpaid.mail->neuromancerScore - 200 &&
                    saved.progress->legacySpecialMask() == (unpaid.progress->legacySpecialMask() | (1 << 10)) &&
                    std::ranges::none_of(saved.missions, directoryAssignment) && saved.mail->pending.empty() &&
                    *saved.findHost(deliveryAddress)->files == deliveredFiles,
                "Directory claim lost its selective award, ratings, recording, or delivered files");
        const auto paidReceipt = checkReceipt(saved, 90, 46200, "partial", "included");
        require(paidReceipt.find("12,500 credit bonus") != std::string::npos && paidReceipt.find("46,200") != std::string::npos,
                "The rendered receipt lost the reader bonus or resulting award");
        const PlotSceneEvent followUp{saved.date + 7 * 86400, unpaid.worldSchedule->nextSequence, 13, 1};
        const auto matchesFollowUp = [&](const WorldEvent &event) {
            return event.plotScene() == PlotScene{followUp.act, followUp.scene} &&
                event.date == followUp.date && event.sequence == followUp.sequence;
        };
        require(std::ranges::count_if(saved.worldSchedule->events, matchesFollowUp) == 1,
                "Successful delivery failed to queue its seven-day follow-up");
        settling.save(*f.shared->sessions, *f.shared->content);
        auto completed = prepareSession(*f.shared->sessions, *f.shared->content, saved.profile, {}, {}, nullptr,
                                        f.shared->resources->reader());
        require(completed.state()->sameWorld(saved), "Settled directory claim or follow-up changed on reopen");
        settling.publish(completed, *f.shared->content);
        auto &reopenedWorld = *settling.state();
        const auto directoryAgain = settling.runInstalledSoftware(agentDirectoryProgram, 1, *f.shared->content, "en");
        require(directoryAgain.has_value(), "The reader could not launch after settlement");
        settling.openAgentDirectory(*directoryAgain, *f.shared->content);
        require(reopenedWorld.worldSchedule->nextSequence == followUp.sequence + 1,
                "Opening the reader again queued a completed assignment");
        queueReport(settling, claim);
        reopenedWorld.worldNextUpdate = reopenedWorld.date - 1;
        const auto paidBalance = reopenedWorld.account.balance;
        auto repeatReport = settling.prepareWorldUpdate();
        settling.commitSecurity(repeatReport);
        require(reopenedWorld.account.balance == paidBalance &&
                    reopenedWorld.worldSchedule->nextSequence == followUp.sequence + 1,
                "A repeat directory report paid again or queued another follow-up");

        for (auto &event : reopenedWorld.worldSchedule->events) {
            if (!event.plotScene()) event.date = followUp.date + 86400;
            if (isLoanInterestEvent(event)) reopenedWorld.loanInterestNext = event.date;
        }
        std::ranges::sort(reopenedWorld.worldSchedule->events, {}, [](const WorldEvent &event) {
            return std::pair{event.date, event.sequence};
        });
        const auto losses = [&] { return std::ranges::count(reopenedWorld.npcWorld->people, 2, &SessionNpcPerson::status); };
        const auto oldLosses = losses();
        const auto oldNewsCount = reopenedWorld.news->size();
        reopenedWorld.date = followUp.date;
        reopenedWorld.worldNextUpdate = followUp.date - 1;
        auto atDeadline = settling.prepareWorldUpdate();
        settling.commitSecurity(atDeadline);
        require(losses() == oldLosses && reopenedWorld.news->size() == oldNewsCount,
                "Directory follow-up ran on the equal-date tick");
        reopenedWorld.date = followUp.date + 1;
        reopenedWorld.worldNextUpdate = followUp.date;
        const auto beforeFollowUp = reopenedWorld;
        auto followUpUpdate = settling.prepareWorldUpdate();
        require(reopenedWorld.sameWorld(beforeFollowUp), "Directory follow-up published before acceptance");
        settling.commitSecurity(followUpUpdate);
        require(losses() == oldLosses + 5 && reopenedWorld.news->size() == oldNewsCount + 1,
                "Directory follow-up did not publish five status changes and one news item");
        const auto &administrator = reopenedWorld.companyWorld->companies.front().administrator;
        const auto owner = administrator ? reopenedWorld.findActor(*administrator) : std::nullopt;
        require(owner && reopenedWorld.actorFacts(*owner)->status == 0 &&
                    administrator != beforeFollowUp.companyWorld->companies.front().administrator,
                "Directory follow-up did not replace the affected administrator");
        const auto &news = reopenedWorld.news->front();
        require(news.date == reopenedWorld.date && news.type == 0 &&
                    std::get<SessionText>(news.headline).key == "hacker-elite:plot.directory.losses-headline" &&
                    reopenedWorld.account.balance == paidBalance && reopenedWorld.plotPhase == phase &&
                    std::ranges::none_of(reopenedWorld.worldSchedule->events, matchesFollowUp) &&
                    reopenedWorld.worldSchedule->pendingPlots == before.pendingPlots,
                "Directory follow-up lost its five status changes, news, or saved queue state");
        settling.save(*f.shared->sessions, *f.shared->content);
        const auto afterFollowUp = prepareSession(*f.shared->sessions, *f.shared->content, reopenedWorld.profile, {}, {},
                                                nullptr, f.shared->resources->reader());
        require(afterFollowUp.state()->sameWorld(reopenedWorld), "Directory follow-up changed after reopening");
        const auto &restoredNews = afterFollowUp.state()->news->front();
        require(restoredNews.details && std::holds_alternative<SessionText>(*restoredNews.details),
                "The saved Directory story is missing its catalog body");
        const auto headline = formatSessionText(content, "en", std::get<SessionText>(restoredNews.headline));
        const auto story = formatSessionText(content, "en", std::get<SessionText>(*restoredNews.details));
        require(headline.starts_with("Federal investigators") && story.find("eight") != std::string::npos &&
                    story.find("two days") != std::string::npos && story.find("suicide") != std::string::npos,
                "The Directory story should report the federal investigation and eight deaths over two days");
    }
}

void retainedLanRadioJourney(Fixture &f, SDL_Renderer &renderer) {
    Tour t(f, renderer);
    auto &game = f.session;
    const auto network = [&]() -> const LanTopology & { return *game.state()->findComputer(f.address)->lanTopology; };
    constexpr unsigned router = 0, hub = 2, transmitter = 3, receiver = 5, pageLess = 10;
    t.dial("hud_lanview");
    const auto node = [&](unsigned id) { t.click("lansystem " + std::to_string(id)); };
    t.click("hud_lanview");
    node(hub);
    node(transmitter);
    t.click("lan_connect");
    t.click("lan_radio_up_coarse");
    t.click("lan_radio_up_fine");
    t.click("lan_radio_test");
    const auto status = t.button("lan_radio_status");
    const auto readout = t.button("lan_radio_frequency");
    require(status->caption == "Waiting for a reply...", "The retained-radio fixture did not start its signal");
    const auto foreground = f.shared->assets->theme.color("DefaultText").rgb();
    const auto frequencyInk = [&] {
        return t.pixelCount(readout->bounds, [&](SDL_Color color) {
            return color.r == foreground.r && color.g == foreground.g && color.b == foreground.b;
        });
    };
    const auto ink = frequencyInk();
    require(ink > 0, "The fixture transmitter did not draw its frequency");

    const auto connection = game.lanConnectionEpoch();
    const auto seed = game.state()->randomSeed;
    const auto links = network().links;
    t.click("hud_lanview");
    node(pageLess);
    t.click("lan_connect");
    require(game.currentLanNode()->id == pageLess && game.lanConnectionEpoch() == connection &&
                !game.remoteIdentity() && t.button("lan_title")->bounds.w &&
                std::ranges::equal(game.lanPath(), std::array{router, hub, transmitter, pageLess}),
            "Page-less entry replaced the route, kept authority or closed LAN View");
    t.click("lan_title");
    require(readout->bounds.w, "The retained tuner did not show its controls");
    require(status->caption == "Waiting for a reply...", "Page-less entry cleared the pending radio status");
    require(frequencyInk() == ink, "The retained tuner did not draw its frequency");
    if (f.name == "lan-radio-page-less-miss") {
        require(game.lanRadioFrequency() == 1611, "Page-less entry changed the pending signal's frequency");
        t.click("hud_lanview");
        lanScenario(t, "lan_radio.lua", "finish");
        require(!t.desktop.takeError() && status->caption == "No receiver answered" &&
                    t.button("lan_title")->bounds.w && game.currentLanNode()->id == pageLess &&
                    game.lanConnectionEpoch() == connection && !game.remoteIdentity() &&
                    std::ranges::equal(game.lanPath(), std::array{router, hub, transmitter, pageLess}) &&
                    network().find(receiver)->visibility == 0 && network().links == links &&
                    game.state()->randomSeed == seed,
                "A retained signal with no reply changed the staged LAN or closed its view");
        t.click("lan_title");
        require(readout->bounds.w, "A retained signal with no reply replaced the transmitter page");
        return;
    }
    t.click("lan_radio_up_fine");
    require(game.lanRadioFrequency() == 1612, "The retained transmitter could not retune its pending signal");
    t.click("hud_lanview");
    if (f.name == "lan-radio-page-less-layout") {
        const auto access = game.remoteAccessEpoch();
        lanScenario(t, "lan_radio.lua", "receiver_layout_rollback");
        require(game.currentLanNode()->id == pageLess && game.lanConnectionEpoch() == connection &&
                    game.remoteAccessEpoch() == access && !game.remoteIdentity() &&
                    std::ranges::equal(game.lanPath(), std::array{router, hub, transmitter, pageLess}) &&
                    network().find(receiver)->visibility == 0 && network().links == links &&
                    game.state()->randomSeed == seed,
                "Rejected receiver layout published discovery or changed the retained LAN session");
        return;
    }
    lanScenario(t, "lan_radio.lua", "finish");
    require(game.currentLanNode()->id == receiver && game.lanConnectionEpoch() == connection &&
                std::ranges::equal(game.lanPath(), std::array{router, hub, transmitter, pageLess, receiver}) &&
                network().find(receiver)->visibility == 2 && network().links == links &&
                game.state()->randomSeed == seed && !t.button("lan_title")->bounds.w && !readout->bounds.w,
            "The retained signal did not append the receiver to the current path and replace the page");
    if (f.name == "lan-radio-page-less")
        lanScenario(t, "lan_radio.lua", "receiver_region");
}

void lanRadioPursuitJourney(Fixture &f, SDL_Renderer &renderer) {
    auto &game = f.session;
    auto &state = *game.state();
    const auto quietDeadline = state.date + 86400;
    for (auto &event : state.worldSchedule->events)
        event.date = quietDeadline;
    std::ranges::sort(state.worldSchedule->events, {}, &WorldEvent::sequence);
    state.loanInterestNext = quietDeadline;
    Tour t(f, renderer);
    constexpr unsigned router = 0, hub = 2, transmitter = 3, receiver = 5, main = 6;
    const auto node = [&](unsigned id) { t.click("lansystem " + std::to_string(id)); };
    const auto tick = [&](unsigned elapsed = 1) {
        state.date = state.worldNextUpdate + 1;
        t.frame(true, elapsed);
    };

    t.dial("hud_lanview");
    t.click("hud_lanview");
    node(hub);
    node(main);
    t.click("lan_connect");
    require(game.currentLanNode()->id == main, "Could not enter the pursuit trigger");
    state.speed = 1;
    tick();
    const auto &pursuit = game.lanPursuit();
    require(pursuit.phase == LanPursuitPhase::Alert, "Sensitive node did not arm pursuit");

    t.click("hud_lanview");
    t.click("lan_back");
    node(transmitter);
    t.click("lan_connect");
    require(game.currentLanNode()->id == transmitter, "Could not reach the transmitter during pursuit");
    for (const auto step : {router, hub, transmitter}) {
        tick(pursuit.delay);
        require(pursuit.phase == LanPursuitPhase::Following && pursuit.administrator == step,
                "Administrator did not follow the staged path to the transmitter");
    }

    state.speed = 0;
    t.click("lan_radio_up_coarse");
    t.click("lan_radio_up_fine");
    t.click("lan_radio_up_fine");
    t.click("lan_radio_test");
    lanScenario(t, "lan_radio.lua", "before_deadline");
    if (f.name == "lan-radio-pursuit-equality") {
        state.speed = 1;
        tick();
        require(state.connected && game.currentLanNode()->id == transmitter &&
                    std::ranges::equal(game.lanPath(), std::array{router, hub, transmitter}) &&
                    pursuit.phase == LanPursuitPhase::Caught && pursuit.administrator == transmitter,
                "A live pursuit tick did not mark the meeting at radio timer equality");
        return;
    }
    t.frame(true, 1);
    require(game.currentLanNode()->id == transmitter && pursuit.phase == LanPursuitPhase::Following,
            "Radio replied at equality or pursuit ran with the world paused");

    state.speed = 1;
    tick();
    require(game.currentLanNode()->id == receiver && std::ranges::equal(game.lanPath(), std::array{router, hub, transmitter, receiver}) &&
                pursuit.phase == LanPursuitPhase::Following && pursuit.administrator == transmitter,
            "World pursuit met the Player before the already-due radio reply");
    tick();
    require(state.connected && game.currentLanNode()->id == receiver && pursuit.phase == LanPursuitPhase::Following,
            "A stale pursuit meeting disconnected the radio receiver");
}

void lanRadioWakeJourney(Fixture &f, SDL_Renderer &renderer) {
    using namespace Test::Scenario;
    auto &state = *f.session.state();
    std::erase(state.links, f.address);
    state.links.insert(state.links.begin(), f.address);
    f.session.save(*f.shared->sessions, *f.shared->content);

    const auto config = f.home.parent_path() / (f.name + "-preferences");
    fs::create_directory(config);
    auto &preferences = f.shared->preferences.emplace(config);
    preferences.setFirstTime(false);
    require(!preferences.setAudio({.muted = true, .musicEnabled = false}).cleanup, "Could not mute the radio fixture");

    auto &window = *SDL_GetRenderWindow(&renderer);
    Frontend frontend(window, renderer, *f.shared, 0);
    require(frontend.login(), "Radio wake fixture did not open Login");
    f.now = 1200;
    frontend.update(f.now);
    require(frontend.login()->input.replace("userid_name", "Agent"), "Could not select the saved radio profile");
    SDL_Event key{};
    key.type = SDL_EVENT_KEY_DOWN;
    key.key.windowID = SDL_GetWindowID(&window);
    key.key.key = SDLK_RETURN;
    frontend.event(key, ++f.now);
    auto *desktop = frontend.desktop();
    require(desktop, "Radio wake fixture did not restore Desktop");

    const auto root = f.home.parent_path();
    DesktopInput input{&renderer, &window, desktop, f.now, {}};
    auto hosts = input.bindings(f.shared->assets->theme, root, "");
    hosts.insert(hosts.end(), {
        {"paused", {}, Boolean, [&](Args) { return frontend.session()->speed == 0; }},
        {"milliseconds", {}, Integer, [&](Args) { return std::int64_t(f.now); }},
        {"remote_delay", {}, Integer, [&](Args) { return std::int64_t(desktop->nextWakeDelay(f.now).value_or(-1)); }},
        {"stop_effects", {}, Nil, [&](Args) -> ScriptValue {
            frontend.audioOutput().stopEffects();
            return {};
        }},
        {"wait_timeout", {}, Integer, [&](Args) { return std::int64_t(frontend.waitTimeout(f.now).value_or(-1)); }},
        {"timeout_redraw", {}, Boolean, [&](Args) { return frontend.redrawOnTimeout(); }},
        {"redraw_requested", {}, Boolean, [&](Args) { return frontend.takeRedrawRequest(); }},
        {"frontend_tick", {Integer}, Nil, [&](Args a) -> ScriptValue {
            f.now += number(a[0]);
            frontend.update(f.now);
            return {};
        }},
    });
    const auto bytes = Detail::readFile(root / "lan_radio.lua", maxScriptSourceBytes);
    ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "lan_radio.lua", std::move(hosts));
    std::get<std::monostate>(suite.invoke("frontend_wake"));
    require(!frontend.failed(), "Radio wake journey reported a frontend failure");
}

void lanRadioJourney(Fixture &f, SDL_Renderer &renderer) {
    Tour t(f, renderer);
    auto &game = f.session;
    const auto network = [&]() -> const LanTopology & { return *game.state()->findComputer(f.address)->lanTopology; };
    const auto wired = network().links;
    constexpr unsigned router = 0, terminal = 1, hub = 2, transmitter = 3, decoy = 4, receiver = 5, main = 6, relay = 8, tied = 9;
    require(network().find(terminal)->terminalRadios == std::vector<std::uint32_t>{receiver, decoy, 7} &&
            network().find(receiver)->visibility == 0 && network().find(tied)->visibility == 0 &&
            network().find(receiver)->receiverFrequency == network().find(tied)->receiverFrequency,
            "Radio Lab must start with a password-gated note and two hidden receivers at the same frequency");
    t.dial("hud_lanview");
    const auto node = [&](unsigned id) { t.click("lansystem " + std::to_string(id)); };
    t.click("hud_lanview");
    node(hub);
    node(terminal);
    t.click("lan_connect");
    lanScenario(t, "lan_radio.lua", "welcome");
    game.state()->speed = 1;
    lanScenario(t, "lan_radio.lua", "enter_terminal");
    t.button("passwordscreen_password")->caption = "wrong-scope-code";
    t.frames(4);
    require(game.lanPasswordNode() && !game.remoteIdentity(), "Invalid terminal password granted access");
    t.button("passwordscreen_password")->caption = network().find(terminal)->passwordChallenge->password;
    t.frames(4);
    require(game.remoteIdentity() && !game.lanPasswordNode(), "Correct terminal password did not grant access");
    game.state()->speed = 0;
    lanScenario(t, "lan_radio.lua", "notes");
    const auto caption = t.button("messagescreen_message")->caption;
    constexpr std::string_view marker = "Relay frequency ";
    const auto note = caption.find(marker) + marker.size();
    const auto frequency = "Frequency " + caption.substr(note, caption.find('\n', note) - note);
    if (const auto *path = std::getenv("HE_LAN_RADIO_NOTES_CAPTURE"); path && f.name == "lan-radio-default") {
        t.desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer, nullptr),
            SDL_DestroySurface);
        require(pixels && SDL_SaveBMP(pixels.get(), path), "Terminal frequency list capture failed");
    }
    t.click("hud_lanview");
    t.click("lan_back");
    node(transmitter);
    t.click("lan_connect");
    lanScenario(t, "lan_radio.lua", "limits");
    const auto seed = game.state()->randomSeed;
    lanScenario(t, "lan_radio.lua", "late_frame");
    if (f.name == "lan-radio-invalid") {
        const auto error = t.desktop.takeError();
        require(error && error->find("LAN radio selection failed") != std::string::npos &&
                game.currentLanNode()->id == transmitter && network().find(receiver)->visibility == 0 &&
                network().links == wired && game.state()->randomSeed == seed,
                "Invalid receiver selection published a radio result");
        return;
    }
    require(!t.desktop.takeError() && t.button("lan_radio_status")->caption == "No receiver answered" &&
            network().find(receiver)->visibility == 0 && game.currentLanNode()->id == transmitter,
            "An unmatched frequency granted radio access");
    if (f.name == "lan-radio-default") {
        lanScenario(t, "lan_radio.lua", "miss");
        require(network().find(receiver)->visibility == 0 && network().links == wired && game.state()->randomSeed == seed,
                "A missed signal changed the LAN or RNG");
    }
    const auto readout = t.button("lan_radio_frequency");
    const auto status = t.button("lan_radio_status");
    t.click("lan_radio_up_coarse");
    t.click("lan_radio_up_fine");
    t.click("lan_radio_up_fine");
    require(readout->caption == frequency, "Tuning did not match the frequency read from the terminal");
    if (const auto *path = std::getenv("HE_LAN_RADIO_CAPTURE"); path && f.name == "lan-radio-default") {
        t.desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer, nullptr),
            SDL_DestroySurface);
        require(pixels && SDL_SaveBMP(pixels.get(), path), "Radio screen capture failed");
    }
    t.click("lan_radio_test");
    t.click("hud_lanview");
    node(relay);
    t.click("lan_connect");
    t.frame(true, 3100);
    require(game.currentLanNode()->id == relay && network().find(receiver)->visibility == 0 &&
                status->caption == "Ready to transmit",
            "Changing transmitters carried the previous signal into the new node");
    t.click("hud_lanview");
    node(transmitter);
    t.click("lan_connect");
    require(readout->caption == frequency && status->caption == "Ready to transmit",
            "Transmitter did not preserve tuning or reset its status on return");
    t.click("lan_radio_down_fine");
    require(readout->caption != frequency, "Test must begin at an unmatched frequency");
    SDL_Event enter{};
    enter.type = SDL_EVENT_KEY_DOWN;
    enter.key.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    enter.key.key = SDLK_RETURN;
    game.state()->speed = 1;
    t.desktop.event(enter, ++f.now);
    game.state()->speed = 0;
    require(status->caption == "Waiting for a reply...", "Return did not start the radio test");
    lanScenario(t, "lan_radio.lua", "retune");
    require(network().links == wired && game.state()->randomSeed == seed && network().find(decoy)->visibility == 0,
            "Radio changed RNG, a wired link or the unrelated receiver");
    if (f.name == "lan-radio-refused") {
        require(status->caption == "No receiver answered" && game.currentLanNode()->id == transmitter &&
                network().find(receiver)->visibility == 0, "Replacement refusal fell back to the default receiver");
        return;
    }
    const std::array wirelessPath{router, hub, transmitter, receiver};
    require(std::ranges::equal(game.lanPath(), wirelessPath) && game.currentLanNode()->id == receiver &&
            network().find(receiver)->visibility == 2 && network().find(tied)->visibility == 0,
            "Radio did not reveal and enter only the first matching receiver");
    const auto receiverBody = t.button("messagescreen_message");
    require(!t.button("lan_title")->bounds.w && receiverBody->bounds.w &&
            t.button("messagescreen_subtitle")->caption == "Radio receiver",
            "Radio hop did not open the receiver status page with LAN View closed");
    require(receiverBody->caption.empty(), "Receiver status appeared before its reveal began");
    t.frame(true, 1000);
    require(!receiverBody->caption.empty() && !receiverBody->caption.ends_with(receiverNote),
            "Receiver status did not reveal gradually");
    t.frame(true, 1000);
    require(receiverBody->caption.ends_with(receiverNote), "Receiver status omitted its authored note");
    t.click("hud_lanview");
    require(t.button("lansystem 5")->bounds.w, "Reopened LAN View did not show the discovered receiver");
    require(std::ranges::none_of(network().links, [&](const auto &link) {
        return (link.from == receiver || link.to == receiver) && link.visibility != 0;
    }), "Probe fixture requires hidden wires at the current receiver");
    game.state()->speed = 1;
    const auto startTool = [&](std::string_view title, std::string_view control, unsigned target) {
        const auto task = t.launch(title, 6);
        const auto buttonPrefix = std::string(control);
        const auto suffix = " " + std::to_string(task.instance);
        t.click(buttonPrefix + "_border" + suffix);
        node(target);
        const auto *progress = game.lanDiscovery(task);
        require(progress && progress->phase == LanDiscoveryPhase::Targeted, "LAN View did not target the selected tool");
        return task;
    };
    const auto waitFor = [&](TaskHandle task, LanDiscoveryPhase phase, int work) {
        for (unsigned i = 0; i < 25; ++i) {
            const auto *progress = game.lanDiscovery(task);
            if (progress && progress->phase == phase && progress->completed == work) return;
            t.frame();
        }
        require(false, "LAN tool did not reach the expected radio fixture work");
    };
    const auto closeTool = [&](TaskHandle task, std::string_view control) {
        t.click(std::string(control) + "_close " + std::to_string(task.instance));
        t.frame();
    };
    const auto blockedProbe = startTool("LAN_Probe", "lanprobe", receiver);
    waitFor(blockedProbe, LanDiscoveryPhase::Finished, 100);
    require(network().links == wired && network().find(decoy)->visibility == 0 &&
                game.currentLanNode()->id == receiver && std::ranges::equal(game.lanPath(), wirelessPath),
            "Probing from the current radio receiver bypassed its subnet restriction");
    closeTool(blockedProbe, "lanprobe");

    const auto spoof = startTool("LAN_Spoof", "lanspoof", terminal);
    waitFor(spoof, LanDiscoveryPhase::Finished, 70);
    closeTool(spoof, "lanspoof");
    const auto allowedProbe = startTool("LAN_Probe", "lanprobe", receiver);
    waitFor(allowedProbe, LanDiscoveryPhase::ScanningLinks, 40);
    require(network().links.back().visibility == 0 && network().find(decoy)->visibility == 0,
            "Probe revealed the hidden radio branch before its threshold");
    waitFor(allowedProbe, LanDiscoveryPhase::ScanningLinks, 50);
    require(network().links.back().visibility == 3 && network().find(decoy)->visibility == 1 &&
                game.currentLanNode()->id == receiver && std::ranges::equal(game.lanPath(), wirelessPath),
            "A valid spoof did not let Probe reveal the branch from the current receiver");
    closeTool(allowedProbe, "lanprobe");
    game.state()->speed = 0;

    node(relay);
    t.click("lan_connect");
    const std::array relayPath{router, hub, transmitter, receiver, relay};
    const std::array repeatedPath{router, hub, transmitter, receiver, relay, receiver};
    require(game.currentLanNode()->id == relay && std::ranges::equal(game.lanPath(), relayPath) &&
            !game.stageLanPath(repeatedPath), "Ordinary path staging appended a repeated receiver");
    t.click("lan_radio_test");
    const auto relayStartedAt = f.now;
    t.frame(true, 97);
    t.click("lan_radio_test");
    t.click("hud_lanview");
    require(t.button("lan_title")->bounds.w, "LAN View did not open during the pending transmission");
    for (const auto elapsed : {301, 402, 503, 604, 701, 705, 802, 1003, 1206, 1254, 1457, 1504})
        t.frame(true, relayStartedAt + elapsed - f.now);
    require(game.currentLanNode()->id == relay, "Repeated activation finished before its due step");
    t.frame(true, 1);
    require(game.currentLanNode()->id == receiver && std::ranges::equal(game.lanPath(), repeatedPath),
            "A second transmission lost the intervening hops");
    require(!t.button("lan_title")->bounds.w, "A successful transmission left LAN View open");
    t.click("hud_lanview");
    node(main);
    t.click("lan_connect");
    require(game.currentLanNode()->id == main && !game.remoteIdentity(), "Radio path could not extend to the main server");
    t.click("hud_lanview");
    {
        const auto from = t.button("lansystem 6")->bounds;
        const auto to = t.button("lansystem 5")->bounds;
        t.desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
            SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
        SDL_Color color{};
        require(pixels && SDL_ReadSurfacePixel(pixels.get(), (from.x + from.w + to.x) / 2, from.y + from.h / 2,
                    &color.r, &color.g, &color.b, &color.a) &&
                    color.r == 123 && color.g == 148 && color.b == 159,
                "LAN View highlighted a wire adjacent only to the second receiver visit");
    }
    t.click("lan_back");
    require(std::ranges::equal(game.lanPath(), repeatedPath), "Back could not retain the repeated radio hop");
    lanScenario(t, "lan_radio.lua", "connect_last_receiver");
    require(receiverBody->caption.empty(), "Reentry did not restart the receiver caption reveal");
    t.click("hud_lanview");
    t.click("lan_cancel");
    require(game.currentLanNode()->id == router && !game.stageLanPath(wirelessPath),
            "Reset retained an unearned route to the now-visible receiver");
    node(hub);
    node(receiver);
    t.click("lan_connect");
    require(game.currentLanNode()->id == router && game.lanPath().back() == hub &&
                network().find(receiver)->visibility == 2 &&
                network().find(receiver)->validSubnets == std::vector<std::uint32_t>{terminal},
            "The radio hop improperly granted wired access to the restricted receiver");

    const auto discoveredWires = network().links;
    node(transmitter);
    t.click("lan_connect");
    require(game.currentLanNode()->id == transmitter, "Cannot enter the transmitter for the retraction check");
    t.click("lan_radio_test");
    t.click("hud_lanview");
    t.click("lan_back");
    node(terminal);
    const std::array restaged{router, hub, terminal};
    require(std::ranges::equal(game.lanPath(), restaged) && game.currentLanNode()->id == transmitter,
            "Restaging the path moved the active transmitter");
    lanScenario(t, "lan_radio.lua", "finish");
    const std::array redirected{router, hub, terminal, receiver};
    require(std::ranges::equal(game.lanPath(), redirected) && game.currentLanNode()->id == receiver &&
                !t.button("lan_title")->bounds.w && network().links == discoveredWires,
            "The radio reply did not append to the newly staged path");
    t.click("hud_lanview");
    node(main);
    t.click("lan_connect");
    require(game.currentLanNode()->id == main &&
                std::ranges::equal(game.lanPath(), std::array{router, hub, terminal, receiver, main}),
            "The restaged radio hop did not retain the receiver's wired exit");

    game.save(*f.shared->sessions, *f.shared->content);
    OnboardingProfile profile;
    require(f.shared->onboarding->load("Agent", profile).succeeded(), "Radio fixture profile is missing");
    const auto saved = f.shared->sessions->load(profile, *f.shared->content);
    require(saved && saved->state.findComputer(f.address)->lanTopology == network(),
            "Saved LAN lost radio facts or receiver discovery");
}
void disableGeneratedLanLock(Tour &t, unsigned lock) {
    auto &game = t.f.session;
    require(game.atLanAuthentication() && !game.canOperateLanLocks(), "Generated authentication was bypassed");
    const auto password = game.currentLanNode()->authentication->password.password;
    t.click("lan_authentication_ok");
    t.click("highsecurity_systemtitle 0");
    t.button("passwordscreen_password")->caption = password;
    t.frames(3);
    t.click("highsecurity_systemtitle 1");
    const auto decypher = t.launch("Decypher", 4);
    t.click("cypherscreen_cypher");
    for (unsigned i = 0; i < 1000 && t.desktop.currentCypher() && t.desktop.currentCypher()->unlocked(); ++i)
        t.frame();
    require(t.desktop.currentCypher() && !t.desktop.currentCypher()->unlocked(),
            "Generated authentication cypher did not unlock");
    t.click("decypher_close " + std::to_string(decypher.instance));
    t.frame();
    t.click("cypherscreen_proceed");
    t.click("highsecurity_proceed");
    require(game.canOperateLanLocks(), "Generated authentication did not grant lock control");
    t.click("lan_disable_locks");
    const auto *computer = game.state()->findComputer(t.f.address);
    require(!computer->lanTopology->find(lock)->lock->enabled, "Generated control did not disable its assigned lock");
    t.click("msgbox_close");
}
bool lanRelationshipMarker(SDL_Surface &pixels, int x, int y) {
    SDL_Color color{};
    require(SDL_ReadSurfacePixel(&pixels, x, y, &color.r, &color.g, &color.b, nullptr),
            "Could not read LAN relationship marker pixel");
    return color.r == 245 && color.g == 177 && color.b == 66;
}

void guardedMainServerJourney(Fixture &f, SDL_Renderer &renderer) {
    Tour t(f, renderer);
    auto &game = f.session;
    const auto network = [&]() -> LanTopology & {
        auto &computers = game.state()->companyWorld->computers;
        return *std::ranges::find(computers, f.address, &SessionComputer::address)->lanTopology;
    };
    constexpr unsigned hub = 1, main = 2, firstAuth = 3, firstLock = 4, secondAuth = 5, secondLock = 6, terminal = 7;
    const auto lock = [&](unsigned id) { return *network().find(id)->lock; };
    const std::array<std::optional<std::uint32_t>, 3> guards{firstLock, std::nullopt, secondLock};
    require(network().find(main)->mainServerGuards == guards, "Authored server lost its guard slots");
    const auto hiddenLink = [&]() -> LanLink & { return network().links.back(); };
    const auto probeFacts = hiddenLink().probe;
    require(probeFacts.has_value(), "Guard fixture needs a captured link to restore");
    hiddenLink().probe.reset();
    t.dial("hud_lanview");
    game.state()->speed = 1;
    const auto node = [&](unsigned id) { t.click("lansystem " + std::to_string(id), 13, 42); };
    const auto startProbeMain = [&](bool mayEnter) {
        const auto probe = t.launch("LAN_Probe", 6);
        if (t.button("lan_overlay")->bounds.w == 0) t.click("hud_lanview");
        t.click("lanprobe_border " + std::to_string(probe.instance));
        node(main);
        require(game.lanPath().back() == (mayEnter ? main : hub), "Main-server staging ignored the guard state");
        return probe;
    };
    const auto probeMain = [&](bool mayEnter, LanDiscoveryPhase outcome = LanDiscoveryPhase::Finished) {
        const auto probe = startProbeMain(mayEnter);
        for (unsigned i = 0; i < 80 && game.lanDiscovery(probe) &&
             game.lanDiscovery(probe)->phase != outcome; ++i) t.frame();
        const auto *progress = game.lanDiscovery(probe);
        require(progress && progress->phase == outcome &&
                progress->completed == (outcome == LanDiscoveryPhase::Finished ? 100 : 0) &&
                network().find(main)->visibility == 2 &&
                network().links.back().visibility == (mayEnter && outcome == LanDiscoveryPhase::Finished ? 3u : 0u),
                "Probe ignored a main-server guard or missing link parameters");
        t.click("lanprobe_close " + std::to_string(probe.instance));
        t.frame();
    };
    const auto unlock = [&](unsigned auth, unsigned guard) {
        node(auth);
        t.click("lan_connect");
        disableGeneratedLanLock(t, guard);
        t.click("hud_lanview");
        t.click("lan_back");
        require(game.lanPath().back() == hub, "Returning from authentication lost the LAN junction");
    };
    const auto checkGuardMarkers = [&](bool marked) {
        t.desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
            SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
        const auto first = t.button("lansystem " + std::to_string(firstLock))->bounds;
        const auto secondX = t.button("lansystem " + std::to_string(secondAuth))->bounds.x;
        require(pixels && lanRelationshipMarker(*pixels, first.x, first.y + 10) == marked &&
                lanRelationshipMarker(*pixels, secondX, first.y + 10) == marked,
                "Discovered and hidden guard markers did not follow the inspected node");
        require(network().find(secondLock)->visibility == 0 &&
                t.button("lansystem " + std::to_string(secondLock))->bounds.w == 0,
                "Guard marker revealed a hidden lock to discovery or selection");
    };
    t.click("hud_lanview");
    node(hub);
    node(main);
    require(network().find(main)->visibility == 1 && game.lanPath().back() == hub,
            "Inspecting an unidentified guarded server identified it or admitted traversal");
    checkGuardMarkers(true);
    node(hub);
    checkGuardMarkers(false);
    probeMain(false);
    node(main);
    require(game.lanPath().back() == hub, "Identifying the guarded server admitted traversal");
    checkGuardMarkers(true);
    unlock(firstAuth, firstLock);
    require(!lock(firstLock).enabled && lock(secondLock).enabled, "First unlock changed the other guard");
    game.save(*f.shared->sessions, *f.shared->content);
    auto guardedHome = f.home;
    guardedHome += "-one-guard";
    fs::copy(f.home, guardedHome, fs::copy_options::recursive);
    probeMain(false);
    unlock(secondAuth, secondLock);
    require(!lock(secondLock).enabled && lock(secondLock).auxiliary, "Second unlock modified its auxiliary lock state");
    probeMain(true, LanDiscoveryPhase::Unavailable);
    hiddenLink().probe = probeFacts;
    hiddenLink().probe->threshold = 512;
    hiddenLink().visibility = 1;
    const auto liveProbe = startProbeMain(true);
    const auto expectWork = [&](int work, std::uint32_t wire, std::uint32_t neighbor) {
        const auto phase = work == 100 ? LanDiscoveryPhase::Finished : LanDiscoveryPhase::ScanningLinks;
        for (unsigned i = 0; i < 80; ++i) {
            const auto *progress = game.lanDiscovery(liveProbe);
            if (!progress || (progress->phase == phase && progress->completed >= work)) break;
            t.frame();
        }
        const auto *progress = game.lanDiscovery(liveProbe);
        require(progress && progress->phase == phase && progress->completed == work &&
                hiddenLink().visibility == wire && network().find(terminal)->visibility == neighbor,
                "Probe used stale guard state at work " + std::to_string(work));
    };
    expectWork(20, 1, 0);
    network().find(secondLock)->lock->enabled = true;
    expectWork(50, 1, 0);
    network().find(secondLock)->lock->enabled = false;
    expectWork(70, 3, 1);
    expectWork(100, 3, 1);
    t.click("lanprobe_close " + std::to_string(liveProbe.instance));
    t.frame();
    for (const bool forceFirst : {true, false}) {
        t.click("lan_cancel");
        node(hub);
        network().find(secondLock)->visibility = 2;
        network().find(secondLock)->lock->enabled = true;
        network().find(terminal)->visibility = 0;
        hiddenLink().visibility = 1;
        // Probe reaches 95 units in the cycle that gives Force its last five.
        hiddenLink().probe->threshold = 972;
        game.state()->speed = 0;
        const auto launchAndTarget = [&](bool isForce) {
            const auto task = t.launch(isForce ? "LAN_Force" : "LAN_Probe", 6);
            if (t.button("lan_overlay")->bounds.w == 0) t.click("hud_lanview");
            require(game.tasks()->selected() == task, "Launching a tool did not select it");
            node(isForce ? secondLock : main);
            require(game.lanDiscovery(task) && game.lanDiscovery(task)->phase == LanDiscoveryPhase::Targeted,
                    isForce ? "Could not target Force at the final guard" : "Could not target Probe at the guarded main server");
            return task;
        };
        const auto first = launchAndTarget(forceFirst);
        const auto second = launchAndTarget(!forceFirst);
        const auto force = forceFirst ? first : second;
        const auto probe = forceFirst ? second : first;
        const auto forceSuffix = " " + std::to_string(force.instance);
        const auto probeSuffix = " " + std::to_string(probe.instance);
        require(game.lanPath().back() == hub, "Targeting the tools bypassed the closed guard");
        game.state()->speed = 1;
        t.frames(20);
        require(lock(secondLock).enabled && game.lanDiscovery(force)->completed == 95 &&
                game.lanDiscovery(probe)->completed == 90 && hiddenLink().visibility == 1,
                "Force or Probe crossed the shared CPU boundary early");
        t.frame();
        require(!lock(secondLock).enabled && game.lanDiscovery(force)->phase == LanDiscoveryPhase::Finished &&
                game.lanDiscovery(probe)->completed == 95 && hiddenLink().visibility == (forceFirst ? 3u : 1u) &&
                network().find(terminal)->visibility == (forceFirst ? 1u : 0u),
                "Probe saw the wrong lock state at the shared CPU boundary");
        t.frame();
        require(game.lanDiscovery(probe)->phase == LanDiscoveryPhase::Finished && hiddenLink().visibility == 3 &&
                network().find(terminal)->visibility == 1, "Probe did not finish with both guards open");
        t.click("lanforce_close" + forceSuffix);
        t.click("lanprobe_close" + probeSuffix);
        node(main);
    }
    t.click("lan_connect");
    require(game.atLanMainServer() && !game.remoteIdentity() && t.button("lan_main_server_ok")->bounds.w,
            "Open guards did not admit the main-server password/voice gate");
    game.save(*f.shared->sessions, *f.shared->content);
    OnboardingProfile profile;
    require(f.shared->onboarding->load("Agent", profile).succeeded(), "Guard fixture profile is missing");
    const auto saved = f.shared->sessions->load(profile, *f.shared->content);
    require(saved && saved->state.findComputer(f.address)->lanTopology == network(), "Guard slots or lock state failed to round trip");
}

void guardedMainServerResume(Fixture &f, SDL_Renderer &renderer, bool allOpen) {
    auto &game = f.session;
    constexpr unsigned router = 0, hub = 1, main = 2, firstLock = 4, secondLock = 6;
    const auto &network = *game.state()->findComputer(f.address)->lanTopology;
    const std::array<std::optional<std::uint32_t>, 3> guards{firstLock, std::nullopt, secondLock};
    const auto approach = std::ranges::find_if(network.links, [](const auto &link) {
        return link.from == hub && link.to == main;
    });
    require(network.find(main)->visibility == 2 && network.find(main)->mainServerGuards == guards &&
                network.find(firstLock)->lock == LanLock{false, false} &&
                network.find(secondLock)->lock == LanLock{!allOpen, true} &&
                network.find(secondLock)->visibility == (allOpen ? 2u : 0u) &&
                approach != network.links.end() && approach->visibility == 3,
            "Reopening changed the guard state, known server or fully revealed approach");
    require(!game.state()->connected && !game.currentLanNode() && game.lanPath().empty() &&
                !game.remoteIdentity() && !game.lanPasswordNode(),
            "Reopening carried a LAN route, page or access into the new session");

    Tour t(f, renderer);
    t.dial("messagescreen_message");
    const auto status = t.button("messagescreen_subtitle");
    const auto statusTitle = status->caption;
    const auto connection = game.lanConnectionEpoch();
    t.click("hud_lanview");
    t.click("lansystem " + std::to_string(hub), 13, 42);
    constexpr std::array staged{router, hub};
    const auto overlay = t.button("lan_title");
    if (allOpen) {
        t.click("lansystem " + std::to_string(main), 13, 42);
        constexpr std::array mainPath{router, hub, main};
        require(game.currentLanNode()->id == router && std::ranges::equal(game.lanPath(), mainPath) &&
                    !game.remoteIdentity() && !game.lanPasswordNode(),
                "Open guards did not stage the known server without granting access");
        t.click("lan_connect");
        require(game.atLanMainServer() && !game.remoteIdentity() &&
                    !game.permitsRemote(RemoteOperation::ListFiles) &&
                    game.lanConnectionEpoch() == connection && t.button("lan_main_server_ok")->bounds.w,
                "Open guards did not enter the welcome on the same connection");
        t.click("hud_lanview");
        require(overlay->bounds.w > 0 && game.currentLanNode()->id == main &&
                    std::ranges::equal(game.lanPath(), mainPath) && !game.remoteIdentity(),
                "Opening LAN View changed the active main server");
        t.click("lan_title");
        require(overlay->bounds.w == 0 && game.currentLanNode()->id == main &&
                    std::ranges::equal(game.lanPath(), mainPath) && game.lanConnectionEpoch() == connection &&
                    !game.remoteIdentity() && t.button("lan_main_server_ok")->bounds.w,
                "Closing LAN View did not retain the main-server welcome");
        game.state()->speed = 1;
        t.click("lan_main_server_ok");
        t.row(SecurityChallengeKind::Password);
        t.button("passwordscreen_password")->caption = "server-code";
        t.frames(5);
        require(f.level(SecurityChallengeKind::Password) == 1, "Saved main server did not accept its fixture password");
        t.click("highsecurity_proceed");
        require(!game.remotePrincipal() && !game.permitsRemote(RemoteOperation::ListFiles),
                "Password alone granted Files access");
        t.voice();
        t.click("highsecurity_proceed");
        t.frames(10);
        require(game.currentLanNode()->id == main && game.lanConnectionEpoch() == connection &&
                    game.permitsRemote(RemoteOperation::ListFiles),
                "Completed checks did not grant Files at the main server");
        t.click(t.menu(0));
        t.frames(10);
        require(t.button("fileserverscreen_maintitle")->caption == "Main Server", "Files did not open");
        t.click("fileserverscreen_click 3 " + f.address);
        t.frames(10);
        require(t.desktop.buttons().get(t.menu(0)) != nullptr, "Files did not return to the menu");
        t.click("hud_lanview");
        t.click("lan_back");
        require(game.currentLanNode()->id == main && std::ranges::equal(game.lanPath(), staged) &&
                    game.permitsRemote(RemoteOperation::ListFiles), "Staged Back changed active authority");
        t.click("lan_connect");
        require(game.currentLanNode()->id == hub && game.lanConnectionEpoch() == connection &&
                    !game.permitsRemote(RemoteOperation::ListFiles), "Entering the hub retained main-server authority");
        return;
    }
    const auto inspectMain = [&] {
        t.click("lansystem " + std::to_string(main), 13, 42);
        require(t.button("lan_node_preview")->caption == "Main Server" &&
                    game.currentLanNode()->id == router && std::ranges::equal(game.lanPath(), staged) &&
                    !game.lanPasswordNode() && !game.remoteIdentity(),
                "The saved active guard admitted the visible main server or changed the retained router");
    };
    inspectMain();
    t.click("lan_title");
    require(overlay->bounds.w == 0 && status->bounds.w > 0 && status->caption == statusTitle &&
                game.lanConnectionEpoch() == connection && game.currentLanNode()->id == router &&
                std::ranges::equal(game.lanPath(), staged),
            "Closing the guarded view changed the retained router page, connection or staged approach");
    t.click("hud_lanview");
    require(overlay->bounds.w > 0 && game.currentLanNode()->id == router &&
                std::ranges::equal(game.lanPath(), staged),
            "Reopening the guarded view lost the active router or the staged approach");
    inspectMain();
}

void generatedMultiStageLanJourney(Fixture &f, SDL_Renderer &renderer) {
    auto &game = f.session;
    const auto network = [&]() -> const LanTopology & { return *game.state()->findComputer(f.address)->lanTopology; };
    const auto server = std::ranges::find(network().nodes, LanNodeKind::MainServer, &LanNode::kind);
    require(server != network().nodes.end(), "Generated LAN has no main server");
    const auto main = server->id;
    Tour t(f, renderer);
    t.dial("hud_lanview");
    game.state()->speed = 1;
    const auto openView = [&] {
        if (!t.button("lan_overlay")->bounds.w) t.click("hud_lanview");
    };
    const auto node = [&](unsigned id) {
        const auto name = "lansystem " + std::to_string(id);
        const auto control = t.button(name);
        const auto bounds = control->bounds;
        require(bounds.w > 0 && bounds.h > 0, "Generated LAN node is hidden " + std::to_string(id));
        const auto clickAt = [&](int row, int column) {
            if (t.desktop.buttons().findAt({bounds.x + column, bounds.y + row}) != control) return false;
            t.click(name, row, column);
            return true;
        };
        if (clickAt(bounds.h / 2, bounds.w / 2)) return;
        // Dense maps can leave only part of a LAN button exposed.
        for (int row = 1; row < bounds.h; ++row)
            for (int column = 1; column < bounds.w; ++column)
                if (clickAt(row, column)) return;
        require(false, "Generated LAN node is covered " + std::to_string(id));
    };
    const auto stagePath = [&](std::initializer_list<unsigned> path) {
        openView();
        for (const auto id : path) {
            node(id);
            require(game.lanPath().back() == id, "Could not stage generated LAN node " + std::to_string(id));
        }
    };
    const auto enter = [&](std::initializer_list<unsigned> path) {
        stagePath(path);
        t.click("lan_connect");
        require(game.currentLanNode()->id == *(path.end() - 1), "Could not enter staged LAN node");
    };
    const auto back = [&](unsigned id) {
        openView();
        while (game.lanPath().back() != id && game.lanPath().size() > 1) {
            const auto length = game.lanPath().size();
            t.click("lan_back");
            require(game.lanPath().size() < length, "LAN View did not shorten the staged path");
        }
        require(game.lanPath().back() == id, "Could not return to the required LAN junction");
    };
    const auto terminalNote = [&](unsigned terminal) {
        require(game.lanPasswordNode() && game.lanPasswordNode()->id == terminal, "Note terminal was unguarded");
        t.click("lan_terminal_ok");
        t.button("passwordscreen_password")->caption = network().find(terminal)->passwordChallenge->password;
        t.frames(25);
        require(game.remoteIdentity(), "Generated terminal password did not grant access");
        return t.button("messagescreen_message")->caption;
    };
    const auto frequenciesIn = [&](const std::string &body, std::span<const unsigned> receivers) {
        constexpr std::string_view marker = "Relay frequency ";
        std::vector<int> frequencies;
        auto note = body.find(marker);
        for (const auto receiver : receivers) {
            require(note != std::string::npos, "Generated terminal did not show its frequency clue");
            const auto start = note + marker.size();
            const auto end = body.find('\n', start);
            const auto value = body.substr(start, end - start);
            require(value.size() == 9 && value[3] == '.' && value.ends_with(" GHz") && value[4] >= '0' && value[4] <= '9',
                    "Could not read the displayed frequency");
            const auto frequency = std::stoi(value) * 10 + value[4] - '0';
            require(network().find(receiver)->receiverFrequency == frequency, "Generated note identifies the wrong receiver");
            frequencies.push_back(frequency);
            note = body.find(marker, end);
        }
        require(note == std::string::npos, "Generated terminal showed an extra frequency");
        return frequencies;
    };
    const auto frequencyNote = [&](unsigned terminal, unsigned receiver) {
        return frequenciesIn(terminalNote(terminal), std::array{receiver}).front();
    };
    const auto spoofSubnet = [&](unsigned terminal) {
        const auto spoof = t.launch("LAN_Spoof", 6);
        const auto suffix = " " + std::to_string(spoof.instance);
        t.click("lanspoof_border" + suffix);
        t.frame();
        require(game.tasks()->selected() == spoof, "Generated LAN Spoof was not selected");
        node(terminal);
        require(game.lanDiscovery(spoof)->phase == LanDiscoveryPhase::Targeted,
                "LAN Spoof did not target generated node " + std::to_string(terminal));
        for (unsigned i = 0; i < 300 && game.lanDiscovery(spoof) &&
             game.lanDiscovery(spoof)->phase != LanDiscoveryPhase::Finished &&
             game.lanDiscovery(spoof)->phase != LanDiscoveryPhase::Failed; ++i) t.frame();
        const auto *progress = game.lanDiscovery(spoof);
        require(progress, "Generated subnet spoof task was removed");
        require(progress->phase == LanDiscoveryPhase::Finished,
                "Generated subnet spoof did not finish at node " + std::to_string(terminal) +
                " (work " + std::to_string(progress->completed) + "/" + std::to_string(progress->required) + ")");
        t.click("lanspoof_close" + suffix);
        t.frame();
    };
    const auto transmit = [&](unsigned receiver, int frequency) {
        require(network().find(receiver)->visibility == 0, "Generated receiver was already identified");
        const auto difference = frequency - game.lanRadioFrequency();
        for (int coarse = difference / 10; coarse != 0; coarse += coarse > 0 ? -1 : 1)
            t.click(coarse > 0 ? "lan_radio_up_coarse" : "lan_radio_down_coarse");
        for (int fine = difference % 10; fine != 0; fine += fine > 0 ? -1 : 1)
            t.click(fine > 0 ? "lan_radio_up_fine" : "lan_radio_down_fine");
        require(game.lanRadioFrequency() == frequency, "Generated clue could not be tuned");
        t.click("lan_radio_test");
        lanScenario(t, "lan_radio.lua", "finish");
        require(game.currentLanNode()->id == receiver && network().find(receiver)->visibility == 2 &&
                game.lanPath().back() == receiver && !game.remoteIdentity(),
                "Generated radio hop did not reveal and enter its receiver");
    };

    const auto openSectionExit = [&](unsigned hub) {
        enter({hub, hub + 2});
        disableGeneratedLanLock(t, hub + 1);
        back(hub);
        enter({hub + 1, hub + 4});
        t.click("lan_enable_bridge");
        require(network().find(hub + 1)->lock->enabled && !network().find(hub + 3)->lock->enabled,
                "Generated section did not switch both locks");
        t.click("msgbox_close");
    };
    if (f.name == "lan-generated-upper-chain") {
        const auto stageMiddle = [&] {
            stagePath({0, 3, 5});
            spoofSubnet(6);
            back(5);
            stagePath({9, 10});
            spoofSubnet(11);
            back(10);
            stagePath({14});
        };
        openSectionExit(0);
        stageMiddle();
        openSectionExit(15);
        stageMiddle();
        stagePath({15, 18});
    } else if (f.name == "lan-generated-upper-dial-up") {
        constexpr unsigned entrance = 23, modem = 11, modemLock = 12;
        stagePath({entrance});
        openSectionExit(0);
        enter({entrance, 0, 3, 5});
        const auto note = terminalNote(5);
        constexpr std::string_view marker = "Local dial-up number: ";
        const auto start = note.find(marker);
        require(start != std::string::npos, "Generated terminal omitted the modem number");
        const auto number = note.substr(start + marker.size());
        const auto *host = game.state()->findHost(number);
        require(host && host->lanDialUp == LanDialUp{f.address, modem}, "Terminal number did not identify the remote modem");
        require(network().find(modemLock)->lock->enabled, "The modem exit began open");
        back(entrance);
        enter({14, 15});
        disableGeneratedLanLock(t, 16);
        stagePath({16});
        spoofSubnet(17);
        back(16);
        enter({19});
        disableGeneratedLanLock(t, 20);
        enter({20, 22});
        disableGeneratedLanLock(t, modemLock);
        t.click("worldmap_connect");
        t.frames(10);
        require(!game.state()->connected, "Could not disconnect before dialling the modem");
        t.dial("messagescreen_message", number);
        game.state()->speed = 1;
        require(game.currentLanNode()->id == modem && !network().find(modemLock)->lock->enabled,
                "Generated modem route lost its separately unlocked exit");
        stagePath({modemLock});
        openSectionExit(6);
        stagePath({modemLock, 6, 9});
    } else if (f.name == "lan-generated-upper-frequencies") {
        constexpr std::array receivers{0u, 9u, 18u};
        constexpr unsigned hub = 27, clue = 28, transmitter = 30, firstGuard = 31;
        enter({hub, clue});
        const auto frequencies = frequenciesIn(terminalNote(clue), receivers);
        for (std::size_t i = 0; i < receivers.size(); ++i) {
            const auto receiver = receivers[i];
            back(hub);
            enter({clue, transmitter});
            transmit(receiver, frequencies[i]);
            stagePath({receiver + 1, receiver + 2});
            spoofSubnet(receiver + 5);
            back(receiver + 2);
            enter({receiver + 3});
            disableGeneratedLanLock(t, receiver + 4);
            back(receiver + 1);
            enter({receiver + 4, receiver + 8});
            disableGeneratedLanLock(t, firstGuard + i);
            back(hub);
            if (i + 1 < receivers.size()) {
                node(main);
                require(game.lanPath().back() == hub, "A still-guarded upper-tier main server admitted staging");
            }
        }
    } else if (f.name == "lan-generated-upper-serial") {
        stagePath({0, 4});
        for (const unsigned start : {5u, 11u}) {
            enter({start, start + 1});
            const auto frequency = frequencyNote(start + 1, start + 5);
            back(start);
            node(start + 3);
            require(game.lanPath().back() == start, "Serial section admitted a closed lock");
            enter({start + 2});
            disableGeneratedLanLock(t, start + 3);
            back(start);
            enter({start + 3, start + 4});
            transmit(start + 5, frequency);
        }
        require(std::ranges::find(game.lanPath(), 10u) != game.lanPath().end(),
                "The second hop discarded the receiver in the preceding section");
    } else if (f.name == "lan-generated-level-two-cross" || f.name == "lan-generated-level-two-bridge") {
        const bool parallel = f.name == "lan-generated-level-two-cross";
        const unsigned section = parallel ? 7 : 0;
        if (parallel) stagePath({13});
        enter({section, section + 2});
        disableGeneratedLanLock(t, section + 1);
        back(section);
        const auto bridge = section + 4;
        const auto exit = section + 3;
        enter({section + 1, bridge});
        openView();
        node(exit);
        require(game.lanPath().back() == bridge, "Bridge exit lock began open");
        t.click("lan_title");
        t.click("lan_enable_bridge");
        require(network().find(section + 1)->lock->enabled && !network().find(exit)->lock->enabled &&
                game.lanPath().size() == 1, "Bridge switch did not reset the closed approach");
        t.click("msgbox_close");
        if (parallel) {
            stagePath({13, 7});
            enter({exit, 12});
            disableGeneratedLanLock(t, 5);
            back(13);
            stagePath({0});
            node(4);
            require(game.lanPath().back() == 0, "Restricted exit accepted an unmatched subnet");
            spoofSubnet(1);
            back(0);
            stagePath({4, 5});
        } else {
            stagePath({0, exit, 5, 8});
        }
    } else if (f.name == "lan-generated-level-two-guards" || f.name == "lan-generated-level-two-remote") {
        const auto hub = network().links.back().to;
        const auto guards = network().find(main)->mainServerGuards;
        require(guards.has_value(), "Generated server has no guards");
        const auto force = t.launch("LAN_Force", 6);
        const auto suffix = " " + std::to_string(force.instance);
        stagePath({hub});
        for (const auto guard : *guards) {
            require(guard && network().find(*guard)->lock->enabled, "Generated server guard is missing or open");
            node(main);
            require(game.lanPath().back() == hub, "Server admitted entry with a closed guard");
            t.click("lanforce_border" + suffix, 2);
            t.frame();
            node(*guard);
            t.frames(12);
            require(!network().find(*guard)->lock->enabled && game.lanPath().back() == hub,
                    "LAN Force did not open the generated guard");
            t.frame();
        }
        t.click("lanforce_close" + suffix);
    } else if (f.name == "lan-generated-radio-terminals") {
        enter({0, 2});
        openView();
        node(3);
        require(game.lanPath().back() == 2, "Terminal lock admitted an unauthorized extension");
        back(0);
        enter({1});
        require(network().find(3)->lock->enabled && t.button("lan_radio_test")->bounds.w > 0,
                "The transmitter needed the terminal lock opened");
        openView();
        node(3);
        require(game.lanPath().back() == 1, "The transmitter route bypassed the terminal lock");
        back(0);
        enter({2});
        disableGeneratedLanLock(t, 3);
        const auto note = std::ranges::find_if(network().nodes, [](const LanNode &node) {
            return node.terminalRadios.size() == 1 && node.terminalRadios.front() == 8;
        });
        require(note != network().nodes.end() && note->id >= 5 && note->id <= 7,
                "Radio clue was absent from the secured terminals");
        const auto terminal = note->id;
        enter({3, 4, terminal});
        const auto frequency = frequencyNote(terminal, 8);
        back(0);
        enter({1});
        transmit(8, frequency);
    } else {
        enter({0, 1});
        const auto frequency = frequencyNote(1, 5);
        back(0);
        node(3);
        require(game.lanPath().back() == 0, "Transmitter lock admitted an unauthorized extension");
        enter({2});
        disableGeneratedLanLock(t, 3);
        back(0);
        enter({3, 4});
        transmit(5, frequency);
    }
    enter({main});
    require(game.atLanMainServer() && !game.remoteIdentity(), "Generated route did not reach the main-server gate");
}
void generatedLanJourney(Fixture &f, SDL_Renderer &renderer) {
    auto &game = f.session;
    const auto network = [&]() -> const LanTopology & { return *game.state()->findComputer(f.address)->lanTopology; };
    const auto router = network().entry().id;
    const bool terminalNote = f.name == "lan-generated-terminal-note";
    const auto output = terminalNote ? network().links[2].to : network().links.back().from;
    const auto routerLink = network().links.size() - 2;
    const auto hub = network().links[routerLink].to;
    const bool levelOne = f.name == "lan-generated-level-one";
    const bool guarded = levelOne || terminalNote || f.name == "lan-generated-locks";
    const auto secondaryHub = levelOne ? network().links[0].to : hub;
    const auto auth = guarded ? network().links[1].to : 0;
    require(network().nodes.size() == (levelOne ? 9u : terminalNote ? 8u : guarded ? 5u : 7u) &&
            network().links.size() == (levelOne ? 9u : terminalNote ? 6u : guarded ? 4u : 6u) &&
            network().find(output)->visibility == 0 && network().links[routerLink].visibility == 0,
            "Factory supplied the wrong layout or an already discovered topology");

    Tour t(f, renderer);
    t.dial("messagescreen_message");
    require(game.currentLanNode()->id == router && !game.remoteIdentity(), "Generated LAN did not dial to its router");
    game.state()->speed = 1;
    const auto finish = [&](TaskHandle handle) {
        for (unsigned i = 0; i < 80 && game.lanDiscovery(handle) &&
               game.lanDiscovery(handle)->phase != LanDiscoveryPhase::Finished; ++i) t.frame();
        require(game.lanDiscovery(handle) && game.lanDiscovery(handle)->phase == LanDiscoveryPhase::Finished,
                "Generated discovery work did not finish");
    };
    const auto scanner = t.launch("LAN_Scan", 6);
    t.click("lanscan_title " + std::to_string(scanner.instance));
    finish(scanner);
    require(network().find(output)->visibility == (guarded ? 1u : 2u) && network().links[routerLink].visibility == 0,
            "Generated scan did not identify nodes independently of links");
    t.click("lanscan_close " + std::to_string(scanner.instance));
    auto probe = t.launch("LAN_Probe", 6);
    t.click("hud_lanview");
    const auto clickNode = [&](unsigned node) {
        // The level-one terminal above the server overlaps the top of its button.
        t.click("lansystem " + std::to_string(node), levelOne && node == auth ? 20 : 1);
    };
    const auto probeNode = [&](unsigned node) {
        t.click("lanprobe_border " + std::to_string(probe.instance));
        clickNode(node);
        require(game.lanDiscovery(probe) && game.lanDiscovery(probe)->phase == LanDiscoveryPhase::Targeted,
                "LAN View did not stage the generated probe target");
        finish(probe);
        t.frame();
    };
    probeNode(router);
    probeNode(hub);
    if (levelOne) probeNode(secondaryHub);
    const auto outputLink = levelOne || terminalNote ? 2 : guarded ? 0 : output - 1;
    require(network().links[routerLink].visibility == 3 && network().links[outputLink].visibility == 3,
            "Generated probe did not reveal the links from the hub");
    if (guarded) {
        probeNode(output);
        require(network().find(output)->visibility == 2 && network().links.back().visibility == 0,
                "Generated lock could not be identified or revealed its outgoing link while enabled");
        probeNode(auth);
    }
    t.click("lanprobe_close " + std::to_string(probe.instance));
    t.frame();
    if (levelOne && game.lanPath().size() > 1) t.click("lan_cancel");
    t.click("lansystem " + std::to_string(hub));
    require(game.lanPath().back() == hub, "Could not stage the generated ingress hub");
    const auto outputButton = "lansystem " + std::to_string(output);
    t.click(outputButton);
    if (guarded) {
        require(network().find(output)->lock->enabled, "Generated output lock began open");
        require(game.lanPath().back() == hub,
                "Generated lock admitted traversal before authentication");
        require(network().find(auth)->authentication->locks[0] == output, "Generated lock assignment differs");
        if (levelOne || terminalNote) {
            clickNode(secondaryHub);
            require(game.lanPath().back() == secondaryHub && network().find(auth)->visibility == 2,
                    "Generated secondary hub or identified authentication server is missing");
            clickNode(auth);
            require(game.lanPath().back() == secondaryHub,
                    "Restricted authentication server admitted an unmatched subnet");
            const auto &subnets = network().find(auth)->validSubnets;
            require(subnets.size() == (levelOne ? 3u : 1u), "Generated authentication server omitted its allowed subnets");
            const auto spoof = t.launch("LAN_Spoof", 6);
            const auto suffix = " " + std::to_string(spoof.instance);
            t.click("lanspoof_border" + suffix);
            t.click("lansystem " + std::to_string(subnets.front()));
            finish(spoof);
            t.click("lanspoof_close" + suffix);
            t.frame();
            t.click("lan_back");
        }
        clickNode(auth);
        t.click("lan_connect");
        disableGeneratedLanLock(t, output);
        t.click("hud_lanview");
        t.click("lan_back");
        if (levelOne) t.click("lan_back");
        t.click(outputButton);
        require(game.lanPath().back() == output, "Generated lock still blocked traversal after disabling");
        t.click("lan_connect");
        require(game.currentLanNode()->id == output && !game.canOperateLanLocks(),
                "Generated lock entry retained authentication-server authority");
        if (terminalNote) {
            const auto terminal = network().links[3].to;
            const auto modem = network().find(terminal)->terminalDialUp.value();
            const auto alias = std::ranges::find_if(game.state()->hosts, [&](const auto &host) {
                return host.lanDialUp == LanDialUp{f.address, modem};
            });
            require(alias != game.state()->hosts.end(), "Generated terminal note has no dial-up location");
            const auto expectedNumber = alias->address;
            probe = t.launch("LAN_Probe", 6);
            t.click("hud_lanview");
            probeNode(output);
            probeNode(terminal);
            t.click("lanprobe_close " + std::to_string(probe.instance));
            t.frame();
            clickNode(terminal);
            t.click("lan_connect");
            t.frames(21);
            require(game.lanPasswordNode() && game.lanPasswordNode()->id == terminal &&
                    t.button("messagescreen_message")->caption.find(expectedNumber) == std::string::npos,
                    "Terminal disclosed the dial-up note before accepting the password");
            t.click("lan_terminal_ok");
            t.button("passwordscreen_password")->caption = "wrong-terminal-password";
            t.frames(4);
            require(game.lanPasswordNode() && !game.remoteIdentity(), "Invalid terminal password granted access");
            t.button("passwordscreen_password")->caption = network().find(terminal)->passwordChallenge->password;
            t.frames(24);
            const auto caption = t.button("messagescreen_message")->caption;
            const std::string_view marker = "Local dial-up number: ";
            const auto start = caption.find(marker);
            require(game.remoteIdentity() && !game.remotePrincipal() && start != caption.npos,
                    "Accepted terminal password did not reveal the dial-up note");
            const auto number = caption.substr(start + marker.size());
            require(number == expectedNumber, "Terminal note did not resolve its actual modem");
            require(std::ranges::find(game.state()->links, number) == game.state()->links.end(),
                    "Reading the terminal note changed saved Links");
            t.click("worldmap_connect");
            t.frames(10);
            require(!game.state()->connected, "Could not disconnect before dialling the note");
            t.dial("messagescreen_message", number);
            t.frame(true, 1000);
            require(game.currentLanNode()->id == modem && game.state()->route.back() == number &&
                    !game.remoteIdentity() && t.button("messagescreen_message")->caption.find(number) != std::string::npos,
                    "Number from terminal note did not reach its modem");
        }
        return;
    }
    require(game.lanPath().back() == output, "LAN View did not stage the generated terminal");
    t.click("lan_connect");
    require(game.lanPasswordNode() && game.lanPasswordNode()->id == output, "Discovered path did not reach its generated terminal");
    t.click("lan_terminal_ok");
    t.button("passwordscreen_password")->caption = network().find(output)->passwordChallenge->password;
    t.frames(4);
    require(game.remoteIdentity() && game.remoteIdentity()->security == 1 && !game.remotePrincipal() &&
            t.button("messagescreen_subtitle")->caption == "Access granted", "Generated challenge did not grant terminal access");
}

void retainedLanLocksJourney(Fixture &f, SDL_Renderer &renderer) {
    auto &game = f.session;
    Tour t(f, renderer);
    t.dial("messagescreen_message");
    t.click("hud_lanview");
    t.click("lansystem 7");
    t.click("lansystem 25");
    t.click("lan_connect");
    lanScenario(t, "lan_locks.lua", "welcome");
    lanScenario(t, "lan_locks.lua", "authenticate_with_extra_control");
    t.click("highsecurity_proceed");
    lanScenario(t, "lan_locks.lua", "granted");
    const auto disable = t.button("lan_disable_locks");
    const auto foreground = f.shared->assets->theme.color("DefaultText").rgb();
    const auto dialogText = [&](SDL_Color color) {
        return color.r == foreground.r && color.g == foreground.g && color.b == foreground.b;
    };
    const auto ink = t.pixelCount(disable->bounds, dialogText);
    require(ink > 0, "The lock dialog did not draw its command");

    t.click("hud_lanview");
    t.click("lansystem 29");
    t.click("lan_connect");
    t.click("lan_title");
    const auto before = *game.state();
    lanScenario(t, "lan_locks.lua", "retained");
    require(t.pixelCount(t.button("lan_disable_locks")->bounds, dialogText) == ink, "Retained lock command changed its rendering");
    require(!t.desktop.messages().visible() && !t.desktop.takeError() && game.state()->sameWorld(before) &&
                game.currentLanNode()->id == 29 && std::ranges::equal(game.lanPath(), std::array{3u, 7u, 25u, 29u}),
            "The retained lock dialog applied an unauthorized command");

    t.click("hud_lanview");
    t.click("lansystem 25");
    t.click("lan_connect");
    lanScenario(t, "lan_locks.lua", "returned");
    game.state()->speed = 1;
    const auto hop = [&](unsigned node) {
        t.click("hud_lanview");
        t.click("lansystem " + std::to_string(node));
        t.click("lan_connect");
        t.click("lan_title");
        require(game.currentLanNode()->id == node && !game.canOperateLanLocks(),
                "The challenge changed the active node or granted lock access early");
    };
    hop(29);
    t.pressReturn();
    t.frame();
    require(t.button("highsecurity_maintitle")->caption == "Authentication Server",
            "The retained welcome did not open the authentication menu");
    t.click("hud_lanview");
    t.click("lansystem 25");
    t.click("lan_connect");
    t.click("lan_authentication_ok");
    t.click("highsecurity_systemtitle 0");
    const auto field = t.button("passwordscreen_password");
    const auto breaker = t.launch("Password_Breaker", 4);
    t.click(field->id());
    require(game.passwordBreaker(breaker) && game.passwordBreaker(breaker)->targeted,
            "Password Breaker did not target the authentication server");
    hop(29);
    require(t.desktop.buttons().contains(field), "The hop replaced the open authentication field");
    const auto node = [&] { return game.state()->findComputer(f.address)->lanTopology->find(25); };
    field->caption = "lan-fixture-password";
    t.frames(3);
    require(!game.remoteIdentity() && t.desktop.buttons().contains(field) && game.passwordBreaker(breaker),
            "The retained prompt accepted a wrong password or retired its target");
    t.click("passwordbreaker_close " + std::to_string(breaker.instance));
    field->caption = "fixture-lan-auth-password";
    t.frames(3);
    require(node()->authentication->requirements[0].security == 1 && node()->authentication->requirements[1].security == 10,
            "The retained password did not advance its authentication server");
    t.click("highsecurity_systemtitle 1");
    t.launch("Decypher", 4);
    t.click("cypherscreen_cypher");
    hop(30);
    for (unsigned i = 0; i < 1000 && t.desktop.currentCypher() && t.desktop.currentCypher()->unlocked(); ++i)
        t.frame();
    require(t.desktop.currentCypher() && !t.desktop.currentCypher()->unlocked(), "The hop retired the Decypher grid or task");
    t.click("cypherscreen_proceed");
    require(node()->authentication->requirements[1].security == 1 && !game.canOperateLanLocks(),
            "The retained cypher did not return to its authentication server");
    t.click("highsecurity_proceed");
    require(game.remoteIdentity() && !game.canOperateLanLocks() && !game.remotePrincipal() &&
                node()->authentication->requirements[0].security == 10 && node()->authentication->requirements[1].security == 10 &&
                t.button("lan_disable_locks")->bounds.w > 0 && game.currentLanNode()->id == 30 &&
                std::ranges::equal(game.lanPath(), std::array{3u, 7u, 25u, 29u, 30u}),
            "The retained authentication did not open only its lock dialog");
    const auto completed = *game.state();
    t.click("lan_disable_locks");
    require(game.state()->sameWorld(completed) && !t.desktop.messages().visible() && !t.desktop.takeError(),
            "The newly opened lock dialog used slots outside the active node");
}

void lanLocksJourney(Fixture &f, SDL_Renderer &renderer, bool restore) {
    auto &game = f.session;
    const auto computer = [&] { return game.state()->findComputer(f.address); };
    const auto node = [&](unsigned id) { return computer()->lanTopology->find(id); };
    const auto lock = [&](unsigned id) { return *node(id)->lock; };
    const auto levels = [&] { return node(25)->authentication->requirements; };
    if (restore) {
        require(!game.atLanAuthentication() && !game.canOperateLanLocks() &&
                lock(24) == LanLock{true, false} && lock(26) == LanLock{false, true} && lock(27) == LanLock{true, false} &&
                levels()[0].security == 10 && levels()[1].security == 10,
                "Saved locks, auxiliary slot or transient authority differed at reopen");
        return;
    }
    Tour t(f, renderer);
    t.dial("messagescreen_message");
    game.state()->speed = 1;
    const auto probe = t.launch("LAN_Probe", 6);
    t.click("hud_lanview");
    t.click("lansystem 7");
    t.click("lansystem 24");
    const auto controller = t.button("lansystem 25")->bounds;
    const auto hiddenX = t.button("lansystem 3")->bounds.x;
    const auto checkControllers = [&](bool marked) {
        t.desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
            SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
        require(pixels && lanRelationshipMarker(*pixels, controller.x, controller.y + 10) == marked &&
                lanRelationshipMarker(*pixels, hiddenX, controller.y + 10) == marked,
                "Lock inspection did not mark only its visible and hidden authentication servers");
        require(node(28)->visibility == 0 && t.button("lansystem 28")->bounds.w == 0 &&
                game.lanPath().back() == 7 && game.currentLanNode()->id == 3,
                "Controller marker changed discovery or traversal");
    };
    checkControllers(true);
    t.click("lansystem 27");
    checkControllers(false);

    t.click("lanprobe_border " + std::to_string(probe.instance));
    t.click("lansystem 24");
    for (unsigned i = 0; i < 80 && game.lanDiscovery(probe) &&
           game.lanDiscovery(probe)->phase != LanDiscoveryPhase::Finished; ++i) t.frame();
    require(game.lanDiscovery(probe) && game.lanDiscovery(probe)->phase == LanDiscoveryPhase::Finished &&
            game.lanPath().back() == 7 && computer()->lanTopology->links[3].visibility == 0 &&
            lock(24).enabled, "A locked node allowed path extension or probe link discovery");
    t.click("lanprobe_close " + std::to_string(probe.instance));
    t.frame();
    t.click("lansystem 25");
    t.desktop.draw();
    {
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
            SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
        const auto first = t.button("lansystem 24")->bounds;
        const auto third = t.button("lansystem 26")->bounds;
        require(pixels && lanRelationshipMarker(*pixels, first.x, first.y + 10) &&
                !lanRelationshipMarker(*pixels, third.x, third.y + 10) &&
                !game.canOperateLanLocks() && lock(24).enabled && lock(26).enabled,
                "Authentication preview should outline its first lock without changing authority or lock state");
    }
    t.click("lan_connect");
    lanScenario(t, "lan_locks.lua", "welcome");
    t.click("lan_authentication_ok");
    require(t.button("highsecurity_maintitle")->caption == "Authentication Server", "Wrong high-security family");
    t.click("highsecurity_proceed");
    t.frames(2);
    require(!game.canOperateLanLocks(), "Proceed skipped both credential checks");
    t.click("highsecurity_systemtitle 0");
    require(game.passwordScreenChallenge()->difficulty == 150, "Authentication server reused the main-server difficulty");
    t.button("passwordscreen_password")->caption = "lan-fixture-password";
    t.frames(3);
    require(t.desktop.buttons().get("passwordscreen_password") && !game.canOperateLanLocks(),
            "Main-server password opened the authentication server");
    t.button("passwordscreen_password")->caption = "fixture-lan-auth-password";
    t.frames(3);
    require(t.desktop.buttons().get("highsecurity_proceed") && levels()[0].security == 1 &&
            levels()[1].security == 10 && f.level(SecurityChallengeKind::Password) == 10 &&
            !game.canOperateLanLocks(), "Password return left the authentication server's node scope");
    t.click("highsecurity_systemtitle 1");
    require(t.button("cypherscreen_maintitle")->caption == "Authentication Server" && game.cypherDifficulty() == 180,
            "Cypher child used the wrong LAN scope or difficulty");
    t.launch("Decypher", 4);
    t.click("cypherscreen_cypher");
    for (unsigned i = 0; i < 1000 && t.desktop.currentCypher() && t.desktop.currentCypher()->unlocked(); ++i)
        t.frame();
    require(t.desktop.currentCypher() && !t.desktop.currentCypher()->unlocked(), "Decypher did not unlock the node's grid");
    t.click("cypherscreen_proceed");
    require(levels()[0].security == 1 && levels()[1].security == 1 && !game.canOperateLanLocks(),
            "Cypher return skipped the parent");
    t.click("highsecurity_proceed");
    lanScenario(t, "lan_locks.lua", "granted");
    require(!game.remotePrincipal() && levels()[0].security == 10 && levels()[1].security == 10,
            "Finished authentication did not publish scoped lock controls");
    if (const auto *capture = std::getenv("HE_LAN_LOCKS_CAPTURE"); capture && f.name == "lan-locks-default") {
        t.desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer, nullptr),
            SDL_DestroySurface);
        require(pixels && SDL_SaveBMP(pixels.get(), capture), "LAN lock controls capture failed");
    }
    const auto before = f.record();
    t.click("lan_disable_locks");
    if (f.name == "lan-locks-error") {
        require(t.desktop.takeError() && f.record() == before && game.canOperateLanLocks(),
                "Failed selected lock rule partially changed the world or grant");
        return;
    }
    require(!lock(24).enabled && lock(27).enabled && t.desktop.messages().visible() &&
                t.button("msgbox_title")->caption == "LAN locks",
            "Lock command changed the wrong locks or omitted its confirmation");
    t.click("msgbox_close");
    if (f.name == "lan-locks-custom") {
        require(lock(26).enabled, "Replacement result fell back to default lock behavior");
        return;
    }
    require(!lock(26).enabled, "Disable missed its third assigned slot");
    t.click("hud_lanview");
    t.click("lan_back");
    t.click("lansystem 26");
    require(std::ranges::equal(game.lanPath(), std::array{3u, 7u, 26u}),
            "Could not stage a path through only the third lock");
    t.click("hud_lanview");
    t.click("lan_enable_locks");
    require(lock(26) == LanLock{false, true} && game.currentLanNode()->id == 25 &&
                std::ranges::equal(game.lanPath(), std::array{3u, 7u, 26u}) &&
                t.desktop.messages().visible() && t.button("lan_title")->bounds.w > 0,
            "The third slot did not reopen LAN View while preserving its route and primary lock flag");
    t.click("msgbox_close");
    t.click("lan_back");
    t.click("hud_lanview");
    t.click("lan_disable_locks");
    require(!lock(24).enabled && lock(26) == LanLock{false, true},
            "Disable changed the third slot's auxiliary flag");
    t.click("msgbox_close");

    t.click("hud_lanview");
    t.click("lan_back");
    t.click("lansystem 24");
    require(game.lanPath().back() == 24, "Open lock did not admit staging");
    t.click("hud_lanview");
    t.click("lan_enable_locks");
    require(lock(24).enabled && !lock(26).enabled && lock(26).auxiliary &&
            t.desktop.messages().visible() && t.button("lan_title")->bounds.w > 0,
            "Enable missed the staged path or changed the third slot's primary flag");
    t.click("msgbox_close");
    require(game.lanPath().back() == 24, "Enabling the lock removed its retained step");
    t.click("lansystem 24");
    t.click("lan_connect");
    require(game.currentLanNode()->id == 24 && lock(24).enabled &&
            !game.canOperateLanLocks() && !game.remoteIdentity(),
            "Entering a retained lock failed or carried authentication-server authority");
    const auto caption = t.button("messagescreen_message");
    require(caption->caption.empty(), "Lock status skipped the start of its reveal");
    t.frame(true, 1999);
    require(!caption->caption.empty() && !caption->caption.ends_with(lockNote), "Lock status completed early");
    t.frame(true, 1);
    require(caption->caption.ends_with(lockNote), "Entered lock omitted its note");

    t.click("hud_lanview");
    t.click("lan_back");
    require(game.lanPath().back() == 7, "Back did not remove the retained lock");
    t.click("lan_title");
    t.click("hud_lanview");
    require(game.lanPath().back() == 7 && game.currentLanNode()->id == 24,
            "Reopening LAN View restaged the enabled lock");
    t.click("lansystem 7");
    t.click("lan_connect");
    require(game.currentLanNode()->id == 7, "Could not return to the LAN junction");
    t.click("hud_lanview");
    t.click("lansystem 24");
    require(game.lanPath().back() == 7, "LAN View restaged the enabled lock");
    t.click("lan_connect");
    require(game.currentLanNode()->id == 7 && t.button("lan_title")->bounds.w > 0,
            "Connect entered a blocked node outside the staged path");

    t.click("lansystem 25"); t.click("lan_connect");
    t.click("lan_authentication_ok"); t.click("highsecurity_systemtitle 1");
    const auto grid = t.button("cypherscreen_cypher");
    const auto title = t.button("cypherscreen_maintitle")->bounds;
    const auto ink = t.whiteInk(title);
    require(t.desktop.currentCypher(), "Cypher grid started without a target");
    t.click("hud_lanview"); t.click("lansystem 29"); t.click("lan_connect"); t.click("lan_title");
    require(game.currentLanNode()->id == 29 && t.desktop.buttons().contains(grid) &&
                ink > 0 && t.whiteInk(title) == ink && t.desktop.currentCypher() && t.desktop.currentCypher()->unlocked(),
            "The page-less node hid or retired the unfinished Cypher grid");
    t.click("cypherscreen_proceed");
    require(t.desktop.buttons().contains(grid) && levels()[1].security == 10 && !game.canOperateLanLocks(),
            "The unfinished retained Cypher grid returned a challenge result");
    t.click("hud_lanview"); t.click("lan_cancel");
    require(!t.desktop.buttons().contains(grid), "Reset left the retired Cypher grid registered");
    game.save(*f.shared->sessions, *f.shared->content);
}

void lanBridgeJourney(Fixture &f, SDL_Renderer &renderer, bool restore) {
    auto &game = f.session;
    const auto network = [&]() -> const LanTopology & { return *game.state()->findComputer(f.address)->lanTopology; };
    const auto nodeId = [&](LanNodeKind kind) { return std::ranges::find(network().nodes, kind, &LanNode::kind)->id; };
    const auto router = network().entry().id, hub = nodeId(LanNodeKind::Hub);
    const auto bridge = nodeId(LanNodeKind::IsolationBridge), terminal = nodeId(LanNodeKind::Terminal);
    const auto slots = network().find(bridge)->isolationBridge->locks;
    const auto first = slots[0].value(), second = slots[1].value();
    const auto lockEnabled = [&](unsigned id) { return network().find(id)->lock->enabled; };
    const auto restoreOriginalApproach = [&](Tour &t) {
        const auto route = game.state()->route;
        const auto epoch = game.lanConnectionEpoch();
        const auto clickNode = [&](unsigned id) { t.click("lansystem " + std::to_string(id)); };
        clickNode(hub);
        clickNode(first);
        require(std::ranges::equal(game.lanPath(), std::array{router, hub}),
                "Enabled bridge left the original approach open");
        for (auto node : {terminal, second, bridge}) clickNode(node);
        t.click("lan_connect");
        const std::array alternate{router, hub, terminal, second, bridge};
        require(game.currentLanNode()->id == bridge && std::ranges::equal(game.lanPath(), alternate),
                "Bridge did not admit the alternate route");
        t.click("lan_enable_bridge");
        require(t.desktop.messages().visible() && game.currentLanNode()->id == bridge &&
                    std::ranges::equal(game.lanPath(), alternate),
                "Bridge reset a route that did not use the lock it closed");
        t.click("msgbox_close");
        t.click("lan_disable_bridge");
        require(t.desktop.messages().visible() && !lockEnabled(first) && lockEnabled(second) &&
                    game.currentLanNode()->id == router && std::ranges::equal(game.lanPath(), std::array{router}) &&
                    t.button("lan_title")->bounds.w > 0 && game.state()->route == route && game.lanConnectionEpoch() == epoch,
                "Disabling the bridge lost the original locks, entry or physical connection");
        t.click("msgbox_close");
        clickNode(hub);
        clickNode(first);
        const std::array original{router, hub, first};
        require(std::ranges::equal(game.lanPath(), original), "The reopened original approach could not be staged");
        t.click("lan_title");
        require(t.button("lan_title")->bounds.w == 0 && game.currentLanNode()->id == router &&
                    std::ranges::equal(game.lanPath(), original) && game.state()->route == route &&
                    game.lanConnectionEpoch() == epoch && !game.remoteIdentity(),
                "Closing LAN View changed the router, staged path or connection");
    };
    if (restore) {
        require(lockEnabled(first) && !lockEnabled(second) && !game.currentLanNode(),
                "Saved bridge locks or transient traversal differed");
        Tour t(f, renderer);
        t.dial("messagescreen_message");
        t.click("hud_lanview");
        restoreOriginalApproach(t);
        return;
    }
    require(!lockEnabled(first) && lockEnabled(second), "Generated bridge began with reversed locks");
    Tour t(f, renderer);
    t.dial("messagescreen_message");
    game.state()->speed = 1;
    if (f.name == "lan-bridge-default") {
        std::erase_if(game.state()->worldSchedule->events, [](const auto &event) {
            return isStatelessPackEvent(event, "hacker-elite", "npc-dispatch");
        });
    }
    const auto scanner = t.launch("LAN_Scan", 6);
    const auto finish = [&](TaskHandle task) {
        for (unsigned i = 0; i < 80 && game.lanDiscovery(task) &&
               game.lanDiscovery(task)->phase != LanDiscoveryPhase::Finished; ++i) t.frame();
        require(game.lanDiscovery(task) && game.lanDiscovery(task)->phase == LanDiscoveryPhase::Finished,
                "Bridge discovery did not finish");
    };
    t.click("lanscan_title " + std::to_string(scanner.instance));
    finish(scanner);
    t.click("lanscan_close " + std::to_string(scanner.instance));
    const auto probe = t.launch("LAN_Probe", 6);
    t.click("hud_lanview");
    const auto clickNode = [&](unsigned id) { t.click("lansystem " + std::to_string(id)); };
    for (const auto id : {router, hub, first, terminal, bridge, second}) {
        t.click("lanprobe_border " + std::to_string(probe.instance));
        clickNode(id);
        require(game.lanDiscovery(probe) && game.lanDiscovery(probe)->phase == LanDiscoveryPhase::Targeted,
                "Bridge probe could not target node " + std::to_string(id));
        finish(probe);
        require(network().find(id)->visibility == 2, "Bridge probe missed its node");
        t.frame();
    }
    t.click("lanprobe_close " + std::to_string(probe.instance));
    t.frame();
    clickNode(hub);
    clickNode(first);
    t.desktop.draw();
    const auto bounds = t.button("lansystem " + std::to_string(bridge))->bounds;
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
        SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
    require(pixels && lanRelationshipMarker(*pixels, bounds.x, bounds.y + 10) && game.lanPath().back() == first,
            "Inspecting the bridge's lock did not mark its controller on the staged route");
    clickNode(bridge);
    const auto lockA = t.button("lansystem " + std::to_string(first));
    const auto lockB = t.button("lansystem " + std::to_string(second));
    require(lockA->caption == "Lock A" && lockB->caption == "Lock B" &&
            !lockEnabled(first) && lockEnabled(second) && game.currentLanNode()->id == router,
            "Bridge inspection did not show the ordered lock slots without operating them");
    t.desktop.draw();
    pixels.reset(SDL_RenderReadPixels(&renderer, nullptr));
    require(pixels && lanRelationshipMarker(*pixels, lockA->bounds.x, lockA->bounds.y + 10) &&
            lanRelationshipMarker(*pixels, lockB->bounds.x, lockB->bounds.y + 10),
            "Bridge inspection did not outline both lock slots");
    t.click("lan_connect");
    lanScenario(t, "lan_locks.lua", "bridge");
    require(game.currentLanNode()->id == bridge && !game.remoteIdentity(),
            "Bridge control required a remote identity or opened the wrong node");
    const auto before = *game.state();
    std::optional<SessionSecuritySnapshot> traceBeforeEnable;
    const auto connection = game.lanConnectionEpoch();
    if (f.name == "lan-bridge-default") {
        struct ActivePage final : HighSecurityPresentation { bool active() const noexcept override { return true; } };
        const auto page = std::make_shared<ActivePage>();
        auto stale = game.prepareLanLocks(page, true);
        require(game.stageLanPath(std::array{router, hub, first}), "Could not change the staged bridge path");
        rejects([&] { game.commitHighSecurity(stale); });
        require(game.state()->sameWorld(before) && game.currentLanNode()->id == bridge,
                "Stale bridge preparation published lock changes or reset the route");
        require(game.stageLanPath(std::array{router, hub, first, bridge}), "Could not restore the staged bridge path");

        const auto force = t.launch("LAN_Force", 6);
        const auto suffix = " " + std::to_string(force.instance);
        t.click("hud_lanview");
        t.click("lanforce_border" + suffix, 2);
        clickNode(first);
        finish(force);
        require(game.lanPursuit().phase == LanPursuitPhase::Alert && !game.security()->progress.tracing,
                "Forcing the approach lock did not wake the LAN administrator");
        t.click("lanforce_close" + suffix);
        t.click("lan_title");

        const auto alert = game.lanPursuit();
        require(alert.armedAt + alert.delay > f.now &&
                std::ranges::equal(game.lanPath(), std::array{router, hub, first, bridge}),
                "Forcing the lock changed the bridge approach or exhausted the alert");
        game.state()->date = game.state()->worldNextUpdate + 1;
        t.frame(true, alert.armedAt + alert.delay - f.now);
        require(game.lanPursuit().phase == LanPursuitPhase::Following && game.lanPursuit().administrator == router &&
                game.security() && game.security()->progress.tracing && game.security()->progress.cursor == 1,
                "LAN pursuit did not start a trace and reach the first relay");
        traceBeforeEnable = *game.security();
    }
    t.click("lan_enable_bridge");
    if (f.name == "lan-bridge-error") {
        require(t.desktop.takeError() && game.state()->sameWorld(before) && game.currentLanNode()->id == bridge,
                "Failing bridge provider changed the world or route");
        return;
    }
    require(t.desktop.messages().visible() && t.button("msgbox_title")->caption == "Success" && !lockEnabled(second),
            "Bridge confirmation or second lock missing");
    t.click("msgbox_close");
    if (f.name == "lan-bridge-custom") {
        require(!lockEnabled(first) && game.currentLanNode()->id == bridge,
                "Bridge replacement was overwritten by default rules");
        return;
    }
    require(lockEnabled(first) && game.currentLanNode()->id == router && game.lanPath().size() == 1 &&
            t.button("lan_title")->bounds.w > 0, "Bridge did not reset traversal after closing the first lock");
    const auto *trace = game.security();
    require(traceBeforeEnable && game.lanPursuit() == LanPursuit{} && game.state()->connected &&
            game.state()->route == before.route && game.lanConnectionEpoch() == connection && trace &&
            trace->progress == traceBeforeEnable->progress && trace->remaining == traceBeforeEnable->remaining,
            "Bridge reset did not clear LAN pursuit while preserving the active connection trace");
    auto stopTrace = game.prepareSecurity(SecurityEvent::EndTrace);
    game.commitSecurity(stopTrace);
    game.save(*f.shared->sessions, *f.shared->content);
    restoreOriginalApproach(t);
}

void lanStagedBridgeJourney(Fixture &f, SDL_Renderer &renderer, bool stageClosingLock) {
    auto &game = f.session;
    Tour t(f, renderer);
    t.dial("messagescreen_message");
    const auto route = game.state()->route;
    const auto epoch = game.lanConnectionEpoch();
    const auto locks = [&] {
        const auto &network = *game.state()->findComputer(f.address)->lanTopology;
        return std::array{network.find(0)->lock->enabled, network.find(2)->lock->enabled};
    };
    constexpr std::array approach{4u, 0u, 1u};
    t.click("hud_lanview");
    t.click("lansystem 0");
    t.click("lansystem 1");
    t.click("lan_connect");
    require(game.currentLanNode()->id == 1 && std::ranges::equal(game.lanPath(), approach),
            "Bridge approach differed from the staged-hop fixture");
    if (stageClosingLock) {
        t.click("hud_lanview");
        t.click("lansystem 2");
        t.click("lan_title");
        require(game.currentLanNode()->id == 1 && std::ranges::equal(game.lanPath(), std::array{4u, 0u, 1u, 2u}),
                "Staging the extra hop changed the active bridge or missed the lock");
    }

    t.click("lan_disable_bridge");
    require(t.desktop.messages().visible() && locks() == std::array{false, true} &&
                game.state()->connected && game.state()->route == route && game.lanConnectionEpoch() == epoch,
            "Disabling the bridge did not publish both lock states on the original connection");
    if (stageClosingLock)
        require(game.currentLanNode()->id == 4 && std::ranges::equal(game.lanPath(), std::array{4u}),
                "Closing a staged hop did not reset the LAN traversal");
    else
        require(game.currentLanNode()->id == 1 && std::ranges::equal(game.lanPath(), approach),
                "Closing an unstaged lock displaced the bridge page or path");
}

void lanSharedBridgeJourney(Fixture &f, SDL_Renderer &renderer, bool restore) {
    auto &game = f.session;
    const auto network = [&]() -> const LanTopology & { return *game.state()->findComputer(f.address)->lanTopology; };
    const auto router = network().entry().id;
    const auto hub = std::ranges::find(network().nodes, LanNodeKind::Hub, &LanNode::kind)->id;
    const auto &bridge = *std::ranges::find(network().nodes, LanNodeKind::IsolationBridge, &LanNode::kind);
    const auto bridgeId = bridge.id;
    const auto slots = bridge.isolationBridge->locks;
    const auto lock = slots[0].value();
    require(slots[1] == lock && network().find(lock)->lock == LanLock{false, true} && !game.currentLanNode(),
            "Shared bridge lock failed to reopen with both slot references and its auxiliary flag");

    Tour t(f, renderer);
    t.dial("messagescreen_message");
    t.click("hud_lanview");
    for (const auto node : {hub, lock, bridgeId})
        t.click("lansystem " + std::to_string(node));
    t.click("lan_connect");
    require(game.currentLanNode()->id == bridgeId && std::ranges::equal(game.lanPath(), std::array{router, hub, lock, bridgeId}),
            "Bridge approach omitted the lock shared by both slots");

    lanScenario(t, "lan_locks.lua", "bridge");
    const auto enable = t.button("lan_enable_bridge");
    const auto foreground = f.shared->assets->theme.color("DefaultText").rgb();
    const auto bridgeText = [&](SDL_Color color) {
        return color.r == foreground.r && color.g == foreground.g && color.b == foreground.b;
    };
    const auto ink = t.pixelCount(enable->bounds, bridgeText);
    require(ink > 0, "The fixture bridge did not draw its command");
    t.click("hud_lanview");
    {
        using enum ScriptKind;
        lanScenario(t, "lan_locks.lua", "bridge_captions", {
            {"shared_lock", {}, Integer, [&](auto) { return std::int64_t(lock); }},
            {"discovery", {Integer}, Nil, [&](auto args) -> ScriptValue {
                auto &hosts = game.state()->companyWorld->computers;
                auto &computer = *std::ranges::find(hosts, f.address, &SessionComputer::address);
                auto &nodes = computer.lanTopology->nodes;
                std::ranges::find(nodes, lock, &LanNode::id)->visibility = std::get<std::int64_t>(args[0]);
                t.frame(true, 0);
                return {};
            }},
        });
    }
    t.click("lan_title");

    const auto pageLess = std::ranges::find(network().nodes, LanNodeKind::FileServer, &LanNode::kind)->id;
    t.click("hud_lanview");
    t.click("lansystem " + std::to_string(pageLess));
    t.click("lan_connect");
    t.click("lan_title");
    require(game.currentLanNode()->id == pageLess, "The bridge hop did not reach the file server");
    const auto before = *game.state();
    lanScenario(t, "lan_locks.lua", "retained_bridge");
    require(t.pixelCount(t.button("lan_enable_bridge")->bounds, bridgeText) == ink, "Retained bridge command changed its rendering");
    require(!t.desktop.messages().visible() && !t.desktop.takeError() && game.state()->sameWorld(before) &&
                game.currentLanNode()->id == pageLess &&
                std::ranges::equal(game.lanPath(), std::array{router, hub, lock, bridgeId, pageLess}),
            "A retained bridge control changed the world or route");
    t.click("hud_lanview");
    t.click("lansystem " + std::to_string(bridgeId));
    t.click("lan_connect");

    const auto staged = *game.state();
    const auto lockBefore = network().find(lock)->lock;
    lanScenario(t, "lan_locks.lua", "bad_confirmation");
    require(game.state()->sameWorld(staged) && network().find(lock)->lock == lockBefore &&
                game.currentLanNode()->id == bridgeId &&
                std::ranges::equal(game.lanPath(), std::array{router, hub, lock, bridgeId}),
            "An invalid confirmation published a bridge lock change or reset");

    // Enable leaves the shared lock open. Disable leaves it closed after reopen.
    lanScenario(t, "lan_locks.lua", restore ? "disable_bridge" : "enable_bridge");
    require(t.desktop.messages().visible() && network().find(lock)->lock == LanLock{restore, true} &&
                game.currentLanNode()->id == router && std::ranges::equal(game.lanPath(), std::array{router}) &&
                t.button("lan_title")->bounds.w > 0, "Bridge did not apply the second write and reset the staged path");
    t.click("msgbox_close");
    game.save(*f.shared->sessions, *f.shared->content);
}

void generatedModemJourney(Fixture &f, SDL_Renderer &renderer, bool restore) {
    auto &game = f.session;
    const auto physical = [&] { return game.state()->findComputer(f.address); };
    const auto topology = [&]() -> const LanTopology & { return *physical()->lanTopology; };
    const auto found = std::ranges::find_if(game.state()->hosts, [&](const auto &host) {
        return host.lanDialUp && host.lanDialUp->computer == f.address;
    });
    require(found != game.state()->hosts.end(), "Generated modem has no dial-up location");
    const auto number = found->address;
    const auto modem = found->lanDialUp->node;
    require(game.state()->computerAt(number) == physical() && !game.state()->findComputer(number) &&
            !found->listed && found->targetable == false && !found->files, "Generated dial-up location owns independent authority");
    const auto bridge = std::ranges::find(topology().nodes, LanNodeKind::IsolationBridge, &LanNode::kind)->id;
    const auto slots = topology().find(bridge)->isolationBridge->locks;
    const auto first = slots[0].value(), second = slots[1].value();
    const auto locked = [&](unsigned id) { return topology().find(id)->lock->enabled; };
    require(!locked(first) && locked(second), "Generated modem layout started with the wrong locks");

    std::optional<std::uint32_t> heldCpuTime;
    Tour t(f, renderer, [&] { return heldCpuTime.value_or(f.now); });
    t.dial("messagescreen_message", number);
    t.frame(true, 1000);
    require(game.lanEntryNode()->id == modem && game.currentLanNode()->id == modem && !game.lanPasswordNode() &&
            !game.remoteIdentity() && t.button("messagescreen_message")->caption.find(number) != std::string::npos,
            "Direct dial-up did not open the generated modem as a guest");
    const auto &connection = physical()->logs->entries().back();
    const auto &relay = game.state()->findComputer(Test::companyPublic)->logs->entries().back();
    require(connection.visible && connection.visible == connection.original && connection.visible->type == 2 &&
            relay.visible && relay.visible == relay.original && relay.visible->data[0] == number,
            "Generated alias changed the physical destination or the raw relay log");
    if (restore) return;

    game.state()->speed = 1;
    const auto finishDiscovery = [&](TaskHandle task) {
        for (unsigned i = 0; i < 80 && game.lanDiscovery(task) &&
               game.lanDiscovery(task)->phase != LanDiscoveryPhase::Finished; ++i) t.frame();
        require(game.lanDiscovery(task) && game.lanDiscovery(task)->phase == LanDiscoveryPhase::Finished,
                "Generated modem discovery task did not finish");
    };
    const auto scanner = t.launch("LAN_Scan", 6);
    t.click("lanscan_title " + std::to_string(scanner.instance));
    finishDiscovery(scanner);
    if (f.name == "lan-generated-modem") {
        const auto discovered = topology();
        const auto dialFromCurrent = [&](const std::string &endpoint) {
            t.click("worldmap_connect");
            t.frames(10);
            require(!game.state()->connected, "Could not disconnect before changing the dialled endpoint");
            t.dial("messagescreen_message", endpoint);
            require(game.state()->connected && game.state()->route.back() == endpoint && topology() == discovered,
                    "Changing the dialled endpoint lost the physical LAN's discoveries");
            game.state()->speed = 1;
        };
        dialFromCurrent(f.address);
        require(game.lanDiscovery(scanner) && game.lanDiscovery(scanner)->phase == LanDiscoveryPhase::Finished,
                "A finished scan retired on changing to the router address");

        const auto redialProbe = t.launch("LAN_Probe", 6);
        const auto suffix = " " + std::to_string(redialProbe.instance);
        t.click("hud_lanview");
        t.click("lanprobe_border" + suffix);
        t.click("lansystem " + std::to_string(topology().entry().id));
        t.click("lanscan_title " + std::to_string(scanner.instance));
        for (unsigned i = 0; i < 8 && game.lanDiscovery(scanner) && !game.lanDiscovery(scanner)->completed; ++i) t.frame();
        const auto *work = game.lanDiscovery(scanner);
        require(work && work->phase == LanDiscoveryPhase::Scanning && work->completed > 0 && work->completed < work->required,
                "The finished scan did not start new work at the router address");
        const auto *probeWork = game.lanDiscovery(redialProbe);
        require(probeWork && probeWork->phase == LanDiscoveryPhase::Scanning && probeWork->completed == 0,
                "Probe did not enter identification before the redial");
        heldCpuTime = f.now;
        dialFromCurrent(number);
        probeWork = game.lanDiscovery(redialProbe);
        require(game.lanDiscovery(scanner) && probeWork && probeWork->phase == LanDiscoveryPhase::Scanning &&
                probeWork->completed == 0, "Redial did not hold both tasks between dispatches");
        heldCpuTime.reset();
        t.frame();
        require(!game.lanDiscovery(scanner), "A scan in progress survived a change to the same LAN's modem");
        // Removing Scan shifts Probe into the slot the scheduler just visited.
        t.frame();
        require(game.lanDiscovery(redialProbe) && game.lanDiscovery(redialProbe)->phase == LanDiscoveryPhase::ScanningLinks,
                "Probe did not resume on the original LAN through its modem");
        t.click("lanprobe_close" + suffix);
    } else {
        t.click("lanscan_close " + std::to_string(scanner.instance));
    }
    const auto probe = t.launch("LAN_Probe", 6);
    t.click("hud_lanview");
    const auto clickNode = [&](unsigned id) { t.click("lansystem " + std::to_string(id)); };
    for (const auto id : {modem, bridge, second}) {
        t.click("lanprobe_border " + std::to_string(probe.instance));
        clickNode(id);
        require(game.lanDiscovery(probe) && game.lanDiscovery(probe)->phase == LanDiscoveryPhase::Targeted,
                "Probe could not target node " + std::to_string(id));
        finishDiscovery(probe);
        t.frame();
    }
    t.click("lanprobe_close " + std::to_string(probe.instance));
    t.frame();
    clickNode(bridge);
    t.click("lan_connect");
    require(game.currentLanNode()->id == bridge, "Generated modem route did not reach the bridge");
    t.click("lan_enable_bridge");
    require(game.currentLanNode()->id == bridge && locked(first) && !locked(second), "Bridge did not open its alternate lock");
    t.click("msgbox_close");
    t.click("hud_lanview");
    clickNode(second);
    require(game.lanPath().back() == second, "Could not stage the alternate lock from the bridge");
    t.click("lan_title");
    const bool deferred = f.name == "lan-generated-modem-deferred";
    const bool brokenLayout = f.name == "lan-generated-modem-error";
    if (deferred || brokenLayout) {
        const auto before = *game.state();
        const auto access = game.remoteAccessEpoch();
        lanScenario(t, "lan_modem.lua", deferred ? "reset_rule_error" : "reset_layout_error");
        require(game.state()->sameWorld(before) && game.remoteAccessEpoch() == access &&
                game.currentLanNode()->id == bridge && game.lanPath().back() == second,
                "Rejected manual Reset published world, access or route changes");
    }
    if (deferred) {
        lanScenario(t, "lan_modem.lua", "defer_reset");
        const auto before = *game.state();
        const auto access = game.remoteAccessEpoch();
        lanScenario(t, "lan_modem.lua", "reset_opening_rollback");
        require(game.state()->sameWorld(before) && game.remoteAccessEpoch() == access &&
                    locked(first) && !locked(second),
                "Rejected map opening committed a reset or bridge lock changes");
    }
    if (!brokenLayout) {
        const auto range = game.lanPath();
        const std::vector staged(range.begin(), range.end());
        lanScenario(t, "lan_modem.lua", "manual_reset");
        require(locked(first) && !locked(second) && game.currentLanNode()->id == modem &&
                game.lanPath().size() == 1 && game.lanPasswordNode() &&
                bool(t.desktop.buttons().get("passwordscreen_password")) != deferred,
                "Manual Reset did not publish the selected modem entry over the same locks");

        for (const auto id : staged | std::views::drop(1)) clickNode(id);
        clickNode(bridge);
        t.click("lan_connect");
        t.click("hud_lanview");
        clickNode(second);
        t.click("lan_title");
        require(game.currentLanNode()->id == bridge && game.lanPath().back() == second,
                "Could not restore the staged bridge from the manual Reset");
    }
    const auto before = *game.state();
    t.click(deferred ? "fixture_open_locks" : "lan_disable_bridge");
    if (brokenLayout) {
        require(t.desktop.takeError() && game.state()->sameWorld(before) && game.currentLanNode()->id == bridge &&
                game.lanPath().back() == second && t.button("lan_disable_bridge")->bounds.w > 0 &&
                !t.desktop.buttons().get("passwordscreen_password"), "Failed modem page preflight published bridge changes");
        return;
    }
    require(!locked(first) && locked(second) && game.currentLanNode()->id == modem && game.lanPath().size() == 1 &&
            t.desktop.messages().visible() && t.button("lan_title")->bounds.w > 0 &&
            bool(t.desktop.buttons().get("passwordscreen_password")) != deferred && game.passwordScreenKey() == number &&
            game.passwordScreenChallenge()->difficulty == 200 && !game.remoteIdentity(),
            "Bridge reset did not publish the guarded modem entry");
    if (deferred) lanScenario(t, "lan_modem.lua", "reset_inspects_lock");
    t.click("msgbox_close");
    t.click("hud_lanview");
    if (deferred) lanScenario(t, "lan_modem.lua", "open_deferred");
    lanScenario(t, "lan_modem.lua", "guarded");
    t.button("passwordscreen_password")->caption = topology().find(modem)->passwordChallenge->password;
    t.frames(4);
    require(game.remoteIdentity() && !game.remotePrincipal() && !game.lanPasswordNode(),
            "Reset did not accept a modem-scoped password");
    if (deferred) lanScenario(t, "lan_modem.lua", "restore_status");
    t.frame(true, 2000);
    require(t.button("messagescreen_message")->caption.find(number) != std::string::npos,
            "Generated modem password did not return to its own status");
    const auto &accepted = physical()->logs->entries().back();
    require(accepted.visible && accepted.visible == accepted.original && accepted.visible->data[0] == "Password authentication accepted",
            "Generated modem logged authentication outside the owning computer");
    game.save(*f.shared->sessions, *f.shared->content);
}

void lanProbeRedialJourney(Fixture &f, SDL_Renderer &renderer) {
    auto &game = f.session;
    const auto lan = [&](std::string_view address) -> LanTopology & {
        auto &computers = game.state()->companyWorld->computers;
        return *std::ranges::find(computers, address, &SessionComputer::address)->lanTopology;
    };
    const bool publicServer = f.name == "lan-probe-redial-public";
    const bool legacy = f.name == "lan-probe-redial-legacy";
    const bool custom = f.name == "lan-probe-redial-custom";
    std::optional<std::uint32_t> heldCpuTime;
    Tour t(f, renderer, [&] { return heldCpuTime.value_or(f.now); });
    t.dial("messagescreen_maintitle");
    t.click("hud_lanview");
    const auto tool = t.launch("LAN_Probe", 6);
    const auto work = [&] { return game.lanDiscovery(tool); };
    t.click("lansystem 7");
    game.state()->speed = 1;
    t.frames(7);
    require(work() && work()->phase == LanDiscoveryPhase::Scanning && work()->completed == 60 &&
            lan(f.address).find(7)->visibility == 1, "Probe did not reach partial identification on its target LAN");

    heldCpuTime = f.now;
    t.click("worldmap_connect");
    t.frames(10);
    require(!game.state()->connected, "Could not disconnect before the next dial");
    t.dial("messagescreen_maintitle", publicServer ? Test::companyPublic : secondTestLan);
    require(work() && work()->phase == LanDiscoveryPhase::Scanning && work()->completed == 60,
            "The redial did not hold Probe between work ticks");
    heldCpuTime.reset();
    game.state()->speed = 1;
    t.frame();
    if (legacy) {
        require(!work() && lan(f.address).find(7)->visibility == 1,
                "A v1 Probe provider did not keep its same-LAN scope");
        return;
    }
    require(work() && work()->phase == LanDiscoveryPhase::ScanningLinks && work()->completed == 0 &&
            lan(f.address).find(7)->visibility == 2 && lan(secondTestLan).find(7)->visibility == 1,
            "Probe did not identify only the captured node after redial");
    t.frames(5);
    require(work()->completed == 50 && lan(f.address).links.back().visibility == 0 &&
            lan(f.address).find(15)->visibility == 0, "Probe revealed a wire before the live monitor admitted the slot");

    if (publicServer) {
        t.frames(5);
        require(work()->phase == LanDiscoveryPhase::Finished && lan(f.address).links.back().visibility == 0 &&
                lan(f.address).find(15)->visibility == 0, "Probe revealed a wire with the monitor inactive");
    } else {
        lan(secondTestLan).find(7)->visibility = 2;
        t.frame();
        if (custom) {
            require(work()->completed == 60 && lan(f.address).links.back().visibility == 0,
                    "The replacement Probe revealed the wire before its selected work limit");
            t.frames(2);
            require(work()->phase == LanDiscoveryPhase::Finished && work()->completed == 80,
                    "The replacement Probe did not use its own link work requirement");
        }
        require(lan(f.address).links.back().visibility == 3 &&
                lan(f.address).find(15)->visibility == 1, "Live access did not reveal the captured wire and neighbor");
        require(lan(secondTestLan).links.back().visibility == 1 && lan(secondTestLan).find(15)->visibility == 0,
                "Probe wrote discoveries to the newly connected LAN");
    }
}

void lanSpoofRedialJourney(Fixture &f, SDL_Renderer &renderer) {
    auto &game = f.session;
    const bool publicServer = f.name == "lan-spoof-public-redial";
    const bool replacement = f.name.starts_with("lan-spoof-work-");
    const bool badWork = f.name == "lan-spoof-work-error";
    std::optional<std::uint32_t> heldCpuTime;
    Tour t(f, renderer, [&] { return heldCpuTime.value_or(f.now); });
    t.dial("messagescreen_maintitle");
    t.click("hud_lanview");
    const auto tool = t.launch("LAN_Spoof", 6);
    const auto work = [&] { return game.lanDiscovery(tool); };
    const auto checkWork = [&](std::string_view phase) {
        using namespace Test::Scenario;
        lanScenario(t, "lan_spoof_work.lua", phase, {
            {"phase", {}, String, [&](Args) { return work() ? lanDiscoveryPhaseId(work()->phase) : std::string{}; }},
            {"completed", {}, Integer, [&](Args) { return work() ? std::int64_t(work()->completed) : -1; }},
            {"replacement", {}, Boolean, [&](Args) { return replacement; }},
        });
    };
    t.click("lansystem 7");
    game.state()->speed = 1;
    t.frames(7);
    checkWork("partial");

    const auto disconnect = [&] {
        t.click("worldmap_connect");
        t.frames(10);
        require(!game.state()->connected, "Could not disconnect before the next dial");
    };
    const auto redial = [&](std::string_view endpoint) {
        heldCpuTime = f.now;
        disconnect();
        t.dial("messagescreen_maintitle", endpoint);
        heldCpuTime.reset();
    };
    const auto inspectGuard = [&](std::uint32_t expectedTail) {
        t.click("hud_lanview");
        t.click("lansystem 7");
        t.click("lansystem 15");
        require(game.lanPath().back() == expectedTail, "The guard used the wrong spoof identity");
    };
    redial(publicServer ? Test::companyPublic : secondTestLan);
    checkWork("partial");
    if (publicServer) require(game.lanPath().empty(), "The public-server dial opened a LAN");
    else {
        inspectGuard(7);
        t.click("lan_title");
    }
    game.state()->speed = 1;
    if (badWork) {
        t.frame(false);
        const auto error = t.desktop.takeError();
        require(error && error->find("Invalid LAN Spoof work result") != std::string::npos && !work(),
                "Spoof accepted a replacement counter above the CPU budget");
        t.pressReturn();
        inspectGuard(7);
        return;
    }
    t.frame();
    checkWork("finished");
    if (!publicServer) {
        inspectGuard(15);
        t.click("lan_title");
    }
    redial(secondTestLan);
    game.state()->speed = 1;
    t.frame();
    checkWork("finished");
    inspectGuard(7);
    disconnect();
    require(!work(), "Spoof retained its finished strip on a disconnected work tick");
}

void lanHopJourney(Fixture &f, SDL_Renderer &renderer) {
    Tour t(f, renderer);
    t.dial("messagescreen_message");
    const auto entry = std::string_view(f.name).substr(std::string_view("lan-hop-").size());
    lanScenario(t, "lan_hop.lua", entry);
}

void generatedSubnetJourney(Fixture &f, SDL_Renderer &renderer) {
    auto &game = f.session;
    const auto network = [&]() -> const LanTopology & { return *game.state()->findComputer(f.address)->lanTopology; };
    const auto router = network().entry().id;
    const auto hub = network().links[network().links.size() - 2].to;
    const auto guarded = network().links.back().from;
    const auto subnets = network().find(guarded)->validSubnets;
    require(subnets.size() == 3 && !network().find(guarded)->visibility, "Generated subnet was missing or discovered");
    Tour t(f, renderer);
    t.dial("messagescreen_message");
    game.state()->speed = 1;
    const auto finish = [&](TaskHandle task) {
        for (unsigned i = 0; i < 80 && game.lanDiscovery(task) &&
               game.lanDiscovery(task)->phase != LanDiscoveryPhase::Finished &&
               game.lanDiscovery(task)->phase != LanDiscoveryPhase::Failed; ++i) t.frame();
        require(game.lanDiscovery(task) && (game.lanDiscovery(task)->phase == LanDiscoveryPhase::Finished ||
                game.lanDiscovery(task)->phase == LanDiscoveryPhase::Failed), "LAN task did not finish");
    };
    const auto scanner = t.launch("LAN_Scan", 6);
    t.click("lanscan_title " + std::to_string(scanner.instance));
    finish(scanner);
    t.click("lanscan_close " + std::to_string(scanner.instance));
    t.click("hud_lanview");
    const auto clickNode = [&](unsigned id) { t.click("lansystem " + std::to_string(id)); };
    const auto offerTarget = [&](TaskHandle task, std::string_view prefix, unsigned id) {
        t.click(std::string(prefix) + "_border " + std::to_string(task.instance));
        clickNode(id);
    };
    const auto target = [&](TaskHandle task, std::string_view prefix, unsigned id) {
        offerTarget(task, prefix, id);
        require(game.lanDiscovery(task) && game.lanDiscovery(task)->phase == LanDiscoveryPhase::Targeted,
                "LAN tool failed to target node " + std::to_string(id));
        finish(task);
    };
    auto probe = t.launch("LAN_Probe", 6);
    for (const auto id : {router, hub, guarded}) {
        target(probe, "lanprobe", id);
        t.frame();
    }
    require(network().find(guarded)->visibility == 2 && network().links.back().visibility == 0,
            "Probe found protected outgoing links without an allowed subnet");
    t.click("lanprobe_close " + std::to_string(probe.instance));
    t.frame();
    clickNode(hub);
    clickNode(guarded);
    require(game.lanPath().back() == hub, "Protected terminal accepted an unspoofed route");
    require(t.button("lan_node_preview")->caption == "Terminal (allowed subnets are underlined)",
            "The subnet preview did not explain the markers");
    const auto checkSubnets = [&](bool marked) {
        t.desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
            SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
        require(bool(pixels), "Could not read subnet markers");
        const auto hasUnderline = [&](unsigned id) {
            const auto bounds = t.button("lansystem " + std::to_string(id))->bounds;
            SDL_Color color{};
            require(bounds.w > 0 && SDL_ReadSurfacePixel(pixels.get(), bounds.x + 6, bounds.y + bounds.h - 4,
                &color.r, &color.g, &color.b, nullptr), "Could not read subnet marker pixel");
            return color.r == 101 && color.g == 200 && color.b == 241;
        };
        for (const auto id : subnets)
            require(hasUnderline(id) == marked, "Subnet marker did not follow the inspected terminal");
        require(!hasUnderline(router), "Subnet preview marked the unrelated router");
    };
    checkSubnets(true);
    clickNode(hub);
    checkSubnets(false);

    const auto spoof = t.launch("LAN_Spoof", 6);
    if (f.name == "lan-generated-subnet-refused") {
        target(spoof, "lanspoof", subnets[1]);
        require(game.lanDiscovery(spoof)->phase == LanDiscoveryPhase::Failed &&
                game.lanDiscovery(spoof)->completed == 113, "Replacement spoof duration or refusal was ignored");
        offerTarget(spoof, "lanspoof", subnets[2]);
        t.frames(15);
        require(game.lanDiscovery(spoof)->phase == LanDiscoveryPhase::Failed &&
                game.lanDiscovery(spoof)->completed == 0, "Failed Spoof began new work");
        t.click("lanspoof_close " + std::to_string(spoof.instance));
        t.frame();
        t.click("lan_back");
        clickNode(guarded);
        require(game.lanPath().back() == hub, "Refused spoof admitted the protected route");
        return;
    }
    target(spoof, "lanspoof", router);
    require(game.lanDiscovery(spoof)->phase == LanDiscoveryPhase::Finished &&
            game.lanDiscovery(spoof)->completed == 70, "Default spoof did not finish at 70 units");
    clickNode(guarded);
    require(game.lanPath().back() == hub, "An unrelated spoof admitted the protected route");
    const auto display = t.button("lanspoof_progress " + std::to_string(spoof.instance));
    const auto caption = display->caption;
    offerTarget(spoof, "lanspoof", subnets[1]);
    t.frames(9);
    require(game.lanDiscovery(spoof)->phase == LanDiscoveryPhase::Finished &&
            game.lanDiscovery(spoof)->completed == 0 && display->caption == caption && display->bounds.w == 120,
            "Retargeting finished Spoof changed its result");
    t.click("lan_back");
    require(game.lanPath().back() == hub, "Retargeting did not leave a route back to the hub");
    clickNode(guarded);
    require(game.lanPath().back() == hub, "Retargeting finished Spoof admitted the protected route");
    t.click("lanspoof_close " + std::to_string(spoof.instance));
    t.frame();
    const auto nextSpoof = t.launch("LAN_Spoof", 6);
    target(nextSpoof, "lanspoof", subnets[1]);
    require(game.lanDiscovery(nextSpoof)->phase == LanDiscoveryPhase::Finished, "Allowed subnet impersonation failed");
    t.click("lanspoof_close " + std::to_string(nextSpoof.instance));
    t.frame();
    t.click("lan_back");

    // Give the probe work on both sides of the subnet reset before it can discover the outgoing wire.
    auto &topology = *std::ranges::find(game.state()->companyWorld->computers, f.address,
                                        &SessionComputer::address)->lanTopology;
    auto &wire = topology.links.back();
    require(wire.from == guarded && wire.probe, "The guarded fixture lacks its outgoing probeable wire");
    wire.visibility = 1;
    wire.probe->threshold = 512;
    const auto neighbor = wire.to;
    topology.find(neighbor)->visibility = 0;
    const auto epoch = game.lanConnectionEpoch();
    const auto active = t.launch("LAN_Probe", 6);
    offerTarget(active, "lanprobe", guarded);
    require(game.lanPath().back() == guarded, "The allowed spoof did not admit the protected hop");
    const auto expectWork = [&](int work, LanDiscoveryPhase phase) {
        for (unsigned i = 0; i < 80; ++i) {
            const auto *progress = game.lanDiscovery(active);
            if (!progress || (progress->phase == phase && progress->completed >= work)) break;
            t.frame();
        }
        const auto *progress = game.lanDiscovery(active);
        require(progress && progress->phase == phase && progress->completed == work &&
                    network().links.back().visibility == 1 && network().find(neighbor)->visibility == 0,
                "Reset lost Probe work or admitted a protected discovery");
    };
    expectWork(20, LanDiscoveryPhase::ScanningLinks);
    t.click("lan_cancel");
    const auto *afterReset = game.lanDiscovery(active);
    require(game.lanConnectionEpoch() == epoch && game.currentLanNode()->id == router &&
                game.lanPath().size() == 1 && afterReset && afterReset->completed == 20,
            "Reset replaced the physical connection or reset the active Probe");
    expectWork(50, LanDiscoveryPhase::ScanningLinks);
    expectWork(100, LanDiscoveryPhase::Finished);
    t.click("lanprobe_close " + std::to_string(active.instance));
    t.frame();

    clickNode(hub);
    const auto restoredSpoof = t.launch("LAN_Spoof", 6);
    target(restoredSpoof, "lanspoof", subnets[1]);
    t.click("lanspoof_close " + std::to_string(restoredSpoof.instance));
    t.frame();
    t.click("lan_back");
    probe = t.launch("LAN_Probe", 6);
    target(probe, "lanprobe", guarded);
    require(game.lanPath().back() == guarded && network().links.back().visibility == 3 &&
                network().find(neighbor)->visibility == 1,
            "Restoring the spoof did not admit traversal and reveal the outgoing link");
    t.click("lanprobe_close " + std::to_string(probe.instance));
    t.frame();
    const auto replacement = t.launch("LAN_Spoof", 6);
    target(replacement, "lanspoof", router);
    require(game.lanDiscovery(replacement)->phase == LanDiscoveryPhase::Finished && game.lanPath().back() == guarded,
            "Replacing the spoof removed a staged protected hop");
    t.click("lanspoof_close " + std::to_string(replacement.instance));
    t.frame();
    clickNode(guarded);
    t.click("lan_connect");
    require(game.lanPasswordNode() && game.lanPasswordNode()->id == guarded && !game.remoteIdentity(),
            "The staged hop lost its entry or skipped the protected terminal's password");
    t.click("hud_lanview");
    t.click("lan_back");
    t.click("lan_title");
    t.click("hud_lanview");
    require(game.currentLanNode()->id == guarded && game.lanPath().back() == hub,
            "Reopening LAN View restaged a hop with an unmatched subnet");
    const auto allowedAgain = t.launch("LAN_Spoof", 6);
    target(allowedAgain, "lanspoof", subnets[1]);
    require(game.lanDiscovery(allowedAgain)->phase == LanDiscoveryPhase::Finished, "Could not restore the allowed spoof before Reset");
    t.click("lanspoof_close " + std::to_string(allowedAgain.instance));
    t.frame();
    require(game.lanPath().back() == subnets[1], "Selecting the subnet did not stage its hop");
    t.click("lan_back");
    t.click("lan_title");
    t.click("hud_lanview");
    require(game.currentLanNode()->id == guarded && game.lanPath().back() == guarded,
            "Reopening LAN View missed the active hop after restoring its allowed subnet");
    t.click("lan_cancel");
    clickNode(hub);
    clickNode(guarded);
    require(game.currentLanNode()->id == router && game.lanPath().back() == hub &&
            network().links.back().visibility == 3, "Reset retained the spoof or discarded discovered links");
}

void terminalJourney(Fixture &f, SDL_Renderer &renderer, bool restore) {
    auto &game = f.session;
    const auto *computer = game.state()->findComputer(f.address);
    require(computer->lanTopology->find(24)->passwordChallenge ==
            SessionPasswordChallenge{"fixture-terminal-password", 75} && !game.lanPasswordNode(),
            "Saved terminal challenge missing or incorrectly active");
    Tour t(f, renderer);
    t.dial("messagescreen_message");
    game.state()->speed = 1;
    const auto capture = [&](const char *name) {
        const auto *directory = std::getenv("HE_LAN_TERMINAL_CAPTURE");
        if (!directory || restore) return;
        t.desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer, nullptr),
            SDL_DestroySurface);
        require(pixels && SDL_SaveBMP(pixels.get(), (fs::path(directory) / name).string().c_str()), "Terminal capture failed");
    };
    const auto enter = [&](unsigned id) {
        t.click("hud_lanview");
        if (game.currentLanNode()->id == 3) t.click("lansystem 7");
        else {
            if (game.currentLanNode()->id == 26) t.click("lan_back");
            t.click("lan_back");
        }
        t.click("lansystem " + std::to_string(id));
        require(game.lanPath().back() == id, "Terminal did not become the staged path tail");
        t.click("lan_connect");
        require(game.lanPasswordNode() && game.lanPasswordNode()->id == id &&
                !game.remoteIdentity() && !t.desktop.buttons().get("passwordscreen_password") &&
                t.button("lan_terminal_ok")->bounds.w > 0 && t.button("messagescreen_message")->caption.empty(),
                "Terminal entry skipped its welcome, reveal or Guest authority");
        if (id == 24) {
            t.frames(10);
            const auto midway = t.button("messagescreen_message")->caption;
            t.frames(10);
            const auto full = t.button("messagescreen_message")->caption;
            require(!midway.empty() && full.starts_with(midway) && full.size() > midway.size() &&
                    full.find("Dispatch closes at midnight.") == std::string::npos,
                    "Terminal welcome did not reveal over two seconds or displayed the protected note");
            capture("terminal-entry.bmp");
            t.click("lan_terminal_ok");
        } else {
            if (!restore) {
                t.click("hud_lanview");
                t.click("lansystem 26");
                t.click("lan_connect");
                t.click("lan_title");
                require(game.currentLanNode()->id == 26 && t.button("lan_terminal_ok")->bounds.w > 0 &&
                            !t.desktop.buttons().get("passwordscreen_password"),
                        "The terminal welcome lost OK across the hop");
            }
            SDL_Event enter{};
            enter.type = SDL_EVENT_KEY_DOWN;
            enter.key.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
            enter.key.key = SDLK_RETURN;
            t.desktop.event(enter, ++f.now);
        }
        require(t.button("passwordscreen_maintitle")->caption == "LAN Terminal",
                "Terminal acknowledgement did not open its PasswordScreen");
    };
    enter(24);
    const auto first = t.button("passwordscreen_password");
    const auto task = t.launch("Password_Breaker", 4);
    t.click("passwordbreaker " + std::to_string(task.instance));
    t.click("passwordscreen_password");
    const auto *breaker = game.passwordBreaker(task);
    require(breaker && breaker->targeted && breaker->progress.nominal == 75 && game.passwordScreenKey() == f.address,
            "Terminal target did not use its native password difficulty or physical code address");
    const auto physicalEpoch = game.lanConnectionEpoch();
    if (restore) {
        t.click("hud_lanview");
        t.click("lansystem 26");
        t.click("lan_connect");
        t.click("lan_title");
        require(game.currentLanNode()->id == 26 && game.lanPasswordNode() && game.lanPasswordNode()->id == 24 &&
                    game.passwordScreenKey() == f.address && t.desktop.buttons().contains(first) && !game.remoteIdentity(),
                "The page-less hop lost the open terminal challenge");
    }
    first->caption = "another-terminal-password";
    t.frames(2);
    require(t.desktop.buttons().contains(first) && !game.remoteIdentity(),
            "Another terminal's password opened this terminal");
    if (restore) require(game.passwordBreaker(task), "The terminal hop lost its Password Breaker target");
    first->caption = "fixture-terminal-password";
    t.frames(4);
    const auto *identity = game.remoteIdentity();
    require(identity && identity->name == "Admin" && identity->security == 1 && !game.lanPasswordNode() &&
            !game.permitsRemote(RemoteOperation::ListFiles) && !t.desktop.buttons().contains(first) &&
            t.button("messagescreen_subtitle")->caption == "Access granted",
            "Terminal password did not return to its scoped success screen");
    t.frames(20);
    require(t.button("messagescreen_message")->caption.ends_with("Dispatch closes at midnight."),
            "Authenticated terminal did not display its authored note");
    if (restore) require(game.lanConnectionEpoch() == physicalEpoch && game.currentLanNode()->id == 26 &&
                             std::ranges::equal(game.lanPath(), std::array{3u, 7u, 24u, 26u}),
                         "The retained terminal login changed traversal");
    capture("terminal-accepted.bmp");
    const auto log = game.state()->findComputer(f.address)->logs->entries().back();
    require(log.visible && log.visible == log.original && log.visible->data[0] == "Password authentication accepted",
            "Terminal acceptance did not append the paired physical log");
    enter(25);
    t.click("hud_lanview");
    t.click("lan_cancel");
    require(game.currentLanNode()->id == 3 && !game.lanPasswordNode() && !game.remoteIdentity() &&
            !t.desktop.buttons().get("passwordscreen_password") && game.state()->route.back() == f.address,
            "Reset retained a terminal challenge, authority or changed the external route");
    t.click("worldmap_connect");
    t.frames(10);
    require(!game.state()->connected && !game.lanPasswordNode(), "Disconnect retained terminal state");
    if (!restore) game.save(*f.shared->sessions, *f.shared->content);
}

void entryGuards(Fixture &f) {
    auto &game=f.session;const auto before=f.record();
    auto direct=game.prepareMainframeConnection({"127.0.0.1",f.address},*f.shared->content);
    require(direct.outcome()==ConnectionOutcome::Private&&f.record()==before,"Private direct connection was admitted or published early");
    auto pending=game.prepareMainframeConnection({"127.0.0.1",Test::companyPublic,f.address},*f.shared->content);
    require(pending.connected()&&pending.state()&&f.record()==before,"Parent entry published before preflight");
    ++game.state()->account.balance;rejects([&]{game.commitConnection(pending);});--game.state()->account.balance;
    require(f.record()==before&&!game.remoteIdentity(),"Stale parent entry changed world");
    auto accepted=game.prepareMainframeConnection({"127.0.0.1",Test::companyPublic,f.address},*f.shared->content);game.commitConnection(accepted);
    require(game.security()->progress.tracing && !game.remoteIdentity() &&
                f.level(SecurityChallengeKind::Voice) == 10,
            "Entry lost the physical trace or captured partial requirements");
    rejects([&]{game.commitConnection(accepted);});
}
void unknownRequirements(Fixture &f) {
    const auto before=f.record();
    rejects([&]{f.session.prepareMainframeConnection({"127.0.0.1",Test::companyPublic,f.address},*f.shared->content);});
    require(f.record()==before,"Unknown requirements changed during entry");
    auto connection=f.session.prepareConnection({"127.0.0.1",Test::companyPublic,f.address},true,*f.shared->content);
    f.session.commitConnection(connection);
    const auto *account=f.session.state()->findComputer(f.address)->records.first("Name","admin");
    rejects([&]{f.session.prepareAuthentication("admin",*account->field("Password"));});
    require(!f.session.remotePrincipal(),"Unknown parent facts granted account authority");
}
void failure(Fixture &f,SDL_Renderer &renderer) {
    Tour t(f,renderer);
    if(f.name=="bad-entry"||f.name=="review-error") {
        f.session.state()->speed=1;f.session.state()->route={"127.0.0.1",Test::companyPublic,f.address};auto before=*f.session.state();
        const auto old=t.button("linksscreen_link 0");t.click("worldmap_smallmap");t.click("worldmap_connect");bool failed=false;
        for(unsigned i=0;i<100&&!failed;++i){t.frame(false);failed=t.desktop.takeError().has_value();}
        before.date=f.session.state()->date;before.worldNextUpdate=f.session.state()->worldNextUpdate;
        require(failed&&f.session.state()->sameWorld(before)&&!f.session.remoteIdentity()&&t.desktop.buttons().contains(old)&&!t.desktop.buttons().get("highsecurity_proceed"),"Failed entry published route/logs/trace or replaced controls");
    } else {
        t.connect();const auto before=f.record();const auto old=t.button("highsecurity_proceed");t.click("highsecurity_proceed");
        require(t.desktop.takeError().has_value()&&f.record()==before&&!f.session.remotePrincipal()&&t.desktop.buttons().contains(old),"Failed final menu changed requirements, score or authority");
    }
}
} // namespace
int main(int argc,char **argv) {
    try {
        if(argc!=6)return 2;
        require(SDL_Init(SDL_INIT_VIDEO),"SDL initialization failed");struct Quit{~Quit(){SDL_Quit();}}quit;
        std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Mainframe",1024,768,SDL_WINDOW_HIDDEN),SDL_DestroyWindow);
        require(bool(window),"Window missing");std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
        require(bool(renderer),"Renderer missing");const bool restore=std::string_view(argv[5])=="restore";
        const std::string_view mode = argv[5];
        if (mode.starts_with("agent-directory")) {
            const bool resuming = mode == "agent-directory-restore";
            Fixture f(argv[3], argv[1], argv[2], argv[4], resuming ? "agent-directory" : std::string(mode), resuming);
            agentDirectoryJourney(f, *renderer, resuming);
            return 0;
        }
        if (mode.starts_with("lan-force")) {
            const bool resuming = mode == "lan-force-restore";
            Fixture f(argv[3], argv[1], argv[2], argv[4], resuming ? "lan-force" : std::string(mode), resuming);
            if (mode.ends_with("-redial")) lanForceRedialJourney(f, *renderer);
            else lanForceJourney(f, *renderer, resuming);
            return 0;
        }
        if (mode.starts_with("lan-status-nodes")) {
            const bool resuming = mode == "lan-status-nodes-restore";
            Fixture f(argv[3], argv[1], argv[2], argv[4], "lan-status-nodes", resuming);
            lanStatusNodesJourney(f, *renderer, resuming);
            return 0;
        }
        if (mode.starts_with("lan-log-server")) {
            const bool resuming = mode == "lan-log-server-restore";
            Fixture f(argv[3], argv[1], argv[2], argv[4], resuming ? "lan-log-server" : std::string(mode), resuming);
            lanLogServerJourney(f, *renderer, resuming);
            return 0;
        }
        const bool allGuardsOpen = mode == "lan-main-server-guard-open-restore";
        if (mode == "lan-main-server-guard" || mode == "lan-main-server-guard-restore" || allGuardsOpen) {
            const bool resuming = mode != "lan-main-server-guard";
            Fixture f(argv[3], argv[1], argv[2], argv[4], "lan-main-server-guard", resuming);
            if (resuming) guardedMainServerResume(f, *renderer, allGuardsOpen);
            else guardedMainServerJourney(f, *renderer);
            return 0;
        }
        if (std::ranges::find(researchMissions, mode, &ResearchMission::mode) != std::end(researchMissions)) {
            Fixture f(argv[3], argv[1], argv[2], argv[4], std::string(mode));
            lanJourney(f, *renderer, argv[3], false);
            return 0;
        }
        if (mode.starts_with("lan-radio-")) {
            Fixture f(argv[3], argv[1], argv[2], argv[4], std::string(mode));
            if (mode == "lan-radio-wake") lanRadioWakeJourney(f, *renderer);
            else if (mode.starts_with("lan-radio-pursuit")) lanRadioPursuitJourney(f, *renderer);
            else if (mode.starts_with("lan-radio-page-less")) retainedLanRadioJourney(f, *renderer);
            else lanRadioJourney(f, *renderer);
            return 0;
        }
        if (mode.starts_with("lan-locks")) {
            const bool resuming = mode == "lan-locks-restore";
            for (const auto name : {"lan-locks-default", "lan-locks-custom", "lan-locks-error"}) {
                if (resuming && std::string_view(name) != "lan-locks-default") continue;
                Fixture f(argv[3], argv[1], argv[2], argv[4], name, resuming);
                lanLocksJourney(f, *renderer, resuming);
            }
            if (!resuming) {
                Fixture f(argv[3], argv[1], argv[2], argv[4], "lan-locks-retained");
                retainedLanLocksJourney(f, *renderer);
            }
            return 0;
        }
        if (mode.starts_with("lan-bridge")) {
            const bool resuming = mode == "lan-bridge-restore";
            for (const auto name : {"lan-bridge-default", "lan-bridge-custom", "lan-bridge-error"}) {
                if (resuming && std::string_view(name) != "lan-bridge-default") continue;
                Fixture f(argv[3], argv[1], argv[2], argv[4], name, resuming);
                lanBridgeJourney(f, *renderer, resuming);
            }
            if (!resuming) {
                for (const auto &[name, stageClosingLock] : {std::pair{"lan-bridge-staged-control", false},
                                                            std::pair{"lan-bridge-staged-extra-hop", true}}) {
                    Fixture f(argv[3], argv[1], argv[2], argv[4], name);
                    lanStagedBridgeJourney(f, *renderer, stageClosingLock);
                }
            }
            Fixture shared(argv[3], argv[1], argv[2], argv[4], "lan-bridge-shared-lock", resuming);
            lanSharedBridgeJourney(shared, *renderer, resuming);
            return 0;
        }
        if (mode == "lan-generated") {
            for (const auto name : {"lan-generated", "lan-generated-locks", "lan-generated-level-one",
                                    "lan-generated-terminal-note"}) {
                Fixture f(argv[3], argv[1], argv[2], argv[4], name);
                generatedLanJourney(f, *renderer);
            }
            return 0;
        }
        if (mode.starts_with("lan-generated-radio-") || mode.starts_with("lan-generated-level-two-") ||
            mode.starts_with("lan-generated-upper-")) {
            Fixture f(argv[3], argv[1], argv[2], argv[4], std::string(mode));
            generatedMultiStageLanJourney(f, *renderer);
            return 0;
        }
        if (mode.starts_with("lan-hop-")) {
            Fixture f(argv[3], argv[1], argv[2], argv[4], std::string(mode));
            lanHopJourney(f, *renderer);
            return 0;
        }
        if (mode.starts_with("lan-generated-subnet")) {
            Fixture f(argv[3], argv[1], argv[2], argv[4], std::string(mode));
            generatedSubnetJourney(f, *renderer);
            return 0;
        }
        if (mode.starts_with("lan-spoof-")) {
            Fixture f(argv[3], argv[1], argv[2], argv[4], std::string(mode));
            lanSpoofRedialJourney(f, *renderer);
            return 0;
        }
        if (mode.starts_with("lan-probe-redial")) {
            Fixture f(argv[3], argv[1], argv[2], argv[4], std::string(mode));
            lanProbeRedialJourney(f, *renderer);
            return 0;
        }
        if (mode.starts_with("lan-generated-modem")) {
            const bool resuming = mode == "lan-generated-modem-restore";
            Fixture f(argv[3], argv[1], argv[2], argv[4], resuming ? "lan-generated-modem" : std::string(mode), resuming);
            generatedModemJourney(f, *renderer, resuming);
            return 0;
        }
        if (mode.starts_with("lan-terminal")) {
            const bool resuming = mode == "lan-terminal-restore";
            Fixture f(argv[3], argv[1], argv[2], argv[4], "lan-terminal", resuming);
            terminalJourney(f, *renderer, resuming);
            return 0;
        }
        if (mode.starts_with("lan-modem-arrival-")) {
            Fixture f(argv[3], argv[1], argv[2], argv[4], std::string(mode));
            Tour t(f, *renderer);
            t.dial("messagescreen_message");
            using namespace Test::Scenario;
            const auto run = [&](std::string_view entry) {
                const auto before = f.record();
                lanScenario(t, "lan_modem.lua", entry, {
                    {"access_epoch", {}, Integer, [&](Args) { return std::int64_t(f.session.remoteAccessEpoch()); }},
                    {"same_world", {}, Boolean, [&](Args) { return f.record() == before; }},
                });
            };
            const auto entry = mode.substr(std::string_view("lan-modem-arrival-").size());
            run(entry);
            if (entry == "layout") {
                t.click("lan_back");
                t.click("lan_back");
                t.click("lansystem 15");
                t.click("lan_connect");
                f.session.state()->speed = 1;
                t.click("lan_main_server_ok");
                t.row(SecurityChallengeKind::Password);
                f.session.state()->speed = 0;
                run("parked_layout");
            }
            return 0;
        }
        if (mode.starts_with("lan-modem")) {
            const bool resuming = mode == "lan-modem-restore";
            for (const auto name : {"lan-modem-default", "lan-modem-no-hud", "lan-modem-internal", "lan-modem-deferred", "lan-modem-private", "lan-modem-offline"}) {
                if (resuming && std::string_view(name) != "lan-modem-default") continue;
                Fixture f(argv[3], argv[1], argv[2], argv[4], name, resuming);
                modemJourney(f, *renderer, argv[3], resuming);
            }
            return 0;
        }
        if (mode.starts_with("lan-pursuit")) {
            const bool resuming = mode == "lan-pursuit-restore";
            for (const auto name : {"lan-pursuit-default", "lan-pursuit-custom", "lan-pursuit-monitor",
                                    "lan-pursuit-queued", "lan-pursuit-error", "lan-pursuit-sequence-error",
                                    "lan-pursuit-consequence-error", "lan-pursuit-attempt-error",
                                    "lan-pursuit-quiet", "lan-pursuit-insensitive"}) {
                const std::string_view variant(name);
                if (resuming && (variant.ends_with("-error") || variant.ends_with("-insensitive"))) continue;
                Fixture f(argv[3], argv[1], argv[2], argv[4], name, resuming);
                lanPursuitJourney(f, *renderer, resuming);
            }
            return 0;
        }
        if (mode == "lan-console-retained") {
            Fixture f(argv[3], argv[1], argv[2], argv[4], "lan-console-retained");
            retainedLanConsole(f, *renderer);
            return 0;
        }
        if (mode.starts_with("lan")) {
            for (const auto name : {"lan-default", "lan-custom"}) {
                Fixture f(argv[3], argv[1], argv[2], argv[4], name, mode == "lan-restore");
                lanJourney(f, *renderer, argv[3], mode == "lan-restore");
            }
            return 0;
        }
        if (mode == "reset") {
            Fixture f(argv[3], argv[1], argv[2], argv[4], "reset");
            credentialReset(f, *renderer);
            return 0;
        }
        if(restore){Fixture f(argv[3],argv[1],argv[2],argv[4],"default",true);require(!f.session.remoteIdentity(),"Restore retained authority");journey(f,*renderer,true);return 0;}
        for(const auto name:{"default","custom","reader"}){Fixture f(argv[3],argv[1],argv[2],argv[4],name);journey(f,*renderer,false);}
        {
            Fixture f(argv[3], argv[1], argv[2], argv[4], "child-routes");
            Tour tour(f, *renderer);
            tour.connect();
            const auto *admin = f.session.state()->findComputer(f.address)->records.first("Name", "admin");
            require(admin && admin->field("Password"), "Missing account password fixture");
            Test::highSecurityChildScenario(tour, argv[3], "admin", *admin->field("Password"));
        }
        for (const auto name : {"partial", "partial-review"}) {
            Fixture f(argv[3], argv[1], argv[2], argv[4], name);
            entryGuards(f);
        }
        {Fixture f(argv[3],argv[1],argv[2],argv[4],"unknown");unknownRequirements(f);}
        for(const auto name:{"bad-entry","bad-final","review-error"}){Fixture f(argv[3],argv[1],argv[2],argv[4],name);failure(f,*renderer);}
        return 0;
    }catch(const std::exception &why){std::cerr<<stage<<": "<<why.what()<<'\n';return 1;}
}
