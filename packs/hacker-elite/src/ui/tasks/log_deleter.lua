-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window

local function workCaption(version, previous, phase, outcome, slot, previousCursor, cursor, extent)
    if outcome == "finished" or (outcome == "modified" and (version == 1 or version == 2)) then
        return "status.finished"
    end
    if phase == "removing" and previous ~= phase then return "status.removing" end
    if phase == "shifting" then
        if previous ~= phase then return "status.shifting-start" end
        if previousCursor ~= cursor and extent > slot then
            local percent = math.modf((cursor - slot) * 100 / (extent - slot))
            host.caption_percent(percent)
            return "status.shifting"
        end
    end
    return ""
end

return window.logTool("hacker-elite:log-deleter.ui.", {
    {"target", 0},
    {"removing", 0},
    {"shifting-start", 50},
    {"shifting", 50},
    {"finished", 50},
}, workCaption)
