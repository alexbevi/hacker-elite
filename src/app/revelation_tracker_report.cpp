// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/revelation_tracker_report.h"
#include "app/view_arguments.h"
#include "game/game_date.h"
#include "game/game_session.h"
#include "game/session_hud_state.h"
#include "game/world_limits.h"

namespace HackerElite {
namespace {
std::string publishReport(const CatalogLoginData &shared, const ContentSet &source, std::string_view target,
                          const std::string &previous, ScrollText &view,
                          const std::optional<std::vector<RevelationTrackerSite>> &sites, int scroll) {
    using enum ScriptKind;
    using namespace ViewArguments;
    const int count = sites ? static_cast<int>(sites->size()) : 0;
    const auto site = [&](const ScriptValue &index) -> const RevelationTrackerSite & {
        const auto offset = number(index, 1, count) - 1;
        return (*sites)[offset];
    };
    std::optional<WrappedTextInput> document;
    bool reset = false;
    const std::array<ScriptValue, 4> args{previous, "report", sites.has_value(), std::int64_t(count)};
    ScriptLimits limits;
    limits.hostCalls = 3 * maxWorldHosts + 8;
    auto state = source.invokeView(target, "handle", args, {
        {"version", {Integer}, Number, [&](auto values) -> ScriptValue { return double(site(values[0]).version); }},
        {"dated", {Integer}, Boolean, [&](auto values) -> ScriptValue { return site(values[0]).date.has_value(); }},
        {"format", {String, Integer}, String, [&](auto values) -> ScriptValue {
            MessageArguments named;
            if (const auto index = number(values[1], 0, count); index > 0) {
                const auto &entry = (*sites)[index - 1];
                named.emplace("address", entry.address);
                if (entry.date) {
                    const auto time = GameDate(*entry.date).fields();
                    named.emplace("hour", std::to_string(time.hour));
                    named.emplace("minute", std::to_string(time.minute));
                }
            }
            return source.viewText(target, shared.locale, string(values[0]), named).message.text;
        }},
        {"report", {String, Boolean}, Nil, [&](auto values) -> ScriptValue {
            if (document) throw std::runtime_error("Duplicate Revelation Tracker report");
            document.emplace(string(values[0]), shared.locale, !shared.localized && shared.locale == "en");
            reset = std::get<bool>(values[1]);
            return {};
        }}
    }, limits);
    if (!document) throw std::runtime_error("Missing Revelation Tracker report");
    view.setText(std::move(*document));
    view.scrollToLine(reset ? 0 : scroll);
    return state;
}

} // namespace

CanvasTaskWindow::Document revelationTrackerReport(const CatalogLoginData &shared, GameSession &session, TaskHandle task) {
    using Phase = CanvasTaskWindow::ReportPhase;
    return {
        [&session, task] { return session.revelationTracker(task); },
        [&shared, &session, displayed = std::optional<std::vector<RevelationTrackerSite>>{}]
        (const ContentSet &source, std::string_view target, const std::string &state,
         ScrollText &view, int scroll, Phase phase) mutable -> std::optional<std::string> {
            if (phase == Phase::Reload)
                return publishReport(shared, source, target, state, view, displayed, scroll);
            auto sites = sessionRevelationTrackerSites(*session.state());
            if (phase == Phase::Update && sites == displayed) return {};
            auto next = publishReport(shared, source, target, state, view, sites, scroll);
            displayed = std::move(sites);
            return next;
        },
    };
}
} // namespace HackerElite
