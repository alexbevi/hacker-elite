-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window
local captions = (...).file_tool_work_captions
local progress = (...).file_tool_work_progress
local prefix = "hacker-elite:defrag.ui."

local view = window.create(nil, function()
    host.control("title", 205, 475, 80, 15, "start")
    host.control("border", 285, 475, 120, 15, "")
    host.control("progress", 285, 475, 120, 13, "")
    host.control("close", 405, 475, 65, 13, "close")
    host.label("title", prefix .. "start")
    host.label("close", prefix .. "close")
    host.work_captions()
    host.work_progress_policy()
    host.caption("status.target", prefix .. "status.target", 0)
    host.caption("status.working", prefix .. "status.working", 0)
    host.caption("status.finished", prefix .. "status.finished", 0)
end)

function view.handle(version, previous, phase)
    progress.apply(progress.defrag())
    return captions.defrag(version, previous, phase)
end

return view
