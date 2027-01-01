// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/initialized_computers.h"
#include "content/content_set.h"
#include "engine/pack_rule.h"
#include "game/access_codes.h"
#include "game/academic_record.h"
#include "game/company_stock.h"
#include "game/company_world.h"
#include "game/criminal_record.h"
#include "game/game_date.h"
#include "game/opening_steps.h"
#include "game/session_random.h"
#include "game/session_files.h"
#include "game/social_security_record.h"
#include "game/world_limits.h"
#include "resources/detail.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <set>

namespace HackerElite {
namespace {
constexpr char fixedSitesFeature[] = "fixed-site-opening-v1";
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }
std::int32_t integer(const ScriptValue &value, std::int32_t low = INT32_MIN, std::int32_t high = INT32_MAX) {
    const auto number = std::get<std::int64_t>(value);
    require(number >= low && number <= high, "Initialized-computer argument out of range");
    return static_cast<std::int32_t>(number);
}
std::int64_t datePart(std::uint32_t serial, const ScriptValue &part) {
    const auto date = GameDate(serial).fields();
    const std::map<std::string_view, int> fields{{"year", date.year}, {"month", date.month}, {"day", date.day},
        {"hour", date.hour}, {"minute", date.minute}, {"second", date.second}};
    const auto found = fields.find(string(part));
    require(found != fields.end(), "Unknown date part");
    return found->second;
}
const std::string &resource(const InitializedComputerSource &source, const ScriptValue &value,
                            std::map<std::string, std::string> &resources) {
    const auto key = Detail::normalizeResourceName(string(value), "Initialized-computer resource");
    require(key.starts_with("data/") && key.size() <= 127 && key.find(':') == key.npos &&
        key.find("//") == key.npos && key.back() != '/', "Invalid data resource key");
    for (std::size_t start = 0; start < key.size();) {
        const auto end = key.find('/', start);
        const auto part = key.substr(start, end == key.npos ? key.size() - start : end - start);
        require(!part.empty() && part != "." && part != "..", "Invalid data resource component");
        if (end == key.npos) break;
        start = end + 1;
    }
    const auto found = resources.find(key);
    if (found != resources.end()) return found->second;
    require(bool(source) && resources.size() < 8, "Resource reader or limit unavailable");
    const auto bytes = source(key);
    require(bytes.size() <= 65536, "Resource exceeds 65536 bytes");
    return resources.emplace(key, std::string(bytes.begin(), bytes.end())).first->second;
}
auto selectedInitializer(const ContentSet &content) {
    auto selected = content.behavior(initializedComputersTarget);
    const auto &exports = selected.declaration.exports;
    const auto initialize = exports.find("initialize"), cypher = exports.find("administration_cypher"),
               passwords = exports.find("password_challenges");
    require(selected.requirements.contains("initialized-computers-v3") && !selected.declaration.stateSchema &&
                exports.size() == 3 && initialize != exports.end() && cypher != exports.end() && passwords != exports.end() &&
                initialize->second.arguments == std::vector{ScriptKind::Boolean} && initialize->second.result == ScriptKind::Nil &&
                cypher->second.arguments.empty() && cypher->second.result == ScriptKind::Integer &&
                passwords->second.arguments == std::vector{ScriptKind::Integer} && passwords->second.result == ScriptKind::Nil,
            "Initialized computers require the stateless initialized-computers-v3 exports");
    return selected;
}

bool hasOnlyGatewayRole(const SessionState &state) {
    return state.initializedWorld && state.initializedWorld->roles.size() == 1 &&
        state.initializedWorld->roles.contains(InitializedComputerRole::Gateway);
}

SessionState prepare(const ContentSet &content, const SessionState &state, const InitializedComputerSource &source,
                     bool newWorld, std::optional<FixedComputerOpeningPhase> phase, ScriptCancellation cancellation,
                     const Image *map = nullptr) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) throw std::runtime_error("Initialized-computer preparation cancelled");
    };
    stopped(); state.validate(content);
    if (!phase && state.initializedWorld) return state;
    const auto selected = selectedInitializer(content);
    const bool services = phase && *phase != FixedComputerOpeningPhase::Gateway;
    const bool orderedLocations = state.pendingPlayerBank && state.account.bank.empty() && services;
    if (phase) {
        require(selected.requirements.contains(std::string(fixedGatewayOpeningFeature)) &&
                    state.generation == 0 && !state.bootComplete && state.companyWorld,
                "Phased initialization requires a new world and a selected opening provider");
        if (*phase == FixedComputerOpeningPhase::Gateway) {
            require(!state.initializedWorld && state.companyWorld->companies.empty() &&
                        state.companyWorld->computers.empty(),
                    "Opening gateway requires an empty company world");
        } else {
            require(hasOnlyGatewayRole(state), "Opening services require the prepared gateway");
        }
    }
    if (orderedLocations)
        require(map && selected.requirements.contains(orderedFixedLocationsFeature),
                "Deferred fixed locations require an ordered opening provider");
    auto candidate = state;
    if (!candidate.initializedWorld) candidate.initializedWorld.emplace();
    SessionRandom random(state.randomSeed);
    bool invoking = false;
    std::set<std::string> created;
    std::set<std::string> fixedLocations;
    std::optional<ScriptFailure> childFailure;
    std::map<std::string, std::string> resources;
    const auto active = [&] { stopped(); require(invoking, "Initialized-computer hosts require initialize"); };
    const auto world = [&]() -> SessionCompanyWorld & {
        active(); require(candidate.companyWorld.has_value(), "Initialized computers require known company facts");
        return *candidate.companyWorld;
    };
    const auto computer = [&](const ScriptValue &address) -> SessionComputer & {
        auto &values = world().computers;
        const auto found = std::ranges::find(values, string(address), &SessionComputer::address);
        require(created.contains(string(address)) && found != values.end(), "Computer was not created by this initializer");
        return *found;
    };
    std::vector<ScriptHostFunction> hosts{
        {"has_world", {}, ScriptKind::Boolean, [&](auto) -> ScriptValue { active(); return candidate.companyWorld.has_value(); }},
        {"agent_name", {}, ScriptKind::String, [&](auto) -> ScriptValue { active(); return state.profile.registration.name; }},
        {"agent_code", {}, ScriptKind::String, [&](auto) -> ScriptValue { active(); return state.profile.registration.password; }},
        {"bank_address", {}, ScriptKind::String, [&](auto) -> ScriptValue { active(); return candidate.account.bank; }},
        {"account_number", {}, ScriptKind::Integer, [&](auto) -> ScriptValue { active(); return std::int64_t(state.account.number); }},
        {"date_part", {ScriptKind::String}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active();
            return datePart(state.date, a[0]);
        }},
        {"host_exists", {ScriptKind::String}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); return candidate.findHost(string(a[0])) != nullptr;
        }},
        {"has_computer", {ScriptKind::String}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); return candidate.findComputer(string(a[0])) != nullptr;
        }},
        {"has_company", {ScriptKind::String}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); return candidate.companyWorld && std::ranges::any_of(candidate.companyWorld->companies,
                [&](const auto &value) { return value.name == string(a[0]); });
        }},
        {"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
        }},
        {"random31", {}, ScriptKind::Integer, [&](auto) -> ScriptValue { active(); return std::int64_t(random.draw(0, INT32_MAX)); }},
        {"resource", {ScriptKind::String}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active();
            return resource(source, a[0], resources);
        }},
        {"company", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &values = world().companies;
                require(values.size() < 256 && std::ranges::none_of(values, [&](const auto &value) { return value.name == string(a[0]); }),
                        "Duplicate company or company limit exceeded");
                values.push_back({string(a[0]), string(a[1]), string(a[2]), integer(a[3], 0), integer(a[4], 0),
                    integer(a[5]), integer(a[6]), std::get<bool>(a[7])});
                values.back().stock.emplace();
                return {};
            }},
        {"computer", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean,
            ScriptKind::Boolean}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &values = world().computers;
                const auto address = string(a[0]);
                const auto host = std::ranges::find(candidate.hosts, address, &SessionHost::address);
                require(host != candidate.hosts.end() && !candidate.findComputer(address), "Missing host or existing canonical computer");
                const auto targetable = std::get<bool>(a[9]);
                require(!host->targetable || *host->targetable == targetable, "Conflicting known host targetability");
                host->targetable = targetable;
                values.push_back({address, string(a[1]), string(a[2]),
                    {integer(a[3], 0), integer(a[4]), integer(a[5], 0, 31), {}}, integer(a[6], 0),
                    std::get<bool>(a[7]), std::get<bool>(a[8]), {}});
                created.emplace(address); return {};
            }},
        {"system", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &values = computer(a[0]).security.systems;
                require(values.size() < WorldSecurity::maxSystems, "Security system limit exceeded");
                values.push_back({integer(a[1], 0), integer(a[2], 0), std::get<bool>(a[3]), false}); return {};
            }},
        {"account", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                computer(a[0]).addAccount({string(a[1]), string(a[2]), integer(a[3], 0)}); return {};
            }},
        {"account_field", {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &bank = computer(a[0]).records;
                const auto found = std::ranges::find_if(bank.entries(), [&](const auto &entry) {
                    const auto *name = entry.field("Name");
                    return name && *name == string(a[1]) && entry.field("Password");
                });
                require(found != bank.entries().end(), "Unknown new account");
                bank.setField(found->id, string(a[2]), string(a[3])); return {};
            }},
        {"role", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); const auto role = initializedComputerRole(string(a[0]));
            require(role.has_value(), "Unknown initialized role");
            require(candidate.initializedWorld->roles.emplace(*role, string(a[1])).second, "Role already declared"); return {};
        }}
    };
    if (phase) {
        hosts.push_back({"opening_phase", {}, ScriptKind::String, [&](auto) -> ScriptValue {
            active();
            return std::string(*phase == FixedComputerOpeningPhase::Gateway ? "gateway" : "services");
        }});
    }
    if (services) {
        hosts.push_back({"password_challenge", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer},
            ScriptKind::Nil, [&](std::span<const ScriptValue> args) -> ScriptValue {
                auto &value = computer(args[0]);
                const auto role = candidate.initializedWorld->role(value.address);
                require((role == InitializedComputerRole::InterNic || role == InitializedComputerRole::PlayerBank ||
                            fixedLocations.contains(value.address)) &&
                            !value.passwordChallenge,
                        "Opening password requires a new fixed computer without a challenge");
                value.passwordChallenge = SessionPasswordChallenge{string(args[1]), integer(args[2])};
                return {};
            }});
    }
    if (map) {
        using enum ScriptKind;
        const auto coordinate = [](std::span<const ScriptValue> args) {
            return WorldPoint{integer(args[0], 0, 592), integer(args[1], 0, 313)};
        };
        const auto land = [map](const WorldPoint &point) {
            return map->rgba[(std::size_t(point.y) * map->width + point.x) * 4] != 0;
        };
        const auto addLocation = [&, land](WorldPoint point, const std::string &address,
                                          SessionText caption, SessionText owner, bool listed) {
            require(land(point) && !candidate.findHost(address) && candidate.hosts.size() < maxWorldHosts,
                    "Invalid location or duplicate fixed address");
            candidate.hosts.push_back({address, std::move(caption), std::move(owner), point, 1, listed, {}, {}, false});
            fixedLocations.emplace(address);
        };
        hosts.push_back({"fixed_land", {Integer, Integer}, Boolean, [&, coordinate, land](auto args) -> ScriptValue {
            active();
            return land(coordinate(args));
        }});
        hosts.push_back({"fixed_occupied", {Integer, Integer}, Boolean, [&, coordinate](auto args) -> ScriptValue {
            active();
            const auto point = coordinate(args);
            return std::ranges::any_of(candidate.hosts, [&](const auto &host) {
                return std::abs(host.location.x - point.x) <= 1 && std::abs(host.location.y - point.y) <= 1;
            });
        }});
        hosts.push_back({"fixed_location", {Integer, Integer, String, String, String, String, Boolean}, Nil,
            [&, coordinate, addLocation](auto args) -> ScriptValue {
                active();
                const auto caption = [&](std::size_t value) {
                    return SessionText{std::string(initializedComputersTarget), string(args[3]), {{"value", string(args[value])}}};
                };
                addLocation(coordinate(args), string(args[2]), caption(4), caption(5), std::get<bool>(args[6]));
                return {};
            }});
        if (phase == FixedComputerOpeningPhase::WarmupServices && selected.requirements.contains(companyFactoryFeature)) {
            hosts.push_back({"create_site_company", {String, Integer, Integer, Integer, Integer}, Nil,
                [&](auto args) -> ScriptValue {
                    active();
                    const CompanyBirth birth{string(args[0]), integer(args[1], 0), integer(args[2], 0),
                                            integer(args[3]), integer(args[4])};
                    const CompanyWorldSource companySource{[map] { return *map; }, [&](std::string_view key) {
                        const auto &bytes = resource(source, ScriptValue(std::string(key)), resources);
                        return std::vector<std::uint8_t>(bytes.begin(), bytes.end());
                    }};
                    candidate.randomSeed = random.state();
                    try {
                        candidate = prepareCompanyBirth(content, candidate, birth, companySource, cancellation);
                        random = SessionRandom(candidate.randomSeed);
                    } catch (const ScriptError &error) { childFailure = error.reason; throw; }
                    return {};
                }});
        }
        if (orderedLocations) {
            hosts.push_back({"service_location", {Integer, Integer, String, String, String}, Nil,
                [&, coordinate, addLocation](auto args) -> ScriptValue {
                    active();
                    constexpr auto session = "hacker-elite:session.initialize";
                    addLocation(coordinate(args), string(args[2]), {session, string(args[3]), {}},
                                {session, string(args[4]), {}}, true);
                    return {};
                }});
            hosts.push_back({"player_bank", {String}, Nil, [&](auto args) -> ScriptValue {
                const auto &bank = computer(args[0]);
                require(candidate.account.bank.empty() && fixedLocations.contains(bank.address) &&
                            bank.security.type == 8 &&
                            candidate.initializedWorld->role(bank.address) == InitializedComputerRole::PlayerBank,
                        "Opening account requires a newly declared Player bank");
                candidate.account.bank = bank.address;
                return {};
            }});
            hosts.push_back({"service_link", {String}, Nil, [&](auto args) -> ScriptValue {
                const auto &service = computer(args[0]);
                const auto role = candidate.initializedWorld->role(service.address);
                require(role && role != InitializedComputerRole::Gateway && role != InitializedComputerRole::PlayerBank &&
                            std::ranges::find(candidate.links, service.address) == candidate.links.end(),
                        "Opening links require a new initialized service");
                candidate.links.push_back(service.address);
                return {};
            }});
        }
        hosts.push_back({"initialize_stock", {String}, Nil,
            [&, initialized = std::set<std::string>{}, stock = CompanyStockInitializer(content, cancellation)]
            (auto args) mutable -> ScriptValue {
                auto &companies = world().companies;
                const auto newborn = std::span(companies).subspan(state.companyWorld->companies.size());
                const auto company = std::ranges::find(newborn, string(args[0]), &SessionCompany::name);
                require(company != newborn.end() && initialized.emplace(company->name).second,
                        "Fixed stock requires a company born in this invocation");
                try {
                    stock.initialize(*company, candidate.date, random);
                } catch (const ScriptError &error) {
                    childFailure = error.reason;
                    throw;
                }
                return {};
            }});
    }
    if (state.pendingPlayerBank) {
        hosts.push_back({"seed_player_bank", {ScriptKind::Integer}, ScriptKind::Nil,
            [&](auto args) -> ScriptValue {
                const auto &bank = computer(ScriptValue(candidate.account.bank));
                require(bank.security.type == 8 &&
                        candidate.initializedWorld->role(bank.address) == InitializedComputerRole::PlayerBank &&
                        !candidate.pendingPlayerBank->seed,
                        "Bank seed requires a newly initialized Player bank");
                candidate.pendingPlayerBank->seed = integer(args[0]);
                return {};
            }});
    }
    if (selected.requirements.contains("computer-revelation-v1")) {
        hosts.push_back({"revelation_version", {ScriptKind::String, ScriptKind::Number}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                auto &value = computer(a[0]);
                const auto version = std::get<double>(a[1]);
                require(!value.revelationVersion && std::isfinite(version) && version >= 0 && version <= 1000 &&
                            static_cast<double>(static_cast<float>(version)) == version,
                        "Invalid or repeated Revelation version");
                value.revelationVersion = static_cast<float>(version); return {};
            }});
    }
    try {
        auto instance = content.activate(initializedComputersTarget, std::move(hosts), cancellation);
        invoking = true;
        const std::array<ScriptValue, 1> arguments{newWorld};
        instance->invoke("initialize", arguments, cancellation);
        invoking = false; stopped(); candidate.randomSeed = random.state();
        if (phase == FixedComputerOpeningPhase::Gateway) {
            require(hasOnlyGatewayRole(candidate) && candidate.companyWorld->companies.size() == 1 &&
                        candidate.companyWorld->computers.size() == 1,
                    "Opening gateway must declare only the local computer and its company");
        }
        if (candidate.pendingPlayerBank && phase != FixedComputerOpeningPhase::Gateway)
            require(candidate.pendingPlayerBank->seed.has_value(), "Opening Player bank is missing its seed");
        require(std::ranges::all_of(fixedLocations, [&](const auto &address) { return created.contains(address); }),
                "Fixed location is missing its computer");
        candidate.validate(content); stopped(); return candidate;
    } catch (const ScriptError &error) {
        throw ScriptError(childFailure.value_or(error.reason), "Initialized-computer preparation failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Initialized-computer preparation failed: " + selected.provider); }
}
} // namespace

SessionState prepareInitializedComputers(const ContentSet &content, const SessionState &state,
                                        const InitializedComputerSource &source, bool newWorld,
                                        ScriptCancellation cancellation) {
    return prepare(content, state, source, newWorld, std::nullopt, std::move(cancellation));
}

SessionState prepareFixedComputerOpening(const ContentSet &content, const SessionState &state,
                                         const CompanyWorldSource &source, FixedComputerOpeningPhase phase,
                                         ScriptCancellation cancellation) {
    if (phase != FixedComputerOpeningPhase::Gateway &&
        content.behavior(initializedComputersTarget).requirements.contains(fixedSitesFeature)) {
        require(bool(source.mask), "Fixed opening sites require a map source");
        const auto map = source.mask();
        map.validate();
        require(map.width == 594 && map.height == 315, "Fixed opening requires a 594 by 315 mask");
        auto candidate = prepare(content, state, source.read, true, phase, cancellation, &map);
        if (state.pendingPlayerBank && state.account.bank.empty())
            candidate = prepareRemoteFiles(content, candidate, cancellation);
        return candidate;
    }
    return prepare(content, state, source.read, true, phase, std::move(cancellation));
}

SessionState prepareOpeningRegistration(const ContentSet &content, const SessionState &state,
                                        ScriptCancellation cancellation) {
    if (!state.pendingPlayerBank) return state;
    state.validate(content);
    require(state.initializedWorld && state.companyWorld && state.financial && state.population &&
            state.socialSecurity && state.criminal && state.pendingPlayerBank->seed,
            "Opening registration requires prepared services, records and banks");
    constexpr std::string_view target = "hacker-elite:session.registration";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto entry = exports.find("register");
    require(selected.requirements.contains(openingRegistrationFeature) && !selected.declaration.stateSchema &&
            exports.size() == 1 && entry != exports.end() && entry->second.arguments.empty() &&
            entry->second.result == ScriptKind::Nil,
            "Invalid opening-registration-v1 contract");

    auto candidate = state;
    const auto role = [&](InitializedComputerRole key) -> const std::string & {
        const auto found = candidate.initializedWorld->roles.find(key);
        require(found != candidate.initializedWorld->roles.end(), "Registration service is missing");
        return found->second;
    };
    const auto &address = role(InitializedComputerRole::PlayerBank);
    const auto &internal = role(InitializedComputerRole::UplinkInternal);
    require(address == state.account.bank, "Registration bank does not match opening");
    auto bank = std::ranges::find(candidate.financial->banks, address, &SessionFinancialBank::host);
    require(bank != candidate.financial->banks.end() && bank->accounts.previousNumber(),
            "Registration bank has no account cursor");
    const auto computer = [&](const std::string &host) -> SessionComputer & {
        const auto found = std::ranges::find(candidate.companyWorld->computers, host, &SessionComputer::address);
        require(found != candidate.companyWorld->computers.end(), "Registration computer is missing");
        return *found;
    };
    const auto &profile = state.profile.registration;
    SessionRandom random(state.randomSeed);
    bool invoking = false, accountCreated = false, servicesAdded = false;
    std::set<std::string_view> records;
    std::optional<ScriptFailure> recordFailure;
    const auto active = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Opening registration cancelled");
        require(invoking, "Registration hosts require register");
    };
    const auto addRecord = [&](std::string_view key, const std::optional<std::string> &host, PersonRecordRule &rule) {
        require(host && records.emplace(key).second, "Missing or repeated registration record");
        try {
            auto result = rule.registered(profile.name, random.state());
            computer(*host).records.insertSorted(std::move(result.fields), "Name");
            random = SessionRandom(result.randomSeed);
        } catch (const ScriptError &error) {
            // The registration host boundary converts the nested exception to a Lua error.
            recordFailure = error.reason;
            throw;
        }
    };
    using enum ScriptKind;
    std::vector<ScriptHostFunction> hosts{
        {"random", {Integer, Integer}, Integer, [&](auto args) -> ScriptValue {
            active();
            return std::int64_t(random.draw(integer(args[0]), integer(args[1])));
        }},
        {"bank_cursor", {}, Integer, [&](auto) -> ScriptValue {
            active();
            return std::int64_t(*bank->accounts.previousNumber());
        }},
        {"bank_has", {Integer}, Boolean, [&](auto args) -> ScriptValue {
            active();
            return bank->accounts.find(integer(args[0])) != nullptr;
        }},
        {"date_part", {String}, Integer, [&](auto args) -> ScriptValue {
            active();
            return datePart(candidate.date, args[0]);
        }},
        {"open_account", {Integer, Integer, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            active();
            require(!accountCreated, "Opening account already created");
            const auto number = integer(args[0]);
            const auto name = std::to_string(number);
            bank->accounts.insert({number, CurrentFinancialAccount{}});
            computer(address).records.insertSorted({{"Name", name}, {"Account Number", name},
                {"Password", profile.password}, {"Security", std::to_string(integer(args[3], 0))}}, "Name");
            candidate.account = {address, number, integer(args[1]), integer(args[2]), {}};
            candidate.codes.push_back({address, userIdAccessCode(name, profile.password)});
            candidate.rememberLink(address);
            accountCreated = true;
            return {};
        }},
        {"register_services", {Integer, String}, Nil, [&](auto args) -> ScriptValue {
            active();
            require(accountCreated && !servicesAdded, "Internal Services requires the newly opened account");
            auto &services = computer(internal);
            services.addAccount({profile.name, profile.password, integer(args[0], 0)});
            const auto member = services.records.entries().back().id;
            require(services.records.setField(member, "Account Number", std::to_string(candidate.account.number)) &&
                    services.records.setField(member, "Created", string(args[1])),
                    "Internal Services registration record is missing");
            candidate.codes.push_back({internal, userIdAccessCode(profile.name, profile.password)});
            servicesAdded = true;
            return {};
        }},
        {"register_record", {String}, Nil, [&](auto args) -> ScriptValue {
            active();
            require(servicesAdded, "Player records require the Internal Services registration");
            const auto &kind = string(args[0]);
            if (kind == "social") {
                SocialSecurityRecordRule rule(content, cancellation);
                addRecord("social", candidate.socialSecurity->host, rule);
            } else if (kind == "criminal") {
                CriminalRecordRule rule(content, cancellation);
                addRecord("criminal", candidate.criminal->host, rule);
            } else {
                require(kind == "academic", "Unknown registration record kind");
                AcademicRecordRule rule(content, cancellation);
                addRecord("academic", candidate.population->academicHost, rule);
            }
            return {};
        }}
    };
    try {
        auto instance = content.activate(target, std::move(hosts), cancellation);
        invoking = true;
        instance->invoke("register", {}, cancellation);
        active();
        invoking = false;
    } catch (const ScriptError &error) {
        throw ScriptError(recordFailure.value_or(error.reason), "Opening registration failed: " + selected.provider);
    }
    require(accountCreated && servicesAdded && records.size() == 3, "Incomplete Player registration");
    candidate.pendingPlayerBank.reset();
    candidate.randomSeed = random.state();
    candidate.validate(content);
    return candidate;
}

SessionState prepareAdministrationCypher(const ContentSet &content, const SessionState &state,
                                         ScriptCancellation cancellation) {
    if (cancellation && cancellation->load()) throw std::runtime_error("Administration cypher preparation cancelled");
    if (!state.initializedWorld) return state;
    const auto role = state.initializedWorld->roles.find(InitializedComputerRole::UplinkInternal);
    if (role == state.initializedWorld->roles.end()) return state;
    const auto *computer = state.findComputer(role->second);
    require(computer, "Administration cypher requires its canonical computer");
    if (computer->cypherDifficulty) return state;
    const auto selected = selectedInitializer(content);
    try {
        auto instance = content.activate(initializedComputersTarget, {}, cancellation);
        const auto difficulty = integer(instance->invoke("administration_cypher", {}, cancellation), 0);
        if (cancellation && cancellation->load()) throw std::runtime_error("Administration cypher preparation cancelled");
        auto result = state;
        std::ranges::find(result.companyWorld->computers, role->second, &SessionComputer::address)->cypherDifficulty = difficulty;
        result.validate(content);
        return result;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Administration cypher preparation failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Administration cypher preparation failed: " + selected.provider); }
}
SessionState preparePasswordChallenges(const ContentSet &content, const SessionState &state,
                                        const InitializedComputerSource &source, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) throw std::runtime_error("Password-challenge preparation cancelled");
    };
    stopped(); state.validate(content);
    struct Target { std::size_t computer; std::string_view kind; };
    std::vector<Target> targets;
    if (state.companyWorld) for (std::size_t i = 0; i < state.companyWorld->computers.size(); ++i) {
        const auto &computer = state.companyWorld->computers[i];
        if (computer.passwordChallenge) continue;
        const auto role = state.initializedWorld ? state.initializedWorld->role(computer.address) : std::nullopt;
        if (state.findFinancialBank(computer.address) || role == InitializedComputerRole::PlayerBank)
            targets.push_back({i, "bank"});
        else if (role == InitializedComputerRole::InterNic) targets.push_back({i, "internic"});
    }
    if (targets.empty()) return state;
    const auto selected = selectedInitializer(content);
    auto candidate = state;
    SessionRandom random(state.randomSeed);
    bool invoking = false;
    std::set<std::size_t> written;
    std::map<std::string, std::string> resources;
    const auto active = [&] { stopped(); require(invoking, "Password-challenge hosts require password_challenges"); };
    const auto target = [&](const ScriptValue &value) -> const Target & {
        active(); const auto index = integer(value, 0);
        require(std::size_t(index) < targets.size(), "Password-challenge index out of range");
        return targets[index];
    };
    std::vector<ScriptHostFunction> hosts{
        {"password_kind", {ScriptKind::Integer}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            return std::string(target(a[0]).kind);
        }},
        {"password", {ScriptKind::Integer, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &entry = target(a[0]);
                require(written.emplace(entry.computer).second, "Password challenge was already written");
                candidate.companyWorld->computers[entry.computer].passwordChallenge =
                    SessionPasswordChallenge{string(a[1]), integer(a[2])};
                return {};
            }},
        {"resource", {ScriptKind::String}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); return resource(source, a[0], resources);
        }},
        {"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
            }},
        {"random31", {}, ScriptKind::Integer, [&](auto) -> ScriptValue {
            active(); return std::int64_t(random.draw(0, INT32_MAX));
        }}
    };
    try {
        auto instance = content.activate(initializedComputersTarget, std::move(hosts), cancellation);
        invoking = true;
        const std::array<ScriptValue, 1> arguments{std::int64_t(targets.size())};
        instance->invoke("password_challenges", arguments, cancellation);
        invoking = false; stopped();
        require(written.size() == targets.size(), "Password challenge preparation omitted a target");
        candidate.randomSeed = random.state(); candidate.validate(content); stopped(); return candidate;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Password-challenge preparation failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Password-challenge preparation failed: " + selected.provider); }
}
namespace {
const SessionComputer *unassignedTypeZeroSite(const SessionState &candidate, std::string_view address) {
    const auto *computer = candidate.findComputer(address);
    if (!computer || computer->security.type != 0 || candidate.initializedWorld->role(address) ||
        candidate.findFinancialBank(address) || (candidate.population && candidate.population->academicHost == address) ||
        (candidate.criminal && candidate.criminal->host == address) ||
        (candidate.socialSecurity && candidate.socialSecurity->host == address)) return nullptr;
    return computer;
}
} // namespace
void recoverServiceRoles(const ContentSet &content, SessionState &candidate, const ScriptCancellation &cancellation) {
    if (!candidate.initializedWorld || !candidate.companyWorld) return;
    constexpr auto target = "hacker-elite:session.restore-service-roles";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto run = exports.find("run");
    require(selected.requirements.contains("restore-service-roles-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && run != exports.end() && run->second.arguments.empty() &&
            run->second.result == ScriptKind::Nil, "Invalid service role recovery contract");
    constexpr unsigned market = 1u, notices = 2u, introversion = 4u, protovision = 8u;
    OpeningSteps steps("Service role recovery", market | notices | introversion | protovision, cancellation);
    auto flow = content.activate(target, {
        steps.bind("recover_stock_market", market, 0, [&] { recoverStockMarketRole(content, candidate, cancellation); }),
        steps.bind("recover_fixed_notices", notices, 0, [&] { recoverFixedNoticeRoles(content, candidate, cancellation); }),
        steps.bind("recover_introversion", introversion, 0, [&] { recoverIntroversionRole(content, candidate, cancellation); }),
        steps.bind("recover_protovision", protovision, 0, [&] { recoverProtovisionRole(content, candidate, cancellation); }),
    }, cancellation);
    steps.invoke(*flow, "run");
}

void recoverStockMarketRole(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) {
    if (!candidate.initializedWorld || !candidate.companyWorld ||
        candidate.initializedWorld->roles.contains(InitializedComputerRole::StockMarket)) return;
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.stock-market";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto recover = exports.find("recover");
    require(!selected.declaration.stateSchema && recover != exports.end() && recover->second.arguments.empty() &&
            recover->second.result == String, "Stock market recovery requires a stateless address query");
    auto rule = content.activate(target, {{"existing_site", {String, String, String}, Boolean,
        [&](std::span<const ScriptValue> args) -> ScriptValue {
            const auto *computer = unassignedTypeZeroSite(candidate, string(args[0]));
            return computer && computer->name == string(args[1]) && computer->company == string(args[2]);
        }}}, cancellation);
    const auto address = std::get<std::string>(rule->invoke("recover", {}, cancellation));
    if (address.empty()) return;
    if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Stock market recovery cancelled");
    require(unassignedTypeZeroSite(candidate, address), "Recovered stock market must be an existing unassigned type-0 computer");
    candidate.initializedWorld->roles.emplace(InitializedComputerRole::StockMarket, address);
}
void recoverFixedNoticeRoles(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) {
    if (!candidate.initializedWorld || !candidate.companyWorld ||
        std::ranges::all_of(fixedNoticeRoles, [&](auto role) { return candidate.initializedWorld->roles.contains(role); }))
        return;
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.fixed-notices";
    constexpr auto plan = "hacker-elite:world.fixed-notice-recovery";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto recover = exports.find("recover");
    require(!selected.declaration.stateSchema && recover != exports.end() &&
            recover->second.arguments == std::vector{String} && recover->second.result == String,
            "Fixed notice recovery requires a stateless address query");
    auto roles = candidate.initializedWorld->roles;
    const auto available = [&](std::string_view address) -> const SessionComputer * {
        const auto *computer = unassignedTypeZeroSite(candidate, address);
        if (!computer || computer->layout || std::ranges::any_of(roles,
                [&](const auto &role) { return role.second == address; }))
            return nullptr;
        return computer;
    };
    const auto noticeRole = [&](const ScriptValue &value) {
        const auto role = initializedComputerRole(string(value));
        require(role && std::ranges::find(fixedNoticeRoles, *role) != fixedNoticeRoles.end(),
                "Unknown fixed notice role");
        return *role;
    };
    bool invoking = false;
    const ScriptHostFunction existingSite{"existing_site", {String, String, String}, Boolean,
        [&](auto args) -> ScriptValue {
            require(invoking, "Fixed notice query outside recovery");
            const auto *computer = available(string(args[0]));
            return computer && computer->name == string(args[1]) && computer->company == string(args[2]);
        }};
    std::unique_ptr<BehaviorInstance> rule;
    std::set<InitializedComputerRole> attempted;
    const auto failure = [&] {
        return "Fixed notice recovery failed: " + content.behavior(plan).provider + " / " + selected.provider;
    };
    try {
        invokeCheckedPackEffect(content, plan, "fixed-notice-recovery-v1", {
            {"role_missing", {String}, Boolean, [&](auto args) {
                return !roles.contains(noticeRole(args[0]));
            }},
            {"recover_notice", {String}, Nil, [&](auto args) -> ScriptValue {
                const auto role = noticeRole(args[0]);
                require(!roles.contains(role) && attempted.insert(role).second,
                        "Fixed notice recovery requires a missing unvisited role");
                if (!rule) rule = content.activate(target, {existingSite}, cancellation);
                invoking = true;
                const auto address = std::get<std::string>(rule->invoke("recover", args, cancellation));
                invoking = false;
                if (!address.empty()) {
                    require(available(address), "Fixed notice must use an existing unassigned type-0 computer");
                    roles.emplace(role, address);
                }
                return {};
            }},
        }, cancellation);
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Fixed notice recovery cancelled");
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, failure());
    } catch (...) { throw std::runtime_error(failure()); }
    candidate.initializedWorld->roles.swap(roles);
}
void recoverIntroversionRole(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) {
    constexpr auto role = InitializedComputerRole::Introversion;
    if (!candidate.initializedWorld || !candidate.companyWorld || candidate.initializedWorld->roles.contains(role)) return;
    const auto available = [&](std::string_view address) -> const SessionComputer * {
        const auto *computer = unassignedTypeZeroSite(candidate, address);
        return computer && computer->passwordChallenge && !computer->layout && !computer->highSecurity
            ? computer : nullptr;
    };
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.introversion";
    const auto selected = content.behavior(target);
    const auto recover = selected.declaration.exports.find("recover");
    require(!selected.declaration.stateSchema && recover != selected.declaration.exports.end() &&
            recover->second.arguments.empty() && recover->second.result == String,
            "Introversion recovery requires a stateless address query");
    try {
        auto rule = content.activate(target, {{"existing_site", {String, String, String}, Boolean,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                const auto *computer = available(string(args[0]));
                return computer && computer->name == string(args[1]) && computer->company == string(args[2]);
            }}}, cancellation);
        const auto address = std::get<std::string>(rule->invoke("recover", {}, cancellation));
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Introversion recovery cancelled");
        if (address.empty()) return;
        require(available(address), "Introversion requires an existing standalone password computer");
        candidate.initializedWorld->roles.emplace(role, address);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Introversion recovery failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Introversion recovery failed: " + selected.provider); }
}
void recoverProtovisionRole(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) {
    constexpr auto role = InitializedComputerRole::Protovision;
    if (!candidate.initializedWorld || !candidate.companyWorld || candidate.initializedWorld->roles.contains(role)) return;
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.protovision";
    const auto selected = content.behavior(target);
    const auto recover = selected.declaration.exports.find("recover");
    require(!selected.declaration.stateSchema && recover != selected.declaration.exports.end() &&
            recover->second.arguments.empty() && recover->second.result == Nil,
            "Protovision recovery requires a stateless site query");
    using Site = std::pair<std::string, SessionPasswordChallenge>;
    std::optional<Site> site;
    bool invoked = false;
    bool recognized = false;
    try {
        auto rule = content.activate(target, {{"recognize_site", {String, String, String, String, Integer}, Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                require(invoked && !recognized, "Protovision permits one site recognition during recovery");
                recognized = true;
                const auto &address = string(args[0]);
                const auto *computer = unassignedTypeZeroSite(candidate, address);
                if (computer && !computer->layout && !computer->highSecurity &&
                    computer->name == string(args[1]) && computer->company == string(args[2])) {
                    const auto &code = string(args[3]);
                    require(code.size() <= 63, "Protovision challenge exceeds the supported length");
                    site.emplace(address, SessionPasswordChallenge{code, integer(args[4])});
                }
                return {};
            }}}, cancellation);
        invoked = true;
        rule->invoke("recover", {}, cancellation);
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Protovision recovery cancelled");
        if (!site) return;
        auto computer = std::ranges::find(candidate.companyWorld->computers, site->first, &SessionComputer::address);
        require(computer != candidate.companyWorld->computers.end(), "Recovered game server is missing");
        candidate.initializedWorld->roles.emplace(role, std::move(site->first));
        if (!computer->passwordChallenge) computer->passwordChallenge.emplace(std::move(site->second));
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Protovision recovery failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Protovision recovery failed: " + selected.provider); }
}
} // namespace HackerElite
