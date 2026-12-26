-- SPDX-License-Identifier: GPL-3.0-or-later
local window = (...).file_tool_window

return window.create("software/cpy.tif", function()
    host.control("title", 265, 432, 20, 15, "")
    host.control("border", 285, 432, 120, 15, "select")
    host.control("progress", 285, 433, 120, 13, "select")
    host.control("close", 405, 433, 13, 13, "close")
end)
