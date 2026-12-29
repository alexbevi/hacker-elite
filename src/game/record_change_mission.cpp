// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/record_change_mission.h"
#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
void require(bool ok) {
    if (!ok) throw std::runtime_error("Invalid record-change mission contract or input");
}
void text(std::string_view value, std::size_t limit) {
    require(value.size() <= limit && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
}
RecordChangeOutcome evaluateRecordChange(const ContentSet &content, const SessionMission &mission,
                                        const SessionDraft &mail, const MissionClaim &claim,
                                        const RecordChangeBankSource &bankSource, ScriptCancellation cancellation) {
    require(mission.id && mission.id == claim.mission && mission.type == 4 && mission.recordChange &&
            !mission.target.empty() && mission.data.empty() && mission.displayFile.empty());
    const auto &change = *mission.recordChange;
    require(!change.record.empty() && !change.field.empty());
    for (const auto *value : {&mission.target, &change.record, &change.field, &change.firstFragment, &change.secondFragment})
        text(*value, 63);
    text(mail.to, 127); text(mail.body, 32768); text(mission.contact, 127); text(claim.description, 32768);
    const auto selected = content.behavior(recordChangeMissionTarget);
    const auto operation = selected.declaration.exports.find("evaluate");
    require(selected.requirements.contains("record-change-mission-v1") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 1 && operation != selected.declaration.exports.end() &&
            operation->second.arguments == std::vector(8, ScriptKind::String) && operation->second.result == ScriptKind::String);
    try {
        const auto stopped = [&] { if (cancellation && cancellation->load()) throw std::runtime_error("Record-change query cancelled"); };
        bool invoking = false;
        const auto active = [&] { stopped(); require(invoking); };
        bool bankRead = false;
        const RecordBank *bank = nullptr;
        const auto observeBank = [&] {
            if (!bankRead) {
                if (bankSource) bank = bankSource(mission.target);
                if (bank) bank->validate();
                bankRead = true;
            }
            return bank;
        };
        const auto record = [&](const ScriptValue &value) -> const DataRecord * {
            active();
            const auto &name = std::get<std::string>(value);
            text(name, 63);
            const auto *known = observeBank();
            return known ? known->first("Name", name) : nullptr;
        };
        auto instance = content.activate(recordChangeMissionTarget, {
            {"computer_known", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
                active();
                return observeBank() != nullptr;
            }},
            {"record_exists", {ScriptKind::String}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
                return record(a[0]) != nullptr;
            }},
            {"field_present", {ScriptKind::String}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto *found = record(a[0]); return found && found->field(change.field);
            }},
            {"field_value", {ScriptKind::String}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto *found = record(a[0]); const auto *value = found ? found->field(change.field) : nullptr;
                require(value); return *value;
            }},
            {"contains", {ScriptKind::String, ScriptKind::String}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); const auto &value = std::get<std::string>(a[0]), &needle = std::get<std::string>(a[1]);
                text(value, 32768); text(needle, 32768); return value.find(needle) != value.npos;
            }}}, cancellation);
        stopped(); invoking = true;
        const std::array<ScriptValue, 8> arguments{mail.to, mail.body, mission.contact, claim.description,
            change.record, change.field, change.firstFragment, change.secondFragment};
        const auto result = std::get<std::string>(instance->invoke("evaluate", arguments, cancellation));
        invoking = false; stopped();
        constexpr std::array outcomes{"unmatched", "unchanged", "completed", "rejected", "unsupported"};
        const auto found = std::ranges::find(outcomes, result);
        require(found != outcomes.end());
        return static_cast<RecordChangeOutcome>(found - outcomes.begin());
    } catch (...) {
        throw std::runtime_error("Record-change mission evaluation failed: " + selected.provider);
    }
}
} // namespace HackerElite
