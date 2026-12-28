-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window
local captions = (...).file_tool_work_captions
local progress = (...).file_tool_work_progress
local ui = "hacker-elite:file-deleter.ui."

local view = window.create("software/del.tif", function()
    window.targetControls()
    host.work_captions()
    host.work_progress_policy()
    host.caption("status.target", ui .. "status.target", 50)
    host.caption("status.deleting", ui .. "status.deleting", 0)
    host.caption("status.finished", ui .. "status.finished", 50)
end)

function view.handle(version, previous, phase)
    progress.apply(progress.delete_file(previous, phase))
    return captions.delete_file(version, previous, phase)
end

return view
