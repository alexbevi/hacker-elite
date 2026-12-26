-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window

return window.create("software/del.tif", function()
    host.control("title", 265, 450, 20, 15, "")
    host.control("border", 285, 450, 120, 15, "select")
    host.control("progress", 285, 450, 120, 13, "select")
    host.control("close", 405, 450, 13, 13, "close")
    host.move_offset("progress", 20, 1)
    host.move_offset("close", 140, 1)
end)
