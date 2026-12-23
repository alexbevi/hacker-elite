-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
    host.message("prompt", "hacker-elite:login.help.body")
    host.reveal("prompt", 50, 3)
    return "ready"
end

local function compose()
    host.area("msgbox_yes", "button", "", 60, 50, 32, 32)
    return ""
end

return {open = open, compose = compose, handle = function() return "" end}
