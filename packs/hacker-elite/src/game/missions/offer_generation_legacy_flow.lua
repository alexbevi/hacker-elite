-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).offer_generation_effects

local function run()
  effects.apply(host.prepare_mission_offers, host.capture_offer_contacts)
  return nil
end

return {run = run}
