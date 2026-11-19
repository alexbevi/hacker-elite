// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/caught_response.h"
#include "game/fine_assignment.h"
#include "game/access_log_rule.h"
#include "game/incoming_mail.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid caught-response contract or scope");
}
ResolvedBehavior policy(const ContentSet &content) {
    const auto selected = content.behavior(caughtResponseTarget);
    const auto &exports = selected.declaration.exports;
    const auto response = exports.find("respond"), disconnect = exports.find("disconnect");
    require(selected.requirements.contains("caught-response-v3") && !selected.declaration.stateSchema &&
        exports.size() == 2 && response != exports.end() && disconnect != exports.end() &&
        response->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Integer, ScriptKind::Integer} &&
        response->second.result == ScriptKind::String &&
        disconnect->second.arguments == std::vector{ScriptKind::Integer} && disconnect->second.result == ScriptKind::Nil);
    return selected;
}
SessionState changeCodes(const ContentSet &content, const SessionState &state, std::string_view address,
    const SecurityResetSource &source, ScriptCancellation cancellation) {
    const auto *computer = state.findComputer(address); require(computer);
    std::string role;
    if (state.population && state.population->academicHost == address) role = "academic";
    if (state.socialSecurity && state.socialSecurity->host == address) role = "social-security";
    if (state.criminal && state.criminal->host == address) role = "criminal";
    if (state.initializedWorld) if (const auto value = state.initializedWorld->role(address))
        role = initializedComputerRoleName(*value);
    SecurityResetComputer facts{computer->address, computer->name, std::move(role), computer->security.type,
        computer->running, true, computer->security.systems, {}};
    for (const auto &record : computer->records.entries())
        if (record.field("Password")) facts.accounts.push_back({record.id, *record.field("Name")});
    SecurityResetRule rule(content, cancellation);
    const auto changes = rule.changeCodes(std::span(&facts, 1), 0, state.randomSeed, source);
    require(changes.logs.empty() && changes.observations.empty() && changes.lostLogins.empty());
    auto after = state;
    auto found = std::ranges::find(after.companyWorld->computers, address, &SessionComputer::address);
    for (const auto &password : changes.passwords)
        require(password.computer == 0 && found->records.setField(password.record, "Password", password.password));
    for (const auto &system : changes.enabled) {
        require(system.computer == 0 && system.system < found->security.systems.size());
        found->security.systems[system.system].enabled = true;
    }
    after.randomSeed = changes.randomSeed;
    after.validate(content); return after;
}
}
SessionState prepareCaughtConnection(const ContentSet &content, const SessionState &state,
        const SessionActorReference &actor, std::string_view address,
        const CaughtPlayerDisconnect &disconnectPlayer, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Caught connection preparation cancelled");
    };
    stopped(); state.validate(content);
    const auto facts = state.actorFacts(actor);
    const auto *computer = state.findComputer(address);
    const bool player = std::holds_alternative<PlayerActor>(actor);
    require(facts && (player || state.findActor(facts->name) == actor) && computer);
    const auto *connection = state.findActorConnection(actor);
    const auto selected = policy(content);
    auto after = state;
    bool running = false, disconnected = false;
    std::optional<ScriptFailure> nestedFailure;
    const auto active = [&] { stopped(); require(running); };
    const auto matches = [&] {
        if (player) return !state.route.empty() && state.route.back() == address;
        require(connection && connection->has_value());
        return !(*connection)->route.empty() && (*connection)->route.back() == address;
    };
    std::vector<ScriptHostFunction> hosts{
        {"target_matches", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return matches();
        }},
        {"disconnect", {}, ScriptKind::Nil, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(!disconnected && matches() && facts->localHost && state.findHost(*facts->localHost));
            try {
                if (player) {
                    require(bool(disconnectPlayer)); disconnectPlayer(after);
                } else {
                    AccessLogRule logs(content,cancellation);
                    require(logs.evaluate(after,AccessLogEvent::Disconnect,{.actor=actor}));
                    *after.findActorConnection(actor) = SessionActorConnection{0,0,{std::string(*facts->localHost)}};
                    if (const auto *person = std::get_if<PersonActor>(&actor))
                        after.findPerson(person->person)->remoteHost = *facts->localHost;
                    else {
                        const auto &company = std::get<MailboxActor>(actor).company;
                        std::ranges::find(after.actorWorld->mailboxes,company,&SessionMailboxPerson::company)->remoteHost = *facts->localHost;
                    }
                }
            } catch (const ScriptError &error) { nestedFailure = error.reason; throw; }
            disconnected = true; return {};
        }}
    };
    try {
        auto instance = content.activate(caughtResponseTarget,std::move(hosts),cancellation); running = true;
        const std::array<ScriptValue,1> args{std::int64_t(computer->security.action)};
        (void)instance->invoke("disconnect",args,cancellation);
        running = false; stopped(); after.validate(content); stopped(); return after;
    } catch (const ScriptError &error) {
        throw ScriptError(nestedFailure.value_or(error.reason),"Caught connection preparation failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Caught connection preparation failed: " + selected.provider); }
}
SessionState prepareCaughtResponse(const ContentSet &content, const SessionState &state,
        const SessionActorReference &actor, std::string_view address,
        const SecurityResetSource &source, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Caught response preparation cancelled");
    };
    stopped(); state.validate(content);
    const auto *computer = state.findComputer(address);
    require(state.actorFacts(actor).has_value() && computer && state.findHost(address));
    const auto company = std::ranges::find(state.companyWorld->companies, computer->company, &SessionCompany::name);
    require(company != state.companyWorld->companies.end());
    const auto selected = policy(content);
    auto after = state;
    bool running = false;
    std::string result;
    std::optional<ScriptFailure> nestedFailure;
    const auto active = [&] { stopped(); require(running); };
    std::vector<ScriptHostFunction> hosts{
        {"warning", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active();
                MailResponse notice{computer->company,
                    {std::string(caughtResponseTarget), "org.hackerelite.base:caught.warning.from", {{"company", computer->company}}},
                    {std::string(caughtResponseTarget), std::get<std::string>(args[0]), {}},
                    {std::string(caughtResponseTarget), std::get<std::string>(args[1]), {}}};
                for (const auto *text : {&notice.from, &notice.subject, &notice.body})
                    (void)formatMailText(content, "en", *text);
                try { after = prepareActorNotice(content, after, actor, std::move(notice), cancellation); }
                catch (const ScriptError &error) { nestedFailure = error.reason; throw; }
                return {};
            }},
        {"fine", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); require(std::holds_alternative<PlayerActor>(actor) && after.missions.size() < 256);
                const auto amount = std::get<std::int64_t>(args[0]), due = std::get<std::int64_t>(args[1]);
                require(amount >= INT32_MIN && amount <= INT32_MAX && due > 0 && due <= UINT32_MAX);
                SessionText offence{std::string(caughtResponseTarget), std::get<std::string>(args[2]), {{"computer", computer->name}}};
                require(formatSessionText(content, "en", offence).size() <= 191);
                try {
                    after = prepareFineAssignment(content, after,
                        {actor, computer->company, std::int32_t(amount), std::uint32_t(due), std::move(offence)}, cancellation);
                } catch (const ScriptError &error) { nestedFailure = error.reason; throw; }
                return {};
            }},
        {"change_codes", {}, ScriptKind::Nil, [&](std::span<const ScriptValue>) -> ScriptValue {
            active();
            try { after = changeCodes(content, after, address, source, cancellation); }
            catch (const ScriptError &error) { nestedFailure = error.reason; throw; }
            return {};
        }}
    };
    try {
        auto instance = content.activate(caughtResponseTarget, std::move(hosts), cancellation);
        running = true;
        const std::array<ScriptValue, 4> args{std::int64_t(computer->security.action), std::holds_alternative<PlayerActor>(actor),
            std::int64_t(state.date), std::int64_t(company->size)};
        result = std::get<std::string>(instance->invoke("respond", args, cancellation));
        running = false; stopped(); require(result == "prepared" || result == "unsupported");
        after.validate(content); stopped();
    } catch (const ScriptError &error) {
        throw ScriptError(nestedFailure.value_or(error.reason), "Caught response preparation failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Caught response preparation failed: " + selected.provider);
    }
    if (result == "unsupported")
        throw std::runtime_error("Selected caught response is unsupported: " + selected.provider);
    return after;
}
}
