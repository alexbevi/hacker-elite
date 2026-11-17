// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/company_administrators.h"
#include "game/world_population.h"
#include "game/session_random.h"
#include <algorithm>
#include <map>
#include <set>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid company-administrator preparation scope");
}
std::size_t index(const ScriptValue &value, std::size_t size) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= 0 && std::uint64_t(n) < size); return std::size_t(n);
}
std::int32_t integer(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= INT32_MIN && n <= INT32_MAX); return std::int32_t(n);
}
}
SessionState prepareCompanyAdministrators(const ContentSet &content, const SessionState &state,
                                          const CompanyWorldSource &source, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Company-administrator preparation cancelled");
    };
    stopped(); state.validate(content);
    if (!state.companyWorld || !state.population || !state.initializedWorld || !state.socialSecurity ||
        !state.criminal || !state.financial || !state.npcWorld || !state.actorWorld) return state;
    const auto &companies = state.companyWorld->companies;
    if (std::ranges::all_of(companies, [](const auto &company) { return company.administrator.has_value(); })) return state;
    const auto selected = content.behavior(companyAdministratorsTarget);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("company-administrators-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("initialize") && exports.at("initialize").arguments.empty() &&
            exports.at("initialize").result == ScriptKind::Nil);
    auto candidate = state;
    SessionRandom random(state.randomSeed);
    bool running = false;
    const auto active = [&] { stopped(); require(running); };
    const auto companyIndex = [&](const ScriptValue &i) { active(); return index(i, companies.size()); };
    const auto actorIndex = [&](const ScriptValue &i) { active(); return index(i, candidate.actorWorld->order.size()); };
    const auto facts = [&](const ScriptValue &i) {
        const auto value = candidate.actorFacts(candidate.actorWorld->order[actorIndex(i)]);
        require(value.has_value()); return *value;
    };
    std::optional<Image> mask;
    std::map<std::string, std::vector<std::uint8_t>> resources;
    const CompanyWorldSource cachedSource{[&] {
        active(); require(bool(source.mask));
        if (!mask) mask = source.mask();
        return *mask;
    }, [&](std::string_view key) {
        active();
        const auto found = resources.find(std::string(key));
        if (found != resources.end()) return found->second;
        require(bool(source.read) && resources.size() < 8);
        auto bytes = source.read(key); require(bytes.size() <= 65536);
        return resources.emplace(std::string(key), std::move(bytes)).first->second;
    }};
    std::set<std::size_t> captured;
    std::vector<ScriptHostFunction> hosts{
        {"company_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(companies.size());
        }},
        {"company_name", {ScriptKind::Integer}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            return companies[companyIndex(a[0])].name;
        }},
        {"company_compare", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto result = companies[companyIndex(a[0])].name.compare(companies[companyIndex(a[1])].name);
                return std::int64_t(result < 0 ? -1 : result > 0 ? 1 : 0);
            }},
        {"administrator_known", {ScriptKind::Integer}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
            return companies[companyIndex(a[0])].administrator.has_value();
        }},
        {"capture_administrator", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto i = companyIndex(a[0]); require(!companies[i].administrator && captured.emplace(i).second);
                const auto found = std::ranges::find(candidate.companyWorld->companies, companies[i].name, &SessionCompany::name);
                require(found != candidate.companyWorld->companies.end() && !found->administrator);
                found->administrator = std::get<std::string>(a[1]); return {};
            }},
        {"person_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(candidate.actorWorld->order.size());
        }},
        {"person_compare", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto result = facts(a[0]).name.compare(facts(a[1]).name);
                return std::int64_t(result < 0 ? -1 : result > 0 ? 1 : 0);
            }},
        {"person_name", {ScriptKind::Integer}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            return std::string(facts(a[0]).name);
        }},
        {"person_targetable", {ScriptKind::Integer}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
            const auto &actor = candidate.actorWorld->order[actorIndex(a[0])];
            if (const auto *person = std::get_if<PersonActor>(&actor)) {
                const auto found = std::ranges::find(candidate.population->people, person->person, &SessionPerson::id);
                require(found != candidate.population->people.end()); return found->targetable;
            }
            if (const auto *mailbox = std::get_if<MailboxActor>(&actor)) {
                const auto found = std::ranges::find(candidate.companyWorld->companies, mailbox->company, &SessionCompany::name);
                require(found != candidate.companyWorld->companies.end()); return found->mailboxTargetable;
            }
            return false;
        }},
        {"person_status_known", {ScriptKind::Integer}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
            return facts(a[0]).status.has_value();
        }},
        {"person_status", {ScriptKind::Integer}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
            const auto value = facts(a[0]).status; require(value.has_value()); return std::int64_t(*value);
        }},
        {"create_person", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); auto pending = candidate; pending.randomSeed = random.state();
            auto created = preparePersonCreation(content, pending, cachedSource, PersonKind::Ordinary, cancellation);
            candidate = std::move(created.state); random = SessionRandom(candidate.randomSeed);
            const auto found = std::ranges::find(candidate.actorWorld->order, SessionActorReference(PersonActor{created.person}));
            require(found != candidate.actorWorld->order.end());
            return std::int64_t(found - candidate.actorWorld->order.begin());
        }},
        {"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
            }}
    };
    try {
        auto instance = content.activate(companyAdministratorsTarget, std::move(hosts), cancellation);
        running = true; (void)instance->invoke("initialize", {}, cancellation); running = false; stopped();
        for (const auto &company : candidate.companyWorld->companies) require(company.administrator.has_value());
        candidate.randomSeed = random.state(); candidate.validate(content); stopped(); return candidate;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Company-administrator preparation failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Company-administrator preparation failed: " + selected.provider); }
}
}
