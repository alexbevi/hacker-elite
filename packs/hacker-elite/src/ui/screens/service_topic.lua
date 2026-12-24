-- SPDX-License-Identifier: GPL-3.0-or-later
local welcome = (...).welcome

local function open()
  return "topic"
end

local function handle(state, action, running)
  if not welcome.accepted(action, "back", running) then return "" end
  host.command("menu", "")
  return state
end

local function compose(state, address, initial, count, selected, changed, site, id)
  local prefix = "hacker-elite:public-service." .. site .. "."
  local topic = prefix .. "topic." .. id .. "."
  local message = {title = prefix .. "title", subtitle = topic .. "title", body = topic .. "body"}
  welcome.wide(address, message, prefix .. "topic.back", "back")
  return "form"
end

return { open = open, handle = handle, compose = compose }
