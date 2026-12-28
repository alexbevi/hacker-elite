// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_contact_facts.h"
#include "scripts/extended_math.h"
#include <algorithm>
#include <array>
#include <iterator>
#include <utility>

namespace HackerElite {
namespace {
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }

std::int64_t missionInteger(const SessionMission &mission, std::string_view field) {
    if (field == "id") return mission.id;
    if (field == "type") return mission.type;
    if (field == "difficulty") return mission.difficulty;
    if (field == "payment") return mission.payment;
    if (field == "payment-status") return mission.paymentStatus;
    throw std::runtime_error("Unknown Contact mission integer field");
}

const std::string &missionText(const SessionMission &mission, std::string_view field) {
    if (field == "producer") return mission.description.behavior;
    if (field == "description") return mission.description.key;
    if (field == "contact") return mission.contact;
    if (field == "target") return mission.target;
    if (field == "file") return mission.data;
    throw std::runtime_error("Unknown Contact mission text field");
}
}
SessionState prepareMissionContactFacts(const ContentSet &content, SessionState result,
                                       ScriptCancellation cancellation) {
    const auto stopped = [&] {
        require(!cancellation || !cancellation->load(), "Contact fact preparation cancelled");
    };
    stopped();
    result.validate(content);
    struct Candidate {
        SessionMission &mission;
        const char *source;
        bool requested = false;
    };
    std::vector<Candidate> candidates;
    for (auto &mission : result.missions)
        if (!mission.contactTerms) candidates.push_back({mission, "assigned"});
    if (result.missionBoard)
        for (auto &offer : result.missionBoard->offers)
            if (!offer.mission.contactTerms) candidates.push_back({offer.mission, "offer"});
    const bool historyAvailable = !result.playerConvictions && !(result.criminal && result.criminal->host);
    if (!historyAvailable && candidates.empty()) return result;

    using enum ScriptKind;
    const auto selected = content.behavior(missionContactFactsTarget);
    const bool selectsFacts = selected.requirements.contains("mission-contact-facts-v2");
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *name, ScriptKind kind, std::initializer_list<ScriptKind> args = {}) {
        const auto found = exports.find(name);
        return found != exports.end() && std::ranges::equal(found->second.arguments, args) && found->second.result == kind;
    };
    require((selectsFacts || selected.requirements.contains("mission-contact-facts-v1")) &&
                !selected.declaration.stateSchema && exports.size() == (selectsFacts ? 3u : 2u) &&
                matches("mission", Boolean) && matches("convictions", String) &&
                (!selectsFacts || matches("prepare", Nil, {Integer, Boolean})),
            "Invalid Contact facts provider");

    const SessionMission *current = nullptr;
    std::optional<SessionMissionContact> terms;
    ScriptExtendedMath math;
    const auto active = [&]() -> const SessionMission & {
        stopped();
        require(current != nullptr, "Contact fact hosts require an active mission");
        return *current;
    };
    const auto answer = [&](const ScriptValue &field) -> SessionText & {
        (void)active();
        require(terms.has_value(), "Contact answers require emitted terms");
        const auto &key = string(field);
        auto *value = key == "money" ? &terms->moneyReason : key == "target" ? &terms->targetInformation :
                      key == "security" ? &terms->securityInformation : nullptr;
        require(value && value->has_value(), "Unknown or absent Contact answer");
        return **value;
    };
    const auto argument = [&](std::span<const ScriptValue> a) -> SessionText & {
        auto &value = answer(a[0]);
        const auto &key = string(a[1]);
        require(!key.empty() && key.size() <= 64 && value.arguments.size() + value.references.size() < 64 &&
                    !value.arguments.contains(key) && !value.references.contains(key),
                "Invalid or duplicate Contact answer argument");
        return value;
    };
    const auto text = [&](const std::string &key) { return SessionText{std::string(missionContactFactsTarget), key, {}}; };
    auto hosts = math.bindings();
    std::vector<ScriptHostFunction> domain{
        {"mission_integer", {String}, Integer, [&](auto args) -> ScriptValue {
            return missionInteger(active(), string(args[0]));
        }},
        {"mission_text", {String}, String, [&](auto args) -> ScriptValue {
            return missionText(active(), string(args[0]));
        }},
        {"terms", {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                (void)active();
                const auto maximum = std::get<std::int64_t>(a[0]);
                require(!terms && maximum >= INT32_MIN && maximum <= INT32_MAX, "Invalid or duplicate Contact terms");
                const auto optional = [&](const ScriptValue &value) -> std::optional<SessionText> {
                    return string(value).empty() ? std::nullopt : std::optional(text(string(value)));
                };
                terms = SessionMissionContact{static_cast<std::int32_t>(maximum), optional(a[1]), optional(a[2]), optional(a[3])};
                return {};
            }},
        {"answer_text", {ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                argument(a).arguments.emplace(string(a[1]), string(a[2])); return {};
            }},
        {"answer_integer", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                argument(a).arguments.emplace(string(a[1]), std::get<std::int64_t>(a[2])); return {};
            }},
        {"answer_reference", {ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                argument(a).references.emplace(string(a[1]), text(string(a[2]))); return {};
            }}
    };
    hosts.insert(hosts.end(), std::make_move_iterator(domain.begin()), std::make_move_iterator(domain.end()));
    bool selecting = false;
    bool prepareHistory = false;
    std::vector<SessionMission *> requested;
    if (selectsFacts) {
        const auto candidate = [&](const ScriptValue &value) -> Candidate & {
            stopped();
            const auto index = std::get<std::int64_t>(value);
            require(selecting && index > 0 && static_cast<std::uint64_t>(index) <= candidates.size(),
                    "Contact candidate requires an active preparation and valid index");
            return candidates[static_cast<std::size_t>(index - 1)];
        };
        hosts.insert(hosts.end(), {
            {"candidate_source", {Integer}, String, [candidate](auto args) -> ScriptValue {
                return std::string(candidate(args[0]).source);
            }},
            {"candidate_integer", {Integer, String}, Integer, [candidate](auto args) -> ScriptValue {
                return missionInteger(candidate(args[0]).mission, string(args[1]));
            }},
            {"candidate_text", {Integer, String}, String, [candidate](auto args) -> ScriptValue {
                return missionText(candidate(args[0]).mission, string(args[1]));
            }},
            {"prepare_mission", {Integer}, Nil, [&, candidate](auto args) -> ScriptValue {
                auto &entry = candidate(args[0]);
                require(!std::exchange(entry.requested, true), "Duplicate Contact candidate");
                requested.push_back(&entry.mission);
                return {};
            }},
            {"prepare_convictions", {}, Nil, [&](auto) -> ScriptValue {
                stopped();
                require(selecting && historyAvailable && !std::exchange(prepareHistory, true),
                        "Contact conviction preparation is unavailable");
                return {};
            }},
        });
    }
    auto instance = content.activate(missionContactFactsTarget, std::move(hosts), cancellation);
    if (selectsFacts) {
        const std::array<ScriptValue, 2> args{std::int64_t(candidates.size()), historyAvailable};
        selecting = true;
        instance->invoke("prepare", args, cancellation);
        selecting = false;
    } else {
        prepareHistory = historyAvailable;
        for (auto &entry : candidates) requested.push_back(&entry.mission);
    }
    if (prepareHistory)
        result.playerConvictions = std::get<std::string>(instance->invoke("convictions", {}, cancellation));
    for (auto *mission : requested) {
        stopped();
        current = mission;
        terms.reset();
        math.begin();
        const auto supported = std::get<bool>(instance->invoke("mission", {}, cancellation));
        math.end();
        current = nullptr;
        require(supported == terms.has_value(), "Contact fact outcome does not match emitted terms");
        mission->contactTerms = std::move(terms);
    }
    stopped();
    result.validate(content);
    return result;
}
} // namespace HackerElite
