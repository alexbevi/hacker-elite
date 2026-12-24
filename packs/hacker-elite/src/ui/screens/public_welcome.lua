-- SPDX-License-Identifier: GPL-3.0-or-later
local service = (...).service_message
local welcome = (...).welcome
local sites = {
  company = {destination = "contacts"},
  internic = {destination = "menu"},
  ["stock-market"] = {destination = "menu"},
  andromeda = {destination = "menu", wide = true},
  introversion = {destination = "password", wide = true},
}

local function open()
  return "welcome"
end

local function handle(state, action, running, site)
  local route = sites[site]
  if not route then return "" end
  if action ~= "ok" and not (action == "return" and running) then return "" end
  host.command(route.destination, "")
  return state
end

local function compose(state, address, initial, count, selected, changed, site, company, server)
  local route = assert(sites[site])
  local text, prefix = service.catalog(site, company, server)
  local button = {label = prefix .. "welcome.ok", width = 40, action = "ok"}
  if route.wide then
    host.use_measured()
    button.x, button.y = 288, 365
    button.width, button.height = 134, 27
  end
  welcome.draw(address, text, button)
  return "form"
end

return { open = open, handle = handle, compose = compose }
