-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local rule = "world.recent-hacks"
  local count = host.select_recent_hack_updates(rule)
  for _ = 1, count do
    host.apply_recent_hack_update()
  end
  host.reschedule(host.event_deadline(rule))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
