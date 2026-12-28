// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/world_schedule.h"

#include <optional>

namespace HackerElite {
struct PackBehaviorId {
    std::string_view owner, name;
    std::string qualified() const { return std::string(owner) + ":" + std::string(name); }
};
std::optional<PackBehaviorId> resolvePackBehavior(std::string_view id, std::string_view defaultOwner,
                                                 std::string_view provider);
std::string requirePackBehavior(std::string_view id, std::string_view owner, std::string_view provider,
                                const char *unavailable);
ScriptHostFunction packRuleOperation(std::string name, ScriptKind result, std::string_view owner,
                                     const ResolvedBehavior &handler, const char *unavailable,
                                     std::function<ScriptValue(std::string_view)> apply);

struct LegacyRecurringOperations {
    const char *effectName;
    const char *deadlineName;
    std::function<void()> apply;
    std::function<bool()> started;
    std::function<std::uint32_t(std::uint32_t)> deadline;
};

void bindLegacyRecurringEvent(std::vector<ScriptHostFunction> &actions, LegacyRecurringOperations operations,
                             std::optional<std::uint32_t> recordedDeadline);

struct PackSchedulerRules {
    std::string_view flow, legacyOrder, legacyPass;
};

void dispatchPackBatches(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                         const PackSchedulerRules &rules, const ScriptCancellation &cancellation,
                         const std::function<void(const WorldEvent &)> &dispatchEvent);

void seedPackOpeningEvents(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                           ScriptCancellation cancellation);
void runPackAction(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                   std::string_view owner, std::string_view name);
void preparePackSimulations(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                            ScriptCancellation cancellation);
std::optional<std::uint32_t> dispatchPackEvent(
    const ContentSet &content, WorldSchedule &schedule, const WorldEvent &event, std::uint32_t now,
    ScriptCancellation cancellation, std::vector<ScriptHostFunction> actions = {});
}
