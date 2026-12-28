-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window
local captions = (...).file_tool_work_captions

local function work_caption(...)
    local recipe, percent = captions.delete_log(...)
    if percent then host.caption_percent(percent) end
    return recipe
end

return window.logTool("hacker-elite:log-deleter.ui.", {
    {"target", 0},
    {"removing", 0},
    {"shifting-start", 50},
    {"shifting", 50},
    {"finished", 50},
}, work_caption)
