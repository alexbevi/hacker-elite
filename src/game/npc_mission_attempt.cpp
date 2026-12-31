// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/npc_mission_attempt.h"
#include "game/caught_consequences.h"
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
    case NpcAttemptOutcome::QueueDeclined: return "queue-declined";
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
NpcAttemptObservation stageNpcMissionAttempt(const ContentSet &content, SessionState &state,
        WorldSchedule &schedule, std::string_view investigator,
        const SecurityResetSource &source, const CaughtPlayerDisconnect &disconnectPlayer, ScriptCancellation cancellation,
        const CompanyWorldSource &worldSource, NpcAttemptRules rules) {
    const char *stage = "world-history";
    std::string provider;
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled,"NPC attempt cancelled");
    };
    try {
        stopped(); state.validate(content); schedule.validate(); require(state.population && state.npcWorld && !state.worldSchedule);
        stage = "investigator";
        const auto person = std::ranges::find(state.population->people,investigator,&SessionPerson::name);
        require(person != state.population->people.end());
        const auto pending = std::ranges::find(state.npcWorld->people,person->id,&SessionNpcPerson::person);
        require(pending != state.npcWorld->people.end());
        NpcAttemptObservation observed{};
        observed.investigator = person->id;
        stage = "queue-selection";
        const auto queueRule = content.behavior(rules.queue);
        provider = queueRule.provider;
        const auto &missions = pending->missions;
        const bool mayDecline = queueRule.requirements.contains("npc-attempt-queue-selection-v2");
        if (!mayDecline && missions.empty()) {
            stopped();
            return observed;
        }
        const auto &queueExports = queueRule.declaration.exports;
        const auto select = queueExports.find("select");
        using enum ScriptKind;
        require(queueRule.requirements.contains("npc-attempt-queue-selection-v1") &&
                !queueRule.declaration.stateSchema && queueExports.size() == 1 &&
                select != queueExports.end() && select->second.arguments == std::vector{Integer} &&
                select->second.result == Integer);
        const auto indexOf = [&missions](std::int64_t slot) {
            require(slot > 0 && std::uint64_t(slot) <= missions.size());
            return std::size_t(slot - 1);
        };
        const std::array<ScriptValue, 1> queueFacts{std::int64_t(missions.size())};
        const auto slot = [&] {
            bool selecting = false;
            auto rule = content.activate(rules.queue, {
                {"mission_type", {Integer}, Integer, [&](auto args) -> ScriptValue {
                    require(selecting);
                    return std::int64_t(missions[indexOf(std::get<std::int64_t>(args[0]))].type);
                }},
            }, cancellation);
            selecting = true;
            return std::get<std::int64_t>(rule->invoke("select", queueFacts, cancellation));
        }();
        if (mayDecline && slot == 0) {
            if (!missions.empty()) observed.outcome = NpcAttemptOutcome::QueueDeclined;
            stopped();
            return observed;
        }
        const auto mission = missions[indexOf(slot)];
        const auto target = rules.attempt;
        const auto rank = person->ratings.uplink;
        observed.mission = mission.id;
        observed.outcome=NpcAttemptOutcome::Ignored;
        const auto selected=content.behavior(target);observed.policy=selected.provider;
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
            stage = "investigator-rank"; require(rank.has_value());
            stage = "first-link"; require(!mission.links.empty() && mission.traceHacker);
            observed.target = mission.links.front();
            stage = "log-attempt";
            LogTraceRule rule(content,cancellation);
            provider = rule.provider(); observed.provider = provider;
            auto trace = rule.attempt(state,*mission.traceHacker,mission.links.front(),*rank);
            stage = "target-evidence-unavailable";
            require(trace.stop == LogTraceAttemptStop::Attributed || trace.stop == LogTraceAttemptStop::Exhausted);
            for (auto &bank : trace.banks) {
                const auto computer = std::ranges::find(state.companyWorld->computers,bank.address,&SessionComputer::address);
                require(computer != state.companyWorld->computers.end()); computer->logs = std::move(bank.bank);
            }
            observed.trace = std::move(trace.observations);
            observed.slot = trace.slot;
            observed.culprit = trace.person;
            observed.outcome = NpcAttemptOutcome::Exhausted;
            if (trace.stop == LogTraceAttemptStop::Attributed) {
                stage = "attribution";
                require(state.actorWorld && trace.person >= 0 && std::size_t(trace.person) < state.actorWorld->order.size());
                const auto actor = state.actorWorld->order[trace.person];
                const auto facts = state.actorFacts(actor); require(facts && facts->name.size() <= 63);
                auto queue = std::ranges::find(state.npcWorld->people,observed.investigator,&SessionNpcPerson::person);
                require(queue != state.npcWorld->people.end());
                const auto assignment = std::ranges::find(queue->missions, observed.mission, &SessionMission::id);
                require(assignment != queue->missions.end());
                assignment->traceHacker = facts->name;
                stage = "culprit-status"; require(facts->status.has_value());
                observed.outcome = NpcAttemptOutcome::Skipped;
                auto caught = applyCaughtConsequences(content, state,
                    {npcTraceConsequencesTarget, actor, mission.links.front(), facts->status},
                    source, disconnectPlayer, cancellation, &schedule);
                observed.admission = std::move(caught.admissionProvider);
                if (caught.applied) {
                    observed.caught = true;
                    observed.outcome = NpcAttemptOutcome::Caught;
                }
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
                    if(mission.type==8)require(state.computerAt(target));
                    auto connected=prepareNpcConnection(content,state,observed.investigator,target,worldSource,cancellation);
                    state=std::move(connected.state);observed.connection=std::move(connected.observation);
                });return {};
            }},
            {"shutdown",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                active();require(mission.type==8&&!observed.runningBefore.has_value());
                const auto address = state.computerAddressAt(mission.data);
                const auto computer = std::ranges::find(state.companyWorld->computers, address, &SessionComputer::address);
                require(computer!=state.companyWorld->computers.end());
                observed.runningBefore=computer->running;computer->running=false;
                observed.target=mission.data;observed.outcome=NpcAttemptOutcome::ComputerStopped;return {};
            }},
            {"format",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                active();require(!formatted&&(mission.type==1||mission.type==2));formatted=true;
                const auto address = state.computerAddressAt(mission.target);
                auto found = std::ranges::find(state.hosts, address, &SessionHost::address);
                require(found!=state.hosts.end()&&found->files.has_value());auto &bank=*found->files;
                observed.filesRemoved=std::ranges::count_if(bank.entries(),[](const auto &file){return file.has_value();});
                bank.format();
                observed.outcome=NpcAttemptOutcome::FilesDeleted;observed.target=mission.target;return {};
            }},
            {"transfer",{},ScriptKind::Boolean,[&](auto)->ScriptValue {
                active();require(!settled&&mission.type==7&&mission.accountChange);settled=true;
                observed.settlementProvider=content.behavior(bankTransferTarget).provider;
                nested("transfer",observed.settlementProvider,[&] {
                    const auto &objective=*mission.accountChange;
                    stage="transfer-source";require(state.financialAccount(objective.source).has_value());
                    stage="transfer-settlement";
                    auto transfer=prepareNpcBankTransfer(content,state,{objective.source,objective.destination,objective.amount,observed.investigator},cancellation);
                    stage="transfer-unavailable";require(transfer.outcome!=BankTransferOutcome::Unsupported);
                    observed.settlement=transfer.outcome;observed.target=mission.target;
                    if(transfer.outcome==BankTransferOutcome::Transferred) {
                        require(transfer.state.has_value());state=std::move(*transfer.state);
                        observed.outcome=NpcAttemptOutcome::MoneyTransferred;
                    }else {require(!transfer.state);observed.outcome=NpcAttemptOutcome::TransferRefused;}
                });return *observed.settlement==BankTransferOutcome::Transferred;
            }},
            {"money_completed",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                active();require(!observed.completed&&mission.type==7&&mission.accountChange);
                observed.completed=true;observed.completionProvider=content.behavior(missionGenerationTarget).provider;
                nested("transfer-consequence",observed.completionProvider,[&] {
                    const auto &objective=*mission.accountChange;MissionGeneration generation(content,cancellation);
                    auto completed=generation.npcMoneyTransferred(state,{objective.source,objective.destination,objective.amount},observed.investigator);
                    state=std::move(completed.state);observed.completion=completed.result;observed.target=mission.target;
                    if(!observed.settlement)observed.outcome=NpcAttemptOutcome::MoneyConsequences;
                });return {};
            }},
            {"file_completed",{},ScriptKind::Nil,[&](auto)->ScriptValue {
                active();require(!observed.completed);observed.completed=true;
                observed.completionProvider=content.behavior(missionGenerationTarget).provider;
                nested("file-consequence",observed.completionProvider,[&] {
                    MissionGeneration generation(content,cancellation);
                    auto completed=generation.fileCompleted(state,mission,observed.investigator,source);
                    state=std::move(completed.state);observed.completion=completed.result;
                    observed.target=mission.target;
                    observed.outcome=mission.type==1?NpcAttemptOutcome::FilesStolen:
                        formatted?NpcAttemptOutcome::FilesDeleted:NpcAttemptOutcome::FileConsequences;
                });return {};
            }}
        };
        stage="attempt-policy";provider=selected.provider;
        auto instance=content.activate(target,std::move(hosts),cancellation);running=true;
        const std::array<ScriptValue,2> args{std::int64_t(mission.type),mission.data};
        ScriptValue consumed;
        try {consumed=instance->invoke("attempt",args,cancellation);}catch(...) {if(childFailure)rethrowChild();throw;}
        if(childFailure)rethrowChild();
        running=false;stopped();observed.consumed=std::get<bool>(consumed);
        if (!observed.consumed) observed.outcome = NpcAttemptOutcome::Retained;
        return observed;
    } catch (const CaughtConsequencesError &error) {
        throw ScriptError(error.reason, std::string("NPC mission attempt failed: ") + error.what());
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

void completeNpcMissionAttempt(const ContentSet &content, SessionState &state, const WorldSchedule &schedule,
                            const NpcAttemptObservation &observation, const ScriptCancellation &cancellation) {
    const char *stage = "selected-mission";
    try {
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "NPC attempt cancelled");
        require(state.npcWorld.has_value());
        auto &people = state.npcWorld->people;
        const auto owner = std::ranges::find(people, observation.investigator, &SessionNpcPerson::person);
        require(owner != people.end());
        auto &missions = owner->missions;
        if (observation.mission) {
            const auto selected = std::ranges::find(missions, observation.mission, &SessionMission::id);
            require(selected != missions.end());
            if (observation.consumed) missions.erase(selected);
        } else {
            require(!observation.consumed &&
                    (missions.empty() || observation.outcome == NpcAttemptOutcome::QueueDeclined));
        }
        stage = "validation";
        state.validate(content);
        schedule.validate();
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "NPC attempt cancelled");
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, std::string("NPC mission attempt failed: ") + stage +
                          " provider=" + (observation.policy.empty() ? "none" : observation.policy));
    } catch (...) {
        throw ScriptError(ScriptFailure::Runtime, std::string("NPC mission attempt failed: ") + stage +
                          " provider=" + (observation.policy.empty() ? "none" : observation.policy));
    }
}

NpcMissionAttemptCandidate prepareNpcMissionAttempt(const ContentSet &content, const SessionState &state,
        const WorldSchedule &schedule, std::string_view investigator, const SecurityResetSource &source,
        const CaughtPlayerDisconnect &disconnectPlayer, ScriptCancellation cancellation, const CompanyWorldSource &worldSource) {
    NpcMissionAttemptCandidate result{state, schedule, {}};
    result.observation = stageNpcMissionAttempt(content, result.state, result.schedule, investigator, source,
                                                disconnectPlayer, cancellation, worldSource);
    completeNpcMissionAttempt(content, result.state, result.schedule, result.observation, cancellation);
    return result;
}
}
