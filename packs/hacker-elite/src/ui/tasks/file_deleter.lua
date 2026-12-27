-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window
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
    if phase == "target" and previous ~= phase then
        host.reset_progress()
        return "status.target"
    end
    if previous == "deleting" then host.update_progress() end
    if previous ~= phase then return "status." .. phase end
    return ""
end

return view
