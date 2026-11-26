// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/npc_connection.h"
#include "game/access_log_rule.h"
#include "game/session_random.h"
#include <algorithm>
#include <array>
#include <exception>
#include <set>

namespace HackerElite {
namespace {
void require(bool value) { if (!value) throw std::runtime_error("Invalid NPC connection operation"); }
std::int32_t integer(const ScriptValue &value) {
    const auto n=std::get<std::int64_t>(value);require(n>=INT32_MIN&&n<=INT32_MAX);return std::int32_t(n);
}
std::size_t index(const ScriptValue &value,std::size_t count) {
    const auto n=std::get<std::int64_t>(value);require(n>=0&&std::uint64_t(n)<count);return std::size_t(n);
}
}
NpcConnectionCandidate prepareNpcConnection(const ContentSet &content,const SessionState &state,
        PersonId personId,std::string_view target,const CompanyWorldSource &source,ScriptCancellation cancellation) {
    const char *stage="history";std::string provider;
    const auto stopped=[&] {
        if(cancellation&&cancellation->load())throw ScriptError(ScriptFailure::Cancelled,"NPC connection cancelled");
    };
    try {
        stopped();state.validate(content);
        const auto *captured=state.findPerson(personId);
        require(captured&&captured->ratings.uplink&&state.companyWorld&&state.findHost(target));
        const auto selected=content.behavior(npcConnectionTarget);provider=selected.provider;
        const auto entry=selected.declaration.exports.find("establish");
        const bool hasTraceAction = selected.requirements.contains("npc-connection-v2");
        require((hasTraceAction || selected.requirements.contains("npc-connection-v1")) && !selected.declaration.stateSchema &&
            selected.declaration.exports.size()==1&&entry!=selected.declaration.exports.end()&&
            entry->second.arguments==std::vector{ScriptKind::Integer,ScriptKind::String}&&entry->second.result==ScriptKind::Nil);
        NpcConnectionCandidate result{state,{}};auto &after=result.state;auto &observed=result.observation;
        observed.provider=provider;
        SessionRandom random(state.randomSeed);AccessLogRule logs(content,cancellation);observed.logs=logs.provider();
        enum class Phase { Start,Routing,Connected,Disconnected,Finished };
        Phase phase=Phase::Start;bool running=false;
        std::optional<std::size_t> cleanup;
        std::optional<std::vector<AccessLogPair>> edited;
        std::exception_ptr childFailure;
        const char *failedStage=nullptr;std::string failedProvider;
        const auto rethrowChild=[&] {stage=failedStage;provider=failedProvider;std::rethrow_exception(childFailure);};
        const auto active=[&] {stopped();require(running&&phase!=Phase::Finished);};
        const auto person=[&]() -> SessionPerson & {auto *value=after.findPerson(personId);require(value);return *value;};
        const auto route=[&]() -> std::vector<std::string> & {require(person().connection.has_value());return person().connection->route;};
        const auto destinationSecurity = [&]() -> const SecurityComputer & {
            active();
            require(phase == Phase::Routing && route().size() >= 2);
            const auto *destination = after.computerAt(route().back());
            require(destination);
            return destination->security;
        };
        const auto computer=[&](const ScriptValue &value) -> const SessionComputer & {
            active();return after.companyWorld->computers[index(value,after.companyWorld->computers.size())];
        };
        const auto bank=[&]() -> std::vector<AccessLogPair> & {
            active();require(phase==Phase::Connected&&cleanup&&edited);return *edited;
        };
        const auto slot=[&](const ScriptValue &value) {return index(value,bank().size());};
        const auto log=[&](const ScriptValue &value) -> const AccessLog & {
            const auto &entry=bank()[slot(value)];require(entry.visible.has_value());return *entry.visible;
        };
        const auto date=[&](const ScriptValue &value) {
            const auto n=std::get<std::int64_t>(value);require(n>0&&n<=UINT32_MAX);return std::uint32_t(n);
        };
        const auto edit=[&](const ScriptValue &value,std::optional<AccessLog> entry) {
            const auto at=slot(value);require(!entry||bank()[at].original);
            if(entry)entry->validate();bank()[at].visible=std::move(entry);++observed.edits;
        };
        const auto nested=[&](const char *next,std::string selectedProvider,auto action) {
            stage=next;provider=std::move(selectedProvider);
            try {action();}catch(...) {if(!childFailure) {childFailure=std::current_exception();failedStage=stage;failedProvider=provider;}throw;}
            stage="policy";provider=observed.provider;
        };
        const auto writeLogs=[&](AccessLogEvent event) {
            std::size_t before=0;for(const auto &value:after.companyWorld->computers)if(value.logs)before+=value.logs->entries().size();
            nested(event==AccessLogEvent::Connect?"connect-logs":"disconnect-logs",logs.provider(),[&] {
                (void)logs.evaluate(after,event,AccessLogContext{.actor=PersonActor{personId}});
            });
            std::size_t count=0;for(const auto &value:after.companyWorld->computers)if(value.logs)count+=value.logs->entries().size();
            observed.appended+=count-before;
        };
        std::vector<ScriptHostFunction> hosts{
            {"reset",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                active();require(phase==Phase::Start||phase==Phase::Disconnected);
                person().connection=SessionActorConnection{0,0,{person().localHost}};
                phase=phase==Phase::Start?Phase::Routing:Phase::Finished;return {};
            }},
            {"hop",{ScriptKind::String},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
                active();require(phase==Phase::Routing);const auto &address=std::get<std::string>(a[0]);require(after.findHost(address));
                if(std::ranges::find(route(),address)==route().end()) {require(route().size()<WorldSecurity::maxRoute);route().push_back(address);}return {};
            }},
            {"route_count",{},ScriptKind::Integer,[&](auto)->ScriptValue {active();return std::int64_t(route().size());}},
            {"route_address",{ScriptKind::Integer},ScriptKind::String,[&](std::span<const ScriptValue> a)->ScriptValue {
                active();return route()[index(a[0],route().size())];
            }},
            {"trace_speed",{},ScriptKind::Integer,[&](auto)->ScriptValue {
                return std::int64_t(destinationSecurity().speed);
            }},
            {"connect",{ScriptKind::Boolean},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
                active();require(phase==Phase::Routing&&route().size()>=2&&after.computerAt(route().back()));
                person().remoteHost=route().back();person().connection->trace=std::get<bool>(a[0]);person().connection->cursor=0;
                observed.route=route();writeLogs(AccessLogEvent::Connect);phase=Phase::Connected;return {};
            }},
            {"disconnect",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                active();require(phase==Phase::Connected);
                if(edited) {after.companyWorld->computers[*cleanup].logs=AccessLogBank::restore(std::move(*edited));edited.reset();}
                writeLogs(AccessLogEvent::Disconnect);
                person().remoteHost=person().localHost;person().connection->trace=0;person().connection->cursor=0;phase=Phase::Disconnected;return {};
            }},
            {"computer_count",{},ScriptKind::Integer,[&](auto)->ScriptValue {active();return std::int64_t(after.companyWorld->computers.size());}},
            {"computer_text",{ScriptKind::Integer,ScriptKind::String},ScriptKind::String,[&](std::span<const ScriptValue> a)->ScriptValue {
                const auto &value=computer(a[0]);const auto &key=std::get<std::string>(a[1]);
                if(key=="address")return value.address;if(key=="name")return value.name;require(key=="company");return value.company;
            }},
            {"computer_type",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue {return std::int64_t(computer(a[0]).security.type);}},
            {"computer_running",{ScriptKind::Integer},ScriptKind::Boolean,[&](std::span<const ScriptValue> a)->ScriptValue {return computer(a[0]).running;}},
            {"computer_targetable",{ScriptKind::Integer},ScriptKind::Boolean,[&](std::span<const ScriptValue> a)->ScriptValue {
                const auto *value=after.findHost(computer(a[0]).address);require(value&&value->targetable.has_value());return *value->targetable;
            }},
            {"computer_compare",{ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue {
                const auto compared=computer(a[0]).name.compare(computer(a[1]).name);return std::int64_t((compared>0)-(compared<0));
            }},
            {"company_count",{},ScriptKind::Integer,[&](auto)->ScriptValue {active();return std::int64_t(after.companyWorld->companies.size());}},
            {"company_name",{ScriptKind::Integer},ScriptKind::String,[&](std::span<const ScriptValue> a)->ScriptValue {
                active();return after.companyWorld->companies[index(a[0],after.companyWorld->companies.size())].name;
            }},
            {"company_type",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue {
                active();return std::int64_t(after.companyWorld->companies[index(a[0],after.companyWorld->companies.size())].type);
            }},
            {"company_compare",{ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue {
                active();const auto &values=after.companyWorld->companies;
                const auto compared=values[index(a[0],values.size())].name.compare(values[index(a[1],values.size())].name);return std::int64_t((compared>0)-(compared<0));
            }},
            {"internal_services",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue {
                active();require(phase==Phase::Routing);const auto company=after.companyWorld->companies[index(a[0],after.companyWorld->companies.size())].name;
                observed.factory=content.behavior(internalServicesFactoryTarget).provider;
                nested("relay-creation",observed.factory,[&] {
                    after.randomSeed=random.state();auto created=prepareInternalServices(content,after,company,source,cancellation);
                    after=std::move(created.state);random=SessionRandom(after.randomSeed);++observed.computersAdded;
                });
                return std::int64_t(after.companyWorld->computers.size()-1);
            }},
            {"location_count",{},ScriptKind::Integer,[&](auto)->ScriptValue {active();return std::int64_t(after.hosts.size());}},
            {"location",{ScriptKind::Integer},ScriptKind::String,[&](std::span<const ScriptValue> a)->ScriptValue {active();return after.hosts[index(a[0],after.hosts.size())].address;}},
            {"location_compare",{ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue {
                active();const auto compared=after.hosts[index(a[0],after.hosts.size())].address.compare(after.hosts[index(a[1],after.hosts.size())].address);return std::int64_t((compared>0)-(compared<0));
            }},
            {"random",{ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue {
                active();return std::int64_t(random.draw(integer(a[0]),integer(a[1])));
            }},
            {"bank",{ScriptKind::Integer},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
                active();require(phase==Phase::Connected&&!cleanup);const auto hop=index(a[0],route().size());
                const auto address = after.computerAddressAt(route()[hop]);
                const auto &computers = after.companyWorld->computers;
                const auto found = std::ranges::find(computers, address, &SessionComputer::address);
                require(found!=computers.end()&&found->logs.has_value());cleanup=std::size_t(found-computers.begin());edited=found->logs->entries();observed.cleanupHop=std::int32_t(hop);return {};
            }},
            {"count",{},ScriptKind::Integer,[&](auto)->ScriptValue {return std::int64_t(bank().size());}},
            {"present",{ScriptKind::Integer},ScriptKind::Boolean,[&](std::span<const ScriptValue> a)->ScriptValue {return bank()[slot(a[0])].visible.has_value();}},
            {"date",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue {return std::int64_t(log(a[0]).date);}},
            {"source",{ScriptKind::Integer},ScriptKind::String,[&](std::span<const ScriptValue> a)->ScriptValue {return log(a[0]).source;}},
            {"owner",{ScriptKind::Integer},ScriptKind::String,[&](std::span<const ScriptValue> a)->ScriptValue {return log(a[0]).owner;}},
            {"matches",{ScriptKind::Integer,ScriptKind::String},ScriptKind::Boolean,[&](std::span<const ScriptValue> a)->ScriptValue {
                const auto &value=bank()[slot(a[0])].visible;
                return value&&value->owner==person().name&&value->source==std::get<std::string>(a[1]);
            }},
            {"different_source",{ScriptKind::Integer,ScriptKind::String},ScriptKind::Boolean,[&](std::span<const ScriptValue> a)->ScriptValue {
                const auto &value=bank()[slot(a[0])].visible;return value&&value->source!=std::get<std::string>(a[1]);
            }},
            {"investigator",{},ScriptKind::String,[&](auto)->ScriptValue {active();return person().name;}},
            {"replace",{ScriptKind::Integer,ScriptKind::Integer,ScriptKind::String,ScriptKind::String,ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
                AccessLog value{date(a[1]),std::get<std::string>(a[2]),std::get<std::string>(a[3]),integer(a[4]),integer(a[5]),{}};edit(a[0],std::move(value));return {};
            }},
            {"copy",{ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
                auto value=log(a[1]);value.date=date(a[2]);value.suspicious=integer(a[3]);edit(a[0],std::move(value));return {};
            }},
            {"clear",{ScriptKind::Integer},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {edit(a[0],{});return {};}},
            {"set_data",{ScriptKind::Integer,ScriptKind::Integer,ScriptKind::String},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
                auto value=log(a[0]);value.data[index(a[1],3)]=std::get<std::string>(a[2]);edit(a[0],std::move(value));return {};
            }},
            {"file_access_text",{},ScriptKind::String,[&](auto)->ScriptValue {
                active();return content.lookup(npcConnectionTarget,"en","org.hackerelite.base:access-log.file-access").message.text;
            }}
        };
        if (hasTraceAction) {
            hosts.push_back({"trace_action", {}, ScriptKind::Integer, [&](auto) -> ScriptValue {
                return std::int64_t(destinationSecurity().action);
            }});
        }
        stage="policy";
        auto instance=content.activate(npcConnectionTarget,std::move(hosts),cancellation);running=true;
        const std::array<ScriptValue,2> args{std::int64_t(*captured->ratings.uplink),std::string(target)};
        try {(void)instance->invoke("establish",args,cancellation);}catch(...) {if(childFailure)rethrowChild();throw;}
        if(childFailure)rethrowChild();
        running=false;stopped();require(phase==Phase::Finished);after.randomSeed=random.state();after.validate(content);return result;
    } catch(const ScriptError &error) {
        throw NpcConnectionError(error.reason,stage,provider.empty()?"none":provider);
    } catch(...) {throw NpcConnectionError(ScriptFailure::Runtime,stage,provider.empty()?"none":provider);}
}
}
