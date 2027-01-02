// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/event_cadence.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace HackerElite {

struct ResolvedBehavior;
struct SessionState;
class RecentHackCounters;

class RecentHackEvent {
public:
    static constexpr std::string_view legacyName = "recent-hack-check";

    RecentHackEvent(const ContentSet &content, SessionState &candidate, const PackCadenceCalendar &calendar,
                    ScriptCancellation cancellation);
    ~RecentHackEvent();

    bool bind(std::vector<ScriptHostFunction> &actions, std::string_view owner,
              const ResolvedBehavior &handler, std::string_view effect);
    void bindLegacy(std::vector<ScriptHostFunction> &actions, std::optional<std::uint32_t> originalDate);
    void finish() const;

private:
    std::int64_t day() const;
    std::int64_t computerCount() const;
    std::string_view legacyRule();
    void beginUpdates();
    ScriptValue prepare(std::string_view rule);
    ScriptHostFunction prepareLegacyBinding();
    ScriptHostFunction applyBinding();
    void applyLegacy();

    const ContentSet &_content;
    SessionState &_candidate;
    const PackCadenceCalendar &_calendar;
    ScriptCancellation _cancellation;
    std::unique_ptr<RecentHackCounters> _direct;
    std::unique_ptr<RecentHackCounters> _prepared;
    std::optional<std::string> _legacyRule;
    bool _started = false;
};

}
