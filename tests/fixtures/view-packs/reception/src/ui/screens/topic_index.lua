-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "preview"
end

local function handle(state, action, running, site)
  local staff = site == "introversion"
  if action == "foreign" then
    host.command("topic", staff and "charter" or "overview")
  elseif action == "first" then
    host.command("topic", staff and "overview" or "charter")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site)
  local staff = site == "introversion"
  assert(not host.permitted(staff and "charter" or "overview"))
  local label = "hacker-elite:public-service." .. site .. ".menu.subtitle"
  host.text("first", label, "button", 70, 150, 220, 27, "first", "")
  host.slide(-310, 150, 1000)
  host.text("foreign", label, "button", 70, 200, 220, 27, "foreign", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
