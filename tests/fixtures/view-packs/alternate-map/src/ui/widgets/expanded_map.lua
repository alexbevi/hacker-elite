-- SPDX-License-Identifier: GPL-3.0-or-later
local route = (...).route
local key = "hacker-elite:map.expanded."

local function locations(first, last)
  for i = first, last do
    if host.localhost(i) or host.display(i) == 0 then
      host.marker(i, false, 0x22bbdd, "", key .. "load.label", key .. "save.tooltip", "")
      if not host.routed(i) then
        host.marker(i, true, 0, "", "", key .. "load.tooltip", "")
      end
    end
  end
  return "form"
end

local function compose(state, width, defcon, first, last)
  if first then return locations(first, last) end
  host.surface("atlas", "worldmaplarge.tif", 100, 100, 800, 400, "drop", 10)
  host.status("note", 250, 530, 300, 25, 10)
  host.button("store", 100, 530, 100, 15, "remember", key .. "load.label", key .. "load.tooltip")
  host.connected(key .. "save.label", key .. "save.tooltip")
  host.button("exit", 650, 530, 100, 15, "exit", key .. "cancel.label", key .. "cancel.tooltip")
  host.button("invalid", 770, 530, 100, 15, "invalid", key .. "load.label", key .. "load.tooltip")
  host.hover(key .. "save.label", "", "hacker-elite:map.location.ip", "address",
    0x112233, 0x112233, 0xaabbcc, 0xffffff, 12, 14)
  host.account_poll(1000)
  host.edit_sound("addlink.wav", 25)
  host.transition_sound("click.wav", 50)
  return "form"
end

local function handle(state, action)
  if action == "remember" then host.command("save", key .. "connection-saved") end
  if action == "exit" then host.command("close", "") end
  if action == "drop" then host.command("remove", "") end
  if action == "invalid" then host.command("reset", "") end
  return state
end

return { open = function() return "atlas" end, compose = route.wrap(compose), handle = handle }
