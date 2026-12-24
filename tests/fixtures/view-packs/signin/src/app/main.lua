-- SPDX-License-Identifier: GPL-3.0-or-later
local forms = {
    ["internal.userid"] = "signin:signin",
    ["test.userid"] = "hacker-elite:remote-userid",
    ["criminal.userid"] = "hacker-elite:remote-userid",
    ["company.userid"] = "hacker-elite:remote-userid",
}

local function open(operation)
    if operation == "login" then return "hacker-elite:login" end
    if operation == "desktop.dial" then return "hacker-elite:desktop-dialler" end
    if operation == "hud.header" then return "hacker-elite:hud-header" end
    if operation == "desktop.panes" then return "hacker-elite:desktop-panes" end
    if operation == "hud.toolbar" then return "hacker-elite:hud-toolbar" end
    if operation == "map.compact" then return "hacker-elite:compact-map" end
    if operation == "map.expanded" then return "hacker-elite:expanded-map" end
    if operation == "hud.notifications" then return "hacker-elite:hud-notifications" end
    if operation == "hud.cpu" then return "hacker-elite:hud-cpu" end
    if operation == "gateway.restore" then return "hacker-elite:gateway-login" end
    if operation == "gateway.links" then
        host.collection("links")
        return "hacker-elite:links"
    end
    if not forms[operation] then return "" end
    host.collection("codes")
    return forms[operation]
end

local function handle(operation, kind, action)
    if operation == "connect" then
        assert(kind == "site")
        return "userid"
    end
    assert(kind == "action")
    if operation == "internal.userid" then
        if action == "focus" then return "" end
        if action == "bypass" then return "recall" end
        assert(action == "enter" or action == "recall")
    end
    return action
end

local function compose(operation, role)
    if operation == "desktop.panes" or operation == "map.compact" or operation == "map.expanded" then return "none" end
    if operation == "hud.header" or operation == "hud.toolbar" or operation == "hud.cpu" or operation == "hud.notifications" then return "none" end
    if operation == "gateway.restore" or operation == "gateway.links" then return "none" end
    assert(forms[operation] and role == "form")
    return "user-id"
end

return { open = open, handle = handle, compose = compose }
