-- SPDX-License-Identifier: GPL-3.0-or-later
local function handle(state, action, launcher, current, overlay)
    local status = "hacker-elite:status-pane"
    local memory = "hacker-elite:memory-pane"
    if action == "hacker-elite:hardware-pane" then
        if current == status then return "" end
        host.command("show", status)
    elseif action == memory then
        host.command("show", "hacker-elite:mail-composer")
    elseif action == "message" then
        host.command("show", memory)
    elseif action == "mission" then
        host.command(overlay == "expanded" and "layout" or "layout-keep", "hacker-elite:gateway-layout")
    elseif action == "close-layout" then
        host.command("compact", "")
    elseif action == "expand" then
        host.command("expand", "keep")
    elseif action == "collapse" and overlay == "expanded" then
        host.command("compact", "")
    elseif action == "hacker-elite:finance-pane" then
        host.command("reply", "")
    elseif action == "hacker-elite:software-launcher" then
        if overlay == "expanded" then
            host.command("launcher", launcher and "" or action)
        else
            host.command("show", "hacker-elite:connection-analysis")
        end
    elseif action == "close" or action == "none" then
        host.command("close", "")
    else
        return ""
    end
    return state
end

return { open = function() return "alternate" end, compose = function() return "form" end, handle = handle }
