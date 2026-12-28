-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  host.apply_mission_offer_generation("missions.generate")
  host.reschedule(host.event_deadline("missions.generate"))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
