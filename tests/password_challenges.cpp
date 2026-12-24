// SPDX-License-Identifier: GPL-3.0-or-later
#include "financial_world_fixture.h"
#include "game/initialized_computers.h"
#include "game/company_world.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
constexpr auto interNic = "458.615.48.651";
std::string stage = "setup";
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find("password-challenge-private") == std::string_view::npos,
                "Password preparation exposed a private payload");
        return;
    }
    throw std::runtime_error("Expected password preparation rejection");
}
Json json(const fs::path &path) { std::ifstream in(path); return Json::parse(in); }
std::vector<std::uint8_t> bytes(const fs::path &path) {
    std::ifstream in(path, std::ios::binary); return {std::istreambuf_iterator<char>(in),{}};
}
SessionComputer &computer(SessionState &state, std::string_view address) {
    return *std::ranges::find(state.companyWorld->computers,address,&SessionComputer::address);
}
SessionState fixture(const ContentSet &content, const OnboardingProfile &profile) {
    auto state = createSession(content,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addFinancialWorld(state);
    state.socialSecurity.emplace(); state.criminal.emplace();
    state.initializedWorld->roles.emplace(InitializedComputerRole::InterNic,interNic);
    state.companyWorld->computers.push_back({interNic,"InterNIC fixture","Fixture Company",{0,15,3,{}},0,true,true,{}});
    std::ranges::find(state.hosts,interNic,&SessionHost::address)->targetable = false;
    state.randomSeed=12345; state.generation=1;
    return state;
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    IcuData icu(data); const auto content = ContentSet::load({base},&icu);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base,root/name},&icu); };
    OnboardingProfile profile{{"Agent","password-challenge-private-key"},{3,true},
        OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    const auto unavailable = [](auto) -> std::vector<std::uint8_t> { throw std::runtime_error("Unexpected resource read"); };
    const CompanyWorldSource noReads{[]() -> Image { throw std::runtime_error("Unexpected map read"); },unavailable};
    if (restart) {
        const auto changed = selected("module-error"); const SessionStorage storage(root/"saved");
        const auto loaded = storage.load(profile,changed); require(loaded.has_value(),"Missing saved challenge state");
        auto opening = prepareSession(storage,changed,profile,{}, {},&noReads);
        require(encodeSessionRecord(*opening.state(),changed)==loaded->record,
                "Fresh-process known opening regenerated challenge/world facts");
        std::cout << "Known password challenges survive changed-provider opening without resource reads or writes\n";
        return;
    }
    auto state = fixture(content,profile);
    const auto sourceBytes = bytes(root/"words.bin");
    unsigned reads = 0;
    const InitializedComputerSource source = [&](std::string_view key) {
        ++reads; require(key=="data/wordlist.txt" || key=="data/custom-words.txt","Unexpected password resource key");
        return sourceBytes;
    };
    const std::vector<std::string> addresses{Test::companyInternal,state.account.bank,interNic};
    const auto before = encodeSessionRecord(state,content);
    stage = "native vectors";
    for (const auto &v : json(root/"vectors.json")) {
        auto input = state; input.randomSeed = v.at("seed").get<std::uint32_t>(); reads = 0;
        const auto result = preparePasswordChallenges(content,input,source);
        require(result.randomSeed==v.at("after").get<std::uint32_t>() && reads==1,"Default password preparation changed native draws or reread the pool");
        for (std::size_t i=0;i<addresses.size();++i)
            require(result.findComputer(addresses[i])->passwordChallenge==SessionPasswordChallenge{
                        v.at("passwords")[i].get<std::string>(),i==2 ? 70 : 300},"Default simple/complex password or difficulty differs from the independent oracle");
        auto retained = result;
        for (auto &entry : retained.companyWorld->computers) entry.passwordChallenge.reset();
        retained.randomSeed = state.randomSeed;
        require(encodeSessionRecord(retained,content)==before,"Password preparation changed accounts, logs or unrelated canonical facts");
    }
    stage = "opening password draw order";
    const Image mask{594,315,std::vector<std::uint8_t>(594*315*4,255)};
    const CompanyWorldSource birthSource{[&] { return mask; }, source};
    const auto birthProvider = selected("birth-baseline");
    auto fresh = createSession(content,profile,mask,SessionRandom(12345));
    fresh.companyWorld.emplace();
    const auto gateway = prepareFixedComputerOpening(birthProvider,fresh,noReads,FixedComputerOpeningPhase::Gateway);
    for (const auto &vector : json(root/"birth-vectors.json")) {
        auto input = gateway;
        input.randomSeed = vector.at("seed").get<std::uint32_t>();
        reads = 0;
        const auto result = prepareFixedComputerOpening(birthProvider,input,birthSource,FixedComputerOpeningPhase::Services);
        const auto &passwords = vector.at("passwords");
        require(result.randomSeed == vector.at("after").get<std::uint32_t>() && reads == 1 &&
                    result.findComputer(interNic)->passwordChallenge == SessionPasswordChallenge{passwords[0].get<std::string>(),70} &&
                    result.findComputer("128.185.0.8")->accounts().front().password == passwords[1].get<std::string>() &&
                    result.findComputer(result.account.bank)->passwordChallenge == SessionPasswordChallenge{passwords[2].get<std::string>(),300},
                "InterNIC, Internal Services administrator and bank draws did not follow the opening order");
    }
    auto customGateway = gateway;
    customGateway.randomSeed = 12345;
    const auto customBirth = prepareFixedComputerOpening(selected("birth-custom"),customGateway,birthSource,FixedComputerOpeningPhase::Services);
    const auto customVector = json(root/"birth-custom-vector.json");
    require(customBirth.findComputer(interNic)->passwordChallenge == SessionPasswordChallenge{"Lua directory",81} &&
                customBirth.findComputer("128.185.0.8")->accounts().front().password ==
                    customVector.at("passwords")[0].get<std::string>() &&
                customBirth.findComputer(customBirth.account.bank)->passwordChallenge ==
                    SessionPasswordChallenge{customVector.at("passwords")[1].get<std::string>(),300} &&
                customBirth.randomSeed == customVector.at("after").get<std::uint32_t>(),
            "Selected opening challenge or its RNG handoff was bypassed");
    auto savedBirth = customBirth;
    savedBirth.generation = 1;
    const auto encodedBirth = encodeSessionRecord(savedBirth,content);
    const auto decodedBirth = decodeSessionRecord(encodedBirth,profile,content);
    require(decodedBirth.sameWorld(customBirth) &&
                preparePasswordChallenges(selected("module-error"),decodedBirth,unavailable).sameWorld(customBirth),
            "Saving or missing-only preparation replaced challenges captured at birth");
    const auto unchangedGateway = customGateway;
    for (const auto name : {"birth-duplicate","birth-foreign"})
        rejects([&] { prepareFixedComputerOpening(selected(name),customGateway,birthSource,FixedComputerOpeningPhase::Services); });
    require(customGateway.sameWorld(unchangedGateway) && customGateway.generation == unchangedGateway.generation,
            "A rejected opening challenge changed gateway facts or RNG");
    stage = "known and relocated scope";
    auto prepared = preparePasswordChallenges(content,state,source);
    require(preparePasswordChallenges(selected("module-error"),prepared,unavailable).sameWorld(prepared),
            "Known challenges activated a replacement initializer");
    auto partial = prepared; computer(partial,interNic).passwordChallenge.reset();
    const auto unicode = std::string("é") + std::string(61,'x');
    auto one = preparePasswordChallenges(content,partial,[&](auto) { return std::vector<std::uint8_t>(unicode.begin(),unicode.end()); });
    require(one.findComputer(interNic)->passwordChallenge==SessionPasswordChallenge{unicode,70} &&
                one.findComputer(state.account.bank)->passwordChallenge==prepared.findComputer(state.account.bank)->passwordChallenge,
            "Missing-only preparation changed a known secret or truncated a valid 63-byte word");
    auto moved = state; moved.initializedWorld->roles[InitializedComputerRole::InterNic]=Test::companyPublic;
    auto relocated = preparePasswordChallenges(content,moved,source);
    require(relocated.findComputer(Test::companyPublic)->passwordChallenge && !relocated.findComputer(interNic)->passwordChallenge,
            "Password preparation inferred InterNIC from its old address");
    auto absent = state; absent.initializedWorld.emplace(); absent.financial.reset();
    require(preparePasswordChallenges(selected("module-error"),absent,unavailable).sameWorld(absent),
            "Unknown/unlisted public targets inferred a challenge from TYPE or address");
    stage = "known banks without initialized roles";
    auto unknown = state; unknown.initializedWorld.reset();
    std::erase_if(unknown.financial->banks,[&](const auto &bank) { return bank.host==state.account.bank; });
    auto financeOnly = preparePasswordChallenges(content,unknown,source);
    require(financeOnly.findComputer(Test::companyInternal)->passwordChallenge && !financeOnly.findComputer(interNic)->passwordChallenge &&
                !financeOnly.findComputer(state.account.bank)->passwordChallenge,
            "Known financial banks required an initialized role or unknown InterNIC inferred one");
    stage = "custom and rejected providers";
    const auto custom = preparePasswordChallenges(selected("custom"),state,unavailable);
    require(custom.randomSeed==state.randomSeed && custom.findComputer(Test::companyInternal)->passwordChallenge==SessionPasswordChallenge{"",INT32_MIN} &&
                custom.findComputer(interNic)->passwordChallenge==SessionPasswordChallenge{"Lua é",INT32_MAX},"Selected challenge values/no-draw semantics were bypassed");
    require(preparePasswordChallenges(selected("module-error"),custom,unavailable).sameWorld(custom),
            "Known empty/custom challenges were regenerated under a changed provider");
    for (const auto name : {"module-error","module-host","late-error","missing","duplicate","negative-index","foreign-index",
                            "long","embedded-nul","utf8","overflow","return","host","path","signature","schema","feature"})
        rejects([&] { preparePasswordChallenges(selected(name),state,source); });
    unsigned resourceReads=0;
    rejects([&] { preparePasswordChallenges(selected("resource-limit"),state,[&](auto) { ++resourceReads;return sourceBytes; }); });
    require(resourceReads==8,"Resource limit did not reject before a ninth source read");
    try {
        preparePasswordChallenges(selected("budget"),state,source);
        throw std::runtime_error("Missing password instruction limit");
    } catch (const ScriptError &error) { require(error.reason==ScriptFailure::Instructions,"Password preparation lost its VM budget reason"); }
    for (const auto &invalid : {std::vector<std::uint8_t>{},std::vector<std::uint8_t>{'a',0,'b'},std::vector<std::uint8_t>(65537,'x')})
        rejects([&] { preparePasswordChallenges(content,state,[&](auto) { return invalid; }); });
    auto cancel=std::make_shared<std::atomic_bool>(true);
    rejects([&] { preparePasswordChallenges(content,prepared,unavailable,cancel); }); cancel->store(false);
    rejects([&] { preparePasswordChallenges(content,state,[&](auto) { cancel->store(true); return sourceBytes; },cancel); });
    require(encodeSessionRecord(state,content)==before,"Rejected preparation published writes or RNG");
    stage = "maximum cohort and resource";
    auto maximum=state;
    while(maximum.hosts.size()<256) {
        const auto suffix=std::to_string(maximum.hosts.size()),address="extra-bank-"+suffix;
        auto host=maximum.hosts.back(); host.address=address; host.files.reset(); maximum.hosts.push_back(std::move(host));
        maximum.companyWorld->computers.push_back({address,"Extra Bank "+suffix,"Fixture Company",{8,5,9,{}},100,true,true,{}});
        maximum.financial->banks.push_back({address,FinancialBank{}});
    }
    computer(maximum,Test::companyPublic).security.type=8;
    maximum.financial->banks.push_back({Test::companyPublic,FinancialBank{}});
    for (auto &host:maximum.hosts) {
        if (host.address=="127.0.0.1" || maximum.findComputer(host.address)) continue;
        host.targetable=host.targetable.value_or(false);
        maximum.companyWorld->computers.push_back({host.address,"Captured Bank "+host.address,"Fixture Company",{8,5,9,{}},100,true,true,{}});
        maximum.financial->banks.push_back({host.address,FinancialBank{}});
    }
    const auto large=bytes(root/"large-words.bin");
    auto largeResult=preparePasswordChallenges(content,maximum,[&](auto) { return large; });
    const auto count=maximum.companyWorld->computers.size();
    require(count==255,"Maximum fixture did not fill every non-gateway challenge slot");
    const auto expected=json(root/"maximum.json").at(std::to_string(count));
    require(largeResult.randomSeed==expected.at("after").get<std::uint32_t>() &&
                largeResult.companyWorld->computers.back().passwordChallenge->password==expected.at("last").get<std::string>(),
            "Maximum admitted cohort/resource exhausted the VM or changed native draws");
    stage = "maximum unique pool";
    const auto unique=bytes(root/"unique-words.bin");
    const auto uniqueExpected=json(root/"unique.json");
    const auto uniqueResult=preparePasswordChallenges(content,maximum,[&](auto) { return unique; });
    require(uniqueResult.randomSeed==uniqueExpected.at("after").get<std::uint32_t>() &&
                uniqueResult.companyWorld->computers.back().passwordChallenge->password==uniqueExpected.at("last").get<std::string>(),
            "Maximum unique password pool exceeded its admitted budget or changed draws");
    stage = "one-word pool at maximum cohort";
    const auto oneWordResult = preparePasswordChallenges(content, maximum, [](auto) {
        return std::vector<std::uint8_t>{'a'};
    });
    const auto oneWordExpected = json(root/"one-word.json");
    require(oneWordResult.randomSeed == oneWordExpected.at("after").get<std::uint32_t>() &&
                oneWordResult.companyWorld->computers.back().passwordChallenge->password ==
                    oneWordExpected.at("last").get<std::string>(),
            "One-word pool exhausted the script budget or changed the retry sequence");
    stage = "opening and publication";
    const auto home=root/"saved"; fs::create_directory(home); OnboardingProfiles profiles(home);
    auto checkpoint=profile; checkpoint.stage=OnboardingProfile::Stage::GatewaySelected;
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),"Cannot create challenge profile");
    const SessionStorage storage(home); state.generation=0; storage.save(state,content);
    const auto stored=storage.load(profile,content)->record;
    const CompanyWorldSource openingSource{noReads.mask,source};
    rejects([&] { prepareSession(storage,selected("late-error"),profile,{}, {},&openingSource); });
    require(storage.load(profile,content)->record==stored,"Failed opening changed a saved challenge record");
    auto opening=prepareSession(storage,content,profile,{}, {},&openingSource);
    for (const auto &address:addresses) require(opening.state()->findComputer(address)->passwordChallenge.has_value(),"Opening omitted a missing challenge");
    GameSession game; game.publish(opening,content);
    require(storage.load(profile,content)->record==stored,"Restored challenge publication saved implicitly");
    game.save(storage,content);
    const auto saved=storage.load(profile,content)->record;
    auto unchanged=prepareSession(storage,selected("module-error"),profile,{}, {},&noReads);
    require(encodeSessionRecord(*unchanged.state(),content)==saved,"Known opening regenerated facts under a changed initializer");
    std::cout << "Independent password vectors, bounded cohort/resources, custom providers, rollback and opening passed\n";
}
}
int main(int argc,char **argv) {
    try {
        if(argc!=4 && argc!=5)return 2;
        run(fs::path(argv[1]),fs::path(argv[2]),fs::path(argv[3]),argc==5); return 0;
    } catch(const std::exception &error) { std::cerr << stage << ": " << error.what() << '\n'; return 1; }
}
