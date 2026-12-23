-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "directory"
end

local function handle(state, action)
  if action == "search" then
    host.command("select", "directory")
  elseif action == "invalid" then
    host.command("select", "password")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, admin, company)
  assert(site == "internic" and not admin and host.permitted("directory") and not host.permitted("password"))
  local prefix = "hacker-elite:public-service.internic.menu."
  host.text("search", prefix .. "browse.label", "button", 220, 150, 210, 25, "search", "")
  host.slide(20, 150, 1000)
  host.text("invalid", prefix .. "admin.label", "button", 220, 200, 210, 25, "invalid", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
