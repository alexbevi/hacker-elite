// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/company_world.h"
#include "game/company_stock.h"
#include "game/game_date.h"
#include "game/access_log_rule.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/resources.h"
#include "resources/detail.h"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <numeric>
#include <set>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected company-world rejection");
}
Image mask() { return {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; }
std::vector<std::uint8_t> bytes(const std::string &value) { return {value.begin(), value.end()}; }
void checkpoint(const fs::path &root, OnboardingProfile profile) {
    fs::create_directory(root);
    profile.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(root);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
            "Could not create connected world checkpoint");
}
void checkStock(const ContentSet &content, const fs::path &source) {
    nlohmann::json cases;
    std::ifstream(source) >> cases;
    for (const auto &test : cases) {
        const auto month = test.at("month").get<int>();
        const auto date = GameDate::fromFields({2010, month, 1, 1, 1, 1})->seconds();
        SessionCompany company{"Fixture Stock", "", "", 2, test.at("size").get<std::int32_t>(),
                               test.at("growth").get<std::int32_t>(), 0};
        if (!test.at("previous").is_null())
            company.stock = CompanyStockHistory{test.at("previous").get<std::array<std::int32_t, 12>>(), 2};
        SessionRandom random(test.at("seed").get<std::uint32_t>());
        growCompanyStock(content, "hacker-elite:world.company-stock", company, date,
                         test.at("days").get<std::int32_t>(), random);
        require(company.stock && company.stock->month == month - 1 &&
                    company.stock->prices == test.at("prices").get<std::array<std::int32_t, 12>>() &&
                    company.size == test.at("size_after") && random.state() == test.at("after").get<std::uint32_t>(),
                "Native company stock, growth arithmetic or draw order differs");
    }
}
std::size_t expectedTerminals(const SessionCompanyWorld &world) {
    return std::accumulate(world.companies.begin(), world.companies.end(), std::size_t{0},
        [](auto count, const auto &company) { return count + company.size / 20; });
}
std::string prefixes(std::string_view prefix) {
    std::string result;
    for (int i = 0; i < 64; ++i) result += std::string(prefix) + std::to_string(i) + "\n";
    return result + "DiscardedFinalToken\n";
}
void retail(const fs::path &dataPath, const fs::path &base, const fs::path &dataset, ResourceVariant variant) {
    IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    Resources resources;
    resources.load(dataset, variant);
    const auto map = loadSessionMask(content, resources, false);
    const CompanyWorldSource source{[&] { return map; }, [&](std::string_view key) { return resources.read(key); }};
    const OnboardingProfile profile{{"Agent", "retail-fixture-key"}, {0, false},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    const auto state = createSession(content, profile, map, SessionRandom(12345));
    const auto generated = prepareCompanyWorld(content, state, source);
    const auto terminals = expectedTerminals(*generated.companyWorld);
    require(generated.companyWorld->companies.size() == 30 && generated.companyWorld->computers.size() == 120 + terminals,
            "Mounted retail resources did not produce the supported population");
    std::cout << "Mounted retail resources produced 30 companies, 120 main computers and " << terminals << " access terminals\n";
}
void run(const fs::path &dataPath, const fs::path &base, const fs::path &example, const fs::path &root, bool restart) {
    IcuData data(dataPath);
    // The company-only cohort has no person record roles for native factory fallback.
    const auto content = ContentSet::load({base, root / "closed-admin"}, &data),
               custom = ContentSet::load({base, root / "closed-admin", example}, &data);
    OnboardingProfile profile{{"Agent", "company-private-key"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    SessionStorage storage(root / "state");
    if (restart) {
        const auto saved = storage.load(profile, custom);
        require(saved && saved->state.companyWorld && saved->state.companyWorld->companies.size() == 30,
                "Saved generated companies disappeared in a fresh process");
        const CompanyWorldSource unavailable{
            []() -> Image { throw std::runtime_error("Known world read the map"); },
            [](std::string_view) -> std::vector<std::uint8_t> { throw std::runtime_error("Known world read a name pool"); }};
        auto opening = prepareSession(storage, custom, profile, {}, {}, &unavailable);
        require(opening.state()->companyWorld == saved->state.companyWorld &&
                    opening.state()->randomSeed == saved->state.randomSeed,
                "A new provider regenerated known company facts or RNG");
        GameSession game;
        game.publish(opening, custom);
        std::cout << "Fresh process retained company identities/RNG without resource access or writes\n";
        return;
    }
    Resources placementResources;
    placementResources.load(root / "placement-mask", ResourceVariant::MacOS);
    const auto placement = loadSessionMask(content, placementResources, false);
    require(placement.width == 594 && placement.height == 315 &&
                placement.rgba[271 * 594 * 4] == 1 && placement.rgba[43 * 594 * 4] == 0,
            "Placement mask lost the bottom-up scaling boundary or top-left coordinates");
    const auto defcon = loadSessionMask(content, placementResources, true);
    require(defcon.width == 594 && defcon.height == 315 && defcon.rgba.front() == 9 && defcon.rgba.back() == 255,
            "Defcon placement mask did not read and scale the archived resource");
    auto legacy = createSession(content, profile, mask(), SessionRandom(12345));
    // Keep the company-only fixture independent of initialized-computer resources.
    legacy.initializedWorld.emplace();
    legacy.population.emplace();
    legacy.socialSecurity.emplace();
    legacy.generation = 1;
    legacy.randomSeed = 12345;
    const auto original = encodeSessionRecord(legacy, content);
    std::vector<std::string> reads;
    int masks = 0;
    const CompanyWorldSource source{
        [&] { ++masks; return mask(); },
        [&](std::string_view key) {
            reads.emplace_back(key);
            if (key == "data/companya.txt") return bytes(prefixes("Prefix"));
            if (key == "data/companyb.txt") return bytes("Research\tSystems\r\nFinalToken\n");
            if (key == "data/custom-a.txt") return bytes(prefixes("Custom"));
            if (key == "data/custom-b.txt") return bytes("Laboratories\nFinalToken\n");
            if (key == "data/wordlist.txt") return bytes("private1\nprivate2\n");
            if (key == "data/large.txt") return std::vector<std::uint8_t>(65537, 'X');
            throw std::runtime_error("Unexpected resource key");
        }};
    const auto generated = prepareCompanyWorld(content, legacy, source);
    const auto dialUps = std::ranges::count_if(generated.hosts, [](const auto &host) { return host.lanDialUp.has_value(); });
    const auto terminals = expectedTerminals(*generated.companyWorld);
    require(generated.companyWorld && generated.companyWorld->companies.size() == 30 &&
                generated.companyWorld->computers.size() == 120 + terminals &&
                generated.hosts.size() == legacy.hosts.size() + 120 + terminals + dialUps &&
                generated.randomSeed != legacy.randomSeed && masks == 1 && reads.size() == 3 &&
                encodeSessionRecord(legacy, content) == original,
            "Default generation omitted population/RNG, repeated resource reads or mutated its caller");
    const auto selectedMask = ContentSet::load({base, root / "closed-admin", root / "selected-mask"}, &data);
    const auto missingMask = ContentSet::load({base, root / "closed-admin", root / "missing-mask"}, &data);
    const auto prepareWithMask = [&](const ContentSet &rules) {
        const CompanyWorldSource selectedSource{
            [&] { return loadSessionMask(rules, placementResources, legacy.profile.gateway.defcon); },
            source.read};
        return prepareCompanyWorld(rules, legacy, selectedSource);
    };
    const auto placed = prepareWithMask(selectedMask);
    rejects([&] { (void)prepareWithMask(missingMask); });
    require(encodeSessionRecord(legacy, content) == original, "Placement changed the input world");
    const auto script = Detail::readFile(root / "world_placement.lua", maxScriptSourceBytes);
    using enum ScriptKind;
    ScriptProgram placementCheck(std::string(script.begin(), script.end()), "world_placement.lua", {
        {"computer_count", {}, Integer, [&](auto) -> ScriptValue {
            return std::int64_t(placed.companyWorld->computers.size());
        }},
        {"computer_x", {Integer}, Integer, [&](auto args) -> ScriptValue {
            const auto &computer = placed.companyWorld->computers.at(std::get<std::int64_t>(args[0]));
            const auto *host = placed.findHost(computer.address);
            require(host, "Placed computer has no world location");
            return std::int64_t(host->location.x);
        }},
    });
    (void)placementCheck.invoke("check");
    const auto saved = encodeSessionRecord(generated, content);
    checkStock(content, root / "stock.json");
    const auto month = GameDate(generated.date).fields().month - 1;
    require(std::ranges::all_of(generated.companyWorld->companies, [&](const auto &company) {
                return company.stock && company.stock->month == month && company.stock->prices[month] >= 1;
            }), "Ordinary births omitted current stock prices");
    require(decodeSessionRecord(saved, profile, content).companyWorld == generated.companyWorld &&
                generated.date == legacy.date && generated.missions == legacy.missions && generated.links == legacy.links &&
                generated.mail == legacy.mail && generated.loanInterestNext == legacy.loanInterestNext &&
                generated.missionBoard == legacy.missionBoard,
            "Company generation changed unrelated state or did not persist");
    std::set<std::string> used;
    const auto &computers = generated.companyWorld->computers;
    std::size_t offset = 0;
    for (const auto &company : generated.companyWorld->companies) {
        require(computers[offset].company == company.name && computers[offset].security.type == 1 &&
                    computers[offset + 1].company == company.name && computers[offset + 1].security.type == 2 &&
                    computers[offset + 2].company == company.name && computers[offset + 2].security.type == 4 &&
                    computers[offset + 3].company == company.name && computers[offset + 3].security.type == 0x40,
                "Each company must generate public and internal services, mainframe and LAN in order");
        offset += 4;
        for (int terminal = 0; terminal < company.size / 20; ++terminal, ++offset)
            require(computers[offset].company == company.name && computers[offset].layout == ComputerLayout::AccessTerminal,
                    "Access terminals must follow the corresponding LAN");
        require(company.name.starts_with("Prefix") && company.name.find("FinalToken") == company.name.npos &&
                    used.emplace(company.name.substr(0, company.name.find(' '))).second &&
                    company.size >= 0 && company.size <= 40 && company.growth >= -10 && company.growth <= 30 &&
                    company.alignment >= -50 && company.alignment <= 50 && company.type == 2 && !company.mailboxTargetable,
                "Default name consumption, bounds or company facts differ");
    }
    for (const auto &computer : generated.companyWorld->computers) {
        const auto *host = generated.findHost(computer.address);
        const bool lan = computer.security.type == 0x40;
        const bool mainframe = computer.security.type == 4;
        const bool terminal = computer.layout == ComputerLayout::AccessTerminal;
        require(host && host->targetable == !terminal && host->listed == !(lan || mainframe) && host->display == 1 &&
                    computer.running && computer.externallyOpen == !mainframe && computer.revelationVersion == 0.0f &&
                    formatSessionText(content, "en", host->name) == computer.name &&
                    formatSessionText(content, "en", host->owner) == computer.company,
                "Generated names depend on captions or failed catalog presentation");
        if (lan) require(computer.layout == ComputerLayout::LanRouter && computer.lanTopology && computer.logs && host->files,
                         "Starting LAN omitted its topology, logs or files");
        if (mainframe) require(computer.highSecurity == std::vector<SessionSecurityChallenge>{
                                  {SecurityChallengeKind::Password, 10}, {SecurityChallengeKind::Voice, 10}} &&
                                  computer.logs && host->files && computer.accounts().size() == 1,
                              "Starting mainframe omitted its access requirements, logs, files or account");
        if (terminal) require(computer.security == SecurityComputer{0, 20, 1, {}} && computer.logs &&
                                  computer.logs->entries().empty() && !host->files && computer.accounts().empty(),
                              "Access terminal has incorrect constructor fields");
        if (computer.security.type == 2) {
            const auto &owner = *std::ranges::find(generated.companyWorld->companies, computer.company, &SessionCompany::name);
            require(computer.accounts().size() == 1 && computer.accounts()[0].name == "admin" && computer.accounts()[0].security == 1 &&
                        host->files && host->files->entries().empty() && host->files->memory().size() >= 60 &&
                        host->files->memory().size() <= 140 && computer.loginDifficulty >= 38 && computer.loginDifficulty <= 51 &&
                        computer.security.action == (owner.size < 5 ? 3 : owner.size < 12 ? 5 : 9),
                    "Native internal-host credentials, difficulty, capacity or action differ");
            std::vector<SecuritySystemState> systems;
            for (const auto &[threshold, type] : std::array{std::pair{1,4}, std::pair{8,1}, std::pair{10,2}})
                if (owner.size > threshold) systems.push_back({type, std::clamp((owner.size - threshold) / 3, 1, 5), true, false});
            require(computer.security.systems == systems, "Native security thresholds/order differ");
        }
    }
    const auto variant = [&](const char *name) { return ContentSet::load({base, root / name}, &data); };
    for (const auto size : {19, 20, 39, 40}) {
        const auto name = "terminal-" + std::to_string(size);
        const auto result = prepareCompanyWorld(variant(name.c_str()), legacy, source);
        require(result.companyWorld->computers.size() == std::size_t(2 + size / 20), "Access terminal size boundary differs");
        if (size == 40) {
            const auto &a = result.companyWorld->computers[2], &b = result.companyWorld->computers[3];
            require(a.layout == ComputerLayout::AccessTerminal && b.layout == a.layout && a.name == b.name &&
                        a.address != b.address && decodeSessionRecord(encodeSessionRecord(result, content), profile, content).sameWorld(result),
                    "Same-name access terminals lost their separate saved addresses");
        }
    }
    nlohmann::json vectors;
    std::ifstream(root / "vectors.json") >> vectors;
    const auto numeric = prepareCompanyWorld(variant("numeric"), legacy, source);
    require(numeric.randomSeed == vectors.at("after_two").get<std::uint32_t>(), "Generated RNG draw count/order differs");
    for (std::size_t i = 0; i < vectors.at("companies").size(); ++i) {
        const auto &expected = vectors.at("companies")[i];
        const auto &company = numeric.companyWorld->companies[i];
        require(company.name == expected.at("name").get<std::string>() && company.size == expected.at("size") &&
                    company.growth == expected.at("growth") && company.alignment == expected.at("alignment"),
                "Native name/normal-number/store/truncation vector differs");
        for (std::size_t kind = 0; kind < 2; ++kind) {
            const auto &e = expected.at(kind ? "internal" : "public");
            const auto &value = numeric.companyWorld->computers[i * 2 + kind];
            const auto *host = numeric.findHost(value.address);
            require(value.address == e.at("address").get<std::string>() && value.security.speed == e.at("speed") &&
                        host->location.x == e.at("x") && host->location.y == e.at("y"),
                    "Native location/draw-order/trace-speed vector differs");
            if (kind) require(value.loginDifficulty == e.at("difficulty") &&
                        host->files->memory().size() == e.at("capacity") && value.accounts()[0].password ==
                            (e.at("password_index") == 1 ? "private1" : "private2"),
                    "Native login/capacity/password-choice vector differs");
        }
    }
    const auto declining = ContentSet::load({base, root / "lan-decline"}, &data);
    const auto declined = prepareCompanyWorld(declining, legacy, source);
    const auto reference = prepareCompanyWorld(variant("lan-rng-reference"), legacy, source);
    require(declined.companyWorld == reference.companyWorld && declined.hosts == reference.hosts &&
                declined.randomSeed == reference.randomSeed &&
                declined.companyWorld->computers.size() == 90 + expectedTerminals(*declined.companyWorld),
            "Selected LAN decline did not carry its RNG immediately into the next company");
    const auto first = prepareCompanyWorld(variant("first-company"), legacy, source);
    const auto plain = prepareCompanyWorld(variant("first-plain-company"), legacy, source);
    const auto &company = plain.companyWorld->companies.front().name;
    const auto frame = prepareCentralMainframe(content, plain, company, source);
    auto lan = prepareLanComputer(content, frame.state, company, source);
    SessionRandom stockRandom(lan.state.randomSeed);
    CompanyStockInitializer(content, {}).initialize(lan.state.companyWorld->companies.front(), lan.state.date, stockRandom);
    lan.state.randomSeed = stockRandom.state();
    require(first.sameWorld(lan.state), "Startup factories did not share the ordered hosts and RNG");
    const auto stockCustom = ContentSet::load({base, root / "first-company", root / "stock-custom"}, &data);
    const auto replacement = prepareCompanyWorld(stockCustom, legacy, source);
    const auto stockSelection = ContentSet::load({base, root / "first-company", root / "stock-selector"}, &data);
    const auto selectedStockWorld = prepareCompanyWorld(stockSelection, legacy, source);
    const auto periodSelection = ContentSet::load({base, root / "first-company", root / "stock-period"}, &data);
    const auto periodWorld = prepareCompanyWorld(periodSelection, legacy, source);
    const auto invalidPeriod = ContentSet::load({base, root / "first-company", root / "stock-invalid-period"}, &data);
    const auto stockScript = Detail::readFile(root / "company_stock_initialization.lua", maxScriptSourceBytes);
    ScriptProgram stockCheck(std::string(stockScript.begin(), stockScript.end()), "company_stock_initialization.lua", {
        {"price", {}, ScriptKind::Integer, [&](auto) {
            return std::int64_t(selectedStockWorld.companyWorld->companies.front().stock.value().prices.at(month));
        }},
        {"same_world", {}, ScriptKind::Boolean, [&](auto) { return selectedStockWorld.sameWorld(replacement); }},
        {"period_quote", {}, ScriptKind::Integer, [&](auto) {
            return std::int64_t(periodWorld.companyWorld->companies.front().stock.value().prices.at(month));
        }},
        {"invalid_period_rejected", {}, ScriptKind::Boolean, [&](auto) {
            const auto &before = lan.state.companyWorld->companies.front();
            auto company = before;
            SessionRandom random(lan.state.randomSeed);
            try {
                CompanyStockInitializer(invalidPeriod, {}).initialize(company, lan.state.date, random);
            } catch (const std::exception &error) {
                return std::string_view(error.what()).find("Invalid company stock operation") != std::string_view::npos &&
                       company == before && random.state() == lan.state.randomSeed;
            }
            return false;
        }},
    });
    stockCheck.invoke("check");
    const auto stockError = ContentSet::load({base, root / "first-company", root / "stock-error"}, &data);
    rejects([&] { (void)prepareCompanyWorld(stockError, legacy, source); });
    require(encodeSessionRecord(legacy, content) == original, "Failed stock rule published company or RNG state");
    const auto authored = ContentSet::load({base, root / "first-company", root / "mainframe-custom", root / "lan-custom"}, &data);
    const auto selected = prepareCompanyWorld(authored, legacy, source);
    const auto *mainframe = selected.findComputer("77.8.9.20");
    const auto *router = selected.findComputer("77.8.9.10");
    const auto *alias = selected.findHost("09876-543210");
    require(selected.companyWorld->computers.size() == 4 && mainframe && mainframe->name == "Fixture Mainframe" &&
                mainframe->highSecurity == std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Voice, 7}} &&
                router && router->name == "Fixture LAN" &&
                router->lanTopology && router->lanTopology->nodes.size() == 2 &&
                alias && alias->lanDialUp == LanDialUp{router->address, 1},
            "Company creation ignored a selected mainframe, LAN or dial-up alias");
    const auto lateFailure = ContentSet::load({base, root / "lan-custom"}, &data);
    rejects([&] { prepareCompanyWorld(lateFailure, legacy, source); });
    require(encodeSessionRecord(legacy, content) == original, "A later LAN failure published an earlier company or LAN");
    const CompanyWorldSource smallPool{source.mask, [&](std::string_view key) {
        if (key == "data/companya.txt") return bytes("Only\nDiscarded\n");
        if (key == "data/companyb.txt") return bytes(prefixes("Suffix"));
        return source.read(key);
    }};
    const auto reloaded = prepareCompanyWorld(variant("reload-pool"), legacy, smallPool);
    require(reloaded.companyWorld->companies.size() == 3 &&
                std::ranges::all_of(reloaded.companyWorld->companies, [](const auto &c) { return c.name.starts_with("Only Suffix"); }),
            "Default A-name pool did not reload after exhaustion");
    SessionRandom firstName(legacy.randomSeed);
    const auto discardedIndex = (std::int64_t(firstName.draw(0, 0x7fffffff)) * 64) >> 31;
    std::string discardedLongName;
    for (int i = 0; i < 64; ++i)
        discardedLongName += (i == discardedIndex ? std::string(64, 'X') : "Prefix" + std::to_string(i)) + "\n";
    discardedLongName += "FinalToken\n";
    const CompanyWorldSource invalidDiscard{source.mask, [&](std::string_view key) {
        return key == "data/companya.txt" ? bytes(discardedLongName) : source.read(key);
    }};
    rejects([&] { prepareCompanyWorld(content, legacy, invalidDiscard); });
    reads.clear();
    const auto changedPaths = prepareCompanyWorld(variant("paths"), legacy, source);
    require(changedPaths.companyWorld->companies[0].name.starts_with("Custom") &&
                changedPaths.companyWorld->companies[0].name.ends_with(" Laboratories") &&
                reads == std::vector<std::string>{"data/custom-a.txt", "data/custom-b.txt", "data/wordlist.txt"},
            "Custom Lua source paths fell back to retail name pools");
    reads.clear();
    const auto owned = prepareCompanyWorld(custom, legacy, source);
    require(owned.companyWorld->companies.size() == 2 && owned.companyWorld->companies[0].name == "Scripted Research" &&
                owned.companyWorld->companies[1].name == "Lua Systems" && owned.randomSeed == legacy.randomSeed && reads.empty(),
            "Lua-owned name/data lists used a C++ pool or consumed hidden RNG");
    require(std::ranges::all_of(owned.companyWorld->computers, [](const auto &c) { return !c.revelationVersion; }),
            "Legacy custom birth acquired an invented clean observation");
    const auto observed = prepareCompanyWorld(variant("revelation"), legacy, source);
    for (const auto &c : observed.companyWorld->computers)
        require(c.security.type == 2 ? c.revelationVersion == 1.25f : !c.revelationVersion,
                "Custom Revelation birth value was lost or applied to an undeclared computer");
    require(decodeSessionRecord(encodeSessionRecord(observed, content), profile, content).sameWorld(observed),
            "Selected Revelation birth facts did not survive storage");
    auto knownEmpty = legacy;
    knownEmpty.companyWorld.emplace();
    const CompanyWorldSource unavailable{};
    require(prepareCompanyWorld(variant("module-error"), knownEmpty, unavailable).companyWorld == knownEmpty.companyWorld &&
                prepareCompanyWorld(variant("module-error"), generated, unavailable).companyWorld == generated.companyWorld,
            "Known or known-empty state reactivated generation");
    const auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { prepareCompanyWorld(content, legacy, source, cancelled); });
    for (const auto name : {"missing-world", "double-world", "module-host", "bad-owner", "missing-mailbox", "missing-public", "bad-public", "bad-password",
        "bad-text", "bad-system", "bad-key", "outside-key", "big-resource", "late-error", "budget", "bad-signature",
        "no-feature", "module-error", "mainframe-no-feature", "lan-no-feature", "lan-duplicate", "stock-no-feature", "stock-duplicate", "revelation-negative", "revelation-overflow", "revelation-inexact",
        "revelation-duplicate", "revelation-foreign", "revelation-no-feature"}) {
        const auto readCount = reads.size();
        rejects([&] { prepareCompanyWorld(variant(name), legacy, source); });
        require(encodeSessionRecord(legacy, content) == original, "Failed generation published partial state or RNG");
        if (std::string_view(name) == "bad-key" || std::string_view(name) == "outside-key")
            require(reads.size() == readCount, "Invalid resource key reached the dataset reader");
    }
    checkpoint(root / "legacy", profile);
    SessionStorage oldStorage(root / "legacy");
    auto older = legacy;
    older.generation = 0;
    oldStorage.save(older, content);
    const auto oldRecord = oldStorage.load(profile, content)->record;
    auto prepared = prepareComputerLogs(content, generated);
    for (auto &company : prepared.companyWorld->companies) {
        company.administrator = "Company-only fixture";
        company.managingDirector = "Company-only director";
    }
    auto oldOpening = prepareSession(oldStorage, content, profile, {}, {}, &source);
    require(oldOpening.state()->companyWorld == prepared.companyWorld &&
                oldOpening.state()->missions == legacy.missions && oldOpening.state()->links == legacy.links &&
                oldOpening.state()->mail == legacy.mail && oldStorage.load(profile, content)->record == oldRecord,
            "Missing-world opening changed known facts or rewrote the inspected record");
    GameSession oldGame;
    oldGame.publish(oldOpening, content);
    require(oldGame.state()->companyWorld == prepared.companyWorld && oldStorage.load(profile, content)->record == oldRecord,
            "Restored-world publication saved missing facts without an explicit save");
    oldGame.save(oldStorage, content);
    require(oldStorage.load(profile, content)->state.companyWorld == prepared.companyWorld,
            "Explicit legacy-world save lost newly prepared facts");
    checkpoint(root / "state", profile);
    const auto makeNew = [&](ScriptCancellation) { auto state = legacy; state.generation = 0; return state; };
    auto opening = prepareSession(storage, content, profile, makeNew, {}, &source);
    require(opening.state()->companyWorld == prepared.companyWorld, "New-session opening did not prepare the selected world");
    GameSession game;
    game.publish(opening, content);
    const auto written = storage.load(profile, content);
    require(written && written->state.companyWorld == prepared.companyWorld, "Session publication did not save generated facts");
    std::cout << "Default/custom company generation, resource selection, rollback and save checks passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc == 6 && fs::path(argv[1]) == "--retail") {
            require(fs::path(argv[5]) == "windows-linux" || fs::path(argv[5]) == "macos", "Invalid retail variant");
            retail(argv[2], argv[3], argv[4], fs::path(argv[5]) == "macos" ? ResourceVariant::MacOS : ResourceVariant::WindowsLinux);
            return 0;
        }
        if (argc != 5 && argc != 6) return 2;
        run(argv[1], argv[2], argv[3], argv[4], argc == 6 && fs::path(argv[5]) == "--restart");
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
