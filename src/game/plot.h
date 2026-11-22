// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"

namespace HackerElite {
SessionState prepareOpeningPlot(const ContentSet &content, const SessionState &state,
                                ScriptCancellation cancellation = {});
void selectPlotSceneDispatch(const ContentSet &content, WorldSchedule &schedule);
struct PlotSceneEffects {
    bool computersChanged = false;
    bool playerGrants = false;
    bool agentGrants = false;
};
PlotSceneEffects runPlotScene(const ContentSet &content, SessionState &candidate, WorldSchedule &schedule,
                              PlotScene scene, ScriptCancellation cancellation = {});
}
