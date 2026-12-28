-- SPDX-License-Identifier: GPL-3.0-or-later
local service = (...).service_message
local welcome = (...).welcome
local sites = {
  company = {destination = "company.contacts"},
  internic = {destination = "menu"},
  ["stock-market"] = {destination = "stock-market.public-menu"},
  andromeda = {destination = "menu", wide = true},
  introversion = {destination = "introversion.password", wide = true},
}

local function open()
  return "welcome"
end

local function handle(state, action, running, site)
  local route = sites[site]
  if not route then return "" end
  if not welcome.accepted(action, "ok", running) then return "" end
  host.command(route.destination, "")
  return state
end

local function compose(state, address, initial, count, selected, changed, site, company, server)
  local route = assert(sites[site])
  local text, prefix = service.catalog(site, company, server)
  local label = prefix .. "welcome.ok"
  if route.wide then
    welcome.wide(address, text, label, "ok")
  else
    welcome.draw(address, text, {label = label, width = 40, action = "ok"})
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }
