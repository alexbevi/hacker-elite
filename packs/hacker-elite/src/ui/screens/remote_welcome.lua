-- SPDX-License-Identifier: GPL-3.0-or-later
local remote, welcome = (...).remote, (...).welcome

local function open()
  return "welcome"
end

local function handle(state, action, _, site)
  if action ~= "start" and action ~= "return" then return "" end
  host.command("continue", site == "criminal" and "challenges" or site .. ".userid")
  return state
end

local function compose(state, address, initial, count, selected, changed, site, computer)
  local prefix = remote.prefix .. site .. ".welcome."
  local message = {
    title = remote.title(site, computer),
    subtitle = prefix .. "subtitle",
    body = prefix .. "body",
  }
  local width = site == "test" and 160 or 80
  welcome.draw(address, message, { label = prefix .. "start", width = width, action = "start" })
  return "form"
end

return { open = open, handle = handle, compose = compose }
