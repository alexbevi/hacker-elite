// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_limits.h"
#include "game/company_world.h"
#include "game/company_stock.h"
#include "game/company_administrators.h"
#include "game/actor_world.h"
#include "game/actor_ratings.h"
#include "game/actor_connections.h"
#include "game/world_population.h"
#include "engine/pack_rule.h"
#include "game/academic_record.h"
#include "game/social_security_record.h"
#include "game/criminal_record.h"
#include "game/initialized_computers.h"
#include "game/access_log_rule.h"
#include "game/game_date.h"
#include "i18n/utf8.h"
#include "debug/log.h"
#include "resources/detail.h"
#include "resources/lan_definition.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <array>
#include <set>

namespace HackerElite {
namespace {
constexpr auto authoredLanTarget = "hacker-elite:world.authored-lan";
constexpr auto plotCompaniesTarget = "hacker-elite:world.plot-companies";
constexpr auto companyFactoryTarget = "hacker-elite:world.company-factory";
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
std::int32_t integer(const ScriptValue &value, std::int32_t minimum = INT32_MIN,
                     std::int32_t maximum = INT32_MAX) {
    const auto number = std::get<std::int64_t>(value);
    require(number >= minimum && number <= maximum, "Company-world argument is out of range");
    return static_cast<std::int32_t>(number);
}
const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }
std::int32_t recordUplinkRating(const SessionPerson &person) {
    // Legacy record preparation keeps its zero observation without filling history.
    return person.ratings.uplink.value_or(0);
}
enum class PopulationDomain { Companies, CompanyBirth, People, OpeningCompanies, WarmupCompanies, OpeningPeople, SocialSecurity, Criminal,
                              Financial, OpeningFinancial, FinancialRecord, IndexedFinancialRecord, PersonFactory, FileServer, InternalServices,
                              CentralMainframe, PublicBank, Lan, AuthoredLan, PlotCompanies };
struct CompanyNamingPools {
    std::string prefixes;
    std::string suffixes;
};
constexpr auto companyNamePoolsFeature = "opening-company-name-pools-v1";

LanTopology &lanTopology(SessionComputer &value) {
    require(value.layout == ComputerLayout::LanRouter && value.lanTopology,
            "LAN nodes and links require a declared topology");
    return *value.lanTopology;
}

void addLanTopologyBindings(std::vector<ScriptHostFunction> &declarations, SessionState &candidate,
                            std::string_view target, const auto &computer, const auto &host,
                            bool mainServerSecurity, bool linkAnchors) {
    const auto topology = [computer](const ScriptValue &address) -> LanTopology & {
        return lanTopology(computer(address));
    };
    declarations.push_back({"lan", {ScriptKind::String}, ScriptKind::Nil,
        [computer](std::span<const ScriptValue> a) -> ScriptValue {
            auto &value = computer(a[0]);
            require(value.security.type == 0x40 && !value.layout && !value.lanTopology,
                    "LAN topology requires one new type-0x40 computer");
            value.layout = ComputerLayout::LanRouter;
            value.lanTopology.emplace();
            return {};
        }});
    declarations.push_back({"lan_node", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String},
        ScriptKind::Nil, [topology](std::span<const ScriptValue> a) -> ScriptValue {
            auto &nodes = topology(a[0]).nodes;
            require(nodes.size() < LanTopology::maxNodes, "Generated LAN node limit exceeded");
            const auto &name = string(a[1]);
            constexpr std::pair<std::string_view, LanNodeKind> kinds[] = {
                {"router", LanNodeKind::Router}, {"hub", LanNodeKind::Hub}, {"terminal", LanNodeKind::Terminal},
                {"main-server", LanNodeKind::MainServer}, {"authentication", LanNodeKind::Authentication},
                {"lock", LanNodeKind::Lock}, {"isolation-bridge", LanNodeKind::IsolationBridge},
                {"modem", LanNodeKind::Modem}, {"radio-transmitter", LanNodeKind::RadioTransmitter},
                {"radio-receiver", LanNodeKind::RadioReceiver}, {"log-server", LanNodeKind::LogServer},
                {"fax-printer", LanNodeKind::FaxPrinter}, {"session-key-server", LanNodeKind::SessionKeyServer}
            };
            const auto type = std::ranges::find_if(kinds, [&](const auto &entry) { return entry.first == name; });
            require(type != std::end(kinds), "Unknown generated LAN node kind");
            const auto kind = type->second;
            const auto scan = LanDiscoveryParameters{std::uint32_t(integer(a[5], 0, 1023)), integer(a[6])};
            LanNode node{std::uint32_t(nodes.size()), kind, integer(a[2]), integer(a[3]),
                         std::uint32_t(integer(a[4], 0, 2)), scan};
            if (kind == LanNodeKind::Terminal) node.passwordChallenge = SessionPasswordChallenge{string(a[7]), 75};
            else if (kind == LanNodeKind::Modem) node.passwordChallenge = SessionPasswordChallenge{string(a[7]), 200};
            else if (kind == LanNodeKind::LogServer) node.passwordChallenge = SessionPasswordChallenge{string(a[7]), 300};
            else require(string(a[7]).empty(), "LAN node does not accept a password");
            nodes.push_back(std::move(node));
            return {};
        }});
    declarations.push_back({"lan_fax_note", {ScriptKind::String, ScriptKind::Integer, ScriptKind::String},
        ScriptKind::Nil, [topology, target](std::span<const ScriptValue> a) -> ScriptValue {
            auto *node = topology(a[0]).find(integer(a[1], 0));
            require(node && node->kind == LanNodeKind::FaxPrinter && !node->faxNote,
                    "A fax note requires a fax printer without a note");
            node->faxNote = SessionText{std::string(target), string(a[2]), {}};
            return {};
        }});
    declarations.push_back({"lan_lock_state", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Boolean,
            ScriptKind::Boolean}, ScriptKind::Nil, [topology](std::span<const ScriptValue> a) -> ScriptValue {
            auto *node = topology(a[0]).find(integer(a[1], 0));
            require(node && node->kind == LanNodeKind::Lock && !node->lock, "Invalid generated LAN lock");
            node->lock = LanLock{std::get<bool>(a[2]), std::get<bool>(a[3])};
            return {};
        }});
    declarations.push_back({"lan_authentication", {ScriptKind::String, ScriptKind::Integer, ScriptKind::String,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer},
        ScriptKind::Nil, [topology](std::span<const ScriptValue> a) -> ScriptValue {
            auto *node = topology(a[0]).find(integer(a[1], 0));
            require(node && node->kind == LanNodeKind::Authentication && !node->authentication,
                    "Invalid generated LAN authentication server");
            LanAuthentication authentication{{string(a[2]), 150}, 180,
                {{SecurityChallengeKind::Password, integer(a[3], 0)}, {SecurityChallengeKind::Cypher, integer(a[4], 0)}}};
            for (std::size_t i = 0; i < authentication.locks.size(); ++i) {
                const auto lock = integer(a[5 + i], -1);
                if (lock >= 0) authentication.locks[i] = std::uint32_t(lock);
            }
            node->authentication = std::move(authentication);
            return {};
        }});
    declarations.push_back({"lan_isolation_bridge", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::Integer}, ScriptKind::Nil, [topology](std::span<const ScriptValue> a) -> ScriptValue {
            auto *node = topology(a[0]).find(integer(a[1], 0));
            require(node && node->kind == LanNodeKind::IsolationBridge && !node->isolationBridge,
                    "Invalid generated LAN isolation bridge");
            auto &bridge = node->isolationBridge.emplace();
            for (std::size_t i = 0; i < bridge.locks.size(); ++i) {
                const auto lock = integer(a[2 + i], -1);
                if (lock >= 0) bridge.locks[i] = std::uint32_t(lock);
            }
            return {};
        }});
    if (mainServerSecurity) {
        declarations.push_back({"lan_main_server_security", {ScriptKind::String, ScriptKind::Integer,
                ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [topology](std::span<const ScriptValue> a) -> ScriptValue {
                auto *node = topology(a[0]).find(integer(a[1], 0));
                require(node && node->kind == LanNodeKind::MainServer && !node->mainServerSecurity,
                        "Invalid authored main-server security");
                node->mainServerSecurity = LanMainServerSecurity{
                    {string(a[2]), LanMainServerSecurity::passwordDifficulty},
                    {{SecurityChallengeKind::Password, integer(a[3], 0)},
                     {SecurityChallengeKind::Voice, integer(a[4], 0)}}};
                return {};
            }});
    }
    declarations.push_back({"lan_main_server_guards", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil, [topology](std::span<const ScriptValue> a) -> ScriptValue {
            auto &network = topology(a[0]);
            auto *server = network.find(integer(a[1], 0));
            require(server && server->kind == LanNodeKind::MainServer && !server->mainServerGuards,
                    "Invalid generated guarded main server");
            auto &guards = server->mainServerGuards.emplace();
            for (std::size_t i = 0; i < guards.size(); ++i) {
                const auto lock = integer(a[i + 2], -1);
                if (lock == -1) continue;
                const auto *guard = network.find(lock);
                require(guard && guard->kind == LanNodeKind::Lock, "Invalid generated main-server guard");
                guards[i] = std::uint32_t(lock);
            }
            return {};
        }});
    declarations.push_back({"lan_valid_subnet", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer},
        ScriptKind::Nil, [topology](std::span<const ScriptValue> a) -> ScriptValue {
            auto &network = topology(a[0]);
            auto *node = network.find(integer(a[1], 0));
            const auto subnet = std::uint32_t(integer(a[2], 0));
            require(node && network.find(subnet) && node->validSubnets.size() < LanTopology::maxNodes,
                    "Invalid generated LAN subnet reference");
            node->validSubnets.push_back(subnet);
            return {};
        }});
    declarations.push_back({"lan_terminal_dial_up", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer},
        ScriptKind::Nil, [topology](std::span<const ScriptValue> a) -> ScriptValue {
            auto &network = topology(a[0]);
            auto *terminal = network.find(integer(a[1], 0));
            const auto *modem = network.find(integer(a[2], 0));
            require(terminal && terminal->kind == LanNodeKind::Terminal && !terminal->terminalDialUp &&
                    modem && modem->kind == LanNodeKind::Modem, "Invalid generated LAN terminal dial-up note");
            terminal->terminalDialUp = modem->id;
            return {};
        }});
    declarations.push_back({"lan_radio_frequency", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer},
        ScriptKind::Nil, [topology](std::span<const ScriptValue> a) -> ScriptValue {
            auto *node = topology(a[0]).find(integer(a[1], 0));
            require(node && node->kind == LanNodeKind::RadioReceiver && !node->receiverFrequency,
                    "Invalid generated LAN radio receiver");
            node->receiverFrequency = integer(a[2], lanRadioMinFrequency, lanRadioMaxFrequency);
            return {};
        }});
    declarations.push_back({"lan_terminal_radio", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer},
        ScriptKind::Nil, [topology](std::span<const ScriptValue> a) -> ScriptValue {
            auto &network = topology(a[0]);
            auto *terminal = network.find(integer(a[1], 0));
            const auto *receiver = network.find(integer(a[2], 0));
            require(terminal && terminal->kind == LanNodeKind::Terminal &&
                    receiver && receiver->kind == LanNodeKind::RadioReceiver, "Invalid generated LAN terminal radio note");
            auto &notes = terminal->terminalRadios;
            require(notes.size() < LanNode::maxTerminalReceivers && std::ranges::find(notes, receiver->id) == notes.end(),
                    "Invalid generated LAN terminal radio note list");
            notes.push_back(receiver->id);
            return {};
        }});
    declarations.push_back({"lan_dial_up", {ScriptKind::String, ScriptKind::Integer, ScriptKind::String,
            ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil, [&candidate, host, topology](std::span<const ScriptValue> a) -> ScriptValue {
            const auto &address = string(a[0]);
            const auto id = std::uint32_t(integer(a[1], 0));
            const auto *node = topology(a[0]).find(id);
            const auto &number = string(a[2]);
            require(node && node->kind == LanNodeKind::Modem && number.starts_with("0") &&
                    candidate.hosts.size() < maxWorldHosts && !candidate.findHost(number), "Invalid generated LAN dial-up location");
            const auto &physical = host(address);
            candidate.hosts.push_back({number, physical.name, physical.owner, {integer(a[3], 0, 593), integer(a[4], 0, 314)},
                physical.display, false, {}, {}, false, LanDialUp{address, id}});
            return {};
        }});
    const auto addLink = [topology](std::span<const ScriptValue> a, std::optional<LanLinkAnchors> anchors) -> ScriptValue {
        auto &network = topology(a[0]);
        require(network.links.size() < LanTopology::maxLinks, "Generated LAN link limit exceeded");
        network.links.push_back({std::uint32_t(integer(a[1], 0)), std::uint32_t(integer(a[2], 0)),
            std::uint32_t(integer(a[3], 0, 3)),
            LanDiscoveryParameters{std::uint32_t(integer(a[4], 0, 1023)), integer(a[5])}, anchors});
        return {};
    };
    declarations.push_back({"lan_link", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
        [addLink](auto a) { return addLink(a, std::nullopt); }});
    if (linkAnchors) {
        declarations.push_back({"lan_anchored_link", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
                ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Number, ScriptKind::Number,
                ScriptKind::Number, ScriptKind::Number}, ScriptKind::Nil,
            [addLink](std::span<const ScriptValue> a) {
                const auto offset = [](const ScriptValue &xValue, const ScriptValue &yValue) {
                    const auto x = std::get<double>(xValue), y = std::get<double>(yValue);
                    require(x >= 0 && x <= 1 && y >= 0 && y <= 1, "Invalid generated LAN link anchor");
                    return LanLinkAnchors::Offset{static_cast<float>(x), static_cast<float>(y)};
                };
                return addLink(a, LanLinkAnchors{offset(a[6], a[7]), offset(a[8], a[9])});
            }});
    }
}

void addAuthoredLanBindings(std::vector<ScriptHostFunction> &declarations, const LanDefinition &definition,
                           const auto &computer, const auto &active) {
    const auto imported = [computer, &definition](const ScriptValue &address) -> LanTopology & {
        require(string(address) == definition.address, "Authored facts require their declared LAN");
        return lanTopology(computer(address));
    };
    declarations.push_back({"authored_node_count", {}, ScriptKind::Integer, [active, &definition](auto) -> ScriptValue {
        active();
        return std::int64_t(definition.nodes.size());
    }});
    const auto node = [active, &definition](const ScriptValue &index) -> const LanDefinitionNode & {
        active();
        return definition.nodes[integer(index, 0, std::int32_t(definition.nodes.size()) - 1)];
    };
    declarations.push_back({"authored_node_text", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::String,
        [node](auto a) -> ScriptValue {
            const auto &row = node(a[0]);
            const auto &field = string(a[1]);
            if (field == "kind") return std::string(row.kind);
            require(field == "phone", "Unknown authored node text field");
            return row.phone;
        }});
    declarations.push_back({"authored_node_value", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
        [node](auto a) -> ScriptValue {
            const auto &row = node(a[0]);
            const auto &field = string(a[1]);
            if (field == "x") return std::int64_t(row.x);
            if (field == "y") return std::int64_t(row.y);
            if (field == "security") return std::int64_t(row.security);
            if (field == "frequency") {
                require(row.kind == "RADIORECEIVER", "Authored frequency requires a receiver");
                const auto whole = row.assignments[0], tenths = row.assignments[1];
                if (whole < lanRadioMinFrequency / 10 || whole > lanRadioMaxFrequency / 10 || tenths < 0 || tenths > 9)
                    return std::int64_t{-1};
                return std::int64_t(whole) * 10 + tenths;
            }
            require(field == "first" || field == "second" || field == "third", "Unknown authored node value");
            return std::int64_t(row.assignments[field == "first" ? 0 : field == "second" ? 1 : 2]);
        }});
    declarations.push_back({"authored_link_count", {}, ScriptKind::Integer, [active, &definition](auto) -> ScriptValue {
        active();
        return std::int64_t(definition.links.size());
    }});
    declarations.push_back({"authored_link", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer},
        ScriptKind::Nil, [&definition, imported](auto a) -> ScriptValue {
            auto &network = imported(a[0]);
            const auto index = integer(a[1], 0, std::int32_t(definition.links.size()) - 1);
            require(std::size_t(index) == network.links.size(), "Authored links must be written in file order");
            const auto &link = definition.links[index];
            network.links.push_back({std::uint32_t(link.from.slot), std::uint32_t(link.to.slot), 0,
                LanDiscoveryParameters{std::uint32_t(integer(a[2], 0, 1023)), link.security},
                LanLinkAnchors{{link.from.x, link.from.y}, {link.to.x, link.to.y}}});
            return {};
        }});
    declarations.push_back({"authored_annotations", {ScriptKind::String}, ScriptKind::Nil,
        [&definition, imported, applied = false](auto a) mutable -> ScriptValue {
            auto &network = imported(a[0]);
            require(!applied && network.nodes.size() == definition.nodes.size(), "Invalid authored annotation phase");
            applied = true;
            for (const auto &subnet : definition.subnets) {
                auto *entry = network.find(subnet.slot);
                if (entry && network.find(subnet.allowed)) entry->validSubnets.push_back(subnet.allowed);
            }
            for (const auto &note : definition.notes) {
                auto *entry = network.find(note.slot);
                if (!entry || note.text.empty() || !entry->supportsAuthoredNote()) continue;
                if (!entry->authoredNote) entry->authoredNote = legacyResourceText(note.text);
                else *entry->authoredNote += "\n\n" + legacyResourceText(note.text);
            }
            return {};
        }});
}

struct PopulationProvider {
    std::string_view target;
    std::string_view failureContext;
    const char *computerFactoryFeature = nullptr;
};

PopulationProvider populationProvider(PopulationDomain domain) {
    using enum PopulationDomain;
    switch (domain) {
    case Companies:
    case OpeningCompanies:
    case WarmupCompanies:
        return {companyWorldTarget, "Company world generation"};
    case CompanyBirth:
        return {companyFactoryTarget, "Company world generation"};
    case People:
    case OpeningPeople:
    case SocialSecurity:
        return {worldPopulationTarget, "Population generation"};
    case Criminal:
        return {criminalWorldTarget, "Criminal world generation"};
    case Financial:
    case OpeningFinancial:
        return {financialWorldTarget, "Financial world generation"};
    case FinancialRecord:
    case IndexedFinancialRecord:
        return {financialRecordTarget, "Financial world generation"};
    case PersonFactory:
        return {personFactoryTarget, "Person creation"};
    case FileServer:
        return {fileServerFactoryTarget, "File server creation", "file-server-v1"};
    case InternalServices:
        return {internalServicesFactoryTarget, "Internal-services creation", "internal-services-v1"};
    case CentralMainframe:
        return {centralMainframeFactoryTarget, "Central-mainframe creation", "central-mainframe-v1"};
    case PublicBank:
        return {publicBankFactoryTarget, "Public bank creation", "public-bank-v1"};
    case Lan:
        return {lanFactoryTarget, "LAN creation", "lan-factory-v1"};
    case AuthoredLan:
        return {authoredLanTarget, "Authored LAN creation"};
    case PlotCompanies:
        return {plotCompaniesTarget, "Plot-company creation"};
    }
    throw std::logic_error("Unknown population domain");
}

bool selectOpeningPublicConnection(const ContentSet &content, const ScriptCancellation &cancellation) {
    constexpr auto target = "hacker-elite:world.opening-public-connection";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto connect = exports.find("connect");
    if (!selected.requirements.contains("opening-public-connection-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || connect == exports.end() || !connect->second.arguments.empty() ||
        connect->second.result != ScriptKind::Boolean)
        throw std::runtime_error("Invalid opening public connection contract");
    const auto rule = content.activate(target, {}, cancellation);
    return std::get<bool>(rule->invoke("connect", {}, cancellation));
}

struct OpeningWarmup {
    std::optional<CompanyNamingPools> names;
    bool publicRouteOpened = false;
};

struct PopulationInputs {
    bool initial = false;
    std::optional<PersonId> financialPerson{};
    PersonKind personKind = PersonKind::Ordinary;
    std::string_view serverCompany{};
    const LanDefinition *definition = nullptr;
    std::optional<CompanyNamingPools> *openingNames = nullptr;
    OpeningWarmup *warmup = nullptr;
    const CompanyBirth *birth = nullptr;
    std::string_view factory{};
};

ComputerCreation prepareGeneratedWorld(PopulationDomain domain, const ContentSet &content, const SessionState &state,
                                      const CompanyWorldSource &source, ScriptCancellation cancellation,
                                      PopulationInputs inputs = {}) {
    const auto provider = populationProvider(domain);
    const auto ruleTarget = inputs.factory.empty() ? provider.target : inputs.factory;
    const auto target = domain == PopulationDomain::PersonFactory ? ruleTarget : provider.target;
    const bool fileServer = domain == PopulationDomain::FileServer;
    const bool internal = domain == PopulationDomain::InternalServices;
    const bool mainframe = domain == PopulationDomain::CentralMainframe;
    const bool publicBank = domain == PopulationDomain::PublicBank;
    const bool lan = domain == PopulationDomain::Lan;
    const bool authored = domain == PopulationDomain::AuthoredLan;
    const bool plot = domain == PopulationDomain::PlotCompanies;
    const bool computerFactory = provider.computerFactoryFeature != nullptr;
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) {
            if (computerFactory) throw ScriptError(ScriptFailure::Cancelled, "Computer creation cancelled");
            throw std::runtime_error("Company-world generation cancelled");
        }
    };
    stopped();
    state.validate(content);
    const bool factory = domain == PopulationDomain::PersonFactory;
    const bool openingPeople = domain == PopulationDomain::OpeningPeople;
    const bool people = domain == PopulationDomain::People || openingPeople || factory;
    const bool warmupCompanies = domain == PopulationDomain::WarmupCompanies;
    const bool companyBirth = domain == PopulationDomain::CompanyBirth;
    const bool companies = domain == PopulationDomain::Companies || domain == PopulationDomain::OpeningCompanies ||
        warmupCompanies || companyBirth || authored || plot;
    const bool social = domain == PopulationDomain::SocialSecurity;
    const bool criminal = domain == PopulationDomain::Criminal;
    const bool indexedFinancialRecord = domain == PopulationDomain::IndexedFinancialRecord;
    const bool financialRecord = domain == PopulationDomain::FinancialRecord || indexedFinancialRecord;
    const bool openingFinancial = domain == PopulationDomain::OpeningFinancial;
    const bool financialInitialization = domain == PopulationDomain::Financial || openingFinancial;
    const bool financial = financialInitialization || financialRecord;
    const auto known = [&] {
        switch (domain) {
        case PopulationDomain::Companies: return state.companyWorld.has_value();
        case PopulationDomain::CompanyBirth: return false;
        case PopulationDomain::People: return state.population.has_value();
        case PopulationDomain::OpeningCompanies:
        case PopulationDomain::WarmupCompanies:
        case PopulationDomain::OpeningPeople: return false;
        case PopulationDomain::SocialSecurity: return state.socialSecurity.has_value();
        case PopulationDomain::Criminal: return state.criminal.has_value();
        case PopulationDomain::Financial:
        case PopulationDomain::OpeningFinancial: return state.financial.has_value();
        case PopulationDomain::FinancialRecord:
        case PopulationDomain::IndexedFinancialRecord: return false;
        case PopulationDomain::PersonFactory: return false;
        case PopulationDomain::FileServer: return false;
        case PopulationDomain::InternalServices: return false;
        case PopulationDomain::CentralMainframe: return false;
        case PopulationDomain::PublicBank: return false;
        case PopulationDomain::Lan: return false;
        case PopulationDomain::AuthoredLan: return false;
        case PopulationDomain::PlotCompanies: return false;
        }
        return false;
    };
    if (known()) return {state, {}};
    require(domain == PopulationDomain::Companies || openingPeople || state.companyWorld.has_value(),
            "Population requires known company facts");
    std::string_view serverName = inputs.serverCompany;
    if (computerFactory) {
        const auto &companies = state.companyWorld->companies;
        const auto owner = std::ranges::find(companies, inputs.serverCompany, &SessionCompany::name);
        require(owner != companies.end(), "Computer creation requires a captured company");
        serverName = owner->nativeName();
    }
    if (publicBank) require(state.financial.has_value(), "Public bank creation requires captured financial facts");
    require(!(social || criminal || financial) || state.population.has_value(), "Record preparation requires known people");
    require(!financial || state.initializedWorld.has_value(), "Financial preparation requires known initialized roles");
    if (factory) require(state.population && state.socialSecurity && state.criminal && state.financial &&
                         state.initializedWorld && state.npcWorld && state.actorWorld,
                         "Person creation requires captured world, NPC and actor facts");
    if (financialRecord) {
        require(state.financial && inputs.financialPerson && std::ranges::any_of(state.population->people,
                    [&](const auto &person) { return person.id == *inputs.financialPerson; }) &&
                    std::ranges::none_of(state.financial->people,
                    [&](const auto &person) { return person.person == *inputs.financialPerson; }),
                "Financial records require one uncaptured person in a known financial world");
    }
    const auto selected = content.behavior(ruleTarget);
    const bool nativeFinancialIndex = indexedFinancialRecord && selected.requirements.contains("financial-record-bank-index-v1");
    const bool financialV2 = selected.requirements.contains("financial-world-v2");
    const bool openingFinancialHost = !factory && people && selected.requirements.contains("financial-opening-v1");
    const bool openingRecordHosts = !factory && people && selected.requirements.contains("record-opening-v1");
    const bool separateFixedServices = openingPeople && selected.requirements.contains("opening-fixed-services-v1");
    const bool scriptedPublicRoute = inputs.warmup && selected.requirements.contains("opening-public-route-v1");
    const bool legacyPublicRoute = inputs.warmup && !scriptedPublicRoute && selectOpeningPublicConnection(content, cancellation);
    const bool earlyFinancial = openingFinancialHost && inputs.initial && !state.financial &&
        content.behavior(financialWorldTarget).requirements.contains("financial-opening-v1");
    std::optional<CompanyNamingPools> companyNames;
    auto *sharedNames = earlyFinancial && inputs.warmup &&
        content.behavior(companyWorldTarget).requirements.contains(companyNamePoolsFeature) &&
        content.behavior(financialWorldTarget).requirements.contains(companyNamePoolsFeature) ? &inputs.warmup->names : nullptr;
    const bool captureCompanyNames = inputs.openingNames && warmupCompanies;
    const bool readCompanyNames = inputs.openingNames && openingFinancial;
    const bool earlyRecords = openingRecordHosts && inputs.initial && !state.criminal && !state.socialSecurity &&
        content.behavior(criminalWorldTarget).requirements.contains("record-opening-v1");
    const bool separateRecordDatabases = earlyRecords && selected.requirements.contains("record-database-opening-v1");
    const bool earlyGateway = openingPeople &&
        content.behavior(initializedComputersTarget).requirements.contains(std::string(fixedGatewayOpeningFeature));
    const bool scriptedGateway = earlyGateway && selected.requirements.contains("opening-gateway-phase-v1");
    const bool populationFeature = selected.requirements.contains("world-population-v2") ||
                                   selected.requirements.contains("world-population-v3");
    const bool naming = factory || (people && selected.requirements.contains("world-population-v3"));
    const auto matches = [&](std::string_view name, std::vector<ScriptKind> arguments, ScriptKind result = ScriptKind::Nil) {
        const auto operation = selected.declaration.exports.find(std::string(name));
        return operation != selected.declaration.exports.end() && operation->second.arguments == arguments && operation->second.result == result;
    };
    if (companyBirth) require(inputs.birth && !state.actorWorld && selected.requirements.contains(companyFactoryFeature) &&
                !selected.declaration.stateSchema && selected.declaration.exports.size() == 1 &&
                matches("create", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}),
                "Opening company requires a selected factory and an unprepared actor cohort");
    else if (authored) require(inputs.definition && state.actorWorld && selected.requirements.contains("authored-lan-opening-v1") &&
                !selected.declaration.stateSchema && selected.declaration.exports.size() == 1 &&
                matches("create", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer}),
                "Invalid authored LAN provider or opening state");
    else if (plot) require(state.actorWorld && state.population && state.npcWorld &&
                selected.requirements.contains("plot-companies-v1") && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == 1 && matches("initialize", {}),
                "Invalid plot-company provider or opening state");
    else if (computerFactory) require(selected.requirements.contains(provider.computerFactoryFeature) && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == 1 && matches("create", {ScriptKind::String}, ScriptKind::String),
                "Computer creation requires its factory feature and stateless create(string) -> string");
    else if (factory) require(selected.requirements.contains("person-factory-v1") && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == 1 && matches("create", {ScriptKind::String}, ScriptKind::Integer),
                "Person creation requires person-factory-v1 and stateless create(string) -> integer");
    else if (financialRecord) require(selected.requirements.contains("financial-record-v1") && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == 1 && matches("generate", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Boolean}),
                "Financial records require financial-record-v1 and stateless generate(string, integer, boolean) -> nil");
    else require((companies ? selected.requirements.contains("company-world-v1") : criminal ?
                selected.requirements.contains("criminal-world-v1") : financial ?
                (financialV2 || selected.requirements.contains("financial-world-v1")) : populationFeature) && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == (companies || criminal || financial ? 1 : 2) &&
                matches("initialize", companies ? std::vector<ScriptKind>{} : financial ?
                    std::vector{ScriptKind::String, ScriptKind::Boolean} : std::vector{ScriptKind::String}) &&
                (companies || criminal || financial || matches("social_security", {ScriptKind::String})),
            companies ? "Company world requires company-world-v1 and stateless initialize() -> nil" :
                criminal ? "Criminal world requires criminal-world-v1 and stateless initialize(string) -> nil" :
                financial ? "Financial world requires financial-world-v1/v2 and stateless initialize(string, boolean) -> nil" :
                "Population requires world-population-v2/v3 and stateless initialize/social_security(string) -> nil");
    std::optional<Image> mask;
    const auto map = [&]() -> const Image & {
        if (!mask) {
            require(bool(source.mask), "Company world needs a map source");
            mask = source.mask(); mask->validate();
            require(mask->width == 594 && mask->height == 315, "Company-world mask must be 594 by 315");
        }
        return *mask;
    };
    if (!(social || criminal || financial || computerFactory)) (void)map();
    auto candidate = state;
    if (authored) {
        const auto &definition = *inputs.definition;
        const auto identity = [&](const std::string &value) {
            return SessionText{std::string(target), "hacker-elite:world.population.identity", {{"value", value}}};
        };
        candidate.hosts.push_back({definition.address, identity(definition.name), identity(definition.company),
            {definition.x, definition.y}, 1, true, {}, {}, false});
    }
    if (domain == PopulationDomain::Companies || openingPeople) candidate.companyWorld.emplace();
    const auto openGateway = [&] {
        candidate = prepareFixedComputerOpening(content, candidate, source, FixedComputerOpeningPhase::Gateway, cancellation);
    };
    if (earlyGateway && !scriptedGateway) openGateway();
    if (social) candidate.socialSecurity.emplace();
    else if (criminal) candidate.criminal.emplace();
    else if (financial) { if (!financialRecord) candidate.financial.emplace(); }
    else if (people && !factory && !scriptedGateway) candidate.population.emplace();
    auto &world = *candidate.companyWorld;
    SessionRandom random(candidate.randomSeed);
    ScriptExtendedMath math;
    bool invoking = false, declared = computerFactory, namesCaptured = false, openingFinancialDeclared = false;
    bool fixedServicesOpened = false;
    bool publicRouteRequested = false;
    bool companiesOpened = false;
    bool authoredOfficials = false;
    std::array<std::size_t, 2> openingRecordCounts{};
    std::string serverAddress;
    // The outer VM reports a rejected host callback as a runtime failure.
    std::optional<ScriptFailure> childFailure;
    const auto worldNameOrder = [&](const auto &rows, auto nameOf) {
        try {
            return selectPackNameOrder(content,
                {"hacker-elite:world.name-order", "world-name-order-v1", "name_compare"}, rows, nameOf, cancellation);
        } catch (const ScriptError &error) { childFailure = error.reason; throw; }
    };
    const auto createRatings = [&](const ActorRatingCreation &creation) {
        try { return createActorRatings(content, creation, cancellation); }
        catch (const ScriptError &error) { childFailure = error.reason; throw; }
    };
    std::optional<PersonId> createdPerson;
    std::set<std::string> created;
    std::unique_ptr<AcademicRecordRule> academic;
    std::unique_ptr<SocialSecurityRecordRule> socialRecords;
    std::unique_ptr<CriminalRecordRule> criminalRecords;
    const auto active = [&] {
        stopped();
        require(invoking, "Company-world hosts require initialize");
    };
    const auto writing = [&] {
        active();
        require(declared, "Company world must be declared before its objects");
    };
    auto previousCompanies = world.companies.size();
    const auto newbornCompany = [&](std::string_view name) -> SessionCompany & {
        writing();
        const auto newborn = std::span(world.companies).subspan(previousCompanies);
        const auto found = std::ranges::find(newborn, name, &SessionCompany::name);
        require(found != newborn.end(), "Operation requires a newly declared company");
        return *found;
    };
    const auto computer = [&](const ScriptValue &address) -> SessionComputer & {
        writing();
        const auto found = std::ranges::find(world.computers, string(address), &SessionComputer::address);
        require(found != world.computers.end() && (financialRecord ? candidate.findFinancialBank(string(address)) != nullptr :
                    created.contains(string(address))), "Unknown generated computer");
        return *found;
    };
    const auto host = [&](std::string_view address) -> SessionHost & {
        const auto found = std::ranges::find(candidate.hosts, address, &SessionHost::address);
        require(found != candidate.hosts.end(), "Unknown generated host");
        return *found;
    };
    const auto existingRecords = [&](const std::string &address) -> RecordBank & {
        writing(); const auto found = std::ranges::find(world.computers, address, &SessionComputer::address);
        require(found != world.computers.end(), "Captured record computer is unavailable");
        return found->records;
    };
    std::map<std::string, std::string> resources;
    const auto readResource = [&](std::string_view name) -> const std::string & {
        const auto key = Detail::normalizeResourceName(name, "Company-world resource");
        require(key.starts_with("data/") && key.size() <= 127 && key.find(':') == key.npos &&
                    key.find("//") == key.npos, "Company-world resource must be a relative data/ key");
        std::size_t start = 0;
        while (start < key.size()) {
            const auto end = key.find('/', start);
            const auto part = key.substr(start, end == key.npos ? key.size() - start : end - start);
            require(!part.empty() && part != "." && part != "..", "Invalid company-world resource key");
            if (end == key.npos) break;
            start = end + 1;
        }
        require(key.back() != '/', "Invalid company-world resource key");
        const auto found = resources.find(key);
        if (found != resources.end()) return found->second;
        require(bool(source.read) && resources.size() < 8, "Company-world resource source or limit unavailable");
        const auto bytes = source.read(key);
        require(bytes.size() <= 65536, "Company-world resource exceeds 65536 bytes");
        return resources.emplace(key, std::string(bytes.begin(), bytes.end())).first->second;
    };
    const CompanyWorldSource openingSource{[&] { return map(); }, [&](std::string_view key) {
        active(); const auto &bytes = readResource(key);
        return std::vector<std::uint8_t>(bytes.begin(), bytes.end());
    }};
    const auto openingDatabasesReady = [&] {
        return candidate.criminal.has_value() && candidate.socialSecurity.has_value();
    };
    const auto openingRecordsComplete = [&] {
        if (!earlyRecords) return true;
        const auto count = candidate.population->people.size();
        return openingDatabasesReady() && openingRecordCounts[0] == count && openingRecordCounts[1] == count;
    };
    const auto recordPublicConnection = [&] {
        AccessLogRule(content, cancellation).recordOpeningEvent(candidate, AccessLogEvent::Connect);
        inputs.warmup->publicRouteOpened = true;
    };
    const auto prepareRecord = [&](PersonId id, bool opening) {
        try {
            candidate.randomSeed = random.state();
            const bool useBankIndex = factory || (opening && inputs.warmup);
            const auto phase = useBankIndex ? PopulationDomain::IndexedFinancialRecord : PopulationDomain::FinancialRecord;
            candidate = prepareGeneratedWorld(phase, content, candidate, openingSource, cancellation,
                {.initial = opening, .financialPerson = id}).state;
            random = SessionRandom(candidate.randomSeed);
        } catch (const ScriptError &error) { childFailure = error.reason; throw; }
    };
    auto hosts = math.bindings();
    hosts.push_back(math.binary32StoreBinding());
    std::vector<ScriptHostFunction> declarations{
        {"world", {}, ScriptKind::Nil, [&](std::span<const ScriptValue>) -> ScriptValue {
            active();
            require(!declared, "Company world was already declared");
            if (scriptedGateway) {
                require(candidate.initializedWorld.has_value(), "Opening world requires the gateway phase");
                candidate.population.emplace();
            }
            declared = true;
            return {};
        }},
        {"resource", {ScriptKind::String}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active();
            return readResource(string(a[0]));
        }},
        {"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
            }},
        {"random31", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(random.draw(0, INT32_MAX));
        }},
        {"land", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto x = integer(a[0], 0, 593), y = integer(a[1], 0, 314);
                const auto &image = map();
                return image.rgba[(static_cast<std::size_t>(y) * image.width + x) * 4] != 0;
            }},
        {"occupied", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto x = integer(a[0], 0, 593), y = integer(a[1], 0, 314), margin = integer(a[2], 0, 594);
                return std::ranges::any_of(candidate.hosts, [&](const auto &value) {
                    return std::abs(value.location.x - x) <= margin && std::abs(value.location.y - y) <= margin;
                });
            }},
        {"company", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing(); require(world.companies.size() < 256, "Company-world company limit exceeded");
                require(!factory || string(a[1]).empty(), "Person creation cannot create mailbox actors");
                if (plot) require(string(a[1]).empty() && string(a[2]).empty() && !std::get<bool>(a[7]),
                                  "Plot-company services must be attached after birth");
                else require(!companies || (!string(a[1]).empty() && !string(a[2]).empty()),
                             "Company-world services must be declared");
                if (authored) require(world.companies.size() == state.companyWorld->companies.size() &&
                                      string(a[0]) == inputs.definition->company && !std::get<bool>(a[7]),
                                      "An authored LAN requires its own untargetable mailbox company");
                if (companyBirth) require(world.companies.size() == previousCompanies && string(a[0]) == inputs.birth->name &&
                                          !std::get<bool>(a[7]), "Opening company factory requires one requested company");
                world.companies.push_back({string(a[0]), string(a[1]), string(a[2]), integer(a[3], 0),
                    integer(a[4], 0), integer(a[5]), integer(a[6]), std::get<bool>(a[7])});
                auto &company = world.companies.back();
                company.stock.emplace();
                if (readCompanyNames && company.type == 3) {
                    const auto existing = std::span(world.companies).first(world.companies.size() - 1);
                    if (std::ranges::find(existing, company.name, &SessionCompany::name) != existing.end()) {
                        require(created.contains(company.publicHost), "Repeated bank company requires its new Public Access server");
                        auto &publicServer = computer(a[2]);
                        require(publicServer.company == company.name && publicServer.security.type == 1,
                                "Repeated bank company requires its own Public Access server");
                        company.repeatedName = company.name;
                        company.name = "bank:" + company.publicHost;
                        publicServer.company = company.name;
                    }
                }
                if (authored) {
                    auto &actors = *candidate.actorWorld;
                    actors.order.push_back(MailboxActor{inputs.definition->company});
                    actors.mailboxes.push_back({inputs.definition->company, {}, {},
                        createRatings({ActorRatingKind::Mailbox}), SessionIncomingMail{}});
                }
                return {};
            }},
        {"computer", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Integer, ScriptKind::Boolean,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean,
            ScriptKind::Boolean}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing();
                const bool reserved = authored && string(a[0]) == inputs.definition->address;
                if (reserved) require(authoredOfficials && !created.contains(inputs.definition->address) &&
                                      string(a[1]) == inputs.definition->name && string(a[2]) == inputs.definition->company &&
                                      integer(a[5]) == inputs.definition->x && integer(a[6]) == inputs.definition->y &&
                                      integer(a[10]) == 0x40 && !std::get<bool>(a[9]),
                                      "Authored LAN computer must match its declared location and company");
                else require(candidate.hosts.size() < maxWorldHosts && !candidate.findHost(string(a[0])), "Duplicate host or host limit exceeded");
                require(!computerFactory || (created.empty() && string(a[2]) == serverName),
                        "Computer creation is limited to one captured-company computer");
                require(!companyBirth || string(a[2]) == inputs.birth->name, "Opening company factory cannot create a foreign computer");
                if (plot) (void)newbornCompany(string(a[2]));
                const auto text = [&](const ScriptValue &id, const ScriptValue &value) {
                    return SessionText{std::string(target), string(id), {{companies || computerFactory ? "company" : "value", string(value)}}};
                };
                created.emplace(string(a[0]));
                const auto title = plot && string(a[3]) == "hacker-elite:world.population.identity"
                    ? SessionText{std::string(target), string(a[3]), {{"value", string(a[1])}}}
                    : text(a[3], companies || computerFactory ? a[2] : a[1]);
                if (!reserved) candidate.hosts.push_back({string(a[0]), title, text(a[4], a[2]),
                    {integer(a[5], 0, 593), integer(a[6], 0, 314)}, static_cast<std::uint32_t>(integer(a[8], 0, 2)),
                    std::get<bool>(a[7]), {}, {}, std::get<bool>(a[9])});
                world.computers.push_back({string(a[0]), string(a[1]), computerFactory ? std::string(inputs.serverCompany) : string(a[2]),
                    {integer(a[10], 0), integer(a[11]), integer(a[12], 0, 31), {}}, integer(a[13], 0),
                    std::get<bool>(a[14]), std::get<bool>(a[15]), {}});
                if (factory || computerFactory || authored) world.computers.back().logs.emplace();
                if (fileServer) world.computers.back().layout = ComputerLayout::FileServer;
                return {};
            }},
        {"system", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = computer(a[0]);
                require(value.security.systems.size() < WorldSecurity::maxSystems, "Computer security limit exceeded");
                value.security.systems.push_back({integer(a[1], 0), integer(a[2], 0), std::get<bool>(a[3]), false}); return {};
            }},
        {"account", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = computer(a[0]);
                value.addAccount({string(a[1]), string(a[2]), integer(a[3], 0)}); return {};
            }},
        {"bank", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                computer(a[0]);
                auto &value = host(string(a[0]));
                require(!value.files, "Computer bank was already declared");
                value.files.emplace(integer(a[1], 0, FileBank::maxCapacity)); return {};
            }}
    };
    const auto requireCompanyBirthPhase = [&] {
        writing();
        require(!openingPeople || (!candidate.criminal && !candidate.socialSecurity),
                "Opening company factories must run before the record databases");
    };
    const auto declaredCompany = [&](std::string_view name) -> SessionCompany * {
        const auto declared = std::span(world.companies).subspan(previousCompanies);
        const auto match = std::find_if(declared.rbegin(), declared.rend(), [&](const SessionCompany &company) {
            return readCompanyNames ? company.nativeName() == name : company.name == name;
        });
        return match == declared.rend() ? nullptr : &*match;
    };
    const auto bindCompanyFactory = [&](const char *name, auto create) {
        declarations.push_back({name, {ScriptKind::String}, ScriptKind::String,
            [&, create, requested = std::set<std::string>{}](std::span<const ScriptValue> a) mutable -> ScriptValue {
                requireCompanyBirthPhase();
                const auto *company = declaredCompany(string(a[0]));
                require(company && requested.emplace(company->name).second,
                        "Company factory requires one request per newly declared company");
                try {
                    candidate.randomSeed = random.state();
                    auto result = create(content, candidate, company->name, openingSource, cancellation);
                    candidate = std::move(result.state);
                    random = SessionRandom(candidate.randomSeed);
                    if (plot && !result.address.empty()) created.insert(result.address);
                    return std::move(result.address);
                } catch (const ScriptError &error) { childFailure = error.reason; throw; }
            }});
    };
    if (plot || authored || ((openingPeople || warmupCompanies || openingFinancial || companyBirth) &&
                             selected.requirements.contains("internal-services-v1")))
        bindCompanyFactory("create_internal_services", prepareInternalServices);
    if (openingFinancial && selected.requirements.contains("public-bank-v1"))
        bindCompanyFactory("create_public_bank", preparePublicBank);
    if (companies || financialInitialization || openingPeople) {
        if (plot || selected.requirements.contains("company-mainframe-creation-v1"))
            bindCompanyFactory("create_mainframe", prepareCentralMainframe);
        if (plot || selected.requirements.contains("company-lan-creation-v1"))
            bindCompanyFactory("create_lan", prepareLanComputer);
        if (plot || selected.requirements.contains("company-stock-v1")) {
            declarations.push_back({"initialize_stock", {ScriptKind::String}, ScriptKind::Nil,
                [&, initialized = std::set<std::string>{}, stock = CompanyStockInitializer(content, cancellation)]
                (std::span<const ScriptValue> a) mutable -> ScriptValue {
                    requireCompanyBirthPhase();
                    auto *declared = declaredCompany(string(a[0]));
                    require(declared && initialized.insert(declared->name).second,
                            "Stock initialization requires a company born in this invocation");
                    try {
                        stock.initialize(*declared, candidate.date, random);
                    } catch (const ScriptError &error) { childFailure = error.reason; throw; }
                    return {};
                }});
        }
        if (plot || (!openingPeople && selected.requirements.contains("company-access-terminal-v1"))) {
            declarations.push_back({"access_terminal", {ScriptKind::String}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    auto &machine = computer(a[0]);
                    require(!machine.layout && machine.security.type == 0 && host(machine.address).targetable == false,
                            "Access terminal requires a new untargetable type-0 computer");
                    machine.layout = ComputerLayout::AccessTerminal;
                    machine.logs.emplace();
                    return {};
                }});
        }
    }
    std::vector<std::size_t> plotPeople;
    if (plot) {
        const auto personAt = [&](const ScriptValue &slot) -> const SessionActorReference & {
            active();
            const auto index = integer(slot, 1, static_cast<std::int32_t>(plotPeople.size())) - 1;
            return candidate.actorWorld->order[plotPeople[index]];
        };
        const auto targetable = [&](const SessionActorReference &actor) {
            if (const auto *person = std::get_if<PersonActor>(&actor)) return candidate.findPerson(person->person)->targetable;
            if (const auto *mailbox = std::get_if<MailboxActor>(&actor)) {
                const auto company = std::ranges::find(world.companies, mailbox->company, &SessionCompany::name);
                return company->mailboxTargetable;
            }
            return false;
        };
        declarations.push_back({"person_count", {}, ScriptKind::Integer, [&](auto) -> ScriptValue {
            active();
            const auto &order = candidate.actorWorld->order;
            if (plotPeople.size() != order.size())
                plotPeople = worldNameOrder(order, [&](const auto &actor) { return candidate.actorFacts(actor)->name; });
            return std::int64_t(plotPeople.size());
        }});
        declarations.push_back({"person_name", {ScriptKind::Integer}, ScriptKind::String, [&, personAt](auto a) -> ScriptValue {
            return std::string(candidate.actorFacts(personAt(a[0]))->name);
        }});
        declarations.push_back({"person_targetable", {ScriptKind::Integer}, ScriptKind::Boolean,
            [personAt, targetable](auto a) -> ScriptValue { return targetable(personAt(a[0])); }});
        declarations.push_back({"person_status", {ScriptKind::Integer}, ScriptKind::Integer, [&, personAt](auto a) -> ScriptValue {
            const auto status = candidate.actorFacts(personAt(a[0]))->status;
            require(status.has_value(), "Plot officer status is unavailable");
            return std::int64_t(*status);
        }});
        declarations.push_back({"create_person", {}, ScriptKind::String, [&](auto) -> ScriptValue {
            writing();
            try {
                candidate.randomSeed = random.state();
                auto result = preparePersonCreation(content, candidate, openingSource, PersonKind::Ordinary, cancellation);
                candidate = std::move(result.state);
                random = SessionRandom(candidate.randomSeed);
                return candidate.findPerson(result.person)->name;
            } catch (const ScriptError &error) { childFailure = error.reason; throw; }
        }});
        declarations.push_back({"set_officer", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Boolean},
            ScriptKind::Nil, [&, targetable](auto a) -> ScriptValue {
                auto &company = newbornCompany(string(a[0]));
                const auto actor = candidate.findActor(string(a[2]));
                require(actor && targetable(*actor) && candidate.actorFacts(*actor)->status == 0,
                        "Plot officer must be a targetable person with status zero");
                const auto &role = string(a[1]);
                require(role == "director" || role == "administrator", "Unknown plot officer role");
                auto &officer = role == "director" ? company.managingDirector : company.administrator;
                require(!officer, "Plot officer was already assigned");
                officer = string(a[2]);
                if (std::get<bool>(a[3])) {
                    if (const auto *person = std::get_if<PersonActor>(&*actor)) candidate.findPerson(person->person)->targetable = false;
                    else if (const auto *mailbox = std::get_if<MailboxActor>(&*actor)) {
                        const auto owner = std::ranges::find(world.companies, mailbox->company, &SessionCompany::name);
                        owner->mailboxTargetable = false;
                    }
                }
                return {};
            }});
        declarations.push_back({"retire_computer", {ScriptKind::String}, ScriptKind::Nil, [&](auto a) -> ScriptValue {
            auto &value = computer(a[0]);
            host(value.address).targetable = false;
            return {};
        }});
        declarations.push_back({"mainframe_cypher", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer},
            ScriptKind::Nil, [&](auto a) -> ScriptValue {
            auto &value = computer(a[0]);
            require(value.security.type == 4 && value.highSecurity && !value.cypherDifficulty,
                    "Plot cypher requires a new high-security mainframe without a cypher");
            value.cypherDifficulty = integer(a[1], 0);
            value.highSecurity->push_back({SecurityChallengeKind::Cypher, integer(a[2], 0)});
            return {};
        }});
        declarations.push_back({"attach_mailbox", {ScriptKind::String, ScriptKind::String, ScriptKind::String},
            ScriptKind::Nil, [&](auto a) -> ScriptValue {
                auto &company = newbornCompany(string(a[0]));
                const auto &publicServer = computer(a[1]);
                require(company.mailbox.empty() && !string(a[2]).empty() && publicServer.company == company.name &&
                            publicServer.security.type == 1, "Plot mailbox requires its new public server");
                company.publicHost = publicServer.address;
                company.mailbox = string(a[2]);
                auto &actors = *candidate.actorWorld;
                actors.order.push_back(MailboxActor{company.name});
                actors.mailboxes.push_back({company.name, company.publicHost, {},
                    createRatings({ActorRatingKind::Mailbox}), SessionIncomingMail{}});
                auto &mailbox = actors.mailboxes.back();
                mailbox.remoteHost = mailbox.localHost;
                try {
                    mailbox.connection = createActorConnection(content, candidate, ActorConnectionKind::Mailbox,
                        mailbox.localHost, cancellation);
                } catch (const ScriptError &error) { childFailure = error.reason; throw; }
                return {};
            }});
    }
    if (financialRecord) std::erase_if(declarations, [](const auto &host) {
        return host.name != "world" && host.name != "resource" && host.name != "random" && host.name != "random31";
    });
    if (fileServer) {
        std::erase_if(declarations, [](const auto &host) {
            return host.name != "computer" && host.name != "bank" && host.name != "land" &&
                host.name != "occupied" && host.name != "random" && host.name != "random31";
        });
        declarations.push_back({"computer_named", {ScriptKind::String}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto &name = string(a[0]);
                require(!name.empty() && name.size() <= 127 && name.find('\0') == name.npos, "Invalid computer lookup name");
                const auto found = std::ranges::find(state.companyWorld->computers, name, &SessionComputer::name);
                return found == state.companyWorld->computers.end() ? std::string{} : found->address;
            }});
    }
    std::vector<std::size_t> locationOrder;
    if (internal || mainframe || lan || authored) {
        if (!authored) {
            std::erase_if(declarations, [](const auto &host) { return host.name == "world" || host.name == "company"; });
            declarations.push_back({"company_size", {}, ScriptKind::Integer, [&](auto) -> ScriptValue {
                active(); return std::int64_t(std::ranges::find(world.companies, serverName, &SessionCompany::name)->size);
            }});
        }
        declarations.push_back({"location_count", {}, ScriptKind::Integer,
            [&](auto) -> ScriptValue { active(); return std::int64_t(candidate.hosts.size()); }});
        declarations.push_back({"location_address", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); return candidate.hosts[integer(a[0], 1, std::int32_t(candidate.hosts.size())) - 1].address;
            }});
        declarations.push_back({"location_index_address", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active();
                const auto &locations = candidate.hosts;
                const auto position = integer(a[0], 1, std::int32_t(locations.size())) - 1;
                if (locationOrder.size() != locations.size())
                    locationOrder = worldNameOrder(locations, &SessionHost::address);
                return locations[locationOrder[position]].address;
            }});
        declarations.push_back({"world_date", {}, ScriptKind::Integer,
            [&](auto) -> ScriptValue { active(); return std::int64_t(state.date); }});
        declarations.push_back({"file", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Number, ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                computer(a[0]); auto &files = host(string(a[0])).files;
                require(files.has_value(), "Generated file requires a bank");
                return files->insert({string(a[1]), integer(a[2]), integer(a[3]), integer(a[4]), integer(a[5]),
                    static_cast<float>(std::get<double>(a[6])), integer(a[7])}).has_value();
            }});
        declarations.push_back({"log", {ScriptKind::String, ScriptKind::Integer, ScriptKind::String, ScriptKind::String,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = computer(a[0]); const auto date = std::get<std::int64_t>(a[1]);
                require(date >= 0 && std::uint64_t(date) <= UINT32_MAX && value.logs, "Invalid generated log date/bank");
                const auto caption = content.format(target, "en", string(a[6]), {}).message.text;
                value.logs->append({std::uint32_t(date), string(a[2]), string(a[3]), integer(a[4]), integer(a[5]),
                    {caption, std::nullopt, std::nullopt}});
                return {};
            }});
    }
    if (mainframe || publicBank || lan || authored) {
        declarations.push_back({"challenges", {ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = computer(a[0]);
                require(!value.highSecurity, "Generated requirements were already captured");
                value.highSecurity.emplace(); return {};
            }});
        declarations.push_back({"cypher", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = computer(a[0]);
                require(!value.cypherDifficulty, "Generated cypher difficulty was already captured");
                value.cypherDifficulty = integer(a[1],0); return {};
            }});
        declarations.push_back({"challenge", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = computer(a[0]);
                const auto &name = string(a[1]);
                require(name == "password" || name == "voice" || name == "cypher", "Unknown generated challenge kind");
                const auto kind = name == "password" ? SecurityChallengeKind::Password :
                    name == "voice" ? SecurityChallengeKind::Voice : SecurityChallengeKind::Cypher;
                require(value.highSecurity && value.highSecurity->size() < 3 &&
                    std::ranges::none_of(*value.highSecurity,[&](const auto &row){return row.kind == kind;}) &&
                    (kind != SecurityChallengeKind::Cypher || value.cypherDifficulty), "Invalid generated requirement");
                value.highSecurity->push_back({kind,integer(a[2],0)}); return {};
            }});
    }
    if (publicBank) {
        std::erase_if(declarations, [](const auto &host) {
            return host.name == "world" || host.name == "company" || host.name == "bank" || host.name == "account";
        });
        declarations.push_back({"financial_bank", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = computer(a[0]);
                require(value.security.type == 8 && !candidate.findFinancialBank(value.address),
                        "Public bank requires a new TYPE-8 computer");
                candidate.financial->banks.push_back({value.address, FinancialBank(integer(a[1]))});
                return {};
            }});
    }
    if (publicBank || lan || authored) {
        declarations.push_back({"password_challenge", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = computer(a[0]);
                require(!value.passwordChallenge, "Generated password challenge was already captured");
                value.passwordChallenge = SessionPasswordChallenge{string(a[1]), integer(a[2], 0)};
                return {};
            }});
    }
    if (lan || authored)
        addLanTopologyBindings(declarations, candidate, target, computer, host,
            authored && selected.requirements.contains("authored-main-server-security-v1"),
            lan && selected.requirements.contains("lan-link-anchors-v1"));
    if (authored) {
        addAuthoredLanBindings(declarations, *inputs.definition, computer, active);
        declarations.push_back({"authored_officials", {}, ScriptKind::Nil,
            [&writing, &authoredOfficials, &world, previousCompanies, &candidate, &random, &content,
             &source, &cancellation, &childFailure](auto) -> ScriptValue {
                writing();
                require(!authoredOfficials && world.companies.size() == previousCompanies + 1,
                        "Authored officials require a new company");
                candidate.randomSeed = random.state();
                try {
                    candidate = prepareActorWorld(content, candidate, cancellation);
                    auto &mailbox = candidate.actorWorld->mailboxes.back();
                    mailbox.remoteHost = mailbox.localHost;
                    mailbox.connection = createActorConnection(content, candidate, ActorConnectionKind::Mailbox,
                        mailbox.localHost ? std::optional<std::string_view>(*mailbox.localHost) : std::nullopt, cancellation);
                    candidate = prepareCompanyAdministrators(content, candidate, source, cancellation);
                } catch (const ScriptError &error) { childFailure = error.reason; throw; }
                random = SessionRandom(candidate.randomSeed);
                authoredOfficials = true;
                return {};
            }});
    }
    if (captureCompanyNames) {
        declarations.push_back({"capture_company_naming_pools", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing();
                const auto &prefixes = string(a[0]);
                const auto &suffixes = string(a[1]);
                require(!companyNames && !suffixes.empty() && prefixes.size() <= 65536 && suffixes.size() <= 65536 &&
                            prefixes.find('\0') == prefixes.npos && suffixes.find('\0') == suffixes.npos,
                        "Invalid or repeated opening company naming pools");
                companyNames = CompanyNamingPools{prefixes, suffixes};
                return {};
            }});
    }
    if (readCompanyNames) {
        declarations.push_back({"opening_company_naming_pool", {ScriptKind::String}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing();
                const auto &kind = string(a[0]);
                require(inputs.openingNames->has_value(), "Opening company naming pools were not captured");
                if (kind == "prefixes") return inputs.openingNames->value().prefixes;
                require(kind == "suffixes", "Unknown opening company naming pool");
                return inputs.openingNames->value().suffixes;
            }});
    }
    if (people) {
        if (naming) {
            declarations.push_back({"naming_known", {}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue>) -> ScriptValue { writing(); return state.personNames.has_value(); }});
            declarations.push_back({"naming_pool", {ScriptKind::String}, ScriptKind::String,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    writing();
                    require(state.personNames.has_value(), "Person naming pools are unknown");
                    const auto &kind = string(a[0]);
                    if (kind == "forenames") return state.personNames->forenames;
                    if (kind == "surnames") return state.personNames->surnames;
                    require(kind == "aliases", "Unknown person naming pool");
                    return state.personNames->aliases;
                }});
            declarations.push_back({"capture_naming_pools", {ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    writing(); require(!namesCaptured, "Person naming pools were already captured");
                    candidate.personNames = SessionPersonNames{string(a[0]), string(a[1]), string(a[2])};
                    namesCaptured = true; return {};
                }});
        }
        const auto person = [&](const ScriptValue &value) -> SessionPerson & {
            writing();
            const auto id = std::get<std::int64_t>(value);
            require(id > 0 && std::uint64_t(id) <= UINT32_MAX, "Invalid generated person ID");
            auto &people = candidate.population->people;
            const auto found = std::ranges::find(people, static_cast<PersonId>(id), &SessionPerson::id);
            require(found != people.end() && (!factory || createdPerson == found->id), "Unknown generated person");
            return *found;
        };
        const auto record = [&, person](std::optional<PersonId> id) {
            writing();
            require(candidate.population->academicHost.has_value(), "Academic role is unknown");
            auto &bank = factory ? existingRecords(*candidate.population->academicHost) :
                                   computer(ScriptValue(*candidate.population->academicHost)).records;
            if (!academic) academic = std::make_unique<AcademicRecordRule>(content, cancellation);
            const auto result = id ? [&] {
                const auto &value = person(ScriptValue(std::int64_t(*id)));
                return academic->generate(value.name, value.age, random.state());
            }() : academic->registered(candidate.profile.registration.name, random.state());
            bank.insertSorted(result.fields, "Name");
            random = SessionRandom(result.randomSeed);
        };
        declarations.push_back({"person", {ScriptKind::String, ScriptKind::Integer, ScriptKind::String,
            ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean},
            ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing();
                auto &population = *candidate.population;
                require(!openingPeople || companiesOpened, "Opening requires ordinary companies before people");
                require(openingRecordsComplete(), "Opening requires record databases and previous person records");
                require(!earlyFinancial || (openingFinancialDeclared && (candidate.financial->banks.empty() ||
                            candidate.financial->people.size() == population.people.size())),
                        "Opening requires banks and financial records for previous people");
                require(!factory || !createdPerson, "Person creation already declared a person");
                require(population.people.size() < 256 && population.nextPersonId != UINT32_MAX,
                        "Population person limit or counter exhausted");
                const auto id = population.nextPersonId++;
                population.people.push_back({id, string(a[0]), string(a[2]), string(a[3]), string(a[4]),
                    integer(a[1], 0, 150), integer(a[5], 0), integer(a[6], 0), std::get<bool>(a[7]), {},
                    createRatings({ActorRatingKind::Person}), SessionIncomingMail{}});
                if (factory) { createdPerson = id; candidate.actorWorld->order.push_back(PersonActor{id}); }
                return std::int64_t(id);
            }});
        declarations.push_back({"agent", {ScriptKind::Integer, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&, person](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = person(a[0]);
                require(!value.agent, "Agent facts were already declared");
                const auto ratings = createRatings({ActorRatingKind::Agent, integer(a[2], 0), value.ratings});
                value.agent = SessionAgentFacts{string(a[1])};
                value.ratings = ratings;
                return {};
            }});
        declarations.push_back({"academic", {ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                computer(a[0]);
                require(!candidate.population->academicHost, "Academic role was already declared");
                require(!separateRecordDatabases || openingDatabasesReady(),
                        "Academic role requires the opening record databases");
                candidate.population->academicHost = string(a[0]); return {};
            }});
        declarations.push_back({"academic_record", {ScriptKind::Integer}, ScriptKind::Nil,
            [&, person, record](std::span<const ScriptValue> a) -> ScriptValue { record(person(a[0]).id); return {}; }});
        declarations.push_back({"registered_record", {}, ScriptKind::Nil,
            [&, record](std::span<const ScriptValue>) -> ScriptValue { record({}); return {}; }});
        if (openingRecordHosts) {
            const auto openRecordDatabase = [&](bool criminalDatabase) {
                const bool prepared = criminalDatabase ? candidate.criminal.has_value() : candidate.socialSecurity.has_value();
                require(!prepared && candidate.population->people.empty(),
                        "Opening record database must be prepared once before the first person");
                const auto prepare = criminalDatabase ? prepareCriminalWorld : prepareSocialSecurity;
                candidate.randomSeed = random.state();
                try {
                    candidate = prepare(content, candidate, openingSource, cancellation);
                } catch (const ScriptError &error) { childFailure = error.reason; throw; }
                random = SessionRandom(candidate.randomSeed);
            };
            if (separateRecordDatabases) {
                for (const bool criminalDatabase : {true, false}) {
                    const auto name = criminalDatabase ? "open_criminal_database" : "open_social_security_database";
                    declarations.push_back({name, {}, ScriptKind::Nil,
                        [&, criminalDatabase, openRecordDatabase](std::span<const ScriptValue>) -> ScriptValue {
                            writing();
                            openRecordDatabase(criminalDatabase);
                            return {};
                        }});
                }
            } else {
                declarations.push_back({"open_record_worlds", {}, ScriptKind::Boolean,
                    [&, openRecordDatabase](std::span<const ScriptValue>) -> ScriptValue {
                        writing();
                        if (!earlyRecords) return false;
                        openRecordDatabase(true);
                        openRecordDatabase(false);
                        return true;
                    }});
            }
        }
        if (scriptedGateway) {
            declarations.push_back({"open_gateway", {}, ScriptKind::Nil,
                [&](std::span<const ScriptValue>) -> ScriptValue {
                    active();
                    require(!declared && !candidate.initializedWorld,
                            "Opening gateway must be prepared once before world declaration");
                    candidate.randomSeed = random.state();
                    try {
                        openGateway();
                    } catch (const ScriptError &error) { childFailure = error.reason; throw; }
                    random = SessionRandom(candidate.randomSeed);
                    previousCompanies = world.companies.size();
                    return {};
                }});
        }
        if (openingPeople) {
            const auto openFixedServices = [&] {
                require(!fixedServicesOpened && openingDatabasesReady() && candidate.population->people.empty(),
                        "Opening fixed services require the record phase and must precede people");
                candidate.randomSeed = random.state();
                try {
                    if (earlyGateway) {
                        const auto phase = inputs.warmup ? FixedComputerOpeningPhase::WarmupServices :
                                                                 FixedComputerOpeningPhase::Services;
                        candidate = prepareFixedComputerOpening(content, candidate, openingSource, phase, cancellation);
                    } else {
                        candidate = prepareInitializedComputers(content, candidate, openingSource.read, true, cancellation);
                    }
                    if (legacyPublicRoute) recordPublicConnection();
                } catch (const ScriptError &error) { childFailure = error.reason; throw; }
                random = SessionRandom(candidate.randomSeed);
                fixedServicesOpened = true;
            };
            if (separateFixedServices) {
                declarations.push_back({"open_fixed_services", {}, ScriptKind::Nil,
                    [&, openFixedServices](std::span<const ScriptValue>) -> ScriptValue {
                        writing();
                        openFixedServices();
                        return {};
                    }});
            }
            if (scriptedPublicRoute) {
                declarations.push_back({"open_public_connection", {}, ScriptKind::Boolean,
                    [&](std::span<const ScriptValue>) -> ScriptValue {
                        writing();
                        require(fixedServicesOpened && !companiesOpened && !publicRouteRequested,
                                "Opening public connection requires fixed services and must precede companies");
                        publicRouteRequested = true;
                        try {
                            if (selectOpeningPublicConnection(content, cancellation)) recordPublicConnection();
                        } catch (const ScriptError &error) { childFailure = error.reason; throw; }
                        return inputs.warmup->publicRouteOpened;
                    }});
            }
            declarations.push_back({"open_companies", {}, ScriptKind::Nil,
                [&, openFixedServices](std::span<const ScriptValue>) -> ScriptValue {
                    writing();
                    require(!companiesOpened && candidate.population->people.empty(),
                            "Opening companies must be prepared once before people");
                    if (!separateFixedServices) openFixedServices();
                    require(fixedServicesOpened, "Opening companies require the fixed-service phase");
                    candidate.randomSeed = random.state();
                    try {
                        const auto phase = inputs.warmup ? PopulationDomain::WarmupCompanies : PopulationDomain::OpeningCompanies;
                        candidate = prepareGeneratedWorld(phase, content, candidate, openingSource, cancellation,
                            {.openingNames = sharedNames}).state;
                    } catch (const ScriptError &error) { childFailure = error.reason; throw; }
                    random = SessionRandom(candidate.randomSeed);
                    companiesOpened = true;
                    return {};
                }});
        }
        if (openingFinancialHost) {
            declarations.push_back({"open_financial_world", {}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue>) -> ScriptValue {
                    writing();
                    if (!earlyFinancial) return false;
                    require(!openingPeople || companiesOpened, "Opening banks require the ordinary company phase");
                    require(!openingFinancialDeclared && candidate.population->people.empty() && !candidate.financial,
                            "Opening banks must be prepared once before the first person");
                    candidate.randomSeed = random.state();
                    try {
                        candidate = prepareInitializedComputers(content, candidate, openingSource.read, true, cancellation);
                        const auto bankPhase = inputs.warmup ? PopulationDomain::OpeningFinancial : PopulationDomain::Financial;
                        candidate = prepareGeneratedWorld(bankPhase, content, candidate, openingSource,
                            cancellation, {.initial = true, .openingNames = sharedNames}).state;
                    } catch (const ScriptError &error) { childFailure = error.reason; throw; }
                    random = SessionRandom(candidate.randomSeed);
                    openingFinancialDeclared = true;
                    return !candidate.financial->banks.empty();
                }});
            declarations.push_back({"opening_financial_record", {ScriptKind::Integer}, ScriptKind::Nil,
                [&, person](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto id = person(a[0]).id;
                    require(earlyFinancial && openingFinancialDeclared && !candidate.financial->banks.empty() &&
                                candidate.population->people.back().id == id,
                            "Opening financial record requires the current person and prepared banks");
                    prepareRecord(id, true);
                    return {};
                }});
        }
        if (factory || openingRecordHosts) {
            for (const bool criminalRecord : {false, true}) {
                const auto name = factory ? (criminalRecord ? "criminal_record" : "social_record") :
                                            (criminalRecord ? "opening_criminal_record" : "opening_social_record");
                declarations.push_back({name, {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
                    [&, person, criminalRecord](std::span<const ScriptValue> a) -> ScriptValue {
                        const auto &value = person(a[0]);
                        auto &count = openingRecordCounts[criminalRecord];
                        if (!factory) {
                            const auto &people = candidate.population->people;
                            require(earlyRecords && openingDatabasesReady() && people.back().id == value.id &&
                                        count + 1 == people.size(), "Opening record requires the latest person once per database");
                        }
                        const auto &role = criminalRecord ? candidate.criminal->host : candidate.socialSecurity->host;
                        if (!role) {
                            require(!factory, "Created person record role is absent");
                            ++count;
                            return {};
                        }
                        auto &bank = existingRecords(*role);
                        const auto result = [&] {
                            if (criminalRecord) {
                                if (!criminalRecords) criminalRecords = std::make_unique<CriminalRecordRule>(content, cancellation);
                                return criminalRecords->generate(value.name, value.age, recordUplinkRating(value), random.state());
                            }
                            if (!socialRecords) socialRecords = std::make_unique<SocialSecurityRecordRule>(content, cancellation);
                            return socialRecords->generate(value.name, value.age, random.state());
                        }();
                        bank.insertSorted(result.fields, string(a[1]));
                        random = SessionRandom(result.randomSeed);
                        if (!factory) ++count;
                        return {};
                    }});
            }
        }
        if (factory) {
            std::erase_if(declarations, [](const auto &host) { return host.name == "academic" || host.name == "registered_record"; });
            declarations.push_back({"company_administrator", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    writing(); const auto found = std::ranges::find(world.companies, string(a[0]), &SessionCompany::name);
                    require(found != world.companies.end() && std::size_t(found - world.companies.begin()) >= state.companyWorld->companies.size() &&
                                !found->administrator, "Created company administrator is unavailable or already captured");
                    found->administrator = string(a[1]); return {};
                }});
            declarations.push_back({"company_managing_director", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    writing(); const auto found = std::ranges::find(world.companies, string(a[0]), &SessionCompany::name);
                    require(found != world.companies.end() && std::size_t(found - world.companies.begin()) >= state.companyWorld->companies.size() &&
                                !found->managingDirector, "Created company managing director is unavailable or already captured");
                    found->managingDirector = string(a[1]); return {};
                }});
            declarations.push_back({"person_status", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
                [&, person](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto id = person(a[0]).id;
                    require(std::ranges::none_of(candidate.npcWorld->people, [&](const auto &value) { return value.person == id; }),
                            "Created person status was already declared");
                    candidate.npcWorld->people.push_back({id, integer(a[1]), {}, {}, {}}); return {};
                }});
            declarations.push_back({"financial_record", {ScriptKind::Integer}, ScriptKind::Nil,
                [&, person](std::span<const ScriptValue> a) -> ScriptValue {
                    prepareRecord(person(a[0]).id, false);
                    return {};
                }});
        }
    }
    if (social || criminal) {
        const auto person = [&](const ScriptValue &value) -> const SessionPerson & {
            active();
            const auto id = std::get<std::int64_t>(value);
            require(id > 0 && std::uint64_t(id) <= UINT32_MAX, "Invalid record person ID");
            const auto &people = state.population->people;
            const auto found = std::ranges::find(people, static_cast<PersonId>(id), &SessionPerson::id);
            require(found != people.end(), "Unknown record person");
            return *found;
        };
        const auto record = [&, person](std::optional<PersonId> id, const std::string &sort) {
            writing();
            const auto &role = criminal ? candidate.criminal->host : candidate.socialSecurity->host;
            require(role.has_value(), "Record database role is unknown");
            auto &bank = computer(ScriptValue(*role)).records;
            const auto result = [&] {
                if (criminal) {
                    if (!criminalRecords) criminalRecords = std::make_unique<CriminalRecordRule>(content, cancellation);
                    if (!id) return criminalRecords->registered(candidate.profile.registration.name, random.state());
                    const auto &value = person(ScriptValue(std::int64_t(*id)));
                    return criminalRecords->generate(value.name, value.age, recordUplinkRating(value), random.state());
                }
                if (!socialRecords) socialRecords = std::make_unique<SocialSecurityRecordRule>(content, cancellation);
                if (!id) return socialRecords->registered(candidate.profile.registration.name, random.state());
                const auto &value = person(ScriptValue(std::int64_t(*id)));
                return socialRecords->generate(value.name, value.age, random.state());
            }();
            const auto added = bank.insertSorted(result.fields, sort);
            random = SessionRandom(result.randomSeed);
            return std::int64_t(added);
        };
        declarations.push_back({"company_exists", {ScriptKind::String}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); return std::ranges::any_of(state.companyWorld->companies, [&](const auto &c) { return c.name == string(a[0]); });
            }});
        declarations.push_back({"person_count", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(state.population->people.size()); }});
        declarations.push_back({"person_id", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto index = integer(a[0], 0);
                require(std::size_t(index) < state.population->people.size(), "Record person index is out of range");
                return std::int64_t(state.population->people[index].id);
            }});
        declarations.push_back({"person_name", {ScriptKind::Integer}, ScriptKind::String,
            [person](std::span<const ScriptValue> a) -> ScriptValue { return person(a[0]).name; }});
        declarations.push_back({"person_age", {ScriptKind::Integer}, ScriptKind::Integer,
            [person](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(person(a[0]).age); }});
        declarations.push_back({social ? "social" : "criminal", {ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                computer(a[0]);
                auto &role = criminal ? candidate.criminal->host : candidate.socialSecurity->host;
                require(!role, "Record database role was already declared"); role = string(a[0]); return {};
            }});
        declarations.push_back({"account_field", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &bank = computer(a[0]).records;
                const auto found = std::ranges::find_if(bank.entries(), [&](const auto &entry) {
                    const auto name = entry.fields.find("Name");
                    return name != entry.fields.end() && name->second == string(a[1]) && entry.fields.contains("Password");
                });
                require(found != bank.entries().end(), "Unknown new account");
                bank.setField(found->id, string(a[2]), string(a[3])); return {};
            }});
        if (social) {
            declarations.push_back({"social_record", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
                [person, record](std::span<const ScriptValue> a) -> ScriptValue { record(person(a[0]).id, string(a[1])); return {}; }});
            declarations.push_back({"social_registered_record", {ScriptKind::String}, ScriptKind::Nil,
                [record](std::span<const ScriptValue> a) -> ScriptValue { record({}, string(a[0])); return {}; }});
        } else {
            declarations.push_back({"person_rating", {ScriptKind::Integer}, ScriptKind::Integer,
                [person](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto &value = person(a[0]); return std::int64_t(recordUplinkRating(value));
                }});
            declarations.push_back({"cypher", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    auto &value = computer(a[0]);
                    require(!value.cypherDifficulty, "Cypher setup was already declared");
                    value.cypherDifficulty = integer(a[1], 0); return {};
                }});
            declarations.push_back({"criminal_record", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
                [person, record](std::span<const ScriptValue> a) -> ScriptValue { return record(person(a[0]).id, string(a[1])); }});
            declarations.push_back({"criminal_registered_record", {ScriptKind::String}, ScriptKind::Integer,
                [record](std::span<const ScriptValue> a) -> ScriptValue { return record({}, string(a[0])); }});
            declarations.push_back({"record_field", {ScriptKind::String, ScriptKind::Integer, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    auto &bank = computer(a[0]).records;
                    const auto id = std::get<std::int64_t>(a[1]);
                    require(id > 0 && bank.setField(static_cast<RecordId>(id), string(a[2]), string(a[3])), "Unknown new record");
                    return {};
                }});
            declarations.push_back({"legacy_convictions_known", {}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue>) -> ScriptValue { active(); return state.playerConvictions.has_value(); }});
            declarations.push_back({"legacy_convictions", {}, ScriptKind::String,
                [&](std::span<const ScriptValue>) -> ScriptValue {
                    active(); require(state.playerConvictions.has_value(), "Legacy convictions are unknown"); return *state.playerConvictions;
                }});
        }
    }
    std::set<PersonId> financialPeople;
    if (financial) {
        const auto person = [&](const ScriptValue &value) -> const SessionPerson & {
            writing();
            const auto id = std::get<std::int64_t>(value);
            require(id > 0 && std::uint64_t(id) <= UINT32_MAX, "Invalid financial person ID");
            const auto &people = state.population->people;
            const auto found = std::ranges::find(people, static_cast<PersonId>(id), &SessionPerson::id);
            require(found != people.end() && (!financialRecord || found->id == *inputs.financialPerson), "Unknown financial person");
            return *found;
        };
        const auto moneyBank = [&](const ScriptValue &address) -> FinancialBank & {
            writing();
            auto &banks = candidate.financial->banks;
            const auto found = std::ranges::find(banks, string(address), &SessionFinancialBank::host);
            require(found != banks.end(), "Unknown financial bank");
            return found->accounts;
        };
        const auto current = [&]() -> std::string {
            active();
            const auto found = state.initializedWorld->roles.find(InitializedComputerRole::PlayerBank);
            return found == state.initializedWorld->roles.end() ? std::string{} : found->second;
        };
        const auto serial = [&](const ScriptValue &value) {
            const auto result = std::get<std::int64_t>(value);
            require(result > 0 && std::uint64_t(result) <= UINT32_MAX, "Invalid financial date");
            return std::uint32_t(result);
        };
        declarations.push_back({"company_count", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(state.companyWorld->companies.size()); }});
        declarations.push_back({"company_name", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto index = integer(a[0], 0);
                require(std::size_t(index) < state.companyWorld->companies.size(), "Financial company index is out of range");
                return state.companyWorld->companies[index].name;
            }});
        declarations.push_back({"person_count", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(state.population->people.size()); }});
        declarations.push_back({"person_id", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto index = integer(a[0], 0);
                require(std::size_t(index) < state.population->people.size(), "Financial person index is out of range");
                return std::int64_t(state.population->people[index].id);
            }});
        declarations.push_back({"person_name", {ScriptKind::Integer}, ScriptKind::String,
            [person](std::span<const ScriptValue> a) -> ScriptValue { return person(a[0]).name; }});
        declarations.push_back({"current_bank", {}, ScriptKind::String,
            [current](std::span<const ScriptValue>) -> ScriptValue { return current(); }});
        declarations.push_back({"reference_current", {}, ScriptKind::Nil,
            [&, current](std::span<const ScriptValue>) -> ScriptValue {
                writing(); const auto address = current();
                require(!address.empty() && !candidate.findFinancialBank(address), "Current financial bank is unavailable or already declared");
                if (state.pendingPlayerBank) {
                    require(state.pendingPlayerBank->seed.has_value(), "Opening Player bank has no allocation seed");
                    candidate.financial->banks.push_back({address, FinancialBank(state.pendingPlayerBank->seed)});
                } else {
                    candidate.financial->banks.push_back({address, FinancialBank::restore({
                        {std::int32_t(state.account.number), CurrentFinancialAccount{}}}, {})});
                }
                return {};
            }});
        declarations.push_back({"financial_bank", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                require(computer(a[0]).security.type == 8 && !candidate.findFinancialBank(string(a[0])),
                        "Financial bank requires a new TYPE-8 computer");
                candidate.financial->banks.push_back({string(a[0]), FinancialBank(integer(a[1]))}); return {};
            }});
        declarations.push_back({"financial_count", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue { writing(); return std::int64_t(candidate.financial->banks.size()); }});
        declarations.push_back({"financial_host", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing(); const auto index = integer(a[0], 0);
                require(std::size_t(index) < candidate.financial->banks.size(), "Financial bank index is out of range");
                return candidate.financial->banks[index].host;
            }});
        declarations.push_back({"financial_text", {ScriptKind::String, ScriptKind::String}, ScriptKind::String,
            [&, moneyBank](std::span<const ScriptValue> a) -> ScriptValue {
                moneyBank(a[0]); const auto *value = candidate.findComputer(string(a[0]));
                require(value, "Financial computer is unavailable");
                if (string(a[1]) == "company") return value->company;
                require(string(a[1]) == "name", "Unknown financial text field"); return value->name;
            }});
        declarations.push_back({"financial_flag", {ScriptKind::String, ScriptKind::String}, ScriptKind::Boolean,
            [&, moneyBank](std::span<const ScriptValue> a) -> ScriptValue {
                moneyBank(a[0]); const auto *value = candidate.findComputer(string(a[0]));
                require(value, "Financial computer is unavailable");
                if (string(a[1]) == "running") return value->running;
                require(string(a[1]) == "targetable", "Unknown financial flag");
                return candidate.findHost(string(a[0]))->targetable.value();
            }});
        declarations.push_back({"financial_previous", {ScriptKind::String}, ScriptKind::Integer,
            [moneyBank](std::span<const ScriptValue> a) -> ScriptValue {
                const auto previous = moneyBank(a[0]).previousNumber();
                require(previous.has_value(), "Financial allocation cursor is unknown"); return std::int64_t(*previous);
            }});
        declarations.push_back({"financial_has", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Boolean,
            [moneyBank](std::span<const ScriptValue> a) -> ScriptValue { return moneyBank(a[0]).find(integer(a[1])) != nullptr; }});
        declarations.push_back({"financial_accounts", {ScriptKind::String}, ScriptKind::Integer,
            [moneyBank](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(moneyBank(a[0]).entries().size()); }});
        declarations.push_back({"financial_number", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Integer,
            [moneyBank](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &entries = moneyBank(a[0]).entries(); const auto index = integer(a[1], 0);
                require(std::size_t(index) < entries.size(), "Financial account index is out of range");
                return std::int64_t(entries[index].number);
            }});
        declarations.push_back({"financial_owner", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing(); const auto value = candidate.financialAccount({string(a[0]), integer(a[1])});
                require(value.has_value(), "Unknown financial account"); return std::string(value->owner);
            }});
        declarations.push_back({"financial_value", {ScriptKind::String, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing(); const auto value = candidate.financialAccount({string(a[0]), integer(a[1])});
                require(value.has_value(), "Unknown financial account");
                if (string(a[2]) == "balance") return std::int64_t(value->balance);
                require(string(a[2]) == "loan", "Unknown financial value"); return std::int64_t(value->loan);
            }});
        declarations.push_back({"financial_account", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&, person, moneyBank](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = computer(a[0]); auto &bank = moneyBank(a[0]); const auto id = person(a[1]).id;
                if (nativeFinancialIndex) {
                    // The account constructor resolves the location's computer name again.
                    const auto named = std::ranges::find(world.computers, value.name, &SessionComputer::name);
                    require(named->address == value.address, "Bank account target is shadowed by an earlier computer name");
                }
                const auto number = integer(a[2]), security = integer(a[4], 0);
                auto nextBank = bank; auto records = value.records;
                nextBank.insert({number, OwnedFinancialAccount{id, integer(a[5]), integer(a[6]), {}}});
                const auto key = std::to_string(number);
                records.insertSorted({{"Name", key}, {"Password", string(a[3])}, {"Security", std::to_string(security)},
                                      {"Account Number", key}}, "Name");
                auto &people = candidate.financial->people;
                const auto found = std::ranges::find(people, id, &SessionPersonFinancial::person);
                auto facts = found == people.end() ? SessionPersonFinancial{id, {}, {}} : *found;
                require(facts.accounts.size() < 256, "Financial person account limit exceeded");
                facts.accounts.push_back({string(a[0]), number});
                if (found == people.end()) people.push_back(std::move(facts)); else *found = std::move(facts);
                bank = std::move(nextBank); value.records = std::move(records); return {};
            }});
        declarations.push_back({"financial_person", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&, person](std::span<const ScriptValue> a) -> ScriptValue {
                const auto id = person(a[0]).id; const auto index = integer(a[2], -1), credit = integer(a[1]);
                require(financialPeople.emplace(id).second, "Financial person terms were already declared");
                auto &people = candidate.financial->people;
                auto found = std::ranges::find(people, id, &SessionPersonFinancial::person);
                if (found == people.end()) { people.push_back({id, {}, {}}); found = std::prev(people.end()); }
                candidate.findPerson(id)->ratings.credit = credit;
                found->currentAccount = index < 0 ? std::nullopt : std::optional(std::uint32_t(index)); return {};
            }});
        declarations.push_back({"financial_log", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&, moneyBank, serial](std::span<const ScriptValue> a) -> ScriptValue {
                computer(a[0]); moneyBank(a[0]).appendLog(integer(a[1]), AccessLog{serial(a[2]), string(a[3]), string(a[4]),
                    integer(a[5]), integer(a[6]), {string(a[7]), string(a[8]), string(a[9])}}); return {};
            }});
        declarations.push_back({"world_date", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(state.date); }});
        declarations.push_back({"date", std::vector(6, ScriptKind::Integer), ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto date = GameDate::fromFields({integer(a[0]), integer(a[1]), integer(a[2]), integer(a[3]), integer(a[4]), integer(a[5])});
                require(date && date->seconds(), "Invalid financial calendar fields"); return std::int64_t(date->seconds());
            }});
        declarations.push_back({"advance_date", std::vector(4, ScriptKind::Integer), ScriptKind::Integer,
            [&, serial](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto result = std::int64_t(serial(a[0])) + std::int64_t(integer(a[1])) * 86400 +
                    std::int64_t(integer(a[2])) * 3600 + std::int64_t(integer(a[3])) * 60;
                require(result > 0 && std::uint64_t(result) <= UINT32_MAX, "Financial date is out of range"); return result;
            }});
    }
    if (nativeFinancialIndex) {
        declarations.push_back({"financial_index_host", {ScriptKind::Integer}, ScriptKind::String,
            [&, banks = std::vector<std::string>{}](std::span<const ScriptValue> a) mutable -> ScriptValue {
                writing();
                if (banks.size() != candidate.financial->banks.size()) {
                    const auto &computers = world.computers;
                    const auto order = worldNameOrder(computers, &SessionComputer::name);
                    std::map<std::string_view, std::string_view> firstByName;
                    for (const auto &computer : computers) firstByName.try_emplace(computer.name, computer.address);
                    banks.clear();
                    for (const auto index : order) {
                        const auto address = firstByName.at(computers[index].name);
                        if (candidate.findFinancialBank(address)) banks.emplace_back(address);
                    }
                    require(banks.size() == candidate.financial->banks.size(), "Financial bank index is incomplete");
                }
                const auto index = integer(a[0], 0);
                require(std::size_t(index) < banks.size(), "Financial bank index is out of range");
                return banks[index];
            }});
    }
    if (indexedFinancialRecord && selected.requirements.contains("financial-record-bank-birth-v1")) {
        declarations.push_back({"company_index", {ScriptKind::Integer}, ScriptKind::Integer,
            [&, order = std::vector<std::size_t>{}](std::span<const ScriptValue> a) mutable -> ScriptValue {
                writing();
                if (order.empty()) order = worldNameOrder(world.companies, &SessionCompany::nativeName);
                const auto index = integer(a[0], 0);
                require(std::size_t(index) < order.size(), "Financial company index is out of range");
                return std::int64_t(order[index]);
            }});
        declarations.push_back({"company_type", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing(); const auto index = integer(a[0], 0);
                require(std::size_t(index) < world.companies.size(), "Financial company index is out of range");
                return std::int64_t(world.companies[index].type);
            }});
        declarations.push_back({"public_bank", {ScriptKind::String}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing();
                candidate.randomSeed = random.state();
                try {
                    auto result = preparePublicBank(content, candidate, string(a[0]), openingSource, cancellation);
                    candidate = std::move(result.state);
                    random = SessionRandom(candidate.randomSeed);
                    return std::move(result.address);
                } catch (const ScriptError &error) { childFailure = error.reason; throw; }
            }});
    }
    if (financialRecord) std::erase_if(declarations, [](const auto &host) {
        return host.name == "reference_current" || host.name == "financial_bank";
    });
    if (financial && financialV2 && !financialRecord) {
        declarations.push_back({"financial_record", {ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing();
                const auto id = std::get<std::int64_t>(a[0]);
                require(id > 0 && std::uint64_t(id) <= UINT32_MAX && !financialPeople.contains(PersonId(id)),
                        "Invalid or repeated financial person request");
                const CompanyWorldSource cachedSource{{}, [&](std::string_view key) {
                    active(); const auto &bytes = readResource(key);
                    return std::vector<std::uint8_t>(bytes.begin(), bytes.end());
                }};
                auto pending = candidate; pending.randomSeed = random.state();
                candidate = prepareFinancialRecord(content, pending, cachedSource, PersonId(id), std::get<bool>(a[1]), cancellation);
                random = SessionRandom(candidate.randomSeed); financialPeople.insert(PersonId(id)); return {};
            }});
    }
    if (!financialRecord && selected.requirements.contains("computer-revelation-v1")) {
        declarations.push_back({"revelation_version", {ScriptKind::String, ScriptKind::Number}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = computer(a[0]);
                const auto version = std::get<double>(a[1]);
                require(!value.revelationVersion && std::isfinite(version) && version >= 0 && version <= 1000 &&
                            static_cast<double>(static_cast<float>(version)) == version,
                        "Invalid or repeated Revelation version");
                value.revelationVersion = static_cast<float>(version); return {};
            }});
    }
    if (state.pendingPlayerBank && ((people && !factory) || social || criminal))
        declarations.push_back({"registration_pending", {}, ScriptKind::Boolean, [&](auto) -> ScriptValue {
            active();
            return true;
        }});
    hosts.insert(hosts.end(), std::make_move_iterator(declarations.begin()), std::make_move_iterator(declarations.end()));
    try {
        auto instance = content.activate(ruleTarget, std::move(hosts), cancellation);
        math.begin();
        invoking = true;
        const std::array<ScriptValue, 2> arguments{candidate.profile.registration.name, inputs.initial};
        if (companyBirth) {
            const auto &birth = *inputs.birth;
            const std::array<ScriptValue, 5> birthArguments{std::string(birth.name), std::int64_t(birth.type),
                std::int64_t(birth.size), std::int64_t(birth.growth), std::int64_t(birth.alignment)};
            instance->invoke("create", birthArguments, cancellation);
            require(world.companies.size() == previousCompanies + 1 && created.contains(world.companies.back().publicHost),
                    "Opening company factory omitted the company or its public service");
        } else if (authored) {
            const auto &definition = *inputs.definition;
            const std::array<ScriptValue, 5> authoredArguments{definition.company, definition.address, definition.name,
                std::int64_t(definition.x), std::int64_t(definition.y)};
            instance->invoke("create", authoredArguments, cancellation);
            const auto *server = candidate.findComputer(definition.address);
            require(authoredOfficials && server && server->lanTopology && server->logs && host(definition.address).files &&
                        server->lanTopology->nodes.size() == definition.nodes.size() &&
                        server->lanTopology->links.size() == definition.links.size(), "Incomplete authored LAN creation");
        } else if (computerFactory) {
            const std::array<ScriptValue, 1> serverArguments{std::string(serverName)};
            serverAddress = std::get<std::string>(instance->invoke("create", serverArguments, cancellation));
            const auto *server = candidate.findComputer(serverAddress);
            if (lan && serverAddress.empty()) {
                require(created.empty(), "Unsupported LAN layout emitted a computer");
            } else {
                const auto dialUps = lan ? std::ranges::count_if(candidate.hosts, [&](const auto &host) {
                    return host.lanDialUp && host.lanDialUp->computer == serverAddress;
                }) : 0;
                require(server && ((fileServer && created.empty()) ||
                    (created.size() == 1 && created.contains(serverAddress) &&
                    candidate.hosts.size() == state.hosts.size() + 1 + dialUps &&
                    world.computers.size() == state.companyWorld->computers.size() + 1 &&
                    (publicBank || candidate.findHost(serverAddress)->files.has_value()))),
                    "Computer factory returned an unavailable or different computer");
                if (mainframe) require(server->security.type == 4 && server->highSecurity.has_value(),
                    "Mainframe factory requires one new type-4 computer with captured requirements");
                if (internal) require(server->security.type == 2, "Internal factory requires one new type-2 computer");
                if (publicBank) require(server->security.type == 8 && server->highSecurity && server->passwordChallenge &&
                    candidate.findFinancialBank(serverAddress), "Public bank factory omitted its bank or administration facts");
                if (lan) {
                    require(server->security.type == 0x40 && server->layout == ComputerLayout::LanRouter &&
                            server->lanTopology && server->logs, "LAN factory omitted its topology or log bank");
                    require(std::ranges::none_of(server->lanTopology->nodes, [](const auto &node) {
                        return node.kind == LanNodeKind::RadioReceiver && !node.receiverFrequency;
                    }), "LAN factory omitted a receiver frequency");
                }
            }
        } else if (factory) {
            const std::array<ScriptValue, 1> factoryArguments{std::string(inputs.personKind == PersonKind::Agent ? "agent" : "person")};
            const auto result = std::get<std::int64_t>(instance->invoke("create", factoryArguments, cancellation));
            require(createdPerson && result > 0 && std::uint64_t(result) == *createdPerson &&
                        candidate.population->people.size() == state.population->people.size() + 1 &&
                        candidate.population->people.back().agent.has_value() == (inputs.personKind == PersonKind::Agent),
                    "Person factory returned a different person or kind");
        } else if (financialRecord) {
            const std::array<ScriptValue, 3> recordArguments{candidate.profile.registration.name, std::int64_t(*inputs.financialPerson), inputs.initial};
            instance->invoke("generate", recordArguments, cancellation);
        } else instance->invoke(social ? "social_security" : "initialize", companies ? std::span<const ScriptValue>{} :
            std::span<const ScriptValue>(arguments).first(financial ? 2 : 1), cancellation);
        invoking = false;
        math.end();
        stopped();
        require(declared, "Company-world initializer omitted world declaration");
        if (plot) for (const auto &company : std::span(world.companies).subspan(previousCompanies))
            require(company.administrator && company.managingDirector && !company.mailbox.empty() && !company.publicHost.empty(),
                    "Plot company is missing officers or its public service");
        require(!naming || namesCaptured, "Population initializer omitted naming pools");
        require(!openingPeople || companiesOpened, "Opening initializer omitted ordinary companies");
        require(openingRecordsComplete(), "Opening initializer omitted record databases or person records");
        require(!earlyFinancial || (openingFinancialDeclared && (candidate.financial->banks.empty() ||
                    candidate.financial->people.size() == candidate.population->people.size())),
                "Opening initializer omitted banks or a financial record");
        if (financialRecord) require(financialPeople.size() == 1 && financialPeople.contains(*inputs.financialPerson),
                                     "Financial record generator omitted person terms");
        else if (financial) for (const auto &person : candidate.financial->people)
            require(financialPeople.contains(person.person), "Financial initializer omitted person terms");
        if (people) {
            const auto first = factory ? state.population->people.size() : 0;
            for (auto index = first; index < candidate.population->people.size(); ++index) {
                auto &person = candidate.population->people[index];
                person.connection = createActorConnection(content,candidate,
                    person.agent ? ActorConnectionKind::Agent : ActorConnectionKind::Person,person.localHost,cancellation);
            }
        }
        if (factory && inputs.personKind == PersonKind::Agent &&
            content.behavior(financialRecordTarget).requirements.contains(financialRecordAgentCodeFeature))
            candidate.rememberBornAgentBankCodes(*createdPerson);
        candidate.randomSeed = random.state();
        candidate.validate(content);
        require(!criminal || !state.playerConvictions || !candidate.criminal->host ||
                    candidate.playerCriminalHistory() == state.playerConvictions,
                "Criminal preparation must preserve known player history");
        stopped();
        if (captureCompanyNames) {
            require(companyNames.has_value(), "Opening company initializer omitted naming pools");
            *inputs.openingNames = std::move(companyNames);
        }
        return {std::move(candidate), std::move(serverAddress)};
    } catch (const ScriptError &error) {
        throw ScriptError(childFailure.value_or(error.reason), std::string(provider.failureContext) + " failed: " + selected.provider);
    } catch (...) {
        if (!companies)
            throw std::runtime_error(std::string(provider.failureContext) + " failed: " + selected.provider);
        throw;
    }
}

bool playableLanDefinition(LanDefinition &definition, const SessionState &state, bool nodeSecurity) {
    if (definition.x < 0 || definition.x >= 594 || definition.y < 0 || definition.y >= 315 ||
        !validUtf8(definition.address) || definition.name.size() > 63 || definition.company.size() > 63 ||
        definition.nodes.size() > LanTopology::maxNodes || definition.links.size() > LanTopology::maxLinks ||
        state.findHost(definition.address) ||
        std::ranges::find(state.companyWorld->companies, definition.company, &SessionCompany::name) != state.companyWorld->companies.end())
        return false;
    const auto validSlot = [&](std::int32_t slot) {
        return slot >= 0 && std::size_t(slot) < definition.nodes.size();
    };
    if (std::ranges::find(definition.nodes, "ROUTER", &LanDefinitionNode::kind) == definition.nodes.end() ||
        (!nodeSecurity && std::ranges::count(definition.nodes, "MAINSERVER", &LanDefinitionNode::kind) > 1) ||
        std::ranges::any_of(definition.nodes, [&](const auto &node) {
            if (node.kind != "AUTHENTICATION" && node.kind != "ISOLATIONBRIDGE" && node.kind != "MAINSERVER") return false;
            const auto locks = std::span(node.assignments).first(node.kind == "ISOLATIONBRIDGE" ? 2 : 3);
            return std::ranges::any_of(locks, [&](auto slot) {
                return slot != -1 && (!validSlot(slot) || definition.nodes[slot].kind != "LOCK");
            });
        })) return false;
    if (std::ranges::any_of(definition.subnets, [&](const auto &subnet) {
            return validSlot(subnet.slot) && !validSlot(subnet.allowed);
        })) return false;
    const auto validEndpoint = [&](const LanDefinitionLink::Endpoint &point) {
        return validSlot(point.slot) && point.x >= 0 && point.x <= 1 && point.y >= 0 && point.y <= 1;
    };
    std::erase_if(definition.links, [&](const auto &link) {
        return !validEndpoint(link.from) || !validEndpoint(link.to) || link.security < 0;
    });
    return true;
}
} // namespace

SessionState prepareAuthoredLans(const ContentSet &content, const SessionState &state,
                                 const CompanyWorldSource &source, const Resources::Reader &resources,
                                 ScriptCancellation cancellation) {
    const auto keys = resources.list("data/lans/", ".txt");
    if (keys.empty()) return state;
    const bool nodeSecurity = content.behavior(authoredLanTarget).requirements.contains("authored-main-server-security-v1");
    auto candidate = state;
    for (const auto &key : keys) {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Authored LAN opening cancelled");
        std::optional<LanDefinition> definition;
        try {
            definition = decodeLanDefinition(resources.read(key), key);
        } catch (const std::runtime_error &error) {
            HE_DEBUG(1, Debug::Component::World, "Authored LAN decode failed key=%s reason=%s", key.c_str(), error.what());
            continue;
        }
        definition->name = legacyResourceText(definition->name);
        definition->company = legacyResourceText(definition->company);
        if (!playableLanDefinition(*definition, candidate, nodeSecurity)) {
            HE_DEBUG(1, Debug::Component::World, "Authored LAN skipped key=%s", key.c_str());
            continue;
        }
        candidate = prepareGeneratedWorld(PopulationDomain::AuthoredLan, content, candidate, source, cancellation,
                                           {.initial = true, .definition = &*definition}).state;
    }
    return candidate;
}
SessionState prepareCompanyWorld(const ContentSet &content, const SessionState &state,
                                const CompanyWorldSource &source, ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::Companies, content, state, source, std::move(cancellation)).state;
}
SessionState prepareCompanyBirth(const ContentSet &content, const SessionState &state, const CompanyBirth &birth,
                                 const CompanyWorldSource &source, ScriptCancellation cancellation) {
    std::array<std::string, 1> factories;
    const std::array<ScriptValue, 1> facts{std::string(birth.name)};
    selectPackPolicyTargets(content, "hacker-elite:world.site-company-selector",
                            "site-company-selection-v1", factories, cancellation, facts);
    return prepareGeneratedWorld(PopulationDomain::CompanyBirth, content, state, source, std::move(cancellation),
                                 {.birth = &birth, .factory = factories.front()}).state;
}
SessionState preparePlotCompanies(const ContentSet &content, const SessionState &state,
                                  const CompanyWorldSource &source, ScriptCancellation cancellation) {
    auto plot = prepareGeneratedWorld(PopulationDomain::PlotCompanies, content, state, source, cancellation);
    return prepareActorWorld(content, plot.state, std::move(cancellation));
}
SessionState preparePopulation(const ContentSet &content, const SessionState &state,
                               const CompanyWorldSource &source, ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::People, content, state, source, std::move(cancellation)).state;
}
bool supportsPhasedWorldOpening(const ContentSet &content) {
    const auto supports = [&](std::string_view target, std::string_view feature) {
        return content.behavior(target).requirements.contains(std::string(feature));
    };
    return supports(worldPopulationTarget, "fixed-world-opening-v1") &&
        supports(worldPopulationTarget, "record-opening-v1") && supports(criminalWorldTarget, "record-opening-v1") &&
        supports(initializedComputersTarget, "fixed-world-opening-v1") && supports(companyWorldTarget, "fixed-world-opening-v1");
}

PreparedOpeningWorld prepareOpeningWorld(const ContentSet &content, const SessionState &state,
                                         const CompanyWorldSource &source, WorldOpeningMode mode,
                                         ScriptCancellation cancellation) {
    const bool fresh = !state.companyWorld && !state.population && !state.socialSecurity && !state.criminal &&
                       !state.initializedWorld && !state.financial;
    if (fresh && supportsPhasedWorldOpening(content)) {
        OpeningWarmup warmup;
        auto opening = prepareGeneratedWorld(PopulationDomain::OpeningPeople, content, state, source, std::move(cancellation),
            {.initial = true, .warmup = mode == WorldOpeningMode::Warmup ? &warmup : nullptr});
        return {std::move(opening.state), warmup.publicRouteOpened};
    }

    auto companies = prepareCompanyWorld(content, state, source, cancellation);
    return {prepareGeneratedWorld(PopulationDomain::People, content, companies, source, std::move(cancellation),
                                  {.initial = true}).state};
}
SessionState prepareSocialSecurity(const ContentSet &content, const SessionState &state,
                                   const CompanyWorldSource &source, ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::SocialSecurity, content, state, source, std::move(cancellation)).state;
}
SessionState prepareCriminalWorld(const ContentSet &content, const SessionState &state,
                                  const CompanyWorldSource &source, ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::Criminal, content, state, source, std::move(cancellation)).state;
}
SessionState prepareFinancialWorld(const ContentSet &content, const SessionState &state,
                                   const CompanyWorldSource &source, bool initial, ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::Financial, content, state, source, std::move(cancellation),
                                 {.initial = initial}).state;
}
SessionState prepareFinancialRecord(const ContentSet &content, const SessionState &state,
                                    const CompanyWorldSource &source, PersonId person, bool initial,
                                    ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::FinancialRecord, content, state, source,
                                 std::move(cancellation), {.initial = initial, .financialPerson = person}).state;
}
PersonCreation preparePersonCreation(const ContentSet &content, const SessionState &state,
                                     const CompanyWorldSource &source, PersonKind kind,
                                     ScriptCancellation cancellation, std::string_view factory) {
    require(kind == PersonKind::Ordinary || kind == PersonKind::Agent, "Unknown person creation kind");
    auto candidate = prepareGeneratedWorld(PopulationDomain::PersonFactory, content, state, source,
                                           std::move(cancellation), {.personKind = kind, .factory = factory}).state;
    const auto person = candidate.population->people.back().id;
    return {std::move(candidate), person};
}
ComputerCreation prepareFileServer(const ContentSet &content, const SessionState &state,
                                    std::string_view company, const CompanyWorldSource &source,
                                    ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::FileServer, content, state, source,
        std::move(cancellation), {.serverCompany = company});
}
ComputerCreation prepareInternalServices(const ContentSet &content, const SessionState &state,
                                        std::string_view company, const CompanyWorldSource &source,
                                        ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::InternalServices, content, state, source,
        std::move(cancellation), {.serverCompany = company});
}
ComputerCreation prepareCentralMainframe(const ContentSet &content, const SessionState &state,
                                        std::string_view company, const CompanyWorldSource &source,
                                        ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::CentralMainframe, content, state, source,
        std::move(cancellation), {.serverCompany = company});
}
ComputerCreation prepareLanComputer(const ContentSet &content, const SessionState &state,
                                   std::string_view company, const CompanyWorldSource &source,
                                   ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::Lan, content, state, source,
        std::move(cancellation), {.serverCompany = company});
}
ComputerCreation preparePublicBank(const ContentSet &content, const SessionState &state,
                                   std::string_view company, const CompanyWorldSource &source,
                                   ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::PublicBank, content, state, source,
        std::move(cancellation), {.serverCompany = company});
}
} // namespace HackerElite
