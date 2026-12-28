-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  host.prepare_mission_generation()
  host.complete_mission_generation()
  host.reschedule(host.event_deadline("missions.generate"))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
