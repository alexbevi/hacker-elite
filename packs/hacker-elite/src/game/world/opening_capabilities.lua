-- SPDX-License-Identifier: GPL-3.0-or-later

local seed_capabilities = {
  "growth-seed", "membership-fee-seed", "recent-hacks-seed", "mission-seed", "npc-seed",
}

local function version(prefix, latest)
  for level = latest, 1, -1 do
    if host.has_feature(prefix .. level) then return level end
  end
  return 0
end

local function run()
  local stateless = version("world-schedule-stateless-v", 11)
  local named = stateless >= 9
  if named or host.has_feature("world-schedule-facts-v1") then host.enable("facts") end
  if named or host.has_feature("world-schedule-deadlines-v1") then host.enable("dated-registration") end
  if stateless >= 1 then host.enable("stateless-events") end
  if stateless >= 6 then host.enable("initial-date") end
  if stateless >= 7 then host.enable("calendar") end
  if stateless >= 8 then host.enable("prepared-interest") end
  if named then host.enable("named-registration") end
  if stateless >= 10 then host.enable("fine-phase") end
  if stateless >= 11 then host.enable("completion") end

  local seeds = version("world-schedule-seed-selection-v", #seed_capabilities)
  for level = 1, seeds do
    host.enable(seed_capabilities[level])
  end
  return nil
end

return {run = run}
