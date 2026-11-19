// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/npc_mission_attempt.h"
#include "game/caught_immediate.h"
#include "game/caught_response.h"
#include "game/caught_legal.h"
#include <algorithm>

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
    }
    return "unknown";
}
NpcMissionAttemptCandidate prepareNpcMissionAttempt(const ContentSet &content, const SessionState &state,
        const WorldSchedule &sourceSchedule, std::string_view investigator,
        const SecurityResetSource &source, const CaughtPlayerDisconnect &disconnectPlayer, ScriptCancellation cancellation) {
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
        stage = "unsupported-mission-type"; require(mission.type == 6);
        stage = "investigator-rank"; require(person->ratings.uplink.has_value());
        stage = "first-link"; require(!mission.links.empty() && mission.traceHacker);
        result.observation.target = mission.links.front();
        stage = "log-attempt";
        LogTraceRule rule(content,cancellation);
        provider = rule.provider(); result.observation.provider = provider;
        auto trace = rule.attempt(state,*mission.traceHacker,mission.links.front(),*person->ratings.uplink);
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
            require(state.actorWorld && trace.person >= 0 && std::size_t(trace.person) < state.actorWorld->order.size());
            const auto actor = state.actorWorld->order[trace.person];
            const auto facts = state.actorFacts(actor); require(facts && facts->name.size() <= 63);
            auto queue = std::ranges::find(after.npcWorld->people,person->id,&SessionNpcPerson::person);
            queue->missions.front().traceHacker = facts->name;
            stage = "culprit-status"; require(facts->status.has_value());
            stage = "caught-admission";
            provider = content.behavior(caughtImmediateTarget).provider; result.observation.admission = provider;
            result.observation.outcome = NpcAttemptOutcome::Skipped;
            if (traceCaughtAllowed(content,*facts->status,cancellation)) {
                stage = "caught-prefix"; after = prepareCaughtImmediate(content,after,actor,mission.links.front(),cancellation);
                provider = content.behavior(caughtResponseTarget).provider;
                stage = "caught-connection"; after = prepareCaughtConnection(content,after,actor,mission.links.front(),disconnectPlayer,cancellation);
                stage = "caught-response"; after = prepareCaughtResponse(content,after,actor,mission.links.front(),source,cancellation);
                provider = content.behavior(caughtLegalTarget).provider;
                stage = "caught-legal"; result.schedule = prepareCaughtLegal(content,after,result.schedule,actor,mission.links.front(),cancellation);
                result.observation.outcome = NpcAttemptOutcome::Caught;
            }
        }
        stage = "queue-head";
        const auto queue = std::ranges::find(after.npcWorld->people,person->id,&SessionNpcPerson::person);
        require(queue != after.npcWorld->people.end() && !queue->missions.empty() && queue->missions.front().id == mission.id);
        queue->missions.erase(queue->missions.begin());
        stage = "validation"; stopped(); after.validate(content); result.schedule.validate(); stopped(); return result;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason,std::string("NPC mission attempt failed: ")+stage+" provider="+(provider.empty()?"none":provider));
    } catch (...) { throw std::runtime_error(std::string("NPC mission attempt failed: ")+stage+" provider="+(provider.empty()?"none":provider)); }
}
}
