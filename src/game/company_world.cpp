// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/company_world.h"
#include "game/world_population.h"
#include "game/academic_record.h"
#include "game/social_security_record.h"
#include "game/criminal_record.h"
#include "resources/detail.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <array>
#include <set>

namespace HackerElite {
namespace {
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
std::int32_t integer(const ScriptValue &value, std::int32_t minimum = INT32_MIN,
                     std::int32_t maximum = INT32_MAX) {
    const auto number = std::get<std::int64_t>(value);
    require(number >= minimum && number <= maximum, "Company-world argument is out of range");
    return static_cast<std::int32_t>(number);
}
const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }
enum class PopulationDomain { Companies, People, SocialSecurity, Criminal };
SessionState prepareGeneratedWorld(PopulationDomain domain, const ContentSet &content, const SessionState &state,
                                    const CompanyWorldSource &source, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) throw std::runtime_error("Company-world generation cancelled");
    };
    stopped();
    state.validate(content);
    const bool companies = domain == PopulationDomain::Companies;
    const bool social = domain == PopulationDomain::SocialSecurity;
    const bool criminal = domain == PopulationDomain::Criminal;
    const auto known = [&] {
        switch (domain) {
        case PopulationDomain::Companies: return state.companyWorld.has_value();
        case PopulationDomain::People: return state.population.has_value();
        case PopulationDomain::SocialSecurity: return state.socialSecurity.has_value();
        case PopulationDomain::Criminal: return state.criminal.has_value();
        }
        return false;
    };
    if (known()) return state;
    require(companies || state.companyWorld.has_value(), "Population requires known company facts");
    require(!(social || criminal) || state.population.has_value(), "Record preparation requires known people");
    const auto target = companies ? companyWorldTarget : criminal ? criminalWorldTarget : worldPopulationTarget;
    const auto selected = content.behavior(target);
    const auto matches = [&](std::string_view name, std::vector<ScriptKind> arguments) {
        const auto operation = selected.declaration.exports.find(std::string(name));
        return operation != selected.declaration.exports.end() && operation->second.arguments == arguments && operation->second.result == ScriptKind::Nil;
    };
    require(selected.requirements.contains(companies ? "company-world-v1" : criminal ? "criminal-world-v1" : "world-population-v2") && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == (companies || criminal ? 1 : 2) &&
                matches("initialize", companies ? std::vector<ScriptKind>{} : std::vector{ScriptKind::String}) &&
                (companies || criminal || matches("social_security", {ScriptKind::String})),
            companies ? "Company world requires company-world-v1 and stateless initialize() -> nil" :
                criminal ? "Criminal world requires criminal-world-v1 and stateless initialize(string) -> nil" :
                "Population requires world-population-v2 and stateless initialize/social_security(string) -> nil");
    std::optional<Image> mask;
    const auto map = [&]() -> const Image & {
        if (!mask) {
            require(bool(source.mask), "Company world needs a map source");
            mask = source.mask(); mask->validate();
            require(mask->width == 594 && mask->height == 315, "Company-world mask must be 594 by 315");
        }
        return *mask;
    };
    if (!(social || criminal)) (void)map();
    auto candidate = state;
    if (companies) candidate.companyWorld.emplace();
    else if (social) candidate.socialSecurity.emplace();
    else if (criminal) candidate.criminal.emplace();
    else candidate.population.emplace();
    auto &world = *candidate.companyWorld;
    SessionRandom random(state.randomSeed);
    ScriptExtendedMath math;
    bool invoking = false, declared = false;
    std::set<std::string> created;
    std::unique_ptr<AcademicRecordRule> academic;
    std::unique_ptr<SocialSecurityRecordRule> socialRecords;
    std::unique_ptr<CriminalRecordRule> criminalRecords;
    const auto active = [&] {
        stopped();
        require(invoking, "Company-world hosts require initialize");
    };
    const auto writing = [&] {
        active();
        require(declared, "Company world must be declared before its objects");
    };
    const auto computer = [&](const ScriptValue &address) -> SessionComputer & {
        writing();
        const auto found = std::ranges::find(world.computers, string(address), &SessionComputer::address);
        require(found != world.computers.end() && created.contains(string(address)), "Unknown generated computer");
        return *found;
    };
    const auto host = [&](std::string_view address) -> SessionHost & {
        const auto found = std::ranges::find(candidate.hosts, address, &SessionHost::address);
        require(found != candidate.hosts.end(), "Unknown generated host");
        return *found;
    };
    std::map<std::string, std::string> resources;
    auto hosts = math.bindings();
    hosts.push_back(math.binary32StoreBinding());
    std::vector<ScriptHostFunction> declarations{
        {"world", {}, ScriptKind::Nil, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(!declared, "Company world was already declared"); declared = true; return {};
        }},
        {"resource", {ScriptKind::String}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active();
            const auto key = Detail::normalizeResourceName(string(a[0]), "Company-world resource");
            require(key.starts_with("data/") && key.size() <= 127 && key.find(':') == key.npos &&
                        key.find("//") == key.npos, "Company-world resource must be a relative data/ key");
            std::size_t start = 0;
            while (start < key.size()) {
                const auto end = key.find('/', start);
                const auto part = key.substr(start, end == key.npos ? key.size() - start : end - start);
                require(!part.empty() && part != "." && part != "..", "Invalid company-world resource key");
                if (end == key.npos) break;
                start = end + 1;
            }
            require(key.back() != '/', "Invalid company-world resource key");
            const auto found = resources.find(key);
            if (found != resources.end()) return found->second;
            require(bool(source.read) && resources.size() < 8, "Company-world resource source or limit unavailable");
            const auto bytes = source.read(key);
            require(bytes.size() <= 65536, "Company-world resource exceeds 65536 bytes");
            return resources.emplace(key, std::string(bytes.begin(), bytes.end())).first->second;
        }},
        {"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
            }},
        {"random31", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(random.draw(0, INT32_MAX));
        }},
        {"land", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto x = integer(a[0], 0, 593), y = integer(a[1], 0, 314);
                const auto &image = map();
                return image.rgba[(static_cast<std::size_t>(y) * image.width + x) * 4] != 0;
            }},
        {"occupied", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto x = integer(a[0], 0, 593), y = integer(a[1], 0, 314), margin = integer(a[2], 0, 594);
                return std::ranges::any_of(candidate.hosts, [&](const auto &value) {
                    return std::abs(value.location.x - x) <= margin && std::abs(value.location.y - y) <= margin;
                });
            }},
        {"company", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing(); require(world.companies.size() < 256, "Company-world company limit exceeded");
                require(!companies || (!string(a[1]).empty() && !string(a[2]).empty()), "Company-world services must be declared");
                world.companies.push_back({string(a[0]), string(a[1]), string(a[2]), integer(a[3], 0),
                    integer(a[4], 0), integer(a[5]), integer(a[6]), std::get<bool>(a[7])});
                return {};
            }},
        {"computer", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Integer, ScriptKind::Boolean,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean,
            ScriptKind::Boolean}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing();
                require(candidate.hosts.size() < 256 && !candidate.findHost(string(a[0])), "Duplicate host or host limit exceeded");
                const auto text = [&](const ScriptValue &id, const ScriptValue &value) {
                    return SessionText{std::string(target), string(id), {{companies ? "company" : "value", string(value)}}};
                };
                created.emplace(string(a[0]));
                candidate.hosts.push_back({string(a[0]), text(a[3], companies ? a[2] : a[1]), text(a[4], a[2]),
                    {integer(a[5], 0, 593), integer(a[6], 0, 314)}, static_cast<std::uint32_t>(integer(a[8], 0, 2)),
                    std::get<bool>(a[7]), {}, {}, std::get<bool>(a[9])});
                world.computers.push_back({string(a[0]), string(a[1]), string(a[2]),
                    {integer(a[10], 0), integer(a[11]), integer(a[12], 0, 31), {}}, integer(a[13], 0),
                    std::get<bool>(a[14]), std::get<bool>(a[15]), {}});
                return {};
            }},
        {"system", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = computer(a[0]);
                require(value.security.systems.size() < WorldSecurity::maxSystems, "Computer security limit exceeded");
                value.security.systems.push_back({integer(a[1], 0), integer(a[2], 0), std::get<bool>(a[3]), false}); return {};
            }},
        {"account", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = computer(a[0]);
                value.addAccount({string(a[1]), string(a[2]), integer(a[3], 0)}); return {};
            }},
        {"bank", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                computer(a[0]);
                auto &value = host(string(a[0]));
                require(!value.files, "Computer bank was already declared");
                value.files.emplace(integer(a[1], 0, FileBank::maxCapacity)); return {};
            }}
    };
    if (domain == PopulationDomain::People) {
        const auto person = [&](const ScriptValue &value) -> SessionPerson & {
            writing();
            const auto id = std::get<std::int64_t>(value);
            require(id > 0 && std::uint64_t(id) <= UINT32_MAX, "Invalid generated person ID");
            auto &people = candidate.population->people;
            const auto found = std::ranges::find(people, static_cast<PersonId>(id), &SessionPerson::id);
            require(found != people.end(), "Unknown generated person");
            return *found;
        };
        const auto record = [&, person](std::optional<PersonId> id) {
            writing();
            require(candidate.population->academicHost.has_value(), "Academic role is unknown");
            auto &bank = computer(ScriptValue(*candidate.population->academicHost)).records;
            if (!academic) academic = std::make_unique<AcademicRecordRule>(content, cancellation);
            const auto result = id ? [&] {
                const auto &value = person(ScriptValue(std::int64_t(*id)));
                return academic->generate(value.name, value.age, random.state());
            }() : academic->registered(candidate.profile.registration.name, random.state());
            bank.insertSorted(result.fields, "Name");
            random = SessionRandom(result.randomSeed);
        };
        declarations.push_back({"person", {ScriptKind::String, ScriptKind::Integer, ScriptKind::String,
            ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean},
            ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
                writing();
                auto &population = *candidate.population;
                require(population.people.size() < 256 && population.nextPersonId != UINT32_MAX,
                        "Population person limit or counter exhausted");
                const auto id = population.nextPersonId++;
                population.people.push_back({id, string(a[0]), string(a[2]), string(a[3]), string(a[4]),
                    integer(a[1], 0, 150), integer(a[5], 0), integer(a[6], 0), std::get<bool>(a[7]), {}});
                return std::int64_t(id);
            }});
        declarations.push_back({"agent", {ScriptKind::Integer, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&, person](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = person(a[0]);
                require(!value.agent, "Agent facts were already declared");
                value.agent = SessionAgentFacts{string(a[1]), integer(a[2], 0)};
                return {};
            }});
        declarations.push_back({"academic", {ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                computer(a[0]);
                require(!candidate.population->academicHost, "Academic role was already declared");
                candidate.population->academicHost = string(a[0]); return {};
            }});
        declarations.push_back({"academic_record", {ScriptKind::Integer}, ScriptKind::Nil,
            [&, person, record](std::span<const ScriptValue> a) -> ScriptValue { record(person(a[0]).id); return {}; }});
        declarations.push_back({"registered_record", {}, ScriptKind::Nil,
            [&, record](std::span<const ScriptValue>) -> ScriptValue { record({}); return {}; }});
    }
    if (social || criminal) {
        const auto person = [&](const ScriptValue &value) -> const SessionPerson & {
            active();
            const auto id = std::get<std::int64_t>(value);
            require(id > 0 && std::uint64_t(id) <= UINT32_MAX, "Invalid record person ID");
            const auto &people = state.population->people;
            const auto found = std::ranges::find(people, static_cast<PersonId>(id), &SessionPerson::id);
            require(found != people.end(), "Unknown record person");
            return *found;
        };
        const auto record = [&, person](std::optional<PersonId> id, const std::string &sort) {
            writing();
            const auto &role = criminal ? candidate.criminal->host : candidate.socialSecurity->host;
            require(role.has_value(), "Record database role is unknown");
            auto &bank = computer(ScriptValue(*role)).records;
            const auto result = [&] {
                if (criminal) {
                    if (!criminalRecords) criminalRecords = std::make_unique<CriminalRecordRule>(content, cancellation);
                    if (!id) return criminalRecords->registered(candidate.profile.registration.name, random.state());
                    const auto &value = person(ScriptValue(std::int64_t(*id)));
                    return criminalRecords->generate(value.name, value.age, value.agent ? value.agent->uplinkRating : 0, random.state());
                }
                if (!socialRecords) socialRecords = std::make_unique<SocialSecurityRecordRule>(content, cancellation);
                if (!id) return socialRecords->registered(candidate.profile.registration.name, random.state());
                const auto &value = person(ScriptValue(std::int64_t(*id)));
                return socialRecords->generate(value.name, value.age, random.state());
            }();
            const auto added = bank.insertSorted(result.fields, sort);
            random = SessionRandom(result.randomSeed);
            return std::int64_t(added);
        };
        declarations.push_back({"company_exists", {ScriptKind::String}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); return std::ranges::any_of(state.companyWorld->companies, [&](const auto &c) { return c.name == string(a[0]); });
            }});
        declarations.push_back({"person_count", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(state.population->people.size()); }});
        declarations.push_back({"person_id", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto index = integer(a[0], 0);
                require(std::size_t(index) < state.population->people.size(), "Record person index is out of range");
                return std::int64_t(state.population->people[index].id);
            }});
        declarations.push_back({"person_name", {ScriptKind::Integer}, ScriptKind::String,
            [person](std::span<const ScriptValue> a) -> ScriptValue { return person(a[0]).name; }});
        declarations.push_back({"person_age", {ScriptKind::Integer}, ScriptKind::Integer,
            [person](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(person(a[0]).age); }});
        declarations.push_back({social ? "social" : "criminal", {ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                computer(a[0]);
                auto &role = criminal ? candidate.criminal->host : candidate.socialSecurity->host;
                require(!role, "Record database role was already declared"); role = string(a[0]); return {};
            }});
        declarations.push_back({"account_field", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &bank = computer(a[0]).records;
                const auto found = std::ranges::find_if(bank.entries(), [&](const auto &entry) {
                    const auto name = entry.fields.find("Name");
                    return name != entry.fields.end() && name->second == string(a[1]) && entry.fields.contains("Password");
                });
                require(found != bank.entries().end(), "Unknown new account");
                bank.setField(found->id, string(a[2]), string(a[3])); return {};
            }});
        if (social) {
            declarations.push_back({"social_record", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
                [person, record](std::span<const ScriptValue> a) -> ScriptValue { record(person(a[0]).id, string(a[1])); return {}; }});
            declarations.push_back({"social_registered_record", {ScriptKind::String}, ScriptKind::Nil,
                [record](std::span<const ScriptValue> a) -> ScriptValue { record({}, string(a[0])); return {}; }});
        } else {
            declarations.push_back({"person_rating", {ScriptKind::Integer}, ScriptKind::Integer,
                [person](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto &value = person(a[0]); return std::int64_t(value.agent ? value.agent->uplinkRating : 0);
                }});
            declarations.push_back({"cypher", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    auto &value = computer(a[0]);
                    require(!value.cypherDifficulty, "Cypher setup was already declared");
                    value.cypherDifficulty = integer(a[1], 0); return {};
                }});
            declarations.push_back({"criminal_record", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
                [person, record](std::span<const ScriptValue> a) -> ScriptValue { return record(person(a[0]).id, string(a[1])); }});
            declarations.push_back({"criminal_registered_record", {ScriptKind::String}, ScriptKind::Integer,
                [record](std::span<const ScriptValue> a) -> ScriptValue { return record({}, string(a[0])); }});
            declarations.push_back({"record_field", {ScriptKind::String, ScriptKind::Integer, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    auto &bank = computer(a[0]).records;
                    const auto id = std::get<std::int64_t>(a[1]);
                    require(id > 0 && bank.setField(static_cast<RecordId>(id), string(a[2]), string(a[3])), "Unknown new record");
                    return {};
                }});
            declarations.push_back({"legacy_convictions_known", {}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue>) -> ScriptValue { active(); return state.playerConvictions.has_value(); }});
            declarations.push_back({"legacy_convictions", {}, ScriptKind::String,
                [&](std::span<const ScriptValue>) -> ScriptValue {
                    active(); require(state.playerConvictions.has_value(), "Legacy convictions are unknown"); return *state.playerConvictions;
                }});
        }
    }
    hosts.insert(hosts.end(), std::make_move_iterator(declarations.begin()), std::make_move_iterator(declarations.end()));
    try {
        auto instance = content.activate(target, std::move(hosts), cancellation);
        math.begin();
        invoking = true;
        const std::array<ScriptValue, 1> arguments{candidate.profile.registration.name};
        instance->invoke(social ? "social_security" : "initialize", companies ? std::span<const ScriptValue>{} : std::span<const ScriptValue>(arguments), cancellation);
        invoking = false;
        math.end();
        stopped();
        require(declared, "Company-world initializer omitted world declaration");
        candidate.randomSeed = random.state();
        candidate.validate(content);
        require(!criminal || !state.playerConvictions || !candidate.criminal->host ||
                    candidate.playerCriminalHistory() == state.playerConvictions,
                "Criminal preparation must preserve known player history");
        stopped();
        return candidate;
    } catch (...) {
        if (criminal) throw std::runtime_error("Criminal world generation failed: " + selected.provider);
        if (!companies) throw std::runtime_error("Population generation failed: " + selected.provider);
        throw;
    }
}
} // namespace
SessionState prepareCompanyWorld(const ContentSet &content, const SessionState &state,
                                const CompanyWorldSource &source, ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::Companies, content, state, source, std::move(cancellation));
}
SessionState preparePopulation(const ContentSet &content, const SessionState &state,
                               const CompanyWorldSource &source, ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::People, content, state, source, std::move(cancellation));
}
SessionState prepareSocialSecurity(const ContentSet &content, const SessionState &state,
                                   const CompanyWorldSource &source, ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::SocialSecurity, content, state, source, std::move(cancellation));
}
SessionState prepareCriminalWorld(const ContentSet &content, const SessionState &state,
                                  const CompanyWorldSource &source, ScriptCancellation cancellation) {
    return prepareGeneratedWorld(PopulationDomain::Criminal, content, state, source, std::move(cancellation));
}
} // namespace HackerElite
