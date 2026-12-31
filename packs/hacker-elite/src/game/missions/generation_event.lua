-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).offer_generation_effects

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local generation = "missions.generate"
  effects.apply(function() host.prepare_mission_offers(generation) end,
                function() host.capture_offer_contacts("missions.contact-facts") end)
  host.reschedule(host.event_deadline(generation))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
