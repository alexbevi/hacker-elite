-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window
local ui = "hacker-elite:decrypter.ui."

return window.create("software/dec.tif", function()
    window.targetControls()
    host.tooltip("title", ui .. "title")
    host.tooltip("progress", ui .. "progress.tooltip")
    host.tooltip("close", ui .. "close.tooltip")
    host.caption("status.target", ui .. "status.target", 0)
    host.caption("status.decrypting", ui .. "status.decrypting", 0)
    host.caption("status.finished", ui .. "status.finished", 50)
    host.caption("status.failed", ui .. "status.failed", 50)
end, {opacity = -1, fit = false})
