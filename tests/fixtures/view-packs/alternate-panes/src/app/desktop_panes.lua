-- SPDX-License-Identifier: GPL-3.0-or-later
local function handle(state, action, launcher, current, overlay)
    if action == "hardware" then
        if current == "status" then return "" end
        host.command("show", "status")
    elseif action == "memory" then
        host.command("show", "send-mail")
    elseif action == "message" then
        host.command("show", "memory")
    elseif action == "mission" then
        host.command("layout", "keep")
    elseif action == "close-layout" then
        host.command("compact", "")
    elseif action == "expand" then
        host.command("expand", "keep")
    elseif action == "collapse" and overlay == "expanded" then
        host.command("compact", "")
    elseif action == "finance" then
        host.command("reply", "")
    elseif action == "software" then
        host.command("show", "connection-analysis")
    elseif action == "close" or action == "none" then
        host.command("close", "")
    else
        return ""
    end
    return state
end

return { open = function() return "alternate" end, compose = function() return "form" end, handle = handle }
