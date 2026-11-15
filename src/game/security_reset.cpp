// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/security_reset.h"
#include "game/session_random.h"
#include "resources/detail.h"
#include <algorithm>
#include <array>
#include <map>
#include <nlohmann/json.hpp>
#include <set>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:world.security-reset";
void require(bool value) { if (!value) throw std::runtime_error("Invalid security reset contract or scope"); }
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
void validate(std::span<const SecurityResetComputer> computers, bool disconnect) {
    require(computers.size() <= 256);
    std::set<std::string_view> addresses;
    for (const auto &c : computers) {
        require(!c.address.empty() && text(c.address,23) && addresses.emplace(c.address).second &&
            (!c.name.empty() || (disconnect && !c.writable)) && text(c.name,63) && text(c.role,63) && c.type >= 0 &&
            c.systems.size() <= WorldSecurity::maxSystems && c.accounts.size() <= 256);
        for (const auto &s : c.systems) require(s.type >= 0 && s.level >= 0);
        std::set<RecordId> ids; std::set<std::string_view> accounts;
        for (const auto &a : c.accounts)
            require(a.id && ids.emplace(a.id).second && !a.name.empty() && text(a.name,127) && accounts.emplace(a.name).second);
    }
}
} // namespace
SecurityResetRule::SecurityResetRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(target); _provider = selected.provider;
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](std::string_view name, std::vector<ScriptKind> args, ScriptKind result) {
        const auto found = exports.find(std::string(name));
        return found != exports.end() && found->second.arguments == args && found->second.result == result;
    };
    require(selected.requirements.contains("security-reset-v1") && !selected.declaration.stateSchema && exports.size() == 3 &&
        matches("sweep", {}, ScriptKind::Nil) && matches("disconnect", {ScriptKind::Integer}, ScriptKind::Nil) &&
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
        auto instance = _content->activate(target, {}, _cancellation);
        const std::array<ScriptValue,2> args{std::int64_t(date), initial};
        const auto result = std::get<std::int64_t>(instance->invoke("next_deadline", args, _cancellation));
        require(checkActive() && result > 0 && result <= UINT32_MAX && (initial ? result >= date : result > date));
        return static_cast<std::uint32_t>(result);
    } catch (...) {
        _failed = true; throw std::runtime_error("Security reset deadline evaluation failed: " + _provider);
    }
}
SecurityResetCandidate SecurityResetRule::sweep(std::span<const SecurityResetComputer> computers, std::uint32_t seed,
                                               const SecurityResetSource &source) {
    return prepare(false, computers, {}, 0, seed, source);
}
SecurityResetCandidate SecurityResetRule::disconnect(std::span<const SecurityResetComputer> computers,
    std::span<const SecurityResetHop> route, std::int32_t cursor, std::uint32_t seed, const SecurityResetSource &source) {
    require(route.size() >= 2 && route.size() <= WorldSecurity::maxRoute && cursor >= 0 && std::size_t(cursor) < route.size());
    std::set<std::size_t> seen;
    for (const auto &hop : route)
        require(hop.account >= -1 && (!hop.computer || (*hop.computer < computers.size() && seen.insert(*hop.computer).second)));
    return prepare(true, computers, route, cursor, seed, source);
}
SecurityResetCandidate SecurityResetRule::prepare(bool disconnect, std::span<const SecurityResetComputer> computers,
    std::span<const SecurityResetHop> route, std::int32_t cursor, std::uint32_t seed, const SecurityResetSource &source) {
    validate(computers,disconnect); require(seed != 0);
    if (!checkActive()) throw std::runtime_error("Security reset rule is inactive");
    try {
        SecurityResetCandidate candidate{{},{},{},seed}; SessionRandom random(seed);
        bool running = false;
        const auto active = [&] { require(running && checkActive()); };
        const auto at = [&](const ScriptValue &value) { active(); return index(value, computers.size()); };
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
        if (disconnect) {
            hosts.push_back({"route_count",{},ScriptKind::Integer,[&](std::span<const ScriptValue>)->ScriptValue{active();return std::int64_t(route.size());}});
            hosts.push_back({"route_computer",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue{
                active();const auto c=route[index(a[0],route.size())].computer;return c ? std::int64_t(*c) : -1;}});
            hosts.push_back({"route_account",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue{
                active();return std::int64_t(route[index(a[0],route.size())].account);}});
        }
        auto instance=_content->activate(target,std::move(hosts),_cancellation);running=true;
        const std::array<ScriptValue,1> args{std::int64_t(cursor)};
        (void)instance->invoke(disconnect ? "disconnect" : "sweep",disconnect ? std::span<const ScriptValue>(args) : std::span<const ScriptValue>{},_cancellation);
        running=false;require(checkActive());candidate.randomSeed=random.state();return candidate;
    } catch (...) {
        _failed=true;throw std::runtime_error("Security reset preparation failed: "+_provider);
    }
}
} // namespace HackerElite
