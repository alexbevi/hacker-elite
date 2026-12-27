-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(pane, reason)
    if pane == "hacker-elite:mail-composer" and reason == "reply" then return "hacker-elite:connection-analysis" end
    if pane == "hacker-elite:status-pane" then return "hacker-elite:mail-composer" end
    if pane == "hacker-elite:hardware-pane" then return "hacker-elite:connection-analysis" end
    error("Unexpected pane")
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
