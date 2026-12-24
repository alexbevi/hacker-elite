-- SPDX-License-Identifier: GPL-3.0-or-later
local welcome = (...).welcome

local launcher = "protovision_simulation_open"
local briefing_duration = 5000

local function is_briefing(site, id)
  return site == "protovision" and id == "briefing"
end

local function open()
  return "topic"
end

local function handle(state, action, running, site, id)
  if action == "launch" and is_briefing(site, id) then
    host.command("exercise", launcher)
    return state
  end
  if not welcome.accepted(action, "back", running) then return "" end
  host.command("menu", "")
  return state
end

local function compose(state, address, initial, count, selected, changed, site, id)
  local prefix = "hacker-elite:public-service." .. site .. "."
  local topic = prefix .. "topic." .. id .. "."
  local message = {title = prefix .. "title", subtitle = topic .. "title", body = topic .. "body"}
  local briefing = is_briefing(site, id)
  if briefing then message.duration = briefing_duration end
  welcome.wide(address, message, prefix .. "topic.back", "back")
  if briefing then
    host.text(launcher, prefix .. "simulation.open", "button", 56, 365, 180, 27, "launch", "")
    host.reveal_button(briefing_duration, 1000)
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }
