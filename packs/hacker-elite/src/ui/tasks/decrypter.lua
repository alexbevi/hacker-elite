-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window
local ui = "hacker-elite:decrypter.ui."

local view = window.create("software/dec.tif", function()
    window.targetControls()
    host.work_captions()
    host.work_progress_policy()
    host.tooltip("title", ui .. "title")
    host.tooltip("progress", ui .. "progress.tooltip")
    host.tooltip("close", ui .. "close.tooltip")
    host.caption("status.target", ui .. "status.target", 0)
    host.caption("status.decrypting", ui .. "status.decrypting", 0)
    host.caption("status.finished", ui .. "status.finished", 50)
    host.caption("status.failed", ui .. "status.failed", 50)
end, {opacity = -1, fit = false})

function view.handle(version, previous, phase, outcome, slot, previousCursor, cursor, extent,
                     previousCompleted, required, completed, sourceMissing, worked)
    if sourceMissing then
        host.reset_progress()
    elseif worked then
        host.update_progress()
    end
    if phase == previous then return "" end
    if phase == "decrypting" then return "status.decrypting" end
    if phase == "finished" then
        return outcome == "decrypted" and "status.finished" or "status.failed"
    end
    return ""
end

return view
