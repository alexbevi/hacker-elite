-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose()
  host.integer_arg("credits", host.number(0, "money"))
  local money = host.format("hacker-elite:obituary.credits")
  host.text("balance", money, "inset-large", 320, 60, 400, 50, "dismiss", "")
  host.text("reason", host.cell(0, "reason"), "clipped-body", 320, 130, 400, 90, "", "")
  host.region("footer", 860, 720, 160, 40, "dismiss", "")
  return "form"
end

local function handle(state, action)
  if action ~= "dismiss" then return "" end
  host.command("open", "login")
  return state
end

return { open = function() return "summary" end, compose = compose, handle = handle }
