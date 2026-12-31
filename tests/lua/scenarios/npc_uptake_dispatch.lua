-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  local failures = {
    ["incomplete-event"] = "Prepared NPC dispatch was not completed",
    ["compat-bad-cadence"] = "NPC dispatch deadline failed: org.example.uptake-compat-bad-cadence:alternate.npc-dispatch",
    ["compat-flow-incomplete"] = "Incomplete legacy NPC dispatch",
    ["compat-flow-failed"] = "NPC dispatch effects evaluation failed",
  }
  for provider, expected in pairs(failures) do
    local failure = host.prepare(provider)
    assert(failure == expected, provider .. ": " .. failure)
    assert(host.world_unchanged() and host.save_unchanged(), provider .. " published a rejected update")
  end

  assert(host.registered_equivalent(), "The registered uptake event changed the outcome or successor order")
  assert(host.save_unchanged(), "The registered uptake event wrote the checkpoint")
  return nil
end

return {run = run}
