-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local count = host.prepare_recent_hack_updates()
  for _ = 1, count do
    host.apply_recent_hack_update()
  end
  host.reschedule(host.event_deadline("world.recent-hacks"))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
