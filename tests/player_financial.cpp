// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/player_financial.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "player_financial_fixture.h"
#include <bit>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected Player financial failure");
}
void run(const fs::path &data, const fs::path &base, const fs::path &root) {
    IcuData icu(data);
    const auto content=ContentSet::load({base},&icu);
    const auto selected=[&](std::string_view name) { return ContentSet::load({base,root/name},&icu); };
    OnboardingProfile profile{{"Agent","player-financial-private-key"},{3,true},
        OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    auto state=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    state.generation=1;
    const auto empty=encodeSessionRecord(state,content);
    require(preparePlayerFinancial(content,state,true).sameWorld(state),"Unknown financial world was initialized");
    rejects([&] { playerBalance(content,state); });
    require(encodeSessionRecord(state,content)==empty,"Unknown balance query changed input");
    Test::addFinancialWorld(state);
    const auto before=encodeSessionRecord(state,content);
    const auto refused=preparePlayerFinancial(selected("fresh"),state,true);
    require(refused.sameWorld(state),"Selected refusal silently captured default links");
    rejects([&] { playerBalance(selected("fresh"),refused); });
    for (const bool constructing : {false,true}) {
        auto prepared=preparePlayerFinancial(content,state,constructing);
        require(prepared.financial->playerAccounts==std::vector<FinancialAccountReference>{
            {state.account.bank,std::int32_t(state.account.number)}},"Missing Player links did not capture current alias");
        auto unchanged=prepared;unchanged.financial->playerAccounts.reset();
        require(unchanged.sameWorld(state),"Link preparation changed money, credentials, logs, RNG or other facts");
        require(playerBalance(content,prepared)==state.account.balance,"Single account balance changed");
        const auto context=selected("context");
        const auto custom=preparePlayerFinancial(context,state,constructing);
        require(custom.sameWorld(prepared) && playerBalance(context,custom)==state.account.balance,
            "Input observations changed after writes or linked-account indices changed");
        require(preparePlayerFinancial(content,prepared,constructing).sameWorld(prepared),"Known links were reordered");
    }
    require(encodeSessionRecord(state,content)==before,"Preparation changed caller input");
    Test::addPlayerFinancialAccounts(state);
    state.account.balance=INT32_MIN;
    const auto multi=encodeSessionRecord(state,content);
    const auto expected=std::bit_cast<std::int32_t>(std::uint32_t(state.account.balance)-1u);
    require(playerBalance(content,state)==expected,"Native linked sum lost signed int32 wrapping");
    require(preparePlayerFinancial(content,state,false).sameWorld(state),"Known list was rebuilt from bank order");
    const auto construction=selected("construction");
    require(preparePlayerFinancial(construction,state,false).sameWorld(state) &&
        preparePlayerFinancial(construction,state,true).financial->playerAccounts!=state.financial->playerAccounts,
        "Explicit new-session context was inferred from saved generation");
    const auto reverse=selected("reverse");
    const auto changed=preparePlayerFinancial(reverse,state,false);
    require(changed.financial->playerAccounts!=state.financial->playerAccounts && playerBalance(reverse,changed)==-77,
        "Selected provider did not replace order and total policy");
    auto original=changed;original.financial->playerAccounts=state.financial->playerAccounts;
    require(original.sameWorld(state),"Custom link order changed owned account values");
    const auto restored=decodeSessionRecord(encodeSessionRecord(changed,content),profile,content);
    require(restored.sameWorld(changed) && playerBalance(content,restored)==expected &&
        preparePlayerFinancial(content,restored,false).sameWorld(restored),"Reselection/reload lost saved links or ran initialization");
    for (const auto name : {"duplicate","partial","late","index","module","loop"}) {
        const auto policy=selected(name);
        rejects([&] { preparePlayerFinancial(policy,state,false); });
        require(encodeSessionRecord(state,content)==multi,"Failed provider published partial links");
    }
    for (const auto name : {"write-balance","overflow","wrong","loop","module"}) {
        const auto policy=selected(name);
        rejects([&] { playerBalance(policy,state); });
        require(encodeSessionRecord(state,content)==multi,"Failed total query changed world");
    }
    auto maximum=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addFinancialWorld(maximum);
    maximum.account.balance=INT32_MAX;
    auto &bank=*std::ranges::find(maximum.financial->banks,maximum.account.bank,&SessionFinancialBank::host);
    const auto cursor=bank.accounts.previousNumber();
    auto entries=FinancialBank::restore(bank.accounts.entries(),0);
    auto &computer=*std::ranges::find(maximum.companyWorld->computers,maximum.account.bank,&SessionComputer::address);
    maximum.financial->playerAccounts=std::vector<FinancialAccountReference>{{maximum.account.bank,std::int32_t(maximum.account.number)}};
    for (std::int32_t n=-1;n>=-255;--n) {
        entries.insert({n,PlayerFinancialAccount{INT32_MAX,0,{}}});
        const auto key=std::to_string(n);
        computer.records.insertSorted({{"Name",key},{"Password","private-budget-marker"},
            {"Security","3"},{"Account Number",key}},"Name");
        maximum.financial->playerAccounts->push_back({maximum.account.bank,n});
    }
    bank.accounts=FinancialBank::restore(entries.entries(),cursor);
    require(playerBalance(content,maximum)==-256,"Maximum linked sum exceeded budget or lost positive-overflow wrapping");
    const auto stopped=std::make_shared<std::atomic_bool>(true);
    rejects([&] { preparePlayerFinancial(content,state,false,stopped); });
    rejects([&] { playerBalance(content,state,stopped); });
    const auto fresh=selected("fresh");
    for (unsigned i=0;i<20;++i) require(playerBalance(fresh,state)==1,"Balance VM retained transient state");
    std::cout<<"Default/custom Player links, int32 sum, immutable observations, failures and saved reselection passed\n";
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try { require(argc==4,"Expected DATA BASE ROOT");run(fs::path(argv[1]),fs::path(argv[2]),fs::path(argv[3]));return 0; }
    catch (const std::exception &error) { std::cerr<<error.what()<<'\n';return 1; }
}
