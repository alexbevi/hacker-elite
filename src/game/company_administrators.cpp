// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/company_administrators.h"
#include "engine/pack_rule.h"
#include "game/world_population.h"
#include "game/session_random.h"
#include <algorithm>
#include <array>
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
enum class Mode { Initialize, Status, Repair };
struct StatusChange { SessionActorReference actor; std::int32_t value; };
SessionState prepareAdministrators(Mode mode, const ContentSet &content, const SessionState &state,
                                   const CompanyWorldSource &source, ScriptCancellation cancellation,
                                   std::optional<StatusChange> change = {}) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Company-administrator preparation cancelled");
    };
    stopped(); state.validate(content);
    const bool canonical = state.companyWorld && state.population && state.npcWorld && state.actorWorld;
    const bool ready = canonical && (mode != Mode::Initialize ||
        (state.initializedWorld && state.socialSecurity && state.criminal && state.financial));
    if (!ready) { require(mode != Mode::Status); return state; }
    const auto &companies = state.companyWorld->companies;
    const bool known = std::ranges::all_of(companies, [](const auto &company) { return company.administrator.has_value(); });
    if (mode == Mode::Initialize && known) return state;
    if (mode != Mode::Initialize && !known) { require(mode != Mode::Status); return state; }
    const bool initialize = mode == Mode::Initialize;
    const auto target = initialize ? companyAdministratorsTarget : companyAdminReplacementTarget;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    if (initialize) require(selected.requirements.contains("company-administrators-v2") && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("initialize") && exports.at("initialize").arguments.empty() &&
            exports.at("initialize").result == ScriptKind::Nil);
    else require(selected.requirements.contains("company-admin-replacement-v1") && !selected.declaration.stateSchema &&
            exports.size() == 2 && exports.contains("replace") && exports.contains("repair") &&
            exports.at("replace").arguments == std::vector{ScriptKind::String, ScriptKind::Integer} &&
            exports.at("replace").result == ScriptKind::Nil && exports.at("repair").arguments.empty() &&
            exports.at("repair").result == ScriptKind::Nil);
    auto candidate = state;
    std::string changedName;
    if (mode == Mode::Status) {
        require(change.has_value()); const auto value = candidate.actorFacts(change->actor); require(value.has_value());
        changedName = value->name;
        if (const auto *person = std::get_if<PersonActor>(&change->actor)) {
            const auto found = std::ranges::find(candidate.npcWorld->people, person->person, &SessionNpcPerson::person);
            require(found != candidate.npcWorld->people.end()); found->status = change->value;
        } else if (const auto *mailbox = std::get_if<MailboxActor>(&change->actor)) {
            const auto found = std::ranges::find(candidate.actorWorld->mailboxes, mailbox->company, &SessionMailboxPerson::company);
            require(found != candidate.actorWorld->mailboxes.end()); found->status = change->value;
        } else candidate.npcWorld->playerStatus = change->value;
    }
    SessionRandom random(state.randomSeed);
    bool running = false;
    std::optional<ScriptFailure> creationFailure;
    const auto active = [&] { stopped(); require(running); };
    const auto companyIndex = [&](const ScriptValue &i) { active(); return index(i, companies.size()); };
    const auto company = [&](std::size_t i) -> SessionCompany & {
        const auto found = std::ranges::find(candidate.companyWorld->companies, companies[i].name, &SessionCompany::name);
        require(found != candidate.companyWorld->companies.end()); return *found;
    };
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
    std::set<std::size_t> captured, directors;
    const auto createPerson = [&](std::string_view factory) -> ScriptValue {
        active();
        auto pending = candidate;
        pending.randomSeed = random.state();
        auto created = [&] {
            try {
                return preparePersonCreation(content, pending, cachedSource, PersonKind::Ordinary, cancellation, factory);
            } catch (const ScriptError &error) {
                creationFailure = error.reason;
                throw;
            }
        }();
        candidate = std::move(created.state);
        random = SessionRandom(candidate.randomSeed);
        const auto found = std::ranges::find(candidate.actorWorld->order, SessionActorReference(PersonActor{created.person}));
        require(found != candidate.actorWorld->order.end());
        return std::int64_t(found - candidate.actorWorld->order.begin());
    };
    std::vector<ScriptHostFunction> hosts{
        {"company_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(companies.size());
        }},
        {"company_name", {ScriptKind::Integer}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            return std::string(companies[companyIndex(a[0])].nativeName());
        }},
        {"company_compare", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto result = companies[companyIndex(a[0])].nativeName().compare(companies[companyIndex(a[1])].nativeName());
                return std::int64_t(result < 0 ? -1 : result > 0 ? 1 : 0);
            }},
        {"administrator_known", {ScriptKind::Integer}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
            return companies[companyIndex(a[0])].administrator.has_value();
        }},
        {"capture_administrator", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto i = companyIndex(a[0]); require(!companies[i].administrator && captured.emplace(i).second);
                auto &value = company(i); require(!value.administrator);
                value.administrator = std::get<std::string>(a[1]); return {};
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
        {"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
            }}
    };
    if (selected.requirements.contains("administrator-person-factory-v1")) {
        hosts.push_back(packRuleOperation("create_person_with", ScriptKind::Integer, "hacker-elite", selected,
                                          "Unavailable administrator person factory", createPerson));
    } else {
        hosts.push_back({"create_person", {}, ScriptKind::Integer,
                         [&](auto) { return createPerson(personFactoryTarget); }});
    }
    if (initialize) {
        hosts.push_back({"managing_director_known", {ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                return companies[companyIndex(a[0])].managingDirector.has_value();
            }});
        hosts.push_back({"capture_managing_director", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto i = companyIndex(a[0]);
                require(!companies[i].managingDirector && directors.emplace(i).second);
                auto &value = company(i); require(!value.managingDirector);
                value.managingDirector = std::get<std::string>(a[1]); return {};
            }});
    }
    if (!initialize) {
        std::erase_if(hosts, [](const auto &host) { return host.name == "capture_administrator"; });
        hosts.push_back({"administrator_name", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = company(companyIndex(a[0])).administrator; require(value.has_value()); return *value;
            }});
        hosts.push_back({"set_administrator", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto i = companyIndex(a[0]); require(captured.emplace(i).second);
                auto &value = company(i); require(value.administrator.has_value());
                value.administrator = std::get<std::string>(a[1]); return {};
            }});
        hosts.push_back({"person_named", {ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto &name = std::get<std::string>(a[0]);
                const auto &order = candidate.actorWorld->order;
                for (std::size_t i = 0; i < order.size(); ++i) {
                    const auto value = candidate.actorFacts(order[i]); require(value.has_value());
                    if (value->name == name) return std::int64_t(i);
                }
                return std::int64_t(-1);
            }});
    }
    try {
        auto instance = content.activate(target, std::move(hosts), cancellation);
        running = true;
        if (mode == Mode::Status) {
            const std::array<ScriptValue, 2> arguments{changedName, std::int64_t(change->value)};
            (void)instance->invoke("replace", arguments, cancellation);
        } else (void)instance->invoke(initialize ? "initialize" : "repair", {}, cancellation);
        running = false; stopped();
        for (const auto &company : candidate.companyWorld->companies) require(company.administrator.has_value());
        if (initialize) for (std::size_t i = 0; i < companies.size(); ++i)
            if (!companies[i].administrator) require(company(i).managingDirector.has_value());
        candidate.randomSeed = random.state(); candidate.validate(content); stopped(); return candidate;
    } catch (const ScriptError &error) {
        throw ScriptError(creationFailure.value_or(error.reason), "Company-administrator preparation failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Company-administrator preparation failed: " + selected.provider); }
}
}
SessionState prepareCompanyAdministrators(const ContentSet &content, const SessionState &state,
                                          const CompanyWorldSource &source, ScriptCancellation cancellation) {
    return prepareAdministrators(Mode::Initialize, content, state, source, std::move(cancellation));
}
SessionState preparePersonStatus(const ContentSet &content, const SessionState &state,
                                 const CompanyWorldSource &source, const SessionActorReference &actor,
                                 std::int32_t status, ScriptCancellation cancellation) {
    return prepareAdministrators(Mode::Status, content, state, source, std::move(cancellation), StatusChange{actor, status});
}
SessionState prepareCompanyAdministratorRepair(const ContentSet &content, const SessionState &state,
                                               const CompanyWorldSource &source, ScriptCancellation cancellation) {
    return prepareAdministrators(Mode::Repair, content, state, source, std::move(cancellation));
}
}
