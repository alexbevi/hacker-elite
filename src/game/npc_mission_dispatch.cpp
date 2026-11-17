// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/npc_mission_dispatch.h"
#include "game/access_log.h"
#include "game/session_random.h"
#include "scripts/extended_math.h"
#include <algorithm>
#include <array>
#include <set>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:missions.npc-dispatch";
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid NPC mission-dispatch contract or scope");
}
void name(std::string_view value) {
    require(!value.empty());
    AccessLog{1,"",std::string(value),0,0,{}}.validate();
}
std::size_t index(const ScriptValue &value,std::size_t count) {
    const auto i=std::get<std::int64_t>(value);
    require(i>=0&&std::uint64_t(i)<count);return std::size_t(i);
}
std::int32_t integer(const ScriptValue &value) {
    const auto i=std::get<std::int64_t>(value);require(i>=INT32_MIN&&i<=INT32_MAX);return std::int32_t(i);
}
} // namespace
NpcMissionDispatchRule::NpcMissionDispatchRule(const ContentSet &content,ScriptCancellation cancellation)
    :_content(&content),_cancellation(std::move(cancellation)) {
    const auto selected=content.behavior(target);_provider=selected.provider;
    const auto &exports=selected.declaration.exports;
    const auto matches=[&](const char *key,std::vector<ScriptKind> arguments,ScriptKind result) {
        const auto found=exports.find(key);
        return found!=exports.end()&&found->second.arguments==arguments&&found->second.result==result;
    };
    require(selected.requirements.contains("npc-mission-dispatch-v2")&&!selected.declaration.stateSchema&&exports.size()==4&&
        matches("initialize",{ScriptKind::Integer},ScriptKind::Nil)&&
        matches("choose_agent",{},ScriptKind::Integer)&&
        matches("choose_mission",{ScriptKind::Integer,ScriptKind::Integer,ScriptKind::String,ScriptKind::Integer},ScriptKind::Nil)&&
        matches("next_deadline",{ScriptKind::Integer,ScriptKind::Boolean},ScriptKind::Integer));
}
bool NpcMissionDispatchRule::checkActive() {
    if (_cancellation&&_cancellation->load())cancel();
    return !_failed;
}
SessionNpcWorld NpcMissionDispatchRule::initialize(const SessionPopulation &population) {
    require(population.nextPersonId&&population.people.size()<=256);
    std::set<PersonId> ids;std::set<std::string_view> names;
    for(const auto &person:population.people) {
        name(person.name);
        require(person.id&&person.id<population.nextPersonId&&ids.emplace(person.id).second&&
            person.name!="PLAYER"&&names.emplace(person.name).second);
    }
    if(!checkActive())throw std::runtime_error("NPC mission dispatch is inactive");
    try {
        bool running=false;std::optional<std::int32_t> player;
        std::vector<std::optional<std::int32_t>> statuses(population.people.size());
        const auto active=[&] {require(running&&checkActive());};
        const auto person=[&](const ScriptValue &i)->const SessionPerson & {
            active();return population.people[index(i,population.people.size())];
        };
        std::vector<ScriptHostFunction> hosts{
            {"person_id",{ScriptKind::Integer},ScriptKind::Integer,
                [&](std::span<const ScriptValue> a)->ScriptValue {return std::int64_t(person(a[0]).id);}},
            {"person_name",{ScriptKind::Integer},ScriptKind::String,
                [&](std::span<const ScriptValue> a)->ScriptValue {return person(a[0]).name;}},
            {"person_targetable",{ScriptKind::Integer},ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a)->ScriptValue {return person(a[0]).targetable;}},
            {"set_player_status",{ScriptKind::Integer},ScriptKind::Nil,
                [&](std::span<const ScriptValue> a)->ScriptValue {active();require(!player);player=integer(a[0]);return {};}},
            {"set_person_status",{ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Nil,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    active();auto &status=statuses[index(a[0],statuses.size())];require(!status);status=integer(a[1]);return {};
                }}
        };
        auto instance=_content->activate(target,std::move(hosts),_cancellation);running=true;
        const std::array<ScriptValue,1> args{std::int64_t(population.people.size())};
        (void)instance->invoke("initialize",args,_cancellation);require(checkActive()&&player);running=false;
        SessionNpcWorld result{*player,{}};
        for(std::size_t i=0;i<statuses.size();++i) {
            require(statuses[i].has_value());
            result.people.push_back({population.people[i].id,*statuses[i],{},{},{}});
        }
        return result;
    } catch(const ScriptError &error) {
        cancel();throw ScriptError(error.reason,"NPC status preparation failed: "+_provider);
    } catch(...) {cancel();throw std::runtime_error("NPC status preparation failed: "+_provider);}
}
NpcInvestigatorChoice NpcMissionDispatchRule::chooseAgent(std::span<const NpcInvestigator> people,std::uint32_t seed) {
    require(people.size()<=256&&seed!=0);
    std::set<std::string_view> names;
    for(const auto &person:people) { name(person.name);require(person.rating>=0&&names.emplace(person.name).second); }
    if(!checkActive())throw std::runtime_error("NPC mission dispatch is inactive");
    try {
        SessionRandom random(seed);bool running=false;
        const auto active=[&] { require(running&&checkActive()); };
        const auto person=[&](const ScriptValue &i)->const NpcInvestigator & {active();return people[index(i,people.size())];};
        std::vector<ScriptHostFunction> hosts{
            {"person_count",{},ScriptKind::Integer,[&](std::span<const ScriptValue>)->ScriptValue {active();return std::int64_t(people.size());}},
            {"person_compare",{ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Integer,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    const auto compared=person(a[0]).name.compare(person(a[1]).name);return std::int64_t(compared<0?-1:compared>0?1:0);
                }},
            {"person_targetable",{ScriptKind::Integer},ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a)->ScriptValue{return person(a[0]).targetable;}},
            {"person_rating",{ScriptKind::Integer},ScriptKind::Integer,
                [&](std::span<const ScriptValue> a)->ScriptValue{return std::int64_t(person(a[0]).rating);}},
            {"person_status_known",{ScriptKind::Integer},ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a)->ScriptValue{return person(a[0]).status.has_value();}},
            {"person_status",{ScriptKind::Integer},ScriptKind::Integer,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    const auto &value=person(a[0]);require(value.status.has_value());return std::int64_t(*value.status);
                }},
            {"random",{ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Integer,
                [&](std::span<const ScriptValue> a)->ScriptValue {active();return std::int64_t(random.draw(integer(a[0]),integer(a[1])));}}
        };
        auto instance=_content->activate(target,std::move(hosts),_cancellation);running=true;
        const auto chosen=std::get<std::int64_t>(instance->invoke("choose_agent",{},_cancellation));
        require(checkActive()&&chosen>=-1&&(chosen==-1||std::uint64_t(chosen)<people.size()));running=false;
        return {std::int32_t(chosen),random.state()};
    } catch(const ScriptError &error) {
        cancel();throw ScriptError(error.reason,"NPC investigator selection failed: "+_provider);
    } catch(...) {cancel();throw std::runtime_error("NPC investigator selection failed: "+_provider);}
}
NpcMissionChoice NpcMissionDispatchRule::chooseMission(std::span<const NpcMissionOffer> offers,std::string_view investigator,
    std::int32_t rating,std::uint32_t now,std::uint32_t notificationDate,std::uint32_t seed) {
    name(investigator);require(offers.size()<=256&&rating>=0&&now&&notificationDate&&seed);
    std::set<std::uint32_t> ids;
    for(const auto &offer:offers) {
        require(offer.id&&offer.date&&ids.emplace(offer.id).second&&offer.type<=65535&&offer.difficulty<=65535&&
            offer.minimumRating>=0&&offer.minimumRating<=65535);
        if(offer.type==6) {name(offer.hacker);require(offer.hacker.size()<=63);}else require(offer.hacker.empty());
    }
    if(!checkActive())throw std::runtime_error("NPC mission dispatch is inactive");
    try {
        SessionRandom random(seed);ScriptExtendedMath math;bool running=false;
        NpcMissionChoice result{0,0,seed};
        const auto active=[&] {require(running&&checkActive());};
        const auto offer=[&](const ScriptValue &i)->const NpcMissionOffer & {active();return offers[index(i,offers.size())];};
        auto hosts=math.bindings();hosts.push_back(math.binary32StoreBinding());
        std::vector<ScriptHostFunction> domain{
            {"offer_count",{},ScriptKind::Integer,[&](std::span<const ScriptValue>)->ScriptValue {active();return std::int64_t(offers.size());}},
            {"offer_type",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue{return std::int64_t(offer(a[0]).type);}},
            {"offer_minimum",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue{return std::int64_t(offer(a[0]).minimumRating);}},
            {"offer_difficulty",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue{return std::int64_t(offer(a[0]).difficulty);}},
            {"offer_date",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue{return std::int64_t(offer(a[0]).date);}},
            {"offer_hacker",{ScriptKind::Integer},ScriptKind::String,[&](std::span<const ScriptValue> a)->ScriptValue{return offer(a[0]).hacker;}},
            {"offer_priority",{ScriptKind::Integer},ScriptKind::Boolean,[&](std::span<const ScriptValue> a)->ScriptValue{return offer(a[0]).priority;}},
            {"random",{ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Integer,
                [&](std::span<const ScriptValue> a)->ScriptValue {active();return std::int64_t(random.draw(integer(a[0]),integer(a[1])));}},
            {"random31",{},ScriptKind::Integer,[&](std::span<const ScriptValue>)->ScriptValue {active();return std::int64_t(random.draw(0,INT32_MAX));}},
            {"assign",{ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Nil,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    const auto &chosen=offer(a[0]);const auto date=std::get<std::int64_t>(a[1]);
                    require(!result.mission&&date>0&&date<=UINT32_MAX);result.mission=chosen.id;result.attemptDate=std::uint32_t(date);return {};
                }}
        };
        hosts.insert(hosts.end(),std::make_move_iterator(domain.begin()),std::make_move_iterator(domain.end()));
        auto instance=_content->activate(target,std::move(hosts),_cancellation);math.begin();running=true;
        const std::array<ScriptValue,4> args{std::int64_t(now),std::int64_t(notificationDate),std::string(investigator),std::int64_t(rating)};
        (void)instance->invoke("choose_mission",args,_cancellation);require(checkActive());running=false;math.end();
        result.randomSeed=random.state();return result;
    } catch(const ScriptError &error) {
        cancel();throw ScriptError(error.reason,"NPC mission selection failed: "+_provider);
    } catch(...) {cancel();throw std::runtime_error("NPC mission selection failed: "+_provider);}
}
std::uint32_t NpcMissionDispatchRule::nextDeadline(std::uint32_t date,bool initial) {
    require(date!=0);if(!checkActive())throw std::runtime_error("NPC mission dispatch is inactive");
    try {
        auto instance=_content->activate(target,{},_cancellation);
        const std::array<ScriptValue,2> args{std::int64_t(date),initial};
        const auto next=std::get<std::int64_t>(instance->invoke("next_deadline",args,_cancellation));
        require(checkActive()&&next>0&&next<=UINT32_MAX&&(initial?next>=date:next>date));return std::uint32_t(next);
    } catch(const ScriptError &error) {
        cancel();throw ScriptError(error.reason,"NPC dispatch deadline failed: "+_provider);
    } catch(...) {cancel();throw std::runtime_error("NPC dispatch deadline failed: "+_provider);}
}
SessionState prepareNpcWorld(const ContentSet &content,const SessionState &state,ScriptCancellation cancellation) {
    if(state.npcWorld||!state.population)return state;
    NpcMissionDispatchRule rule(content,std::move(cancellation));
    auto result=state;
    result.npcWorld=rule.initialize(*state.population);
    result.validate(content);
    return result;
}
} // namespace HackerElite
