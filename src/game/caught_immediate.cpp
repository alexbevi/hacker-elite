// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/caught_immediate.h"
#include "game/rating_change.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
void require(bool value) { if (!value) throw std::runtime_error("Invalid caught-immediate contract or facts"); }
std::int32_t integer(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value); require(number >= INT32_MIN && number <= INT32_MAX);
    return std::int32_t(number);
}
ResolvedBehavior policy(const ContentSet &content) {
    const auto selected = content.behavior(caughtImmediateTarget);
    const auto &exports = selected.declaration.exports;
    const auto prepare = exports.find("prepare"), admit = exports.find("admit");
    require(selected.requirements.contains("caught-immediate-v2") && !selected.declaration.stateSchema &&
        exports.size() == 2 && prepare != exports.end() && admit != exports.end() &&
        prepare->second.arguments == std::vector(5, ScriptKind::Integer) && prepare->second.result == ScriptKind::Nil &&
        admit->second.arguments == std::vector{ScriptKind::Integer} && admit->second.result == ScriptKind::Boolean);
    return selected;
}
}
bool traceCaughtAllowed(const ContentSet &content, std::int32_t status, ScriptCancellation cancellation) {
    const auto selected = policy(content);
    try {
        auto instance = content.activate(caughtImmediateTarget,{},cancellation);
        const std::array<ScriptValue,1> args{std::int64_t(status)};
        return std::get<bool>(instance->invoke("admit",args,cancellation));
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason,"Caught admission failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Caught admission failed: " + selected.provider); }
}
SessionState prepareCaughtImmediate(const ContentSet &content, const SessionState &state,
    const SessionActorReference &actor, std::string_view address, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Caught preparation cancelled");
    };
    stopped(); state.validate(content);
    const auto facts = state.actorFacts(actor); require(facts.has_value());
    const auto *computer = state.findComputer(address); const auto *host = state.findHost(address);
    require(computer && host && state.companyWorld);
    const auto company = std::ranges::find(state.companyWorld->companies, computer->company, &SessionCompany::name);
    require(company != state.companyWorld->companies.end());
    const auto *criminal = state.criminal && state.criminal->host ? state.findComputer(*state.criminal->host) : nullptr;
    const auto name = std::holds_alternative<PlayerActor>(actor) ? state.profile.registration.name : std::string(facts->name);
    const auto *record = criminal ? criminal->records.first("Name", name) : nullptr;
    const auto *history = record ? record->field("Convictions") : nullptr;
    const auto selected = policy(content);
    auto after = state;
    bool running = false, counted = false, criminalWritten = false;
    std::optional<ScriptFailure> nestedFailure;
    const auto active = [&] { stopped(); require(running); };
    std::vector<ScriptHostFunction> hosts{
        {"counters", std::vector(3, ScriptKind::Integer), ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); require(!counted); counted = true;
                std::ranges::find(after.hosts, address, &SessionHost::address)->recentHacks =
                    {integer(args[0]), integer(args[1]), integer(args[2])};
                return {};
            }},
        {"has_criminal_record", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(criminal); return record != nullptr;
        }},
        {"convictions_known", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(record); return history != nullptr;
        }},
        {"convictions", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(history); return *history;
        }},
        {"set_convictions", {ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); require(record && criminal && !criminalWritten); criminalWritten = true;
                auto &bank = std::ranges::find(after.companyWorld->computers, criminal->address, &SessionComputer::address)->records;
                require(bank.setField(record->id, "Convictions", std::get<std::string>(args[0]))); return {};
            }},
        {"change_rating", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); const auto &field = std::get<std::string>(args[0]);
                require(field == "uplink" || field == "neuromancer");
                try {
                    after = prepareRatingChange(content, after, actor,
                        field == "uplink" ? RatingScore::Uplink : RatingScore::Neuromancer, integer(args[1]), cancellation);
                } catch (const ScriptError &error) { nestedFailure = error.reason; throw; }
                return {};
            }}
    };
    try {
        auto instance = content.activate(caughtImmediateTarget, std::move(hosts), cancellation); running = true;
        const auto &counts = host->recentHacks;
        const std::array<ScriptValue, 5> args{std::int64_t(computer->security.action), std::int64_t(company->size),
            std::int64_t(counts.recent), std::int64_t(counts.currentPeriod), std::int64_t(counts.previousPeriod)};
        (void)instance->invoke("prepare", args, cancellation); running = false; stopped(); require(counted);
        after.validate(content); stopped(); return after;
    } catch (const ScriptError &error) {
        throw ScriptError(nestedFailure.value_or(error.reason), "Caught immediate policy failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Caught immediate policy failed: " + selected.provider); }
}
}
