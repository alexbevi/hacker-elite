-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "reader"
end

local function handle(state, action)
  if action == "invalid" then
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
  host.reveal(2000)
  host.text("invalid", prefix .. "back", "button", 80, 375, 200, 27, "invalid", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
