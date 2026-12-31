-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).recent_hack_effects

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local rule = "world.recent-hacks"
  effects.apply(function() return host.select_recent_hack_updates(rule) end)
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
