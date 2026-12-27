-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window

local ui = "hacker-elite:file-copier.ui."

local view = window.create("software/cpy.tif", function()
    host.control("title", 265, 432, 20, 15, "")
    host.control("border", 285, 432, 120, 15, "select")
    host.control("progress", 285, 433, 120, 13, "select")
    host.control("close", 405, 433, 13, 13, "close")
    host.work_captions()
    host.work_progress_policy()
    host.caption("status.source", ui .. "status.source", 50)
    host.caption("status.downloading", ui .. "status.downloading", 0)
    host.caption("status.destination", ui .. "status.destination", 50)
end)

function view.handle(version, previous, phase, action, slot, previousCursor, cursor, extent,
                     previousCompleted, required, completed, event)
    local changed = phase ~= previous
    if action == "clear-source" or (changed and phase == "source") then
        host.reset_progress()
        return "status.source"
    end
    if (event == "work" and previous == "downloading") or (changed and phase == "destination") then
        host.update_progress()
    end
    if changed and phase == "downloading" then return "status.downloading" end
    if changed and phase == "destination" then return "status.destination" end
    return ""
end

return view
