// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_limits.h"
#include "game/security_reset.h"
#include "game/session_random.h"
#include "resources/detail.h"
#include "scripts/program.h"
#include <exception>
#include <algorithm>
#include <array>
#include <map>
#include <nlohmann/json.hpp>
#include <set>
#include <ranges>
#include <cmath>

namespace HackerElite {
namespace {
void require(bool value) { if (!value) throw std::runtime_error("Invalid security reset contract or scope"); }
constexpr unsigned report = 1, acknowledgeDeletion = 2, untrack = 4, notify = 8, clearInfection = 16;

std::vector<SecurityRecoveryStep> legacyRecoverySteps(unsigned effects) {
    using enum SecurityRecoveryStep;
    constexpr std::array order{
        std::pair{report, Report}, std::pair{0u, Restart}, std::pair{untrack, Untrack},
        std::pair{notify, Notify}, std::pair{clearInfection, ClearInfection},
        std::pair{acknowledgeDeletion, AcknowledgeDeletion},
    };
    std::vector<SecurityRecoveryStep> steps;
    for (const auto [flag, step] : order)
        if (!flag || (effects & flag)) steps.push_back(step);
    return steps;
}

std::vector<SecurityRecoveryStep> recoverySteps(std::string_view sequence) {
    using enum SecurityRecoveryStep;
    constexpr std::array<std::pair<std::string_view, SecurityRecoveryStep>, 6> names{{
        {"report", Report}, {"restart", Restart}, {"untrack", Untrack}, {"notify", Notify},
        {"clear-infection", ClearInfection}, {"acknowledge-deletion", AcknowledgeDeletion},
    }};
    std::vector<SecurityRecoveryStep> steps;
    for (const auto word : sequence | std::views::split(' ')) {
        const std::string_view name(word.begin(), word.end());
        const auto step = std::ranges::find_if(names, [&](const auto &entry) { return entry.first == name; });
        require(step != names.end() && std::ranges::find(steps, step->second) == steps.end());
        steps.push_back(step->second);
    }
    require(std::ranges::find(steps, Restart) != steps.end());
    return steps;
}

bool text(std::string_view value, std::size_t limit) {
    if (value.size() > limit || value.find('\0') != value.npos) return false;
    try { (void)nlohmann::json(value).dump(); return true; }
    catch (const nlohmann::json::exception &) { return false; }
}
std::size_t index(const ScriptValue &value, std::size_t size) {
    const auto result = std::get<std::int64_t>(value);
    require(result >= 0 && std::uint64_t(result) < size);
    return static_cast<std::size_t>(result);
}
std::int32_t integer(const ScriptValue &value) {
    const auto result = std::get<std::int64_t>(value);
    require(result >= INT32_MIN && result <= INT32_MAX); return static_cast<std::int32_t>(result);
}
void validate(std::span<const SecurityResetComputer> computers, bool allowUnknownName) {
    require(computers.size() <= maxWorldHosts);
    std::set<std::string_view> addresses;
    for (const auto &c : computers) {
        require(!c.address.empty() && text(c.address,23) && addresses.emplace(c.address).second &&
            (!c.name.empty() || (allowUnknownName && !c.writable)) && text(c.name,63) && text(c.role,63) && c.type >= 0 &&
            c.systems.size() <= WorldSecurity::maxSystems && c.accounts.size() <= 256);
        for (const auto &s : c.systems) require(s.type >= 0 && s.level >= 0);
        if (c.logs) c.logs->validate();
        if (c.deletion) require(c.deletion->date && text(c.deletion->company,63));
        if (c.revelationVersion) require(std::isfinite(*c.revelationVersion) && *c.revelationVersion >= 0 && *c.revelationVersion <= 1000);
        std::set<RecordId> ids; std::set<std::string_view> accounts;
        const bool market = c.type == 0 && c.role == "stock-market";
        for (const auto &a : c.accounts)
            require(a.id && ids.emplace(a.id).second && (market || !a.name.empty()) && text(a.name,127) &&
                    (market || c.type == 8 || accounts.emplace(a.name).second));
    }
}
} // namespace
SecurityResetRule::SecurityResetRule(const ContentSet &content, ScriptCancellation cancellation, std::string_view target)
    : _content(&content), _target(target), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(_target);
    _provider = selected.provider;
    _infectedRecovery = selected.requirements.contains("security-offline-recovery-v2");
    _scriptedRecovery = selected.requirements.contains("security-offline-recovery-v3");
    _orderedRecovery = selected.requirements.contains("security-offline-recovery-v4");
    _offlineRecovery = _orderedRecovery || _scriptedRecovery || _infectedRecovery ||
        selected.requirements.contains("security-offline-recovery-v1");
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](std::string_view name, std::vector<ScriptKind> args, ScriptKind result) {
        const auto found = exports.find(std::string(name));
        return found != exports.end() && found->second.arguments == args && found->second.result == result;
    };
    require(selected.requirements.contains("security-reset-v3") && !selected.declaration.stateSchema && exports.size() == 5 &&
        matches("change_codes", {ScriptKind::Integer}, ScriptKind::Nil) &&
        matches("check", {ScriptKind::Integer}, ScriptKind::Nil) && matches("sweep", {}, ScriptKind::Nil) && matches("disconnect", {ScriptKind::Integer}, ScriptKind::Nil) &&
        matches("next_deadline", {ScriptKind::Integer,ScriptKind::Boolean}, ScriptKind::Integer));
}
bool SecurityResetRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
std::uint32_t SecurityResetRule::nextDeadline(std::uint32_t date, bool initial) {
    require(date > 0);
    if (!checkActive()) throw std::runtime_error("Security reset rule is inactive");
    try {
        auto instance = _content->activate(_target, {}, _cancellation);
        const std::array<ScriptValue,2> args{std::int64_t(date), initial};
        const auto result = std::get<std::int64_t>(instance->invoke("next_deadline", args, _cancellation));
        require(checkActive() && result > 0 && result <= UINT32_MAX && (initial ? result >= date : result > date));
        return static_cast<std::uint32_t>(result);
    } catch (...) {
        _failed = true; throw std::runtime_error("Security reset deadline evaluation failed: " + _provider);
    }
}
SecurityResetCandidate SecurityResetRule::sweep(std::span<const SecurityResetComputer> computers, SessionRandomState seed,
    const SecurityResetSource &source, std::span<const SecurityResetMission> missions, const SecurityBreachCallback &breach,
    const SecurityDeletionCallback &deletion, const SecurityRecoveryCallback &recover) {
    return prepare(Operation::Sweep, computers, {}, 0, seed, source, missions, breach, deletion, recover);
}
SecurityResetCandidate SecurityResetRule::disconnect(std::span<const SecurityResetComputer> computers,
    std::span<const SecurityResetHop> route, std::int32_t cursor, SessionRandomState seed, const SecurityResetSource &source) {
    require(route.size() >= 2 && route.size() <= WorldSecurity::maxRoute && cursor >= 0 && std::size_t(cursor) < route.size());
    std::set<std::size_t> seen;
    for (const auto &hop : route)
        require(hop.account >= -1 && (!hop.computer || (*hop.computer < computers.size() && seen.insert(*hop.computer).second)));
    return prepare(Operation::Disconnect, computers, route, cursor, seed, source);
}
SecurityResetCandidate SecurityResetRule::changeCodes(std::span<const SecurityResetComputer> computers,
    std::size_t computer, SessionRandomState seed, const SecurityResetSource &source) {
    require(computer < computers.size() && computer < maxWorldHosts && computers[computer].writable);
    return prepare(Operation::ChangeCodes, computers, {}, std::int32_t(computer), seed, source);
}
SecurityResetCandidate SecurityResetRule::prepare(Operation operation, std::span<const SecurityResetComputer> computers,
    std::span<const SecurityResetHop> route, std::int32_t cursor, SessionRandomState seed, const SecurityResetSource &source,
    std::span<const SecurityResetMission> missions, const SecurityBreachCallback &breach,
    const SecurityDeletionCallback &deletion, const SecurityRecoveryCallback &recover) {
    const bool disconnect = operation == Operation::Disconnect;
    const bool changeCodes = operation == Operation::ChangeCodes;
    validate(computers,operation != Operation::Sweep); require(seed.valid() && missions.size() <= 256);
    for (const auto &mission : missions) require(text(mission.target, 23));
    if (!checkActive()) throw std::runtime_error("Security reset rule is inactive");
    try {
        SecurityResetCandidate candidate{{},{},{},seed}; SessionRandom random(seed);
        bool running = false;
        std::exception_ptr nestedError;
        const auto active = [&] { require(running && checkActive()); };
        std::optional<std::size_t> checking;
        if (changeCodes) checking = std::size_t(cursor);
        const auto at = [&](const ScriptValue &value) {
            active(); const auto c = index(value, computers.size()); require(!checking || c == *checking); return c;
        };
        const auto system = [&](std::span<const ScriptValue> a) -> const SecuritySystemState & {
            const auto c = at(a[0]); return computers[c].systems[index(a[1], computers[c].systems.size())];
        };
        std::map<std::string,std::string> resources;
        std::set<std::pair<std::size_t,RecordId>> passwords;
        std::set<std::pair<std::size_t,std::size_t>> enabled;
        std::set<std::size_t> lost;
        const auto enable = [&](std::size_t c, std::size_t s) {
            if (computers[c].systems[s].enabled) return;
            require(computers[c].writable && enabled.emplace(c,s).second);
            candidate.enabled.push_back({c,s});
        };
        std::vector<ScriptHostFunction> hosts{
            {"computer_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
                active(); return std::int64_t(computers.size());
            }},
            {"name_compare", {ScriptKind::Integer,ScriptKind::Integer}, ScriptKind::Integer,
             [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &left = computers[at(a[0])].name, &right = computers[at(a[1])].name;
                require(!left.empty() && !right.empty());
                const auto result = left.compare(right);
                return std::int64_t(result < 0 ? -1 : result > 0 ? 1 : 0);
             }},
            {"account_name", {ScriptKind::Integer,ScriptKind::Integer}, ScriptKind::String,
             [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto c = at(a[0]); return computers[c].accounts[index(a[1],computers[c].accounts.size())].name;
             }},
            {"account_index", {ScriptKind::Integer,ScriptKind::String}, ScriptKind::Integer,
             [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto c = at(a[0]); const auto &accounts = computers[c].accounts;
                const auto found = std::ranges::find(accounts, std::get<std::string>(a[1]), &SecurityResetAccount::name);
                return found == accounts.end() ? std::int64_t(-1) : std::int64_t(found-accounts.begin());
             }},
            {"password", {ScriptKind::Integer,ScriptKind::Integer,ScriptKind::String}, ScriptKind::Nil,
             [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto c = at(a[0]); const auto &account = computers[c].accounts[index(a[1],computers[c].accounts.size())];
                const auto &value = std::get<std::string>(a[2]);
                require(computers[c].writable && !value.empty() && text(value,63) && passwords.emplace(c,account.id).second);
                candidate.passwords.push_back({c,account.id,value}); return {};
             }},
            {"enable", {ScriptKind::Integer,ScriptKind::Integer}, ScriptKind::Nil,
             [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto c = at(a[0]); enable(c,index(a[1],computers[c].systems.size())); return {};
             }},
            {"enable_all", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto c = at(a[0]); for (std::size_t s=0;s<computers[c].systems.size();++s) enable(c,s); return {};
            }},
            {"lost_login", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto c = at(a[0]); require(disconnect && lost.emplace(c).second); candidate.lostLogins.push_back(c); return {};
            }},
            {"random", {ScriptKind::Integer,ScriptKind::Integer}, ScriptKind::Integer,
             [&](std::span<const ScriptValue> a) -> ScriptValue { active(); return std::int64_t(random.draw(integer(a[0]),integer(a[1]))); }},
            {"resource", {ScriptKind::String}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto key = Detail::normalizeResourceName(std::get<std::string>(a[0]), "Security reset resource");
                require(key.starts_with("data/") && key.size() <= 127 && key.find(':') == key.npos && key.back() != '/');
                std::size_t start=0;
                while (start < key.size()) {
                    const auto end=key.find('/',start);const auto part=key.substr(start,end==key.npos ? key.size()-start : end-start);
                    require(!part.empty() && part != "." && part != "..");if(end==key.npos)break;start=end+1;
                }
                if (const auto found=resources.find(key);found!=resources.end()) return found->second;
                require(bool(source) && resources.size()<8);const auto bytes=source(key);active();require(bytes.size()<=65536);
                return resources.emplace(key,std::string(bytes.begin(),bytes.end())).first->second;
            }}
        };
        const auto computer = [&](std::string name, ScriptKind kind, auto read) {
            hosts.push_back({std::move(name),{ScriptKind::Integer},kind,
                [&,read](std::span<const ScriptValue> a) -> ScriptValue {return read(computers[at(a[0])]);}});
        };
        computer("computer_name",ScriptKind::String,[](const auto &c)->ScriptValue{require(!c.name.empty());return c.name;});
        computer("computer_address",ScriptKind::String,[](const auto &c)->ScriptValue{return c.address;});
        computer("computer_role",ScriptKind::String,[](const auto &c)->ScriptValue{return c.role;});
        computer("computer_type",ScriptKind::Integer,[](const auto &c)->ScriptValue{return std::int64_t(c.type);});
        computer("computer_running",ScriptKind::Boolean,[](const auto &c)->ScriptValue{return c.running;});
        computer("computer_writable",ScriptKind::Boolean,[](const auto &c)->ScriptValue{return c.writable;});
        computer("system_count",ScriptKind::Integer,[](const auto &c)->ScriptValue{return std::int64_t(c.systems.size());});
        computer("account_count",ScriptKind::Integer,[](const auto &c)->ScriptValue{return std::int64_t(c.accounts.size());});
        const auto field = [&](std::string name, ScriptKind kind, auto read) {
            hosts.push_back({std::move(name),{ScriptKind::Integer,ScriptKind::Integer},kind,
                [&,read](std::span<const ScriptValue> a)->ScriptValue{return read(system(a));}});
        };
        field("system_type",ScriptKind::Integer,[](const auto &s)->ScriptValue{return std::int64_t(s.type);});
        field("system_level",ScriptKind::Integer,[](const auto &s)->ScriptValue{return std::int64_t(s.level);});
        field("system_enabled",ScriptKind::Boolean,[](const auto &s)->ScriptValue{return s.enabled;});
        field("system_bypassed",ScriptKind::Boolean,[](const auto &s)->ScriptValue{return s.bypassed;});

        std::map<std::size_t, std::vector<AccessLogPair>> changedLogs;
        const auto logs = [&](std::size_t c) -> const std::vector<AccessLogPair> & {
            require(computers[c].logs.has_value());
            const auto changed = changedLogs.find(c);
            return changed == changedLogs.end() ? computers[c].logs->entries() : changed->second;
        };
        std::set<std::size_t> unavailableLogs;
        std::set<std::pair<std::size_t,std::size_t>> incidents;
        std::vector<ScriptHostFunction> computerHosts;
        std::set<std::size_t> checked, deleted, recovered;
        if (operation == Operation::Sweep) {
            struct LogSlot {
                std::size_t computer, slot;
                const AccessLogPair &pair;
            };
            const auto logSlot = [&](std::span<const ScriptValue> a, bool visible) {
                const auto c = at(a[0]);
                const auto &entries = logs(c);
                const auto slot = index(a[1], entries.size());
                require(!visible || entries[slot].visible.has_value());
                return LogSlot{c, slot, entries[slot]};
            };
            hosts.push_back({"logs_known", {ScriptKind::Integer}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a)->ScriptValue { return computers[at(a[0])].logs.has_value(); }});
            hosts.push_back({"logs_unavailable", {ScriptKind::Integer}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    const auto c = at(a[0]); require(!computers[c].logs && unavailableLogs.emplace(c).second);
                    candidate.observations.emplace_back(SecurityLogUnavailable{c}); return {};
                }});
            hosts.push_back({"log_extent", {ScriptKind::Integer}, ScriptKind::Integer,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    return std::int64_t(logs(at(a[0])).size());
                }});
            hosts.push_back({"log_populated", {ScriptKind::Integer,ScriptKind::Integer}, ScriptKind::Boolean,
                [&,logSlot](std::span<const ScriptValue> a)->ScriptValue {
                    return logSlot(a, false).pair.visible.has_value();
                }});
            hosts.push_back({"log_suspicion", {ScriptKind::Integer,ScriptKind::Integer}, ScriptKind::Integer,
                [&,logSlot](std::span<const ScriptValue> a)->ScriptValue {
                    return std::int64_t(logSlot(a, true).pair.visible->suspicious);
                }});
            hosts.push_back({"log_owner", {ScriptKind::Integer,ScriptKind::Integer}, ScriptKind::String,
                [&,logSlot](std::span<const ScriptValue> a)->ScriptValue {
                    return logSlot(a, true).pair.visible->owner;
                }});
            hosts.push_back({"log_set_suspicion", {ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::String}, ScriptKind::Nil,
                [&,logSlot](std::span<const ScriptValue> a)->ScriptValue {
                    const auto [c, s, previous] = logSlot(a, true);
                    const auto value = integer(a[2]);
                    const auto &scope = std::get<std::string>(a[3]);
                    require(computers[c].writable && (scope == "visible" || scope == "paired"));

                    const bool paired = scope == "paired";
                    if (previous.visible->suspicious == value && (!paired || previous.original->suspicious == value))
                        return {};

                    candidate.observations.emplace_back(SecurityLogFlag{c, std::int32_t(s), previous.visible->suspicious,
                        previous.original->suspicious, value, paired ? SecurityLogCopies::Paired : SecurityLogCopies::Visible});
                    auto &pair = changedLogs.try_emplace(c, computers[c].logs->entries()).first->second[s];
                    pair.visible->suspicious = value;
                    if (paired)
                        pair.original->suspicious = value;
                    return {};
                }});
            hosts.push_back({"hacked", {ScriptKind::Integer,ScriptKind::Integer}, ScriptKind::Nil,
                [&,logSlot](std::span<const ScriptValue> a)->ScriptValue {
                    const auto [c, s, pair] = logSlot(a, true);
                    require(bool(breach) && incidents.emplace(c,s).second);
                    candidate.randomSeed = random.state();
                    TraceAdmissionResult result;
                    try { result = breach({c,std::int32_t(s),*pair.visible,random.state(),candidate}); }
                    catch (...) { nestedError = std::current_exception(); throw; }
                    active(); require(result.randomSeed != 0); random = SessionRandom(result.randomSeed);
                    candidate.observations.emplace_back(SecurityHackAdmission{c,std::int32_t(s),result}); return {};
                }});
            hosts.push_back({"player_mission_count", {}, ScriptKind::Integer,
                [&](std::span<const ScriptValue>)->ScriptValue { active(); return std::int64_t(missions.size()); }});
            hosts.push_back({"player_mission_type", {ScriptKind::Integer}, ScriptKind::Integer,
                [&](std::span<const ScriptValue> a)->ScriptValue { active(); return std::int64_t(missions[index(a[0],missions.size())].type); }});
            hosts.push_back({"player_mission_target", {ScriptKind::Integer}, ScriptKind::String,
                [&](std::span<const ScriptValue> a)->ScriptValue { active(); return missions[index(a[0],missions.size())].target; }});
            hosts.push_back({"files_deleted",{ScriptKind::Integer},ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    const auto c=at(a[0]);return computers[c].deletion && computers[c].deletion->pending;
                }});
            hosts.push_back({"deleted",{ScriptKind::Integer,ScriptKind::String},ScriptKind::Nil,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    const auto c=at(a[0]);const auto &facts=computers[c].deletion;
                    require(computers[c].writable && facts && facts->pending && !recovered.contains(c) && deleted.emplace(c).second);
                    try {
                        auto news=deletion ? deletion({c,std::get<std::string>(a[1]),candidate}) :
                            prepareAllDeletionNews(*_content,{facts->date,computers[c].address,facts->company,
                                std::get<std::string>(a[1]),facts->recentHacks},_cancellation);
                        active();candidate.observations.emplace_back(SecurityDeletionNews{c,std::move(news),
                            _content->behavior(allDeletionNewsTarget).provider});return {};
                    } catch (...) { nestedError=std::current_exception();throw; }
                }});
            if (_offlineRecovery) {
                computer("revelation_known",ScriptKind::Boolean,[](const auto &c)->ScriptValue{return c.revelationVersion.has_value();});
                computer("revelation_version",ScriptKind::Number,[](const auto &c)->ScriptValue{
                    require(c.revelationVersion.has_value()); return double(*c.revelationVersion);
                });
                computer("files_known",ScriptKind::Boolean,[](const auto &c)->ScriptValue{return c.deletion.has_value();});
                const auto recoverComputer = [&](std::size_t c, std::vector<SecurityRecoveryStep> steps) {
                    const auto &facts = computers[c];
                    require(checking && facts.writable && !facts.running && facts.revelationVersion &&
                            facts.deletion && !deleted.contains(c) && recovered.emplace(c).second);
                    const bool infected = *facts.revelationVersion > 0.0f;
                    using enum SecurityRecoveryStep;
                    const bool notifies = std::ranges::find(steps, Notify) != steps.end();
                    require(infected || (!notifies && std::ranges::find(steps, Untrack) == steps.end()));
                    const bool reports = std::ranges::find(steps, Report) != steps.end();
                    SecurityComputerRecovery result{c, {}, {}, std::move(steps), infected};
                    try {
                        if (reports) {
                            result.provider = _content->behavior(computerDestructionNewsTarget).provider;
                            if (!_orderedRecovery || !notifies) {
                                auto child = prepareComputerDestructionNews(*_content,
                                    facts.destructionReport(random.state()), _cancellation);
                                active();
                                random = SessionRandom(child.randomSeed);
                                result.news = std::move(child.news);
                            }
                        }
                        candidate.observations.emplace_back(std::move(result));
                        if (notifies) {
                            require(bool(recover));
                            random = SessionRandom(recover({random.state(), candidate}));
                            active();
                        }
                    } catch (...) {
                        nestedError = std::current_exception();
                        throw;
                    }
                };
                if (_orderedRecovery) {
                    hosts.push_back({"recover_in_order", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
                        [&, recoverComputer](std::span<const ScriptValue> a) -> ScriptValue {
                            recoverComputer(at(a[0]), recoverySteps(std::get<std::string>(a[1])));
                            return {};
                        }});
                } else if (_scriptedRecovery) {
                    hosts.push_back({"recover_with_effects", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
                        [&, recoverComputer](std::span<const ScriptValue> a) -> ScriptValue {
                            const auto effects = integer(a[1]);
                            constexpr unsigned allEffects = report | acknowledgeDeletion | untrack | notify | clearInfection;
                            require(effects >= 0 && static_cast<unsigned>(effects) <= allEffects);
                            recoverComputer(at(a[0]), legacyRecoverySteps(static_cast<unsigned>(effects)));
                            return {};
                        }});
                } else {
                    hosts.push_back({"recover_clean", {ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
                        [&, recoverComputer](std::span<const ScriptValue> a) -> ScriptValue {
                            const auto c = at(a[0]);
                            require(computers[c].revelationVersion == 0.0f);
                            recoverComputer(c, legacyRecoverySteps(clearInfection | acknowledgeDeletion | (std::get<bool>(a[1]) ? report : 0)));
                            return {};
                        }});
                    if (_infectedRecovery) {
                        hosts.push_back({"recover_infected", {ScriptKind::Integer}, ScriptKind::Nil,
                            [&, recoverComputer](std::span<const ScriptValue> a) -> ScriptValue {
                                const auto c = at(a[0]);
                                require(computers[c].revelationVersion > 0.0f);
                                recoverComputer(c, legacyRecoverySteps(clearInfection | untrack | notify | acknowledgeDeletion));
                                return {};
                            }});
                    }
                }
            }
            computerHosts = hosts;
            hosts.push_back({"check_computer", {ScriptKind::Integer}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    const auto c = at(a[0]); require(!checking && checked.emplace(c).second);
                    try {
                        running = false;
                        auto child = _content->activate(_target,computerHosts,_cancellation);
                        running = true; checking = c;
                        const std::array<ScriptValue,1> args{std::int64_t(c)};
                        (void)child->invoke("check",args,_cancellation);
                        require(checkActive()); checking.reset(); return {};
                    } catch (...) {
                        if (!nestedError) nestedError = std::current_exception();
                        throw;
                    }
                }});
        }
        if (disconnect) {
            hosts.push_back({"route_count",{},ScriptKind::Integer,[&](std::span<const ScriptValue>)->ScriptValue{active();return std::int64_t(route.size());}});
            hosts.push_back({"route_computer",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue{
                active();const auto c=route[index(a[0],route.size())].computer;return c ? std::int64_t(*c) : -1;}});
            hosts.push_back({"route_account",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue{
                active();return std::int64_t(route[index(a[0],route.size())].account);}});
        }
        auto instance=_content->activate(_target,std::move(hosts),_cancellation);running=true;
        const std::array<ScriptValue,1> args{std::int64_t(cursor)};
        try {
            (void)instance->invoke(changeCodes ? "change_codes" : disconnect ? "disconnect" : "sweep",
                operation == Operation::Sweep ? std::span<const ScriptValue>{} : std::span<const ScriptValue>(args),_cancellation);
        } catch (...) { if (nestedError) std::rethrow_exception(nestedError); throw; }
        running=false;require(checkActive());candidate.randomSeed=random.state();
        for (auto &[c, entries] : changedLogs) {
            auto bank = AccessLogBank::restore(std::move(entries));
            if (bank != *computers[c].logs) candidate.logs.push_back({c,std::move(bank)});
        }
        return candidate;
    } catch (const ComputerDestructionNewsError &) {
        _failed=true;throw;
    } catch (const AllDeletionNewsError &) {
        _failed=true;throw;
    } catch (const ScriptError &error) {
        _failed=true;throw ScriptError(error.reason,"Security reset preparation failed: "+_provider);
    } catch (...) {
        _failed=true;throw std::runtime_error("Security reset preparation failed: "+_provider);
    }
}
} // namespace HackerElite
