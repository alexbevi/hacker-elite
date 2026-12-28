-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window
local captions = (...).file_tool_work_captions
local progress = (...).file_tool_work_progress

local function work_caption(...)
    local recipe, percent = captions.delete_log(...)
    if percent then host.caption_percent(percent) end
    return recipe
end

local function update_progress(slot, previous_completed, completed)
    progress.apply(progress.log(slot, previous_completed, completed))
end

return window.logTool("hacker-elite:log-deleter.ui.", {
    {"target", 0},
    {"removing", 0},
    {"shifting-start", 50},
    {"shifting", 50},
    {"finished", 50},
}, work_caption, update_progress)
