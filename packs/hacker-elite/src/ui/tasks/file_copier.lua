-- SPDX-License-Identifier: GPL-3.0-or-later

local function open()
    return ""
end

local function compose()
    host.control("title", 265, 432, 20, 15, "")
    host.control("border", 285, 432, 120, 15, "select")
    host.control("progress", 285, 433, 120, 13, "select")
    host.control("close", 405, 433, 13, 13, "close")

    host.sprite("icon", "software/cpy.tif")
    host.sprite("close", "close.tif")
    host.sprite("close-hover", "close_h.tif")
    host.sprite("close-pressed", "close_c.tif")
    return "window"
end

local function handle()
    return ""
end

return {open = open, compose = compose, handle = handle}
