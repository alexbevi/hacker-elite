-- SPDX-License-Identifier: GPL-3.0-or-later
local toolbar = (...).toolbar_panes

local function compose()
    host.close_sound("close.wav", 25)
    return "form"
end

local function handle(state, action, launcher, current, overlay)
    if toolbar.find(action) or toolbar.is_form_id(action) then
        host.command("show", action)
    elseif action == "none" or action == "close" then
        host.command("close", "")
    elseif action == "software" then
        host.command("launcher", launcher and "hide" or "show")
    elseif action == "message" or action == "mission" then
        host.command("notification", "")
    elseif action == "reply" then
        host.command("reply", toolbar.find("send-mail").destination)
    elseif action == "expand" and overlay == "compact" then
        host.command("expand", "retire")
    elseif action == "layout" and overlay ~= "layout" then
        host.command("layout", "retire")
    elseif (action == "collapse" and overlay == "expanded") or
           (action == "close-layout" and overlay == "layout") then
        host.command("compact", "")
    else
        return ""
    end
    return state
end

return { open = function() return "desktop" end, compose = compose, handle = handle }
