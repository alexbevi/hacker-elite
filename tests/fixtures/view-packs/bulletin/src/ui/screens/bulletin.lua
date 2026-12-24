-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "bulletin"
end

local function compose(state, address, initial, count, selected, changed, site, company)
  assert(site == "access-terminal" and company == "Fixture Company")
  local prefix = "hacker-elite:public-service.access-terminal."
  host.text("bulletin", prefix .. "welcome.body", "body", 50, 120, 360, 120, "", "")
  host.reveal(2000)
  host.text("invalid", prefix .. "welcome.subtitle", "button", 80, 260, 120, 20, "invalid", "")
  return "form"
end

local function handle(state, action)
  if action == "invalid" then host.command("menu", "") end
  return state
end

return {open = open, compose = compose, handle = handle}
