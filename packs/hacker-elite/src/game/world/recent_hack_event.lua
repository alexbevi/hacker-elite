-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local rule = "world.recent-hacks"
  host.update_recent_hack_counters(rule)
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
