// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/world_limits.h"
#include "game/session_state.h"
#include "engine/state_key.h"
#include "game/access_codes.h"
#include "game/company_stock.h"
#include "content/content_set.h"
#include "i18n/utf8.h"
#include <algorithm>
#include <bit>
#include <utility>
#include <charconv>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>

namespace HackerElite {
SessionProgress::SessionProgress(std::int32_t lives, std::int32_t systems, std::int32_t legacyMask)
    : livesRuined(lives), systemsDestroyed(systems) {
    const auto bits = std::bit_cast<std::uint32_t>(legacyMask);
    for (std::uint32_t objective = 0; objective < 32; ++objective)
        if (bits & (std::uint32_t{1} << objective)) completedObjectives.insert(objective);
}
std::int32_t SessionProgress::legacySpecialMask() const {
    std::uint32_t bits = 0;
    for (const auto objective : completedObjectives) {
        if (objective >= 32) break;
        bits |= std::uint32_t{1} << objective;
    }
    return std::bit_cast<std::int32_t>(bits);
}

bool SessionState::sameWorld(const SessionState &other) const {
    const auto facts = [](const SessionState &s) {
        return std::tie(s.randomSeed, s.date, s.winningCodeMask, s.speed, s.age, s.uplinkRating, s.neuromancerRating,
                        s.creditRating, s.bootComplete, s.connected, s.remoteFilesInitialized,
                        s.worldNextUpdate, s.loanInterestNext, s.profile, s.gateway, s.account, s.pendingPlayerBank,
                        s.hosts, s.links, s.route, s.savedRoute, s.codes, s.messages, s.missions,
                        s.draft, s.playerConvictions, s.mail, s.worldSchedule, s.missionBoard,
                        s.companyWorld, s.stockHoldings, s.population, s.socialSecurity, s.initializedWorld, s.criminal,
                        s.highSecurityHacks, s.financial, s.npcWorld, s.actorWorld, s.personNames, s.obituary, s.progress,
                        s.campaignPrograms, s.plotPhase, s.plotVictory, s.plotRecoveryGate,
                        s.campaignState, s.campaignVersionReport, s.additionalCampaignVersionReportEntries, s.plotAgents,
                        s.plotPersonNames,
                        s.plotInfections, s.plotInfectionAttempts,
                        s.plotTracerAddress, s.personalMail, s.news);
    };
    return facts(*this) == facts(other);
}
bool validPlotRole(std::string_view role) {
    return validStateKey(role);
}
const CampaignState::Value *CampaignState::find(std::string_view owner, std::string_view key) const {
    if (!validPlotRole(key)) throw std::invalid_argument("Invalid campaign state key");
    const auto found = _owners.find(owner);
    if (found == _owners.end()) return nullptr;
    const auto entry = found->second.find(key);
    return entry == found->second.end() ? nullptr : &entry->second;
}
std::optional<std::int64_t> CampaignState::get(std::string_view owner, std::string_view key) const {
    if (const auto *value = find(owner, key)) return std::get<std::int64_t>(*value);
    return {};
}
std::optional<std::string> CampaignState::getText(std::string_view owner, std::string_view key) const {
    if (const auto *value = find(owner, key)) return std::get<std::string>(*value);
    return {};
}
void CampaignState::set(std::string_view owner, std::string_view key, Value value) {
    if (!validContentPackId(owner) || !validPlotRole(key))
        throw std::invalid_argument("Invalid campaign state owner or key");
    if (const auto *text = std::get_if<std::string>(&value);
        text && (text->size() > maxTextBytes || text->find('\0') != text->npos || !validUtf8(*text)))
        throw std::invalid_argument("Invalid campaign state text");
    auto found = _owners.find(owner);
    if (found == _owners.end()) {
        if (_owners.size() == maxOwners) throw std::length_error("Too many campaign state owners");
        _owners.emplace(std::string(owner), Values{{std::string(key), std::move(value)}});
        return;
    }
    auto &values = found->second;
    const auto entry = values.find(key);
    if (entry != values.end() && entry->second.index() != value.index())
        throw std::invalid_argument("Campaign state key already has a different type");
    if (values.size() == maxValuesPerOwner && entry == values.end())
        throw std::length_error("Too many campaign state values");
    values.insert_or_assign(std::string(key), std::move(value));
}
bool CampaignState::hasText() const {
    return std::ranges::any_of(_owners, [](const auto &owner) {
        return std::ranges::any_of(owner.second, [](const auto &value) {
            return std::holds_alternative<std::string>(value.second);
        });
    });
}
std::string_view personalMailStatusName(SessionPersonalMail::Status status) {
    switch (status) {
    case SessionPersonalMail::Status::Pending: return "pending";
    case SessionPersonalMail::Status::Cancelled: return "cancelled";
    case SessionPersonalMail::Status::Sent: return "sent";
    }
    throw std::logic_error("Unknown personal mail status");
}
void SessionPersonalMail::retirePending(Status outcome) {
    if (!pending() || outcome == Status::Pending) throw std::logic_error("Cannot retire personal mail");
    if (status != Status::Pending) --additionalPending;
    if (status != Status::Cancelled) status = outcome;
}
namespace {
void require(bool value) { if (!value) throw std::runtime_error("Invalid session fields or references"); }
bool text(std::string_view value, std::size_t limit) {
    if (value.size() > limit || value.find('\0') != value.npos) return false;
    return validUtf8(value);
}
}
void SessionCampaignVictory::validate(const ContentSet &content) const {
    require(text(formatSessionText(content, "en", description), 16383));
    if (code) require(!code->empty() && text(*code, 127));
}
const LanNode *LanTopology::find(std::uint32_t id) const {
    const auto node = std::ranges::lower_bound(nodes, id, {}, &LanNode::id);
    return node != nodes.end() && node->id == id ? &*node : nullptr;
}
LanNode *LanTopology::find(std::uint32_t id) {
    return const_cast<LanNode *>(std::as_const(*this).find(id));
}
const LanNode &LanTopology::entry() const {
    const auto router = std::ranges::find(nodes, LanNodeKind::Router, &LanNode::kind);
    if (router == nodes.end()) throw std::logic_error("LAN topology requires a router");
    return *router;
}
bool LanNode::supportsAuthoredNote() const {
    return kind == LanNodeKind::Router || kind == LanNodeKind::Hub || kind == LanNodeKind::Lock ||
           kind == LanNodeKind::Modem || kind == LanNodeKind::RadioReceiver ||
           kind == LanNodeKind::Terminal || kind == LanNodeKind::FaxPrinter;
}
bool LanTopology::isLocked(const LanNode &node) const {
    return (node.lock && node.lock->enabled) || (node.mainServerGuards &&
        std::ranges::any_of(*node.mainServerGuards, [&](auto id) { return id && find(*id)->lock->enabled; }));
}
bool LanTopology::hasParallelOrLoopbackLinks() const {
    std::set<std::pair<std::uint32_t, std::uint32_t>> edges;
    return std::ranges::any_of(links, [&](const LanLink &link) {
        return link.from == link.to || !edges.emplace(std::minmax(link.from, link.to)).second;
    });
}
void LanTopology::validate() const {
    require(nodes.size() <= maxNodes && links.size() <= maxLinks &&
            std::ranges::is_sorted(nodes, {}, &LanNode::id) &&
            std::ranges::adjacent_find(nodes, {}, &LanNode::id) == nodes.end() &&
            std::ranges::any_of(nodes, [](const LanNode &node) { return node.kind == LanNodeKind::Router; }));
    const auto mainServers = std::ranges::count(nodes, LanNodeKind::MainServer, &LanNode::kind);
    for (const auto &node : nodes) {
        const bool modem = node.kind == LanNodeKind::Modem;
        const bool terminal = node.kind == LanNodeKind::Terminal;
        const bool logServer = node.kind == LanNodeKind::LogServer;
        const bool faxPrinter = node.kind == LanNodeKind::FaxPrinter;
        const bool bridge = node.kind == LanNodeKind::IsolationBridge;
        const bool receiver = node.kind == LanNodeKind::RadioReceiver;
        require(node.visibility <= 2 && (!node.scan || node.scan->threshold < 1024) &&
                (node.kind == LanNodeKind::Router || node.kind == LanNodeKind::Hub || node.kind == LanNodeKind::MainServer ||
                 modem || terminal || logServer || faxPrinter || node.kind == LanNodeKind::SessionKeyServer ||
                 node.kind == LanNodeKind::FileServer ||
                 bridge || receiver || node.kind == LanNodeKind::RadioTransmitter ||
                 node.kind == LanNodeKind::Authentication || node.kind == LanNodeKind::Lock) &&
                (modem || terminal || logServer) == node.passwordChallenge.has_value() &&
                (node.kind == LanNodeKind::Authentication) == node.authentication.has_value() &&
                (node.kind == LanNodeKind::Lock) == node.lock.has_value() && bridge == node.isolationBridge.has_value() &&
                (!node.faxNote || (faxPrinter && node.faxNote->behavior == "hacker-elite:world.lan" &&
                    node.faxNote->arguments.empty() && node.faxNote->references.empty())) &&
                (!node.authoredNote || (node.supportsAuthoredNote() && !node.authoredNote->empty() &&
                    text(*node.authoredNote, 4096))));
        if (node.passwordChallenge)
            require(text(node.passwordChallenge->password, 63) &&
                    node.passwordChallenge->difficulty == (logServer ? 300 : modem ? 200 : 75));
        const auto validateLocks = [&](std::span<const std::optional<std::uint32_t>> locks) {
            for (const auto id : locks) {
                if (!id) continue;
                const auto *target = find(*id);
                require(target && target->kind == LanNodeKind::Lock && target->lock);
            }
        };
        if (node.authentication) {
            const auto &auth = *node.authentication;
            require(text(auth.password.password, 63) && auth.password.difficulty == 150 &&
                    auth.cypherDifficulty == 180 && auth.requirements.size() == 2 &&
                    auth.requirements[0].kind == SecurityChallengeKind::Password &&
                    auth.requirements[1].kind == SecurityChallengeKind::Cypher &&
                    auth.requirements[0].security >= 0 && auth.requirements[1].security >= 0);
            validateLocks(auth.locks);
        }
        if (node.isolationBridge) validateLocks(node.isolationBridge->locks);
        const bool mainServer = node.kind == LanNodeKind::MainServer;
        require(!mainServer || mainServers == 1 || node.mainServerSecurity);
        if (node.mainServerSecurity) {
            const auto &security = *node.mainServerSecurity;
            require(mainServer && text(security.password.password, 63) &&
                    security.password.difficulty == LanMainServerSecurity::passwordDifficulty &&
                    security.requirements.size() == 2 &&
                    security.requirements[0].kind == SecurityChallengeKind::Password &&
                    security.requirements[1].kind == SecurityChallengeKind::Voice &&
                    security.requirements[0].security >= 0 && security.requirements[1].security >= 0);
        }
        if (node.mainServerGuards) {
            require(node.kind == LanNodeKind::MainServer);
            validateLocks(*node.mainServerGuards);
        }
        require(node.validSubnets.size() <= maxNodes &&
                std::ranges::all_of(node.validSubnets, [&](auto id) { return find(id) != nullptr; }));
        if (node.terminalDialUp) {
            const auto *target = find(*node.terminalDialUp);
            require(terminal && target && target->kind == LanNodeKind::Modem);
        }
        if (node.receiverFrequency) require(receiver && *node.receiverFrequency >= lanRadioMinFrequency &&
                                            *node.receiverFrequency <= lanRadioMaxFrequency);
        if (!node.terminalRadios.empty()) {
            require(terminal && node.terminalRadios.size() <= LanNode::maxTerminalReceivers);
            std::set<std::uint32_t> noted;
            for (const auto id : node.terminalRadios) {
                const auto *target = find(id);
                require(target && target->receiverFrequency && noted.insert(id).second);
            }
        }
    }
    const auto anchor = [](const LanLinkAnchors::Offset &offset) {
        return offset.x >= 0.0f && offset.x <= 1.0f && offset.y >= 0.0f && offset.y <= 1.0f;
    };
    for (const auto &link : links)
        require(link.visibility <= 3 && (!link.probe || link.probe->threshold < 1024) &&
                (!link.anchors || (anchor(link.anchors->from) && anchor(link.anchors->to))) &&
                find(link.from) && find(link.to));
}
std::string_view financialQueryModeName(FinancialQueryMode mode) {
    switch (mode) {
    case FinancialQueryMode::Balance: return "Balance";
    case FinancialQueryMode::Loan: return "Loan";
    case FinancialQueryMode::TraceTransfer: return "TraceTransfer";
    }
    return {};
}
std::string_view frameUserCrimeName(FrameUserCrime crime) {
    switch (crime) {
    case FrameUserCrime::Hacking: return "HACKING";
    case FrameUserCrime::Financial: return "FINANCIAL";
    case FrameUserCrime::Destruction: return "DESTROYALL";
    }
    return {};
}
std::optional<FrameUserCrime> parseFrameUserCrime(std::string_view name) {
    for (const auto crime : {FrameUserCrime::Hacking, FrameUserCrime::Financial, FrameUserCrime::Destruction})
        if (name == frameUserCrimeName(crime)) return crime;
    return {};
}
void SessionFinancialQuery::validate() const {
    require(!financialQueryModeName(mode).empty());
    if (mode == FinancialQueryMode::TraceTransfer)
        require(receiver && !receiver->empty() && text(*receiver, 63));
    else
        require(!receiver);
}
void AccountChangeObjective::validate() const {
    for (const auto *reference : {&source, &destination})
        require(!reference->bank.empty() && text(reference->bank, 23));
}
void AllFileTheftObjective::validate() const {
    require(!delivery.empty() && text(delivery, 63) && text(category, 63));
}
void FineObjective::validate() const {
    require(!destination.bank.empty() && text(destination.bank, 23) &&
            !payer.empty() && text(payer, 63) && dueDate != 0);
}
std::string_view initializedComputerRoleName(InitializedComputerRole role) {
    switch (role) {
    case InitializedComputerRole::Gateway: return "gateway";
    case InitializedComputerRole::InterNic: return "internic";
    case InitializedComputerRole::UplinkPublic: return "uplink-public";
    case InitializedComputerRole::UplinkInternal: return "uplink-internal";
    case InitializedComputerRole::UplinkTest: return "uplink-test";
    case InitializedComputerRole::PlayerBank: return "player-bank";
    case InitializedComputerRole::StockMarket: return "stock-market";
    case InitializedComputerRole::OcpNotice: return "ocp-notice";
    case InitializedComputerRole::SjGamesNotice: return "sjgames-notice";
    case InitializedComputerRole::UplinkCredits: return "uplink-credits";
    case InitializedComputerRole::Introversion: return "introversion";
    case InitializedComputerRole::Protovision: return "protovision";
    }
    return {};
}
std::optional<InitializedComputerRole> initializedComputerRole(std::string_view name) {
    for (auto role : {InitializedComputerRole::Gateway, InitializedComputerRole::InterNic,
                     InitializedComputerRole::UplinkPublic, InitializedComputerRole::UplinkInternal,
                     InitializedComputerRole::UplinkTest, InitializedComputerRole::PlayerBank,
                     InitializedComputerRole::StockMarket, InitializedComputerRole::OcpNotice,
                     InitializedComputerRole::SjGamesNotice, InitializedComputerRole::UplinkCredits,
                     InitializedComputerRole::Introversion, InitializedComputerRole::Protovision})
        if (initializedComputerRoleName(role) == name) return role;
    return {};
}
std::optional<InitializedComputerRole> SessionInitializedWorld::role(std::string_view address) const {
    for (const auto &[role, reference] : roles) if (reference == address) return role;
    return {};
}
std::vector<SessionComputerAccount> SessionComputer::accounts(std::optional<InitializedComputerRole> role) const {
    records.validate();
    std::vector<SessionComputerAccount> result;
    std::set<std::string_view> names;
    const bool market = role == InitializedComputerRole::StockMarket && security.type == 0;
    const bool allowDuplicateNames = market || security.type == 8 || layout == ComputerLayout::FileServer;
    for (const auto &record : records.entries()) {
        const auto *password = record.field("Password");
        if (!password) continue;
        const auto *name = record.field("Name"), *security = record.field("Security");
        require(name && (market || !name->empty()) && text(*name, 127) &&
                (allowDuplicateNames || names.emplace(*name).second) &&
                (market || !password->empty()) && text(*password, 63) && security && result.size() < 256);
        std::int32_t level = -1;
        const auto parsed = std::from_chars(security->data(), security->data() + security->size(), level);
        require(parsed.ec == std::errc{} && parsed.ptr == security->data() + security->size() && level >= 0 &&
                *security == std::to_string(level));
        result.push_back({*name, *password, level});
    }
    return result;
}
void SessionComputer::addAccount(SessionComputerAccount account, AccountAdmission admission) {
    const auto existing = accounts();
    const bool append = admission == AccountAdmission::AppendFileServer;
    require((!append || layout == ComputerLayout::FileServer) && existing.size() < 256 &&
            !account.name.empty() && text(account.name, 127) &&
            !account.password.empty() && text(account.password, 63) && account.security >= 0 &&
            (append || std::ranges::none_of(existing, [&](const auto &value) { return value.name == account.name; })));
    records.append({{"Name", std::move(account.name)}, {"Password", std::move(account.password)},
                    {"Security", std::to_string(account.security)}});
}
const GatewayDefinition *SessionGateway::resolveDefinition(const GatewayDefinitions &mounted) const {
    return snapshot ? &*snapshot : mounted.find(definition);
}

void SessionDraft::validate() const {
    require(text(to, 127) && text(subject, 127) && text(body, 32768) && claims.size() <= 256);
    if (attachment) attachment->validate();
    std::set<std::uint32_t> identities;
    for (const auto &claim : claims)
        require(claim.mission && identities.emplace(claim.mission).second && text(claim.description, 32768));
}
void SessionComputer::validateHighSecurity() const {
    require(!cypherDifficulty || *cypherDifficulty >= 0);
    if (!highSecurity) return;
    require(highSecurity->size() <= 3);
    std::set<SecurityChallengeKind> kinds;
    for (const auto &challenge : *highSecurity) {
        require(challenge.security >= 0 && kinds.emplace(challenge.kind).second);
        switch (challenge.kind) {
        case SecurityChallengeKind::Password: break;
        case SecurityChallengeKind::Voice: break;
        case SecurityChallengeKind::Cypher: require(cypherDifficulty.has_value()); break;
        default: require(false);
        }
    }
}
const SessionHost *SessionState::findHost(std::string_view address) const {
    const auto found = std::find_if(hosts.begin(), hosts.end(), [&](const auto &host) { return host.address == address; });
    return found == hosts.end() ? nullptr : &*found;
}
void SessionState::rememberLink(std::string_view address) {
    const auto host = std::ranges::find(hosts, address, &SessionHost::address);
    if (host == hosts.end()) throw std::runtime_error("Player link requires a known host");
    if (std::ranges::find(links, address) == links.end()) {
        if (links.size() >= 256) throw std::runtime_error("Player link bank is full");
        links.insert(links.begin(), std::string(address));
    }
    if (!host->display) host->display = 1;
}
std::string_view SessionState::nativeCompanyName(std::string_view company) const {
    if (companyWorld) {
        const auto &companies = companyWorld->companies;
        const auto match = std::ranges::find(companies, company, &SessionCompany::name);
        if (match != companies.end()) return match->nativeName();
    }
    return company;
}
const SessionComputer *SessionState::findComputer(std::string_view address) const {
    if (!companyWorld) return nullptr;
    const auto found = std::ranges::find(companyWorld->computers, address, &SessionComputer::address);
    return found == companyWorld->computers.end() ? nullptr : &*found;
}
std::string_view SessionState::computerAddressAt(std::string_view location) const {
    const auto *host = findHost(location);
    return host && host->lanDialUp ? std::string_view(host->lanDialUp->computer) : location;
}
const SessionComputer *SessionState::computerAt(std::string_view location) const {
    return findComputer(computerAddressAt(location));
}
std::optional<std::string> SessionState::playerCriminalHistory() const {
    if (!criminal || !criminal->host) return playerConvictions;
    const auto *computer = findComputer(*criminal->host);
    if (!computer) return std::nullopt;
    const auto *record = computer->records.first("Name", profile.registration.name);
    const auto *value = record ? record->field("Convictions") : nullptr;
    return value ? std::optional(*value) : std::nullopt;
}
bool SessionState::isInternalServices(std::string_view address) const {
    if (initializedWorld) return initializedWorld->role(address) == InitializedComputerRole::UplinkInternal;
    return address == "128.185.0.8";
}
CatalogSelection formatSessionTextSelection(const ContentSet &content, std::string_view locale, const SessionText &value) {
    require(!value.behavior.empty() && text(value.behavior, 255) && !value.key.empty() && text(value.key, 255));
    require(value.arguments.size() + value.references.size() <= 64);
    auto arguments = value.arguments;
    for (const auto &[name, leaf] : value.references) {
        require(!name.empty() && text(name, 64) && !arguments.contains(name) && leaf.references.empty());
        arguments.emplace(name, formatSessionText(content, locale, leaf));
    }
    return content.format(value.behavior, locale, value.key, arguments);
}
std::string formatSessionText(const ContentSet &content, std::string_view locale, const SessionText &value) {
    return formatSessionTextSelection(content, locale, value).message.text;
}
std::optional<float> SessionState::campaignProgramVersion(std::string_view name) const {
    if (!campaignPrograms) return {};
    const auto found = campaignPrograms->find(name);
    if (found == campaignPrograms->end()) return {};
    return found->second;
}
void SessionState::setCampaignProgramVersion(std::string_view name, float version) {
    require(validPlotRole(name) && std::isfinite(version) && version >= 0);
    if (!campaignPrograms) campaignPrograms.emplace();
    require(campaignPrograms->size() < maxCampaignPrograms || campaignPrograms->contains(name));
    campaignPrograms->insert_or_assign(std::string(name), version);
}
const std::vector<SessionState::CampaignVersionRow> &SessionState::legacyCampaignVersionReport() {
    static const std::vector<CampaignVersionRow> rows{{"faith", {"hacker-elite:world.plot-scene", "hacker-elite:remote.internal.versions.faith", {}}},
            {"revelation", {"hacker-elite:world.plot-scene", "hacker-elite:remote.internal.versions.revelation", {}}}};
    return rows;
}
void SessionState::validate(const ContentSet &content) const {
    require(profile.stage == OnboardingProfile::Stage::GatewayConnected);
    if (unregisteredOpening()) {
        require(profile.gateway.index == 0 && profile.identity && profile.identity->sha256 == content.sha256());
    } else {
        require(validStandaloneOnboarding(profile));
    }
    require(randomSeed.valid() && date && speed <= 4 && age <= 150 && uplinkRating <= 65535
        && neuromancerRating <= 65535 && creditRating <= 65535);
    if (winningCodeMask) {
        for (unsigned shift = 0; shift < 32; shift += 8) {
            const auto lane = static_cast<std::uint8_t>(*winningCodeMask >> shift);
            require(lane >= 1 && lane <= 254);
        }
    }
    require(!loanInterestNext || *loanInterestNext != 0);
    if (campaignPrograms) {
        require(campaignPrograms->size() <= maxCampaignPrograms);
        for (const auto &[name, version] : *campaignPrograms)
            require(validPlotRole(name) && std::isfinite(version) && version >= 0);
    }
    if (plotPhase)
        require(campaignPrograms && (plotPhase->act == 0) == (plotPhase->scene == 0));
    require(campaignVersionReport.size() <= maxCampaignVersionRows &&
            (campaignVersionReport.empty() || campaignPrograms.has_value()));
    require(additionalCampaignVersionReportEntries < std::numeric_limits<std::uint32_t>::max() &&
            (!additionalCampaignVersionReportEntries || hasCampaignVersionReport()));
    for (const auto &row : campaignVersionReport) {
        require(validPlotRole(row.program) &&
                !row.label.key.empty() && row.label.key.size() <= 255 && row.label.arguments.empty() &&
                row.label.references.empty());
        require(text(formatSessionText(content, "en", row.label), 127));
    }
    require(!plotRecoveryGate || campaignPrograms.has_value());
    if (plotVictory) {
        require(campaignPrograms.has_value());
        plotVictory->validate(content);
    }
    require(plotAgents.size() <= maxPlotRoles && (plotAgents.empty() || (campaignPrograms && actorWorld)));
    for (const auto &[role, id] : plotAgents) {
        const auto *person = findPerson(id);
        require(validPlotRole(role) && person && person->agent);
    }
    require(plotPersonNames.size() <= maxPlotRoles && (plotPersonNames.empty() || campaignPrograms));
    for (const auto &[role, name] : plotPersonNames)
        require(validPlotRole(role) && !name.empty() && text(name, 127));
    if (plotInfections) {
        require(campaignPrograms && plotInfections->size() <= maxWorldHosts);
        std::set<std::string_view> affected;
        for (const auto &address : *plotInfections) {
            const auto *computer = findComputer(address);
            require(computer && computer->revelationVersion &&
                    (computer->siteNotice ||
                     (computer->revelationVersion > 0.0f && affected.insert(address).second)));
        }
    }
    require(!plotInfectionAttempts || campaignPrograms);
    require(!plotTracerAddress || (plotTracerAddress->size() <= 23 && findComputer(*plotTracerAddress)));
    if (worldSchedule) {
        worldSchedule->validate();
        require(worldSchedule->pendingPlots.empty() || campaignPrograms.has_value());
        const auto interest = worldSchedule->firstDeadline(WorldEventKind::LoanInterest);
        require(interest && loanInterestNext == interest);
        bool hasMissionDueCheck = false;
        std::set<std::uint32_t> missionDeadlines;
        for (const auto &event : worldSchedule->events) {
            const auto kind = worldEventKind(event);
            if (kind == WorldEventKind::PlotScene) {
                require(campaignPrograms.has_value());
            } else if (event.kind == WorldEventKind::MissionGeneration ||
                       isStatelessPackEvent(event, "hacker-elite", "mission-generation")) {
                require(companyWorld.has_value() && missionBoard.has_value());
            } else if (event.kind == WorldEventKind::MissionDueCheck ||
                       isStatelessPackEvent(event, "hacker-elite", "mission-due-check")) {
                hasMissionDueCheck = true;
            } else if (event.kind == WorldEventKind::RecentHackCheck ||
                       isStatelessPackEvent(event, "hacker-elite", "recent-hack-check")) {
                require(companyWorld.has_value());
            } else if (event.kind == WorldEventKind::MembershipFee ||
                       isStatelessPackEvent(event, "hacker-elite", "membership-fee")) {
                require(actorWorld && financial && mail);
            } else if (event.kind == WorldEventKind::CompanyGrowth ||
                       isStatelessPackEvent(event, "hacker-elite", "company-growth")) {
                require(companyGrowthFactsKnown(*this));
            } else if (event.kind == WorldEventKind::OfferExpiry ||
                       isStatelessPackEvent(event, "hacker-elite", "offer-expiry")) {
                require(missionBoard.has_value());
            } else if (kind == WorldEventKind::MissionDeadline) {
                const auto id = missionDeadlineAssignment(event).value();
                const auto mission = std::ranges::find(missions, id, &SessionMission::id);
                require(mission != missions.end() && mission->definition && missionDeadlines.insert(id).second);
            } else if (event.kind == WorldEventKind::NpcMissionDispatch ||
                       isStatelessPackEvent(event, "hacker-elite", "npc-dispatch")) {
                require(npcWorld.has_value());
            } else if (kind == WorldEventKind::NpcMissionAttempt) {
                require(npcWorld.has_value() && population.has_value());
                const auto person = std::ranges::find(population->people, npcAttemptInvestigator(event), &SessionPerson::name);
                require(person != population->people.end() && std::ranges::any_of(npcWorld->people,
                        [&](const auto &entry) { return entry.person == person->id; }));
            }
        }
        require(hasMissionDueCheck == worldSchedule->missionDueEnabled.value_or(false));
    }
    const auto display = [&](const SessionText &value, std::optional<std::size_t> limit = {}) {
        require(!value.behavior.empty() && text(value.behavior, 255) && !value.key.empty() && text(value.key, 255));
        const auto rendered = formatSessionText(content, "en", value);
        if (limit) require(text(rendered, *limit));
    };
    require(personalMail.size() <= SessionPersonalMail::maxMessages);
    auto personalMailCount = personalMail.size();
    std::map<std::string_view, std::size_t> pendingPersonalMail;
    std::set<std::pair<std::string_view, std::uint32_t>> personalMailKeys;
    for (const auto &message : personalMail) {
        const auto *computer = findComputer(message.computer);
        require(computer && computer->layout == ComputerLayout::PlotPersonal && message.id &&
                personalMailKeys.emplace(message.computer, message.id).second &&
                !message.recipient.empty() && text(message.recipient, 127));
        (void)personalMailStatusName(message.status);
        require(message.additionalPending <= SessionPersonalMail::maxMessages - personalMailCount);
        personalMailCount += message.additionalPending;
        if (message.pending())
            require(++pendingPersonalMail[message.computer] <= SessionPersonalMail::maxPendingPerComputer);
        display(message.subject, 127);
        display(message.body, 4096);
    }
    if (worldSchedule) for (const auto &event : worldSchedule->events) {
        if (event.seizure) display(event.seizure->reason);
        if (event.legal) display(event.legal->reason);
    }
    if (news) {
        require(news->size() <= 4096);
        const auto newsText = [&](const SessionNewsText &value, std::size_t maximum) {
            if (const auto *literal = std::get_if<std::string>(&value)) require(text(*literal, maximum));
            else {
                const auto &recipe = std::get<SessionText>(value);
                require(text(formatSessionText(content, "en", recipe), maximum));
            }
        };
        for (const auto &item : *news) {
            require(item.date && text(item.data1, 127) && text(item.data2, 127));
            newsText(item.headline, 127);
            if (item.details) newsText(*item.details, 16383);
        }
    }
    if (obituary) {
        require(obituary->date && !obituary->handle.empty() && text(obituary->handle, 127));
        display(obituary->reason);
    }
    require(!playerConvictions || text(*playerConvictions, 32768));
    require(!personNames || (text(personNames->forenames, 65536) && text(personNames->surnames, 65536) &&
                             text(personNames->aliases, 65536)));
    const auto addresses = [&](const auto &values) {
        require(values.size() <= 256);
        std::set<std::string_view> seen;
        for (const auto &address : values) require(findHost(address) && seen.emplace(address).second);
    };
    const auto accessCodes = [&](const auto &values, bool accountKeys, bool player = false) {
        require(values.size() <= 256);
        using CodeKey = std::tuple<std::string_view, std::optional<std::uint32_t>, std::string_view>;
        std::set<CodeKey> seen, keys;
        for (const auto &code : values) {
            const auto parsed = parseAccessCode(code.value);
            if (code.lanNode) {
                const auto *computer = findComputer(code.address);
                const auto *node = computer && computer->lanTopology ? computer->lanTopology->find(*code.lanNode) : nullptr;
                require(player && node && node->mainServerSecurity && parsed && !parsed->hasName);
            }
            require(findHost(code.address) && text(code.value, 128) &&
                    seen.emplace(code.address, code.lanNode, code.value).second);
            if (accountKeys && parsed)
                require(keys.emplace(code.address, code.lanNode, parsed->key).second);
        }
    };
    require(!hosts.empty() && hosts.size() <= maxWorldHosts && findHost("127.0.0.1"));
    std::set<std::string_view> seen;
    std::set<std::pair<std::string_view, std::uint32_t>> modems;
    for (const auto &host : hosts) {
        require(!host.address.empty() && text(host.address, 23) && seen.emplace(host.address).second
            && host.location.x >= 0 && host.location.x < 594 && host.location.y >= 0 && host.location.y < 315
            && host.display <= 2);
        display(host.name); display(host.owner);
        if (host.lanDialUp) {
            const auto &endpoint = *host.lanDialUp;
            const auto *computer = findComputer(endpoint.computer);
            const auto *node = computer && computer->lanTopology ? computer->lanTopology->find(endpoint.node) : nullptr;
            require(host.address.starts_with("0") && !host.listed && !host.files && host.targetable == false &&
                    !findComputer(host.address) && node && node->kind == LanNodeKind::Modem &&
                    modems.emplace(endpoint.computer, endpoint.node).second);
        }
        if (host.files) {
            require(host.address != "127.0.0.1");
            host.files->validate();
        }
    }
    const auto hasRole = [&](InitializedComputerRole role, std::string_view address) {
        if (!initializedWorld) return false;
        const auto found = initializedWorld->roles.find(role);
        return found != initializedWorld->roles.end() && found->second == address;
    };
    if (initializedWorld) {
        std::set<std::string_view> roleAddresses;
        for (const auto &[role, address] : initializedWorld->roles) {
            require(!initializedComputerRoleName(role).empty() && findComputer(address) &&
                    roleAddresses.emplace(address).second &&
                    ((role == InitializedComputerRole::Gateway) == (address == "127.0.0.1")) &&
                    (role != InitializedComputerRole::PlayerBank || findComputer(address)->security.type == 8) &&
                    (role != InitializedComputerRole::StockMarket || findComputer(address)->security.type == 0) &&
                    (!isFixedNoticeRole(role) || (findComputer(address)->security.type == 0 && !findComputer(address)->layout)) &&
                    (!isScopedPasswordRole(role) || (findComputer(address)->security.type == 0 &&
                     !findComputer(address)->layout && !findComputer(address)->highSecurity &&
                     findComputer(address)->passwordChallenge)) &&
                    (!population || population->academicHost != address) &&
                    (!socialSecurity || socialSecurity->host != address) &&
                    (!criminal || criminal->host != address));
        }
    }
    if (companyWorld) {
        require(companyWorld->companies.size() <= 256 && companyWorld->computers.size() <= hosts.size());
        std::map<std::string_view, const SessionCompany *> companies;
        std::map<std::string_view, std::string_view> mailboxes;
        std::set<std::string_view> addresses;
        std::map<std::string_view, const SessionComputer *> names;
        for (const auto &company : companyWorld->companies) {
            const auto earlier = companies.find(company.nativeName());
            const bool repeated = company.repeatedName && earlier != companies.end() && !earlier->second->repeatedName &&
                company.type == 3 && !company.publicHost.empty() && company.name == "bank:" + company.publicHost;
            const auto validMailbox = [&] {
                if (company.mailbox.empty()) return !company.mailboxTargetable;
                const auto [first, inserted] = mailboxes.emplace(company.mailbox, company.nativeName());
                return inserted || (repeated && first->second == company.nativeName());
            };
            require((!company.repeatedName || repeated) &&
                    !company.name.empty() && text(company.name, 63) && companies.emplace(company.name, &company).second &&
                    text(company.mailbox, 127) &&
                    validMailbox() &&
                    company.mailbox != "PLAYER" && company.mailbox != profile.registration.name &&
                    company.type >= 0 && (company.size >= 0 || company.stock) && text(company.publicHost, 23) &&
                    (company.publicHost.empty() || findHost(company.publicHost)) &&
                    (!company.administrator || text(*company.administrator, 127)) &&
                    (!company.managingDirector || text(*company.managingDirector, 127)) &&
                    (!company.stock || company.stock->month < company.stock->prices.size()));
        }
        for (const auto &computer : companyWorld->computers) {
            const auto *host = findHost(computer.address);
            // Some untargetable fixed sites have a raw affiliation without a company object.
            const bool fixedAffiliation = host && host->targetable == false && computer.security.type == 0;
            require(host && host->targetable.has_value() &&
                    (computer.address != "127.0.0.1" || hasRole(InitializedComputerRole::Gateway, computer.address)) &&
                    addresses.emplace(computer.address).second && !computer.name.empty() && text(computer.name, 63) &&
                    !computer.company.empty() && text(computer.company, 63) &&
                    (companies.contains(computer.company) || fixedAffiliation) &&
                    computer.security.type >= 0 && computer.security.action >= 0 && computer.security.action <= 31 &&
                    computer.security.systems.size() <= WorldSecurity::maxSystems && computer.loginDifficulty >= 0);
            // LAN definitions may reuse the name of any computer at a new address.
            if (computer.layout != ComputerLayout::LanRouter) {
                const auto [first, inserted] = names.emplace(computer.name, &computer);
                if (!inserted) {
                    const auto &original = *first->second;
                    const auto company = companies.find(computer.company), earlier = companies.find(original.company);
                    const bool repeated = computer.company != original.company && company != companies.end() &&
                        earlier != companies.end() && company->second->nativeName() == earlier->second->nativeName();
                    const auto kind = computer.security.type;
                    require((computer.company == original.company || repeated) &&
                        (((kind == 2 || kind == 4 || (repeated && kind == 1)) && original.security.type == kind) ||
                         (kind == 8 && original.security.type == 8 &&
                          findFinancialBank(computer.address) && findFinancialBank(original.address)) ||
                         (computer.layout == ComputerLayout::AccessTerminal && original.layout == computer.layout) ||
                         (kind == 0 && original.security.type == 0 && computer.layout == ComputerLayout::FileServer &&
                          original.layout == computer.layout)));
                }
            }
            require(!computer.passwordChallenge || text(computer.passwordChallenge->password, 63));
            require(!computer.layout || *computer.layout == ComputerLayout::FileServer ||
                    (*computer.layout == ComputerLayout::LanRouter && computer.security.type == 0x40) ||
                    (*computer.layout == ComputerLayout::AccessTerminal && computer.security.type == 0 && !*host->targetable) ||
                    (*computer.layout == ComputerLayout::PlotPersonal && computer.security.type == 16 &&
                     computer.passwordChallenge && !computer.highSecurity && host->files));
            if (computer.siteNotice) {
                require(computer.security == SecurityComputer{16, 0, 1, {}} && !computer.layout &&
                        !computer.passwordChallenge && !computer.highSecurity && !*host->targetable);
                display(computer.siteNotice->title, 127);
                display(computer.siteNotice->subtitle, 127);
                display(computer.siteNotice->body, 4096);
            }
            if (computer.lanTopology) {
                require(computer.layout == ComputerLayout::LanRouter);
                computer.lanTopology->validate();
                for (const auto &node : computer.lanTopology->nodes) {
                    require(node.kind != LanNodeKind::Modem || modems.contains({computer.address, node.id}));
                    if (node.faxNote) display(*node.faxNote);
                }
                const auto server = std::ranges::find(computer.lanTopology->nodes, LanNodeKind::MainServer, &LanNode::kind);
                if (server != computer.lanTopology->nodes.end()) {
                    if (server->mainServerSecurity) require(!computer.passwordChallenge && !computer.highSecurity);
                    else require(computer.passwordChallenge &&
                                 computer.passwordChallenge->difficulty == LanMainServerSecurity::passwordDifficulty &&
                                 computer.highSecurity && computer.highSecurity->size() == 2 &&
                                 (*computer.highSecurity)[0].kind == SecurityChallengeKind::Password &&
                                 (*computer.highSecurity)[1].kind == SecurityChallengeKind::Voice);
                }
            }
            require(!computer.revelationVersion || (std::isfinite(*computer.revelationVersion) &&
                    *computer.revelationVersion >= 0 && *computer.revelationVersion <= 1000));
            require(!computer.revelationDate || (*computer.revelationDate > 0 && *computer.revelationDate <= date &&
                    computer.revelationVersion.has_value()));
            computer.validateHighSecurity();
            if (computer.logs) computer.logs->validate();
            for (const auto &system : computer.security.systems)
                require(system.type >= 0 && system.level >= 0 && !system.bypassed);
            (void)computer.accounts(initializedWorld ? initializedWorld->role(computer.address) : std::nullopt);
        }
        for (const auto &company : companyWorld->companies) {
            if (company.publicHost.empty()) continue;
            const auto publicHost = std::ranges::find(companyWorld->computers, company.publicHost, &SessionComputer::address);
            require(publicHost != companyWorld->computers.end() && publicHost->company == company.name &&
                    (publicHost->security.type == 1 || hasRole(InitializedComputerRole::UplinkPublic, publicHost->address) ||
                     (publicHost->security.type == 8 && findFinancialBank(publicHost->address))));
        }
    }
    require(stockHoldings.empty() || (companyWorld && stockHoldings.size() <= companyWorld->companies.size()));
    for (const auto &[name, holding] : stockHoldings)
        require(std::ranges::find(companyWorld->companies, name, &SessionCompany::name) != companyWorld->companies.end());
    const auto connection = [&](const std::optional<SessionActorConnection> &value) {
        if (!value) return;
        require(value->route.size() <= 256);
        for (const auto &address : value->route) require(findHost(address));
    };
    if (population) {
        require(population->nextPersonId != 0 && population->people.size() <= 256);
        if (population->academicHost) require(findComputer(*population->academicHost));
        std::set<PersonId> ids;
        std::set<std::string_view> names;
        for (const auto &person : population->people) {
            require(person.id != 0 && person.id < population->nextPersonId && ids.emplace(person.id).second &&
                    !person.name.empty() && person.name != "PLAYER" && text(person.name, 127) &&
                    names.emplace(person.name).second && findHost(person.localHost) && findHost(person.remoteHost) &&
                    findHost(person.phone) && person.age >= 0 && person.age <= 150 && person.photo >= 0 && person.voice >= 0);
            connection(person.connection);
            if (person.agent)
                require(!person.agent->handle.empty() && text(person.agent->handle, 63) && person.ratings.uplink && *person.ratings.uplink >= 0);
        }
    }
    if (actorWorld) {
        actorWorld->validate(*this);
        for (const auto &mailbox : actorWorld->mailboxes) connection(mailbox.connection);
    }
    if (socialSecurity && socialSecurity->host) {
        require(findComputer(*socialSecurity->host));
        require(!population || population->academicHost != socialSecurity->host);
    }
    if (criminal && criminal->host) {
        require(findComputer(*criminal->host));
        require(!population || population->academicHost != criminal->host);
        require(!socialSecurity || socialSecurity->host != criminal->host);
    }
    if (gateway.snapshot)
        require(gateway.snapshot->validSnapshot() && gateway.snapshot->name == gateway.definition &&
                gateway.cpus.size() <= gateway.snapshot->cpus.size() &&
                gateway.memory <= gateway.snapshot->memory.size() * 8 &&
                gateway.security.size() <= gateway.snapshot->security.size());
    require(!gateway.definition.empty() && gateway.definition.size() <= 127 && gateway.definition.find('\0') == std::string::npos && !gateway.cpus.empty() && gateway.cpus.size() <= 32
        && gateway.memory && gateway.memory <= 65536 && gateway.modem && gateway.modem <= 100000
        && gateway.security.size() <= 256 && gateway.upgrades.size() <= 256 && gateway.files.memory().size() == gateway.memory);
    for (auto cpu : gateway.cpus) require(cpu && cpu <= 100000);
    if (gateway.readyExchange) gateway.readyExchange->validate();
    for (const auto *values : {&gateway.security, &gateway.upgrades})
        for (const auto &value : *values) require(text(value, 127));
    gateway.files.validate();
    if (financial) financial->validate(*this);
    if (pendingPlayerBank) {
        require(!generation && !bootComplete && !connected && account.number == 0 &&
                account.balance == 0 && account.loan == 0 && account.logs.entries().empty() &&
                std::ranges::none_of(codes, [&](const auto &code) { return code.address == account.bank; }));
    }
    if (account.bank.empty()) {
        require(pendingPlayerBank && !pendingPlayerBank->seed && !financial &&
                (!initializedWorld || !initializedWorld->roles.contains(InitializedComputerRole::PlayerBank)));
    } else {
        require(findHost(account.bank));
    }
    account.logs.validate();
    const auto accountText = [&](const SessionAccountLogBank &logs) {
        for (const auto &pair : logs.entries())
            for (const auto *value : {&pair.visible, &pair.original})
                if (*value)
                    if (const auto *catalog = std::get_if<SessionAccountLog>(&**value)) display(catalog->description);
    };
    accountText(account.logs);
    if (financial) for (const auto &bank : financial->banks)
        for (const auto &entry : bank.accounts.entries())
            if (const auto *player = std::get_if<PlayerFinancialAccount>(&entry.value))
                accountText(player->logs);
    require(links.size() <= 256);
    std::set<std::string_view> savedLinks;
    for (const auto &address : links)
        require(!address.empty() && text(address, 23) && address.find_first_of("\r\n\v\f") == address.npos &&
                savedLinks.emplace(address).second);
    addresses(route); addresses(savedRoute); accessCodes(codes, true, true);
    require(!route.empty() && route.front() == "127.0.0.1" && (!connected || route.size() >= 2)
        && (savedRoute.empty() || savedRoute.front() == "127.0.0.1"));
    require(messages.size() <= 256 && missions.size() <= 256);
    const auto messageFields = [&](const SessionMessage &message) {
        require(message.id && message.date && text(message.to, 127) && text(message.sender, 127));
        display(message.from); display(message.subject); display(message.body);
        addresses(message.links); accessCodes(message.codes, false);
    };
    std::set<std::uint32_t> ids;
    for (const auto &message : messages) {
        require(ids.emplace(message.id).second);
        messageFields(message);
        if (message.attachment) {
            require(message.to == "PLAYER");
            message.attachment->validate();
        }
    }
    const auto incoming = [&](const std::optional<SessionIncomingMail> &inbox, std::string_view owner) {
        if (!inbox) return;
        require(inbox->nextMessageId && inbox->messages.size() <= 256);
        std::set<std::uint32_t> localIds;
        for (const auto &message : inbox->messages) {
            messageFields(message);
            require(message.id < inbox->nextMessageId && localIds.emplace(message.id).second &&
                    message.to == owner && !message.sender.empty() && !message.attachment);
        }
    };
    if (population) for (const auto &person : population->people) incoming(person.incomingMail, person.name);
    if (actorWorld) for (const auto &mailbox : actorWorld->mailboxes)
        incoming(mailbox.incomingMail, actorFacts(MailboxActor{mailbox.company})->name);
    ids.clear();
    const auto missionFields = [&](const SessionMission &mission, bool playerMission = false) {
        require(mission.id &&
                (mission.type == 0 || mission.type == 1 || mission.type == 2 || mission.type == 3 || mission.type == 4 || mission.type == 5 || mission.type == 6 || mission.type == 7 || mission.type == 8 || mission.type == 10 || mission.type == 20) &&
                mission.difficulty <= 65535 && ids.emplace(mission.id).second &&
                (mission.type == 0 || mission.type == 5 ||
                 (mission.type == 10 ? mission.target.empty() : findHost(mission.target) != nullptr)) &&
                text(mission.data, 63) && text(mission.displayFile, 127) && text(mission.contact, 127));
        const auto argumentMatches = [&](std::string_view key, std::string_view expected) {
            const auto found = mission.details.arguments.find(key);
            const auto value = found == mission.details.arguments.end() ? nullptr : std::get_if<std::string>(&found->second);
            return value && *value == expected;
        };
        if (!mission.allFileTheft && !mission.allDeletionCategory) require(argumentMatches("contact", mission.contact));
        require(mission.type == 4 || !mission.recordChange);
        require(mission.type == 3 || !mission.financialQuery);
        require(mission.type == 6 || !mission.traceHacker);
        require(mission.type == 6 || !mission.traceReceiver);
        require(mission.type == 7 || !mission.accountChange);
        require(mission.type == 20 || !mission.fine);
        require(mission.type == 5 || !mission.frameUserCrime);
        require(mission.type == 0 || !mission.specialMission);
        require(!mission.ruleState || mission.definition.has_value());
        if (mission.definition)
            require(playerMission && !mission.specialMission && !mission.npcPriority &&
                    validMissionDefinitionId(*mission.definition));
        if (mission.allFileTheft) {
            require(mission.type == 1 && mission.data == "ALL");
            mission.allFileTheft->validate();
            require(findHost(mission.allFileTheft->delivery));
        }
        if (mission.allDeletionCategory)
            require(mission.type == 2 && mission.data == "ALL" && text(*mission.allDeletionCategory, 63));
        if (mission.type == 0) {
            require(playerMission && missionBoard && mission.specialMission && !mission.contact.empty() &&
                    mission.data.empty() && mission.displayFile.empty());
            if (!mission.target.empty()) {
                const auto *server = findComputer(mission.target);
                require(server && server->layout == ComputerLayout::FileServer);
            }
        } else if (mission.type == 4) {
            require(mission.recordChange && mission.data.empty() && mission.displayFile.empty() && text(mission.target, 63));
            const auto &change = *mission.recordChange;
            require(!change.record.empty() && text(change.record, 63) && !change.field.empty() && text(change.field, 63)
                && text(change.firstFragment, 63) && text(change.secondFragment, 63));
        } else if (mission.type == 3) {
            require(mission.financialQuery && mission.data.empty() && mission.displayFile.empty() &&
                    text(mission.target, 23));
            mission.financialQuery->validate();
        } else if (mission.type == 5) {
            require(mission.frameUserCrime && !frameUserCrimeName(*mission.frameUserCrime).empty() &&
                    !mission.data.empty() && mission.data != "PLAYER" && mission.displayFile.empty() && mission.codes.empty());
            require(*mission.frameUserCrime == FrameUserCrime::Hacking ? mission.target.empty() :
                    findComputer(mission.target) && std::ranges::find(mission.links, mission.target) != mission.links.end());
        } else if (mission.type == 6) {
            require(!mission.traceReceiver || text(*mission.traceReceiver, 63));
            require(mission.traceHacker && !mission.traceHacker->empty() && text(*mission.traceHacker, 63) &&
                    (*mission.traceHacker == "PLAYER" || (population && std::ranges::any_of(population->people,
                        [&](const auto &person) { return person.name == *mission.traceHacker; })) ||
                        (actorWorld && std::ranges::any_of(companyWorld->companies,
                            [&](const auto &company) { return company.mailbox == *mission.traceHacker; }))) &&
                    computerAt(mission.target) && mission.data.empty() && mission.displayFile.empty() &&
                    !mission.links.empty() && mission.links.front() == mission.target);
        } else if (mission.type == 7) {
            require(mission.accountChange && mission.data.empty() && mission.displayFile.empty());
            mission.accountChange->validate();
            require(mission.target == mission.accountChange->source.bank &&
                    findHost(mission.accountChange->destination.bank));
        } else if (mission.type == 8) {
            require(text(mission.data, 23) && computerAt(mission.data));
        } else if (mission.type == 10) {
            require(!mission.data.empty() && mission.data != "PLAYER" && mission.displayFile.empty() &&
                    mission.links.empty() && mission.codes.empty());
        } else if (mission.type == 20) {
            require(mission.fine && mission.data.empty() && mission.displayFile.empty());
            mission.fine->validate();
            require(mission.target == mission.fine->destination.bank);
            display(mission.fine->offence);
        } else {
            require(!mission.recordChange && (mission.allFileTheft || mission.allDeletionCategory || argumentMatches("target_file", mission.displayFile)));
        }
        display(mission.employer);
        display(mission.description);
        display(mission.details);
        // A framing site can also be the person's home. Native offers grant
        // both entries, and admission reveals the shared address only once.
        const bool sharedFramingSite = mission.type == 5 && mission.links.size() == 2 &&
            mission.links.front() == mission.target && mission.links.back() == mission.target;
        addresses(std::span(mission.links).first(sharedFramingSite ? 1 : mission.links.size()));
        accessCodes(mission.codes, false);
        if (mission.contactTerms)
            for (const auto *answer : {&mission.contactTerms->moneyReason, &mission.contactTerms->targetInformation,
                                       &mission.contactTerms->securityInformation})
                if (*answer)
                    display(**answer);
    };
    for (const auto &mission : missions) missionFields(mission, true);
    std::set<std::uint32_t> npcMissionIds;
    if (npcWorld) {
        require(population && npcWorld->people.size() == population->people.size());
        std::set<PersonId> people;
        for (const auto &person : npcWorld->people) {
            require(people.emplace(person.person).second && std::ranges::any_of(population->people,
                    [&](const auto &entry) { return entry.id == person.person; }) && person.missions.size() <= 256 &&
                    (person.missions.empty() || missionBoard));
            addresses(person.links);
            accessCodes(person.codes, true);
            for (const auto &code : person.codes)
                require(code.value.size() <= 127 && parseAccessCode(code.value).has_value() &&
                        std::ranges::all_of(code.value, [](unsigned char c) { return c >= 32; }));
            for (const auto &mission : person.missions) {
                missionFields(mission);
                npcMissionIds.emplace(mission.id);
            }
        }
    }
    draft.validate();
    if (mail) {
        require(mail->nextQueueId && mail->nextMessageId && mail->pending.size() <= 256);
        for (const auto &message : messages) require(message.id < mail->nextMessageId);
        std::uint32_t previous = 0;
        for (const auto &queued : mail->pending) {
            require(queued.id > previous && queued.id < mail->nextQueueId && queued.date &&
                !queued.sender.empty() && text(queued.sender, 127) && !queued.mailbox.empty() &&
                queued.mailbox != "PLAYER" && text(queued.mailbox, 127));
            queued.draft.validate();
            if (queued.afterIncoming) {
                const auto actor = findActor(queued.mailbox);
                const auto *inbox = actor ? findIncomingMail(*actor) : nullptr;
                require(inbox && *inbox && *queued.afterIncoming < (*inbox)->nextMessageId);
            }
            previous = queued.id;
        }
    }
    if (missionBoard) {
        require(missionBoard->nextMissionId && missionBoard->nextMissionId <= std::uint64_t(UINT32_MAX) + 1 &&
                missionBoard->offers.size() <= 256);
        std::set<std::uint32_t> claims;
        const auto reserveClaims = [&](const SessionDraft &value) {
            for (const auto &claim : value.claims) {
                require(claim.mission < missionBoard->nextMissionId && !npcMissionIds.contains(claim.mission));
                claims.insert(claim.mission);
            }
        };
        reserveClaims(draft);
        if (mail) for (const auto &message : mail->pending) reserveClaims(message.draft);
        for (const auto &offer : missionBoard->offers) {
            require(offer.date && offer.minimumRating >= 0 && offer.minimumRating <= 65535 &&
                    offer.acceptRating >= -1 && offer.acceptRating <= 65535 && !claims.contains(offer.mission.id));
            require(!offer.mission.ruleState);
            missionFields(offer.mission, true);
            display(offer.publicDetails);
        }
        for (const auto id : ids) require(id < missionBoard->nextMissionId);
    }
}
}
