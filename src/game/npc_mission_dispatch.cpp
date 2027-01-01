// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/npc_mission_dispatch.h"
#include "engine/pack_rule.h"
#include "engine/stateless_event.h"
#include "game/access_log.h"
#include "game/access_codes.h"
#include "game/session_random.h"
#include "game/world_population.h"
#include "scripts/extended_math.h"
#include <algorithm>
#include <array>
#include <bit>
#include <set>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto investigatorResolution = "hacker-elite:missions.investigator-resolution";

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
NpcMissionDispatchRule::NpcMissionDispatchRule(const ContentSet &content, ScriptCancellation cancellation,
                                               std::string_view target)
    : _content(&content), _cancellation(std::move(cancellation)), _target(target) {
    const auto selected = content.behavior(_target);
    _provider = selected.provider;
    const auto &exports=selected.declaration.exports;
    const auto matches=[&](const char *key,std::vector<ScriptKind> arguments,ScriptKind result) {
        const auto found=exports.find(key);
        return found!=exports.end()&&found->second.arguments==arguments&&found->second.result==result;
    };
    require(selected.requirements.contains("npc-mission-dispatch-v3")&&!selected.declaration.stateSchema&&exports.size()==4&&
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
        auto instance=_content->activate(_target,std::move(hosts),_cancellation);running=true;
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
NpcInvestigatorChoice NpcMissionDispatchRule::chooseAgent(std::span<const NpcInvestigator> people,SessionRandomState seed) {
    require(people.size()<=SessionActorWorld::maxActors&&seed.valid());
    std::map<std::string_view, bool> names;
    for (const auto &person : people) {
        name(person.name);
        const auto [first, inserted] = names.emplace(person.name, person.mailbox);
        require(inserted || (person.mailbox && first->second));
    }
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
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    const auto &value=person(a[0]);require(value.rating.has_value());return std::int64_t(*value.rating);
                }},
            {"person_status_known",{ScriptKind::Integer},ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a)->ScriptValue{return person(a[0]).status.has_value();}},
            {"person_status",{ScriptKind::Integer},ScriptKind::Integer,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    const auto &value=person(a[0]);require(value.status.has_value());return std::int64_t(*value.status);
                }},
            {"random",{ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Integer,
                [&](std::span<const ScriptValue> a)->ScriptValue {active();return std::int64_t(random.draw(integer(a[0]),integer(a[1])));}}
        };
        auto instance=_content->activate(_target,std::move(hosts),_cancellation);running=true;
        const auto chosen=std::get<std::int64_t>(instance->invoke("choose_agent",{},_cancellation));
        require(checkActive()&&chosen>=-1&&(chosen==-1||std::uint64_t(chosen)<people.size()));running=false;
        return {std::int32_t(chosen),random.state()};
    } catch(const ScriptError &error) {
        cancel();throw ScriptError(error.reason,"NPC investigator selection failed: "+_provider);
    } catch(...) {cancel();throw std::runtime_error("NPC investigator selection failed: "+_provider);}
}
NpcMissionChoice NpcMissionDispatchRule::chooseMission(std::span<const NpcMissionOffer> offers,std::string_view investigator,
    std::int32_t rating,std::uint32_t now,std::uint32_t notificationDate,SessionRandomState seed,
    const NpcMissionAssignment &assign) {
    name(investigator);require(offers.size()<=256&&rating>=0&&now&&notificationDate&&seed.valid());
    std::set<std::uint32_t> ids;
    for(const auto &offer:offers) {
        require(offer.id&&offer.date&&ids.emplace(offer.id).second&&offer.type<=65535&&offer.difficulty<=65535&&
            offer.minimumRating>=0&&offer.minimumRating<=65535);
        if(offer.type==6) {name(offer.hacker);require(offer.hacker.size()<=63);}else require(offer.hacker.empty());
    }
    if(!checkActive())throw std::runtime_error("NPC mission dispatch is inactive");
    std::optional<ScriptFailure> nestedFailure;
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
            {"assign",{ScriptKind::Integer},ScriptKind::Nil,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    const auto &chosen=offer(a[0]);require(!result.mission);result.mission=chosen.id;
                    if(assign)try { random=SessionRandom(assign(chosen.id,random.state())); }
                    catch(const ScriptError &error) {nestedFailure=error.reason;throw;}
                    return {};
                }},
            {"attempt",{ScriptKind::Integer},ScriptKind::Nil,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    active();const auto date=std::get<std::int64_t>(a[0]);
                    require(result.mission&&!result.attemptDate&&date>0&&date<=UINT32_MAX);
                    result.attemptDate=std::uint32_t(date);return {};
                }}
        };
        hosts.insert(hosts.end(),std::make_move_iterator(domain.begin()),std::make_move_iterator(domain.end()));
        auto instance=_content->activate(_target,std::move(hosts),_cancellation);math.begin();running=true;
        const std::array<ScriptValue,4> args{std::int64_t(now),std::int64_t(notificationDate),std::string(investigator),std::int64_t(rating)};
        (void)instance->invoke("choose_mission",args,_cancellation);
        require(checkActive()&&bool(result.mission)==bool(result.attemptDate));running=false;math.end();
        result.randomSeed=random.state();return result;
    } catch(const ScriptError &error) {
        cancel();throw ScriptError(nestedFailure.value_or(error.reason),"NPC mission selection failed: "+_provider);
    } catch(...) {cancel();throw std::runtime_error("NPC mission selection failed: "+_provider);}
}
std::uint32_t NpcMissionDispatchRule::nextDeadline(std::uint32_t date,bool initial) {
    require(date!=0);if(!checkActive())throw std::runtime_error("NPC mission dispatch is inactive");
    try {
        auto instance=_content->activate(_target,{},_cancellation);
        const std::array<ScriptValue,2> args{std::int64_t(date),initial};
        const auto next=std::get<std::int64_t>(instance->invoke("next_deadline",args,_cancellation));
        require(checkActive()&&next>0&&next<=UINT32_MAX&&(initial?next>=date:next>date));return std::uint32_t(next);
    } catch(const ScriptError &error) {
        cancel();throw ScriptError(error.reason,"NPC dispatch deadline failed: "+_provider);
    } catch(...) {cancel();throw ScriptError(ScriptFailure::Runtime,"NPC dispatch deadline failed: "+_provider);}
}
SessionState prepareNpcWorld(const ContentSet &content,const SessionState &state,ScriptCancellation cancellation, bool opening) {
    if(state.npcWorld||!state.population)return state;
    NpcMissionDispatchRule rule(content,std::move(cancellation));
    auto result=state;
    result.npcWorld=rule.initialize(*state.population);
    if (opening && content.behavior(financialRecordTarget).requirements.contains(financialRecordAgentCodeFeature))
        for (const auto &person : result.population->people)
            if (person.agent) result.rememberBornAgentBankCodes(person.id);
    result.validate(content);
    return result;
}
namespace {
constexpr std::string_view assignmentTarget="hacker-elite:missions.npc-assignment";
void assignMission(const ContentSet &content,SessionState &after,PersonId investigator,std::uint32_t missionId,
        NpcDispatchObservation &observation,const ScriptCancellation &cancellation) {
    require(after.missionBoard&&after.npcWorld);
    auto &offers=after.missionBoard->offers;
    const auto found=std::ranges::find(offers,missionId,[](const auto &offer){return offer.mission.id;});
    require(found!=offers.end());const auto mission=found->mission;
    const auto queue=std::ranges::find(after.npcWorld->people,investigator,&SessionNpcPerson::person);
    require(queue!=after.npcWorld->people.end()&&queue->missions.size()<256);
    offers.erase(found);queue->missions.push_back(mission);
    const auto selected=content.behavior(assignmentTarget);
    const auto entry=selected.declaration.exports.find("assign");
    require(selected.requirements.contains("npc-mission-assignment-v1")&&!selected.declaration.stateSchema&&
        selected.declaration.exports.size()==1&&entry!=selected.declaration.exports.end()&&
        entry->second.arguments==std::vector{ScriptKind::Integer,ScriptKind::Integer}&&entry->second.result==ScriptKind::Nil);
    observation.assignment=selected.provider;
    bool running=false,paid=false,linked=false,coded=false;
    SessionRandom random(after.randomSeed);
    const auto active=[&] {
        if(cancellation&&cancellation->load())throw ScriptError(ScriptFailure::Cancelled,"NPC assignment cancelled");
        require(running);
    };
    const auto financial=[&]() -> const SessionPersonFinancial & {
        require(after.financial.has_value());
        const auto person=std::ranges::find(after.financial->people,investigator,&SessionPersonFinancial::person);
        require(person!=after.financial->people.end());return *person;
    };
    std::vector<ScriptHostFunction> hosts{
        {"account_count",{},ScriptKind::Integer,[&](auto)->ScriptValue {active();return std::int64_t(financial().accounts.size());}},
        {"pay",{ScriptKind::Integer,ScriptKind::String},ScriptKind::Nil,[&](std::span<const ScriptValue> args)->ScriptValue {
            active();require(!paid);paid=true;
            const auto amount=integer(args[0]);const auto &person=financial();
            require(person.currentAccount&&*person.currentAccount<person.accounts.size());
            const auto &account=person.accounts[*person.currentAccount];
            const auto bank=std::ranges::find(after.financial->banks,account.bank,&SessionFinancialBank::host);
            require(bank!=after.financial->banks.end());
            auto entries=bank->accounts.entries();const auto value=std::ranges::find(entries,account.number,&FinancialAccount::number);
            require(value!=entries.end());auto *owned=std::get_if<OwnedFinancialAccount>(&value->value);
            require(owned&&owned->person==investigator);
            SessionText description{std::string(assignmentTarget),std::get<std::string>(args[1]),{}};
            auto rendered=formatSessionText(content,"en",description);
            owned->balance=std::bit_cast<std::int32_t>(std::uint32_t(owned->balance)+std::uint32_t(amount));
            owned->logs.append({after.date,"unknown",after.findPerson(investigator)->name,1,0,{std::move(rendered),{},{}}});
            bank->accounts=FinancialBank::restore(std::move(entries),bank->accounts.previousNumber());
            observation.advance=amount;return {};
        }},
        {"links",{},ScriptKind::Nil,[&](auto)->ScriptValue {
            active();require(!linked);linked=true;
            for(const auto &address:mission.links) {
                const auto host=std::ranges::find(after.hosts,address,&SessionHost::address);require(host!=after.hosts.end());
                if(std::ranges::find(queue->links,address)==queue->links.end()) {
                    require(queue->links.size()<256);queue->links.insert(queue->links.begin(),address);++observation.linksAdded;
                }
                if(!host->display)host->display=1;
            }
            return {};
        }},
        {"codes",{},ScriptKind::Nil,[&](auto)->ScriptValue {
            active();require(!coded);coded=true;
            for(const auto &code:mission.codes)if(rememberAccessCode(queue->codes,code))++observation.codesChanged;
            return {};
        }},
        {"random",{ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Integer,
            [&](std::span<const ScriptValue> args)->ScriptValue {active();return std::int64_t(random.draw(integer(args[0]),integer(args[1])));}}
    };
    try {
        auto instance=content.activate(assignmentTarget,std::move(hosts),cancellation);running=true;
        const std::array<ScriptValue,2> args{std::int64_t(mission.payment),std::int64_t(mission.paymentStatus)};
        (void)instance->invoke("assign",args,cancellation);active();running=false;
        after.randomSeed=random.state();after.validate(content);
    } catch(const ScriptError &error) {
        throw ScriptError(error.reason,"NPC mission assignment failed: "+selected.provider);
    } catch(...) {throw std::runtime_error("NPC mission assignment failed: "+selected.provider);}
}
}
void prepareNpcInvestigator(const ContentSet &content, SessionState &after, const CompanyWorldSource &source,
                            NpcDispatchObservation &observed, ScriptCancellation cancellation, std::string_view target) {
    require(after.population && after.npcWorld && after.actorWorld && after.companyWorld);
    std::vector<NpcInvestigator> cohort;
    for (const auto &actor : after.actorWorld->order) {
        const auto facts = after.actorFacts(actor);
        require(facts.has_value());
        bool targetable = false;
        const auto *mailbox = std::get_if<MailboxActor>(&actor);
        if (const auto *person = std::get_if<PersonActor>(&actor))
            targetable = after.findPerson(person->person)->targetable;
        else if (mailbox) {
            const auto company = std::ranges::find(after.companyWorld->companies, mailbox->company, &SessionCompany::name);
            require(company != after.companyWorld->companies.end());
            targetable = company->mailboxTargetable;
        }
        cohort.push_back({std::string(facts->name), targetable, facts->ratings.uplink, facts->status, mailbox != nullptr});
    }
    observed.cohort = cohort.size();
    NpcMissionDispatchRule rule(content, cancellation, target);
    const auto choice = rule.chooseAgent(cohort, after.randomSeed);
    observed.provider = rule.provider();
    after.randomSeed = choice.randomSeed;
    using enum ScriptKind;
    const std::array<ScriptValue, 1> args{choice.person != -1};
    invokeCheckedPackEffect(content, investigatorResolution, "investigator-resolution-v1", {
        {"use_selected", {}, Nil, [&](auto) -> ScriptValue {
            require(!observed.investigator && choice.person != -1);
            const auto *person = std::get_if<PersonActor>(&after.actorWorld->order[choice.person]);
            require(person);
            observed.investigator = person->person;
            return {};
        }},
        {"create_agent", {}, Nil, [&](auto) -> ScriptValue {
            require(!observed.investigator);
            observed.factory = content.behavior(personFactoryTarget).provider;
            auto created = preparePersonCreation(content, after, source, PersonKind::Agent, cancellation);
            observed.investigator = created.person;
            observed.created = true;
            after = std::move(created.state);
            return {};
        }},
    }, cancellation, args);
    require(observed.investigator != 0);
}
NpcDispatchObservation stageNpcMissionDispatch(const ContentSet &content, SessionState &after,
        const WorldSchedule &schedule, std::uint32_t notificationDate, const CompanyWorldSource &source,
        ScriptCancellation cancellation, std::string_view target) {
    using enum ScriptKind;
    constexpr auto flowTarget = "hacker-elite:missions.npc-dispatch-flow";
    const char *stage = "world-history";
    std::string provider;
    std::optional<ScriptFailure> childFailure;
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "NPC dispatch cancelled");
    };
    try {
        stopped();
        after.validate(content);
        schedule.validate();
        require(!after.worldSchedule && after.population && after.npcWorld && after.actorWorld &&
                after.companyWorld && after.missionBoard && notificationDate);

        NpcDispatchObservation observed;
        bool missionSelected = false;
        bool attemptRequested = false;
        stage = "dispatch-flow";
        const auto selected = content.behavior(flowTarget);
        provider = selected.provider;
        const auto &exports = selected.declaration.exports;
        const auto run = exports.find("run");
        require(!selected.declaration.stateSchema && exports.size() == 1 && run != exports.end() &&
                run->second.arguments.empty() && run->second.result == Nil);

        const auto phase = [&](auto operation) {
            return [&, operation](auto) -> ScriptValue {
                try {
                    stopped();
                    auto response = operation();
                    stage = "dispatch-flow";
                    provider = selected.provider;
                    return response;
                } catch (const ScriptError &error) {
                    childFailure = error.reason;
                    throw;
                }
            };
        };
        auto flow = content.activate(flowTarget, {
            {"prepare_investigator", {}, Nil, phase([&]() -> ScriptValue {
                require(observed.investigator == 0);
                stage = "investigator-selection";
                provider = content.behavior(target).provider;
                try {
                    prepareNpcInvestigator(content, after, source, observed, cancellation, target);
                } catch (...) {
                    if (!observed.factory.empty() && !observed.investigator) {
                        stage = "investigator-factory";
                        provider = observed.factory;
                    } else if (!observed.provider.empty()) {
                        stage = "investigator-resolution";
                        provider = content.behavior(investigatorResolution).provider;
                    }
                    throw;
                }
                return {};
            })},
            {"choose_mission", {}, Boolean, phase([&]() -> ScriptValue {
                require(observed.investigator && !std::exchange(missionSelected, true));
                stage = "mission-selection";
                provider = content.behavior(target).provider;
                NpcMissionDispatchRule rule(content, cancellation, target);
                const auto *person = after.findPerson(observed.investigator);
                require(person && person->ratings.uplink);
                std::vector<NpcMissionOffer> offers;
                for (const auto &offer : after.missionBoard->offers)
                    if (!offer.mission.definition)
                        offers.push_back({offer.mission.id, offer.date, offer.mission.type, offer.mission.difficulty,
                                          offer.minimumRating, offer.mission.traceHacker.value_or(""),
                                          offer.mission.npcPriority});
                observed.offers = offers.size();
                const NpcMissionAssignment assign = [&](std::uint32_t mission, SessionRandomState seed) {
                    stage = "mission-assignment";
                    provider = content.behavior(assignmentTarget).provider;
                    after.randomSeed = seed;
                    assignMission(content, after, observed.investigator, mission, observed, cancellation);
                    stage = "attempt-delay";
                    provider = rule.provider();
                    return after.randomSeed;
                };
                const auto mission = rule.chooseMission(offers, person->name, *person->ratings.uplink,
                    after.date, notificationDate, after.randomSeed, assign);
                after.randomSeed = mission.randomSeed;
                observed.mission = mission.mission;
                observed.attemptDate = mission.attemptDate;
                return mission.mission != 0;
            })},
            {"queue_attempt", {}, Nil, phase([&]() -> ScriptValue {
                require(observed.mission && !std::exchange(attemptRequested, true));
                return {};
            })},
        }, cancellation);
        flow->invoke("run", {}, cancellation);
        require(attemptRequested == (observed.mission != 0));
        stage = "validation";
        stopped();
        after.validate(content);
        stopped();
        return observed;
    } catch (const ScriptError &error) {
        throw ScriptError(childFailure.value_or(error.reason),
                          std::string("NPC mission dispatch failed: ") + stage + " provider=" +
                              (provider.empty() ? "none" : provider));
    } catch (...) {
        throw ScriptError(ScriptFailure::Runtime,
                          std::string("NPC mission dispatch failed: ") + stage + " provider=" +
                              (provider.empty() ? "none" : provider));
    }
}

void queueNpcAttempt(const ContentSet &content, const SessionState &candidate, WorldSchedule &schedule,
                     NpcAttemptRequest request, const ScriptCancellation &cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "NPC attempt scheduling cancelled");
    };
    stopped();
    const auto *person = candidate.findPerson(request.investigator);
    if (!person || !candidate.npcWorld || !request.mission || !request.deadline)
        throw std::runtime_error("NPC attempt lacks a prepared assignment or deadline");
    const auto &people = candidate.npcWorld->people;
    const auto owner = std::ranges::find(people, request.investigator, &SessionNpcPerson::person);
    if (owner == people.end() ||
        std::ranges::find(owner->missions, request.mission, &SessionMission::id) == owner->missions.end())
        throw std::runtime_error("NPC attempt requires the investigator's assigned mission");
    const auto &event = request.event;
    PackEvent attempt{std::string(event.owner), std::string(event.name), person->name, true};
    if (registeredEventEffect(content, attempt) != npcAttemptEventName)
        throw std::runtime_error("Event does not register an NPC attempt effect");
    validateStatelessEventPayload(content, statelessEventTarget(event.owner, event.name), attempt.payload, cancellation);
    schedule.insertPack(request.deadline, std::move(attempt));
    schedule.validate();
    stopped();
}

void queueNpcDispatchAttempt(const ContentSet &content, const SessionState &candidate, WorldSchedule &schedule,
                             const NpcDispatchObservation &observation, const ScriptCancellation &cancellation,
                             PackBehaviorId event) {
    const auto diagnostic = [&] {
        return "NPC mission dispatch failed: attempt-scheduling provider=" +
            content.behavior("hacker-elite:missions.npc-dispatch-flow").provider;
    };
    try {
        queueNpcAttempt(content, candidate, schedule,
                        {event, observation.investigator, observation.mission, observation.attemptDate}, cancellation);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, diagnostic());
    } catch (...) {
        throw ScriptError(ScriptFailure::Runtime, diagnostic());
    }
}

NpcMissionDispatchCandidate prepareNpcMissionDispatch(const ContentSet &content, const SessionState &state,
        const WorldSchedule &schedule, std::uint32_t notificationDate, const CompanyWorldSource &source,
        ScriptCancellation cancellation) {
    NpcMissionDispatchCandidate result{state, schedule, {}};
    result.observation = stageNpcMissionDispatch(content, result.state, result.schedule, notificationDate, source, cancellation);
    if (result.observation.mission)
        queueNpcDispatchAttempt(content, result.state, result.schedule, result.observation, cancellation);
    return result;
}
} // namespace HackerElite
