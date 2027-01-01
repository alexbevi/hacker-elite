// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "game/company_world.h"
#include "game/computer_activity.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "game/world_limits.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }
Json wire(const SessionState &state, const ContentSet &content) {
    const auto bytes = encodeSessionRecord(state, content);
    return Json::parse(bytes.begin()+8, bytes.end()-4).at("state");
}

void verifyOrderedSweep(const fs::path &root, const ContentSet &content, SessionState state, std::string_view address) {
    const auto seed = state.randomSeed;
    applyComputerActivity(content, state);
    const auto *computer = state.findComputer(address);
    require(computer && computer->logs, "Missing sweep log bank");
    const auto &logs = computer->logs->entries();
    const auto source = Detail::readFile(root / "world_name_order.lua", maxScriptSourceBytes);
    using enum ScriptKind;
    ScriptProgram scenario(std::string(source.begin(), source.end()), "world_name_order.lua", {
        {"log_count", {}, Integer, [&](auto) { return std::int64_t(logs.size()); }},
        {"last_log_source", {}, String, [&](auto) { return logs.back().visible.value().source; }},
        {"same_rng", {}, Boolean, [&](auto) { return state.randomSeed == seed; }},
    });
    (void)scenario.invoke("verify");
}
enum class Factory { Internal, Mainframe, Lan };
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool inspect, Factory factory) {
    const auto create = factory == Factory::Lan ? prepareLanComputer :
                        factory == Factory::Mainframe ? prepareCentralMainframe : prepareInternalServices;
    const IcuData icu(data); const auto content = ContentSet::load({base}, &icu);
    OnboardingProfile profile{{"Agent", "internal-factory-private"}, {3,true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    if (inspect) {
        const auto selected = ContentSet::load({base, root/"error"}, &icu);
        std::ifstream stream(root/"saved.bin", std::ios::binary);
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(stream)), {});
        const auto saved = decodeSessionRecord(bytes, profile, selected);
        std::ofstream(root/"restored.json") << wire(saved, selected).dump();
        return;
    }
    auto initial = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addCompanyWorld(initial); initial.generation = 1;
    Json cases; std::ifstream(root/"cases.json") >> cases; Json results = Json::array();
    for (const auto &test : cases) {
        auto state = initial; state.randomSeed = test.value("seed", 1u);
        auto &company = state.companyWorld->companies.front();
        company.name = test.value("company", company.name); company.size = test.value("size", company.size);
        for (auto &computer : state.companyWorld->computers) computer.company = company.name;
        const auto name = company.name;
        if (test.value("duplicate", false)) state.companyWorld->computers.front().name = name + (factory==Factory::Mainframe ? " Central Mainframe" : " Internal Services Machine");
        for (const auto &point : test.value("occupied", Json::array())) {
            auto host = *state.findHost(Test::companyPublic);
            host.address = "900.900.900." + std::to_string(state.hosts.size());
            host.location = {point[0].get<int>(), point[1].get<int>()}; state.hosts.push_back(std::move(host));
        }
        if (test.value("full", false)) while (state.hosts.size() < maxWorldHosts) {
            auto host = *state.findHost(Test::companyPublic);
            host.address = "900.900.900." + std::to_string(state.hosts.size()); state.hosts.push_back(std::move(host));
        }
        state.validate(content); const auto before = state;
        const auto token = std::make_shared<std::atomic_bool>(test.value("cancelled", false));
        unsigned masks = 0, reads = 0;
        CompanyWorldSource source;
        if (!test.value("missing_mask", false)) source.mask = [&] {
            ++masks;
            if (test.value("cancel_mask", false)) token->store(true);
            if (test.value("throw_mask", false)) throw std::runtime_error("internal-factory-private");
            Image image{594,315,std::vector<std::uint8_t>(594*315*4,255)};
            for (int y=0;y<315;++y) for (int x=0;x<594;++x)
                if (test.value("water", false) || (test.value("alternating", false) && (x%2 || y%3)))
                    image.rgba[(y*594+x)*4] = 0;
            if (test.value("bad_mask", false)) image.width = 593;
            return image;
        };
        if (!test.value("missing_words", false)) source.read = [&](std::string_view key) {
            ++reads;
            require(key == "data/wordlist.txt" || key == "data/custom-words.txt", "Unrelated internal factory resource");
            const std::string words = test.value("empty_words", false) ? " \n\t" :
                key == "data/custom-words.txt" ? "violet orange cyan" : "alpha beta gamma";
            return std::vector<std::uint8_t>(words.begin(), words.end());
        };
        Json actual; std::optional<ContentSet> replacement; const ContentSet *selected = &content;
        try {
            if (test.contains("provider")) {
                replacement.emplace(ContentSet::load({base,root/test.at("provider").get<std::string>()}, &icu));
                selected = &*replacement;
            }
            const auto result = create(*selected, state,
                test.value("unknown_company", false) ? "Missing Company" : name, source, token);
            const auto firstMasks = masks, firstReads = reads;
            const auto additions = result.address.empty() ? 0U : 1U;
            const auto dialUps = std::ranges::count_if(result.state.hosts, [&](const auto &host) {
                return factory == Factory::Lan && host.lanDialUp && host.lanDialUp->computer == result.address;
            });
            require((additions || factory == Factory::Lan) &&
                result.state.hosts.size() == state.hosts.size() + additions + dialUps &&
                result.state.companyWorld->computers.size() == state.companyWorld->computers.size() + additions,
                "Factory returned an unexpected number of computers");
            require(std::equal(state.hosts.begin(), state.hosts.end(), result.state.hosts.begin()) &&
                std::equal(state.companyWorld->computers.begin(), state.companyWorld->computers.end(), result.state.companyWorld->computers.begin()),
                "Internal factory changed an existing host or computer");
            if (additions && !test.contains("provider")) require(result.state.findComputer(result.address)->revelationVersion == 0.0f,
                "Default internal factory omitted clean Revelation state");
            auto isolated = result.state; isolated.hosts = state.hosts;
            isolated.companyWorld = state.companyWorld; isolated.randomSeed = state.randomSeed;
            require(isolated.sameWorld(state), "Internal factory changed another domain, clock, grant or mission");
            const auto saved = encodeSessionRecord(result.state, *selected);
            require(decodeSessionRecord(saved, profile, *selected).sameWorld(result.state), "Internal factory candidate failed to round trip");
            if (test.value("ordered_sweep", false))
                verifyOrderedSweep(root, *selected, decodeSessionRecord(saved, profile, *selected), result.address);
            const auto restored = decodeSessionRecord(encodeSessionRecord(state, content), profile, *selected);
            require(create(*selected, restored, name, source, token).state.sameWorld(result.state),
                "Saved input changed internal factory state or RNG");
            actual = {{"after",wire(result.state,*selected)}, {"address",result.address}, {"masks",firstMasks}, {"reads",firstReads}};
            if (test.value("save", false)) {
                std::ofstream stream(root/"saved.bin", std::ios::binary);
                stream.write(reinterpret_cast<const char *>(saved.data()), saved.size());
            }
        } catch (const ScriptError &error) {
            require(std::string_view(error.what()).find("internal-factory-private") == std::string_view::npos, "Private internal failure escaped");
            actual = {{"error",true}, {"failure",int(error.reason)}};
        } catch (const std::exception &error) {
            require(std::string_view(error.what()).find("internal-factory-private") == std::string_view::npos, "Private internal source failure escaped");
            actual = {{"error",true}};
        }
        require(state.sameWorld(before), "Internal factory changed its borrowed input");
        results.push_back({{"before",wire(before,content)}, {"actual",std::move(actual)}});
    }
    std::ofstream(root/"observed.json") << results.dump();
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc!=4 && argc!=5) return 2;
        const auto mode=argc==5?fs::path(argv[4]).string():std::string{};
        const auto factory = mode == "--lan" || mode == "--lan-inspect" ? Factory::Lan :
            mode == "--mainframe" || mode == "--mainframe-inspect" ? Factory::Mainframe : Factory::Internal;
        run(fs::path(argv[1]), fs::path(argv[2]), fs::path(argv[3]), argc == 5 && mode != "--mainframe" && mode != "--lan",
            factory);
        return 0;
    } catch (const std::exception &error) {std::cerr<<error.what()<<'\n';return 1;}
}
