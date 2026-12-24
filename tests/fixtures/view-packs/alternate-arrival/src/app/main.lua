-- SPDX-License-Identifier: GPL-3.0-or-later
local routes = {
  ["desktop.dial"] = "hacker-elite:desktop-dialler",
  ["desktop.panes"] = "hacker-elite:desktop-panes",
  ["hud.header"] = "hacker-elite:hud-header",
  ["hud.toolbar"] = "hacker-elite:hud-toolbar",
  ["hud.notifications"] = "hacker-elite:hud-notifications",
  ["hud.cpu"] = "hacker-elite:hud-cpu",
  ["map.compact"] = "hacker-elite:compact-map",
  ["map.expanded"] = "hacker-elite:expanded-map",
  ["gateway.restore"] = "hacker-elite:gateway-login",
  ["gateway.links"] = "hacker-elite:links",
  ["gateway.connection-failure"] = "hacker-elite:connection-failure",
  ["internic.public-menu"] = "hacker-elite:public-menu",
  ["public-server.menu"] = "hacker-elite:public-server-menu",
}

local function open(operation)
  if operation == "gateway.links" then host.collection("links") end
  return routes[operation] or ""
end

local function handle(operation, kind, key)
  if operation == "connect" then
    assert(kind == "site")
    if key == "internic" then return "public-menu" end
    assert(key == "public-server" or key == "gateway")
    return "menu"
  end
  return kind == "action" and key or ""
end

return {open = open, handle = handle, compose = function() return "none" end}
