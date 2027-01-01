// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <memory>

namespace HackerElite {
class BehaviorInstance;
struct CompanyWorldSource;
inline constexpr std::string_view plotSceneTarget = "hacker-elite:world.plot-scene";
SessionState prepareOpeningPlot(const ContentSet &content, const SessionState &state,
                                std::string_view rule, ScriptCancellation cancellation = {});
void selectPlotSceneDispatch(const ContentSet &content, WorldSchedule &schedule,
                             const ScriptCancellation &cancellation = {});
void applyPlotSceneAdmission(const ContentSet &content, WorldSchedule &schedule, std::string_view target,
                             const ScriptCancellation &cancellation);
void recordPlotSiteVisit(const ContentSet &content, SessionState &candidate, std::string_view destination,
                         ScriptCancellation cancellation = {});
struct PlotMailDelivery {
    std::string computer;
    std::uint32_t id;
};
struct PlotEffects {
    bool computersChanged = false;
    bool playerGrants = false;
    bool agentGrants = false;
    bool agentStatusChanged = false;
    bool agentConnectionsChanged = false;
    bool computerLogsChanged = false;
    std::size_t revelationReleases = 0;
    std::vector<std::uint32_t> expiredSpecialAssignments;
    std::vector<PlotMailDelivery> personalMailDeliveries;
    void merge(const PlotEffects &other);
};
struct PreparedPlotScene {
    PlotEffects effects;
    bool queueChanged;
    bool hostsAdded;
};
PreparedPlotScene preparePlotScene(const ContentSet &content, SessionState &candidate, WorldSchedule &schedule,
                                  PlotScene scene, const CompanyWorldSource &source, ScriptCancellation cancellation,
                                  std::string_view rule = plotSceneTarget);
struct PlotCompletionAdmission {
    std::string_view choice = "default";
    std::string_view owner = "hacker-elite";
    std::string_view provider;
};
PlotEffects completePlotScene(const ContentSet &content, WorldSchedule &schedule, PreparedPlotScene prepared,
                              const ScriptCancellation &cancellation, PlotCompletionAdmission admission = {});
PlotEffects runPlotScene(const ContentSet &content, SessionState &candidate, WorldSchedule &schedule,
                         PlotScene scene, const CompanyWorldSource &source, ScriptCancellation cancellation = {});
bool hasPlotReply(const ContentSet &content);
enum class PlotMailRoute { Campaign, Ordinary, Retain };
class PlotMailRouting {
public:
    PlotMailRouting(const ContentSet &content, ScriptCancellation cancellation);
    ~PlotMailRouting();
    PlotMailRoute choose(std::string_view recipient, bool contactAvailable);
    bool orderedReplies(bool mailSupportsAssignments);

private:
    const ContentSet &_content;
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _rule;
};
struct PlotReplyScope {
    enum class Mode { Combined, Contact, Assignment };
    Mode mode = Mode::Combined;
    std::uint32_t objective = 0;
};
struct PlotReply {
    bool handled;
    PlotEffects effects;
    bool retain = false;
};
PlotReply runPlotReply(const ContentSet &content, SessionState &candidate, std::string_view recipient,
                       const SessionDraft &draft, ScriptCancellation cancellation = {}, PlotReplyScope scope = {});
namespace InfectionEffects {
inline constexpr unsigned stop = 1, formatFiles = 2, clearLogs = 4;
}
void applyInfectionEffects(SessionState &candidate, SessionComputer &computer, unsigned mask);
void removeTrackedInfectionRows(std::vector<std::string> &tracked, std::string_view address);
enum class PlotRecoveryPhase { OfflineSweep, RunningShutdown, Program };
bool revelationReleased(const ContentSet &content, const SessionState &state,
                        const ScriptCancellation &cancellation = {});
void runPlotRecovery(const ContentSet &content, SessionState &candidate, WorldSchedule *schedule,
                     std::string_view address, float version, PlotRecoveryPhase phase, ScriptCancellation cancellation = {});
struct PlotSecurityContext {
    bool tracing = false;
    std::int32_t cursor = 0;
    std::size_t lastHop = 0;
    // Borrowed for the command. The active connection can have transient bypasses.
    const SecurityComputer *liveComputer = nullptr;
};
std::size_t runPlotTransmission(const ContentSet &content, SessionState &candidate, float version, PlotSecurityContext context,
                         const CompanyWorldSource *source, ScriptCancellation cancellation = {});
struct PlotProgramResult {
    bool ran = false;
    bool launchAttempted = false;
    bool tracerInstalled = false;
    std::size_t revelationReleases = 0;
};
PlotProgramResult runPlotProgram(const ContentSet &content, SessionState &candidate, std::string_view address,
                                 const FileData &program, PlotSecurityContext context, ScriptCancellation cancellation = {});
}
