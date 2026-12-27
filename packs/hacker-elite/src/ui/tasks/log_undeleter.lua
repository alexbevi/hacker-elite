-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window

local function workCaption(version, previous, phase, outcome)
    if outcome == "restored" or outcome == "finished" then return "status.finished" end
    if phase == "recovering" and previous ~= phase then return "status.recovering" end
    return ""
end

return window.logTool("hacker-elite:log-undeleter.ui.", {
    {"target", 0},
    {"recovering", 0},
    {"finished", 50},
}, workCaption)
