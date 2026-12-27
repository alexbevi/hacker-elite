-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window

return window.logTool("hacker-elite:log-deleter.ui.", {
    {"target", 0},
    {"removing", 0},
    {"shifting-start", 50},
    {"shifting", 50},
    {"finished", 50},
})
