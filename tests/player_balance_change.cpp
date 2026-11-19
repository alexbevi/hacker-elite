// SPDX-License-Identifier: GPL-3.0-or-later
#include "financial_world_fixture.h"
#include "game/player_balance_change.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <array>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
Json wire(const SessionState &state, const ContentSet &content) {
    const auto bytes = encodeSessionRecord(state, content);
    return Json::parse(bytes.begin()+8, bytes.end()-4).at("state");
}
void run(const IcuData &icu, const fs::path &base, const fs::path &root, const std::vector<fs::path> &packs) {
    const auto defaults = ContentSet::load({base}, &icu), content = ContentSet::load(packs, &icu);
    OnboardingProfile profile{{"Agent","balance-private-marker"},{3,true},OnboardingProfile::Stage::GatewayConnected,
        captureOnboardingIdentity(defaults)};
    auto initial = createSession(defaults, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addFinancialWorld(initial); initial.missionBoard = SessionMissionBoard{2,{}}; initial.generation = 1;
    const SessionText description{"org.hackerelite.base:software.market","org.hackerelite.base:software.market.charge.description",{}};
    Json cases; std::ifstream(root/"cases.json") >> cases; Json output = Json::array();
    std::array<bool,2> checkedSaves{};
    for (const auto &test : cases) {
        auto state = initial;
        state.account.balance = test.value("balance",0); state.date = test.value("date",state.date);
        state.randomSeed = test.value("seed",12345u);
        if (test.value("no_financial",false)) state.financial.reset();
        if (test.value("exhausted",false)) state.missionBoard->nextMissionId = std::uint64_t(UINT32_MAX)+1;
        if (test.value("last_id",false)) state.missionBoard->nextMissionId = UINT32_MAX;
        if (test.value("full",false)) while (state.missions.size()<256) {
            auto mission=state.missions.front(); mission.id=state.missionBoard->nextMissionId++;
            state.missions.push_back(std::move(mission));
        }
        const auto count=test.value("logs",0u); state.account.logs={};
        for (unsigned i=0;i<count;++i) state.account.logs.append({state.date,"unknown","Agent",1,0,description});
        state.validate(content);
        const auto before=state; const auto bytes=encodeSessionRecord(state,content);
        const auto token=std::make_shared<std::atomic_bool>(test.value("cancelled",false));
        const auto invoke=[&](const SessionState &input) {
            auto caption=description; if (test.value("bad_caption",false)) caption.key="org.hackerelite.base:absent";
            return preparePlayerBalanceChange(content,input,test.value("amount",-1),caption,token);
        };
        Json actual;
        try {
            const auto after=invoke(state);
            const auto category=after.missions.size()>state.missions.size() ? 1u : 0u;
            if (!checkedSaves[category]) {
                require(invoke(decodeSessionRecord(bytes,state.profile,content)).sameWorld(after),"Saved input changed balance consequences");
                const auto saved=encodeSessionRecord(after,content);
                require(decodeSessionRecord(saved,state.profile,content).sameWorld(after),"Balance/fine candidate did not round trip");
                checkedSaves[category]=true;
            }
            auto other=after; other.account=state.account; other.missions=state.missions;
            other.missionBoard=state.missionBoard; other.randomSeed=state.randomSeed;
            require(other.sameWorld(state),"Balance change altered another owner, queue, clock, ratings or credentials");
            actual={{"after",wire(after,content)}};
            if (after.missions.size()>state.missions.size())
                actual["offence"]=formatSessionText(content,"en",after.missions.back().fine->offence);
        } catch (const ScriptError &error) {
            require(std::string_view(error.what()).find("balance-private-marker")==std::string_view::npos,"Private rule error escaped");
            actual={{"error",true},{"failure",int(error.reason)}};
        } catch (const std::exception &error) {
            require(std::string_view(error.what()).find("balance-private-marker")==std::string_view::npos,"Private error escaped");
            actual={{"error",true}};
        }
        require(state.sameWorld(before) && encodeSessionRecord(state,content)==bytes,"Balance preparation changed its input");
        output.push_back({{"before",wire(state,content)},{"actual",std::move(actual)}});
    }
    std::ofstream(root/"observed.json") << output.dump();
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        if (argc!=4 && argc!=5) return 2;
        const IcuData icu{fs::path(argv[1])}; std::vector<fs::path> packs{fs::path(argv[2])};
        if (argc==5) packs.emplace_back(argv[4]); run(icu,fs::path(argv[2]),fs::path(argv[3]),packs); return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
