-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(state, index, title)
  if index < 0 then
    host.scale("scale", "hacker-elite:hud.cpu.scale", 450, 10, 160, 8)
  else
    local y = 20 + 12 * index
    host.meter("task " .. index, "", 450, y, 160, 10, 200, "raise")
    host.arrow("open " .. index, ">", 612, y, 10, 10, "open")
    if title == "Broken" then error("bad task") end
  end
  return "form"
end

local function handle(state, action)
  if action == "raise" then
    host.command("priority", "increase")
  elseif action == "open" then
    host.command("show", "")
  end
  return state
end

return { open = function() return "compact" end, compose = compose, handle = handle }
