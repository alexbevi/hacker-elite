-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(pane, reason)
    assert(reason == "show")
    if pane == "hacker-elite:finance-pane" then return "hacker-elite:memory-pane" end
    if pane == "hacker-elite:memory-pane" then return "hacker-elite:finance-pane" end
    if pane == "hacker-elite:status-pane" then return "hacker-elite:hardware-pane" end
    if pane == "hacker-elite:hardware-pane" then return "criminal.challenges" end
    if pane == "hacker-elite:mail-composer" then return pane end
    error("Unexpected pane")
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
