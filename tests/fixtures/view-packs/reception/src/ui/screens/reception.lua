-- SPDX-License-Identifier: GPL-3.0-or-later
local exits = {company = "contacts", introversion = "password", andromeda = "menu"}

local invalid_exits = {company = "bank.contacts", introversion = "menu", andromeda = "password"}

local function open()
  return "reception"
end

local function handle(state, action, running, site)
  if action == "visit" then
    host.command(assert(exits[site]), "")
  elseif action == "invalid" then
    host.command(assert(invalid_exits[site]), "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, company, server)
  local prefix = "hacker-elite:public-service." .. site .. "."
  local body = prefix .. "welcome.body"
  if site == "company" then
    assert(company == "Fixture Company" and server == "Fixture Public")
    host.string_arg("server", server)
    body = host.format(body)
  else
    assert(exits[site] and company == "" and server == "")
    host.use_measured()
  end
  host.text("intro", body, "body", 80, 120, 360, 120, "", "")
  host.reveal(2000)
  local ok = prefix .. "welcome.ok"
  host.text("visit", ok, "button", 80, 260, 80, 20, "visit", "")
  host.text("invalid", ok, "button", 200, 260, 80, 20, "invalid", "")
  return "form"
end

return {open = open, handle = handle, compose = compose}
