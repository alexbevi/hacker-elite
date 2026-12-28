// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "player_financial_fixture.h"
#include "game/bank_robbery_admission.h"
#include "game/bank_transfer.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value,const char *why) { if(!value) throw std::runtime_error(why); }
std::int32_t signedValue(std::int64_t n) {
    n %= 4294967296LL; if(n > INT32_MAX) n -= 4294967296LL; if(n < INT32_MIN) n += 4294967296LL;
    return std::int32_t(n);
}
void edit(SessionState &state,const FinancialAccountReference &key,std::int32_t amount,std::optional<AccessLog> log) {
    auto &bank=*std::ranges::find(state.financial->banks,key.bank,&SessionFinancialBank::host);
    auto entries=bank.accounts.entries(); auto &value=std::ranges::find(entries,key.number,&FinancialAccount::number)->value;
    if(auto *owned=std::get_if<OwnedFinancialAccount>(&value)) {
        owned->balance=signedValue(std::int64_t(owned->balance)+amount); if(log) owned->logs.append(*log);
    } else if(auto *player=std::get_if<PlayerFinancialAccount>(&value)) {
        player->balance=signedValue(std::int64_t(player->balance)+amount); if(log) player->logs.appendRaw(*log);
    } else {
        state.account.balance=signedValue(std::int64_t(state.account.balance)+amount); if(log) state.account.logs.appendRaw(*log);
    }
    bank.accounts=FinancialBank::restore(std::move(entries),bank.accounts.previousNumber());
}
void run(const IcuData &icu,const fs::path &basePath,const fs::path &root,const std::vector<fs::path> &packs) {
    const auto defaults=ContentSet::load({basePath},&icu),content=ContentSet::load(packs,&icu);
    OnboardingProfile profile{{"Agent","attempt-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(defaults)};
    auto base=createSession(defaults,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addFinancialWorld(base); base.generation=1;
    base.account.logs.append({base.date,"unknown",profile.registration.name,1,0,
        {"hacker-elite:session.initialize","hacker-elite:session.mail.welcome.subject",{}}});
    base.financial->playerAccounts=std::vector{FinancialAccountReference{base.account.bank,std::int32_t(base.account.number)}};
    base.worldSchedule=WorldSchedule{};base.loanInterestNext=base.date+1000;
    base.worldSchedule->insertPack(*base.loanInterestNext, Test::basePackEvent("loan-interest"));
    Json cases;std::ifstream(root/"cases.json")>>cases;Json output=Json::array();
    for(const auto &test:cases) {
        auto state=base;
        if(test.value("extra",true)) Test::addPlayerFinancialAccounts(state);
        const std::array<FinancialAccountReference,3> keys{{{Test::companyInternal,50},
            {state.account.bank,std::int32_t(state.account.number)},{Test::companyInternal,-17}}};
        const auto from=test.value("source",0),to=test.value("destination",1);
        const auto raw=[](const auto &key) {return BankTransferAccountKey{key.bank,std::to_string(key.number)};};
        BankTransferSubmission request{raw(keys[from]),raw(keys[to]),test.value("amount",17)};
        for(int i=0;i<(test.value("extra",true)?3:2);++i) {
            const auto old=state.financialAccount(keys[i])->balance;
            const auto chosen=test.contains("balances")?test.at("balances").at(i).get<std::int32_t>():(i+1)*1000;
            edit(state,keys[i],signedValue(std::int64_t(chosen)-old),{});
        }
        if(test.value("padded_source",false)) request.source.account.insert(0,"0");
        if(test.value("padded_destination",false)) request.destination.account.insert(0,"0");
        if(test.value("missing_source",false)) request.source.bank="missing";
        if(test.value("alias_actor",false)) state.population->people.front().name=profile.registration.name;
        if(test.value("unknown_links",false)) state.financial->playerAccounts.reset();
        if(test.value("unknown_world",false)) state.financial.reset();
        if(test.value("full_queue",false)) while(state.worldSchedule->events.size()<256)
            queueBankRobberyAttempt(*state.worldSchedule, state.date + 100, {request, state.date});
        if(test.value("full_current",false) || test.contains("current_slots"))
            while(state.account.logs.size()<test.value("current_slots",SessionAccountLogBank::maxSlots))
            state.account.logs.appendRaw({state.date,"unknown","Captured",1,0,{}});
        state.validate(content);const auto before=encodeSessionRecord(state,content);const auto captured=request;
        Json observation;
        try {
            const auto token=std::make_shared<std::atomic_bool>(test.value("cancelled",false));
            const auto result=test.value("player",true)?preparePlayerBankTransfer(content,state,request,token):
                prepareNpcBankTransfer(content,state,{keys[from],keys[to],request.amount,7},token);
            observation={{"outcome",result.outcome==BankTransferOutcome::Transferred?"transferred":
                result.outcome==BankTransferOutcome::Refused?"refused":"unsupported"},{"candidate",result.state.has_value()}};
            auto expected=state;
            if(result.outcome==BankTransferOutcome::Transferred) {
                const auto source=state.financialAccount(keys[from]),destination=state.financialAccount(keys[to]);
                const std::string actor=test.value("player",true)?std::string("PLAYER"):state.population->people.front().name;
                const auto receipt=[&](int type,const auto &other,std::string_view owner) {
                    return AccessLog{state.date,request.source.bank,actor,type,0,
                        {other.bank+" "+other.account,std::to_string(request.amount),std::string(owner)}};
                };
                edit(expected,keys[from],signedValue(-std::int64_t(request.amount)),receipt(6,request.destination,destination->owner));
                edit(expected,keys[to],request.amount,receipt(7,request.source,source->owner));
            }
            bool scheduled=false;
            if(result.state) {
                const auto &after=*result.state;
                if(after.worldSchedule->events.size()!=state.worldSchedule->events.size()) {
                    require(after.worldSchedule->events.size()==state.worldSchedule->events.size()+1,"Attempt inserted multiple events");
                    const auto entry=std::ranges::find(after.worldSchedule->events,state.worldSchedule->nextSequence,&WorldEvent::sequence);
                    require(entry != after.worldSchedule->events.end(), "Attempt lost its event identity");
                    const auto captured = bankRobberyEventData(*entry);
                    require(captured && captured->transfer == request && captured->attemptDate == state.date,
                            "Attempt lost captured raw keys, amount or original date");
                    queueBankRobberyAttempt(*expected.worldSchedule, entry->date, *captured);
                    scheduled = true;
                    observation["deadline_delta"]=std::int64_t(entry->date)-state.date;
                }
                require(after.sameWorld(expected),"Attempt changed debit/credit order, receipt originals, loans, other state or RNG");
                require(decodeSessionRecord(encodeSessionRecord(after,content),profile,content).sameWorld(after),"Attempt did not survive pure saved continuation");
                observation["balances"]={after.financialAccount(keys[from])->balance,after.financialAccount(keys[to])->balance};
            } else require(result.outcome!=BankTransferOutcome::Transferred,"Transferred outcome omitted its candidate");
            observation["scheduled"]=scheduled;
        } catch(const ScriptError &error) { observation={{"outcome","error"},{"failure",int(error.reason)}}; }
        catch(const std::exception &error) {
            require(std::string_view(error.what()).find("attempt-private")==std::string_view::npos,"Private error escaped");
            observation={{"outcome","error"}};
        }
        require(encodeSessionRecord(state,content)==before && request==captured,"Attempt mutated its captured input");
        output.push_back(observation);
    }
    std::ofstream(root/"observed.json")<<output;
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        require(argc==4 || argc==5,"Expected DATA BASE ROOT [PACK]");IcuData icu{fs::path(argv[1])};
        std::vector<fs::path> packs{fs::path(argv[2])};if(argc==5)packs.emplace_back(argv[4]);
        run(icu,fs::path(argv[2]),fs::path(argv[3]),packs);return 0;
    } catch(const std::exception &error) {std::cerr<<error.what()<<'\n';return 1;}
}
