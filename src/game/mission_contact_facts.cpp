// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_contact_facts.h"
#include "scripts/extended_math.h"
#include <iterator>

namespace HackerElite {
namespace {
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }
}
SessionState prepareMissionContactFacts(const ContentSet &content, const SessionState &state,
                                       ScriptCancellation cancellation) {
    const auto stopped = [&] {
        require(!cancellation || !cancellation->load(), "Contact fact preparation cancelled");
    };
    stopped();
    state.validate(content);
    auto result = state;
    std::vector<SessionMission *> missing;
    for (auto &mission : result.missions) if (!mission.contactTerms) missing.push_back(&mission);
    if (result.missionBoard)
        for (auto &offer : result.missionBoard->offers)
            if (!offer.mission.contactTerms) missing.push_back(&offer.mission);
    const bool prepareHistory = !result.playerConvictions && !(result.criminal && result.criminal->host);
    if (!prepareHistory && missing.empty()) return result;
    const auto selected = content.behavior(missionContactFactsTarget);
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *name, ScriptKind kind) {
        const auto found = exports.find(name);
        return found != exports.end() && found->second.arguments.empty() && found->second.result == kind;
    };
    require(selected.requirements.contains("mission-contact-facts-v1") && !selected.declaration.stateSchema &&
                exports.size() == 2 && matches("mission", ScriptKind::Boolean) && matches("convictions", ScriptKind::String),
            "Invalid mission-contact-facts-v1 provider");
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
        {"mission_integer", {ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &mission = active();
                const auto &field = string(a[0]);
                if (field == "id") return std::int64_t(mission.id);
                if (field == "type") return std::int64_t(mission.type);
                if (field == "difficulty") return std::int64_t(mission.difficulty);
                if (field == "payment") return std::int64_t(mission.payment);
                if (field == "payment-status") return std::int64_t(mission.paymentStatus);
                throw std::runtime_error("Unknown Contact mission integer field");
            }},
        {"mission_text", {ScriptKind::String}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &mission = active();
                const auto &field = string(a[0]);
                if (field == "producer") return mission.description.behavior;
                if (field == "description") return mission.description.key;
                if (field == "contact") return mission.contact;
                if (field == "target") return mission.target;
                if (field == "file") return mission.data;
                throw std::runtime_error("Unknown Contact mission text field");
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
    auto instance = content.activate(missionContactFactsTarget, std::move(hosts), cancellation);
    if (prepareHistory)
        result.playerConvictions = std::get<std::string>(instance->invoke("convictions", {}, cancellation));
    for (auto *mission : missing) {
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
