/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_record.h"
#include "content/content_set.h"
#include "content/json_detail.h"
#include "profiles/onboarding_detail.h"
#include "profiles/onboarding_identity.h"
#include <miniz.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <type_traits>

namespace HackerElite {
namespace {
using Json = nlohmann::json;
constexpr std::array<std::uint8_t, 8> magic{'H','E','S','E','S','S','0','1'};
[[noreturn]] void fail(SessionRecordCode code = SessionRecordCode::InvalidFields) { throw SessionRecordError(code); }
void require(bool condition) { if (!condition) fail(); }
void fields(const Json &value, std::initializer_list<const char *> keys) {
    require(value.is_object() && value.size() == keys.size());
    for (auto key : keys) require(value.contains(key));
}
void rejectNuls(const Json &value) {
    if (value.is_string()) require(value.get_ref<const std::string &>().find('\0') == std::string::npos);
    if (value.is_structured()) for (const auto &[key, item] : value.items()) {
        if (value.is_object()) require(key.find('\0') == key.npos);
        rejectNuls(item);
    }
}
std::uint32_t unsigned32(const Json &value) {
    require(value.is_number_unsigned() && value <= UINT32_MAX);
    return value.get<std::uint32_t>();
}
std::int64_t signed64(const Json &value) {
    require(value.is_number_integer() && (!value.is_number_unsigned() || value <= INT64_MAX));
    return value.get<std::int64_t>();
}
std::int32_t signed32(const Json &value) {
    const auto number = signed64(value);
    require(number >= INT32_MIN && number <= INT32_MAX);
    return static_cast<std::int32_t>(number);
}
bool boolean(const Json &value) { require(value.is_boolean()); return value.get<bool>(); }
std::string string(const Json &value) {
    require(value.is_string());
    const auto &text = value.get_ref<const std::string &>();
    require(text.size() <= 32768 && text.find('\0') == text.npos);
    return text;
}
float binary32(const Json &value) {
    require(value.is_number());
    const auto number = value.get<double>();
    require(std::isfinite(number) && number > 0 && number <= 1000);
    const auto result = static_cast<float>(number);
    require(static_cast<double>(result) == number);
    return result;
}
template<class F> auto array(const Json &value, F decode) {
    require(value.is_array() && value.size() <= 256);
    std::vector<decltype(decode(value))> result;
    result.reserve(value.size());
    for (const auto &item : value) result.push_back(decode(item));
    return result;
}
std::vector<std::string> strings(const Json &value) { return array(value, string); }
Json textJson(const SessionText &text) {
    auto arguments = Json::object();
    for (const auto &[key, value] : text.arguments) {
        std::visit([&](const auto &item) {
            using T = std::decay_t<decltype(item)>;
            constexpr auto type = std::is_same_v<T, std::string> ? "string" : std::is_same_v<T, std::int64_t> ? "integer" : "number";
            if constexpr (std::is_same_v<T, double>) require(std::isfinite(item));
            arguments[key] = {{"type", type}, {"value", item}};
        }, value);
    }
    return {{"behavior", text.behavior}, {"key", text.key}, {"arguments", std::move(arguments)}};
}
SessionText text(const Json &value) {
    fields(value, {"behavior", "key", "arguments"});
    SessionText result{string(value.at("behavior")), string(value.at("key")), {}};
    const auto &arguments = value.at("arguments");
    require(arguments.is_object() && arguments.size() <= 64);
    for (const auto &[key, item] : arguments.items()) {
        require(!key.empty() && key.size() <= 255 && key.find('\0') == key.npos);
        fields(item, {"type", "value"});
        const auto type = string(item.at("type"));
        const auto &argument = item.at("value");
        if (type == "string") result.arguments.emplace(key, string(argument));
        else if (type == "integer") result.arguments.emplace(key, signed64(argument));
        else if (type == "number") {
            require(argument.is_number_float() && std::isfinite(argument.get<double>()));
            result.arguments.emplace(key, argument.get<double>());
        } else fail();
    }
    return result;
}
Json codesJson(const std::vector<SessionCode> &codes) {
    auto result = Json::array();
    for (const auto &code : codes) result.push_back({{"address", code.address}, {"value", code.value}});
    return result;
}
std::vector<SessionCode> codes(const Json &value) {
    return array(value, [](const Json &item) {
        fields(item, {"address", "value"});
        return SessionCode{string(item.at("address")), string(item.at("value"))};
    });
}
std::uint32_t little32(const std::uint8_t *p) {
    return std::uint32_t{p[0]} | (std::uint32_t{p[1]} << 8) | (std::uint32_t{p[2]} << 16) | (std::uint32_t{p[3]} << 24);
}
std::vector<std::uint8_t> envelope(std::span<const std::uint8_t> header, std::string_view body) {
    std::vector<std::uint8_t> result(header.begin(), header.end());
    result.insert(result.end(), body.begin(), body.end());
    const auto crc = static_cast<std::uint32_t>(mz_crc32(MZ_CRC32_INIT, result.data(), result.size()));
    for (unsigned shift = 0; shift < 32; shift += 8) result.push_back(static_cast<std::uint8_t>(crc >> shift));
    return result;
}
void supported(const OnboardingProfile &profile, const ContentSet &content) {
    if (!validStandaloneOnboarding(profile) || profile.stage != OnboardingProfile::Stage::GatewayConnected)
        fail(SessionRecordCode::AgentMismatch);
    if (onboardingCompatibility(profile, captureOnboardingIdentity(content)) != OnboardingCompatibility::Compatible)
        fail(SessionRecordCode::GameplayMismatch);
    // No provider-state export/import API exists yet. Never discard required state.
    if (!profile.identity->stateSchemas.empty()) fail(SessionRecordCode::UnsupportedState);
}
Json stateJson(const SessionState &state) {
    auto hosts = Json::array(), software = Json::array(), messages = Json::array(), missions = Json::array();
    for (const auto &host : state.hosts)
        hosts.push_back({{"address", host.address}, {"name", textJson(host.name)}, {"owner", textJson(host.owner)},
            {"x", host.location.x}, {"y", host.location.y}, {"listed", host.listed}, {"display", host.display}});
    for (const auto &item : state.gateway.software)
        software.push_back({{"title", item.title}, {"size", item.size}, {"slot", item.slot}, {"version", item.version}});
    for (const auto &message : state.messages)
        messages.push_back({{"id", message.id}, {"date", message.date}, {"to", message.to},
            {"from", textJson(message.from)}, {"subject", textJson(message.subject)}, {"body", textJson(message.body)},
            {"links", message.links}, {"codes", codesJson(message.codes)}});
    for (const auto &mission : state.missions)
        missions.push_back({{"id", mission.id}, {"type", mission.type}, {"difficulty", mission.difficulty},
            {"payment", mission.payment}, {"employer", textJson(mission.employer)}, {"contact", mission.contact},
            {"description", textJson(mission.description)}, {"details", textJson(mission.details)},
            {"target", mission.target}, {"data", mission.data}, {"display_file", mission.displayFile}, {"links", mission.links}});
    return {{"generation", state.generation}, {"random_state", state.randomSeed}, {"date", state.date},
        {"boot_complete", state.bootComplete}, {"connected", state.connected}, {"speed", state.speed}, {"age", state.age},
        {"ratings", {{"uplink", state.uplinkRating}, {"neuromancer", state.neuromancerRating}, {"credit", state.creditRating}}},
        {"gateway", {{"definition", state.gateway.definition}, {"cpus", state.gateway.cpus}, {"modem", state.gateway.modem},
            {"memory", state.gateway.memory}, {"security", state.gateway.security}, {"upgrades", state.gateway.upgrades}, {"software", std::move(software)}}},
        {"account", {{"bank", state.account.bank}, {"number", state.account.number}, {"balance", state.account.balance}, {"loan", state.account.loan}}},
        {"hosts", std::move(hosts)}, {"links", state.links}, {"codes", codesJson(state.codes)}, {"route", state.route}, {"saved_route", state.savedRoute},
        {"messages", std::move(messages)}, {"missions", std::move(missions)},
        {"draft", {{"to", state.draft.to}, {"subject", state.draft.subject}, {"body", state.draft.body}, {"attachment", state.draft.attachment}}}};
}
SessionState state(const Json &value, OnboardingProfile profile) {
    fields(value, {"generation", "random_state", "date", "boot_complete", "connected", "speed", "age", "ratings",
        "gateway", "account", "hosts", "links", "codes", "route", "saved_route", "messages", "missions", "draft"});
    SessionState result;
    result.profile = std::move(profile);
    result.generation = unsigned32(value.at("generation")); require(result.generation != 0);
    result.randomSeed = unsigned32(value.at("random_state")); result.date = unsigned32(value.at("date"));
    result.bootComplete = boolean(value.at("boot_complete")); result.connected = boolean(value.at("connected"));
    result.speed = unsigned32(value.at("speed")); result.age = unsigned32(value.at("age"));
    const auto &ratings = value.at("ratings"); fields(ratings, {"uplink", "neuromancer", "credit"});
    result.uplinkRating = unsigned32(ratings.at("uplink")); result.neuromancerRating = unsigned32(ratings.at("neuromancer"));
    result.creditRating = unsigned32(ratings.at("credit"));
    const auto &gateway = value.at("gateway"); fields(gateway, {"definition", "cpus", "modem", "memory", "security", "upgrades", "software"});
    result.gateway = {string(gateway.at("definition")), array(gateway.at("cpus"), unsigned32), unsigned32(gateway.at("modem")),
        unsigned32(gateway.at("memory")), strings(gateway.at("security")), strings(gateway.at("upgrades")),
        array(gateway.at("software"), [](const Json &item) {
            fields(item, {"title", "size", "slot", "version"});
            return SessionSoftware{string(item.at("title")), unsigned32(item.at("size")), unsigned32(item.at("slot")), binary32(item.at("version"))};
        })};
    const auto &account = value.at("account"); fields(account, {"bank", "number", "balance", "loan"});
    result.account = {string(account.at("bank")), unsigned32(account.at("number")), signed32(account.at("balance")), signed32(account.at("loan"))};
    result.hosts = array(value.at("hosts"), [](const Json &item) {
        fields(item, {"address", "name", "owner", "x", "y", "listed", "display"});
        return SessionHost{string(item.at("address")), text(item.at("name")), text(item.at("owner")),
            {signed32(item.at("x")), signed32(item.at("y"))}, unsigned32(item.at("display")), boolean(item.at("listed"))};
    });
    result.links = strings(value.at("links")); result.codes = codes(value.at("codes"));
    result.route = strings(value.at("route")); result.savedRoute = strings(value.at("saved_route"));
    result.messages = array(value.at("messages"), [](const Json &item) {
        fields(item, {"id", "date", "to", "from", "subject", "body", "links", "codes"});
        return SessionMessage{unsigned32(item.at("id")), unsigned32(item.at("date")), string(item.at("to")),
            text(item.at("from")), text(item.at("subject")), text(item.at("body")), strings(item.at("links")), codes(item.at("codes"))};
    });
    result.missions = array(value.at("missions"), [](const Json &item) {
        fields(item, {"id", "type", "difficulty", "payment", "employer", "contact", "description", "details", "target", "data", "display_file", "links"});
        return SessionMission{unsigned32(item.at("id")), unsigned32(item.at("type")), unsigned32(item.at("difficulty")), signed32(item.at("payment")),
            text(item.at("employer")), text(item.at("description")), text(item.at("details")), string(item.at("contact")), string(item.at("target")),
            string(item.at("data")), string(item.at("display_file")), strings(item.at("links"))};
    });
    const auto &draft = value.at("draft"); fields(draft, {"to", "subject", "body", "attachment"});
    result.draft = {string(draft.at("to")), string(draft.at("subject")), string(draft.at("body")), signed32(draft.at("attachment"))};
    return result;
}
}
const char *sessionRecordCode(SessionRecordCode code) {
    switch (code) {
        case SessionRecordCode::UnsupportedFormat: return "unsupported-format";
        case SessionRecordCode::SizeLimit: return "size-limit";
        case SessionRecordCode::Checksum: return "checksum";
        case SessionRecordCode::Version: return "version";
        case SessionRecordCode::InvalidFields: return "invalid-fields";
        case SessionRecordCode::AgentMismatch: return "agent-mismatch";
        case SessionRecordCode::GameplayMismatch: return "gameplay-mismatch";
        case SessionRecordCode::UnsupportedState: return "unsupported-provider-state";
    }
    return "invalid-fields";
}
SessionRecordError::SessionRecordError(SessionRecordCode code) : std::runtime_error(sessionRecordCode(code)), _code(code) {}
std::vector<std::uint8_t> encodeSessionRecord(const SessionState &value, const ContentSet &content) {
    try {
        supported(value.profile, content); value.validate(content); require(value.generation != 0);
        const auto onboarding = ProfileDetail::encodeStandalone(value.profile);
        const auto profile = ContentDetail::parseJson(std::span(onboarding).subspan(8, onboarding.size() - 12), "Session profile");
        const Json body{{"version", 1}, {"encoding", "UTF-8"}, {"profile", profile}, {"state", stateJson(value)}};
        auto bytes = envelope(magic, body.dump());
        if (bytes.size() > maxSessionRecordBytes) fail(SessionRecordCode::SizeLimit);
        // Apply the same wire bounds to authored values and imported records.
        (void)decodeSessionRecord(bytes, value.profile, content);
        return bytes;
    } catch (const SessionRecordError &) { throw; }
    catch (const std::exception &) { fail(); }
}
SessionState decodeSessionRecord(std::span<const std::uint8_t> bytes, const OnboardingProfile &expected, const ContentSet &content) {
    try {
        supported(expected, content);
        if (bytes.size() > maxSessionRecordBytes) fail(SessionRecordCode::SizeLimit);
        if (bytes.size() < magic.size() || !std::equal(magic.begin(), magic.end(), bytes.begin())) fail(SessionRecordCode::UnsupportedFormat);
        require(bytes.size() >= 14);
        if (little32(bytes.data() + bytes.size() - 4) != static_cast<std::uint32_t>(mz_crc32(MZ_CRC32_INIT, bytes.data(), bytes.size() - 4)))
            fail(SessionRecordCode::Checksum);
        const auto body = ContentDetail::parseJson(bytes.subspan(8, bytes.size() - 12), "Session record");
        rejectNuls(body);
        fields(body, {"version", "encoding", "profile", "state"});
        if (!body.at("version").is_number_unsigned() || body.at("version") != 1) fail(SessionRecordCode::Version);
        require(body.at("encoding") == "UTF-8");
        const auto profileBytes = envelope(ProfileDetail::standaloneMagic, body.at("profile").dump());
        OnboardingProfile profile;
        const auto decoded = ProfileDetail::decodeStandalone(profileBytes, expected.registration.name, profile);
        if (decoded.error == OnboardingError::NameMismatch) fail(SessionRecordCode::AgentMismatch);
        if (!decoded.succeeded()) fail();
        if (profile.registration != expected.registration || profile.gateway != expected.gateway || profile.stage != expected.stage)
            fail(SessionRecordCode::AgentMismatch);
        supported(profile, content);
        auto result = state(body.at("state"), std::move(profile));
        result.validate(content);
        return result;
    } catch (const SessionRecordError &) { throw; }
    catch (const std::exception &) { fail(); }
}
}
