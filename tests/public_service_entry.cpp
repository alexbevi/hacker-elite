// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "debug/log.h"
#include "app/public_service_page.h"
#include "company_world_fixture.h"
#include "game/initialized_computers.h"
#include "game/company_world.h"
#include "game/computer_activity.h"
#include "game/game_date.h"
#include "game/npc_connection.h"
#include "game/player_financial.h"
#include "game/access_codes.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <bit>
#include <fstream>
#include <iostream>
#include <tuple>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool value,const std::string &why){if(!value)throw std::runtime_error(why);}
void check(bool value){if(!value)throw std::runtime_error(SDL_GetError());}
std::string path(const fs::path &p){const auto value=p.u8string();return {value.begin(),value.end()};}
constexpr auto lanAddress = "10.20.30.48";
constexpr auto stockAddress = "10.20.30.51";
constexpr auto introversionAddress = "128.128.128.128";
constexpr auto studioCode = "studio-fixture-key";
constexpr auto protovisionAddress = "284.345.42.283";
constexpr auto gameFixtureCode = "game-fixture-key";
constexpr auto andromedaAddress = "10.20.30.53";
constexpr auto personalAddress = "10.20.30.54";
constexpr auto sparePersonalAddress = "10.20.30.55";
constexpr auto personalCode = "personal-fixture-code";
constexpr std::array campaignRelays{"10.20.30.56", "10.20.30.57"};
constexpr std::array terminalAddresses{"10.20.30.49", "10.20.30.50"};
struct NoticeSite {
    InitializedComputerRole role;
    const char *address;
    const char *name;
    const char *company;
    const char *title;
    const char *subtitle;
    const char *bodyFragment;
};
constexpr std::array noticeSites{
    NoticeSite{InitializedComputerRole::OcpNotice, "265.125.767.1", "OCP remote monitoring system",
               "OCP", "OCP", "Remote monitoring", "fourth directive is classified"},
    NoticeSite{InitializedComputerRole::SjGamesNotice, "849.23.459.24", "Steve Jackson Games Server",
               "Steve Jackson Games", "Steve Jackson Games", "Seizure notice", "Secret Service seized this server"},
    NoticeSite{InitializedComputerRole::UplinkCredits, "128.185.0.2", "Uplink Credits Machine",
               "Uplink", "Uplink", "Development credits", "93,102 lines"}
};
auto fixtureNoticeSites(bool custom) {
    auto sites = noticeSites;
    if (custom) {
        sites.front().address = "10.20.30.52";
        sites.front().name = "Alternate Monitor";
    }
    return sites;
}
struct Fixture {
    struct Restore {bool prepareMissing=false, completedSimulation=false;};
    std::unique_ptr<CatalogLoginData> shared;
    GameSession session;
    std::uint32_t now=0;
    std::string internic="458.615.48.651";
    Fixture(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,std::string name,const fs::path &retail={},
            std::optional<Restore> restore={}) {
        const bool prepareUnknown=restore && restore->prepareMissing;
        const auto home=root/(name+"-profiles");fs::create_directory(home);
        std::vector<std::string> args{"test","--login",retail.empty()?"macos":"windows-linux",path(retail.empty()?root:retail),path(data),path(base),"--profiles",path(home),"--fallback",path(font)};
        if(name=="named-bank"||name=="catalog"||name=="bad-body"||name=="private-bank" ||
            name=="stock-restricted" || name=="stock-registration-custom" || name=="stock-trading-custom" ||
            name=="bank-opening-custom" ||
            name=="fixed-notices-custom" || name=="plot-personal" ||
            name=="introversion-restricted" || name=="protovision-restricted" ||
            name=="protovision-failed" || name=="protovision-declined" ||
            ((name.starts_with("password-") || name.starts_with("lan-scan-") || name.starts_with("lan-probe-")) &&
             fs::exists(root/name/"manifest.json")))
            args.insert(args.end(),{"--pack",path(root/name)});
        if (!restore && (name == "bank-opening" || name == "stock-registration"))
            args.insert(args.end(), {"--pack", path(root / "enroll"), "--dev-pack", path(base)});
        if ((!restore && (name == "stock-default" || name == "stock-trading")) ||
            (restore && name == "stock-trading-custom"))
            args.insert(args.end(), {"--pack", path(root / "ticker"), "--dev-pack", path(base)});
        if (name == "password-denied") args.insert(args.end(), {"--dev-pack", path(base)});
        if (name == "password-tool" && retail.empty())
            args.insert(args.end(), {"--pack", path(root / "passcode"), "--dev-pack", path(base)});
        if(restore && name=="empty")args.insert(args.end(),{"--pack",path(root/"changed-initializer")});
        std::vector<char *> argv;for(auto &arg:args)argv.push_back(arg.data());
        shared=loadCatalogLogin(argv.size(),argv.data(),1);
        OnboardingProfile profile{{"Agent","public-service-private-key"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(*shared->content)};
        if(restore)require(shared->onboarding->load("Agent",profile).succeeded(),"Cannot restore public service profile");
        else {
            require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),"Cannot create public service profile");
            profile.stage=OnboardingProfile::Stage::GatewayConnected;
        }
        const auto stored=restore?shared->sessions->load(profile,*shared->content):std::nullopt;
        const CompanyWorldSource source{[]()->Image{throw std::runtime_error("Known public world read a map");},
            [&](auto)->std::vector<std::uint8_t> {
                require(prepareUnknown,"Known public world read initialization resources");return {'a','b','c','\n'};
            }};
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,[&](ScriptCancellation token){
            auto state=createSession(*shared->content,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345),token);
            Test::addCompanyWorld(state);
            state.population.emplace();state.socialSecurity.emplace();
            // This public-entry fixture excludes criminal and customer-account preparation.
            state.criminal.emplace();state.financial.emplace();
            if (name == "unknown") {
                // Keep fixed company identities known while testing unknown computer roles.
                state.companyWorld->companies.push_back({"Player", {}, {}, 0, 0, 0, 0, false});
                state.companyWorld->companies.push_back({"Government", {}, {}, 0, 0, 0, 0, false});
                state.companyWorld->companies.push_back({"Uplink", "internal@Uplink.net", {}, 0, 0, 0, 0, false});
            }
            if(name=="empty")state.initializedWorld.emplace();
            else if(name!="unknown")state=prepareInitializedComputers(*shared->content,state,
                [](auto){return std::vector<std::uint8_t>{'a','b','c','\n'};},true,token);
            if (name.starts_with("fixed-notices")) {
                for (const auto &site : fixtureNoticeSites(name == "fixed-notices-custom")) {
                    auto host = *state.findHost(Test::companyPublic);
                    host.address = site.address;
                    host.files.reset();
                    host.targetable = false;
                    state.hosts.push_back(std::move(host));
                    SessionComputer computer{site.address, site.name, site.company, {0, 0, 0, {}}, 0, true, true, {}};
                    computer.logs.emplace();
                    state.companyWorld->computers.push_back(std::move(computer));
                    state.links.push_back(site.address);
                }
            }
            if (name.starts_with("introversion")) {
                auto host = *state.findHost(Test::companyPublic);
                host.address = introversionAddress;
                host.targetable = false;
                host.listed = false;
                host.display = 0;
                host.files.reset();
                state.hosts.push_back(std::move(host));
                SessionComputer computer{introversionAddress, "Introversion Software", "Introversion Software",
                                         {0, 0, 0, {}}, 0, true, true, {}};
                computer.passwordChallenge = SessionPasswordChallenge{studioCode, 30};
                computer.logs.emplace();
                state.companyWorld->computers.push_back(std::move(computer));
                state.gateway.cpus = {100};
                require(state.gateway.files.insert({"IP_Lookup",2,1,0,0,1,10}).has_value() &&
                        state.gateway.files.insert({"Password_Breaker",2,2,0,0,1,4}).has_value(),
                        "Cannot install studio discovery and password tools");
            }
            if (name.starts_with("protovision")) {
                auto host = *state.findHost(Test::companyPublic);
                host.address = protovisionAddress;
                host.targetable = false;
                host.listed = true;
                host.files.reset();
                state.hosts.push_back(std::move(host));
                state.links.push_back(protovisionAddress);
                SessionComputer computer{protovisionAddress, "Protovision Game Server", "Protovision",
                                         {0, 30, 9, {}}, 0, true, true, {}};
                if (name == "protovision-restricted") computer.passwordChallenge = SessionPasswordChallenge{gameFixtureCode, -1};
                computer.logs.emplace();
                state.companyWorld->computers.push_back(std::move(computer));
                state.gateway.cpus = {100};
                state.progress = SessionProgress{1, 2, 0x20};
                state.news = std::vector{SessionNews{state.date, 0, " ", " ", std::string("Previous article")}};
                require(state.gateway.files.insert({"Password_Breaker",2,2,0,0,1,4}).has_value(),
                        "Cannot install game server password tool");
            }
            if (name == "andromeda") {
                auto host = *state.findHost(Test::companyPublic);
                host.address = andromedaAddress;
                host.targetable = false;
                host.files.reset();
                state.hosts.push_back(std::move(host));
                SessionComputer computer{andromedaAddress, "Andromeda Access Terminal", "ARC",
                                         {0, 20, 1, {}}, 0, true, true, {}};
                computer.logs.emplace();
                state.companyWorld->computers.push_back(std::move(computer));
                state.links.push_back(andromedaAddress);
            }
            if (name == "plot-personal") {
                auto host = *state.findHost(Test::companyPublic);
                host.address = personalAddress;
                host.display = 0;
                host.targetable = false;
                host.listed = false;
                host.files.emplace(10);
                require(host.files->insert({"Personal note", 1, 1, 0, 0, 1, 0}).has_value(),
                        "Could not prepare a personal file");
                state.hosts.push_back(std::move(host));
                SessionComputer computer{personalAddress, "Fixture Personal Computer", "Fixture Company",
                                         {16, 0, 1, {}}, 0, true, true, {}};
                const AccessLog original{state.date - 1, "127.0.0.1", " ", 1, 0, {"Original fixture entry", {}, {}}};
                auto visible = original;
                visible.data[0] = "Edited fixture entry";
                computer.logs = AccessLogBank::restore({{visible, original}, {{}, original}});
                state.companyWorld->computers.push_back(std::move(computer));
                auto spare = *state.findHost(personalAddress);
                spare.address = sparePersonalAddress;
                spare.files.reset();
                state.hosts.push_back(std::move(spare));
                state.companyWorld->companies.push_back({"Zeta Observer", {}, {}, 0, 0, 0, 0, false});
                state.companyWorld->companies.push_back({"Observatory", "observatory@fixture", {}, 0, 0, 0, 0, true});
                SessionComputer spareComputer{sparePersonalAddress, "Spare Personal Computer", "Zeta Observer",
                    {16, 0, 1, {}}, 0, true, true, {}};
                spareComputer.logs.emplace();
                state.companyWorld->computers.push_back(std::move(spareComputer));
                std::ranges::find(state.companyWorld->computers, Test::companyInternal, &SessionComputer::address)->logs.emplace();
                for (const auto address : campaignRelays) {
                    auto relay = *state.findHost(Test::companyPublic);
                    relay.address = address;
                    state.hosts.push_back(std::move(relay));
                    SessionComputer computer{address, "Campaign relay " + std::string(address), "Fixture Company",
                                             {2, 15, 3, {}}, 0, true, true, {}};
                    computer.logs.emplace();
                    state.companyWorld->computers.push_back(std::move(computer));
                }
                state.population = SessionPopulation{3, {
                    {1, "Zeta Observer", sparePersonalAddress, Test::companyPublic, Test::companyPublic,
                     30, 1, 1, false, SessionAgentFacts{"Spare"}, {2, 1, 1, 12, 0}, SessionIncomingMail{}},
                    {2, "Fixture Company", personalAddress, Test::companyPublic, Test::companyPublic,
                     30, 1, 1, false, SessionAgentFacts{"Home"}, {3, 1, 1, 22, 0}}}, {}};
                state.npcWorld = SessionNpcWorld{0, {{1, 17, {}, {}, {}}, {2, 0, {}, {}, {}}}};
            }
            if (name.starts_with("bank-opening")) {
                auto &bank = *std::ranges::find(state.companyWorld->computers, Test::companyInternal, &SessionComputer::address);
                bank.security.type = 8;
                bank.records = {};
                bank.loginDifficulty = 100;
                state.financial->banks = {
                    {state.account.bank, FinancialBank::restore({{state.account.number, CurrentFinancialAccount{}}}, {})},
                    {Test::companyInternal, FinancialBank(INT32_MAX)}};
                state.financial->playerAccounts = std::vector<FinancialAccountReference>{
                    {state.account.bank, state.account.number}};
                state.links.push_back(Test::companyInternal);
            }
            if (name.starts_with("stock-")) {
                auto host = *state.findHost(Test::companyPublic);
                host.address = stockAddress;
                state.hosts.push_back(std::move(host));
                state.companyWorld->computers.push_back({stockAddress, "Fixture Stock Market", "Fixture Company",
                    {0, 20, 9, {}}, 120, true, true, Test::accountRecords({{"guest", "guest", 10},
                        {"operator", "fixture-market-code", 1}})});
                state.initializedWorld->roles.emplace(InitializedComputerRole::StockMarket, stockAddress);
                state.links.push_back(stockAddress);
                if (name.starts_with("stock-trading")) {
                    const auto currentBank = state.account.bank;
                    const auto secondBank = Test::companyInternal;
                    auto &computer = *std::ranges::find(state.companyWorld->computers, secondBank, &SessionComputer::address);
                    computer.security.type = 8;
                    computer.records = {};
                    computer.records.append({{"Name", "-17"}, {"Password", "second-market-account"},
                                             {"Security", "3"}, {"Account Number", "-17"}});
                    state.financial->banks = {
                        {currentBank, FinancialBank::restore({{state.account.number, CurrentFinancialAccount{}}}, {})},
                        {secondBank, FinancialBank::restore({{-17, PlayerFinancialAccount{2000, 0, {}}}}, {})}};
                    state.financial->playerAccounts = std::vector<FinancialAccountReference>{
                        {currentBank, state.account.number}, {secondBank, -17}};
                    state.account.balance = 1000;
                }
                for (int i = 0; i < 16; ++i) {
                    SessionCompany company{"Market Fixture " + std::to_string(100 + i), {}, {}, i ? 1 + i % 3 : 0};
                    company.stock = CompanyStockHistory{{91, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 120}, 0};
                    state.companyWorld->companies.push_back(std::move(company));
                }
            }
            if(name=="relocated") {
                internic=Test::companyPublic;state.initializedWorld->roles[InitializedComputerRole::InterNic]=internic;
                state.links.push_back(internic);
            }
            if(name.starts_with("password-")) {
                auto *computer=&*std::ranges::find(state.companyWorld->computers,internic,&SessionComputer::address);
                computer->passwordChallenge=SessionPasswordChallenge{name=="password-empty"?"":name=="password-tool"?"r":"raw-private-password",70};
                computer->logs.emplace();
                state.codes.push_back({internic,"NAME:'wrong' CODE:'raw-private-password'"});
                state.codes.push_back({internic,"CODE:'raw-private-password'"});
                require(state.gateway.files.insert({"Password_Breaker",2,2,0,0,1,4}).has_value(),"Cannot install raw password task");
            }
            if (name == "access-terminal") {
                for (const auto address : terminalAddresses) {
                    SessionComputer terminal{address, "Fixture Company Access Terminal", "Fixture Company",
                                             {0, 20, 1, {}}, 0, true, true, {}};
                    terminal.layout = ComputerLayout::AccessTerminal;
                    terminal.logs.emplace();
                    state.companyWorld->computers.push_back(std::move(terminal));
                    auto host = *state.findHost(Test::companyPublic);
                    host.address = address;
                    host.files.reset();
                    host.targetable = false;
                    state.hosts.push_back(std::move(host));
                    state.links.push_back(address);
                }
            }
            if (name.starts_with("lan-")) {
                auto computer = *state.findComputer(Test::companyPublic);
                computer.address = lanAddress;
                computer.name = "Fixture LAN";
                computer.security = {0x40, 5, 9, {{1,5,true,false},{4,5,true,false}}};
                computer.externallyOpen = name != "lan-private";
                computer.running = name != "lan-offline";
                computer.logs.emplace();
                if (name != "lan-untyped") computer.layout = ComputerLayout::LanRouter;
                if (name == "lan-hubs" || name == "lan-anchors" || name == "lan-no-upgrade" ||
                    name.starts_with("lan-scan-") || name.starts_with("lan-probe-")) {
                    computer.lanTopology = LanTopology{{
                        {3, LanNodeKind::Router, 0, 0, 0},
                        {7, LanNodeKind::Hub, 150, 0, 2},
                        {17, LanNodeKind::Hub, 0, 125, 2},
                        {20, LanNodeKind::Hub, 300, 0, 2},
                        {31, LanNodeKind::Hub, 150, 125, 1},
                        {49, LanNodeKind::Hub, 300, 125, 0}
                    }, {{3, 7, 3}, {3, 17, 1}, {7, 20, 3}, {7, 31, 3}, {20, 49, 0}}};
                    if (name == "lan-hubs") {
                        auto &links = computer.lanTopology->links;
                        std::swap(links.front().from, links.front().to);
                        links.insert(links.begin(), {{3, 7, 1}, {17, 3, 1}});
                    }
                    if (name == "lan-anchors") {
                        computer.lanTopology->nodes.push_back({50, LanNodeKind::Hub, 343, 45, 2});
                        auto &links = computer.lanTopology->links;
                        links[0].anchors = LanLinkAnchors{{1, 0}, {0, 0}};
                        links[1].anchors = LanLinkAnchors{{0.25f, 1}, {1, 0}};
                        links[3].visibility = 2;
                        links[3].anchors = LanLinkAnchors{{1, 1}, {1, 0}};
                        links[4] = {20, 31, 1};
                        links.push_back({20, 49, 3, {}, LanLinkAnchors{{1, 1}, {1, 0}}});
                        links.push_back({17, 49, 2, {}, LanLinkAnchors{{1, 1}, {0.5f, 0}}});
                    }
                    if (name != "lan-no-upgrade") state.gateway.upgrades.push_back("HUD_LANView");
                    if (name.starts_with("lan-scan-")) {
                        auto &nodes = computer.lanTopology->nodes;
                        nodes[0].visibility = 2;
                        const std::array parameters{LanDiscoveryParameters{0, 1}, LanDiscoveryParameters{0, 3},
                            LanDiscoveryParameters{1023, 1}, LanDiscoveryParameters{500, 2}, LanDiscoveryParameters{0, 3}};
                        for (std::size_t i = 1; i < nodes.size(); ++i) {
                            nodes[i].visibility = 0;
                            if (name != "lan-scan-missing") nodes[i].scan = parameters[i - 1];
                        }
                        state.gateway.cpus = {100};
                        require(state.gateway.files.insert({"LAN_Scan",2,2,0,0,3,6}).has_value(), "Cannot install LAN Scan fixture");
                    }
                    if (name.starts_with("lan-probe-")) {
                        auto &topology = *computer.lanTopology;
                        for (auto &node : topology.nodes) node.visibility = node.id == 3 || node.id == 20 ? 2 : 0;
                        topology.nodes.front().scan = LanDiscoveryParameters{42, 0};
                        topology.links = {{3, 7, 0, LanDiscoveryParameters{0, 1}}, {17, 3, 0, LanDiscoveryParameters{850, 4}},
                            {7, 20, 0, LanDiscoveryParameters{1023, 1}}, {7, 31, 0, LanDiscoveryParameters{0, 4}},
                            {20, 49, 0, LanDiscoveryParameters{0, 1}}};
                        if (name == "lan-probe-missing") topology.links.front().probe.reset();
                        if (name == "lan-probe-default") {
                            topology.find(49)->visibility = 2;
                            topology.links.back().visibility = 2;
                            topology.links.back().probe.reset();
                            topology.links.push_back({7, 3, 0, LanDiscoveryParameters{0, 1}});
                            topology.links.push_back({3, 3, 0, LanDiscoveryParameters{0, 1}});
                            topology.nodes.push_back({57, LanNodeKind::Hub, 225, 125, 2});
                            topology.links.push_back({7, 57, 0, LanDiscoveryParameters{512, 4}});
                            topology.links.push_back({3, 57, 3});
                            require(state.gateway.files.insert({"File_Copier", 2, 2, 0, 0, 1.0f, 1}).has_value(),
                                    "Cannot install File Copier fixture");
                        }
                        state.gateway.cpus = {100};
                        require(state.gateway.files.insert({"LAN_Probe",2,3,0,0,3,6}).has_value(), "Cannot install LAN Probe fixture");
                    }
                }
                state.companyWorld->computers.push_back(std::move(computer));
                auto host = *state.findHost(Test::companyPublic);
                host.address = lanAddress;
                host.location = {80, 60};
                host.listed = false;
                state.hosts.push_back(std::move(host));
                state.links.push_back(lanAddress);
            }
            for(unsigned i=1;i<=40;++i) {
                auto relay=*state.findHost("234.773.0.666");relay.address="20.30.40."+std::to_string(i);
                relay.location={30+int(i)*10,30+int(i%8)*25};relay.files.reset();
                state.links.push_back(relay.address);state.hosts.push_back(std::move(relay));
            }
            // Public entry does not exercise administrator selection or person creation.
            for (auto &company : state.companyWorld->companies) {
                company.administrator = "Unlisted";
                if (name == "stock-trading-custom" && !company.stock) company.stock.emplace();
            }
            require(state.gateway.files.insert({"Proxy_Disable",2,2,0,0,5,3}).has_value(),"Cannot install public service tool fixture");
            return state;
        },{},restore && (name=="empty" || prepareUnknown)?&source:nullptr,shared->resources->reader());
        session.publish(opening,*shared->content);session.state()->bootComplete=true;
        if (!restore && name == "stock-trading-custom") {
            auto &world = *session.state();
            auto &queue = world.worldSchedule.value();
            std::erase_if(queue.events, [](const auto &event) { return event.kind == WorldEventKind::CompanyGrowth; });
            queue.insert(WorldEventKind::CompanyGrowth, world.date + 86400);
        }
        if(restore) {
            require(stored.has_value() && !session.state()->connected && !session.remotePrincipal() &&
                        session.tasks()->snapshot().empty(),"Restored service retained transient state");
            if (name.starts_with("fixed-notices") || name.starts_with("introversion") ||
                (name.starts_with("protovision") && !restore->completedSimulation)) {
                auto legacy = *session.state();
                for (const auto &site : noticeSites) legacy.initializedWorld->roles.erase(site.role);
                legacy.initializedWorld->roles.erase(InitializedComputerRole::Introversion);
                legacy.initializedWorld->roles.erase(InitializedComputerRole::Protovision);
                if (name.starts_with("protovision") && name != "protovision-restricted")
                    std::ranges::find(legacy.companyWorld->computers, protovisionAddress,
                                      &SessionComputer::address)->passwordChallenge.reset();
                require(encodeSessionRecord(legacy, *shared->content) == stored->record,
                        "Fixed role recovery changed other saved world facts");
            }
            else if(!prepareUnknown)require(encodeSessionRecord(*session.state(),*shared->content)==stored->record,"Restoring service facts changed the complete record");
            else require(session.state()->initializedWorld && session.state()->findComputer(session.state()->account.bank)->loginDifficulty==100 &&
                        !session.state()->findComputer("128.185.0.8")->records.entries()[1].field("Created"),
                    "Restoring unknown preparation lost selected metadata or invented registration time");
        }
    }
    void connect(std::string target) {
        auto change=session.prepareConnection({"127.0.0.1",std::move(target)},true,*shared->content);session.commitConnection(change);
    }
    auto record(){return encodeSessionRecord(*session.state(),*shared->content);}
    bool sameOutsideConnectionLogs(const std::vector<std::uint8_t> &before) {
        const auto prior=decodeSessionRecord(before,session.state()->profile,*shared->content);
        auto observed=*session.state();
        // Connection evidence is checked separately; this scenario protects every other fact.
        for(const auto &address:std::array{std::string("127.0.0.1"),internic,observed.account.bank}) {
            const auto old=prior.findComputer(address);
            const auto found=std::ranges::find(observed.companyWorld->computers,address,&SessionComputer::address);
            if(old && found!=observed.companyWorld->computers.end())found->logs=old->logs;
        }
        return encodeSessionRecord(observed,*shared->content)==before;
    }
};
struct Tour {
    SDL_Renderer &renderer;
    Fixture &f;
    Desktop desktop;
    Tour(SDL_Renderer &r,Fixture &fixture):renderer(r),f(fixture),desktop(r,*f.shared,f.session,*f.session.state(),0,Desktop::Entry::Restored) {
        desktop.start(0);click("okbutton 0 0 127.0.0.1");wait(12);
    }
    void frame(){desktop.update(f.now+=110);if(const auto e=desktop.takeError())throw std::runtime_error(*e);}
    void wait(unsigned count){while(count--)frame();}
    std::shared_ptr<Button> button(const std::string &id) {
        auto value=desktop.buttons().get(id);require(bool(value),"Missing public service control "+id);return value;
    }
    void click(const std::string &id) {
        desktop.draw();check(SDL_RenderPresent(&renderer));const auto b=button(id);float x,y;
        check(SDL_RenderCoordinatesToWindow(&renderer,b->bounds.x+2.f,b->bounds.y+2.f,&x,&y));
        for(const auto type:{SDL_EVENT_MOUSE_MOTION,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP}) {
            SDL_Event event{};event.type=type;
            if(type==SDL_EVENT_MOUSE_MOTION){event.motion.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));event.motion.x=x;event.motion.y=y;}
            else{event.button.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));event.button.button=SDL_BUTTON_LEFT;event.button.x=x;event.button.y=y;}
            desktop.event(event,++f.now);
        }
    }
    void connect(const std::string &target,bool map=false) {
        if(map) {
            click("worldmap_smallmap");wait(12);
            for(unsigned i=1;i<=40;++i) {desktop.buttons().activate("worldmap 20.30.40."+std::to_string(i));desktop.update(++f.now);}
            desktop.buttons().activate("worldmap "+target);desktop.update(++f.now);click("worldmap_connect");
        } else {
            const auto &links=f.session.state()->links;const auto at=std::ranges::find(links,target);
            require(at!=links.end(),"Public service link missing");click("linksscreen_link "+std::to_string(at-links.begin()));
        }
        for(unsigned i=0;i<30 && desktop.buttons().get("dialler.number");++i)frame();
        require(f.session.state()->connected && f.session.state()->route.back()==target && !desktop.buttons().get("worldmap_close") &&
                    !f.session.remotePrincipal(),"Public service entry lost route/map state or fabricated login");
        if(map)require(f.session.state()->route.size()==42,"Public service map entry lost relays");
    }
    void key(SDL_Keycode key) {
        SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));event.key.key=key;
        desktop.event(event,++f.now);
    }
    void reload(const fs::path &pack, const char *manifest) {
        fs::copy_file(pack / manifest, pack / "manifest.json", fs::copy_options::overwrite_existing);
        key(SDLK_F5);
    }
    void text(const std::string &text) {
        SDL_Event event{};event.type=SDL_EVENT_TEXT_INPUT;event.text.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));event.text.text=text.c_str();
        desktop.event(event,++f.now);
    }
    void home() {
        click("worldmap_connect");
        if (const auto error = desktop.takeError()) throw std::runtime_error(*error);
        click("disconnectedscreen_click 0 127.0.0.1");
        wait(12);
    }
    TaskHandle launch(const std::string &name, unsigned category) {
        click("hud_software"); wait(6);
        click("hud_swmenu " + std::to_string(category)); wait(6);
        std::string control;
        for (const auto &row : desktop.buttons().drawing())
            if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with(name))
                control = row.button->id();
        require(!control.empty(), "The launcher omitted " + name);
        click(control);
        const auto task = f.session.tasks()->first(name);
        require(bool(task), "The launcher did not start " + name);
        return task;
    }
    void proxy(bool empty=false) {
        click("hud_software");wait(6);click("hud_swmenu 3");wait(6);
        std::string id;
        for(const auto &row:desktop.buttons().drawing())if(row.button->id().starts_with("hud_software ")&&row.button->caption.starts_with("Proxy_Disable"))id=row.button->id();
        require(!id.empty(),"Public service launcher lost Proxy Disable");click(id);
        const auto task=f.session.tasks()->first("Proxy_Disable");require(bool(task),"Public service launcher did not create its task");
        const auto suffix=" "+std::to_string(task.instance);click("proxydisable_title"+suffix);wait(empty?8:2);
        require(f.session.securityDisable(task) && f.session.securityDisable(task)->phase==(empty?SecurityDisablePhase::Success:SecurityDisablePhase::Analyze) &&
                    (empty?button("proxydisable_progress"+suffix)->caption=="Success":f.session.securityDisable(task)->required==100),
                "Public service Go did not observe canonical systems/native work");
        click("proxydisable_close"+suffix);wait(2);require(!f.session.securityDisable(task),"Public service tool Close retained task");
    }
    void unavailable(const std::string &target) {
        const auto &links=f.session.state()->links;const auto at=std::ranges::find(links,target);
        require(at!=links.end(),"Unavailable service lost saved link");const auto before=f.record();
        click("linksscreen_link "+std::to_string(at-links.begin()));
        require(desktop.messages().visible() && !f.session.state()->connected &&
                    !desktop.buttons().get("dialler.number") && f.record()==before,"Known-empty roles revived public entry");
        desktop.messages().close();
    }
};
void capture(SDL_Renderer &renderer,PublicServicePage &page,const fs::path &file,bool menu=true) {
    check(SDL_SetRenderDrawColor(&renderer,0,0,0,255));check(SDL_RenderClear(&renderer));page.draw();
    std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer,nullptr),SDL_DestroySurface);
    check(bool(pixels));
    if(menu) {
        bool visible=false;
        for(int y=125;y<150 && !visible;++y)for(int x=140;x<440 && !visible;++x) {
            std::uint8_t r,g,b,a;check(SDL_ReadSurfacePixel(pixels.get(),x,y,&r,&g,&b,&a));visible=r||g||b;
        }
        require(visible,"Menu text produced no pixels in its row");
    }
    check(SDL_SaveBMP(pixels.get(),path(file).c_str()));check(SDL_RenderPresent(&renderer));
}
void desktopCapture(SDL_Renderer &renderer,Tour &tour,const fs::path &file) {
    tour.desktop.draw();
    std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer,nullptr),SDL_DestroySurface);
    check(bool(pixels));check(SDL_SaveBMP(pixels.get(),path(file).c_str()));check(SDL_RenderPresent(&renderer));
}
void reloadPassword(Tour &tour, const fs::path &pack) {
    auto &desktop = tour.desktop;
    const auto old = tour.button("passwordscreen_password");
    const auto before = tour.f.record();
    tour.text("pending");
    require(old->caption == "pending", "Expected a partially typed password");
    tour.reload(pack, "moving.json");
    require(desktop.takeError().value_or("").find("Missing stationary password field") != std::string::npos &&
                desktop.messages().visible() && !desktop.buttons().get("moving") &&
                desktop.buttons().contains(old) && old->caption == "pending",
            "Failed reload lost the existing password or leaked a moving field");
    tour.click("msgbox_close");
    tour.reload(pack, "replacement.json");
    const auto field = tour.button("passcode_entry");
    require(!desktop.buttons().contains(old) && field->bounds.x == 180 && field->caption.empty() &&
                !desktop.messages().visible() && !tour.f.session.remotePrincipal() && tour.f.record() == before,
            "Password reload retained the old input or changed access or world state");
    tour.click("passcode_skip");
    require(desktop.takeError().value_or("").find("Password action failed") != std::string::npos && desktop.messages().visible() &&
                !tour.f.session.remotePrincipal() && tour.f.record() == before,
            "Replacement submitted an unauthorized password command");
    tour.click("msgbox_close");
    tour.click("passcode_recall");
    tour.frame();
    require(field->caption == "wrong" && !tour.f.session.remotePrincipal(),
            "Replacement lost the saved code or ignored its shorter reveal time");
    tour.click("passcode_entry");
    tour.key(SDLK_ESCAPE);
    require(field->caption.empty(), "Replacement did not clear its own input");
}
void passwordJourneys(SDL_Renderer &renderer,const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,const fs::path &retail) {
    std::vector<std::string> scenarios{"password-default","password-custom","password-denied","password-empty",
                         "password-entry-failure","password-menu-failure","password-logs-failure","password-error","password-tool","password-panel"};
    if(!retail.empty())scenarios.push_back("password-retail");
    for(const auto &name:scenarios) {
        Fixture f(root,data,base,font,name,(name=="password-retail" || name=="password-panel")?retail:fs::path{});Tour t(renderer,f);t.connect(f.internic);t.click("messagescreen_click 1 "+f.internic);t.wait(12);
        const auto before=f.record();const auto menu=t.button("menuscreentext 1 3 "+f.internic);
        const auto count=f.session.state()->findComputer(f.internic)->logs->entries().size();
        t.desktop.takeSoundCommands();
        if(name=="password-default") {
            t.click("worldmap_smallmap");t.wait(12);t.desktop.buttons().activate(menu->id());t.desktop.update(++f.now);
        } else t.click(menu->id());
        const std::string scenario=name;
        if(scenario=="password-entry-failure") {
            require(t.desktop.messages().visible() && t.desktop.buttons().contains(menu) && !t.desktop.buttons().get("passwordscreen_password") && f.record()==before,
                    "Failed password page retired the public menu or changed the world");continue;
        }
        const auto field=t.button("passwordscreen_password");
        require(!t.desktop.buttons().get("worldmap_close"),"Password publication retained the expanded map");
        if(scenario=="password-panel")require(t.button("passwordscreen_panel_heading")->caption=="Selected panel é","Selected password heading remained trapped in the bitmap");
        require(field->bounds.x==206 && field->bounds.y==251 && field->bounds.w==145 && field->bounds.h==14 &&
                    !t.desktop.buttons().get("useridscreen_name") && !t.desktop.buttons().get("useridscreen_proceed"),
                "Password page acquired UserID controls or changed native field geometry");
        require(t.button("passwordscreen_codes")->caption=="NAME:'wrong' CODE:'raw-private-password'",
                "Password page did not use the first remembered host datum");
        t.key(SDLK_ESCAPE);require(t.desktop.buttons().contains(field),"Unfocused password Escape navigated away");
        if(scenario=="password-error") {
            t.desktop.update(f.now+=110);
            require(t.desktop.takeError().has_value() && t.desktop.messages().visible() && !f.session.remotePrincipal() && f.record()==before,
                    "Selected password error fell back or changed the world");continue;
        }
        if(scenario=="password-empty") t.frame();
        else {
            t.click("passwordscreen_codes");t.wait(3);
            require(field->caption=="wrong" && !f.session.remotePrincipal(),"Known code did not reveal its first quoted value");
            t.click("passwordscreen_password");t.key(SDLK_ESCAPE);t.text("wrong");t.key(SDLK_RETURN);t.frame();
            require(field->caption=="wrong\n" && !f.session.remotePrincipal() && f.record()==before,
                    "Wrong password or Return submitted, changed the world or dropped LF");
            t.key(SDLK_ESCAPE);
            if(scenario=="password-default" || scenario=="password-retail" || scenario=="password-panel")desktopCapture(renderer,t,root/("internic-password-"+scenario+".bmp"));
            if(scenario=="password-tool") {
                const bool replace = retail.empty();
                if (replace) reloadPassword(t, root / "passcode");
                const auto task = t.launch("Password_Breaker", 4);
                t.click("passwordbreaker " + std::to_string(task.instance));
                t.click(replace ? "passcode_entry" : "passwordscreen_password");
                require(f.session.passwordBreaker(task) && f.session.passwordBreaker(task)->targeted &&
                            !f.session.remotePrincipal(),"Password field did not bind the selected raw task");
                for(unsigned i=0;i<200 && !f.session.remotePrincipal();++i)t.frame();
                require(!f.session.passwordBreaker(task),"Finished raw task retained its scoped UI target");
            } else {
                t.text(scenario=="password-custom"?"Lua-password":"raw-private-password");t.desktop.update(f.now+=110);
                require(t.desktop.takeError().has_value()==(scenario=="password-menu-failure"),"Unexpected password publication failure");
            }
        }
        if(scenario=="password-menu-failure") {
            require(t.desktop.messages().visible() && t.desktop.buttons().contains(field) &&
                        !t.desktop.buttons().get("menuscreen_subtitle") && !f.session.remotePrincipal() && f.record()==before,
                    "Failed administration preflight published its grant/log or retired the password field");
            for(const auto &command:t.desktop.takeSoundCommands())if(const auto *sound=std::get_if<PlaySound>(&command))
                require(sound->resource!="sounds/login.wav","Failed password publication leaked login audio");
            continue;
        }
        const auto *principal=f.session.remotePrincipal();
        require(principal && principal->name==(scenario=="password-custom"?"Lua Admin":"Admin") &&
                    !t.desktop.buttons().get("passwordscreen_password") && !t.desktop.buttons().get("passcode_entry") &&
                    t.button("menuscreen_subtitle")->caption=="Admin menu",
                "Automatic password acceptance did not publish the selected principal and administration together");
        const auto &bank=*f.session.state()->findComputer(f.internic)->logs;
        require(bank.entries().size()==count+1 && bank.entries().back().visible->data[0]=="Password authentication accepted" &&
                    bank.entries().back().visible->type==1 && bank.entries().back().visible->suspicious==0,
                "Password acceptance did not append exactly its distinct access log");
        const auto sounds=t.desktop.takeSoundCommands();
        require(std::ranges::count_if(sounds,[](const auto &command){const auto *s=std::get_if<PlaySound>(&command);return s && s->resource=="sounds/login.wav" && s->gain==.25f;})==1,
                "Password acceptance did not publish one login cue");
        if (scenario == "password-denied") {
            const auto grant = *principal;
            const auto original = t.button("menuscreentext 0 5 " + f.internic);
            const auto authenticated = f.record();
            t.key(SDLK_F5);
            require(!t.desktop.buttons().contains(original) && f.session.remotePrincipal() &&
                        *f.session.remotePrincipal() == grant && f.record() == authenticated &&
                        t.button("menuscreen_subtitle")->caption == "Admin menu",
                    "Reloading administration changed the grant, page or world");
        }
        t.wait(12);
        if(scenario=="password-default" || scenario=="password-retail")desktopCapture(renderer,t,root/("internic-admin-"+scenario+".bmp"));
        const auto authenticated=f.record();const auto logs=t.button("menuscreentext 0 5 "+f.internic);
        t.click(logs->id());
        if(scenario=="password-denied") {
            require(t.desktop.buttons().contains(logs) && !t.desktop.buttons().get("logscreen_close") && !t.desktop.messages().visible() && f.record()==authenticated,
                    "Dimmed Logs row invoked an action or discarded selected denial");
        } else if(scenario=="password-logs-failure") {
            require(t.desktop.buttons().contains(logs) && t.desktop.messages().visible() && !t.desktop.buttons().get("logscreen_close") && f.record()==authenticated,
                    "Failed Logs preflight lost administration or altered the accepted grant/log");
            require(t.desktop.takeError().has_value(),"Failed Logs publication was not reported");t.desktop.messages().close();
        } else {
            require(t.desktop.buttons().get("logscreen_close") && !t.desktop.buttons().get(logs->id()),"InterNIC administration did not open computer Logs");
            require(t.button("logscreen_subtitle")->caption=="Log Screen","InterNIC Logs lost its native subtitle");
            if(scenario=="password-default" || scenario=="password-retail")desktopCapture(renderer,t,root/("internic-logs-"+scenario+".bmp"));
            t.key(SDLK_ESCAPE);t.wait(12);require(t.desktop.buttons().get(logs->id()) && f.record()==authenticated,
                    "Logs Escape did not return to administration without another login");
            t.click(logs->id());t.click("logscreen_close");t.wait(12);
        }
        t.click("menuscreentext 1 1 "+f.internic);t.wait(12);
        require(t.desktop.buttons().get("menuscreentext 1 3 "+f.internic) && f.record()==authenticated,
                "Administration Exit did not return to the public menu");
        t.home();
        if(scenario=="password-default" || scenario=="password-custom") {t.desktop.storeState();f.session.save(*f.shared->sessions,*f.shared->content);}
    }
    std::cout<<"InterNIC literal/empty/custom password, raw tool, native input, Logs returns and atomic rollback passed\n";
}
void navigateLanHubs(Tour &t, const fs::path &capture) {
    const auto record = t.f.record();
    const auto status = [&] { return t.button("messagescreen_subtitle")->caption; };
    const auto open = [&] { return t.button("lan_title")->bounds.w > 0; };
    t.click("hud_lanview");
    const auto preview = t.button("lan_node_preview");
    const auto detail = t.button("lan_node_detail");
    require(open() && preview->caption == "Router" && t.button("lansystem 3")->caption == "Router" &&
            t.button("lansystem 31")->caption == "Unknown" && !t.desktop.buttons().get("lansystem 49"),
            "LAN view exposed a hidden system or skipped the entry router");
    const std::string routerDetail = "A router provides an entry point to the network.";
    const std::string hubDetail = "Use discovered links to reach neighboring systems.";
    require(detail->caption.empty(), "The router preview appeared before its reveal");
    t.wait(4);
    require(!detail->caption.empty() && detail->caption != routerDetail && routerDetail.starts_with(detail->caption),
            "The router preview did not reveal a partial description");
    t.click("lansystem 31");
    require(detail->caption.empty(), "The unknown node preview retained the previous reveal");
    t.wait(8);
    require(!detail->caption.empty() && detail->caption != hubDetail && hubDetail.starts_with(detail->caption) &&
                preview->caption == "Hub" && t.f.session.lanPath().size() == 1,
            "Inspecting the unknown hub did not start a new reveal while preserving the route");
    for (const auto id : {"lansystem 20", "lansystem 17", "lansystem 31"}) {
        t.click(id);
        t.click("lan_connect");
        require(status() == "External router" && open() &&
                    std::ranges::equal(t.f.session.lanPath(), std::array{3u}),
                "LAN view admitted a hop without a fully discovered wire");
    }
    t.click("lansystem 7");
    require(std::ranges::equal(t.f.session.lanPath(), std::array{3u, 7u}),
            "An earlier partial wire hid the fully discovered reverse wire");
    t.click("lansystem 20");
    t.click("lan_back");
    t.click("lansystem 31");
    require(preview->caption == "Hub" && t.button("lansystem 31")->caption == "Unknown" &&
            t.f.session.lanPath().back() == 7 && t.f.session.currentLanNode()->id == 3,
            "Inspecting an unknown node changed its discovery or the staged route");
    t.wait(18);
    require(detail->caption != hubDetail && hubDetail.starts_with(detail->caption),
            "The description finished before two seconds");
    t.frame();
    require(detail->caption == hubDetail, "The unknown hub's description did not finish");
    if (!capture.empty()) desktopCapture(t.renderer, t, capture);
    t.click("lan_connect");
    require(status() == "Internal hub" && !open() && preview->bounds.w == 0 &&
            detail->bounds.w == 0 && detail->caption.empty() &&
            t.f.session.currentLanNode()->id == 7 && t.f.record() == record && !t.f.session.remotePrincipal(),
            "Hub connect lost the staged selection, visibility or Guest authority");
    t.click("hud_lanview");
    require(detail->caption.empty(), "Reopening the map reused a finished description");
    t.click("lansystem 20");
    t.click("lan_connect");
    require(status() == "Internal hub" && !open(), "LAN view failed to extend the current path after reopening");
    t.click("hud_lanview");
    t.click("lansystem 3");
    t.click("lan_connect");
    require(status() == "External router" && !open(), "Returning to an earlier node did not reopen its router page");
    t.click("hud_lanview");
    t.click("lansystem 20");
    t.click("lan_connect");
    require(status() == "External router" && open(), "Returning to the router retained the truncated path");
    t.click("lansystem 7");
    t.click("lan_connect");
    t.click("hud_lanview");
    t.click("lan_cancel");
    require(status() == "External router" && open() && t.f.record() == record,
            "Reset did not return to the router with a fresh path on the same connection");
}

void verifyAnchoredLinks(Tour &tour, const fs::path &capture) {
    tour.click("hud_lanview");
    const auto router = tour.button("lansystem 3")->bounds;
    const auto hub = tour.button("lansystem 7")->bounds;
    const auto legacy = tour.button("lansystem 20")->bounds;
    const auto unknown = tour.button("lansystem 31")->bounds;
    require(router.y == hub.y && router.x + router.w < hub.x, "Anchored test link needs a visible gap");
    tour.desktop.draw();
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
        SDL_RenderReadPixels(&tour.renderer, nullptr), SDL_DestroySurface);
    check(bool(pixels));
    const auto color = [&](int x, int y) {
        std::array<std::uint8_t, 4> rgba;
        check(SDL_ReadSurfacePixel(pixels.get(), x, y, &rgba[0], &rgba[1], &rgba[2], &rgba[3]));
        return rgba;
    };
    const int gap = (router.x + router.w + hub.x) / 2;
    constexpr std::array<std::uint8_t, 4> line{123, 148, 159, 255}, marker{116, 128, 138, 255};
    require(color(gap, router.y) == line && color(gap, router.y + router.h / 2) != line,
            "Discovered link did not use both authored anchors");
    require(color(router.x + router.w / 4, router.y + router.h + 1) == marker &&
                color(unknown.x + unknown.w, unknown.y - 1) == marker &&
                color(router.x + router.w / 2, router.y + router.h + 16) != marker &&
                color(hub.x + hub.w, hub.y + hub.h + 1) != marker,
            "One-sided link did not reveal exactly its known endpoint marker");
    require(color(legacy.x + legacy.w / 2, legacy.y + legacy.h + 1) == marker &&
                color(legacy.x + legacy.w / 2, legacy.y + legacy.h + 16) != marker,
            "One-sided link without anchors exposed the hidden endpoint's direction");
    const auto neighbor = tour.button("lansystem 17")->bounds;
    require(color(legacy.x + legacy.w, (legacy.y + legacy.h + unknown.y) / 2) == line &&
                color(legacy.x + legacy.w / 2, unknown.y - 1) == marker &&
                color(neighbor.x + neighbor.w, neighbor.y + neighbor.h + 1) != marker,
            "Discovered wire endpoints did not draw independently of hidden nodes");
    require(tour.button("lansystem 49")->bounds.w == 0 &&
                !tour.f.session.stageLanPath(std::array{3u, 7u, 20u, 49u}) &&
                tour.f.session.lanPath().size() == 1,
            "Drawing the wire revealed the hidden node or allowed traversal");
    check(SDL_RenderPresent(&tour.renderer));

    const auto scale = tour.button("lan_scale");
    const auto preview = tour.button("lan_node_preview");
    require(scale->caption == "Full size" && tour.button("lan_pan_right")->bounds.w == 0,
            "LAN view did not open in the overview");
    tour.click("lan_scale");
    const auto centeredRouter = tour.button("lansystem 3")->bounds;
    const auto centeredHub = tour.button("lansystem 7")->bounds;
    require(scale->caption == "Fit map" && centeredHub.x - centeredRouter.x == 150 &&
                centeredHub.y == centeredRouter.y && tour.button("lansystem 20")->bounds.w == 0,
            "Full-size view did not preserve the saved node displacement");
    tour.click("lan_pan_right");
    const auto movedRouter = tour.button("lansystem 3")->bounds;
    const auto movedHub = tour.button("lansystem 7")->bounds;
    const auto croppedHub = tour.button("lansystem 20")->bounds;
    const int outsideMap = scale->bounds.x + scale->bounds.w;
    require(centeredRouter.x - movedRouter.x == 100 && centeredHub.x - movedHub.x == 100 &&
                movedHub.y == centeredHub.y && croppedHub.x - movedHub.x == 150 &&
                croppedHub.w > 0 && croppedHub.w < movedHub.w &&
                tour.desktop.buttons().findAt({outsideMap, croppedHub.y + 2}) !=
                    tour.button("lansystem 20"),
            "Panning did not move and crop the node hit areas");
    const auto edgeHub = tour.button("lansystem 50");
    const SDL_Point edgePoint{outsideMap - 1, centeredRouter.y + 47};
    auto &buttons = tour.desktop.buttons();
    require(buttons.findAt(edgePoint) == edgeHub &&
                buttons.findAt({edgePoint.x - 1, edgePoint.y}) != edgeHub &&
                buttons.findAt({edgePoint.x + 1, edgePoint.y}) != edgeHub,
            "The node visible in the last map column did not own exactly that column");
    buttons.pointer(PointerAction::Down, edgePoint.x, edgePoint.y);
    buttons.pointer(PointerAction::Up, edgePoint.x, edgePoint.y);
    require(preview->caption == "Hub" && tour.f.session.lanPath().size() == 1,
            "Clicking the last map column did not inspect the clipped node");
    tour.click("lansystem 20");
    require(preview->caption == "Hub" && tour.f.session.lanPath().size() == 1,
            "Visible portion of the clipped node did not inspect it");
    tour.wait(4);
    const auto detail = tour.button("lan_node_detail");
    const auto prefix = detail->caption;
    tour.click("lan_pan_down");
    require(!prefix.empty() && detail->caption == prefix, "Panning replaced the active description");
    tour.frame();
    require(detail->caption.size() > prefix.size() && detail->caption.starts_with(prefix),
            "The description stopped revealing after a pan");
    const auto downHub = tour.button("lansystem 7")->bounds;
    const int wireX = (movedRouter.x + movedRouter.w + movedHub.x) / 2;
    require(movedHub.y - downHub.y == 100 && downHub.x == movedHub.x,
            "Vertical pan changed horizontal placement");
    tour.desktop.draw();
    pixels.reset(SDL_RenderReadPixels(&tour.renderer, nullptr));
    check(bool(pixels));
    require(color(wireX, downHub.y) == line && color(wireX, movedHub.y) != line,
            "Panning did not move the anchored wire with its nodes");
    if (!capture.empty()) check(SDL_SaveBMP(pixels.get(), path(capture).c_str()));
    check(SDL_RenderPresent(&tour.renderer));

    tour.click("lansystem 7");
    tour.click("lan_connect");
    require(tour.f.session.currentLanNode()->id == 7, "Could not connect through the panned LAN");
    tour.click("hud_lanview");
    const auto reopenedHub = tour.button("lansystem 7")->bounds;
    require(SDL_RectsEqual(&centeredRouter, &reopenedHub), "Reopening did not center on the now-active node");
    tour.click("lan_scale");
    require(SDL_RectsEqual(&hub, &tour.button("lansystem 7")->bounds) &&
                tour.button("lan_pan_right")->bounds.w == 0 && scale->caption == "Full size",
            "Fit map did not restore the overview");
}

void lanRouterJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                      const fs::path &base, const fs::path &font, bool restore) {
    for (const auto name : {"lan-router", "lan-untyped", "lan-private", "lan-offline", "lan-hubs", "lan-anchors", "lan-no-upgrade"}) {
        const std::string_view scenario(name);
        const bool rejected = scenario == "lan-private" || scenario == "lan-offline";
        if (restore && rejected) continue;
        auto restored = restore ? std::optional(Fixture::Restore{}) : std::nullopt;
        Fixture f(root, data, base, font, name, {}, restored);
        Tour t(renderer, f);
        const auto &state = *f.session.state();
        const auto *router = state.findComputer(lanAddress);
        if (scenario == "lan-untyped") {
            require(!router->layout, "An untyped LAN acquired a router layout on opening");
            t.unavailable(lanAddress);
        } else if (rejected) {
            const auto outcome = scenario == "lan-private" ? ConnectionOutcome::Private : ConnectionOutcome::Offline;
            auto attempt = f.session.prepareConnection({"127.0.0.1", lanAddress}, true, *f.shared->content);
            require(attempt.outcome() == outcome && !state.connected && router->logs->entries().empty(),
                    "Rejected router route published a connection or target log");
        } else {
            require(router->layout == ComputerLayout::LanRouter, "Opening lost the captured router layout");
            const auto before = router->logs->entries().size();
            t.connect(lanAddress);
            t.key(SDLK_RETURN);
            t.wait(12);
            if (scenario == "lan-no-upgrade") {
                constexpr std::string_view full = "Router connection established. Internal services require separate access.";
                const auto caption = t.button("messagescreen_message");
                require(!caption->caption.empty() && caption->caption != full && full.starts_with(caption->caption),
                        "A router without LAN View skipped the caption reveal");
                t.wait(7);
                require(caption->caption == full, "Router caption did not finish without LAN View");
            }
            const auto &logs = state.findComputer(lanAddress)->logs->entries();
            require(t.button("messagescreen_maintitle")->caption == "Fixture Company" &&
                        t.button("messagescreen_subtitle")->caption == "External router" &&
                        !t.desktop.buttons().get("messagescreen_click 1 " + std::string(lanAddress)) &&
                        !t.desktop.buttons().get("menuscreen_maintitle") && !f.session.remotePrincipal() &&
                        !f.session.permitsRemote(RemoteOperation::OpenConsole) &&
                        !f.session.permitsRemote(RemoteOperation::ListFiles) &&
                        logs.size() == before + 1 && logs.back().visible && logs.back().original == logs.back().visible &&
                        logs.back().visible->type == 2 && logs.back().visible->owner == "PLAYER",
                    "External router did not render read-only entry with paired connection evidence");
            if (scenario == "lan-hubs") navigateLanHubs(t, restore ? fs::path{} : root / "lan-entry-topology.bmp");
            else if (scenario == "lan-anchors") verifyAnchoredLinks(t, restore ? fs::path{} : root / "lan-entry-panning.bmp");
            else require(!t.desktop.buttons().get("hud_lanview"), "LAN view opened without captured topology and the HUD upgrade");
            t.home();
            require(!state.connected && !t.desktop.buttons().get("messagescreen_subtitle") &&
                    !t.desktop.buttons().get("lansystem 7"),
                    "Disconnect retained the router presentation");
            require(bool(t.desktop.buttons().get("hud_lanview")) == (scenario == "lan-hubs" || scenario == "lan-anchors"),
                    "Disconnect changed the installed LAN View toolbar control");
        }
        if (!restore && !rejected) f.session.save(*f.shared->sessions, *f.shared->content);
    }
    std::cout << "Captured LAN router entry, admission and saved reopening passed\n";
}

TaskHandle launchLanTool(Tour &t, std::string_view title) {
    t.click("hud_software"); t.wait(6);
    t.click("hud_swmenu 6"); t.wait(6);
    std::string launch;
    for (const auto &row : t.desktop.buttons().drawing()) {
        if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with(title))
            launch = row.button->id();
    }
    require(!launch.empty(), "LAN tool is missing from the LAN launcher");
    t.click(launch);
    const auto task = t.f.session.tasks()->first(title);
    require(bool(task), "Launcher did not create LAN task");
    return task;
}

void lanScanJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                    const fs::path &base, const fs::path &font, bool restore) {
    for (const std::string_view name : {"lan-scan-default", "lan-scan-custom", "lan-scan-partial", "lan-scan-error", "lan-scan-missing"}) {
        if (restore && (name == "lan-scan-error" || name == "lan-scan-missing")) continue;
        Fixture f(root, data, base, font, std::string(name), {}, restore ? std::optional(Fixture::Restore{}) : std::nullopt);
        Tour t(renderer, f);
        const auto visibility = [&](std::uint32_t id) {
            return f.session.state()->findComputer(lanAddress)->lanTopology->find(id)->visibility;
        };
        const bool custom = name == "lan-scan-custom", partial = name == "lan-scan-partial";
        if (restore) {
            require(visibility(7) == (custom ? 0 : 2) && visibility(20) == (custom || partial ? 0 : 2) &&
                    visibility(31) == (custom ? 2 : partial ? 0 : 1), "Saved scan lost its captured visibility");
            require(f.session.tasks()->snapshot().empty(), "Restored scan retained a running task");
            if (!partial) continue;
        }
        const bool scanAtGateway = name == "lan-scan-default" && !restore;
        if (!scanAtGateway) t.connect(lanAddress);
        const auto task = launchLanTool(t, "LAN_Scan");
        const auto suffix = " " + std::to_string(task.instance);
        const auto progress = [&] { return f.session.lanDiscovery(task); };
        if (scanAtGateway) {
            t.click("lanscan_title" + suffix);
            require(progress() && progress()->phase == LanDiscoveryPhase::Scanning && progress()->completed == 0,
                    "Go did not start a zero-work scan at the gateway");
            t.frame();
            require(progress() && progress()->phase == LanDiscoveryPhase::Scanning && progress()->completed == 0,
                    "The first gateway scan tick performed work or finished early");
            t.frame();
            require(progress() && progress()->phase == LanDiscoveryPhase::Finished && progress()->completed == 0,
                    "The second gateway scan tick did not finish at zero work");
            const auto bar = t.button("lanscan_progress" + suffix);
            require(bar->caption == "Finished" && bar->bounds.w == 0,
                    "The gateway scan did not display completion with an empty bar");
            require(visibility(7) == 0 && visibility(20) == 0 && visibility(31) == 0,
                    "Scanning the gateway revealed nodes in an unrelated LAN");
            t.connect(lanAddress);
        }
        t.click("lanscan_title" + suffix);
        if (partial && !restore) {
            require(progress() && progress()->phase == LanDiscoveryPhase::Scanning && progress()->completed == 0,
                    "The scan performed work before the first CPU tick");
            auto disconnect = f.session.prepareConnection({"127.0.0.1"}, false, *f.shared->content);
            f.session.commitConnection(disconnect);
            t.frame();
            require(!f.session.state()->connected && progress() && progress()->completed > 0 &&
                        visibility(7) == 2 && visibility(20) == 0 && visibility(31) == 0,
                    "The first scan tick did not apply work to the captured LAN after disconnect");
            t.frame();
            require(!progress() && visibility(7) == 2 && visibility(20) == 0,
                    "The next scan tick did not retire work while keeping the first discovery");
            f.session.save(*f.shared->sessions, *f.shared->content);
            continue;
        }
        if (name == "lan-scan-error") {
            bool failure = false;
            for (unsigned i = 0; i < 8 && !failure; ++i) {
                t.desktop.update(f.now += 110);
                failure = t.desktop.takeError().has_value();
            }
            require(failure && !progress() && visibility(7) == 0, "Failed selected scan published a staged reveal");
            continue;
        }
        t.frame();
        if (name == "lan-scan-missing") {
            require(progress() && progress()->phase == LanDiscoveryPhase::Unavailable && visibility(7) == 0,
                    "An older capture acquired invented scan facts");
            continue;
        }
        for (unsigned i = 0; i < 8 && progress() && !progress()->completed; ++i) t.frame();
        require(progress() && progress()->phase == LanDiscoveryPhase::Scanning && progress()->required == (custom ? 60 : 300) &&
                progress()->completed > 0 && progress()->completed < progress()->required && visibility(20) == 0 &&
                visibility(custom ? 31 : 7) == 2 && visibility(custom ? 7 : 31) == 0,
                "First scan dispatch lost progress, used the wrong provider or revealed late nodes early");
        t.click("hud_lanview");
        require(t.button(custom ? "lansystem 31" : "lansystem 7")->caption == "Hub" &&
                t.button("lansystem 20")->bounds.w == 0, "LAN View did not reflect the live discovery");
        for (unsigned i = 0; i < 70 && progress() && progress()->phase != LanDiscoveryPhase::Finished; ++i) t.frame();
        require(progress() && progress()->phase == LanDiscoveryPhase::Finished && visibility(20) == (custom ? 0 : 2) &&
                visibility(31) == (custom ? 2 : 1) && visibility(17) == 0 && visibility(49) == 0,
                "Finished scan did not preserve visibility tiers and version eligibility");
        require(t.button("lanscan_progress" + suffix)->caption == "Finished", "Missing scan completion caption");
        if (name == "lan-scan-default") desktopCapture(renderer, t, root / "lan-scan-entry-finished.bmp");
        t.click("lanscan_close" + suffix); t.frame();
        require(!progress(), "Closing a finished scan left its task registered");
        t.home();
        if (!restore) f.session.save(*f.shared->sessions, *f.shared->content);
    }
    std::cout << "Selected LAN scans, incremental discovery, failure rollback and saved continuation passed\n";
}

void lanProbeJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                     const fs::path &base, const fs::path &font, bool restore) {
    for (const std::string_view name : {"lan-probe-default", "lan-probe-custom", "lan-probe-partial",
                                        "lan-probe-error", "lan-probe-blocked", "lan-probe-missing"}) {
        const bool blocked = name == "lan-probe-blocked";
        const bool failing = blocked || name == "lan-probe-error", missing = name == "lan-probe-missing";
        if (restore && (failing || missing)) continue;
        Fixture f(root, data, base, font, std::string(name), {}, restore ? std::optional(Fixture::Restore{}) : std::nullopt);
        Tour t(renderer, f);
        const auto topology = [&]() -> const LanTopology & { return *f.session.state()->findComputer(lanAddress)->lanTopology; };
        const auto visibility = [&](std::uint32_t id) { return topology().find(id)->visibility; };
        const auto link = [&](std::size_t index) { return topology().links[index].visibility; };
        const bool custom = name == "lan-probe-custom", partial = name == "lan-probe-partial";
        if (restore) {
            require(link(0) == (custom ? 0 : 3) && link(1) == (custom ? 3 : partial ? 0 : 2) &&
                    visibility(7) == (custom ? 0 : partial ? 1 : 2) && visibility(17) == (custom ? 1 : 0),
                    "Saved probe lost link endpoints or discovered nodes");
            if (name == "lan-probe-default")
                require(link(5) == 3 && link(6) == 3 && link(7) == 2,
                        "Saved probe lost parallel, loopback or one-sided link discoveries");
            require(f.session.tasks()->snapshot().empty(), "Restored probe retained in-flight work");
            if (!partial) continue;
        }
        t.connect(lanAddress);
        if (name == "lan-probe-default") {
            const auto copier = t.launch("File_Copier", 1);
            const auto before = *f.session.fileCopier(copier);
            t.click("hud_lanview");
            f.session.tasks()->select(copier);
            require(visibility(7) == 0 && !f.session.targetLanTool(copier, 7, {}) &&
                        f.session.tasks()->selected() == copier,
                    "An undiscovered LAN node consumed the selected tool");
            t.click("lansystem 3");
            require(!f.session.tasks()->selected() && f.session.tasks()->isLastTarget(copier) &&
                        f.session.fileCopier(copier) && *f.session.fileCopier(copier) == before,
                    "A visible LAN node did not dismiss File Copier without starting work");
            t.click("lan_title");
            t.click("filecopier_close " + std::to_string(copier.instance));
        }
        auto task = launchLanTool(t, "LAN_Probe");
        auto suffix = " " + std::to_string(task.instance);
        const auto progress = [&] { return f.session.lanDiscovery(task); };
        t.click("hud_lanview");
        const auto offerTarget = [&](std::uint32_t id) {
            t.click("lanprobe_border" + suffix);
            require(f.session.tasks()->selected() == task, "Probe border did not pick up the tool");
            const auto button = t.button("lansystem " + std::to_string(id));
            t.click(button->id());
        };
        const auto target = [&](std::uint32_t id, int budget) {
            offerTarget(id);
            require(progress() && progress()->phase == LanDiscoveryPhase::Targeted && progress()->required == budget &&
                    !f.session.tasks()->selected(), "LAN View did not stage a selected probe target");
        };
        const auto finish = [&] {
            for (unsigned i = 0; i < 40 && progress() && progress()->phase != LanDiscoveryPhase::Finished; ++i) t.frame();
            require(progress() && progress()->phase == LanDiscoveryPhase::Finished, "Probe did not finish both work stages");
        };
        if (name == "lan-probe-default" && !restore) {
            target(3, 70);
            const auto beforePending = topology();
            t.click("worldmap_connect");
            require(!f.session.state()->connected, "The pending Probe fixture did not disconnect");
            t.frame();
            require(progress() && progress()->phase == LanDiscoveryPhase::Scanning && progress()->completed == 0 &&
                    topology() == beforePending, "Disconnect retired a pending Probe before its startup tick");
            t.frame();
            require(!progress() && !t.desktop.buttons().get("lanprobe_border" + suffix) && topology() == beforePending,
                    "A disconnected Probe consumed work after its startup tick");
            t.click("disconnectedscreen_click 0 127.0.0.1");
            t.wait(12);
            t.connect(lanAddress);
            task = launchLanTool(t, "LAN_Probe");
            suffix = " " + std::to_string(task.instance);
            t.click("hud_lanview");
            for (const auto phase : {LanDiscoveryPhase::Scanning, LanDiscoveryPhase::ScanningLinks}) {
                target(3, 70);
                t.frame();
                if (phase == LanDiscoveryPhase::ScanningLinks) t.frame();
                require(progress() && progress()->phase == phase && progress()->completed == 0,
                        "Probe did not reach the requested stage before accumulating work");
                const auto before = topology();
                t.home();
                require(!progress() && !t.desktop.buttons().get("lanprobe_border" + suffix) && topology() == before,
                        "Disconnect at zero work left the Probe active or changed the LAN graph");
                t.connect(lanAddress);
                task = launchLanTool(t, "LAN_Probe");
                suffix = " " + std::to_string(task.instance);
                t.click("hud_lanview");
            }
            target(20, 70); finish();
            require(link(2) == 0 && link(4) == 2,
                    "Probe used the far endpoint to reach the target and read missing link parameters");
            offerTarget(3);
            require(progress()->phase == LanDiscoveryPhase::Finished && progress()->completed == 0 &&
                    t.button("lanprobe_progress" + suffix)->bounds.w == 120,
                    "Retargeting finished Probe cleared the displayed result");
            t.frame();
            require(progress()->phase == LanDiscoveryPhase::Idle && link(0) == 0,
                    "Finished Probe did not discard its replacement target");
        }
        target(blocked ? 20 : 3, custom || failing ? 20 : 70);
        if (failing) {
            bool failed = false;
            for (unsigned i = 0; i < 15 && !failed; ++i) {
                t.desktop.update(f.now += 110);
                failed = t.desktop.takeError().has_value();
            }
            require(failed && !progress() && link(0) == 0 && link(4) == 0 &&
                        visibility(7) == 0 && visibility(49) == 0,
                    "Failed or inaccessible probe published a staged link or neighbor");
            continue;
        }
        if (missing) {
            t.wait(5);
            require(progress() && progress()->phase == LanDiscoveryPhase::Unavailable && link(0) == 0 && link(1) == 0,
                    "Probe invented parameters for an unresolved link");
            continue;
        }
        if (name == "lan-probe-default") {
            const auto bar = t.button("lanprobe_progress" + suffix);
            t.frame();
            t.frame();
            require(progress() && progress()->phase == LanDiscoveryPhase::ScanningLinks &&
                        progress()->completed == 0 && bar->bounds.w == 8 && link(0) == 0,
                    "Probe replaced the system work on the tick that started its link stage");
            desktopCapture(renderer, t, root / "lan-probe-stage-transition.bmp");
            t.frame();
            require(progress()->completed == 10 && bar->bounds.w == 66,
                    "Probe did not switch the strip to link work on the next tick");
            desktopCapture(renderer, t, root / "lan-probe-link-work.bmp");
        }
        for (unsigned i = 0; i < 12 && progress() &&
             (progress()->phase != LanDiscoveryPhase::ScanningLinks || !progress()->completed); ++i) t.frame();
        require(progress() && progress()->phase == LanDiscoveryPhase::ScanningLinks && progress()->completed > 0 &&
                progress()->required == (custom ? 30 : 100) && link(custom ? 1 : 0) == 3 &&
                visibility(custom ? 17 : 7) == 1, "Probe did not publish the first eligible link and unknown far end");
        if (name == "lan-probe-default")
            require(link(5) == 3 && link(6) == 3, "Probe failed to reveal both parallel links and the loopback in one tick");
        t.desktop.draw();
        const auto farEnd = t.button(custom ? "lansystem 17" : "lansystem 7");
        require(farEnd->caption == "Unknown", "LAN View did not show the discovered far end");
        t.click(farEnd->id());
        require(farEnd->caption == "Unknown" && t.button("lan_node_preview")->caption == "Hub" &&
                t.button("lan_connect")->bounds.w == 0 && f.session.lanPath().size() == 1,
                "Inspecting the far end of a new link made it navigable");
        if (!partial || restore) {
            finish();
            require(link(1) == (custom ? 3 : 2) && link(0) == (custom ? 0 : 3) &&
                    visibility(17) == (custom ? 1 : 0), "Probe confused partial discovery with a full link");
            if (!custom && !partial) {
                t.frame();
                target(7, 70);
                for (unsigned i = 0; i < 5; ++i) t.frame();
                require(progress() && progress()->phase == LanDiscoveryPhase::Scanning && visibility(7) == 1,
                        "Unknown node was identified before the system work budget");
                finish();
                require(visibility(7) == 2 && link(2) == 3 && link(3) == 1 && visibility(31) == 0,
                        "Probe lost system identification, forward mask or late link");
                require(link(7) == 1, "Below-difficulty Probe did not record the first endpoint");
                t.desktop.draw();
                desktopCapture(renderer, t, root / "lan-probe-entry-finished.bmp");
                t.frame();
                target(20, 70);
                t.wait(5);
                require(progress() && progress()->phase == LanDiscoveryPhase::Unavailable && link(4) == 2,
                        "An accessible target with missing parameters did not report unavailable");
                t.click("lansystem 7"); t.click("lan_connect");
                require(t.button("messagescreen_subtitle")->caption == "Internal hub" && !f.session.remotePrincipal(),
                        "Discovered link did not allow ordinary hub traversal");
                t.click("hud_lanview");
                target(57, 70);
                finish();
                require(link(7) == 2, "The second endpoint did not replace the first observation");
                t.click("lan_connect");
                require(f.session.lanPath().back() == 7 && f.session.currentLanNode()->id == 7,
                        "Below-difficulty probes from opposite ends opened the direct hop");
            }
            t.click("lanprobe_close" + suffix); t.frame();
        }
        t.home();
        require(!progress(), "Probe task survived close or disconnect during work");
        if (!restore) f.session.save(*f.shared->sessions, *f.shared->content);
    }
    std::cout << "Selected LAN probes, two-stage discovery, traversal and saved continuation passed\n";
}

void openMarketMenu(Tour &t, const std::string &market) {
    t.connect(market);
    require(t.button("messagescreen_maintitle")->caption == "Stock Market", "Market welcome is missing");
    t.click("messagescreen_click 1 " + market);
    t.wait(12);
}
void marketSignIn(Tour &t, const std::string &market) {
    openMarketMenu(t, market);
    t.click("menuscreentext 0 4 " + market);
}
void stockMarketAdministration(Tour &t, const std::string &market, bool denyLogs) {
    auto &session = t.f.session;
    marketSignIn(t, market);
    t.click("useridscreen_name");
    t.text("operator");
    t.click("useridscreen_code");
    t.text("fixture-market-code");
    t.click("useridscreen_proceed");
    t.wait(12);
    const RemotePrincipal expected{"operator", 1};
    require(session.remotePrincipal() && *session.remotePrincipal() == expected,
            "Market operator login did not grant security level 1");
    const auto admin = "menuscreentext 1 8 " + market;
    t.click(admin);
    t.wait(12);
    const auto logs = "menuscreentext 0 10 " + market;
    const auto back = "menuscreentext 1 5 " + market;
    require(t.button("menuscreen_subtitle")->caption == "Market administration" &&
                !t.desktop.buttons().get("menuscreentext 0 9 " + market),
            "Market administration menu or its native route changed");
    const auto &bank = session.state()->findComputer(market)->logs;
    require(bank.has_value(), "Market operator login needs a canonical log bank");
    const auto before = *bank;
    t.click(logs);
    if (denyLogs) {
        require(!session.permitsRemote(RemoteOperation::ReadLogs) && t.desktop.buttons().get(logs) &&
                    !t.desktop.buttons().get("logscreen_close"),
                "Market administration bypassed the selected log permission");
    } else {
        const auto view = session.remoteComputerLogs();
        require(view && view->address == market && view->logs == before && !before.entries().empty() &&
                    t.button("logscreen_maintitle")->caption == "Fixture Stock Market" &&
                    t.button("logscreen_subtitle")->caption == "Access Logs" && !t.desktop.buttons().get(logs),
                "Market did not open its own canonical log bank");
        t.click("logscreen_close");
        t.wait(12);
        require(t.button(logs)->caption == "Access logs" && !t.desktop.buttons().get("logscreen_close") &&
                    session.remotePrincipal() && *session.remotePrincipal() == expected,
                "Market Logs did not return to administration with the same grant");
    }
    t.click(back);
    t.wait(12);
    require(t.button(admin)->caption == "Administration" && !t.desktop.buttons().get(back) &&
                session.remotePrincipal() && *session.remotePrincipal() == expected,
            "Market administration did not return to the authenticated menu");
    t.home();
    require(!session.remotePrincipal() && !t.desktop.buttons().get(admin) && !t.desktop.buttons().get("logscreen_close"),
            "Market operator scope survived disconnect");
}
void verifyStockPricePlot(Tour &tour) {
    tour.desktop.draw();
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
        SDL_RenderReadPixels(&tour.renderer, nullptr), SDL_DestroySurface);
    check(bool(pixels));
    const auto ink = tour.f.shared->assets->theme.color("TitleText").rgb();
    constexpr std::array oldestToNewest{101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 120, 91};
    for (std::size_t i = 0; i < oldestToNewest.size(); ++i) {
        const int x = 148 + 27 * int(i);
        const int y = 149 + 66 * (150 - oldestToNewest[i]) / 150;
        std::uint8_t r, g, b, a;
        check(SDL_ReadSurfacePixel(pixels.get(), x, y, &r, &g, &b, &a));
        require(r == ink.r && g == ink.g && b == ink.b && a == 255,
                "Market chart lost price or chronological position at slot " + std::to_string(i + 1));
    }
    std::uint8_t r, g, b, a;
    check(SDL_ReadSurfacePixel(pixels.get(), 445, 170, &r, &g, &b, &a));
    require(r != ink.r || g != ink.g || b != ink.b, "Market chart ink filled an area outside the line");
    check(SDL_RenderPresent(&tour.renderer));
}

void stockMarketJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                        const fs::path &base, const fs::path &font, bool restricted) {
    Fixture f(root, data, base, font, restricted ? "stock-restricted" : "stock-default");
    Tour t(renderer, f);
    auto &session = f.session;
    const auto market = session.state()->initializedWorld->roles.at(InitializedComputerRole::StockMarket);
    if (restricted) {
        auto captured = *session.state();
        captured.initializedWorld->roles.erase(InitializedComputerRole::StockMarket);
        recoverStockMarketRole(*f.shared->content, captured);
        require(captured.sameWorld(*session.state()), "Market replacement did not recover the relocated saved site");
    }
    openMarketMenu(t, market);
    const auto information = "menuscreentext 2 0 " + market;
    const auto login = "menuscreentext 0 4 " + market;
    const auto registration = "menuscreentext 1 2 " + market;
    require(t.button(information)->caption == "Information" &&
                t.button(login)->bounds.y < t.button(registration)->bounds.y &&
                t.button(registration)->bounds.y < t.button(information)->bounds.y,
            "Market public menu rows are missing or out of order");
    const auto beforeInformation = *session.state();
    t.click(information);
    t.wait(20);
    require(t.button("messagescreen_maintitle")->caption == "Stock Market" &&
                !t.desktop.buttons().get(information),
            "Market Information did not reopen the welcome page");
    const auto body = t.button("messagescreen_message")->caption;
    require(body.find("guest as both username and password") != std::string::npos &&
                body.find("Register an account to trade shares") != std::string::npos,
            "Market Information omitted guest credentials or trading eligibility");
    t.click("messagescreen_click 1 " + market);
    t.wait(12);
    auto afterInformation = *session.state();
    afterInformation.date = beforeInformation.date;
    require(afterInformation.sameWorld(beforeInformation) && !session.remotePrincipal(),
            "Market Information changed world facts or granted authority");
    require(t.button(information)->caption == "Information", "Market Information OK did not return to the public menu");
    t.click(login);
    require(session.state()->findComputer(market)->loginDifficulty == 120, "Market UserID lost its saved difficulty");
    const auto enterCode = [&](std::string code) {
        t.click("useridscreen_code");
        t.key(SDLK_ESCAPE);
        t.text(code);
        t.click("useridscreen_proceed");
        t.wait(12);
    };
    t.click("useridscreen_name");
    t.text("guest");
    enterCode("incorrect");
    require(!session.remotePrincipal(), "Market granted incorrect credentials");
    enterCode("guest");
    require(session.remotePrincipal() && session.remotePrincipal()->security == 10,
            "Market login failed to grant guest security");
    const auto admin = "menuscreentext 1 8 " + market;
    t.click(admin);
    require(!session.permitsRemote(RemoteOperation::AdministerHost) && t.desktop.buttons().get(admin) &&
                !t.desktop.buttons().get("menuscreentext 0 10 " + market),
            "Market administration admitted the guest account");
    const auto quotes = "menuscreentext 0 7 " + market;
    t.click(quotes);
    if (restricted) {
        require(!session.permitsRemote(RemoteOperation::BrowseStocks) &&
                    !t.desktop.buttons().get("stock_market_row 0") && t.desktop.buttons().get(quotes),
                "Market opened quotes after the selected provider denied access");
        t.home();
        stockMarketAdministration(t, market, true);
        return;
    }
    const auto companies = session.state()->companyWorld->companies;
    const auto finances = session.state()->financial;
    const auto randomSeed = session.state()->randomSeed;
    require(t.button("stock_market_row 0")->caption.starts_with("Fixture Company"), "Market lost native company index order");
    t.click("stock_market_filter");
    t.text("mArKeT fIXtUrE");
    t.key(SDLK_RETURN);
    t.frame();
    require(t.button("stock_market_row 0")->caption == "Market Fixture 101    91c    -24%" &&
                t.button("stock_market_row 13")->caption.starts_with("Market Fixture 114"),
            "Filtered quotes lost case folding, listed-company order, January change or the 14-row limit");
    t.click("stock_market_next");
    t.frame();
    require(t.button("stock_market_row 0")->caption.starts_with("Market Fixture 115") &&
                !t.button("stock_market_row 1")->bounds.w && !t.button("stock_market_next")->bounds.w,
            "Market did not show the last matching row on the next page");
    const auto ticker = root / "ticker";
    t.click("stock_market_filter");
    t.text(" draft");
    const auto filter = t.button("stock_market_filter");
    const auto beforeReload = f.record();
    t.reload(ticker, "invalid.json");
    require(t.desktop.takeError().has_value() && t.desktop.messages().visible() && !t.desktop.buttons().get("partial") &&
                t.desktop.buttons().contains(filter) && filter->caption == "mArKeT fIXtUrE draft",
            "Rejected market layout lost the draft or published controls");
    t.click("msgbox_close");
    t.click("stock_market_filter");
    t.reload(ticker, "replacement.json");
    require(t.button("query")->caption == filter->caption && t.desktop.buttons().highlighted() == t.button("query"),
            "Market replacement lost the focused filter draft");
    t.reload(ticker, "original.json");
    require(t.button("stock_market_filter")->caption == filter->caption &&
                t.button("stock_market_row 0")->caption.starts_with("Market Fixture 115") && f.record() == beforeReload,
            "Market reload submitted the draft, lost the page or changed the session");
    const int year = GameDate(session.state()->date).fields().year;
    t.click("stock_market_row 0");
    t.frame();
    require(!t.button("stock_market_row 0")->bounds.w, "Market detail left quote rows active");
    require(!session.canTradeStocks() && !t.button("stock_market_buy")->bounds.w &&
                !t.button("stock_market_sell")->bounds.w && !t.button("stock_market_position")->bounds.w,
            "Guest quote access published trading controls or holdings");
    constexpr std::array months{"January", "December", "November", "October", "September", "August",
        "July", "June", "May", "April", "March", "February"};
    constexpr std::array prices{91, 120, 110, 109, 108, 107, 106, 105, 104, 103, 102, 101};
    for (std::size_t i = 0; i < months.size(); ++i) {
        const auto fact = t.button("stock_market_month " + std::to_string(i + 1));
        const auto expected = std::string(months[i]) + " " + std::to_string(year - (i > 0)) +
            "    " + std::to_string(prices[i]) + "c";
        require(fact->bounds.w && fact->caption == expected, "Market detail lost the saved quote or year at " + expected);
    }
    verifyStockPricePlot(t);
    t.reload(ticker, "replacement.json");
    require(t.desktop.buttons().get("ticker") && !t.desktop.buttons().get("order"), "Guest detail gained trading controls");
    t.reload(ticker, "original.json");
    verifyStockPricePlot(t);
    t.click("stock_market_back");
    t.frame();
    require(t.button("stock_market_row 0")->caption.starts_with("Market Fixture 115"),
            "Returning from a company lost the filtered page");
    t.click("stock_market_back");
    t.wait(12);
    require(t.button(quotes)->caption == "Browse quotes" && session.remotePrincipal(),
            "Market Back lost the authenticated menu");
    t.click(quotes);
    t.home();
    require(!session.remotePrincipal() && !t.desktop.buttons().get("stock_market_row 0") &&
                session.state()->companyWorld->companies == companies && session.state()->financial == finances &&
                session.state()->randomSeed == randomSeed,
            "Market browsing mutated world facts or retained authority after disconnect");
    stockMarketAdministration(t, market, false);
}
void stockRegistrationJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
        const fs::path &base, const fs::path &font, bool custom, bool restore) {
    const std::string fixture = custom ? "stock-registration-custom" : "stock-registration";
    Fixture f(root, data, base, font, fixture, {}, restore ? std::optional(Fixture::Restore{}) : std::nullopt);
    Tour t(renderer, f);
    auto &session = f.session;
    constexpr auto role = InitializedComputerRole::StockMarket;
    const auto market = session.state()->initializedWorld->roles.at(role);
    const auto accounts = [&] { return session.state()->findComputer(market)->accounts(role); };
    const auto enter = [&](const char *field, std::string text) {
        t.click(field);
        t.key(SDLK_ESCAPE);
        if (!text.empty()) t.text(text);
    };
    const RemotePrincipal expected{custom ? "Lua market user" : "guest", custom ? 6 : 3};
    const std::string password = custom ? "selected-market-key" : "";
    if (!restore) {
        t.connect(market);
        t.click("messagescreen_click 1 " + market);
        t.wait(12);
        const auto registerButton = "menuscreentext 1 2 " + market;
        const auto old = accounts();
        const auto codes = session.state()->codes;
        t.click(registerButton);
        require(t.button("stock_registration_name")->caption == "New market user" &&
                    t.button("stock_registration_password")->caption.empty() &&
                    t.button("stock_registration_confirm")->caption.empty(),
                "Stock form did not isolate the initial name from the two masked editors");
        t.click("stock_registration_cancel");
        t.wait(12);
        require(!session.remotePrincipal() && accounts() == old && session.state()->codes == codes &&
                    t.button(registerButton)->caption == "Create an account",
                "Cancel changed saved market facts");
        t.click(registerButton);
        enter("stock_registration_name", "guest");
        const std::string prefix(32, 'p');
        enter("stock_registration_password", prefix + "a");
        enter("stock_registration_confirm", prefix + "b");
        t.click("stock_registration_submit");
        require(t.desktop.messages().visible() && !session.remotePrincipal() && accounts() == old &&
                    session.state()->codes == codes,
                "Market compared truncated passwords or published a declined account");
        t.desktop.messages().close();

        auto stale = session.prepareStockRegistration("discarded", "discarded", "discarded", *f.shared->content);
        require(stale.has_value(), "Market did not prepare a stale-publication fixture");
        t.home();
        bool rejected = false;
        try { session.commitStockRegistration(*stale, *f.shared->content); }
        catch (const std::logic_error &) { rejected = true; }
        require(rejected && accounts() == old && session.state()->codes == codes,
                "Disconnected market request changed account facts");

        t.connect(market);
        t.click("messagescreen_click 1 " + market);
        t.wait(12);
        // A map caller may have no remembered market link.
        std::erase(session.state()->links, market);
        t.click(registerButton);
        enter("stock_registration_name", "guest");
        t.click("stock_registration_submit");
        require(session.remotePrincipal() && *session.remotePrincipal() == expected &&
                    accounts().size() == old.size() + 1 &&
                    accounts().back() == SessionComputerAccount{expected.name, password, expected.security} &&
                    session.state()->links.front() == market,
                "Market registration did not publish the record, link and immediate grant together");
        const auto code = "NAME:'" + expected.name + "', CODE:'" + password + "'";
        require(session.state()->codes.back() == SessionCode{market, code} &&
                    !t.desktop.buttons().get("stock_registration_password"),
                "Market registration lost the code or retained the password form");
        if (custom) {
            t.click("stock_registration_continue");
        } else {
            const auto before = f.record();
            t.reload(root / "enroll", "replacement.json");
            require(t.desktop.buttons().get("finish") && !t.desktop.buttons().get("join-password") &&
                        f.record() == before && session.remotePrincipal() && *session.remotePrincipal() == expected,
                    "Reloading confirmation repeated registration or lost the grant");
            t.reload(root / "enroll", "original.json");
            require(t.desktop.buttons().get("stock_registration_continue") && f.record() == before,
                    "Restoring confirmation repeated registration");
            t.key(SDLK_RETURN);
        }
        t.wait(12);
        require(t.button("menuscreentext 0 7 " + market)->caption == "Browse quotes",
                "Registration confirmation did not open the signed-in menu");
        t.home();
        if (!custom) {
            t.connect(market);
            t.click("messagescreen_click 1 " + market);
            t.wait(12);
            t.click(registerButton);
            enter("stock_registration_name", "");
            t.click("stock_registration_submit");
            require(session.remotePrincipal() && *session.remotePrincipal() == RemotePrincipal{"", 3} &&
                        accounts().back() == SessionComputerAccount{"", "", 3},
                    "Cleared market name did not produce the empty account and grant");
            t.click("stock_registration_continue");
            t.wait(12);
            t.home();
        }
        f.session.save(*f.shared->sessions, *f.shared->content);
        return;
    }
    const auto restored = accounts();
    require(std::ranges::find(restored, SessionComputerAccount{expected.name, password, expected.security}) != restored.end() &&
                !session.remotePrincipal(), "Restored market lost the account or retained the immediate grant");
    marketSignIn(t, market);
    enter("useridscreen_name", expected.name);
    enter("useridscreen_code", password);
    t.click("useridscreen_proceed");
    t.wait(12);
    require(session.remotePrincipal() && *session.remotePrincipal() == expected,
            "Restored UserID did not match the saved Name and Password together");
    t.home();
    if (!custom) {
        marketSignIn(t, market);
        enter("useridscreen_name", "");
        enter("useridscreen_code", "");
        t.click("useridscreen_proceed");
        t.wait(12);
        require(session.remotePrincipal() && *session.remotePrincipal() == RemotePrincipal{"", 3},
                "Market UserID could not reopen the saved empty Name and Password");
        t.home();
    }
}
void stockTradingJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
        const fs::path &base, const fs::path &font, bool custom, bool restore) {
    Fixture f(root, data, base, font, custom ? "stock-trading-custom" : "stock-trading", {},
              restore ? std::optional(Fixture::Restore{}) : std::nullopt);
    Tour t(renderer, f);
    auto &session = f.session;
    auto &state = *session.state();
    const auto market = state.initializedWorld->roles.at(InitializedComputerRole::StockMarket);
    constexpr auto company = "Market Fixture 101";
    marketSignIn(t, market);
    t.click("useridscreen_name");
    t.text("operator");
    t.click("useridscreen_code");
    t.text("fixture-market-code");
    t.click("useridscreen_proceed");
    t.wait(12);
    require(session.canTradeStocks(), "Market operator cannot trade");
    t.click("menuscreentext 0 7 " + market);
    t.click("stock_market_filter");
    t.text(company);
    t.key(SDLK_RETURN);
    t.frame();
    const auto expected = custom ? StockHolding{4, 200} : StockHolding{20, 1819};
    if (restore)
        require(t.button("stock_market_row 0")->caption.ends_with(std::to_string(expected.shares) + " held"),
                "Market quote did not reopen the saved quantity");
    const auto beforeChart = std::tuple{state.stockHoldings, state.account, state.financial, state.randomSeed};
    t.click("stock_market_row 0");
    t.frame();
    require(t.button("stock_market_buy")->bounds.w && t.button("stock_market_sell")->bounds.w,
            "Market detail lost its trade controls");
    verifyStockPricePlot(t);
    require(std::tie(state.stockHoldings, state.account, state.financial, state.randomSeed) == beforeChart,
            "Viewing the stock chart changed positions, money or RNG");
    const auto before = state.account.logs.entries().size();
    const auto clickTrade = [&](const char *button) {
        t.click(button);
        t.frame();
        require(!t.desktop.messages().visible(), "Market trade reported an unexpected error");
    };
    const auto verify = [&](StockHolding holding, std::int32_t balance, std::string_view caption) {
        require(state.stockHoldings.at(company) == holding && state.account.balance == balance &&
                    t.button("stock_market_position")->caption == caption,
                "Market holdings, selected account balance or position caption changed");
        const auto *bank = state.findFinancialBank(Test::companyInternal);
        require(bank && std::get<PlayerFinancialAccount>(bank->find(-17)->value).balance == 2000,
                "Market trade modified the additional account used for affordability");
    };
    if (restore) {
        verify(expected, custom ? 800 : -820, custom ?
            "4 shares    Paid 200c    Value 364c    Profit 164c" :
            "20 shares    Paid 1819c    Value 1820c    Profit 1c");
        if (!custom) {
            clickTrade("stock_market_sell");
            verify({10, 909}, 90, "10 shares    Paid 909c    Value 910c    Profit 1c");
            clickTrade("stock_market_sell");
            verify({}, 1000, "0 shares    Paid 0c    Value 0c    Profit 0c");
            require(state.account.logs.entries().size() == before + 2, "Market sales lost their paired receipts");
        } else {
            state.worldSchedule->insert(WorldEventKind::CompanyGrowth, state.date - 1);
            state.worldNextUpdate = state.date - 1;
            auto growth = session.prepareWorldUpdate();
            session.commitSecurity(growth);
            t.frame();
            verify(expected, 800, "4 shares    Paid 200c    Value 4c    Profit -196c");
            const auto position = t.button("stock_market_position");
            t.reload(root / "ticker", "original.json");
            require(t.button("stock_market_position") != position, "Market did not reload after growth");
            verify(expected, 800, "4 shares    Paid 200c    Value 4c    Profit -196c");
            verifyStockPricePlot(t);
            require(state.account.logs.entries().size() == before, "Price refresh repeated the saved purchase");
        }
        t.home();
        return;
    }
    clickTrade("stock_market_sell");
    require(state.account.balance == 1000 && state.stockHoldings.empty() &&
                state.account.logs.entries().size() == before, "Selling an empty position altered the account");
    if (custom) {
        clickTrade("stock_market_buy");
        verify(expected, 800, "4 shares    Paid 200c    Value 364c    Profit 164c");
        require(state.account.logs.entries().size() == before + 1, "Replacement trade lost its receipt");
    } else {
        const auto fines = state.missions.size();
        auto stale = session.prepareStockTrade(company, StockTradeSide::Buy, *f.shared->content);
        require(stale.has_value(), "Market did not prepare a stale buy fixture");
        clickTrade("stock_market_buy");
        bool declined = false;
        try { session.commitStockTrade(*stale, *f.shared->content); } catch (const std::logic_error &) { declined = true; }
        require(declined && state.stockHoldings.at(company) == StockHolding{10, 910} &&
                    state.account.balance == 90, "Stale market buy published an extra trade");
        const auto ticker = root / "ticker";
        const auto bought = f.record();
        t.reload(ticker, "replacement.json");
        const auto order = t.button("order");
        t.click("order");
        require(t.desktop.takeError().value_or("").find("Rejected proposed holding") != std::string::npos &&
                    t.desktop.messages().visible() && t.desktop.buttons().contains(order) && f.record() == bought,
                "Failed position draw published a trade or discarded the old detail");
        t.click("msgbox_close");
        t.reload(ticker, "original.json");
        require(f.record() == bought && state.account.logs.entries().size() == before + 1,
                "Quote refresh or reload repeated a purchase");
        verifyStockPricePlot(t);
        verify({10, 910}, 90, "10 shares    Paid 910c    Value 910c    Profit 0c");
        clickTrade("stock_market_buy");
        clickTrade("stock_market_buy");
        verify({30, 2730}, -1730, "30 shares    Paid 2730c    Value 2730c    Profit 0c");
        require(state.missions.size() == fines + 2, "Market did not compose the selected overdraft fines");
        const auto afterBuys = state.account.logs.entries().size();
        clickTrade("stock_market_buy");
        require(state.account.logs.entries().size() == afterBuys, "Insufficient market funds wrote a receipt");
        verify({30, 2730}, -1730, "30 shares    Paid 2730c    Value 2730c    Profit 0c");
        clickTrade("stock_market_sell");
        // The rounded binary80 fraction falls below 1820 before truncation.
        verify(expected, -820, "20 shares    Paid 1819c    Value 1820c    Profit 1c");
        require(state.account.logs.entries().size() == afterBuys + 1, "Market sale lost its receipt");
    }
    t.home();
    session.save(*f.shared->sessions, *f.shared->content);
}
void previewRegistration(Tour &t, const fs::path &pack) {
    const auto before = t.f.record();
    const auto original = t.button("bank_registration_confirm");
    auto &desktop = t.desktop;
    t.reload(pack, "unmasked.json");
    require(desktop.takeError().value_or("").find("Incorrect masking") != std::string::npos &&
                desktop.messages().visible() && desktop.buttons().contains(original) &&
                !desktop.buttons().get("visible") && t.f.record() == before,
            "An unmasked replacement accepted the password or lost the form");
    t.click("msgbox_close");
    t.click("bank_registration_confirm");
    t.reload(pack, "replacement.json");
    require(!desktop.buttons().contains(original) && desktop.buttons().highlighted() == t.button("join-confirm") &&
                t.button("join-name")->caption == "Reserve Fund" && t.f.record() == before,
            "Replacement lost the focused registration field or changed the world");
    t.key(SDLK_TAB);
    require(desktop.buttons().highlighted() == t.button("join-name"), "Replacement lost its Tab order");
    t.key(SDLK_RETURN);
    require(desktop.takeError().value_or("").find("Incomplete bank confirmation") != std::string::npos &&
                desktop.messages().visible() && desktop.buttons().get("join") && !t.f.session.remotePrincipal() &&
                t.f.record() == before,
            "Broken confirmation published a grant, consumed RNG or lost editable controls");
    t.click("msgbox_close");
    t.reload(pack, "original.json");
    require(desktop.buttons().get("bank_registration_submit") && !desktop.buttons().get("join") &&
                t.f.record() == before, "Failed confirmation prevented a retry");
}

void bankOpeningJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                        const fs::path &base, const fs::path &font, bool custom, bool restore) {
    Fixture f(root, data, base, font, custom ? "bank-opening-custom" : "bank-opening", {},
              restore ? std::optional(Fixture::Restore{}) : std::nullopt);
    Tour t(renderer, f);
    auto &session = f.session;
    session.state()->speed = 1;
    session.state()->worldNextUpdate = session.state()->date + 1000;
    const std::string bank = Test::companyInternal;
    const auto open = "menuscreentext 1 4 " + bank;
    const auto manage = "menuscreentext 2 2 " + bank;
    const std::string holder = custom ? "Alternate holding" : "Reserve Fund";
    const auto password = "reserve-bank-fixture-password";
    const auto enter = [&](const std::string &id, std::string_view value) {
        t.click(id);
        t.key(SDLK_ESCAPE);
        t.text(std::string(value));
    };
    t.connect(bank);
    t.wait(12);
    if (!restore) {
        const auto initial = session.state()->account;
        const auto links = *session.state()->financial->playerAccounts;
        const auto initialSeed = session.state()->randomSeed;
        const auto codes = session.state()->codes;
        t.click(open);
        t.click("bank_registration_cancel");
        t.wait(12);
        require(t.desktop.buttons().get(open) && !session.remotePrincipal() &&
                *session.state()->financial->playerAccounts == links, "Bank opening cancel changed account ownership");

        auto stale = session.prepareBankAccountOpening("Stale", password, password, *f.shared->content);
        require(stale.has_value(), "Bank did not stage a checked opening");
        t.home();
        bool rejected = false;
        try { session.commitBankAccountOpening(*stale, *f.shared->content); }
        catch (const std::logic_error &) { rejected = true; }
        require(rejected && *session.state()->financial->playerAccounts == links &&
                session.state()->codes == codes && session.state()->randomSeed == initialSeed,
                "Disconnected bank opening published account facts or RNG");
        t.connect(bank);
        t.wait(12);
        t.click(open);
        enter("bank_registration_name", "Reserve Fund");
        enter("bank_registration_password", password);
        enter("bank_registration_confirm", "different");
        t.click("bank_registration_submit");
        require(t.desktop.messages().visible() && !session.remotePrincipal() &&
                *session.state()->financial->playerAccounts == links && session.state()->randomSeed == initialSeed,
                "Invalid bank fields published an account or consumed RNG");
        t.desktop.messages().close();

        enter("bank_registration_confirm", password);
        if (!custom) previewRegistration(t, root / "enroll");
        SessionRandom expected(initialSeed);
        const auto increment = custom ? 0u : static_cast<std::uint32_t>(expected.draw(0, INT32_MAX) * (999999.0 / 0x1p31));
        const auto number = custom ? 7 : std::bit_cast<std::int32_t>(
            static_cast<std::uint32_t>(INT32_MAX) + increment);
        t.click("bank_registration_submit");
        const auto ref = session.state()->financial->playerAccounts->back();
        require(ref == FinancialAccountReference{bank, number} &&
                session.state()->financial->playerAccounts->size() == links.size() + 1 &&
                session.state()->findFinancialBank(bank)->previousNumber() == number &&
                session.state()->codes.back() == SessionCode{bank, userIdAccessCode(std::to_string(number), password)} &&
                session.state()->account == initial && session.state()->randomSeed == expected.state() &&
                !t.desktop.buttons().get("bank_registration_password"),
                "Bank opening split its account, cursor, access code or immediate authentication");

        const auto selected = preparePlayerAccountSelection(*f.shared->content, *session.state(), ref);
        const auto reopened = decodeSessionRecord(encodeSessionRecord(selected, *f.shared->content),
                                                  selected.profile, *f.shared->content);
        require(reopened.sameWorld(selected) && reopened.account.number == number && reopened.account.bank == bank &&
                reopened.findFinancialBank(bank)->find(number)->holder == holder &&
                reopened.financialAccount(ref)->owner == holder, "Switching to the opened account lost its holder");
        t.click("bank_registration_continue");
    } else {
        const auto &ref = session.state()->financial->playerAccounts->back();
        t.click(manage);
        enter("useridscreen_name", std::to_string(ref.number));
        enter("useridscreen_code", password);
        t.click("useridscreen_proceed");
    }
    t.wait(12);
    const auto account = session.remoteBankAccount();
    require(account && account->owner == holder && account->balance == (custom ? 75 : 0) &&
            account->loan == (custom ? 4 : 0) && session.remotePrincipal()->security == 3 &&
            t.desktop.buttons().get("bank_option0"), "Opened account did not sign into the correct customer menu");
    t.click("bank_option0");
    t.wait(12);
    require(t.button("accountscreen_accountname")->caption == holder,
            "Account overview used the Player handle or numeric login as holder");
    t.home();
    if (restore) return;

    if (!custom) {
        t.connect(bank);
        t.wait(12);
        const auto seed = session.state()->randomSeed;
        const auto duplicate = session.prepareBankAccountOpening(holder, password, password, *f.shared->content);
        require(!duplicate && session.state()->randomSeed == seed && !session.remotePrincipal(),
                "Existing account holder was accepted or drew a new number");
        t.home();
    }
    session.save(*f.shared->sessions, *f.shared->content);
}

enum class ServiceJourney { All, Router, Scan, Probe, StockMarket, StockRestricted, Registration, CustomRegistration, BankOpening, CustomBankOpening,
                            Trading, CustomTrading, FixedNotices, CustomFixedNotices, Introversion, RestrictedIntroversion,
                            Protovision, RestrictedProtovision, Andromeda, PlotPersonal };
enum class SimulationTest { Standard, Failed, Declined, Save, Reopen };
void plotPersonalJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                         const fs::path &base, const fs::path &font, bool restore) {
    using MailStatus = SessionPersonalMail::Status;
    Fixture f(root, data, base, font, "plot-personal", {}, restore ? std::optional(Fixture::Restore{}) : std::nullopt);
    if (!restore) {
        auto &state = *f.session.state();
        const auto *bank = &*state.findHost(personalAddress)->files;
        const auto retained = *bank;
        state.setCampaignProgramVersion("revelation", 0.1f);
        state.worldSchedule->insertPlotScene(state.date - 1, {2, 99});
        state.worldNextUpdate = state.date - 1;
        const auto before = state;
        bool rejected = false;
        try { (void)f.session.prepareWorldUpdate(); }
        catch (const std::exception &) { rejected = true; }
        require(rejected && state.sameWorld(before), "Failed scene published personal-computer or queue changes");
        auto event = std::ranges::find(state.worldSchedule->events, WorldEventKind::PlotScene, &WorldEvent::kind);
        event->plot->scene = 1;
        auto configured = f.session.prepareWorldUpdate();
        require(!state.findComputer(personalAddress)->layout && !state.findHost(sparePersonalAddress)->files &&
                    state.messages.size() == before.messages.size() && state.links == before.links &&
                    state.codes == before.codes && state.plotAgents.empty() && state.personalMail.empty() &&
                    state.findComputer(personalAddress)->logs == before.findComputer(personalAddress)->logs,
                "Prepared scene published personal-computer, mail or grant changes early");
        f.session.commitSecurity(configured);
        require(state.findComputer(personalAddress)->layout == ComputerLayout::PlotPersonal &&
                    state.findHost(personalAddress)->files && &*state.findHost(personalAddress)->files == bank && *bank == retained &&
                    state.findHost(sparePersonalAddress)->files &&
                    state.findHost(sparePersonalAddress)->files->memory().size() == 8 &&
                    state.findComputer(sparePersonalAddress)->layout == ComputerLayout::PlotPersonal &&
                    std::ranges::find(state.worldSchedule->events, WorldEventKind::PlotScene, &WorldEvent::kind) ==
                        state.worldSchedule->events.end(),
                "Scene did not retain the original bank or publish the second Agent's new bank");
        const auto &captured = state.findComputer(personalAddress)->logs->entries();
        require(captured.size() == 4 && captured.back().visible && captured.back().visible->date == before.date,
                "Scene log did not capture the dispatch date");
        state.worldSchedule->insertPlotScene(state.date - 1, {2, 5});
        state.worldNextUpdate = state.date - 1;
        const auto beforeAction = state;
        rejected = false;
        try { (void)f.session.prepareWorldUpdate(); }
        catch (const std::exception &) { rejected = true; }
        require(rejected && state.sameWorld(beforeAction), "Failed scene published Agent connection or file effects");
        event = std::ranges::find(state.worldSchedule->events, WorldEventKind::PlotScene, &WorldEvent::kind);
        event->plot->scene = 4;
        const auto beforeSuccess = state;
        auto routeInput = state;
        applyComputerActivity(*f.shared->content, routeInput);
        routeInput.worldSchedule.reset();
        SessionRandom routeRandom(routeInput.randomSeed);
        (void)routeRandom.draw(1, 20);
        routeInput.randomSeed = routeRandom.state();
        const auto routed = prepareNpcConnection(*f.shared->content, routeInput, 2, Test::companyInternal);
        auto acted = f.session.prepareWorldUpdate();
        require(state.sameWorld(beforeSuccess), "Prepared Agent scene changed the live world");
        f.session.commitSecurity(acted);
        require(state.randomSeed == routed.state.randomSeed, "Agent connection lost the preceding scene draw or nested RNG");
        require(state.route == beforeSuccess.route &&
                    state.findComputer(Test::companyInternal)->logs == routed.state.findComputer(Test::companyInternal)->logs,
                "Agent connection changed the Player route or lost its staged destination logs");
        require(&*state.findHost(personalAddress)->files == bank &&
                    bank->find(retained.entries()[0]->id) &&
                    bank->find(retained.entries()[0]->id)->data == retained.entries()[0]->data,
                "File deposit replaced the borrowed bank or changed its original file");
    }
    auto &state = *f.session.state();
    const auto *actor = state.findPerson(2);
    const auto &destinationLogs = state.findComputer(Test::companyInternal)->logs->entries();
    const auto &deposit = *state.findHost(personalAddress)->files;
    require(actor->remoteHost == personalAddress && actor->connection == SessionActorConnection{0, 0, {personalAddress}} &&
                destinationLogs.size() == 2 && destinationLogs[0].original && destinationLogs[1].original &&
                destinationLogs[0].original->type == 2 && destinationLogs[1].original->type == 3 &&
                destinationLogs[0].original->owner == actor->name && destinationLogs[1].original->owner == actor->name &&
                destinationLogs[0].original->source == destinationLogs[1].original->source &&
                std::ranges::find(campaignRelays, destinationLogs[0].original->source) != campaignRelays.end() &&
                deposit.memory().size() == 17 && deposit.at(1) && deposit.at(1)->data == FileData{"Wind archive", 1, 4, 2, 0, 1.25f, 0},
            "Agent connection logs, local reset or deposited file were lost on publication or restore");
    const auto &sceneLogs = state.findComputer(personalAddress)->logs->entries();
    require(sceneLogs.size() >= 4 && sceneLogs[0].visible && sceneLogs[0].original &&
                sceneLogs[0].visible->data[0] == "Edited fixture entry" &&
                sceneLogs[0].original->data[0] == "Original fixture entry" &&
                !sceneLogs[1].visible && sceneLogs[1].original == sceneLogs[0].original &&
                sceneLogs[2].visible && sceneLogs[3].visible,
            "Scene log append or restore disturbed the original slots");
    const auto loggedAt = sceneLogs[2].visible->date;
    const AccessLog calibration{loggedAt, "unknown", "unknown", 1, 0, {"Calibrated rain gauge.", {}, {}}};
    const AccessLog antenna{loggedAt, "127.0.0.1", " ", 1, 0, {"Checked antenna ballast.", {}, {}}};
    require(sceneLogs[2] == AccessLogPair{calibration, calibration} && sceneLogs[3] == AccessLogPair{antenna, antenna},
            "Scene log lost its append order, captured fields or independent original");
    require(state.plotAgents.size() == 2 && state.plotAgents.at("station-manager") == 2 &&
                state.plotAgents.at("relief-observer") == 1, "Scene roles lost their Person IDs");
    if (restore) {
        auto &order = state.actorWorld->order;
        const auto observer = std::ranges::find(order, SessionActorReference{PersonActor{1}});
        require(observer != order.end() && observer != order.begin(), "Fixture cannot change Agent traversal order");
        std::rotate(order.begin(), observer, observer + 1);
        state.findPerson(1)->ratings.uplinkScore = 99;
        state.findPerson(2)->ratings.uplinkScore = 1;
    }
    const SessionCode grantedCode{personalAddress, passwordAccessCode(personalCode)};
    const auto noticeIt = std::ranges::find(state.messages, "observatory@fixture", &SessionMessage::sender);
    require(noticeIt != state.messages.end(), "Scene did not publish its original welcome notice");
    const auto &notice = *noticeIt;
    const auto &agent = state.npcWorld->people.front();
    const auto &inbox = *state.findPerson(agent.person)->incomingMail;
    require(notice.sender == "observatory@fixture" && notice.to == "PLAYER" && notice.links == std::vector<std::string>{personalAddress} &&
                notice.codes == std::vector{grantedCode} && std::ranges::find(state.codes, grantedCode) != state.codes.end() &&
                std::ranges::find(state.links, personalAddress) != state.links.end() && state.findHost(personalAddress)->display == 1 &&
                (restore || (inbox.messages.size() == 1 && inbox.messages.front().to == "Zeta Observer" &&
                inbox.messages.front().links == notice.links && inbox.messages.front().codes == notice.codes)) &&
                agent.links == notice.links && agent.codes == notice.codes && state.npcWorld->people.back().codes.empty(),
            "Scene notice did not publish its inbox, revealed link and code to the right owners");
    Tour t(renderer, f);
    f.session.state()->speed = 1;
    t.connect(personalAddress);
    require(t.button("passwordscreen_maintitle")->caption == "Fixture Company's personal computer" &&
                !t.desktop.buttons().get("plot-personal_topic files"), "Personal computer bypassed its password page");
    bool denied = false;
    try { (void)f.session.preparePasswordAuthentication(personalCode); }
    catch (const std::logic_error &) { denied = true; }
    require(denied, "Personal computer accepted a password without the live field");
    denied = false;
    try { (void)f.session.preparePersonalMailCancel(20); }
    catch (const std::logic_error &) { denied = true; }
    require(denied, "Personal computer allowed mail cancellation before authentication");
    t.click("passwordscreen_password");
    t.text("incorrect"); t.wait(2);
    require(!f.session.remotePrincipal(), "Incorrect password authenticated the personal computer");
    t.key(SDLK_ESCAPE);
    t.click("passwordscreen_codes"); t.wait(20);
    require(f.session.remotePrincipal() && f.session.permitsRemote(RemoteOperation::BrowsePersonalComputer) &&
                t.button("menuscreen_subtitle")->caption == "Personal workspace", "Personal computer did not publish its authenticated menu");
    const auto files = t.button("plot-personal_topic files"), mail = t.button("plot-personal_topic mail");
    require(files->bounds.y < mail->bounds.y, "Personal computer did not put Files before Mail settings");
    t.click(files->id());
    require(t.button("fileserverscreen_subtitle")->caption == "Files" && f.session.permitsRemote(RemoteOperation::ListFiles) &&
                t.button("fileserverscreen_file 0")->caption.starts_with("Personal note") &&
                t.button("fileserverscreen_file 1")->caption.starts_with("Wind archive"),
            "Personal Files did not open the owner's bank");
    t.click(std::string("fileserverscreen_click 2 ") + personalAddress);
    t.wait(12);
    t.click("plot-personal_topic mail");
    require(t.button("messagescreen_subtitle")->caption == "Mail settings", "Personal Mail settings did not open");
    const auto closeMail = std::string("messagescreen_click 1 ") + personalAddress;
    const auto queue = state.personalMail;
    require(queue.size() == 2 && queue[0].id == 10 &&
                queue[0].status == (restore ? MailStatus::Sent : MailStatus::Pending) &&
                queue[1].id == 20 && queue[1].status == (restore ? MailStatus::Cancelled : MailStatus::Pending) &&
                queue[1].additionalPending == (restore ? 0u : 1u),
            "Mail Settings lost the scene's saved outgoing statuses");
    if (!restore) {
        const auto reopen = [&] {
            t.click(closeMail);
            t.wait(12);
            t.click("plot-personal_topic mail");
        };
        const auto sendReplacement = [&] {
            const auto messages = state.messages.size();
            state.worldSchedule->insertPlotScene(state.date - 1, {2, 10});
            state.worldNextUpdate = state.date - 1;
            t.frame();
            require(state.messages.size() == messages + 1 && state.personalMail[0].pending(),
                    "Scheduled delivery did not leave a replacement copy");
        };
        require(t.button("personal-mail-subject 10")->caption == "Weather dispatch", "Mail Settings lost the pending subject");
        t.click("personal-mail-view 10");
        require(t.button("personal-mail-recipient")->caption == "To dispatch@fixture.test" &&
                    t.button("personal-mail-body")->caption == "The noon readings are ready." &&
                    state.personalMail == queue,
                "Viewing a pending message lost its text or changed the queue");
        t.click(closeMail);
        t.click("personal-mail-view 20");
        const auto body = t.button("personal-mail-body")->bounds;
        const auto bodyPixels = [&] {
            t.desktop.draw();
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
                SDL_RenderReadPixels(&renderer, &body), SDL_DestroySurface);
            check(bool(pixels));
            const auto *first = static_cast<const std::uint8_t *>(pixels->pixels);
            std::vector<std::uint8_t> result(first, first + pixels->pitch * pixels->h);
            check(SDL_RenderPresent(&renderer));
            return result;
        };
        const auto firstPage = bodyPixels();
        t.click("personal-mail-page-down");
        t.click("personal-mail-page-down");
        const auto laterPage = bodyPixels();
        require(laterPage != firstPage, "Paging did not change the rendered message body");
        sendReplacement();
        require(bodyPixels() == laterPage, "Delivery of another row reset the reader's current page");
        t.click("personal-mail-page-up");
        t.click("personal-mail-page-up");
        require(bodyPixels() == firstPage && state.personalMail[1] == queue[1],
                "Paging back changed the message or its queue row");
        t.click(closeMail);
        require(!t.desktop.buttons().get("personal-mail-view 10"), "Returning to the list restored the delivered row");
        reopen();
        const auto beforeCancel = state.personalMail;
        auto stale = f.session.preparePersonalMailCancel(20);
        t.click("personal-mail-cancel 20");
        bool rejected = false;
        try { f.session.commitPersonalMailCancel(stale); }
        catch (const std::logic_error &) { rejected = true; }
        require(rejected && state.personalMail.size() == 2 && state.personalMail[0] == beforeCancel[0] &&
                    state.personalMail[1].status == MailStatus::Cancelled && state.personalMail[1].id == 20 &&
                    state.personalMail[1].additionalPending == 1 && !t.desktop.buttons().get("personal-mail-cancel 20") &&
                    !t.desktop.buttons().get("personal-mail-view 20") && !t.desktop.buttons().get("personal-mail-subject 20"),
                "Cancel changed the wrong row or accepted a stale cancellation");
        t.click("personal-mail-view 10");
        t.click(closeMail);
        t.frame();
        require(!t.desktop.buttons().get("personal-mail-cancel 20"),
                "Returning from another message restored a cancelled row during the same visit");
        reopen();
        require(t.desktop.buttons().get("personal-mail-cancel 20") && state.personalMail[1].additionalPending == 1,
                "Reopening Mail Settings lost the remaining copy");
        t.click("personal-mail-cancel 20");
        require(!state.personalMail[1].pending() && !t.desktop.buttons().get("personal-mail-cancel 20"),
                "Cancelling the remaining copy left its controls visible");

        const auto sendAndReplace = [&] {
            sendReplacement();
            require(!t.desktop.buttons().get("personal-mail-body") &&
                        !t.desktop.buttons().get("personal-mail-view 10") &&
                        !t.desktop.buttons().get("personal-mail-cancel 10"),
                    "Scheduled delivery left the retired row active during this visit");
        };
        sendAndReplace();
        const auto afterDelivery = state.personalMail;
        reopen();
        t.click("personal-mail-view 10");
        sendAndReplace();
        require(state.personalMail == afterDelivery, "Replacement changed the saved mail row");
        reopen();
        t.click("personal-mail-view 10");
        auto staleCancel = f.session.preparePersonalMailCancel(10);
        state.worldSchedule->insertPlotScene(state.date - 1, {2, 6});
        state.worldNextUpdate = state.date - 1;
        const auto before = state;
        rejected = false;
        try { (void)f.session.prepareWorldUpdate(); }
        catch (const std::exception &) { rejected = true; }
        require(rejected && state.sameWorld(before), "Failed scheduled delivery published a message, grant or status");
        auto event = std::ranges::find(state.worldSchedule->events, WorldEventKind::PlotScene, &WorldEvent::kind);
        event->plot->scene = 7;
        const auto messageCount = state.messages.size();
        auto sending = f.session.prepareWorldUpdate();
        require(state.personalMail[0].pending() && state.messages.size() == messageCount,
                "Scheduled delivery published before commit");
        f.session.commitSecurity(sending);
        rejected = false;
        try { f.session.commitPersonalMailCancel(staleCancel); }
        catch (const std::logic_error &) { rejected = true; }
        require(rejected && state.personalMail[0].status == MailStatus::Sent &&
                    state.personalMail[1].status == MailStatus::Cancelled && state.messages.size() == messageCount + 1,
                "Scheduled delivery duplicated mail or accepted stale cancellation");
        t.frame();
    } else {
        auto &events = state.worldSchedule->events;
        const auto successor = std::ranges::find(events, WorldEventKind::PlotScene, &WorldEvent::kind);
        require(successor != events.end() && successor->plot == PlotScene{2, 8},
                "Saved delivery lost the next scene");
        events.erase(successor);
        state.worldSchedule->insertPlotScene(state.date - 1, {2, 8});
        state.worldNextUpdate = state.date - 1;
        const auto messageCount = state.messages.size();
        const auto codes = state.codes;
        auto repeated = f.session.prepareWorldUpdate();
        f.session.commitSecurity(repeated);
        require(state.personalMail == queue && state.messages.size() == messageCount && state.codes == codes,
                "Reopened delivery repeated the sent message or its grants");
    }
    require(!t.desktop.buttons().get("personal-mail-body") && !t.desktop.buttons().get("personal-mail-view 10") &&
                !t.desktop.buttons().get("personal-mail-view 20") && !t.desktop.buttons().get("personal-mail-cancel 20"),
            "Mail Settings retained controls for sent or cancelled messages");
    if (restore) {
        state.worldSchedule->insertPlotScene(state.date - 1, {2, 11});
        state.worldNextUpdate = state.date - 1;
        t.frame();
        t.frame();
        require(state.personalMail.size() == 3 && state.personalMail.back().id == 30 &&
                    state.personalMail.back().pending() &&
                    !t.desktop.buttons().get("personal-mail-view 30") &&
                    !t.desktop.buttons().get("personal-mail-cancel 30"),
                "A scheduled addition changed the open Mail Settings controls");
        t.click(closeMail);
        t.wait(12);
        t.click("plot-personal_topic mail");
        require(t.button("personal-mail-subject 30")->caption == "Weather dispatch" &&
                    t.desktop.buttons().get("personal-mail-cancel 30"),
                "Reopening Mail Settings lost the newly queued row");
        t.click("personal-mail-view 30");
        require(t.button("personal-mail-body")->caption == "The noon readings are ready.",
                "Mail Settings could not read the newly queued message");
        t.click(closeMail);
    }
    t.click(closeMail);
    require(t.button("menuscreen_subtitle")->caption == "Personal workspace" && f.session.remotePrincipal(),
            "Mail settings did not return through the same authenticated connection");
    if (restore) {
        const auto priorCount = state.findComputer(personalAddress)->logs->entries().size();
        state.worldSchedule->insertPlotScene(state.date - 1, {2, 3});
        state.worldNextUpdate = state.date - 1;
        auto logged = f.session.prepareWorldUpdate();
        f.session.commitSecurity(logged);
        require(f.session.remotePrincipal() && state.findComputer(personalAddress)->logs->entries().size() == priorCount + 1,
                "A log-only scene lost its append or invalidated the current grant");
        state.worldSchedule->insertPlotScene(state.date - 1, {2, 2});
        state.worldNextUpdate = state.date - 1;
        auto rotated = f.session.prepareWorldUpdate();
        require(f.session.remotePrincipal(), "Rotation retired access before publication");
        f.session.commitSecurity(rotated);
        require(!f.session.remotePrincipal() && state.connected &&
                    state.findComputer(personalAddress)->passwordChallenge->difficulty == 55,
                "Scene password rotation kept a stale grant or dropped the connection");
    }
    t.home();
    require(!f.session.remotePrincipal(), "Disconnect retained personal-computer access");
    if (!restore) f.session.save(*f.shared->sessions, *f.shared->content);
    const auto delivered = std::ranges::find(state.messages, "dispatch@fixture.test", &SessionMessage::sender);
    const SessionCode outboundCode{sparePersonalAddress, passwordAccessCode("spare-fixture-code")};
    require(delivered != state.messages.end() && delivered->links == std::vector<std::string>{sparePersonalAddress} &&
                delivered->codes == std::vector{outboundCode} && std::ranges::find(state.codes, outboundCode) != state.codes.end() &&
                std::ranges::none_of(state.messages, [](const auto &message) { return message.sender == "archive@fixture.test"; }),
            "Scheduled delivery lost its grants or delivered a cancelled message");
    t.click("hud_message " + std::to_string(delivered - state.messages.begin()));
    t.wait(70);
    require(t.button("email_subject")->caption == "Subject : Weather dispatch" &&
                t.button("email_body box")->caption.starts_with("The noon readings are ready."),
            "The inbox did not display the saved outgoing subject and body");
    t.click("email_close");
    const auto original = std::ranges::find(state.messages, "observatory@fixture", &SessionMessage::sender);
    t.click("hud_message " + std::to_string(original - state.messages.begin()));
    t.wait(70);
    require(t.button("email_subject")->caption == "Subject : Field station access" &&
                t.button("email_body box")->caption.starts_with("The next weather report is ready at the field station."),
            "The mail reader lost the scheduled notice");
    const auto messageCount = state.messages.size();
    t.click("email_reply");
    t.wait(12);
    t.click("sendmail_body box");
    t.key(SDLK_ESCAPE);
    t.text("Weather report filed.");
    t.click("sendmail_send");
    require(state.mail->pending.size() == 1 && state.mail->pending.front().mailbox == "observatory@fixture" &&
                state.messages.size() == messageCount,
            "Reply failed to queue the raw scene contact or evaluated on Send");
    f.session.state()->worldNextUpdate = state.date - 1;
    t.wait(12);
    require(state.mail->pending.empty() && state.messages.size() == messageCount + 1 &&
                state.plotAgents.at("report-recipient") == 2,
            "The live recipient update failed to publish the campaign reply and role");
    t.click("hud_message " + std::to_string(messageCount));
    t.wait(70);
    require(t.button("email_subject")->caption == "Subject : Forecast archived" &&
                t.button("email_body box")->caption == "The observatory filed your report.",
            "The mail reader lost the selected campaign response");
    t.click("email_close");
    if (restore) {
        std::erase_if(state.codes, [](const auto &code) { return code.address == personalAddress; });
        (void)state.rememberCode({personalAddress, passwordAccessCode("rotated-personal-key")});
        t.connect(personalAddress);
        t.click("passwordscreen_codes");
        t.wait(20);
        require(f.session.remotePrincipal() && t.button("menuscreen_subtitle")->caption == "Personal workspace",
                "The closed-site fixture could not reopen the authenticated home");
        t.click("plot-personal_topic files");
        require(t.button("fileserverscreen_file 0")->caption.starts_with("Personal note"),
                "The closed-site fixture did not open the old file bank");
        const auto files = state.findHost(personalAddress)->files;
        const auto logs = state.findComputer(personalAddress)->logs;
        const auto records = state.findComputer(personalAddress)->records;
        auto personal = std::ranges::find(state.companyWorld->computers, personalAddress, &SessionComputer::address);
        personal->revelationVersion = 1.0f;
        personal->revelationDate = state.date;
        state.plotInfections = std::vector<std::string>{personalAddress};
        state.worldSchedule->insertPlotScene(state.date - 1, {2, 9});
        state.worldNextUpdate = state.date - 1;
        t.wait(35);
        const auto checkNotice = [&] {
            require(state.connected && state.route.back() == personalAddress && !f.session.remotePrincipal() &&
                        !t.desktop.buttons().get("fileserverscreen_file 0") &&
                        !t.desktop.buttons().get("passwordscreen_password") &&
                        !t.desktop.buttons().get(std::string("messagescreen_click 1 ") + personalAddress) &&
                        t.button("messagescreen_maintitle")->caption == "Field station" &&
                        t.button("messagescreen_subtitle")->caption == "Archive closed" &&
                        t.button("messagescreen_message")->caption == "The field station has closed for the season.",
                    "The replaced site left an old page or failed to present its read-only notice");
        };
        checkNotice();
        require(state.findHost(personalAddress)->files == files &&
                    state.findComputer(personalAddress)->logs == logs &&
                    state.findComputer(personalAddress)->records == records,
                "The selected closure discarded the retained banks");
        require(state.findComputer(personalAddress)->revelationVersion == 0.0f &&
                    state.plotInfections && state.plotInfections->empty(),
                "The original closure effects failed to remove the infection and its tracked address");
        require(std::ranges::none_of(state.personalMail, [&](const auto &row) { return row.computer == personalAddress; }),
                "The selected closure retained its retired personal mail");
        t.home();
        t.connect(personalAddress);
        t.wait(25);
        checkNotice();
    }
}
void andromedaJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                      const fs::path &base, const fs::path &font, bool restore) {
    Fixture f(root, data, base, font, "andromeda", {}, restore ? std::optional(Fixture::Restore{}) : std::nullopt);
    if (!restore) f.session.save(*f.shared->sessions, *f.shared->content);
    Tour t(renderer, f);
    auto &state = *f.session.state();
    state.speed = 1;
    t.connect(andromedaAddress);
    t.wait(20);
    const auto advance = std::string("messagescreen_click 1 ") + andromedaAddress;
    require(t.button("messagescreen_maintitle")->caption == "Andromeda" &&
                t.button("messagescreen_subtitle")->caption == "Public bulletin" &&
                t.button("messagescreen_message")->caption.starts_with("This relay is open"),
            "Andromeda welcome did not replace the dialler");
    const auto logs = state.findComputer(andromedaAddress)->logs->entries();
    const auto progress = state.progress;
    require(!logs.empty(), "Andromeda did not record the connection");
    t.click(advance);
    const std::array topics{
        std::array{"charter", "Charter", "privacy and access"},
        std::array{"directory", "Directory", "12 February 2010"},
        std::array{"support", "Support network", "Their names remain private"},
    };
    for (std::size_t i = 0; i < topics.size(); ++i) {
        t.wait(12);
        require(t.button("menuscreen_subtitle")->caption == "Bulletin index", "Andromeda topic did not return to the index");
        int precedingY = 0;
        for (const auto &[id, title, fragment] : topics) {
            const auto row = t.button(std::string("andromeda_topic ") + id);
            require(row->caption == title && row->bounds.y > precedingY, "Andromeda topic order or caption changed");
            precedingY = row->bounds.y;
        }
        const auto &[id, title, fragment] = topics[i];
        t.click(std::string("andromeda_topic ") + id);
        t.wait(20);
        require(t.button("messagescreen_subtitle")->caption == title &&
                    t.button("messagescreen_message")->caption.find(fragment) != std::string::npos &&
                    state.connected && state.route.back() == andromedaAddress && !f.session.remotePrincipal() &&
                    state.findComputer(andromedaAddress)->logs->entries() == logs && state.progress == progress,
                "Andromeda topic lost its text, route or read-only state");
        if (i == 1) t.key(SDLK_RETURN);
        else t.click(advance);
    }
    require(t.button("menuscreen_subtitle")->caption == "Bulletin index", "Last Andromeda topic did not return to the index");
    t.home();
    require(!t.desktop.buttons().get("andromeda_topic charter"), "Disconnect retained Andromeda's menu controls");
    t.connect(andromedaAddress);
    require(t.button("messagescreen_subtitle")->caption == "Public bulletin", "Andromeda reconnect inherited a topic");
    t.home();
}
void introversionJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                         const fs::path &base, const fs::path &font, bool restricted, bool restore) {
    Fixture f(root, data, base, font, restricted ? "introversion-restricted" : "introversion", {},
              restore ? std::optional(Fixture::Restore{}) : std::nullopt);
    auto &state = *f.session.state();
    if (!restore) {
        f.session.save(*f.shared->sessions, *f.shared->content);
        return;
    }
    require(state.initializedWorld->role(introversionAddress) == InitializedComputerRole::Introversion &&
                !state.findHost(introversionAddress)->listed &&
                std::ranges::find(state.links, introversionAddress) == state.links.end(),
            "Studio recovery exposed the hidden address");
    Tour t(renderer, f);
    state.speed = 1;
    const auto lookup = t.launch("IP_Lookup", 10);
    const auto suffix = std::to_string(lookup.instance);
    t.click("iplookup_display " + suffix);
    t.key(SDLK_ESCAPE);
    t.text(introversionAddress);
    t.click("iplookup_go " + suffix);
    for (unsigned i = 0; i < 30 && f.session.ipLookup(lookup)->phase != IpLookupPhase::Result; ++i) t.frame();
    require(f.session.ipLookup(lookup)->phase == IpLookupPhase::Result &&
                std::ranges::find(state.links, introversionAddress) != state.links.end(),
            "IP Lookup did not publish the hidden studio link");
    t.click("iplookup_close " + suffix);
    t.connect(introversionAddress);
    require(t.button("messagescreen_subtitle")->caption == "Staff archive", "Studio welcome is missing");
    const auto logs = [&]() -> const auto & { return state.findComputer(introversionAddress)->logs->entries(); };
    const auto existingLogs = logs().size();
    bool denied = false;
    try { (void)f.session.preparePasswordAuthentication(studioCode); }
    catch (const std::logic_error &) { denied = true; }
    require(denied && !f.session.remotePrincipal(), "Studio authentication did not require its current field");
    t.key(SDLK_RETURN); t.wait(2);
    require(t.button("passwordscreen_maintitle")->caption == "Introversion Software" &&
                !t.desktop.buttons().get("useridscreen_name"), "Studio did not open its standalone password screen");
    t.click("passwordscreen_password");
    t.text("wrong"); t.wait(2);
    require(!f.session.remotePrincipal() && logs().size() == existingLogs,
            "Wrong studio password changed access or logs");
    t.key(SDLK_ESCAPE);
    if (restricted) {
        t.text(studioCode); t.wait(2);
    } else {
        const auto breaker = t.launch("Password_Breaker", 4);
        t.click("passwordbreaker " + std::to_string(breaker.instance));
        t.click("passwordscreen_password");
        require(f.session.passwordBreaker(breaker) && f.session.passwordBreaker(breaker)->targeted,
                "Studio rejected the scoped raw password task");
        for (unsigned i = 0; i < 250 && !f.session.remotePrincipal(); ++i) t.frame();
        require(!f.session.passwordBreaker(breaker), "Finished studio password task retained its target");
    }
    require(f.session.remotePrincipal() && f.session.remotePrincipal()->security == 1 &&
                t.button("menuscreen_subtitle")->caption == "Sequel notebook" &&
                logs().size() == existingLogs + 1 &&
                logs().back().visible->data[0] == "Password authentication accepted",
            "Studio did not publish the authenticated notebook and password log together");
    require(f.session.permitsRemote(RemoteOperation::BrowseProjectNotes) == !restricted,
            "Studio topic access did not use selected policy");
    const std::array topics{std::pair{"overview", "Project overview"}, std::pair{"review", "Review of Uplink"},
        std::pair{"field-teams", "Field teams"}, std::pair{"network", "A visual network"},
        std::pair{"multiplayer", "A shared world"}, std::pair{"other", "Other proposals"}};
    int previousY = 0;
    for (const auto &[topic, title] : topics) {
        t.wait(12);
        const auto control = t.button("introversion_topic " + std::string(topic));
        require(control->caption == title && control->bounds.y > previousY, "Notebook topic order is wrong");
        previousY = control->bounds.y;
        t.click(control->id());
        if (restricted) {
            require(t.desktop.buttons().contains(control) && !t.desktop.buttons().get("messagescreen_message"),
                    "Selected policy allowed a restricted notebook topic");
            continue;
        }
        t.wait(20);
        require(t.button("messagescreen_subtitle")->caption == title &&
                    !t.button("messagescreen_message")->caption.empty(),
                "Notebook did not open its selected topic");
        if (std::string_view(topic) == "overview")
            t.click("messagescreen_click 1 " + std::string(introversionAddress));
        else
            t.key(SDLK_RETURN);
        t.wait(2);
        require(t.button("menuscreen_subtitle")->caption == "Sequel notebook" &&
                    logs().size() == existingLogs + 1, "Returning from a topic altered the authenticated connection");
    }
    t.home();
    require(!f.session.remotePrincipal(), "Studio retained its grant on disconnect");
}
void protovisionJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                        const fs::path &base, const fs::path &font, bool restricted, bool restore,
                        SimulationTest checkpoint) {
    const bool completed = checkpoint == SimulationTest::Reopen;
    Fixture f(root, data, base, font, restricted ? "protovision-restricted" :
              checkpoint == SimulationTest::Failed ? "protovision-failed" :
              checkpoint == SimulationTest::Declined ? "protovision-declined" :
              checkpoint == SimulationTest::Standard ? "protovision" : "protovision-checkpoint", {},
              restore ? std::optional(Fixture::Restore{false, completed}) : std::nullopt);
    if (!restore) {
        f.session.save(*f.shared->sessions, *f.shared->content);
        return;
    }
    constexpr auto address = protovisionAddress;
    const auto *state = f.session.state();
    const auto code = restricted ? gameFixtureCode : "joshua";
    require(state->initializedWorld->role(address) == InitializedComputerRole::Protovision &&
                state->findComputer(address)->passwordChallenge == SessionPasswordChallenge{code, -1},
            "Game server recovery lost the standalone challenge");
    Tour t(renderer, f);
    f.session.state()->speed = 1;
    t.connect(address);
    require(t.button("passwordscreen_maintitle")->caption == "Protovision" &&
                !t.desktop.buttons().get("messagescreen_message") && !t.desktop.buttons().get("useridscreen_name"),
            "Game server did not dial directly to its password field");
    const auto logs = [&]() -> const auto & { return state->findComputer(address)->logs->entries(); };
    const auto before = logs().size();
    if (!restricted) {
        const auto breaker = t.launch("Password_Breaker", 4);
        const auto suffix = std::to_string(breaker.instance);
        t.click("passwordbreaker " + suffix);
        t.click("passwordscreen_password");
        t.wait(12);
        const auto *snapshot = f.session.passwordBreaker(breaker);
        require(snapshot && snapshot->targeted && snapshot->progress.threshold == -1 &&
                    snapshot->progress.locked == 0 && !f.session.remotePrincipal(),
                "The game server's negative difficulty allowed a password tool grant");
        t.click("passwordbreaker_close " + suffix);
    }
    t.click("passwordscreen_password");
    t.key(SDLK_ESCAPE);
    t.text("wrong");
    t.wait(2);
    require(!f.session.remotePrincipal() && logs().size() == before, "Wrong game server password changed access or logs");
    t.key(SDLK_ESCAPE);
    t.text(code); t.wait(12);
    require(f.session.remotePrincipal() && f.session.remotePrincipal()->security == 1 &&
                t.button("menuscreen_maintitle")->caption == "Protovision" &&
                logs().size() == before + 1 && logs().back().visible->data[0] == "Password authentication accepted",
            "Game server did not publish its password log with the menu");
    require(f.session.permitsRemote(RemoteOperation::BrowseGames) == !restricted,
            "Game server did not use selected permissions");
    const auto hints = t.button("protovision_topic hints");
    const auto briefing = t.button("protovision_topic briefing");
    require(briefing->bounds.y < hints->bounds.y, "Game server topic order is wrong");
    t.click(hints->id());
    if (restricted) {
        require(t.desktop.buttons().contains(hints) && !t.desktop.buttons().get("messagescreen_message"),
                "Restricted game server opened its hints");
    } else {
        t.wait(20);
        const auto clue = t.button("messagescreen_message")->caption;
        require(clue.find("Introversion Software") != std::string::npos &&
                    clue.find(introversionAddress) == std::string::npos,
                "Game server did not retain the unlisted-site clue");
        t.key(SDLK_RETURN); t.wait(12);
        t.click(briefing->id()); t.wait(20);
        require(t.button("messagescreen_subtitle")->caption == "Simulation briefing" &&
                    t.button("protovision_simulation_open")->bounds.x < 0,
                "The simulation launcher appeared during the five-second briefing");
        t.wait(40);
        require(t.button("protovision_simulation_open")->caption == "Open exercise" &&
                    logs().size() == before + 1, "The briefing altered the connection or omitted the launcher");
        const auto beforeExercise = f.record();
        const auto flags = state->progress->legacySpecialMask();
        constexpr int completionBit = 1 << 11;
        require(flags == (completed ? 0x20 | completionBit : 0x20) && state->news->size() == (completed ? 2 : 1),
                "The exercise began with the wrong saved progress");
        const auto previousNews = *state->news;
        t.click("protovision_simulation_open");
        constexpr auto node = "protovision_simulation_node 0";
        const auto takeZaps = [&] {
            return std::ranges::count_if(t.desktop.takeSoundCommands(), [](const SoundCommand &command) {
                const auto *sound = std::get_if<PlaySound>(&command);
                return sound && sound->resource == "sounds/zap.wav";
            });
        };
        const auto pulseEdges = [&] {
            t.desktop.draw();
            const SDL_Rect bounds = t.button(node)->bounds;
            const SDL_Rect sample{bounds.x + bounds.w / 2, bounds.y - 35, 1, 35};
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
                SDL_RenderReadPixels(&renderer, &sample), SDL_DestroySurface);
            check(bool(pixels));
            int edges = 0;
            for (int y = 0; y < pixels->h; ++y) {
                std::uint8_t red, green, blue, alpha;
                check(SDL_ReadSurfacePixel(pixels.get(), 0, y, &red, &green, &blue, &alpha));
                if (red == 114 && green == 219 && blue == 176) ++edges;
            }
            return edges;
        };
        takeZaps();
        require(pulseEdges() == 0, "A new exercise carried over a practice pulse");
        t.click(node);
        t.wait(2);
        t.click(node);
        t.wait(2);
        require(takeZaps() == 2 && takeZaps() == 0 && pulseEdges() == 2,
                "Repeated clicks did not produce independent pulses and one zap each");
        t.wait(8);
        require(pulseEdges() == 1, "The older practice pulse did not expire independently");
        t.wait(1);
        require(pulseEdges() == 0, "The remaining practice pulse did not expire");
        for (int i = 0; i < 8; ++i)
            t.click("protovision_simulation_node " + std::to_string(i));
        require(takeZaps() == 8, "Clicking every practice node did not produce one zap per node");
        if (checkpoint == SimulationTest::Standard)
            desktopCapture(renderer, t, root / "protovision-simulation-entry.bmp");
        t.key(SDLK_RETURN); t.wait(2);
        require(t.desktop.buttons().get("protovision_simulation_close") && f.record() == beforeExercise,
                "Practice signals or Return changed the world before explicit Close");
        if (checkpoint == SimulationTest::Failed) {
            t.desktop.draw();
            t.desktop.buttons().activate("protovision_simulation_close");
            t.desktop.update(f.now += 110);
            require(t.desktop.takeError().has_value() && t.desktop.messages().visible() &&
                        t.desktop.buttons().get("protovision_simulation_close") && f.record() == beforeExercise,
                    "A failing native completion rule published an effect or retired the exercise");
            t.desktop.buttons().activate(node);
            require(takeZaps() == 0, "A modal accepted a practice signal underneath it");
            return;
        }
        t.click("protovision_simulation_close");
        const bool declined = checkpoint == SimulationTest::Declined;
        require(!state->connected && state->route == std::vector<std::string>{"127.0.0.1"} && !f.session.remotePrincipal() &&
                    state->progress->legacySpecialMask() == (declined ? flags : flags | completionBit),
                "Closing the exercise did not publish completion with the disconnect");
        if (completed || declined) require(*state->news == previousNews, "Close added an unexpected article");
        else {
            const auto &article = state->news->front();
            require(state->news->size() == 2 && state->news->back() == previousNews.front() &&
                        article.date == state->date && article.type == 0 && article.data1 == " " && article.data2 == " " &&
                        std::get<SessionText>(article.headline).key == "hacker-elite:news.protovision.headline",
                    "First close did not prepend exactly one dated news item");
        }
        if (checkpoint == SimulationTest::Save)
            f.session.save(*f.shared->sessions, *f.shared->content);
        return;
    }
    t.home();
    require(!f.session.remotePrincipal(), "Game server retained access after disconnect");
}
void fixedNoticeJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                        const fs::path &base, const fs::path &font, bool custom, bool restore) {
    Fixture f(root, data, base, font, custom ? "fixed-notices-custom" : "fixed-notices", {},
              restore ? std::optional(Fixture::Restore{}) : std::nullopt);
    if (!restore) {
        f.session.save(*f.shared->sessions, *f.shared->content);
        return;
    }

    Tour t(renderer, f);
    f.session.state()->speed = 1;
    for (const auto &site : fixtureNoticeSites(custom)) {
        const auto role = f.session.state()->initializedWorld->role(site.address);
        if (custom && site.role != InitializedComputerRole::OcpNotice) {
            require(!role, "An omitted custom notice fell back to the default provider");
            continue;
        }
        require(role == site.role, "Loaded fixture did not recover its selected notice role");
        t.connect(site.address);
        t.wait(20);
        auto message = t.button("messagescreen_message");
        require(t.button("messagescreen_maintitle")->caption == site.title &&
                    t.button("messagescreen_subtitle")->caption == site.subtitle &&
                    message->caption.find(site.bodyFragment) != std::string::npos,
                std::string("Missing notice text at ") + site.address);
        t.key(SDLK_RETURN);
        t.wait(5);
        require(t.desktop.buttons().get("messagescreen_message") == message &&
                    f.session.state()->route.back() == site.address && !f.session.remotePrincipal() &&
                    !t.desktop.buttons().get(std::string("messagescreen_click 1 ") + site.address) &&
                    !t.desktop.buttons().get("menuscreen_maintitle"),
                "Fixed notice allowed an onward action or opened a remote grant");
        require(!f.session.state()->findComputer(site.address)->logs->entries().empty(),
                "Fixed notice connection did not log on its own computer");
        t.home();
    }
}
void accessTerminalJourney(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                           const fs::path &base, const fs::path &font, bool restore) {
    Fixture f(root, data, base, font, "access-terminal", {}, restore ? std::optional(Fixture::Restore{}) : std::nullopt);
    Tour t(renderer, f);
    f.session.state()->speed = 1;
    for (const auto address : terminalAddresses) {
        t.connect(address);
        t.key(SDLK_RETURN);
        t.wait(20);
        require(t.button("messagescreen_maintitle")->caption == "Fixture Company" &&
                    t.button("messagescreen_subtitle")->caption == "Access terminal" &&
                    t.button("messagescreen_message")->caption == "Public sign-in is unavailable at this terminal." &&
                    f.session.state()->route.back() == address && !f.session.remotePrincipal() &&
                    !t.desktop.buttons().get(std::string("messagescreen_click 1 ") + address) &&
                    !t.desktop.buttons().get("menuscreen_maintitle"),
                "Access terminal did not remain on its status page after Return");
        require(!f.session.state()->findComputer(address)->logs->entries().empty(),
                "Access-terminal connection did not leave its own log evidence");
        t.home();
    }
    if (!restore) f.session.save(*f.shared->sessions, *f.shared->content);
}
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,
         const fs::path &retail,bool restore,ServiceJourney journey, SimulationTest simulationTest) {
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit{~Quit(){SDL_Quit();}}quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Public service entry",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    if (journey == ServiceJourney::Probe) { lanProbeJourney(*renderer, root, data, base, font, restore); return; }
    if (journey == ServiceJourney::Scan) { lanScanJourney(*renderer, root, data, base, font, restore); return; }
    if (journey == ServiceJourney::Router) { lanRouterJourney(*renderer, root, data, base, font, restore); return; }
    if (journey == ServiceJourney::StockMarket || journey == ServiceJourney::StockRestricted) {
        stockMarketJourney(*renderer, root, data, base, font, journey == ServiceJourney::StockRestricted);
        return;
    }
    if (journey == ServiceJourney::Registration || journey == ServiceJourney::CustomRegistration) {
        stockRegistrationJourney(*renderer, root, data, base, font, journey == ServiceJourney::CustomRegistration, restore);
        return;
    }
    if (journey == ServiceJourney::BankOpening || journey == ServiceJourney::CustomBankOpening) {
        bankOpeningJourney(*renderer, root, data, base, font, journey == ServiceJourney::CustomBankOpening, restore);
        return;
    }
    if (journey == ServiceJourney::Trading || journey == ServiceJourney::CustomTrading) {
        stockTradingJourney(*renderer, root, data, base, font, journey == ServiceJourney::CustomTrading, restore);
        return;
    }
    if (journey == ServiceJourney::FixedNotices || journey == ServiceJourney::CustomFixedNotices) {
        fixedNoticeJourney(*renderer, root, data, base, font, journey == ServiceJourney::CustomFixedNotices, restore);
        return;
    }
    if (journey == ServiceJourney::Introversion || journey == ServiceJourney::RestrictedIntroversion) {
        introversionJourney(*renderer, root, data, base, font, journey == ServiceJourney::RestrictedIntroversion, restore);
        return;
    }
    if (journey == ServiceJourney::Protovision || journey == ServiceJourney::RestrictedProtovision) {
        protovisionJourney(*renderer, root, data, base, font, journey == ServiceJourney::RestrictedProtovision, restore, simulationTest);
        return;
    }
    if (journey == ServiceJourney::Andromeda) {
        andromedaJourney(*renderer, root, data, base, font, restore);
        return;
    }
    if (journey == ServiceJourney::PlotPersonal) {
        plotPersonalJourney(*renderer, root, data, base, font, restore);
        return;
    }
    accessTerminalJourney(*renderer, root, data, base, font, restore);
    if(restore) {
        for(const auto name:{"empty","unknown","prepared","password-default","password-custom"}) {
            if(std::string_view(name).starts_with("password-")) {
                Fixture f(root,data,base,font,name,{},Fixture::Restore{});
                require(f.session.state()->findComputer(f.internic)->passwordChallenge->password=="raw-private-password" &&
                        f.session.state()->findComputer(f.internic)->logs->entries().size()>=1,"Restored password/log facts were lost");
                continue;
            }
            const bool prepared=std::string_view(name)=="prepared",empty=std::string_view(name)=="empty";
            Fixture f(root,data,base,font,prepared?"unknown":name,{},Fixture::Restore{.prepareMissing=prepared});Tour t(*renderer,f);
            if(empty) {t.unavailable(f.internic);t.unavailable(f.session.state()->account.bank);continue;}
            const auto before=f.record();t.connect(f.internic);t.click("messagescreen_click 1 "+f.internic);t.wait(12);
            if(prepared)t.proxy(true);
            else {
                t.click("hud_software");t.wait(6);t.click("hud_swmenu 3");t.wait(6);
                for(const auto &row:t.desktop.buttons().drawing())if(row.button->id().starts_with("hud_software ") && row.button->caption.starts_with("Proxy_Disable")) {
                    const auto id=row.button->id();t.click(id);break;
                }
                const auto task=f.session.tasks()->first("Proxy_Disable");require(bool(task),"Restored adapter lost tool launcher");
                const auto beforeGo=f.record();
                const auto suffix=" "+std::to_string(task.instance);t.click("proxydisable_title"+suffix);
                t.desktop.update(f.now+=110);
                require(t.desktop.takeError().has_value(),"Unknown read-only Proxy did not report rejection");
                require(t.desktop.messages().visible(),"Unknown read-only Proxy rejection has no feedback");
                require(!f.session.securityDisable(task),"Unknown read-only Proxy retained a mutable task");
                require(f.record()==beforeGo,"Unknown read-only Proxy changed saved state");
                t.desktop.messages().close();
            }
            t.home();t.connect(f.session.state()->account.bank,true);t.wait(12);
            require(t.button("menuscreen_maintitle")->caption=="Uplink" && !f.session.remotePrincipal(),"Restored public bank lost entry or fabricated access");
            t.home();require(f.sameOutsideConnectionLogs(before),"Restored public service work mutated durable state");
        }
        std::cout<<"Fresh-process unknown/empty roles, known-phase replacement and selected missing preparation passed\n";return;
    }
    passwordJourneys(*renderer,root,data,base,font,retail);
    for(const auto name:{"default","catalog","named-bank","relocated","unknown"}) {
        Fixture f(root,data,base,font,name);Tour t(*renderer,f);const auto original=f.record();
        t.connect(f.internic);
        require(t.button("messagescreen_maintitle")->caption=="InterNIC" && t.button("messagescreen_click 1 "+f.internic)->bounds.w==40,
                "InterNIC native title/acknowledgement differ");
        t.wait(20);
        require(t.button("messagescreen_message")->caption==(std::string_view(name)=="catalog"?"Centre e\u0301 public":
                    "Welcome to the Internet Information Center.\n\nUse of this service is free and open to all."),"InterNIC native/custom welcome differs");
        const std::weak_ptr<Button> old=t.button("messagescreen_click 1 "+f.internic);
        t.click("worldmap_smallmap");t.wait(12);
        SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=SDL_GetWindowID(window.get());event.key.key=SDLK_RETURN;t.desktop.event(event,++f.now);
        require(old.expired() && !t.desktop.buttons().get("worldmap_close") && t.desktop.buttons().get("menuscreentext 0 2 "+f.internic),
                "InterNIC Return did not retire welcome/collapse map/publish menu");
        t.wait(12);const auto before=f.record();t.click("menuscreentext 0 2 "+f.internic);
        require(t.desktop.buttons().get("linksscreen_close") && f.record()==before && !f.session.remotePrincipal(),"InterNIC directory entry changed state/access");
        t.click("linksscreen_close");t.wait(12);if(std::string_view(name)!="unknown")t.proxy(true);t.home();
        t.connect(f.session.state()->account.bank,true);t.wait(12);
        const auto bank=f.session.state()->account.bank;
        require(t.button("menuscreen_maintitle")->caption==(std::string_view(name)=="named-bank"?"Lua Uplink":"Uplink") &&
                    t.button("menuscreentext 2 2 "+bank)->caption=="Manage Existing Account" && !t.desktop.buttons().get("bank_option0"),
                "Bank public entry inferred display ownership or auto-opened Finance account access");
        if(std::string_view(name)!="unknown")t.proxy();
        t.click("menuscreenimage 3 6 "+bank);
        const auto *bankComputer=f.session.state()->findComputer(bank);
        if(bankComputer && bankComputer->highSecurity)
            require(t.desktop.buttons().get("highsecurity_proceed") && !t.desktop.messages().visible() && !f.session.remotePrincipal(),
                "Bank administration skipped its configured parent or fabricated a grant");
        else require(t.desktop.messages().visible() && !f.session.remotePrincipal(),"Unavailable bank administration fabricated a grant");
        if(t.desktop.messages().visible())t.desktop.messages().close();t.home();
        require(f.sameOutsideConnectionLogs(original),std::string("Public entry, cancellation or unsupported actions changed persistent world data: ")+name);
        if(std::string_view(name)=="unknown") {t.desktop.storeState();f.session.save(*f.shared->sessions,*f.shared->content);}
        if(std::string_view(name)=="relocated")require(!publicServiceKind(*f.session.state(),"458.615.48.651"),"Known InterNIC role revived legacy IP routing");
    }
    {
        Fixture f(root,data,base,font,"private-bank");Tour t(*renderer,f);
        const auto &links=f.session.state()->links;const auto at=std::ranges::find(links,f.session.state()->account.bank);
        t.click("linksscreen_link "+std::to_string(at-links.begin()));t.wait(30);
        require(!f.session.state()->connected && !f.session.remotePrincipal() && !f.session.security() &&
                    !t.desktop.buttons().get("menuscreen_maintitle") && t.button("messagescreen_maintitle")->caption=="Failed to establish connection",
                "Public bank entry bypassed selected connection admission");
    }
    {
        Fixture f(root,data,base,font,"empty");Tour t(*renderer,f);const auto before=f.record();
        t.unavailable(f.internic);t.unavailable(f.session.state()->account.bank);
        require(f.record()==before,"Known-empty service denial changed durable state");
        t.desktop.storeState();f.session.save(*f.shared->sessions,*f.shared->content);
    }
    {
        Fixture f(root,data,base,font,"bad-body");Tour t(*renderer,f);const auto before=f.record();
        const auto &links=f.session.state()->links;const auto at=std::ranges::find(links,f.internic);
        t.click("linksscreen_link "+std::to_string(at-links.begin()));
        for(unsigned i=0;i<30 && t.desktop.buttons().get("dialler.number");++i)t.desktop.update(f.now+=110);
        require(t.desktop.messages().visible() && !f.session.state()->connected && t.desktop.buttons().get("linksscreen_link 0") && f.record()==before,
                "Unrenderable public entry published connection or retired old page");
    }
    {
        Fixture f(root,data,base,font,"bad-image");Tour t(*renderer,f);t.connect(f.internic);t.wait(20);const auto before=f.record();
        fs::rename(root/"graphics/menuscreenoption.tif",root/"parked-option.tif");
        t.click("messagescreen_click 1 "+f.internic);
        require(t.desktop.messages().visible() && t.desktop.buttons().get("messagescreen_click 1 "+f.internic) &&
                    !t.desktop.buttons().get("menuscreen_maintitle") && f.record()==before,"Failed menu preparation lost welcome/connection or leaked controls");
        fs::rename(root/"parked-option.tif",root/"graphics/menuscreenoption.tif");
        require(t.desktop.takeError().has_value(),"Failed service preparation did not report its error");
        t.desktop.messages().close();t.click("messagescreen_click 1 "+f.internic);t.frame();
    }
    for(const bool native:{false,true})for(const auto target:{"458.615.48.651","bank"}) {
        if(native && retail.empty())continue;
        Fixture f(root,data,base,font,std::string("pixels-")+target+(native?"-retail":""),native?retail:fs::path{});
        const auto address=std::string_view(target)=="bank"?f.session.state()->account.bank:f.internic;
        f.connect(address);ButtonManager buttons;MessageBox messages(f.shared->data,buttons,f.shared->assets->fonts,f.shared->content->catalogs(),"en",1024,768,false);
        if(std::string_view(target)!="bank") {
            PublicServicePage welcome(*renderer,*f.shared,buttons,messages,f.session,*f.session.state(),0);welcome.start();welcome.update(2000);
            capture(*renderer,welcome,root/(native?"internic-welcome-retail.bmp":"internic-welcome.bmp"),false);
        }
        PublicServicePage page(*renderer,*f.shared,buttons,messages,f.session,*f.session.state(),0,
            std::string_view(target)=="bank"?PublicServicePage::Entry::Initial:PublicServicePage::Entry::Menu);page.start();
        const auto suffix=std::string("0 ")+(std::string_view(target)=="bank"?"1 ":"2 ")+address;
        page.update(249);require(buttons.get("menuscreenimage "+suffix)->bounds.x<100,"Menu row arrived before native duration");
        page.update(std::string_view(target)=="bank"?250:500);require(buttons.get("menuscreenimage "+suffix)->bounds.x==100,"Menu row missed native duration");
        page.update(1000);const auto file=root/(std::string(std::string_view(target)=="bank"?"bank-entry":"internic-menu")+(native?"-retail.bmp":".bmp"));capture(*renderer,page,file);
        const auto baseline=Detail::readFile(file,4*1024*1024);buttons.pointer(PointerAction::Move,145,130);
        require(buttons.state(buttons.get("menuscreentext "+suffix))==ButtonState::Highlighted,"Menu text lost native hover callback");
        capture(*renderer,page,root/"hover.bmp");require(Detail::readFile(root/"hover.bmp",4*1024*1024)==baseline,"Menu text acquired a hover color/background");
        buttons.pointer(PointerAction::Move,105,135);capture(*renderer,page,root/"hover.bmp");
        require(Detail::readFile(root/"hover.bmp",4*1024*1024)!=baseline,"Menu icon lost highlight art");
        auto home=f.session.prepareConnection({"127.0.0.1"},false,*f.shared->content);f.session.commitConnection(home);f.connect(address);
        buttons.activate("menuscreentext "+suffix);require(!page.takeRequest(),"Same-address reconnect revived stale public service controls");
    }
    std::cout<<"Public native entry/animation/hover, selected names/text, map/link routing, cancellation and rollback passed\n";
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]) {
#else
int main(int argc,char *argv[]) {
#endif
    try{if(argc!=5 && argc!=6)return 2;
        const auto mode = argc == 6 ? fs::path(argv[5]) : fs::path{};
        const auto simulationTest = mode == "protovision-failed" || mode == "protovision-failed-restore" ? SimulationTest::Failed :
            mode == "protovision-declined" || mode == "protovision-declined-restore" ? SimulationTest::Declined :
            mode == "protovision-checkpoint" ? SimulationTest::Save :
            mode == "protovision-checkpoint-restore" ? SimulationTest::Reopen : SimulationTest::Standard;
        const bool restore = mode == "restore" || mode == "lan-restore" || mode == "scan-restore" || mode == "probe-restore" ||
                             mode == "stock-registration-restore" || mode == "stock-registration-custom-restore" ||
                             mode == "stock-trading-restore" || mode == "stock-trading-custom-restore" ||
                             mode == "bank-opening-restore" || mode == "bank-opening-custom-restore" ||
                             mode == "fixed-notices-restore" || mode == "fixed-notices-custom-restore" ||
                             mode == "introversion-restore" || mode == "introversion-restricted-restore" ||
                             mode == "andromeda-restore" ||
                             mode == "plot-personal-restore" ||
                             mode == "protovision-restore" || mode == "protovision-restricted-restore" ||
                             mode == "protovision-failed-restore" || mode == "protovision-declined-restore" ||
                             simulationTest == SimulationTest::Save ||
                             simulationTest == SimulationTest::Reopen;
        const auto journey = mode == "lan" || mode == "lan-restore" ? ServiceJourney::Router :
                             mode == "scan" || mode == "scan-restore" ? ServiceJourney::Scan :
                             mode == "probe" || mode == "probe-restore" ? ServiceJourney::Probe :
                             mode == "stock-default" ? ServiceJourney::StockMarket :
                             mode == "stock-restricted" ? ServiceJourney::StockRestricted :
                             mode == "stock-registration" || mode == "stock-registration-restore" ? ServiceJourney::Registration :
                             mode == "stock-registration-custom" || mode == "stock-registration-custom-restore" ?
                                ServiceJourney::CustomRegistration :
                             mode == "bank-opening" || mode == "bank-opening-restore" ? ServiceJourney::BankOpening :
                             mode == "bank-opening-custom" || mode == "bank-opening-custom-restore" ? ServiceJourney::CustomBankOpening :
                             mode == "stock-trading" || mode == "stock-trading-restore" ? ServiceJourney::Trading :
                             mode == "stock-trading-custom" || mode == "stock-trading-custom-restore" ?
                                ServiceJourney::CustomTrading :
                             mode == "fixed-notices" || mode == "fixed-notices-restore" ? ServiceJourney::FixedNotices :
                             mode == "fixed-notices-custom" || mode == "fixed-notices-custom-restore" ?
                                ServiceJourney::CustomFixedNotices :
                             mode == "andromeda" || mode == "andromeda-restore" ? ServiceJourney::Andromeda :
                             mode == "plot-personal" || mode == "plot-personal-restore" ? ServiceJourney::PlotPersonal :
                             mode == "introversion" || mode == "introversion-restore" ? ServiceJourney::Introversion :
                             mode == "introversion-restricted" || mode == "introversion-restricted-restore" ?
                                ServiceJourney::RestrictedIntroversion :
                             mode == "protovision" || mode == "protovision-restore" || simulationTest != SimulationTest::Standard ?
                                ServiceJourney::Protovision :
                             mode == "protovision-restricted" || mode == "protovision-restricted-restore" ?
                                ServiceJourney::RestrictedProtovision : ServiceJourney::All;
        Debug::configure({journey == ServiceJourney::Scan || journey == ServiceJourney::Probe ? 1U : 3U, Debug::allComponents});
        run(argv[1],argv[2],argv[3],argv[4],!restore && journey == ServiceJourney::All ? mode : fs::path{},restore,journey,simulationTest);return 0;}
    catch(const std::exception &e){std::cerr<<"Public service: "<<e.what()<<'\n';return 1;}
}
