// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/person_legal.h"
#include "game/company_administrators.h"
#include "game/session_random.h"
#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
void require(bool value) { if (!value) throw std::runtime_error("Invalid person legal contract or facts"); }
void stopped(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Person legal preparation cancelled");
}
std::int32_t integer(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value); require(n >= INT32_MIN && n <= INT32_MAX); return std::int32_t(n);
}
void invoke(const ContentSet &content, std::string_view operation, std::span<const ScriptValue> arguments,
    std::vector<ScriptHostFunction> hosts, bool &running, const ScriptCancellation &cancellation,
    const std::optional<ScriptFailure> &nestedFailure = {}) {
    const auto selected = content.behavior(personLegalTarget);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("person-legal-v1") && !selected.declaration.stateSchema && exports.size() == 3);
    for (const auto &[name, args] : std::array{
        std::pair{"prepare", std::vector{ScriptKind::Boolean}},
        std::pair{"resolve", std::vector{ScriptKind::String}},
        std::pair{"arrest", std::vector<ScriptKind>{}}}) {
        const auto entry = exports.find(name);
        require(entry != exports.end() && entry->second.arguments == args && entry->second.result == ScriptKind::Nil);
    }
    try {
        stopped(cancellation);
        auto instance = content.activate(personLegalTarget, std::move(hosts), cancellation); running = true;
        (void)instance->invoke(operation, arguments, cancellation); running = false; stopped(cancellation);
    } catch (const ScriptError &error) {
        running = false;
        throw ScriptError(nestedFailure.value_or(error.reason), "Person legal policy failed: " + selected.provider);
    } catch (...) { running = false; throw std::runtime_error("Person legal policy failed: " + selected.provider); }
}
SessionActorReference resolve(const SessionState &state, std::string_view name) {
    if (name == "PLAYER" || name == state.profile.registration.name) return PlayerActor{};
    const auto actor = state.findActor(name); require(actor.has_value()); return *actor;
}
SessionState arrestNews(const ContentSet &content, const SessionState &state,
    const PersonLegalEventData &payload, ScriptCancellation cancellation) {
    stopped(cancellation); state.validate(content);
    const auto actor = resolve(state, payload.name);
    if (payload.address) require(state.findHost(*payload.address) && state.findComputer(*payload.address));
    const auto facts = state.actorFacts(actor); require(facts.has_value());
    std::optional<std::string> alias;
    if (std::holds_alternative<PlayerActor>(actor)) alias = state.profile.registration.name;
    else if (const auto *person = std::get_if<PersonActor>(&actor)) {
        if (state.findPerson(person->person)->agent) alias = state.findPerson(person->person)->agent->handle;
    }
    SessionRandom random(state.randomSeed);
    bool running = false;
    std::optional<SessionNews> news;
    const auto active = [&] { stopped(cancellation); require(running); };
    const auto field = [&](const ScriptValue &slot) -> SessionText & {
        active(); require(news.has_value()); const auto &name = std::get<std::string>(slot);
        require(name == "headline" || name == "details");
        return std::get<SessionText>(name == "headline" ? news->headline : *news->details);
    };
    const auto argument = [&](const ScriptValue &slot, const ScriptValue &key, MessageArgument value) {
        auto &text = field(slot); const auto &name = std::get<std::string>(key);
        require(!name.empty() && name.size() <= 64 && text.arguments.size() < 32 &&
            std::ranges::all_of(name, [](char c) {
                return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
            }) && text.arguments.emplace(name, std::move(value)).second);
    };
    std::vector<ScriptHostFunction> hosts{
        {"actor_name", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::string(facts->name);
        }},
        {"uplink_known", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return facts->ratings.uplink.has_value();
        }},
        {"uplink", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(facts->ratings.uplink.has_value()); return std::int64_t(*facts->ratings.uplink);
        }},
        {"alias_known", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return alias.has_value();
        }},
        {"alias", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(alias.has_value()); return *alias;
        }},
        {"address_known", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return payload.address.has_value();
        }},
        {"address", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(payload.address.has_value()); return *payload.address;
        }},
        {"reason", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return formatSessionText(content, "en", payload.reason);
        }},
        {"random", std::vector(2, ScriptKind::Integer), ScriptKind::Integer,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); return std::int64_t(random.draw(integer(args[0]), integer(args[1])));
            }},
        {"news", {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String},
            ScriptKind::Nil, [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); require(!news && state.news && state.news->size() < 4096);
                news = SessionNews{state.date, integer(args[0]), std::get<std::string>(args[1]), std::get<std::string>(args[2]),
                    SessionText{std::string(personLegalTarget), std::get<std::string>(args[3]), {}},
                    SessionNewsText{SessionText{std::string(personLegalTarget), std::get<std::string>(args[4]), {}}}};
                return {};
            }},
        {"text", std::vector(3, ScriptKind::String), ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active();
                const auto &value = std::get<std::string>(args[2]);
                require(value.size() <= 32768 && value.find('\0') == value.npos);
                (void)nlohmann::json(value).dump();
                argument(args[0], args[1], value); return {};
            }},
        {"integer", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                argument(args[0], args[1], std::get<std::int64_t>(args[2])); return {};
            }}
    };
    invoke(content, "arrest", {}, std::move(hosts), running, cancellation);
    auto after = state; after.randomSeed = random.state();
    if (news) after.news->insert(after.news->begin(), std::move(*news));
    after.validate(content); stopped(cancellation); return after;
}
}
SessionState prepareLegalNews(const ContentSet &content, const SessionState &state,
    bool newWorld, ScriptCancellation cancellation) {
    stopped(cancellation); state.validate(content); if (state.news) return state;
    auto after = state;
    bool running = false;
    std::vector<ScriptHostFunction> hosts{
        {"capture_news", {}, ScriptKind::Nil, [&](std::span<const ScriptValue>) -> ScriptValue {
            stopped(cancellation); require(running && !after.news); after.news.emplace(); return {};
        }}
    };
    const std::array<ScriptValue, 1> args{newWorld};
    invoke(content, "prepare", args, std::move(hosts), running, cancellation);
    after.validate(content); stopped(cancellation); return after;
}
SessionState preparePersonLegal(const ContentSet &content, const SessionState &state,
    const CompanyWorldSource &source, WorldEventKind kind, const PersonLegalEventData &payload,
    ScriptCancellation cancellation) {
    stopped(cancellation); state.validate(content);
    WorldSchedule check; check.insertLegal(kind, state.date, payload);
    (void)formatSessionText(content, "en", payload.reason);
    require(kind == WorldEventKind::Arrest || kind == WorldEventKind::ArrestWarning ||
        kind == WorldEventKind::ShotByFeds || kind == WorldEventKind::ShotByFedsWarning);
    const bool warning = kind == WorldEventKind::ArrestWarning || kind == WorldEventKind::ShotByFedsWarning;
    std::optional<SessionActorReference> actor;
    if (!warning) actor = resolve(state, payload.name);
    auto after = state;
    bool running = false, changed = false, published = false;
    std::optional<ScriptFailure> nestedFailure;
    std::vector<ScriptHostFunction> hosts;
    if (!warning) hosts.push_back({"status", {ScriptKind::Integer}, ScriptKind::Nil,
        [&](std::span<const ScriptValue> args) -> ScriptValue {
            stopped(cancellation); require(running && !changed); changed = true;
            try { after = preparePersonStatus(content, after, source, *actor, integer(args[0]), cancellation); }
            catch (const ScriptError &error) { nestedFailure = error.reason; throw; }
            return {};
        }});
    if (kind == WorldEventKind::Arrest) hosts.push_back({"arrest_news", {}, ScriptKind::Nil,
        [&](std::span<const ScriptValue>) -> ScriptValue {
            stopped(cancellation); require(running && !published); published = true;
            try { after = arrestNews(content, after, payload, cancellation); }
            catch (const ScriptError &error) { nestedFailure = error.reason; throw; }
            return {};
        }});
    const std::array<ScriptValue, 1> args{std::string(worldEventKindName(kind))};
    invoke(content, "resolve", args, std::move(hosts), running, cancellation, nestedFailure);
    after.validate(content); stopped(cancellation); return after;
}
}
