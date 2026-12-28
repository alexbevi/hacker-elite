// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/world_schedule.h"

#include <array>
#include <optional>
#include <set>
#include <utility>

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

struct PackCadenceCalendar {
    std::array<ScriptValue, 5> (*deadlineInputs)(std::uint32_t, bool);
    ScriptHostFunction (*dateBinding)(const bool &);
};

std::int64_t packEventCadence(const ContentSet &content, std::string_view target, std::uint32_t date,
                              bool initial, bool initializesPhase, const PackCadenceCalendar *calendar,
                              ScriptCancellation cancellation);

class NamedPackOpeningEvents {
public:
    NamedPackOpeningEvents(const ContentSet &content, const WorldSchedule &queue, std::string_view owner,
                           std::string_view provider, std::function<bool(const PackBehaviorId &)> allowsEvent);
    bool missing(std::string_view id) const;
    std::pair<PackEvent, std::uint32_t> seed(std::string_view id, const std::string &payload, std::int64_t date,
        const std::function<void(const PackEvent &, std::uint32_t)> &validate);
    std::int64_t cadence(std::string_view id, std::uint32_t now, bool initial, bool initializesPhase,
                         const PackCadenceCalendar *calendar, ScriptCancellation cancellation) const;

private:
    struct SeedTarget {
        PackBehaviorId event;
        std::string handler;
    };
    std::optional<SeedTarget> missingTarget(std::string_view id) const;
    const ContentSet &_content;
    const WorldSchedule &_queue;
    std::string _owner, _provider;
    std::function<bool(const PackBehaviorId &)> _allowsEvent;
    std::set<std::string, std::less<>> _seeded;
};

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
