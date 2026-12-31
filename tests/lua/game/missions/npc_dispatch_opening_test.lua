-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("eligibility", "hacker-elite:missions.npc-dispatch-opening", "")
  return nil
end

local function eligibility()
  assert(host.seed_allowed(true, 0))
  assert(host.seed_allowed(true, 2))
  assert(not host.seed_allowed(false, 0))
  return nil
end

return { cases = cases, eligibility = eligibility }
