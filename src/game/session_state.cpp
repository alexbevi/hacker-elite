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

#include "game/session_state.h"
#include "content/content_set.h"
#include "profiles/onboarding_identity.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>

namespace HackerElite {
namespace {
void require(bool value) { if (!value) throw std::runtime_error("Invalid session fields or references"); }
bool text(std::string_view value, std::size_t limit) {
    if (value.size() > limit || value.find('\0') != value.npos) return false;
    try { nlohmann::json(value).dump(); return true; }
    catch (const nlohmann::json::exception &) { return false; }
}
}
const SessionHost *SessionState::findHost(std::string_view address) const {
    const auto found = std::find_if(hosts.begin(), hosts.end(), [&](const auto &host) { return host.address == address; });
    return found == hosts.end() ? nullptr : &*found;
}
std::string formatSessionText(const ContentSet &content, std::string_view locale, const SessionText &value) {
    return content.format(value.behavior, locale, value.key, value.arguments).message.text;
}
void SessionState::validate(const ContentSet &content) const {
    require(validStandaloneOnboarding(profile) && profile.stage == OnboardingProfile::Stage::GatewayConnected
        && onboardingCompatibility(profile, captureOnboardingIdentity(content)) == OnboardingCompatibility::Compatible);
    require(randomSeed && date && speed <= 4 && age <= 150 && uplinkRating <= 65535
        && neuromancerRating <= 65535 && creditRating <= 65535);
    const auto display = [&](const SessionText &value) {
        require(!value.behavior.empty() && text(value.behavior, 255) && !value.key.empty() && text(value.key, 255));
        (void)formatSessionText(content, "en", value);
    };
    const auto addresses = [&](const auto &values) {
        require(values.size() <= 256);
        std::set<std::string_view> seen;
        for (const auto &address : values) require(findHost(address) && seen.emplace(address).second);
    };
    const auto accessCodes = [&](const auto &values) {
        require(values.size() <= 256);
        std::set<std::string_view> seen;
        for (const auto &code : values)
            require(findHost(code.address) && text(code.value, 128) && seen.emplace(code.address).second);
    };
    require(!hosts.empty() && hosts.size() <= 256 && findHost("127.0.0.1"));
    std::set<std::string_view> seen;
    for (const auto &host : hosts) {
        require(!host.address.empty() && text(host.address, 23) && seen.emplace(host.address).second
            && host.location.x >= 0 && host.location.x < 594 && host.location.y >= 0 && host.location.y < 315
            && host.display <= 2);
        display(host.name); display(host.owner);
    }
    require(!gateway.definition.empty() && text(gateway.definition, 127) && !gateway.cpus.empty() && gateway.cpus.size() <= 32
        && gateway.memory && gateway.memory <= 65536 && gateway.modem && gateway.modem <= 100000
        && gateway.security.size() <= 256 && gateway.upgrades.size() <= 256 && gateway.software.size() <= 256);
    for (auto cpu : gateway.cpus) require(cpu && cpu <= 100000);
    for (const auto *values : {&gateway.security, &gateway.upgrades})
        for (const auto &value : *values) require(text(value, 127));
    for (std::size_t i = 0; i < gateway.software.size(); ++i) {
        const auto &item = gateway.software[i];
        require(!item.title.empty() && text(item.title, 63) && item.size && item.size <= gateway.memory
            && item.slot <= gateway.memory - item.size && std::isfinite(item.version) && item.version > 0 && item.version <= 1000);
        for (std::size_t j = 0; j < i; ++j) {
            const auto &other = gateway.software[j];
            require(!(item.slot < other.slot + other.size && other.slot < item.slot + item.size));
        }
    }
    require(findHost(account.bank) && account.number <= 2147483647 && account.loan >= 0);
    addresses(links); addresses(route); addresses(savedRoute); accessCodes(codes);
    require(!route.empty() && route.front() == "127.0.0.1" && (!connected || route.size() >= 2)
        && (savedRoute.empty() || savedRoute.front() == "127.0.0.1"));
    require(messages.size() <= 256 && missions.size() <= 256);
    std::set<std::uint32_t> ids;
    for (const auto &message : messages) {
        require(message.id && message.date && ids.emplace(message.id).second && text(message.to, 127));
        display(message.from); display(message.subject); display(message.body);
        addresses(message.links); accessCodes(message.codes);
    }
    ids.clear();
    for (const auto &mission : missions) {
        require(mission.id && mission.type == 1 && mission.difficulty <= 65535 && ids.emplace(mission.id).second
            && findHost(mission.target) && text(mission.data, 63) && text(mission.displayFile, 127) && text(mission.contact, 127));
        const auto argumentMatches = [&](std::string_view key, std::string_view expected) {
            const auto found = mission.details.arguments.find(key);
            const auto value = found == mission.details.arguments.end() ? nullptr : std::get_if<std::string>(&found->second);
            return value && *value == expected;
        };
        require(mission.details.arguments.size() == 2 && argumentMatches("target_file", mission.displayFile)
            && argumentMatches("contact", mission.contact));
        display(mission.employer); display(mission.description); display(mission.details); addresses(mission.links);
    }
    require(text(draft.to, 127) && text(draft.subject, 127) && text(draft.body, 32768)
        && draft.attachment >= -1 && (draft.attachment < 0 || static_cast<unsigned>(draft.attachment) < gateway.memory));
}
}
