-- SPDX-License-Identifier: GPL-3.0-or-later
local function advance(state, event, pane)
    if event == "start" or event == "recreate" or event == "select-desktop" or event == "select-hack" or event == "select-future" then
        host.lesson("org.example.tutorial:inspect-finance", "org.example.tutorial:finance.prompt", false)
        host.hint("finance")
        return 0
    end
    if event == "skip" or (event == "tick" and state == 0 and pane == "finance") then
        host.suspend()
        return 1
    end
    return state
end
return {advance=advance}
