// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_creation.h"
#include "content/content_set.h"
#include "game/gateway_locations.h"
#include "game/game_date.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <source_location>
#include <stdexcept>

using namespace HackerElite;
namespace {
void require(bool value,const char *message) {if(!value)throw std::runtime_error(message);}
template<class F> void rejects(F operation, std::source_location source = std::source_location::current()) {
    try {operation();}catch(const std::exception &){return;}
    throw std::runtime_error("Expected session rejection at line " + std::to_string(source.line()));
}
OnboardingProfile profile(const ContentSet &content) {
    return {{"Agent","M9-private-secret"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
}
Image whiteMask() {return {594,315,std::vector<std::uint8_t>(594*315*4,255)};}
void run(const ContentSet &content,const ContentSet &custom,const ContentSet &failing) {
    const auto agent=profile(content),original=agent;
    const SessionRandom input(12345);
    const auto mask=whiteMask();
    auto state=createSession(content,agent,mask,input);
    require(agent==original && input.state()==12345,"Initialization changed checkpoint or caller RNG");
    require(state.generation==0 && !state.bootComplete && !state.connected,"Candidate claimed startup or persistence");
    require(state.hosts.size()==6 && state.links.size()==5 && state.gateway.cpus==std::vector<std::uint32_t>{60},"Starting hosts/hardware changed");
    require(state.account.balance==3000 && state.account.loan==3000 && state.gateway.memory==24 && state.gateway.modem==1,"Starting account/gateway changed");
    require(state.gateway.files.entries().size()==3 && state.gateway.files.memoryIndex(2)==17 && state.gateway.files.at(2)->data.size==4,"Starting software changed");
    require(state.age==21 && state.speed==1 && state.uplinkRating==1 && state.neuromancerRating==5 && state.creditRating==10,"Starting statistics changed");
    require(state.messages.size()==1 && state.messages[0].date==state.date && state.messages[0].codes.size()==1 && state.missions.size()==1,"Initial delivery is incomplete");
    require(state.messages[0].codes[0].value=="NAME:'Agent', CODE:'M9-private-secret'","Initial message credentials differ");
    require(state.messages[0].sender=="Uplink public access system","Initial raw sender was not selected native data");
    require(state.codes[0].value=="NAME:'"+std::to_string(state.account.number)+"', CODE:'M9-private-secret'","Initial bank credentials differ");
    require(state.route==std::vector<std::string>{"127.0.0.1"} && state.savedRoute.empty() && !state.draft.attachment,"Initial connection/draft changed");
    const auto repeated=createSession(content,agent,mask,input);
    require(state.randomSeed==repeated.randomSeed && state.date==repeated.date && state.account.number==repeated.account.number
        && state.account.bank==repeated.account.bank,"Candidate did not replay deterministically");
    for(bool defcon:{false,true}) {
        const auto points=resolveGatewayLocations(content,defcon);
        for(unsigned index=0;index<8;++index) {
            auto selected=agent;selected.gateway={index,defcon};
            const auto created=createSession(content,selected,mask,input);
            require(created.findHost("127.0.0.1")->location==points[index],"Gateway slot mapping disagrees with shared data");
        }
    }
    Image empty=mask;std::fill(empty.rgba.begin(),empty.rgba.end(),0);
    rejects([&]{state=createSession(content,agent,empty,input);});
    for(unsigned y=0;y<315;++y)empty.rgba[(y*594+593)*4]=255;
    for(unsigned x=0;x<594;++x)empty.rgba[(314*594+x)*4]=255;
    rejects([&]{state=createSession(content,agent,empty,input);});
    require(state.account.bank==repeated.account.bank && input.state()==12345,"Failure replaced the previous candidate");
    auto bad=agent;bad.stage=OnboardingProfile::Stage::GatewaySelected;
    rejects([&]{createSession(content,bad,mask,input);});
    bad=agent;bad.identity.reset();rejects([&]{createSession(content,bad,mask,input);});
    bad=agent;bad.gateway.index=8;rejects([&]{createSession(content,bad,mask,input);});
    bad=agent;bad.registration.password=std::string(1,static_cast<char>(0xff));
    rejects([&]{createSession(content,bad,mask,input);});
    auto cancelled=std::make_shared<std::atomic_bool>(true);
    rejects([&]{createSession(content,agent,mask,input,cancelled);});
    rejects([&]{createSession(failing,profile(failing),mask,input);});
    require(input.state()==12345,"Cancelled/failed initialization advanced caller RNG");
    for(int fault=0;fault<15;++fault) {
        auto invalid=state;
        switch(fault) {
            case 0:invalid.hosts[1].address=invalid.hosts[0].address;break;
            case 1:invalid.links.push_back(invalid.links.front());break;
            case 2:invalid.codes[0].address="absent";break;
            case 3:invalid.gateway.memory=25;break;
            case 4:invalid.draft.attachment=invalid.gateway.files.at(0)->data;invalid.draft.attachment->version=std::numeric_limits<float>::quiet_NaN();break;
            case 5:invalid.account.bank="absent";break;
            case 6:invalid.messages.push_back(invalid.messages[0]);break;
            case 7:invalid.missions[0].target="absent";break;
            case 8:invalid.missions[0].details.arguments.erase("target_file");break;
            case 9:invalid.gateway.memory=0;break;
            case 10:invalid.route={"absent"};break;
            case 11:invalid.profile.identity->sha256=std::string(64,'f');break;
            case 12:invalid.missions[0].contact="other@contact";break;
            case 13:invalid.missions[0].displayFile="Different file";break;
            case 14:invalid.messages[0].subject.behavior="org.other:mission";break;
        }
        try {
            invalid.validate(content);
        } catch (const std::exception &) {
            continue;
        }
        throw std::runtime_error("Expected validation rejection for case " + std::to_string(fault));
    }
    const auto altered=createSession(custom,profile(custom),mask,input);
    require(altered.messages[0].sender=="practice@example","Custom initializer sender data was ignored");
    require(altered.gateway.cpus==std::vector<std::uint32_t>{90} && altered.account.balance==4567 && altered.account.loan==123,
        "Custom initializer did not replace defaults");
    require(altered.findHost("127.0.0.1")->location==WorldPoint{103,113},"Custom shared gateway mapping was ignored");
    require(altered.date==GameDate::fromFields({2011,2,30,1,2,3})->seconds(),"Custom starting-date rule was ignored");
    require(formatSessionText(custom,"fr",altered.messages[0].subject)=="Contrat personnalisé","Custom text provider was ignored");
    require(state.messages[0].subject.key=="hacker-elite:session.mail.welcome.subject","State materialized English text");

    const auto prepared = createOpeningSession(content, agent, mask, input, {});
    require(prepared.openingRank && prepared.state.messages.empty() && prepared.state.missions.empty(),
            "Full opening delivered mail or an assignment before warm-up");
    auto afterMask = input;
    for (unsigned byte = 0; byte < 4; ++byte)
        (void)afterMask.draw(1, 254);
    require(prepared.state.randomSeed == afterMask.state() && input.state() == 12345,
            "Full opening did not consume the native prefix on a private RNG");
    const auto dateOnly = createOpeningSession(custom, profile(custom), mask, input, {});
    require(!dateOnly.openingRank && dateOnly.state.randomSeed == altered.randomSeed,
            "Date-only opening unexpectedly changed its RNG sequence");
    auto before = altered;
    before.date += 86400;
    before.mail->nextMessageId = 17;
    before.missionBoard->nextMissionId = 29;
    const auto &messageLink = altered.messages.front().links.at(0);
    const auto &missionLink = altered.missions.front().links.at(0);
    std::erase(before.links, messageLink);
    std::erase(before.links, missionLink);
    auto expectedLinks = before.links;
    expectedLinks.insert(expectedLinks.begin(), {missionLink, messageLink});
    const auto snapshot = before;
    auto expectedRandom = SessionRandom(before.randomSeed);
    expectedRandom.draw(0, 59);
    const auto delivered = prepareOpeningDelivery(custom, before, {});
    require(before.sameWorld(snapshot) && delivered.randomSeed == expectedRandom.state() &&
                delivered.messages.size() == 2 && delivered.missions.size() == 2 &&
                delivered.messages.front() == before.messages.front() &&
                delivered.missions.front() == before.missions.front() &&
                delivered.mail->nextMessageId == 18 && delivered.missionBoard->nextMissionId == 30,
            "Deferred delivery replaced existing IDs, mail, missions or RNG");
    require(delivered.messages.back().id == 17 && delivered.messages.back().date == before.date &&
                delivered.messages.back().sender == "practice@example" &&
                delivered.messages.back().codes == altered.messages.front().codes &&
                delivered.links == expectedLinks && delivered.codes == before.codes &&
                delivered.missions.back().id == 29 && delivered.missions.back().contactTerms &&
                formatSessionText(custom, "fr", delivered.messages.back().subject) == "Contrat personnalisé",
            "Deferred initializer lost selected text, links, final date or Contact facts");
    bool failedAfterDelivery = false;
    try {
        (void)prepareOpeningDelivery(failing, before, {});
    } catch (const ScriptError &error) {
        failedAfterDelivery = std::string_view(error.what()).find("after deferred delivery") != std::string_view::npos;
    }
    require(failedAfterDelivery, "Expected the selected provider to fail after staging delivery");
    require(before.sameWorld(snapshot), "Failed deferred delivery changed the candidate");
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]) {
#else
int main(int argc,char *argv[]) {
#endif
    try {
        if(argc!=5)return 2;
        const IcuData data{std::filesystem::path(argv[1])};
        const auto base=std::filesystem::path(argv[2]);
        const auto content=ContentSet::load({base},&data);
        const auto custom=ContentSet::load({base,std::filesystem::path(argv[3])},&data);
        const auto failing=ContentSet::load({base,std::filesystem::path(argv[4])},&data);
        run(content,custom,failing);return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
