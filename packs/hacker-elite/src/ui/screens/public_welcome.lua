-- SPDX-License-Identifier: GPL-3.0-or-later
local welcome = (...).welcome
local destinations = { company = "contacts", internic = "menu", ["stock-market"] = "menu" }

local function message(site, prefix, company, server)
  local title = prefix .. "title"
  local body = prefix .. "welcome.body"
  if site == "company" then
    host.string_arg("company", company)
    title = host.format(title)
    host.string_arg("server", server)
    body = host.format(body)
  end
  return { title = title, subtitle = prefix .. "welcome.subtitle", body = body }
end

local function open()
  return "welcome"
end

local function handle(state, action, running, site)
  local destination = destinations[site]
  if not destination then return "" end
  if action ~= "ok" and not (action == "return" and running) then return "" end
  host.command(destination, "")
  return state
end

local function compose(state, address, initial, count, selected, changed, site, company, server)
  local prefix = "hacker-elite:public-service." .. site .. "."
  local button = { label = prefix .. "welcome.ok", width = 40, action = "ok" }
  welcome.draw(address, message(site, prefix, company, server), button)
  return "form"
end

return { open = open, handle = handle, compose = compose }
