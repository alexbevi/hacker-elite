-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window
local prefix = "hacker-elite:defrag.ui."

return window.create(nil, function()
    host.control("title", 205, 475, 80, 15, "start")
    host.control("border", 285, 475, 120, 15, "")
    host.control("progress", 285, 475, 120, 13, "")
    host.control("close", 405, 475, 65, 13, "close")
    host.label("title", prefix .. "start")
    host.label("close", prefix .. "close")
end)
