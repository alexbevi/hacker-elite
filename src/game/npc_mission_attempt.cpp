// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/npc_mission_attempt.h"
#include "game/caught_immediate.h"
#include "game/caught_response.h"
#include "game/caught_legal.h"
#include "game/mission_generation.h"
#include <array>
#include <exception>
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
void require(bool value) { if (!value) throw std::runtime_error("Invalid NPC attempt scope"); }
}
std::string_view npcAttemptOutcomeName(NpcAttemptOutcome outcome) noexcept {
    switch (outcome) {
    case NpcAttemptOutcome::Empty: return "empty";
    case NpcAttemptOutcome::Exhausted: return "exhausted";
    case NpcAttemptOutcome::Skipped: return "admission-skipped";
    case NpcAttemptOutcome::Caught: return "caught";
    case NpcAttemptOutcome::Ignored: return "ignored";
    case NpcAttemptOutcome::FilesStolen: return "files-stolen";
    case NpcAttemptOutcome::FilesDeleted: return "files-deleted";
    case NpcAttemptOutcome::Retained: return "retained";
    case NpcAttemptOutcome::FileConsequences: return "file-consequences";
    case NpcAttemptOutcome::MoneyTransferred: return "money-transferred";
    case NpcAttemptOutcome::TransferRefused: return "transfer-refused";
    case NpcAttemptOutcome::MoneyConsequences: return "money-consequences";
    case NpcAttemptOutcome::ComputerStopped: return "computer-stopped";
    }
    return "unknown";
}
NpcMissionAttemptCandidate prepareNpcMissionAttempt(const ContentSet &content, const SessionState &state,
        const WorldSchedule &sourceSchedule, std::string_view investigator,
        const SecurityResetSource &source, const CaughtPlayerDisconnect &disconnectPlayer, ScriptCancellation cancellation,
        const CompanyWorldSource &worldSource) {
    const char *stage = "world-history";
    std::string provider;
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled,"NPC attempt cancelled");
    };
    try {
        stopped(); state.validate(content); sourceSchedule.validate(); require(state.population && state.npcWorld && !state.worldSchedule);
        stage = "investigator";
        const auto person = std::ranges::find(state.population->people,investigator,&SessionPerson::name);
        require(person != state.population->people.end());
        const auto pending = std::ranges::find(state.npcWorld->people,person->id,&SessionNpcPerson::person);
        require(pending != state.npcWorld->people.end());
        NpcMissionAttemptCandidate result{state,sourceSchedule,{}};
        result.observation.investigator=person->id;
        if (pending->missions.empty()) { stopped(); return result; }
        const auto mission = pending->missions.front();
        result.observation.mission = mission.id;
        result.observation.outcome=NpcAttemptOutcome::Ignored;
        const auto selected=content.behavior(npcMissionAttemptTarget);result.observation.policy=selected.provider;
        stage="attempt-contract";provider=selected.provider;
        const auto entry=selected.declaration.exports.find("attempt");
        require(selected.requirements.contains("npc-mission-attempt-v1")&&!selected.declaration.stateSchema&&
            selected.declaration.exports.size()==1&&entry!=selected.declaration.exports.end()&&
            entry->second.arguments==std::vector{ScriptKind::Integer,ScriptKind::String}&&entry->second.result==ScriptKind::Boolean);
        bool running=false,traced=false,established=false,formatted=false,settled=false;
        std::exception_ptr childFailure;
        const char *failedStage=nullptr;std::string failedProvider;
        const auto rethrowChild=[&] {stage=failedStage;provider=failedProvider;std::rethrow_exception(childFailure);};
        const auto active=[&] {stopped();require(running);};
        const auto nested=[&](const char *next,std::string selectedProvider,auto action) {
            active();
            const auto parentStage = std::exchange(stage, next);
            auto parentProvider = std::exchange(provider, std::move(selectedProvider));
            try {
                action();
            } catch (...) {
                if (!childFailure) {
                    childFailure = std::current_exception();
                    failedStage = stage;
                    failedProvider = provider;
                }
                throw;
            }
            stage = parentStage;
            provider = std::move(parentProvider);
        };
        const auto traceAttempt=[&] {
            require(mission.type == 6);
            stage = "investigator-rank"; require(person->ratings.uplink.has_value());
            stage = "first-link"; require(!mission.links.empty() && mission.traceHacker);
            result.observation.target = mission.links.front();
            stage = "log-attempt";
            LogTraceRule rule(content,cancellation);
            provider = rule.provider(); result.observation.provider = provider;
            auto trace = rule.attempt(result.state,*mission.traceHacker,mission.links.front(),*person->ratings.uplink);
            stage = "target-evidence-unavailable";
            require(trace.stop == LogTraceAttemptStop::Attributed || trace.stop == LogTraceAttemptStop::Exhausted);
            auto &after = result.state;
            for (auto &bank : trace.banks) {
                const auto computer = std::ranges::find(after.companyWorld->computers,bank.address,&SessionComputer::address);
                require(computer != after.companyWorld->computers.end()); computer->logs = std::move(bank.bank);
            }
            result.observation.trace = std::move(trace.observations);
            result.observation.slot = trace.slot;
            result.observation.culprit = trace.person;
            result.observation.outcome = NpcAttemptOutcome::Exhausted;
            if (trace.stop == LogTraceAttemptStop::Attributed) {
                stage = "attribution";
                require(after.actorWorld && trace.person >= 0 && std::size_t(trace.person) < after.actorWorld->order.size());
                const auto actor = after.actorWorld->order[trace.person];
                const auto facts = after.actorFacts(actor); require(facts && facts->name.size() <= 63);
                auto queue = std::ranges::find(after.npcWorld->people,person->id,&SessionNpcPerson::person);
                queue->missions.front().traceHacker = facts->name;
                stage = "culprit-status"; require(facts->status.has_value());
                result.observation.outcome = NpcAttemptOutcome::Skipped;
                const auto status = *facts->status;
                constexpr auto flowTarget = "hacker-elite:missions.npc-trace-consequences";
                const auto flow = content.behavior(flowTarget);
                nested("trace-consequences", flow.provider, [&] {
                    using enum ScriptKind;
                    const auto &exports = flow.declaration.exports;
                    const auto run = exports.find("run");
                    require(!flow.declaration.stateSchema && exports.size() == 1 && run != exports.end() &&
                            run->second.arguments.empty() && run->second.result == Nil);

                    enum class Step { Admission, Prefix, Connection, Response, Legal, Done };
                    auto next = Step::Admission;
                    std::string_view target;
                    const auto effect = [&](Step current, Step following, const char *name,
                                            std::string_view behavior, auto apply) {
                        return [&, current, following, name, behavior, apply](auto) -> ScriptValue {
                            require(next == current);
                            nested(name, content.behavior(behavior).provider, apply);
                            next = following;
                            return {};
                        };
                    };
                    auto script = content.activate(flowTarget, {
                        {"caught_allowed", {}, Boolean, [&](auto) -> ScriptValue {
                            require(next == Step::Admission);
                            result.observation.admission = content.behavior(caughtImmediateTarget).provider;
                            bool allowed = false;
                            nested("caught-admission", result.observation.admission, [&] {
                                allowed = traceCaughtAllowed(content, status, cancellation);
                            });
                            next = allowed ? Step::Prefix : Step::Done;
                            return allowed;
                        }},
                        {"apply_prefix", {}, Nil, effect(Step::Prefix, Step::Connection,
                            "caught-prefix", caughtImmediateTarget, [&] {
                                target = state.computerAddressAt(mission.links.front());
                                after = prepareCaughtImmediate(content, after, actor, target, cancellation);
                            })},
                        {"apply_connection", {}, Nil, effect(Step::Connection, Step::Response,
                            "caught-connection", caughtResponseTarget, [&] {
                                after = prepareCaughtConnection(content, after, actor, target, disconnectPlayer, cancellation);
                            })},
                        {"apply_response", {}, Nil, effect(Step::Response, Step::Legal,
                            "caught-response", caughtResponseTarget, [&] {
                                after = prepareCaughtResponse(content, after, actor, target, source, cancellation);
                            })},
                        {"apply_legal", {}, Nil, effect(Step::Legal, Step::Done,
                            "caught-legal", caughtLegalTarget, [&] {
                                result.schedule = prepareCaughtLegal(content, after, result.schedule, actor, target, cancellation);
                                result.observation.caught = true;
                                result.observation.outcome = NpcAttemptOutcome::Caught;
                            })},
                    }, cancellation);
                    script->invoke("run", {}, cancellation);
                    require(next == Step::Admission || next == Step::Prefix || next == Step::Done);
                });
            }
        };
        std::vector<ScriptHostFunction> hosts{
            {"trace",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                active();require(!traced);traced=true;
                nested("trace-attempt",selected.provider,traceAttempt);return {};
            }},
            {"establish",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                active();require(!established);established=true;
                nested("connection",content.behavior(npcConnectionTarget).provider,[&] {
                    const auto &target=mission.type==8?mission.data:mission.target;
                    if(mission.type==8)require(result.state.computerAt(target));
                    auto connected=prepareNpcConnection(content,result.state,person->id,target,worldSource,cancellation);
                    result.state=std::move(connected.state);result.observation.connection=std::move(connected.observation);
                });return {};
            }},
            {"shutdown",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                active();require(mission.type==8&&!result.observation.runningBefore.has_value());
                const auto address = result.state.computerAddressAt(mission.data);
                const auto computer = std::ranges::find(result.state.companyWorld->computers, address, &SessionComputer::address);
                require(computer!=result.state.companyWorld->computers.end());
                result.observation.runningBefore=computer->running;computer->running=false;
                result.observation.target=mission.data;result.observation.outcome=NpcAttemptOutcome::ComputerStopped;return {};
            }},
            {"format",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                active();require(!formatted&&(mission.type==1||mission.type==2));formatted=true;
                const auto address = result.state.computerAddressAt(mission.target);
                auto found = std::ranges::find(result.state.hosts, address, &SessionHost::address);
                require(found!=result.state.hosts.end()&&found->files.has_value());auto &bank=*found->files;
                result.observation.filesRemoved=std::ranges::count_if(bank.entries(),[](const auto &file){return file.has_value();});
                bank.format();
                result.observation.outcome=NpcAttemptOutcome::FilesDeleted;result.observation.target=mission.target;return {};
            }},
            {"transfer",{},ScriptKind::Boolean,[&](auto)->ScriptValue {
                active();require(!settled&&mission.type==7&&mission.accountChange);settled=true;
                result.observation.settlementProvider=content.behavior(bankTransferTarget).provider;
                nested("transfer",result.observation.settlementProvider,[&] {
                    const auto &objective=*mission.accountChange;
                    stage="transfer-source";require(result.state.financialAccount(objective.source).has_value());
                    stage="transfer-settlement";
                    auto transfer=prepareNpcBankTransfer(content,result.state,{objective.source,objective.destination,objective.amount,person->id},cancellation);
                    stage="transfer-unavailable";require(transfer.outcome!=BankTransferOutcome::Unsupported);
                    result.observation.settlement=transfer.outcome;result.observation.target=mission.target;
                    if(transfer.outcome==BankTransferOutcome::Transferred) {
                        require(transfer.state.has_value());result.state=std::move(*transfer.state);
                        result.observation.outcome=NpcAttemptOutcome::MoneyTransferred;
                    }else {require(!transfer.state);result.observation.outcome=NpcAttemptOutcome::TransferRefused;}
                });return *result.observation.settlement==BankTransferOutcome::Transferred;
            }},
            {"money_completed",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                active();require(!result.observation.completed&&mission.type==7&&mission.accountChange);
                result.observation.completed=true;result.observation.completionProvider=content.behavior(missionGenerationTarget).provider;
                nested("transfer-consequence",result.observation.completionProvider,[&] {
                    const auto &objective=*mission.accountChange;MissionGeneration generation(content,cancellation);
                    auto completed=generation.npcMoneyTransferred(result.state,{objective.source,objective.destination,objective.amount},person->id);
                    result.state=std::move(completed.state);result.observation.completion=completed.result;result.observation.target=mission.target;
                    if(!result.observation.settlement)result.observation.outcome=NpcAttemptOutcome::MoneyConsequences;
                });return {};
            }},
            {"file_completed",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                active();require(!result.observation.completed);result.observation.completed=true;
                result.observation.completionProvider=content.behavior(missionGenerationTarget).provider;
                nested("file-consequence",result.observation.completionProvider,[&] {
                    MissionGeneration generation(content,cancellation);
                    auto completed=generation.fileCompleted(result.state,mission,person->id,source);
                    result.state=std::move(completed.state);result.observation.completion=completed.result;
                    result.observation.target=mission.target;
                    result.observation.outcome=mission.type==1?NpcAttemptOutcome::FilesStolen:
                        formatted?NpcAttemptOutcome::FilesDeleted:NpcAttemptOutcome::FileConsequences;
                });return {};
            }}
        };
        stage="attempt-policy";provider=selected.provider;
        auto instance=content.activate(npcMissionAttemptTarget,std::move(hosts),cancellation);running=true;
        const std::array<ScriptValue,2> args{std::int64_t(mission.type),mission.data};
        ScriptValue consumed;
        try {consumed=instance->invoke("attempt",args,cancellation);}catch(...) {if(childFailure)rethrowChild();throw;}
        if(childFailure)rethrowChild();
        running=false;stopped();result.observation.consumed=std::get<bool>(consumed);
        auto &after=result.state;
        stage = "queue-head";
        const auto queue = std::ranges::find(after.npcWorld->people,person->id,&SessionNpcPerson::person);
        require(queue != after.npcWorld->people.end() && !queue->missions.empty() && queue->missions.front().id == mission.id);
        if(result.observation.consumed)queue->missions.erase(queue->missions.begin());
        else result.observation.outcome=NpcAttemptOutcome::Retained;
        stage = "validation"; stopped(); after.validate(content); result.schedule.validate(); stopped(); return result;
    } catch (const NpcConnectionError &error) {
        throw ScriptError(error.reason,"NPC mission attempt failed: connection/"+error.stage+" provider="+error.provider);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason,std::string("NPC mission attempt failed: ")+stage+" provider="+(provider.empty()?"none":provider));
    } catch (...) {
        throw ScriptError(ScriptFailure::Runtime,
                          std::string("NPC mission attempt failed: ") + stage + " provider=" +
                              (provider.empty() ? "none" : provider));
    }
}
}
