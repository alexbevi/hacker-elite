// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "fixtures/opening_financial_index.h"
#include "game/world_limits.h"
#include "debug/log.h"
#include "game/game_date.h"
#include "game/game_date_text.h"
#include "game/game_session.h"
#include "scripts/program.h"
#include "game/initialized_computers.h"
#include "game/mission_board.h"
#include "game/mission_generation.h"
#include "game/session_creation.h"
#include "game/world_population.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <fstream>
#include <iomanip>
#include <initializer_list>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
std::string stage = "load";
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
Image mask() { return {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; }
SessionComputer &computer(SessionState &state, const std::string &address) {
    auto &computers = state.companyWorld->computers;
    return *std::ranges::find(computers, address, &SessionComputer::address);
}
bool hasRecord(const SessionState &state, const std::string &address, std::string_view name) {
    return std::ranges::any_of(state.findComputer(address)->records.entries(), [&](const auto &row) {
        const auto *field = row.field("Name");
        return field && *field == name;
    });
}
void verifyOrderedLocations(const ContentSet &base, const ContentSet &replacement,
                            const OnboardingProfile &profile, const fs::path &fixture) {
    std::ifstream expected(fixture);
    std::uint32_t seed = 0, fixedSeed = 0, finalSeed = 0;
    std::size_t waterX = 0, waterY = 0;
    std::int32_t cursor = 0;
    std::string internicPassword, internalPassword, bankPassword;
    require(bool(expected >> seed >> fixedSeed >> waterX >> waterY >> internicPassword >> internalPassword >> bankPassword >> cursor >> finalSeed),
            "Missing ordered fixed-location fixture");
    auto sample = mask();
    sample.rgba.at((waterY * sample.width + waterX) * 4) = 0;
    const CompanyWorldSource source{[&] { return sample; }, [](std::string_view key) {
        require(key == "data/wordlist.txt", "Unexpected fixed-service resource");
        constexpr std::string_view words = "alpha beta gamma delta\n";
        return std::vector<std::uint8_t>(words.begin(), words.end());
    }};
    auto opening = createOpeningSession(base, profile, sample, SessionRandom(seed), {});
    auto &initial = opening.state;
    require(initial.hosts.size() == 1 && initial.links.empty() && initial.account.bank.empty() &&
                !initial.remoteFilesInitialized && initial.randomSeed == fixedSeed,
            "Bootstrap changed the fixed-service inputs after the native RNG prefix");
    initial.companyWorld.emplace();
    const auto gateway = prepareFixedComputerOpening(base, initial, source, FixedComputerOpeningPhase::Gateway);
    const auto world = prepareFixedComputerOpening(base, gateway, source, FixedComputerOpeningPhase::Services);
    for (const auto &host : std::span(world.hosts).subspan(1)) {
        std::string address;
        WorldPoint position{};
        require(bool(expected >> address >> position.x >> position.y) && host.address == address && host.location == position,
                "Fixed location differed from the native-order draw vector");
    }
    require(bool(expected >> std::ws) && expected.eof(), "Ordered opening omitted a fixed location");
    const auto &roles = world.initializedWorld->roles;
    const auto &internic = roles.at(InitializedComputerRole::InterNic);
    const auto &internal = roles.at(InitializedComputerRole::UplinkInternal);
    const auto &test = roles.at(InitializedComputerRole::UplinkTest);
    const auto &bank = world.account.bank;
    const auto admins = world.findComputer(internal)->accounts();
    require(world.findComputer(internic)->passwordChallenge->password == internicPassword &&
                admins.size() == 1 && admins.front().password == internalPassword &&
                world.findComputer(bank)->passwordChallenge->password == bankPassword &&
                world.pendingPlayerBank->seed == cursor && world.randomSeed == finalSeed,
            "Fixed location draws did not interleave with credential and bank draws");
    require(world.links == std::vector<std::string>{internic, roles.at(InitializedComputerRole::UplinkPublic)},
            "Warm-up exposed links reserved for registration delivery");
    require(world.remoteFilesInitialized && world.findHost(test)->files &&
                world.findHost(test)->files->entries().size() == 3,
            "Ordered service births omitted test-machine files");
    const auto custom = prepareFixedComputerOpening(replacement, gateway, source, FixedComputerOpeningPhase::Services);
    require(custom.account.bank == bank && custom.findHost(bank)->location == WorldPoint{7, 19} &&
                custom.randomSeed == world.randomSeed && gateway.account.bank.empty() && gateway.hosts.size() == 1,
            "Selected service placement or private candidate ownership differs");
}
void verifyRegistration(const ContentSet &base, const ContentSet &openingContent, const ContentSet &custom,
                        const ContentSet &failing, const ContentSet &recordBudget,
                        const OnboardingProfile &profile, const CompanyWorldSource &source, const fs::path &root) {
    auto seed = createOpeningSession(base, profile, mask(), SessionRandom(12345), {});
    require(seed.openingRank && seed.state.pendingPlayerBank && !seed.state.pendingPlayerBank->seed &&
                seed.state.codes.empty() && seed.state.messages.empty() && seed.state.missions.empty(),
            "Opening reserved a Player account or delivered registration before creating the bank");
    auto before = prepareOpeningWorld(openingContent, seed.state, source, WorldOpeningMode::Warmup).state;
    constexpr auto siteAddress = "284.345.42.283";
    const auto &world = *before.companyWorld;
    const auto companion = std::ranges::find(world.companies, "Protovision", &SessionCompany::name);
    require(companion != world.companies.end(), "Opening did not create the fixed-site company");
    const auto script = Detail::readFile(root / "fixed_site_company.lua", maxScriptSourceBytes);
    ScriptProgram check(std::string(script.begin(), script.end()), "fixed_site_company.lua", {});
    const auto quote = companion->stock ? companion->stock->prices[companion->stock->month] : 0;
    const std::array<ScriptValue, 6> facts{std::int64_t(companion->type), std::int64_t(companion->size),
        std::int64_t(companion->growth), std::int64_t(companion->alignment), std::int64_t(quote),
        companion->mailboxTargetable};
    check.invoke("check", facts);
    const auto market = std::ranges::find(world.computers, "456.789.159.459", &SessionComputer::address);
    const auto site = std::ranges::find(world.computers, siteAddress, &SessionComputer::address);
    require(market != world.computers.end() && site != world.computers.end() && site - market == 6 &&
                companion->publicHost == std::next(market)->address && std::prev(site)->layout == ComputerLayout::AccessTerminal,
            "Fixed-site services did not precede the site's computer");
    const auto services = std::span(std::next(market), site);
    const std::array serviceTypes{1, 2, 4, 0x40, 0};
    require(std::ranges::equal(services, serviceTypes, {}, [](const auto &computer) { return computer.security.type; }),
            "Fixed-site company omitted a service or changed their order");
    const auto reserved = std::ranges::find(before.hosts, siteAddress, &SessionHost::address);
    require(reserved != before.hosts.end() && std::ranges::all_of(services, [&](const auto &computer) {
                return computer.company == companion->name &&
                    std::ranges::find(before.hosts, computer.address, &SessionHost::address) > reserved;
            }), "Fixed site did not reserve its location before drawing the company services");
    unsigned bankCompanies = 0;
    for (const auto &company : before.companyWorld->companies) {
        if (company.type != 3) continue;
        require(company.name.starts_with("Handoff") == (bankCompanies < 2) &&
                    company.name.ends_with(" SharedSuffix"),
                "Opening bank did not use the selected name pools and refill only the prefix pool");
        ++bankCompanies;
    }
    require(bankCompanies == 7, "Opening did not create seven bank companies");
    unsigned seededServices = 0;
    std::size_t seededLogs = 0;
    for (const auto &computer : before.companyWorld->computers) {
        if (computer.security.type != 2 ||
            !(computer.company.starts_with("Prefix") || computer.company.starts_with("Handoff"))) continue;
        const auto &files = before.findHost(computer.address)->files;
        require(files && std::ranges::any_of(files->entries(), [](const auto &file) {
                    return file && file->data.title.starts_with("Fixture-");
                }) && computer.logs,
                "Opening omitted a selected Internal Services file or log bank");
        const auto &logs = computer.logs->entries();
        require(std::ranges::all_of(logs, [](const auto &pair) {
                    return pair.visible && pair.visible == pair.original && pair.visible->type == 1 &&
                        pair.visible->suspicious == 0;
                }), "Opening Internal Services lost its paired background logs");
        seededLogs += logs.size();
        ++seededServices;
    }
    require(seededServices == 37 && seededLogs > 0, "Opening omitted Internal Services for an ordinary or bank company");
    const auto &address = before.account.bank;
    require(before.financial->banks.size() == 8, "Opening omitted a financial bank");
    for (const auto &bank : before.financial->banks) {
        if (bank.host == address) continue;
        const auto *generated = before.findComputer(bank.host);
        require(generated && generated->passwordChallenge &&
                    generated->passwordChallenge->password.starts_with("Fixture-") &&
                    generated->passwordChallenge->difficulty == 300 && generated->cypherDifficulty == 300 &&
                    generated->highSecurity && generated->highSecurity->size() == 3,
                "Opening omitted the selected bank factory's captured administration facts");
    }
    std::vector<const SessionComputer *> computers;
    for (const auto &computer : before.companyWorld->computers) computers.push_back(&computer);
    std::vector<std::string> bankOrder, declarationOrder;
    Test::openingBankOrder(before, computers, bankOrder);
    for (const auto &bank : before.financial->banks)
        if (bank.host != address) declarationOrder.push_back(bank.host);
    require(bankOrder.size() == 7 && bankOrder != declarationOrder,
            "Opening fixture needs distinct declaration and native bank orders");
    require(!std::ranges::is_sorted(bankOrder, {}, [&](const auto &bank) { return before.findComputer(bank)->name; }),
            "Opening fixture needs to distinguish preorder from sorted bank names");
    for (const auto &person : before.financial->people) {
        const auto expected = (person.person - 1) % bankOrder.size();
        require(person.accounts.size() == 1 && person.accounts.front().bank == bankOrder[expected],
                "An opening financial record used the wrong bank ordinal");
    }
    const auto afterChallenges = preparePasswordChallenges(openingContent, before,
        [](std::string_view) -> std::vector<std::uint8_t> {
            throw std::runtime_error("Captured opening banks asked for another password draw");
        });
    require(afterChallenges.randomSeed == before.randomSeed, "Opening bank passwords advanced RNG a second time");
    const auto &internal = before.initializedWorld->roles.at(InitializedComputerRole::UplinkInternal);
    const auto *emptyBank = before.findFinancialBank(address);
    const std::array recordHosts{*before.socialSecurity->host, *before.criminal->host,
                                 *before.population->academicHost};
    require(before.pendingPlayerBank && before.pendingPlayerBank->seed && emptyBank &&
                emptyBank->previousNumber() == before.pendingPlayerBank->seed && emptyBank->entries().empty() &&
                before.findComputer(address)->records.entries().empty() &&
                !hasRecord(before, internal, profile.registration.name) &&
                std::ranges::none_of(recordHosts, [&](const auto &host) {
                    return hasRecord(before, host, profile.registration.name);
                }), "World birth registered the Player early or omitted the bank's cursor");
    before.date = GameDate::fromFields({2010, 3, 24, 18, 10, 0})->seconds();
    const auto cursor = *emptyBank->previousNumber();
    SessionRandom rng(before.randomSeed);
    const auto increment = [&] { return static_cast<std::int32_t>(rng.draw(0, INT32_MAX) * (999999.0 / 0x1p31)); };
    const auto first = cursor + increment();
    const auto second = first + increment();
    require(first != second, "Registration collision fixture has duplicate retry draws");
    auto occupied = before;
    auto &financial = *occupied.financial;
    auto playerBank = std::ranges::find(financial.banks, address, &SessionFinancialBank::host);
    auto &person = financial.people.front();
    person.accounts.push_back({address, first});
    playerBank->accounts = FinancialBank::restore({{first, OwnedFinancialAccount{person.person, 20, 0, {}}}}, cursor);
    const auto number = std::to_string(first);
    computer(occupied, address).records.insertSorted({{"Name", number}, {"Account Number", number},
        {"Password", "fixture-password"}, {"Security", "3"}}, "Name");
    const auto snapshot = occupied;
    const auto registered = prepareOpeningRegistration(base, occupied, {});
    const auto &roles = registered.initializedWorld->roles;
    require(registered.links == std::vector<std::string>{address, roles.at(InitializedComputerRole::InterNic),
                    roles.at(InitializedComputerRole::UplinkPublic)},
            "Opening registration did not prepend only the bank link before delivery");
    require(occupied.sameWorld(snapshot) && !registered.pendingPlayerBank &&
                registered.account.number == second && registered.randomSeed == rng.state() &&
                registered.account.balance == 3000 && registered.account.loan == 3000 &&
                registered.findFinancialBank(address)->previousNumber() == second &&
                std::holds_alternative<OwnedFinancialAccount>(registered.findFinancialBank(address)->find(first)->value),
            "Registration did not advance and retry the bank cursor privately");
    const auto &rows = registered.findComputer(internal)->records.entries();
    const auto *created = rows.back().field("Created");
    const auto expected = formatGameDate(base.catalogs(), "en", GameDate(before.date)).longText.message.text;
    require(created && *created == expected && rows.back().field("Account Number") &&
                *rows.back().field("Account Number") == std::to_string(second) &&
                std::ranges::all_of(recordHosts, [&](const auto &host) {
                    return hasRecord(registered, host, profile.registration.name);
                }), "Registration omitted a Player record or used the opening date");
    const auto replacement = prepareOpeningRegistration(custom, before, {});
    require(replacement.account.number == 42 && replacement.account.balance == 900 && replacement.account.loan == 700 &&
                replacement.findFinancialBank(address)->previousNumber() == 42,
            "Selected registration replacement was ignored");
    bool failed = false;
    try {
        (void)prepareOpeningRegistration(failing, occupied, {});
    } catch (const ScriptError &error) {
        failed = std::string_view(error.what()).find("financial-opening-private-marker") == std::string_view::npos;
    }
    require(failed && occupied.sameWorld(snapshot), "Failed registration exposed its account or records");
    failed = false;
    try {
        (void)prepareOpeningRegistration(recordBudget, occupied, {});
    } catch (const ScriptError &error) {
        failed = error.reason == ScriptFailure::Instructions;
    }
    require(failed && occupied.sameWorld(snapshot),
            "Nested academic record budget failure lost its reason or changed the opening");
    auto duplicate = before;
    computer(duplicate, internal).addAccount({profile.registration.name, "fixture-password", 5});
    const auto duplicateSnapshot = duplicate;
    failed = false;
    try {
        (void)prepareOpeningRegistration(base, duplicate, {});
    } catch (const ScriptError &) {
        failed = true;
    }
    require(failed && duplicate.sameWorld(duplicateSnapshot), "Registration accepted a duplicate services login");
}
void checkpoint(const fs::path &home, OnboardingProfile profile) {
    fs::create_directory(home);
    profile.stage = OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
            "Cannot create profile");
}
void verifyOpeningNativeLan(const SessionComputer &computer, std::istream &expected) {
    std::string mainPassword;
    std::size_t count = 0;
    require(bool(expected >> mainPassword >> count) &&
                computer.passwordChallenge == SessionPasswordChallenge{mainPassword, 500} &&
                computer.lanTopology && computer.lanTopology->nodes.size() == count,
            "Opening LAN did not match the native main server challenge or node count");
    const auto &topology = *computer.lanTopology;
    constexpr std::pair<std::string_view, LanNodeKind> kinds[] = {
        {"hub", LanNodeKind::Hub}, {"terminal", LanNodeKind::Terminal},
        {"router", LanNodeKind::Router}, {"main-server", LanNodeKind::MainServer},
        {"lock", LanNodeKind::Lock}, {"bridge", LanNodeKind::IsolationBridge}, {"modem", LanNodeKind::Modem},
        {"auth", LanNodeKind::Authentication}, {"transmitter", LanNodeKind::RadioTransmitter},
        {"receiver", LanNodeKind::RadioReceiver}
    };
    for (const auto &node : topology.nodes) {
        std::string kindName, password;
        WorldPoint point{};
        std::uint32_t visibility = 0, threshold = 0;
        std::size_t subnets = 0;
        require(bool(expected >> kindName >> point.x >> point.y >> visibility >> threshold >> password >> subnets),
                "Missing native LAN node");
        const auto kind = std::ranges::find_if(kinds, [&](const auto &entry) { return entry.first == kindName; });
        require(kind != std::end(kinds) && node.kind == kind->second &&
                    node.x == point.x && node.y == point.y && node.visibility == visibility &&
                    node.scan && node.scan->threshold == threshold && node.validSubnets.size() == subnets,
                "Opening LAN generated a different node");
        const auto *challenge = node.authentication ? &node.authentication->password
                                                    : node.passwordChallenge ? &*node.passwordChallenge : nullptr;
        require(password == "-" ? !challenge : challenge && challenge->password == password,
                "Opening LAN generated a different node challenge");
        if (node.kind == LanNodeKind::Terminal)
            require(challenge && challenge->difficulty == 75, "Opening LAN changed the terminal challenge difficulty");
        for (const auto subnet : node.validSubnets) {
            std::uint32_t reference = 0;
            require(bool(expected >> reference) && subnet == reference, "Opening LAN generated a different subnet");
        }
    }

    require(bool(expected >> count) && topology.links.size() == count, "Opening LAN generated a different wire count");
    for (const auto &wire : topology.links) {
        LanLink link{};
        auto &probe = link.probe.emplace();
        auto &anchors = link.anchors.emplace();
        require(bool(expected >> link.from >> link.to >> link.visibility >> probe.threshold >> probe.difficulty >>
                     anchors.from.x >> anchors.from.y >> anchors.to.x >> anchors.to.y) && link == wire,
                "Opening LAN generated a different wire");
    }
}

void verifyOpeningSiteSecurity(const SessionComputer &computer, const SessionComputer &ready,
                               std::istream &expected) {
    std::string password;
    std::int32_t login = 0, cypher = -1, challengeDifficulty = -1;
    require(bool(expected >> login >> cypher >> password >> challengeDifficulty), "Missing native login settings");
    std::optional<SessionPasswordChallenge> challenge;
    if (password != "-") challenge = SessionPasswordChallenge{password, challengeDifficulty};
    require(computer.loginDifficulty == login && ready.cypherDifficulty.value_or(-1) == cypher &&
                computer.passwordChallenge == challenge, "Opening generated different login settings");

    std::size_t systemCount = 0;
    require(bool(expected >> systemCount) && computer.security.systems.size() == systemCount,
            "Opening generated a different security system count");
    for (const auto &system : computer.security.systems) {
        SecuritySystemState native{};
        require(bool(expected >> native.type >> native.level) && native == system,
                "Opening generated a different security system");
    }
    const auto accounts = computer.accounts();
    std::size_t accountCount = 0;
    require(bool(expected >> accountCount) && accounts.size() == accountCount,
            "Opening generated a different account count");
    for (const auto &account : accounts) {
        SessionComputerAccount native;
        require(bool(expected >> native.name >> native.password >> native.security) && native == account,
                "Opening generated a different account");
    }
}

void verifyOpeningRecordHosts(const SessionState &state, std::istream &expected) {
    std::size_t count = 0;
    require(bool(expected >> count), "Missing native record host count");
    for (std::size_t i = 0; i < count; ++i) {
        std::string address;
        WorldPoint point{};
        require(bool(expected >> address >> point.x >> point.y), "Missing native record host");
        const auto *computer = state.findComputer(address);
        const auto *host = state.findHost(address);
        require(computer && computer->company == "Government" && computer->security.type == 0 &&
                    host && host->location == point && host->targetable == false,
                "Opening did not place the recovered Government site");
        verifyOpeningSiteSecurity(*computer, *computer, expected);
        if (state.socialSecurity && state.socialSecurity->host == address) {
            for (const auto &account : computer->accounts()) {
                const auto *record = computer->records.first("Name", account.name);
                const auto *number = record ? record->field("Social Security") : nullptr;
                require(number && *number == "-1", "Opening lost the Social Security sentinel for a login record");
            }
        }
    }

    std::string address;
    WorldPoint point{};
    require(bool(expected >> address >> point.x >> point.y), "Missing native Protovision placement");
    const auto *host = state.findHost(address);
    require(state.initializedWorld && state.initializedWorld->role(address) == InitializedComputerRole::Protovision &&
                host && host->location == point, "Opening reached a different Protovision placement after the record sites");
}

void verifyOpeningComputerContents(const SessionState &state, const SessionComputer &computer,
                                  const FileBank &bank, std::istream &expected) {
    std::string adminWord;
    std::size_t capacity = 0;
    std::int32_t difficulty = 0;
    require(bool(expected >> capacity >> difficulty >> adminWord), "Missing native computer contents");
    require(bank.memory().size() == capacity && computer.loginDifficulty == difficulty &&
                computer.accounts() == std::vector{SessionComputerAccount{"admin", adminWord, 1}},
            "Opening did not match the native bank capacity, difficulty or admin account");

    std::size_t logCount = 0;
    require(bool(expected >> logCount) && computer.logs && computer.logs->entries().size() == logCount,
            "Opening did not match the native log count");
    for (const auto &pair : computer.logs->entries()) {
        std::string source;
        require(bool(expected >> source) && pair.visible && pair.original == pair.visible &&
                    pair.visible->date == state.date && pair.visible->type == 1 && pair.visible->source == source,
                "Opening drew a different background log");
    }
    std::size_t fileCount = 0;
    require(bool(expected >> fileCount) && bank.entries().size() == fileCount,
            "Opening did not match the native file count");
    for (const auto &entry : bank.entries()) {
        FileData file;
        require(bool(expected >> file.title >> file.type >> file.size >> file.encrypted >> file.compressed) &&
                    entry && entry->data == file, "Opening drew a different file");
    }
}

void verifyOpeningStock(const SessionCompany &company, std::istream &expected) {
    unsigned month = 0;
    require(bool(expected >> month) && company.stock && company.stock->month == month,
            "Opening used a different stock month");
    for (const auto price : company.stock->prices) {
        std::int32_t quote = 0;
        require(bool(expected >> quote) && price == quote, "Opening drew a different stock quote");
    }
}

void verifyOpeningGovernmentRecords(const SessionState &state, const fs::path &fixture) {
    std::ifstream expected(fixture);
    for (const int type : {2, 4, 0x40}) {
        std::string address;
        WorldPoint point{};
        require(bool(expected >> address >> point.x >> point.y), "Missing native Government location");
        const auto *machine = state.findComputer(address);
        const auto *host = state.findHost(address);
        require(machine && host && host->location == point && machine->security.type == type &&
                    machine->company == "Government" && host->files,
                "Government did not construct the recovered computer");
        verifyOpeningComputerContents(state, *machine, *host->files, expected);
        if (type == 0x40) verifyOpeningNativeLan(*machine, expected);
    }

    const auto &companies = state.companyWorld->companies;
    const auto government = std::ranges::find(companies, "Government", &SessionCompany::name);
    require(government != companies.end(), "Opening omitted the Government company");
    verifyOpeningStock(*government, expected);
    verifyOpeningRecordHosts(state, expected);
    require(bool(expected >> std::ws) && expected.eof(), "Unread native Government fixture records");
}

void verifyOpeningProtovision(const SessionState &state, const fs::path &fixture) {
    std::ifstream expected(fixture);
    const auto &companies = state.companyWorld->companies;
    const auto company = std::ranges::find(companies, "Protovision", &SessionCompany::name);
    require(company != companies.end() && company->type == 2 && company->size == 20 &&
                company->growth == 10 && company->alignment == 0 && company->mailbox == "internal@Protovision.net",
            "Opening built a different Protovision company");

    const auto &computers = state.companyWorld->computers;
    auto service = std::ranges::find(computers, company->publicHost, &SessionComputer::address);
    require(service != computers.end() && computers.end() - service >= 5,
            "Opening omitted Protovision services");
    for (const auto type : {1, 2, 4, 0x40, 0}) {
        std::string address;
        WorldPoint point{};
        require(bool(expected >> address >> point.x >> point.y), "Missing native Protovision service location");
        const auto *host = state.findHost(address);
        require(service->address == address && service->company == company->name &&
                    service->security.type == type && host && host->location == point,
                "Opening generated different Protovision service locations");
        ++service;
    }
    require(std::prev(service)->layout == ComputerLayout::AccessTerminal,
            "Opening omitted the Protovision access terminal");
    const auto &lan = *std::prev(service, 2);
    const auto *lanHost = state.findHost(lan.address);
    require(lanHost && lanHost->files, "Opening omitted the Protovision LAN file bank");
    verifyOpeningComputerContents(state, lan, *lanHost->files, expected);
    verifyOpeningNativeLan(lan, expected);

    std::string number;
    WorldPoint dialUp{};
    std::uint32_t modem = 0;
    require(bool(expected >> number >> dialUp.x >> dialUp.y >> modem), "Missing native Protovision dial-up location");
    const auto *dial = state.findHost(number);
    require(dial && dial->location == dialUp && dial->lanDialUp == LanDialUp{lan.address, modem},
            "Opening generated a different Protovision dial-up location or modem link");

    std::uint32_t terminal = 0, receiver = 0;
    int frequency = 0;
    require(bool(expected >> terminal >> receiver >> frequency), "Missing native Protovision radio clue");
    const auto &topology = *lan.lanTopology;
    const auto *clue = topology.find(terminal);
    const auto *radio = topology.find(receiver);
    require(clue && clue->terminalRadios == std::vector{receiver} &&
                radio && radio->receiverFrequency == frequency, "Opening generated a different Protovision radio clue");

    std::uint32_t bridgeId = 0, firstLock = 0, secondLock = 0;
    require(bool(expected >> bridgeId >> firstLock >> secondLock), "Missing native Protovision bridge");
    const auto *bridge = topology.find(bridgeId);
    require(bridge && bridge->isolationBridge == LanIsolationBridge{{firstLock, secondLock}},
            "Opening generated different Protovision bridge controls");
    for (int i = 0; i < 2; ++i) {
        std::uint32_t server = 0, lock = 0;
        require(bool(expected >> server >> lock), "Missing native Protovision authentication lock");
        const auto *authentication = topology.find(server);
        require(authentication && authentication->authentication && authentication->authentication->locks.front() == lock,
                "Opening generated a different Protovision authentication lock");
    }

    verifyOpeningStock(*company, expected);
    std::string ocpAddress;
    WorldPoint ocpPoint{};
    require(bool(expected >> ocpAddress >> ocpPoint.x >> ocpPoint.y), "Missing native OCP placement");
    const auto *ocp = state.findHost(ocpAddress);
    require(ocp && ocp->location == ocpPoint && state.initializedWorld->role(ocpAddress) == InitializedComputerRole::OcpNotice,
            "Opening reached a different OCP placement after Protovision");
    require(bool(expected >> std::ws) && expected.eof(), "Unread native Protovision fixture records");
}

void verifyOpeningLateFixedSites(const SessionState &before, const SessionState &ready, const fs::path &fixture) {
    std::ifstream expected(fixture);
    std::size_t count = 0;
    require(bool(expected >> count), "Missing native fixed site count");
    for (std::size_t i = 0; i < count; ++i) {
        std::string roleName, company, address;
        WorldPoint point{};
        int type = 0;
        bool listed = false;
        require(bool(expected >> roleName >> std::quoted(company) >> type >> address >> point.x >> point.y >> listed),
                "Missing native fixed site");
        const auto role = initializedComputerRole(roleName);
        const auto *computer = before.findComputer(address);
        const auto *host = before.findHost(address);
        const auto *initialized = ready.findComputer(address);
        require(role && before.initializedWorld && before.initializedWorld->role(address) == role &&
                    computer && computer->company == company && computer->security.type == type && initialized &&
                    host && host->location == point && host->listed == listed && host->targetable == false,
                "Opening generated a different late fixed site");
        verifyOpeningSiteSecurity(*computer, *initialized, expected);
    }

    const auto &companies = before.companyWorld->companies;
    for (int i = 0; i < 3; ++i) {
        std::string name, address;
        int size = 0, growth = 0, alignment = 0;
        require(bool(expected >> std::quoted(name) >> address >> size >> growth >> alignment),
                "Missing native fixed company");
        const auto company = std::ranges::find(companies, name, &SessionCompany::name);
        const auto mailbox = ready.actorFacts(MailboxActor{name});
        require(company != companies.end() && company->type == 2 && company->size == size &&
                    company->growth == growth && company->alignment == alignment &&
                    mailbox && mailbox->localHost == address,
                "Opening generated a different fixed company or mailbox home");
        verifyOpeningStock(*company, expected);
    }

    std::string internalAddress, bankAddress;
    std::int32_t cursor = 0;
    require(bool(expected >> internalAddress >> bankAddress >> cursor), "Missing native Uplink bank seed");
    const auto mailbox = ready.actorFacts(MailboxActor{"Uplink"});
    const auto *bank = before.findFinancialBank(bankAddress);
    require(mailbox && mailbox->localHost == internalAddress && before.account.bank == bankAddress &&
                before.pendingPlayerBank && before.pendingPlayerBank->seed == cursor &&
                bank && bank->previousNumber() == cursor && bank->entries().empty(),
            "Opening generated a different Uplink mailbox or pending bank cursor");

    std::string name, address;
    WorldPoint point{};
    int size = 0, type = 0, growth = 0, alignment = 0;
    require(bool(expected >> std::quoted(name) >> size >> type >> growth >> alignment >> address >> point.x >> point.y),
            "Missing native first ordinary company");
    const auto first = std::ranges::find_if(companies, [](const auto &company) {
        return company.type == 2 && company.name != "Protovision" && !company.publicHost.empty();
    });
    const auto *host = before.findHost(address);
    require(first != companies.end() && first->name == name && first->size == size && first->type == type &&
                first->growth == growth && first->alignment == alignment && first->publicHost == address &&
                host && host->location == point, "Opening reached a different first ordinary company");
    require(bool(expected >> std::ws) && expected.eof(), "Unread native fixed site records");
}

void verifyOpeningOrdinaryCompanies(const SessionState &state, const fs::path &fixture) {
    std::ifstream expected(fixture);
    const auto &computers = state.companyWorld->computers;
    unsigned companyCount = 0;
    for (const auto &company : state.companyWorld->companies) {
        if (company.type != 2 || company.name == "Protovision" || company.publicHost.empty())
            continue;

        stage = "opening company " + company.name;
        ++companyCount;
        std::string name;
        int size = 0, growth = 0, alignment = 0, month = 0;
        unsigned services = 0, modems = 0;
        require(bool(expected >> std::quoted(name) >> size >> growth >> alignment >> services >> modems >> month),
                "Missing native ordinary company");
        require(company.name == name && company.size == size && company.growth == growth &&
                    company.alignment == alignment && company.stock && company.stock->month == month,
                "Opening generated different ordinary company attributes");
        for (const auto price : company.stock->prices) {
            int quote = 0;
            require(bool(expected >> quote) && price == quote, "Opening generated a different stock quote");
        }

        unsigned serviceCount = 0;
        for (const auto &computer : computers) {
            if (computer.company != company.name)
                continue;
            std::string address;
            WorldPoint point{};
            require(serviceCount < services && bool(expected >> address >> point.x >> point.y),
                    "Unexpected ordinary company service");
            const auto *host = state.findHost(address);
            require(computer.address == address && host && host->location == point &&
                        (serviceCount != 0 || company.publicHost == address),
                    "Opening generated a different ordinary company service location");
            ++serviceCount;
        }
        require(serviceCount == services, "Opening omitted an ordinary company service");

        const auto modemCount = std::ranges::count_if(state.hosts, [&](const auto &host) {
            if (!host.lanDialUp)
                return false;
            const auto *lan = state.findComputer(host.lanDialUp->computer);
            return lan && lan->company == company.name;
        });
        require(modemCount == modems, "Opening generated a different ordinary company modem count");
        for (unsigned i = 0; i < modems; ++i) {
            std::string address, lan;
            WorldPoint point{};
            std::uint32_t node = 0;
            require(bool(expected >> address >> point.x >> point.y >> lan >> node), "Missing native ordinary company modem");
            const auto *host = state.findHost(address);
            require(host && host->location == point && host->lanDialUp == LanDialUp{lan, node},
                    "Opening generated a different ordinary company modem location or link");
        }
    }
    require(companyCount == 30 && bool(expected >> std::ws) && expected.eof(),
            "Opening generated a different ordinary company count");
}

void verifyOpeningBankCompanies(const SessionState &state, const fs::path &fixture) {
    std::ifstream expected(fixture);
    const auto &companies = state.companyWorld->companies;
    auto company = companies.begin();
    for (int i = 0; i < 7; ++i) {
        company = std::find_if(company, companies.end(), [](const auto &entry) {
            return entry.type == 3 && !entry.publicHost.empty();
        });
        require(company != companies.end(), "Opening omitted a bank company");
        stage = "opening bank " + company->name;
        std::string name;
        int size = 0, growth = 0, alignment = 0, month = 0;
        bool repeated = false;
        require(bool(expected >> std::quoted(name) >> size >> growth >> alignment >> repeated >> month) &&
                    company->nativeName() == name && company->repeatedName.has_value() == repeated &&
                    company->size == size && company->growth == growth &&
                    company->alignment == alignment && company->stock && company->stock->month == month,
                "Opening generated different bank company attributes");
        for (const auto price : company->stock->prices) {
            int quote = 0;
            require(bool(expected >> quote) && price == quote, "Opening generated a different bank stock quote");
        }

        const SessionComputer *bank = nullptr, *lan = nullptr;
        for (const auto kind : {1, 2, 4, 0x40, 8}) {
            std::string address;
            WorldPoint point{};
            require(bool(expected >> address >> point.x >> point.y), "Missing native bank company service");
            const auto *service = state.findComputer(address);
            const auto *host = state.findHost(address);
            require(service && service->company == company->name && service->name.starts_with(name) &&
                        service->security.type == kind &&
                        host && host->location == point && (kind != 1 || company->publicHost == address),
                    "Opening generated a different bank company service location");
            if (kind == 8) bank = service;
            if (kind == 0x40) lan = service;
        }
        SessionPasswordChallenge password;
        int cypher = 0;
        unsigned modems = 0;
        require(bool(expected >> password.password >> password.difficulty >> cypher >> modems) &&
                    bank && state.findFinancialBank(bank->address) && bank->passwordChallenge == password &&
                    bank->cypherDifficulty == cypher,
                "Opening generated different public bank challenges");
        require(lan && std::ranges::count_if(state.hosts, [&](const auto &host) {
                    return host.lanDialUp && host.lanDialUp->computer == lan->address;
                }) == modems, "Opening generated a different bank LAN modem count");
        for (unsigned j = 0; j < modems; ++j) {
            std::string address;
            WorldPoint point{};
            std::uint32_t node = 0;
            require(bool(expected >> address >> point.x >> point.y >> node), "Missing native bank modem");
            const auto *host = state.findHost(address);
            require(host && host->location == point && host->lanDialUp == LanDialUp{lan->address, node},
                    "Opening generated a different bank modem location or link");
        }
        if (repeated) {
            const auto first = std::find_if(companies.begin(), company, [&](const auto &entry) {
                return entry.nativeName() == name;
            });
            require(first != company && first->name != company->name && first->publicHost != company->publicHost &&
                        first->mailbox == company->mailbox,
                    "Opening did not preserve both companies and their shared native mailbox name");
        }
        ++company;
    }
    require(bool(expected >> std::ws) && expected.eof(), "Unread native bank records");
}

void verifyOpeningPerson(const SessionState &state, const SessionPerson &person,
                                 const SessionPersonFinancial &owner, std::istream &expected) {
    std::string name, homeAddress, phoneNumber;
    int age = 0, photo = 0, voice = 0;
    WorldPoint homePoint{}, phonePoint{};
    require(bool(expected >> std::quoted(name) >> age >> photo >> voice
                          >> std::quoted(homeAddress) >> homePoint.x >> homePoint.y
                          >> std::quoted(phoneNumber) >> phonePoint.x >> phonePoint.y),
            "Missing native person details");
    const auto *home = state.findHost(homeAddress);
    const auto *phone = state.findHost(phoneNumber);
    require(person.name == name && person.age == age && person.photo == photo && person.voice == voice &&
                person.localHost == homeAddress && person.remoteHost == homeAddress && person.phone == phoneNumber &&
                home && home->location == homePoint && phone && phone->location == phonePoint,
            "Opening generated a different person");

    const auto checkRecord = [&](const std::optional<std::string> &address,
                                 std::initializer_list<const char *> fields, const char *message) {
        require(address.has_value(), "Opening omitted a population record database");
        RecordFields values{{"Name", name}};
        for (const auto *key : fields) {
            std::string value;
            require(bool(expected >> std::quoted(value)), "Missing native person record field");
            values.emplace(key, std::move(value));
        }
        const auto *computer = state.findComputer(*address);
        const auto *record = computer ? computer->records.first("Name", name) : nullptr;
        require(record && record->fields == values, message);
    };
    checkRecord(state.socialSecurity->host, {"Social Security", "D.O.B", "Marital Status", "Personal Status"},
                "Opening generated a different Social Security record");
    checkRecord(state.criminal->host, {"Convictions"}, "Opening generated a different criminal record");
    checkRecord(state.population->academicHost, {"IQ", "College", "University", "Other"},
                "Opening generated a different academic record");

    std::string bankAddress, password;
    int number = 0, security = 0, balance = 0, loan = 0, credit = 0;
    require(bool(expected >> bankAddress >> number >> std::quoted(password) >> security >> balance >> loan >> credit),
            "Missing native person bank account");
    require(owner.person == person.id && owner.accounts == std::vector<FinancialAccountReference>{{bankAddress, number}},
            "Opening assigned a different bank account");
    const auto *bank = state.findFinancialBank(bankAddress);
    const auto *account = bank ? bank->find(number) : nullptr;
    const auto *owned = account ? std::get_if<OwnedFinancialAccount>(&account->value) : nullptr;
    require(owned && owned->person == person.id && owned->balance == balance && owned->loan == loan &&
                person.ratings.credit == credit, "Opening generated different finances");
    const auto *computer = state.findComputer(bankAddress);
    const auto accountName = std::to_string(number);
    const auto *login = computer ? computer->records.first("Name", accountName) : nullptr;
    const RecordFields fields{{"Name", accountName}, {"Account Number", accountName},
                              {"Password", password}, {"Security", std::to_string(security)}};
    require(login && login->fields == fields, "Opening generated a different bank login");
}

void verifyOpeningPopulation(const SessionState &state, const fs::path &fixture) {
    constexpr std::size_t ordinaryCount = 50, total = 80;
    require(state.population && state.population->people.size() == total &&
                state.socialSecurity && state.criminal && state.financial &&
                state.financial->people.size() == total,
            "Opening omitted people, Agents or their record databases");
    std::ifstream expected(fixture);
    for (std::size_t i = 0; i < total; ++i) {
        stage = "opening person " + std::to_string(i + 1);
        const auto &person = state.population->people[i];
        if (i < ordinaryCount) {
            require(!person.agent, "Opening introduced an Agent before the ordinary people");
        } else {
            std::string alias;
            int uplink = 0;
            require(bool(expected >> std::quoted(alias) >> uplink) && person.agent &&
                        person.agent->handle == alias && person.ratings.uplink == uplink,
                    "Opening generated a different Agent alias or Uplink rating");
        }
        verifyOpeningPerson(state, person, state.financial->people[i], expected);
    }
    require(bool(expected >> std::ws) && expected.eof(), "Unread native population records");
}

void verifyOpeningGatewayPlacement(const ContentSet &content, const ContentSet &legacy,
                                   const std::array<ContentSet, 2> &incomplete, const OnboardingProfile &profile,
                                   const CompanyWorldSource &source, const fs::path &root) {
    const auto home = root / "opening-gateway";
    checkpoint(home, profile);
    const SessionStorage storage(home);
    auto openingMask = source.mask();
    // Seed 34872 samples beside localhost, then hits this water tile before finding land.
    openingMask.rgba.at((126 * openingMask.width + 475) * 4) = 0;
    const CompanyWorldSource openingSource{[&] { return openingMask; }, source.read};
    auto construction = createOpeningSession(content, profile, openingMask, SessionRandom(34872), {});
    construction.state.hosts.front().location = WorldPoint{284, 73};
    const auto prepared = prepareOpeningWorld(content, construction.state, openingSource, WorldOpeningMode::Warmup);
    const auto combined = prepareOpeningWorld(legacy, construction.state, openingSource, WorldOpeningMode::Warmup);
    require(combined.publicRouteOpened && prepared.publicRouteOpened && combined.state.sameWorld(prepared.state),
            "Combined opening host changed world facts, logs or RNG compared with the separate steps");
    const auto original = construction.state;
    for (const auto &rules : incomplete) {
        bool rejected = false;
        try {
            (void)prepareOpeningWorld(rules, construction.state, openingSource, WorldOpeningMode::Warmup);
        } catch (const ScriptError &error) {
            rejected = error.reason == ScriptFailure::Runtime;
        }
        require(rejected && construction.state.sameWorld(original),
                "Missing opening phase must fail before publishing world changes");
    }
    verifyOpeningGovernmentRecords(prepared.state, root / "opening_government_services.txt");
    verifyOpeningProtovision(prepared.state, root / "opening_protovision.txt");
    const auto previousStage = stage;
    verifyOpeningOrdinaryCompanies(prepared.state, root / "opening_ordinary_companies.txt");
    verifyOpeningBankCompanies(prepared.state, root / "opening_bank_companies.txt");
    verifyOpeningPopulation(prepared.state, root / "opening_population.txt");
    require(prepared.state.randomSeed == 3869200301U, "Opening population consumed different draws");
    stage = "initial mission offers";
    const auto board = prepareMissionBoard(content, prepared.state);
    const auto initialOffers = prepareInitialMissionOffers(content, board, {}, &openingSource);
    struct ExpectedOffer {
        std::uint32_t type;
        const char *contact, *target, *title, *description;
        std::int32_t payment, maximumPayment, difficulty, acceptance;
        FileData objectiveFile;
        GameDateFields date;
    };
    const std::array expectedOffers{
        ExpectedOffer{1, "internal@Prefix49 Systems.net", "299.201.327.357", "Pre-data-10679",
                      "hacker-elite:missions.theft.description.research", 2000, 2200, 2, 2,
                      {"Pre-data-10679", 1, 3}, {2010, 2, 23, 22, 53, 0}},
        ExpectedOffer{2, "internal@Prefix12 Systems.net", "805.218.624.413", "ALL",
                      "hacker-elite:missions.delete.all.description.scientific", 7200, 7920, 5, 6,
                      {"Pref-rsrch 0.dat", 1, 10}, {2010, 2, 21, 20, 25, 0}},
    };
    const auto &offers = initialOffers.missionBoard->offers;
    for (std::size_t i = 0; i < expectedOffers.size(); ++i) {
        const auto &expected = expectedOffers[i];
        stage = "initial mission offer " + std::to_string(i + 1);
        const auto offer = std::ranges::find(offers, board.missionBoard->nextMissionId + i,
            [](const SessionMissionOffer &entry) { return std::uint64_t(entry.mission.id); });
        require(offer != offers.end(), "Opening offer is missing");
        const auto &mission = offer->mission;
        require(mission.type == expected.type && mission.contact == expected.contact && mission.target == expected.target &&
                    mission.links == std::vector<std::string>{expected.target} && mission.data == expected.title &&
                    mission.description.key == expected.description,
                "Opening offer has a different employer, objective or description");
        require(mission.difficulty == std::uint32_t(expected.difficulty) && offer->minimumRating == expected.difficulty &&
                    offer->acceptRating == expected.acceptance &&
                    mission.payment == expected.payment && mission.contactTerms &&
                    mission.contactTerms->maximumPayment == expected.maximumPayment &&
                    GameDate(offer->date).fields() == expected.date,
                "Opening offer has different terms or creation date");
        const auto *host = initialOffers.findHost(mission.target);
        require(host && host->files && std::ranges::any_of(host->files->entries(), [&](const auto &file) {
                    return file && file->data.title == expected.objectiveFile.title &&
                        file->data.type == expected.objectiveFile.type && file->data.size == expected.objectiveFile.size;
                }), "Opening offer lost its generated file");
    }
    stage = previousStage;

    auto opening = prepareSession(storage, content, profile, [&](auto stop) {
        return createOpeningSession(content, profile, openingMask, SessionRandom(34872), std::move(stop));
    }, {}, &openingSource);
    const auto &state = *opening.state();
    verifyOpeningLateFixedSites(prepared.state, state, root / "opening_late_fixed_sites.txt");
    const auto government = std::ranges::find(state.companyWorld->companies, "Government", &SessionCompany::name);
    require(government != state.companyWorld->companies.end(), "Opening omitted Government");
    const auto *publicHost = state.findHost(government->publicHost);
    require(state.winningCodeMask == 0xfe13d259 && publicHost && publicHost->location == WorldPoint{183, 300} &&
                publicHost->address == "149.283.24.531",
            "Government Public Access did not match the Linux startup after a collision and water retry");
    const auto &computers = state.companyWorld->computers;
    const auto internal = std::ranges::find_if(computers, [&](const auto &computer) {
        return computer.company == government->name && computer.security.type == 2;
    });
    require(internal != computers.end() && internal->address == "218.840.757.377" &&
                state.findHost(internal->address)->location == WorldPoint{189, 81},
            "Government Internal Services did not match the Linux draws after Public Access");
    require(state.findHost("127.0.0.1")->location == WorldPoint{175, 94},
            "Opening did not publish the selected gateway location");
    require(GameDate(state.date).fields().month == 3 &&
                std::ranges::any_of(state.companyWorld->computers, [](const auto &computer) {
                    return computer.layout == ComputerLayout::FileServer;
                }), "Opening did not finish warm-up with generated delivery servers");
    const auto &publicServer = state.initializedWorld->roles.at(InitializedComputerRole::UplinkPublic);
    const auto &logs = state.findComputer(publicServer)->logs->entries();
    const auto openingDate = GameDate::fromFields({2010, 2, 24, 0, 0, 0})->seconds();
    const AccessLog localRoute{openingDate, "LOCAL", "PLAYER", 4, 0, {publicServer}};
    const auto &gatewayLogs = state.findComputer("127.0.0.1")->logs->entries();
    require(!gatewayLogs.empty() && gatewayLogs.front() == AccessLogPair{localRoute, localRoute},
            "The first save lost the opening route entry at localhost");
    const AccessLog connect{openingDate, "127.0.0.1", "PLAYER", 2, 0};
    const AccessLog disconnect{state.date, "127.0.0.1", "PLAYER", 3, 0};
    require(!logs.empty() && logs.front() == AccessLogPair{connect, connect},
            "The connected checkpoint did not record the opening connection");
    require(logs.back() == AccessLogPair{disconnect, disconnect} &&
                std::ranges::count(logs, AccessLogPair{disconnect, disconnect}) == 1 && !state.connected,
            "Checkpoint boot did not record one paired public-server disconnect");
    GameSession game;
    game.publish(opening, content);
    const auto saved = storage.load(profile, content);
    require(saved && saved->state.findHost("127.0.0.1")->location == WorldPoint{175, 94},
            "First save did not use the selected gateway location");
    require(saved->state.findComputer(publicServer)->logs->entries() == logs,
            "Reopening the first save changed the checkpoint boot logs");
    require(saved->state.companyWorld == state.companyWorld && saved->state.actorWorld == state.actorWorld,
            "Reopening the first save changed company or mailbox identities");
}
void verifyProvisionalGateway(const ContentSet &custom, const ContentSet &invalid,
                              const OnboardingProfile &profile, const CompanyWorldSource &source, const fs::path &root) {
    const auto home = root / "provisional-gateway";
    checkpoint(home, profile);
    const SessionStorage storage(home);
    const auto openingMask = source.mask();
    bool observed = false;
    const auto prepare = [&](const ContentSet &content) {
        return prepareLoadedSession(storage, content, profile, {}, [&](ScriptCancellation cancellation) {
            return createOpeningSession(content, profile, openingMask, SessionRandom(34872), std::move(cancellation));
        }, {}, &source, {}, [&](const SessionState &candidate) {
            observed = true;
            require(candidate.findHost("127.0.0.1")->location == WorldPoint{285, 74},
                    "Opening world did not see the selected provisional position");
        });
    };
    bool rejected = false;
    try {
        (void)prepare(invalid);
    } catch (const std::runtime_error &error) {
        if (std::string_view(error.what()).find("out-of-map coordinate") == std::string_view::npos) throw;
        rejected = true;
    }
    require(rejected && !observed && !storage.load(profile, custom),
            "Invalid provisional position reached world preparation or wrote a save");
    auto opening = prepare(custom);
    require(observed && opening.state()->findHost("127.0.0.1")->location == WorldPoint{175, 94} &&
                !storage.load(profile, custom),
            "Opening did not restore the chosen gateway position before publication");
    GameSession game;
    game.publish(opening, custom);
    const auto saved = storage.load(profile, custom);
    require(saved && saved->state.findHost("127.0.0.1")->location == WorldPoint{175, 94},
            "First save retained the provisional gateway position");
}

std::size_t historyCount(const SessionState &state) {
    std::size_t count = 0;
    for (const auto &bank : state.financial->banks)
        for (const auto &account : bank.accounts.entries())
            if (const auto *owned = std::get_if<OwnedFinancialAccount>(&account.value))
                for (const auto &pair : owned->logs.entries())
                    if (pair.original && pair.original->date < state.date) ++count;
    return count;
}
void verify(const SessionState &state, bool custom, bool initial, bool fixedSites = false) {
    require(state.financial && state.population && state.population->people.size() == 80 &&
                state.financial->people.size() == 80 && state.financial->banks.size() == (custom ? 2 : 8),
            "Opening omitted supported financial population");
    require(state.companyWorld->companies.size() == (custom ? 114u : 120u) + (fixedSites ? 3u : 0u) &&
                state.companyWorld->computers.size() >= (custom ? 232 : 252) && state.hosts.size() <= maxWorldHosts,
            "Opening lost company/computer cohort or exceeded the supported host bound");
    const auto *bank = state.findFinancialBank(state.account.bank);
    require(state.financial->playerAccounts == std::vector<FinancialAccountReference>{
                {state.account.bank, std::int32_t(state.account.number)}},
            "Opening omitted selected Player link preparation");
    require(bank && !bank->previousNumber() &&
                std::holds_alternative<CurrentFinancialAccount>(bank->find(state.account.number)->value) &&
                state.financialAccount({state.account.bank, std::int32_t(state.account.number)})->balance ==
                    state.account.balance,
            "Opening lost current account alias or inferred its cursor");
    for (const auto &person : state.financial->people) {
        require(person.accounts.size() == 1 && person.currentAccount == 0,
                "Default/custom person list differs");
        if (custom) {
            const auto &reference = person.accounts[0];
            const auto &owned = std::get<OwnedFinancialAccount>(state.findFinancialBank(reference.bank)->find(reference.number)->value);
            std::int64_t expectedBalance = 700;
            for (const auto &pair : owned.logs.entries()) {
                require(pair.original && pair.visible == pair.original && pair.original->date == state.date &&
                            (pair.original->type == 6 || pair.original->type == 7) && pair.original->data[1],
                        "Custom opening produced unexpected or historical account logs");
                if (pair.original->type == 7) {
                    const auto &text = *pair.original->data[1];
                    std::int32_t amount = 0;
                    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), amount);
                    require(parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size() && amount > 0,
                            "Generated receipt amount is not a positive signed integer");
                    expectedBalance += amount;
                }
            }
            require(state.findPerson(person.person)->ratings.credit == (initial ? 13 : 17) && reference.bank == "lua-opening-bank" &&
                        owned.balance == expectedBalance && owned.loan == 100,
                    "Custom financial preparation or generated receiver credits differ");
        }
    }
    if (!custom)
        require(initial ? historyCount(state) > 0 : historyCount(state) == 0,
                "Fresh history or non-backdated legacy policy differs");
}
void verifyFixedSites(const SessionState &state, bool custom) {
    const auto &world = *state.companyWorld;
    const auto &roles = state.initializedWorld->roles;
    const auto internic = std::ranges::find(world.computers, roles.at(InitializedComputerRole::InterNic),
                                           &SessionComputer::address);
    require(internic != world.computers.end() && world.computers.end() - internic > 10,
            "Opening is missing the fixed site cohort");
    const std::array<std::string_view, 10> addresses{
        "456.789.159.459", "284.345.42.283", "265.125.767.1", "849.23.459.24", "128.128.128.128",
        roles.at(InitializedComputerRole::UplinkPublic), roles.at(InitializedComputerRole::UplinkInternal),
        roles.at(InitializedComputerRole::UplinkTest), "128.185.0.2", roles.at(InitializedComputerRole::PlayerBank)
    };
    require(std::ranges::equal(std::span(internic + 1, addresses.size()), addresses, {}, &SessionComputer::address),
            "Fixed sites are out of native computer order");
    const auto &market = internic[1], &game = internic[2], &studio = internic[5];
    const auto accounts = market.accounts();
    require(market.company == "Government" && market.loginDifficulty == 120 &&
                market.security.speed == (custom ? 21 : 20) && market.security.action == 9 &&
                market.security.systems == std::vector<SecuritySystemState>{{1, 1, true, false}, {4, 1, true, false}} &&
                accounts.size() == 2 && accounts.back().name == "guest" && accounts.back().security == 10,
            "Stock Market lost its security, guest account or selected constructor");
    require(game.company == "Protovision" && game.passwordChallenge && game.passwordChallenge->difficulty == -1 &&
                std::ranges::find(world.companies, game.company, &SessionCompany::name) == world.companies.end() &&
                studio.passwordChallenge && studio.passwordChallenge->difficulty == 30,
            "Fixed password or unaffiliated computer state changed");
    for (const auto address : std::array{addresses[0], addresses[1], addresses[2], addresses[3], addresses[4], addresses[8]}) {
        const auto *host = state.findHost(address);
        require(host && host->targetable == false && host->listed == (address != studio.address),
                "Fixed site has wrong directory or mission visibility");
    }
    const auto &cohort = state.actorWorld->order;
    const std::array<std::string_view, 3> owners{"OCP", "Steve Jackson Games", "Introversion Software"};
    const std::array sizes{20, 3, 10};
    const std::array growth{10, 1, 50};
    require(cohort.size() >= 6 && std::get<MailboxActor>(cohort[0]).company == "Government" &&
                std::get<MailboxActor>(cohort[4]).company == "Uplink" && std::holds_alternative<PlayerActor>(cohort[5]),
            "Opening misplaced the Government, Uplink or Player actor");
    for (std::size_t index = 0; index < owners.size(); ++index) {
        const auto company = std::ranges::find(world.companies, owners[index], &SessionCompany::name);
        require(company != world.companies.end() && company->type == 2 && company->size == sizes[index] &&
                    company->growth == growth[index] && company->stock &&
                    company->stock->prices[company->stock->month] > 0,
                "Fixed company lost its birth facts or stock history");
        const auto &actor = cohort[index + 1];
        const auto facts = state.actorFacts(actor);
        require(std::get<MailboxActor>(actor).company == owners[index] && facts &&
                    facts->localHost == addresses[index + 2] && !company->mailboxTargetable,
                "Fixed mailbox lost its host, creation order or targetability");
    }
}
auto openingRecordComputers(const SessionState &state, bool socialFirst = false) {
    const auto &people = state.population->people;
    const auto &computers = state.companyWorld->computers;
    require(state.criminal && state.criminal->host && state.socialSecurity && state.socialSecurity->host &&
            state.population->academicHost, "Opening omitted a record database");
    const auto criminal = std::ranges::find(computers, *state.criminal->host, &SessionComputer::address);
    const auto social = std::ranges::find(computers, *state.socialSecurity->host, &SessionComputer::address);
    const auto academic = std::ranges::find(computers, *state.population->academicHost, &SessionComputer::address);
    const auto firstHome = std::ranges::find(computers, people.front().localHost, &SessionComputer::address);
    const auto firstDatabase = socialFirst ? social : criminal;
    const auto secondDatabase = socialFirst ? criminal : social;
    require(firstDatabase < secondDatabase && secondDatabase < academic && academic < firstHome && firstHome != computers.end(),
            "Opening put record databases after a person or in the wrong order");
    return std::array{criminal, social, academic};
}

void verifyOpeningRecords(const SessionState &state, bool fixedServicesFirst, bool customEarly) {
    const auto [criminal, social, academic] = openingRecordComputers(state);
    const auto &people = state.population->people;
    const auto &computers = state.companyWorld->computers;
    const auto &companies = state.companyWorld->companies;
    const auto ordinary = std::ranges::find_if(companies, [](const auto &company) {
        return company.type == 2 && !company.publicHost.empty();
    });
    const auto government = std::ranges::find(companies, "Government", &SessionCompany::name);
    require(ordinary != companies.end() && government != companies.end() &&
                (government < ordinary) == fixedServicesFirst, "Opening put Government on the wrong side of ordinary companies");
    const auto governmentPublic = std::ranges::find(computers, government->publicHost, &SessionComputer::address);
    require(governmentPublic < criminal && criminal - governmentPublic == (fixedServicesFirst ? 4 : 2) &&
                governmentPublic->company == government->name && governmentPublic->security.type == 1 &&
                governmentPublic[1].company == government->name && governmentPublic[1].security.type == 2 &&
                government->mailbox == "internal@Government.net" && !government->mailboxTargetable && government->stock,
            "Government service order or mailbox differs");
    if (fixedServicesFirst) {
        const auto &internal = governmentPublic[1], &mainframe = governmentPublic[2], &lan = governmentPublic[3];
        const auto &files = state.findHost(internal.address)->files;
        require(files && !files->entries().empty() && internal.logs && !*state.findHost(internal.address)->targetable &&
                    mainframe.company == government->name && mainframe.security.type == 4 && mainframe.highSecurity &&
                    !*state.findHost(mainframe.address)->targetable && lan.company == government->name &&
                    lan.security.type == 0x40 && lan.lanTopology && lan.logs && state.findHost(lan.address)->files,
                "Opening omitted selected Government facilities or their contents");
        const auto &stock = *government->stock;
        require(stock.month == GameDate(state.date).fields().month - 1 && stock.prices[stock.month] > 0 &&
                    (!customEarly || stock.prices[stock.month] == 501),
                "Opening omitted selected Government stock initialization");
    } else {
        require(std::ranges::all_of(government->stock->prices, [](auto price) { return price == 0; }),
                "Opening invoked a stock factory in the older company-first path");
    }
    const auto ordinaryHost = std::ranges::find(computers, ordinary->publicHost, &SessionComputer::address);
    require(ordinaryHost != computers.end() && (academic < ordinaryHost) == fixedServicesFirst && state.initializedWorld,
            "Opening put the academic database on the wrong side of ordinary companies or omitted fixed roles");
    for (const auto &[role, address] : state.initializedWorld->roles) {
        const auto service = std::ranges::find(computers, address, &SessionComputer::address);
        require(service != computers.end() && (service < ordinaryHost) == fixedServicesFirst,
                "Opening put a fixed service on the wrong side of ordinary companies");
    }
    const auto recordDraw = [](const DataRecord &row) {
        const auto *text = row.field("Draw");
        require(text != nullptr, "Selected person record omitted its draw");
        std::int32_t result = 0;
        const auto parsed = std::from_chars(text->data(), text->data() + text->size(), result);
        require(parsed.ec == std::errc{} && parsed.ptr == text->data() + text->size(), "Invalid recorded draw");
        return result;
    };
    for (const auto &person : people) {
        const auto *socialRow = social->records.first("Name", person.name);
        const auto *criminalRow = criminal->records.first("Name", person.name);
        const auto *academicRow = academic->records.first("Name", person.name);
        require(socialRow && criminalRow && academicRow, "Opening omitted a person record");
        if (customEarly) {
            // Undo the output multiplier modulo 2^32 to recover the state after the social draw.
            const auto output = std::uint32_t(std::int64_t(recordDraw(*socialRow)) - INT32_MIN);
            SessionRandom random(output * 0x099c23abu);
            require(random.draw(INT32_MIN, INT32_MAX) == recordDraw(*criminalRow) &&
                    random.draw(INT32_MIN, INT32_MAX) == recordDraw(*academicRow),
                    "Selected record draws were not consecutive in social, criminal, academic order");
        }
    }
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    IcuData icu(data);
    const auto defaults = ContentSet::load({base}, &icu);
    const OnboardingProfile profile{{"Agent", "financial-opening-private-key"},
                                    {3, true},
                                    OnboardingProfile::Stage::GatewayConnected,
                                    captureOnboardingIdentity(defaults)};
    const auto selected = [&](std::string_view name) {
        return name == "default" ? defaults : ContentSet::load({base, root / name}, &icu);
    };
    const CompanyWorldSource source{mask, [&](std::string_view key) {
                                        std::ifstream file(root / key, std::ios::binary);
                                        require(bool(file), "Missing financial opening resource");
                                        return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(file),
                                                                         {});
                                    }};
    const CompanyWorldSource forbidden{
        []() -> Image { throw std::runtime_error("Known opening read a map"); },
        [](auto) -> std::vector<std::uint8_t> { throw std::runtime_error("Known opening read a resource"); }};
    if (restart) {
        const auto changed = selected("module-error");
        for (const auto name : {"default", "custom", "custom-early", "empty", "legacy-default", "legacy-custom",
                                "live-transfer", "legacy-admin", "repaired-admin", "custom-repair"}) {
            stage = std::string(name) + ": restart";
            const SessionStorage storage(root / (std::string("saved-") + name));
            const auto stored = storage.load(profile, changed);
            require(stored && stored->state.financial, "Saved opening lost financial facts");
            auto opening = prepareSession(storage, changed, profile, {}, {}, &forbidden);
            require(encodeSessionRecord(*opening.state(), changed) == stored->record,
                    "Changed/erroring provider altered a known opening");
            GameSession game;
            game.publish(opening, changed);
            require(!game.state()->connected && !game.remoteIdentity() && game.tasks()->snapshot().empty() &&
                        storage.load(profile, changed)->record == stored->record,
                    "Fresh opening restored transient authority or rewrote storage");
        }
        std::cout << "Known populated/empty financial openings retained exact records under an erroring "
                     "replacement\n";
        return;
    }
    stage = "ordered fixed locations";
    verifyOrderedLocations(defaults, selected("ordered"), profile, root / "ordered_fixed_locations.txt");
    stage = "opening gateway placement";
    verifyOpeningGatewayPlacement(defaults, selected("combined-opening-companies"),
                                  {selected("opening-without-gateway"), selected("opening-without-social-db")},
                                  profile, source, root);
    stage = "selected database sequence";
    const auto socialFirst = selected("social-db-first");
    const auto databaseOpening = createOpeningSession(socialFirst, profile, source.mask(), SessionRandom(34872), {});
    const auto world = prepareOpeningWorld(socialFirst, databaseOpening.state, source, WorldOpeningMode::Warmup);
    (void)openingRecordComputers(world.state, true);
    verifyProvisionalGateway(selected("opening-localhost-custom"), selected("opening-localhost-invalid"),
                            profile, source, root);
    stage = "Player registration";
    verifyRegistration(defaults, selected("shared-names"), selected("registration"), selected("registration-error"),
                       selected("registration-record-budget"), profile, source, root);
    auto seed = createSession(defaults, profile, mask(), SessionRandom(12345), {},
                              SessionCreationFacts::PendingWorld);
    const auto original = seed;
    for (const auto name : {"default", "custom", "custom-early", "empty"}) {
        stage = std::string(name) + ": new preparation";
        const auto rules = selected(name);
        const auto home = root / (std::string("saved-") + name);
        checkpoint(home, profile);
        const SessionStorage storage(home);
        auto opening = prepareSession(storage, rules, profile, [&](auto) { return seed; }, {}, &source);
        require(seed.sameWorld(original) && seed.generation == 0 && !fs::exists(home / "Agent.state0"),
                "Preparation mutated its factory value or saved implicitly");
        const auto &prepared = *opening.state();
        require(std::ranges::all_of(prepared.companyWorld->companies, [](const auto &c) { return c.administrator.has_value(); }),
                "Opening omitted company administrator preparation");
        if (std::string_view(name) == "custom")
            require(std::ranges::all_of(prepared.companyWorld->companies, [](const auto &c) { return c.administrator == "Lua administrator"; }),
                    "Opening ignored selected administrator provider");
        require(prepared.account == seed.account && prepared.profile == seed.profile,
                "Financial opening changed current player money or identity");
        verifyOpeningRecords(prepared, std::string_view(name) != "custom", std::string_view(name) == "custom-early");
        const bool gatewayFirst = std::string_view(name) == "default" || std::string_view(name) == "custom-early";
        const auto &computers = prepared.companyWorld->computers;
        const auto &companies = prepared.companyWorld->companies;
        const auto *gateway = prepared.findComputer("127.0.0.1");
        require(gateway && prepared.initializedWorld->role(gateway->address) == InitializedComputerRole::Gateway &&
                    (gateway == &computers.front()) == gatewayFirst &&
                    (companies.front().name == "Player") == gatewayFirst &&
                    gateway->security.speed == (std::string_view(name) == "custom-early" ? 11 : 0),
                "Opening misplaced the local gateway or lost its selected provider");
        if (std::string_view(name) == "default" || std::string_view(name) == "custom-early")
            verifyFixedSites(prepared, std::string_view(name) == "custom-early");
        if (std::string_view(name) == "empty")
            require(prepared.financial && prepared.financial->banks.empty() &&
                        prepared.financial->people.empty() && !prepared.financial->playerAccounts,
                    "Selected empty financial provider was ignored");
        else {
            verify(prepared, std::string_view(name) != "default", true,
                   std::string_view(name) == "default" || std::string_view(name) == "custom-early");
            const auto firstBankCompany = std::ranges::find(companies, 3, &SessionCompany::type);
            const auto firstPerson = std::ranges::find(companies, prepared.population->people.front().name, &SessionCompany::name);
            require(firstBankCompany != companies.end() && firstPerson != companies.end() &&
                        (firstBankCompany < firstPerson) == (std::string_view(name) != "custom"),
                    "Opening placed bank companies on the wrong side of population generation");
        }
        require(prepared.missionBoard && prepared.worldSchedule && prepared.worldSchedule->events.size() > 0,
                "Financial phase prevented initial offers or recurring schedule preparation");
        if (std::string_view(name) == "default") {
            const auto &events = prepared.worldSchedule->events;
            const auto growth = std::ranges::find_if(events, [](const auto &event) {
                return isStatelessPackEvent(event, "hacker-elite", "company-growth");
            });
            const auto recent = std::ranges::find_if(events, [](const auto &event) {
                return isStatelessPackEvent(event, "hacker-elite", "recent-hack-check");
            });
            const auto fee = std::ranges::find_if(events, [](const auto &event) {
                return isStatelessPackEvent(event, "hacker-elite", "membership-fee");
            });
            require(growth == events.begin() && growth->date == prepared.date &&
                        std::ranges::all_of(prepared.companyWorld->companies, [](const auto &company) {
                            return company.stock.has_value();
                        }), "Default opening did not capture stocks and queue growth first");
            require(recent != events.end() && fee != events.end() && recent->date == fee->date && recent < fee,
                    "Default opening did not stage the monthly fee after the recent-hack check");
        }
        GameSession game;
        stage = std::string(name) + ": new publication";
        if (std::string_view(name) == "default") {
            const auto captured = prepared;
            fs::create_directory(home / "Agent.state0");
            bool failed = false;
            try {
                game.publish(opening, rules);
            } catch (const SessionStorageError &e) {
                failed = e.code() == SessionStorageCode::NotRegular;
            }
            require(failed && !game.state() && opening.state() && opening.state()->sameWorld(captured) &&
                        opening.state()->generation == 0,
                    "Failed first save consumed or changed the complete financial candidate");
            fs::remove(home / "Agent.state0");
        }
        game.publish(opening, rules);
        require(game.state()->generation == 1 && storage.load(profile, rules)->state.sameWorld(*game.state()),
                "First save did not retain the complete financial world");
    }
    stage = "legacy administrators: captured financial world";
    const auto full = SessionStorage(root / "saved-default").load(profile, defaults);
    require(full.has_value(), "Missing complete default world");
    auto missingAdmins = full->state;
    for (auto &company : missingAdmins.companyWorld->companies) company.administrator.reset();
    const auto adminHome = root / "saved-legacy-admin"; checkpoint(adminHome, profile);
    const SessionStorage adminStorage(adminHome); missingAdmins.generation = 0;
    adminStorage.save(missingAdmins, defaults); const auto adminBefore = adminStorage.load(profile, defaults)->record;
    auto adminOpening = prepareSession(adminStorage, defaults, profile, {}, {}, &forbidden);
    require(adminOpening.state()->population == missingAdmins.population && adminOpening.state()->financial == missingAdmins.financial &&
            adminOpening.state()->randomSeed != missingAdmins.randomSeed &&
            std::ranges::all_of(adminOpening.state()->companyWorld->companies, [](const auto &c) { return c.administrator.has_value(); }) &&
            adminStorage.load(profile, defaults)->record == adminBefore,
            "Missing-administrator restore regenerated owners, skipped selection or wrote files");
    GameSession adminGame; adminGame.publish(adminOpening, defaults);
    require(adminStorage.load(profile, defaults)->record == adminBefore, "Administrator restore saved implicitly");
    adminGame.save(adminStorage, defaults);
    stage = "legacy administrators: invalid captured owner";
    auto invalidAdmins = full->state;
    const auto &invalidOwner = invalidAdmins.population->people.front();
    std::ranges::find(invalidAdmins.npcWorld->people, invalidOwner.id, &SessionNpcPerson::person)->status = 1;
    for (std::size_t i : {std::size_t(0), std::size_t(1), invalidAdmins.companyWorld->companies.size() - 1})
        invalidAdmins.companyWorld->companies[i].administrator = invalidOwner.name;
    for (const auto name : {"repaired-admin", "custom-repair"}) {
        const auto rules = std::string_view(name) == "custom-repair" ? selected(name) : defaults;
        const auto repairHome = root / (std::string("saved-") + name); checkpoint(repairHome, profile);
        const SessionStorage repairStorage(repairHome); auto saved = invalidAdmins; saved.generation = 0;
        repairStorage.save(saved, rules); const auto original = repairStorage.load(profile, rules)->record;
        auto repairedOpening = prepareSession(repairStorage, rules, profile, {}, {}, &forbidden);
        const auto &repaired = *repairedOpening.state();
        require(repaired.population == saved.population && repaired.financial == saved.financial &&
                    repaired.npcWorld == saved.npcWorld && repaired.actorWorld == saved.actorWorld &&
                    repaired.account == saved.account && repairStorage.load(profile, rules)->record == original,
                    "Administrator repair changed owners/status or wrote inspected storage");
        if (std::string_view(name) == "custom-repair") {
            for (std::size_t i = 0; i < repaired.companyWorld->companies.size(); ++i)
                require(repaired.companyWorld->companies[i].administrator == "Lua repair " + std::to_string(i),
                        "Restored opening ignored selected repair policy");
            require(repaired.randomSeed == saved.randomSeed, "Custom repair fell back to native selection");
        } else {
            require(repaired.randomSeed != saved.randomSeed &&
                    std::ranges::none_of(repaired.companyWorld->companies, [&](const auto &c) { return c.administrator == invalidOwner.name; }),
                    "Restored opening retained invalid administrators or skipped native draws");
        }
        GameSession repairedGame; repairedGame.publish(repairedOpening, rules);
        require(repairStorage.load(profile, rules)->record == original, "Repair publication saved implicitly");
        repairedGame.save(repairStorage, rules);
    }
    stage = "repair trigger and failure";
    const auto repairError = selected("repair-error");
    const auto newHome = root / "created-no-repair"; checkpoint(newHome, profile);
    auto authored = invalidAdmins; authored.generation = 0;
    int creations = 0;
    auto noRepair = prepareSession(SessionStorage(newHome), repairError, profile, [&](auto) { ++creations; return authored; }, {}, &forbidden);
    require(creations == 1 && noRepair.state()->npcWorld == authored.npcWorld &&
                noRepair.state()->companyWorld == authored.companyWorld && !fs::exists(newHome / "Agent.state0"),
                "New-world opening invoked load repair or published state");
    const SessionStorage failedRepairStorage(root / "saved-repaired-admin");
    const auto inspected = failedRepairStorage.load(profile, repairError);
    require(inspected.has_value(), "Slot inspection activated a repair provider");
    const auto liveBefore = encodeSessionRecord(*adminGame.state(), defaults); const auto *active = adminGame.state();
    bool repairFailed = false;
    try { prepareSession(failedRepairStorage, repairError, profile, {}, {}, &forbidden); }
    catch (const std::exception &e) {
        require(std::string_view(e.what()).find("financial-opening-private-marker") == std::string_view::npos,
                "Repair failure exposed private provider text");
        repairFailed = true;
    }
    require(repairFailed && failedRepairStorage.load(profile, repairError)->record == inspected->record &&
                adminGame.state() == active && encodeSessionRecord(*adminGame.state(), defaults) == liveBefore,
                "Failed restored repair changed accepted storage or a live session");
    stage = "legacy: captured world";
    auto legacy = prepareCompanyWorld(defaults, seed, source);
    legacy = preparePopulation(defaults, legacy, source);
    legacy = prepareSocialSecurity(defaults, legacy, source);
    legacy = prepareInitializedComputers(defaults, legacy, source.read, false);
    legacy = prepareCriminalWorld(defaults, legacy, source);
    legacy.date = GameDate::fromFields({2010, 4, 1, 0, 0, 0})->seconds();
    require(!legacy.financial, "Legacy fixture already prepared financial facts");
    for (const auto name : {"default", "custom"}) {
        stage = std::string(name) + ": legacy preparation";
        const auto rules = selected(name);
        const auto home = root / (std::string("saved-legacy-") + name);
        checkpoint(home, profile);
        const SessionStorage storage(home);
        auto saved = legacy;
        storage.save(saved, rules);
        const auto stored = storage.load(profile, rules)->record;
        auto opening = prepareSession(storage, rules, profile, {}, {}, &source);
        verify(*opening.state(), std::string_view(name) == "custom", false);
        auto people = opening.state()->population;
        for (auto &person : people->people) person.ratings.credit = legacy.findPerson(person.id)->ratings.credit;
        require(opening.state()->account == legacy.account &&
                    opening.state()->initializedWorld == legacy.initializedWorld &&
                    people == legacy.population &&
                    opening.state()->criminal == legacy.criminal &&
                    storage.load(profile, rules)->record == stored,
                "Legacy preparation changed known owners or wrote storage");
        GameSession game;
        game.publish(opening, rules);
        require(storage.load(profile, rules)->record == stored, "Legacy publication saved implicitly");
        game.save(storage, rules);
    }
    stage = "live financial publication";
    const auto liveRules = ContentSet::load({base, root / "custom", root / "live-transfer"}, &icu);
    const auto liveHome = root / "saved-live-transfer";
    checkpoint(liveHome, profile);
    const SessionStorage liveStorage(liveHome);
    GameSession liveGame;
    auto liveOpening = prepareSession(liveStorage, liveRules, profile, [&](auto) { return seed; }, {}, &source);
    liveGame.publish(liveOpening, liveRules);
    auto &liveState = *liveGame.state();
    liveState.bootComplete = true;
    const auto next = std::ranges::find_if(liveState.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration));
    require(next != liveState.worldSchedule->events.end(), "Live financial fixture lacks its generation deadline");
    liveState.date = std::max(liveState.worldNextUpdate, next->date) + 1;
    const auto accepted = encodeSessionRecord(liveState, liveRules);
    const auto money = liveState.account;
    auto prepared = liveGame.prepareWorldUpdate();
    auto stale = liveGame.prepareWorldUpdate();
    require(encodeSessionRecord(liveState, liveRules) == accepted &&
                prepared.state().financialAccount({"lua-opening-bank", 100})->balance == 1200 &&
                prepared.state().financialAccount({"lua-opening-bank", 101})->balance == 1200 &&
                prepared.state().missionBoard->offers.size() == 1 &&
                prepared.state().missionBoard->offers.front().mission.financialQuery->mode == FinancialQueryMode::TraceTransfer &&
                prepared.state().randomSeed != liveState.randomSeed && prepared.state().account == money,
            "Live preparation published early or lost credit, settlement, typed offer or RNG");
    const auto published = encodeSessionRecord(prepared.state(), liveRules);
    liveGame.commitSecurity(prepared);
    require(encodeSessionRecord(liveState, liveRules) == published,
            "World publication omitted prepared financial money/log values");
    bool rejected = false;
    try { liveGame.commitSecurity(stale); } catch (const std::logic_error &) { rejected = true; }
    require(rejected && encodeSessionRecord(liveState, liveRules) == published,
            "Stale world publication duplicated a financial settlement");
    liveGame.save(liveStorage, liveRules);
    require(liveStorage.load(profile, liveRules)->state.sameWorld(liveState), "Live financial result did not persist");
    for (const auto name : {"budget", "failure"}) {
        stage = std::string("live financial ")+name;
        const auto bad = ContentSet::load({base, root / "custom", root / "live-transfer", root / (std::string("transfer-")+name)}, &icu);
        GameSession failedGame;
        auto known = prepareSession(liveStorage, bad, profile, {}, {}, &forbidden);
        failedGame.publish(known, bad);
        auto &state = *failedGame.state();
        state.bootComplete = true;
        const auto generation = std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration));
        state.date = std::max(state.worldNextUpdate, generation->date) + 1;
        const auto before = encodeSessionRecord(state, bad);
        const auto stored = liveStorage.load(profile, bad)->record;
        bool typed = false;
        try { failedGame.prepareWorldUpdate(); }
        catch (const ScriptError &error) {
            typed = error.reason == (std::string_view(name) == "budget" ? ScriptFailure::Instructions : ScriptFailure::Runtime) &&
                    std::string_view(error.what()).find("financial-opening-private-marker") == std::string_view::npos;
        }
        require(typed && encodeSessionRecord(state, bad) == before && liveStorage.load(profile, bad)->record == stored,
                "Scheduled financial failure lost its safe category or leaked state/storage effects");
    }
    for (const auto name : {"late-error", "early-record-error", "admin-error"}) {
        stage = std::string("failed opening: ") + name;
        const auto failing = selected(name); const auto home = root / (std::string("failed-") + name);
        const auto &input = std::string_view(name) == "early-record-error" ? seed : legacy;
        checkpoint(home, profile); const auto before = input; bool failed = false;
        try {
            prepareSession(SessionStorage(home), failing, profile, [&](auto) { return input; }, {}, &source);
        } catch (const std::exception &e) {
            require(std::string_view(e.what()).find("financial-opening-private-marker") == std::string_view::npos,
                    "Private provider payload escaped");
            failed = true;
        }
        require(failed && input.sameWorld(before) && input.generation == 0 &&
                    !fs::exists(home / "Agent.state0") && !fs::exists(home / "Agent.state1"),
                "Failed opening published partial state, RNG or storage");
    }
    std::cout
        << "Full default/custom financial opening, legacy policy, first-save retry and rollback passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            return 2;
        Debug::configure({1, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Scripts)});
        run(argv[1], argv[2], argv[3], std::string_view(argv[4]) == "restart");
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Financial opening " << stage << ": " << e.what() << '\n';
        return 1;
    }
}
