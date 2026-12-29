-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local generation = "missions.generate"
  host.prepare_mission_offers(generation)
  host.capture_offer_contacts("missions.contact-facts")
  host.reschedule(host.event_deadline(generation))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
