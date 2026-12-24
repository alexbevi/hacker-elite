-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:map.expanded."

local function compose()
  host.surface("atlas", "worldmaplarge.tif", 100, 100, 800, 400, "ignore", 10)
  host.status("note", 250, 530, 300, 25, 10)
  host.button("store", 100, 530, 100, 15, "remember", key .. "load.label", key .. "load.tooltip")
  host.connected(key .. "save.label", key .. "save.tooltip")
  host.button("exit", 650, 530, 100, 15, "exit", key .. "cancel.label", key .. "cancel.tooltip")
  host.button("invalid", 770, 530, 100, 15, "invalid", key .. "load.label", key .. "load.tooltip")
  host.transition_sound("click.wav", 50)
  return "form"
end

local function handle(state, action)
  if action == "remember" then host.command("save", key .. "connection-saved") end
  if action == "exit" then host.command("close", "") end
  if action == "invalid" then host.command("reset", "") end
  return state
end

return { open = function() return "alternate" end, compose = compose, handle = handle }
