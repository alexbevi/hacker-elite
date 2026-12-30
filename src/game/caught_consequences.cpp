// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/caught_consequences.h"

#include "engine/pack_rule.h"
#include "game/caught_immediate.h"
#include "game/caught_legal.h"

#include <exception>

namespace HackerElite {
namespace {
void require(bool valid) {
    if (!valid) throw std::runtime_error("Invalid caught consequence sequence");
}
}

CaughtConsequencesResult applyCaughtConsequences(const ContentSet &content, SessionState &candidate,
    const CaughtConsequencesRequest &request, const SecurityResetSource &source,
    const CaughtPlayerDisconnect &disconnectPlayer, const ScriptCancellation &cancellation,
    WorldSchedule *detachedSchedule) {
    using enum ScriptKind;
    const auto selected = content.behavior(request.behavior);
    const char *stage = "trace-consequences";
    std::string provider = selected.provider;
    std::exception_ptr phaseFailure;
    try {
        const auto &exports = selected.declaration.exports;
        const auto run = exports.find("run");
        require(!selected.declaration.stateSchema && exports.size() == 1 && run != exports.end() &&
                run->second.arguments.empty() && run->second.result == Nil);

        enum class Step { Admission, Prefix, Connection, Response, Legal, Done };
        auto next = Step::Admission;
        std::string target;
        CaughtConsequencesResult result;
        const auto phase = [&](const char *name, std::string_view behavior, auto apply) {
            stage = name;
            provider = behavior;
            try {
                provider = content.behavior(behavior).provider;
                apply();
            } catch (...) {
                phaseFailure = std::current_exception();
                throw;
            }
            stage = "trace-consequences";
            provider = selected.provider;
        };
        const auto effect = [&](Step current, Step following, const char *name,
                                std::string_view behavior, auto apply) {
            return [&, current, following, name, behavior, apply](auto) -> ScriptValue {
                require(next == current);
                phase(name, behavior, apply);
                next = following;
                return {};
            };
        };
        const auto applyLegal = [&](std::string_view rule) -> ScriptValue {
            require(next == Step::Legal);
            phase("caught-legal", rule, [&] {
                if (detachedSchedule)
                    *detachedSchedule = prepareCaughtLegal(content, candidate, *detachedSchedule, rule, request.actor, target, cancellation);
                else
                    candidate = prepareCaughtLegal(content, candidate, rule, request.actor, target, cancellation);
                result.applied = true;
            });
            next = Step::Done;
            return {};
        };
        std::vector<ScriptHostFunction> hosts{
            {"caught_allowed", {}, Boolean, [&](auto) -> ScriptValue {
                require(next == Step::Admission);
                bool allowed = true;
                if (request.passiveStatus) {
                    phase("caught-admission", caughtImmediateTarget, [&] {
                        result.admissionProvider = provider;
                        allowed = traceCaughtAllowed(content, *request.passiveStatus, cancellation);
                    });
                }
                next = allowed ? Step::Prefix : Step::Done;
                return allowed;
            }},
            {"apply_prefix", {}, Nil, effect(Step::Prefix, Step::Connection,
                "caught-prefix", caughtImmediateTarget, [&] {
                    target = candidate.computerAddressAt(request.location);
                    candidate = prepareCaughtImmediate(content, candidate, request.actor, target, cancellation);
                })},
            {"apply_connection", {}, Nil, effect(Step::Connection, Step::Response,
                "caught-connection", caughtResponseTarget, [&] {
                    candidate = prepareCaughtConnection(content, candidate, request.actor, target, disconnectPlayer, cancellation);
                })},
            {"apply_response", {}, Nil, effect(Step::Response, Step::Legal,
                "caught-response", caughtResponseTarget, [&] {
                    candidate = prepareCaughtResponse(content, candidate, request.actor, target, source, cancellation);
                })},
        };
        if (selected.requirements.contains("pack-caught-legal-rule-v1")) {
            const auto owner = request.behavior.substr(0, request.behavior.find(':'));
            hosts.push_back(packRuleOperation("select_caught_legal", Nil, owner, selected,
                                               "Unavailable caught legal rule", applyLegal));
        } else {
            hosts.push_back({"apply_legal", {}, Nil, [applyLegal](auto) { return applyLegal(caughtLegalTarget); }});
        }
        auto script = content.activate(request.behavior, std::move(hosts), cancellation);
        try {
            script->invoke("run", {}, cancellation);
        } catch (...) {
            if (phaseFailure) std::rethrow_exception(phaseFailure);
            throw;
        }
        if (request.passiveStatus)
            require(next == Step::Admission || next == Step::Prefix || next == Step::Done);
        else
            require(result.applied);
        return result;
    } catch (const ScriptError &error) {
        if (!request.passiveStatus && phaseFailure) throw;
        throw CaughtConsequencesError(error.reason, std::string(stage) + " provider=" + provider);
    } catch (...) {
        if (!request.passiveStatus && phaseFailure) throw;
        throw CaughtConsequencesError(ScriptFailure::Runtime, std::string(stage) + " provider=" + provider);
    }
}
}
