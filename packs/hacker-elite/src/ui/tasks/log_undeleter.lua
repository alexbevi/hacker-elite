-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window
local captions = (...).file_tool_work_captions

return window.logTool("hacker-elite:log-undeleter.ui.", {
    {"target", 0},
    {"recovering", 0},
    {"finished", 50},
}, captions.recover_log)
