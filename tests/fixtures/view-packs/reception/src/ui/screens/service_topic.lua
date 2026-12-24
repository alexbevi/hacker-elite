-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "reader"
end

local function handle(state, action, running, site)
  if site == "protovision" then
    host.command("exercise", "custom-launcher")
  elseif action == "invalid" then
    host.command("topic", "simulation")
  elseif action == "return" then
    host.command("menu", "other")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, id)
  local prefix = "hacker-elite:public-service." .. site .. ".topic."
  host.use_measured()
  host.text("preview", prefix .. id .. ".body", "body", 50, 125, 400, 245, "", "")
  host.reveal(id == "briefing" and 5000 or 2000)
  if site == "protovision" then
    host.text("custom-launcher", "hacker-elite:public-service.protovision.simulation.open",
              "button", 310, 375, 180, 27, "launch", "")
    host.reveal_button(id == "briefing" and 5000 or 100, 1000)
  end
  host.text("invalid", prefix .. "back", "button", 80, 375, 200, 27, "invalid", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
