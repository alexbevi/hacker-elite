-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:public-service.company."

local function open()
  return "reception"
end

local function handle(state, action, running, site)
  if action == "visit" and site == "company" then
    host.command("contacts", "")
  elseif action == "invalid" then
    host.command("menu", "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, company, server)
  assert(site == "company" and company == "Fixture Company" and server == "Fixture Public")
  host.string_arg("server", server)
  host.text("intro", host.format(prefix .. "welcome.body"), "body", 80, 120, 360, 120, "", "")
  host.reveal(2000)
  local ok = prefix .. "welcome.ok"
  host.text("visit", ok, "button", 80, 260, 80, 20, "visit", "")
  host.text("invalid", ok, "button", 200, 260, 80, 20, "invalid", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
