-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  local failures = {
    ["incomplete-event"] = "Prepared NPC dispatch was not completed",
    ["compat-bad-cadence"] = "NPC dispatch deadline failed: org.example.uptake-compat-bad-cadence:alternate.npc-dispatch",
    ["compat-flow-incomplete"] = "Incomplete legacy NPC dispatch",
    ["compat-flow-failed"] = "NPC dispatch effects evaluation failed",
    ["invalid-attempt-event"] = "NPC mission dispatch failed: attempt-scheduling provider=hacker-elite:missions.npc-dispatch-flow",
  }
  for provider, expected in pairs(failures) do
    local failure = host.prepare(provider)
    assert(failure == expected, provider .. ": " .. failure)
    assert(host.world_unchanged() and host.save_unchanged(), provider .. " published a rejected update")
  end

  local difference = host.registered_difference()
  assert(difference == "", difference)
  assert(host.save_unchanged(), "The registered uptake event wrote the checkpoint")
  return nil
end

local function investigator_resolution(existing, next_person)
  local function check(mode, births, owner)
    local failure = host.resolve_investigator(mode)
    assert(failure == "", failure)
    assert(host.births() == births and host.assignment_owner() == owner, mode)
    assert(host.scheduled(0) == "npc-attempt" and host.scheduled(1) == "npc-dispatch", mode)
    assert(host.scheduled(2) == "" and host.save_unchanged(), mode)
  end

  check("default", 0, existing)
  check("resolution-create", 1, next_person)
  local failure = host.resolve_investigator("resolution-rejected")
  local provider = "org.example.uptake-resolution-rejected:rule0"
  assert(failure == "NPC mission dispatch failed: investigator-resolution provider=" .. provider, failure)
  assert(host.world_unchanged() and host.save_unchanged(), "The rejected rule published an Agent or queue effects")
  return nil
end

return { run = run, investigator_resolution = investigator_resolution }
