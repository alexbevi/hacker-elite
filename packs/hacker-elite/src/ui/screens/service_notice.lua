-- SPDX-License-Identifier: GPL-3.0-or-later
local service = (...).service_message
local welcome = (...).welcome

local function message(site, company)
  if site == "closed-site" then
    return {
      title = host.cell(0, "title"),
      subtitle = host.cell(0, "subtitle"),
      body = host.cell(0, "body"),
    }
  end

  return service.catalog(site, company)
end

local function open()
  return "notice"
end

local function compose(state, address, initial, count, selected, changed, site, company)
  if site ~= "access-terminal" then host.use_measured() end
  local text = message(site, company)
  welcome.draw(address, text)
  return "form"
end

local function handle(state, action)
  return action == "return" and state or ""
end

return {open = open, compose = compose, handle = handle}
