-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window
local captions = (...).file_tool_work_captions
local progress = (...).file_tool_work_progress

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
    progress.apply(progress.copy(previous, phase, action, event))
    return captions.copy(version, previous, phase, action)
end

return view
