// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/caught_response.h"
#include "game/incoming_mail.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid caught-response contract or scope");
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
    const auto selected = content.behavior(caughtResponseTarget);
    const auto entry = selected.declaration.exports.find("respond");
    require(selected.requirements.contains("caught-response-v1") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 1 && entry != selected.declaration.exports.end() &&
        entry->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::Boolean} &&
        entry->second.result == ScriptKind::String);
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
        const std::array<ScriptValue, 2> args{std::int64_t(computer->security.action), std::holds_alternative<PlayerActor>(actor)};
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
