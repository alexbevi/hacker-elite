-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(pane, reason)
    assert(reason == "show")
    if pane == "status" then return "pane.hardware" end
    if pane == "hardware" then return "criminal.challenges" end
    if pane == "send-mail" then return "pane.composer" end
    error("Unexpected pane")
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
