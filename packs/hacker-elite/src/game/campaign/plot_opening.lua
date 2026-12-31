-- SPDX-License-Identifier: GPL-3.0-or-later

local starting_faith = 0.0
local starting_faction = 0
local opening_act = 1
local opening_scene = 2

local function initialize()
  host.set_campaign_program_version("revelation", 0.2)
  host.set_campaign_program_version("faith", starting_faith)
  host.campaign_state_set("faction", starting_faction)
  host.campaign_state_set("recovery-gate", 0)
  local hour = (host.random(0, 0x7fffffff) * 12) >> 31
  host.schedule_scene(host.date(2010, 3, 25, hour), opening_act, opening_scene)
  return nil
end

local function legacy_values()
  host.seed_defaults(starting_faith, starting_faction)
  return nil
end

local function legacy_scene()
  host.select_scene(opening_act, opening_scene)
  return nil
end

return {
  initialize = initialize,
  legacy_values = legacy_values,
  legacy_scene = legacy_scene,
}
