-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(pane, reason)
    assert(reason == "show")
    if pane == "finance" then return "hacker-elite:memory-pane" end
    if pane == "hacker-elite:memory-pane" then return "pane.finance" end
    if pane == "hacker-elite:status-pane" then return "hacker-elite:hardware-pane" end
    if pane == "hacker-elite:hardware-pane" then return "criminal.challenges" end
    if pane == "send-mail" then return "pane.composer" end
    error("Unexpected pane")
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
