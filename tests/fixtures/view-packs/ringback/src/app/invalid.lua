-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    open = function(operation)
        if operation == "hud.header" then return "hacker-elite:hud-header" end
        if operation == "desktop.panes" then return "hacker-elite:desktop-panes" end
        if operation == "hud.toolbar" then return "hacker-elite:hud-toolbar" end
        if operation == "map.compact" then return "hacker-elite:compact-map" end
        if operation == "map.expanded" then return "hacker-elite:expanded-map" end
        if operation == "hud.notifications" then return "hacker-elite:hud-notifications" end
        if operation == "hud.cpu" then return "hacker-elite:hud-cpu" end
        if operation == "desktop.dial" then return "hacker-elite:desktop-dialler" end
        if operation == "gateway.restore" then return "hacker-elite:gateway-login" end
        if operation == "gateway.disconnected" then return "hacker-elite:disconnected" end
        if operation == "gateway.links" then
            host.collection("links")
            return "hacker-elite:links"
        end
        if operation == "phone.call" then
            host.collection("codes")
            return "ringback:ringback"
        end
        return ""
    end,
    handle = function(operation, kind, key)
        if operation == "connect" and kind == "site" and key == "phone" then return "call" end
        return kind == "action" and key or ""
    end,
    compose = function() return "none" end,
}
