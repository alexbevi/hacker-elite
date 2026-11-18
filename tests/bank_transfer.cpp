// SPDX-License-Identifier: GPL-3.0-or-later
#include "financial_world_fixture.h"
#include "player_financial_fixture.h"
#include "game/bank_transfer.h"
#include "game/bank_loan_interest.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "scripts/program.h"
#include <algorithm>
#include <array>
#include <functional>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
std::string stage = "creation";
enum class Actor { Npc, Player };
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void change(SessionState &state, const FinancialAccountReference &reference,
            const std::function<void(OwnedFinancialAccount &)> &edit) {
    auto &banks = state.financial->banks;
    auto &bank = std::ranges::find(banks, reference.bank, &SessionFinancialBank::host)->accounts;
    auto entries = bank.entries();
    edit(std::get<OwnedFinancialAccount>(std::ranges::find(entries, reference.number, &FinancialAccount::number)->value));
    bank = FinancialBank::restore(std::move(entries), bank.previousNumber());
}
std::int32_t normalized(std::int64_t value) {
    if (value > INT32_MAX) value -= 4294967296LL;
    if (value < INT32_MIN) value += 4294967296LL;
    return static_cast<std::int32_t>(value);
}
SessionState expectedTransfer(SessionState expected, const NpcBankTransfer &request, Actor who) {
    const std::string sourceOwner(expected.financialAccount(request.source)->owner);
    const std::string destinationOwner(expected.financialAccount(request.destination)->owner);
    const auto actor = who == Actor::Player ? expected.profile.registration.name :
        std::ranges::find(expected.population->people, request.actor, &SessionPerson::id)->name;
    change(expected, request.source, [&](auto &account) {
        account.balance = normalized(std::int64_t(account.balance) - request.amount);
    });
    change(expected, request.destination, [&](auto &account) {
        account.balance = normalized(std::int64_t(account.balance) + request.amount);
    });
    const AccessLog outgoing{expected.date, request.source.bank, actor, 6, 0,
        {request.destination.bank + " " + std::to_string(request.destination.number),
         std::to_string(request.amount), destinationOwner}};
    const AccessLog incoming{expected.date, request.source.bank, actor, 7, 0,
        {request.source.bank + " " + std::to_string(request.source.number),
         std::to_string(request.amount), sourceOwner}};
    change(expected, request.source, [&](auto &account) { account.logs.append(outgoing); });
    change(expected, request.destination, [&](auto &account) { account.logs.append(incoming); });
    return expected;
}
void result(const ContentSet &content, const SessionState &state, const NpcBankTransfer &request,
            BankTransferOutcome expected, Actor who = Actor::Npc) {
    const auto before = encodeSessionRecord(state, content);
    const auto transfer = who == Actor::Player
        ? preparePlayerBankTransfer(content, state, {request.source, request.destination, request.amount})
        : prepareNpcBankTransfer(content, state, request);
    require(transfer.outcome == expected && transfer.state.has_value() == (expected == BankTransferOutcome::Transferred),
            "Wrong settlement outcome or fabricated candidate");
    if (transfer.state) {
        require(encodeSessionRecord(*transfer.state, content) ==
                    encodeSessionRecord(expectedTransfer(state, request, who), content),
                "Settlement changed order, money, raw/original logs, actor, loans, references, queue, date or RNG");
    }
    require(encodeSessionRecord(state, content) == before, "Transfer mutated its captured input");
}
std::optional<ScriptFailure> fails(const ContentSet &content, const SessionState &state, const NpcBankTransfer &request,
                                   Actor who = Actor::Npc, ScriptCancellation cancellation = {}) {
    const auto before = encodeSessionRecord(state, content);
    bool failed = false;
    std::optional<ScriptFailure> reason;
    try {
        if (who == Actor::Player)
            (void)preparePlayerBankTransfer(content, state, {request.source, request.destination, request.amount}, cancellation);
        else (void)prepareNpcBankTransfer(content, state, request, cancellation);
    }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find("private-bank-transfer-marker") == std::string_view::npos,
                "Private transfer error escaped");
        failed = true;
        if (const auto *script = dynamic_cast<const ScriptError *>(&error)) reason = script->reason;
    }
    require(failed && encodeSessionRecord(state, content) == before, "Failed settlement published partial effects or fell back");
    return reason;
}
void run(const fs::path &data, const fs::path &base, const fs::path &root) {
    IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    const OnboardingProfile profile{{"Agent", "transfer-private-key"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    state.account.number = 50; state.codes.clear(); Test::addFinancialWorld(state);
    state = prepareLoanInterestSchedule(content, state);
    state.generation = 1;
    const FinancialAccountReference source{Test::companyInternal,50}, destination{Test::companyInternal,3};
    const auto selected = [&](std::string_view name) { return ContentSet::load({base,root/name}, &icu); };
    struct Vector { std::int32_t source, destination, amount; BankTransferOutcome outcome; };
    unsigned vector = 0;
    for (const auto &v : std::array{
        Vector{1000,200,300,BankTransferOutcome::Transferred},
        Vector{INT32_MAX,INT32_MAX,INT32_MAX,BankTransferOutcome::Transferred},
        Vector{1,-1,1,BankTransferOutcome::Transferred},
        Vector{INT32_MAX,INT32_MIN,1,BankTransferOutcome::Transferred},
        Vector{0,0,1,BankTransferOutcome::Refused},
        Vector{-1,0,1,BankTransferOutcome::Refused},
        Vector{100,0,0,BankTransferOutcome::Refused},
        Vector{INT32_MAX,0,INT32_MIN,BankTransferOutcome::Refused},
        Vector{100,0,-1,BankTransferOutcome::Refused}}) {
        stage="native vector " + std::to_string(++vector);
        change(state,source,[&](auto &a){ a.balance=v.source; });
        change(state,destination,[&](auto &a){ a.balance=v.destination; });
        result(content,state,{source,destination,v.amount,7},v.outcome);
        result(content,state,{source,destination,v.amount,0},v.outcome,Actor::Player);
    }
    stage="self and actor";
    change(state,source,[](auto &a){ a.balance=1000; });
    result(content,state,{source,source,300,7},BankTransferOutcome::Transferred);
    result(content,state,{source,source,2000,7},BankTransferOutcome::Refused);
    result(content,state,{source,source,300,0},BankTransferOutcome::Transferred,Actor::Player);
    result(content,state,{source,source,2000,0},BankTransferOutcome::Refused,Actor::Player);
    result(content,state,{source,destination,100,9},BankTransferOutcome::Transferred);
    stage="cross-bank";
    auto cross=state;
    auto computer=cross.companyWorld->computers[1];
    computer.address="22.33.44.55"; computer.name="Second Bank"; computer.records={};
    computer.records.append({{"Name","80"},{"Password","second-private-key"},{"Security","3"},{"Account Number","80"}});
    auto host=*cross.findHost(Test::companyInternal); host.address=computer.address;
    cross.hosts.push_back(std::move(host)); cross.companyWorld->computers.push_back(std::move(computer));
    FinancialBank second(80); second.insert({80,OwnedFinancialAccount{9,500,0,{}}});
    const FinancialAccountReference other{"22.33.44.55",80};
    cross.financial->banks.push_back({other.bank,std::move(second)});
    cross.financial->people[1].accounts.push_back(other);
    result(content,cross,{source,other,321,7},BankTransferOutcome::Transferred);
    result(content,cross,{other,destination,123,9},BankTransferOutcome::Transferred);
    result(content,cross,{source,other,321,0},BankTransferOutcome::Transferred,Actor::Player);
    result(content,cross,{other,destination,123,0},BankTransferOutcome::Transferred,Actor::Player);
    stage="missing and unknown";
    result(content,state,{{source.bank,999},destination,1,7},BankTransferOutcome::Refused);
    result(content,state,{source,{"missing-bank",50},1,7},BankTransferOutcome::Refused);
    auto unknown=state; unknown.financial.reset();
    result(content,unknown,{source,destination,1,7},BankTransferOutcome::Unsupported);
    auto empty=state; empty.financial.emplace();
    result(content,empty,{source,destination,1,7},BankTransferOutcome::Refused);
    result(content,state,{{source.bank,999},destination,1,0},BankTransferOutcome::Refused,Actor::Player);
    result(content,state,{source,{"missing-bank",50},1,0},BankTransferOutcome::Refused,Actor::Player);
    result(content,unknown,{source,destination,1,0},BankTransferOutcome::Unsupported,Actor::Player);
    result(content,empty,{source,destination,1,0},BankTransferOutcome::Refused,Actor::Player);
    stage="current and invalid actor";
    const FinancialAccountReference current{state.account.bank,std::int32_t(state.account.number)};
    result(content,state,{source,current,1,7},BankTransferOutcome::Unsupported);
    result(content,state,{current,source,1,7},BankTransferOutcome::Unsupported);
    fails(content,state,{source,destination,1,0});
    fails(content,state,{source,destination,1,999});
    stage="replacement policy";
    const auto allow=selected("allow"), deny=selected("deny"), unsupported=selected("unsupported");
    result(selected("facts"),state,{source,destination,17,7},BankTransferOutcome::Transferred);
    result(deny,state,{source,destination,1,7},BankTransferOutcome::Refused);
    result(unsupported,state,{source,destination,1,7},BankTransferOutcome::Unsupported);
    result(allow,state,{source,destination,2000,7},BankTransferOutcome::Transferred);
    result(allow,state,{source,destination,0,7},BankTransferOutcome::Transferred);
    result(allow,state,{source,destination,INT32_MIN,7},BankTransferOutcome::Transferred);
    result(allow,state,{source,source,INT32_MIN,7},BankTransferOutcome::Transferred);
    result(selected("facts"),state,{source,destination,17,0},BankTransferOutcome::Transferred,Actor::Player);
    result(deny,state,{source,destination,1,0},BankTransferOutcome::Refused,Actor::Player);
    result(unsupported,state,{source,destination,1,0},BankTransferOutcome::Unsupported,Actor::Player);
    for (const auto amount : {2000, 0, INT32_MIN})
        result(allow,state,{source,destination,amount,0},BankTransferOutcome::Transferred,Actor::Player);
    result(allow,state,{source,source,INT32_MIN,0},BankTransferOutcome::Transferred,Actor::Player);
    for (const auto *policy : {&content, &allow})
        for (const auto amount : {-1, 0, 1}) {
            result(*policy,state,{source,current,amount,0},BankTransferOutcome::Unsupported,Actor::Player);
            result(*policy,state,{current,source,amount,0},BankTransferOutcome::Unsupported,Actor::Player);
            result(*policy,state,{{"missing",999},current,amount,0},BankTransferOutcome::Unsupported,Actor::Player);
        }
    result(selected("error"),state,{source,current,1,0},BankTransferOutcome::Unsupported,Actor::Player);
    auto playerAccounts = state;
    Test::addPlayerFinancialAccounts(playerAccounts);
    for (const auto *policy : {&content, &allow}) {
        result(*policy,playerAccounts,{source,{Test::companyInternal,-17},1,0},
               BankTransferOutcome::Unsupported,Actor::Player);
        result(*policy,playerAccounts,{{Test::companyInternal,INT32_MAX},source,1,0},
               BankTransferOutcome::Unsupported,Actor::Player);
    }
    result(selected("error"),playerAccounts,{source,{Test::companyInternal,-17},1,0},
           BankTransferOutcome::Unsupported,Actor::Player);
    fails(allow,state,{{source.bank,999},destination,1,0},Actor::Player);
    fails(allow,state,{source,current,1,7});
    fails(allow,state,{{source.bank,999},destination,1,7});
    for (const auto *name : {"error","module","invalid","budget","feature"}) {
        stage=name;
        const auto broken=selected(name);
        const auto reason=fails(broken,state,{source,destination,1,7});
        if (std::string_view(name)=="budget") require(reason==ScriptFailure::Instructions,"Transfer lost its instruction-limit classification");
        const auto playerReason=fails(broken,state,{source,destination,1,0},Actor::Player);
        if (std::string_view(name)=="budget") require(playerReason==ScriptFailure::Instructions,"Player transfer lost its instruction-limit classification");
    }
    for (const auto *name : {"signature","schema"}) {
        stage=name;
        const auto before=encodeSessionRecord(state,content);
        bool rejected=false;
        try {
            const auto broken=selected(name);
            (void)prepareNpcBankTransfer(broken,state,{source,destination,1,7});
        } catch (const std::exception &) { rejected=true; }
        require(rejected && encodeSessionRecord(state,content)==before,
                "Incompatible provider was selected, fell back or changed world facts");
    }
    fails(content,state,{source,destination,1,7},Actor::Npc,std::make_shared<std::atomic_bool>(true));
    fails(content,state,{source,destination,1,0},Actor::Player,std::make_shared<std::atomic_bool>(true));
    stage="capacity";
    auto full=state;
    change(full,destination,[&](auto &account){
        account.balance=10;
        while(account.logs.entries().size()<AccessLogBank::maxSlots)
            account.logs.append({state.date,"unknown","Actor",1,0,{std::string("old"),{},{}}});
    });
    fails(content,full,{source,destination,1,7});
    fails(content,full,{destination,source,1,7});
    fails(content,full,{source,destination,1,0},Actor::Player);
    fails(content,full,{destination,source,1,0},Actor::Player);
    auto selfFull=state;
    change(selfFull,source,[&](auto &account){
        while(account.logs.entries().size()<AccessLogBank::maxSlots-1)
            account.logs.append({state.date,"unknown","Actor",1,0,{std::string("old"),{},{}}});
    });
    fails(content,selfFull,{source,source,1,7});
    fails(content,selfFull,{source,source,1,0},Actor::Player);
    stage="player-name collision";
    auto alias=state; alias.population->people.front().name=profile.registration.name;
    result(content,alias,{source,destination,1,7},BankTransferOutcome::Transferred);
    result(content,alias,{source,destination,1,0},BankTransferOutcome::Transferred,Actor::Player);
    std::cout << "Default/custom NPC and Player transfers, wrapping, self-aliases, canonical actors, unsupported current logs "
                 "and atomic failure preservation passed\n";
}
} // namespace
int main(int argc,char **argv) {
    try { if(argc!=4) return 2; run(argv[1],argv[2],argv[3]); return 0; }
    catch(const std::exception &error){ std::cerr << "Bank transfer " << stage << ": " << error.what() << '\n'; return 1; }
}
