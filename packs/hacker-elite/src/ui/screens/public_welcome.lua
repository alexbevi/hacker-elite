-- SPDX-License-Identifier: GPL-3.0-or-later
local service = (...).service_message
local welcome = (...).welcome
local destinations = { company = "contacts", internic = "menu", ["stock-market"] = "menu" }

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
  local text, prefix = service.catalog(site, company, server)
  local button = { label = prefix .. "welcome.ok", width = 40, action = "ok" }
  welcome.draw(address, text, button)
  return "form"
end

return { open = open, handle = handle, compose = compose }
